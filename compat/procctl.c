/*-
 * Copyright (c) 2026 Rob Musial
 * Author: Rob Musial <rob@musials.net>
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this
 *    list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/*
 * The reaper requests of FreeBSD's procctl(2) (see
 * compat/include/common/sys/procctl.h).
 */
#include <sys/types.h>

#include <dirent.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#ifdef __linux__
#include <sys/prctl.h>
#endif
#ifdef __APPLE__
#include <libproc.h>
#endif

#include <sys/procctl.h>

struct pidlist {
	pid_t	*pids;
	size_t	 n;
	size_t	 cap;
};

static int
pidlist_add(struct pidlist *l, pid_t pid)
{
	pid_t *p;

	if (l->n == l->cap) {
		l->cap = l->cap ? l->cap * 2 : 64;
		if ((p = realloc(l->pids, l->cap * sizeof(*p))) == NULL)
			return (-1);
		l->pids = p;
	}
	l->pids[l->n++] = pid;
	return (0);
}

#ifdef __linux__
/* The parent of pid, from /proc/pid/stat, or -1. */
static pid_t
parent_of(pid_t pid)
{
	char path[64], buf[512], *p;
	FILE *fp;
	int ppid;
	size_t len;

	(void)snprintf(path, sizeof(path), "/proc/%d/stat", (int)pid);
	if ((fp = fopen(path, "r")) == NULL)
		return (-1);
	len = fread(buf, 1, sizeof(buf) - 1, fp);
	(void)fclose(fp);
	buf[len] = '\0';
	/* The command name may hold spaces and parentheses. */
	if ((p = strrchr(buf, ')')) == NULL)
		return (-1);
	if (sscanf(p + 1, " %*c %d", &ppid) != 1)
		return (-1);
	return ((pid_t)ppid);
}

/* All processes with their parents. */
static int
all_processes(struct pidlist *pids, struct pidlist *parents)
{
	DIR *d;
	struct dirent *de;
	char *end;
	long pid;
	pid_t ppid;

	if ((d = opendir("/proc")) == NULL)
		return (-1);
	while ((de = readdir(d)) != NULL) {
		pid = strtol(de->d_name, &end, 10);
		if (*end != '\0' || pid <= 0)
			continue;
		if ((ppid = parent_of((pid_t)pid)) == -1)
			continue;
		if (pidlist_add(pids, (pid_t)pid) == -1 ||
		    pidlist_add(parents, ppid) == -1) {
			(void)closedir(d);
			return (-1);
		}
	}
	(void)closedir(d);
	return (0);
}

/* The descendants of root, children first. */
static int
descendants(pid_t root, int children_only, struct pidlist *out,
    u_int *nchildren)
{
	struct pidlist pids = { 0 }, parents = { 0 };
	size_t i, j;
	int rv = -1;

	*nchildren = 0;
	if (all_processes(&pids, &parents) == -1)
		goto done;
	for (i = 0; i < pids.n; i++)
		if (parents.pids[i] == root) {
			if (pidlist_add(out, pids.pids[i]) == -1)
				goto done;
			(*nchildren)++;
		}
	if (!children_only)
		for (j = 0; j < out->n; j++)
			for (i = 0; i < pids.n; i++)
				if (parents.pids[i] == out->pids[j] &&
				    pidlist_add(out, pids.pids[i]) == -1)
					goto done;
	rv = 0;
done:
	free(pids.pids);
	free(parents.pids);
	return (rv);
}
#endif /* __linux__ */

#ifdef __APPLE__
static int
descendants(pid_t root, int children_only, struct pidlist *out,
    u_int *nchildren)
{
	pid_t buf[4096];
	size_t j, first;
	int i, n;

	*nchildren = 0;
	n = proc_listchildpids(root, buf, sizeof(buf));
	if (n < 0)
		return (-1);
	for (i = 0; i < n; i++) {
		if (pidlist_add(out, buf[i]) == -1)
			return (-1);
		(*nchildren)++;
	}
	if (children_only)
		return (0);
	for (j = 0; j < out->n; j++) {
		first = out->n;
		n = proc_listchildpids(out->pids[j], buf, sizeof(buf));
		for (i = 0; i < n; i++)
			if (pidlist_add(out, buf[i]) == -1)
				return (-1);
		(void)first;
	}
	return (0);
}
#endif /* __APPLE__ */

#if defined(__NetBSD__) || defined(__OpenBSD__)
#include <sys/sysctl.h>
#include <sys/user.h>

struct kinfo_proc *mkfb_kinfo_procs(int, int, size_t *);

/*
 * The descendants of root, from the table of processes: its children,
 * then theirs, breadth first.
 */
static int
descendants(pid_t root, int children_only, struct pidlist *out,
    u_int *nchildren)
{
	struct kinfo_proc *kp;
	size_t i, j, n;
	pid_t parent;

	*nchildren = 0;
	if ((kp = mkfb_kinfo_procs(KERN_PROC_PROC, 0, &n)) == NULL)
		return (-1);
	for (j = 0, parent = root;; parent = out->pids[j++]) {
		for (i = 0; i < n; i++) {
			if (kp[i].ki_ppid != parent || kp[i].ki_pid == root)
				continue;
			if (pidlist_add(out, kp[i].ki_pid) == -1) {
				free(kp);
				return (-1);
			}
			if (parent == root)
				(*nchildren)++;
		}
		if (children_only || j >= out->n)
			break;
	}
	free(kp);
	return (0);
}
#endif /* __NetBSD__ || __OpenBSD__ */

static int
reap_kill(struct procctl_reaper_kill *rk)
{
	struct pidlist l = { 0 };
	u_int nchildren;
	size_t i;
	pid_t root;
	int error = 0;

	if ((rk->rk_flags & ~(REAPER_KILL_CHILDREN | REAPER_KILL_SUBTREE))
	    != 0 || (rk->rk_flags & REAPER_KILL_CHILDREN &&
	    rk->rk_flags & REAPER_KILL_SUBTREE)) {
		errno = EINVAL;
		return (-1);
	}
	root = getpid();
	if (rk->rk_flags & REAPER_KILL_SUBTREE)
		root = rk->rk_subtree;
	if (descendants(root, (rk->rk_flags & REAPER_KILL_CHILDREN) != 0,
	    &l, &nchildren) == -1) {
		free(l.pids);
		return (-1);
	}
	rk->rk_killed = 0;
	rk->rk_fpid = -1;
	for (i = 0; i < l.n; i++) {
		if (kill(l.pids[i], rk->rk_sig) == 0)
			rk->rk_killed++;
		else if (errno != ESRCH && error == 0) {
			error = errno;
			rk->rk_fpid = l.pids[i];
		}
	}
	free(l.pids);
	if (error != 0) {
		errno = error;
		return (-1);
	}
	if (rk->rk_killed == 0) {
		errno = ESRCH;
		return (-1);
	}
	return (0);
}

static int
reap_status(struct procctl_reaper_status *rs)
{
	struct pidlist l = { 0 };
	u_int nchildren;

	memset(rs, 0, sizeof(*rs));
	if (descendants(getpid(), 0, &l, &nchildren) == -1) {
		free(l.pids);
		return (-1);
	}
	rs->rs_flags = REAPER_STATUS_OWNED;
	rs->rs_children = nchildren;
	rs->rs_descendants = (u_int)l.n;
	rs->rs_reaper = getpid();
	rs->rs_pid = l.n > 0 ? l.pids[0] : -1;
	free(l.pids);
	return (0);
}

int
procctl(int idtype, id_t id, int cmd, void *data)
{
	if (idtype != P_PID || (id != 0 && (pid_t)id != getpid())) {
		errno = EINVAL;
		return (-1);
	}
	switch (cmd) {
	case PROC_REAP_ACQUIRE:
#ifdef __linux__
		return (prctl(PR_SET_CHILD_SUBREAPER, 1, 0, 0, 0));
#else
		return (0);
#endif
	case PROC_REAP_RELEASE:
#ifdef __linux__
		return (prctl(PR_SET_CHILD_SUBREAPER, 0, 0, 0, 0));
#else
		return (0);
#endif
	case PROC_REAP_STATUS:
		return (reap_status(data));
	case PROC_REAP_KILL:
		return (reap_kill(data));
	case PROC_NO_NEW_PRIVS_CTL:
		/* As FreeBSD's kernel: it can be set, never cleared. */
		if (*(int *)data != PROC_NO_NEW_PRIVS_ENABLE) {
			errno = EINVAL;
			return (-1);
		}
#ifdef __linux__
		return (prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0));
#else
		errno = ENOSYS;
		return (-1);
#endif
	case PROC_NO_NEW_PRIVS_STATUS:
#ifdef __linux__
		{
			int r;

			if ((r = prctl(PR_GET_NO_NEW_PRIVS, 0, 0, 0, 0)) == -1)
				return (-1);
			*(int *)data = r ? PROC_NO_NEW_PRIVS_ENABLE :
			    PROC_NO_NEW_PRIVS_DISABLE;
			return (0);
		}
#else
		*(int *)data = PROC_NO_NEW_PRIVS_DISABLE;
		return (0);
#endif
	default:
		errno = EINVAL;
		return (-1);
	}
}
