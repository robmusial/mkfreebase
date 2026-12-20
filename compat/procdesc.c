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
 * FreeBSD's process descriptors on top of process IDs
 * (compat/include/common/sys/procdesc.h).
 */
#include <sys/types.h>
#include <sys/wait.h>

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <stdlib.h>
#include <unistd.h>

#define	PD_CLOEXEC	0x00000002

struct __wrusage;

pid_t	mkfb_pdfork(int *, int);
int	mkfb_pdkill(int, int);
int	mkfb_pdgetpid(int, pid_t *);
int	mkfb_pdwait(int, int *, int, struct __wrusage *, siginfo_t *);
int	mkfb_posix_spawnattr_setprocdescp_np(const posix_spawnattr_t *,
	    int *, int);
int	mkfb_posix_spawn(pid_t *, const char *,
	    const posix_spawn_file_actions_t *, const posix_spawnattr_t *,
	    char *const [], char *const []);

/* The descriptors made, with their processes. */
struct pd {
	int		 fd;
	pid_t		 pid;
	struct pd	*next;
};
static struct pd *pds;

/* Spawn attributes that ask for a descriptor, and where to put it. */
struct sa {
	const posix_spawnattr_t	*attr;
	int			*fdp;
	int			 flags;
	struct sa		*next;
};
static struct sa *sas;

static int
pd_new(pid_t pid, int flags)
{
	struct pd *p;
	int fd;

	fd = open("/dev/null", O_RDONLY |
	    ((flags & PD_CLOEXEC) != 0 ? O_CLOEXEC : 0));
	if (fd == -1)
		return (-1);
	if ((p = malloc(sizeof(*p))) == NULL) {
		(void)close(fd);
		return (-1);
	}
	p->fd = fd;
	p->pid = pid;
	p->next = pds;
	pds = p;
	return (fd);
}

static struct pd *
pd_find(int fd)
{
	struct pd *p;

	for (p = pds; p != NULL; p = p->next)
		if (p->fd == fd)
			return (p);
	errno = EBADF;
	return (NULL);
}

static void
pd_forget(int fd)
{
	struct pd **pp, *p;

	for (pp = &pds; (p = *pp) != NULL; pp = &p->next)
		if (p->fd == fd) {
			*pp = p->next;
			free(p);
			return;
		}
}

pid_t
mkfb_pdfork(int *fdp, int flags)
{
	pid_t pid;
	int fd;

	if ((fd = pd_new(-1, flags)) == -1)
		return (-1);
	if ((pid = fork()) == -1) {
		pd_forget(fd);
		(void)close(fd);
		return (-1);
	}
	if (pid == 0) {
		*fdp = -1;
		return (0);
	}
	pd_find(fd)->pid = pid;
	*fdp = fd;
	return (pid);
}

int
mkfb_pdkill(int fd, int sig)
{
	struct pd *p;

	if ((p = pd_find(fd)) == NULL)
		return (-1);
	return (kill(p->pid, sig));
}

int
mkfb_pdgetpid(int fd, pid_t *pidp)
{
	struct pd *p;

	if ((p = pd_find(fd)) == NULL)
		return (-1);
	*pidp = p->pid;
	return (0);
}

/*
 * FreeBSD's pdwait(2) with the options of waitpid(2) that it shares
 * (WNOHANG; WEXITED is what waitpid(2) waits for).  The resource usage
 * and the signal information are not reported.
 */
int
mkfb_pdwait(int fd, int *status, int options, struct __wrusage *wru,
    siginfo_t *info)
{
	struct pd *p;
	pid_t r;

	(void)wru;
	(void)info;
	if ((p = pd_find(fd)) == NULL)
		return (-1);
	r = waitpid(p->pid, status, options & WNOHANG);
	if (r == -1)
		return (-1);
	if (r == p->pid)
		pd_forget(fd);
	return (0);
}

int
mkfb_posix_spawnattr_setprocdescp_np(const posix_spawnattr_t *attr,
    int *fdp, int flags)
{
	struct sa *s;

	for (s = sas; s != NULL; s = s->next)
		if (s->attr == attr)
			break;
	if (s == NULL) {
		if ((s = malloc(sizeof(*s))) == NULL)
			return (errno);
		s->attr = attr;
		s->next = sas;
		sas = s;
	}
	s->fdp = fdp;
	s->flags = flags;
	return (0);
}

#undef	posix_spawn

int
mkfb_posix_spawn(pid_t *pidp, const char *path,
    const posix_spawn_file_actions_t *fa, const posix_spawnattr_t *attr,
    char *const argv[], char *const envp[])
{
	struct sa *s;
	pid_t pid;
	int error, fd;

	for (s = sas; s != NULL && attr != NULL; s = s->next)
		if (s->attr == attr)
			break;
	if (attr == NULL)
		s = NULL;
	error = posix_spawn(&pid, path, fa, attr, argv, envp);
	if (error != 0)
		return (error);
	if (pidp != NULL)
		*pidp = pid;
	if (s != NULL && s->fdp != NULL) {
		if ((fd = pd_new(pid, s->flags)) == -1)
			return (errno);
		*s->fdp = fd;
	}
	return (0);
}
