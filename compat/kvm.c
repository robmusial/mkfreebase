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
 * The part of FreeBSD's libkvm(3) that reads processes on the running
 * system, as FreeBSD's does when it is given no kernel image or memory
 * file, or /dev/null for them: kvm_openfiles(3), kvm_open(3),
 * kvm_getprocs(3), kvm_getargv(3), kvm_getenvv(3), kvm_geterr(3),
 * kvm_close(3), and kvm_getswapinfo(3).  The processes come from
 * compat/kinfo_proc.c.  A kernel image or a crash dump in FreeBSD's
 * format cannot be read here: kvm_openfiles(3) refuses one, with the
 * message FreeBSD's libkvm gives for a file it cannot open.
 */
#include <sys/types.h>
#include <sys/sysctl.h>
#include <sys/user.h>

#include <errno.h>
#include <fcntl.h>
#include <kvm.h>
#include <paths.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* compat/vmstats.c */
int	mkfb_swapinfo(u_int *, u_int *, int *);

#ifndef _POSIX2_LINE_MAX
#define	_POSIX2_LINE_MAX	2048
#endif

struct __kvm {
	char			 errbuf[_POSIX2_LINE_MAX];
	struct kinfo_proc	*procs;
	char			**argv;
	char			**envv;
};

static kvm_t *
kopen(const char *uf, const char *mf, char *errout, const char *prefix)
{
	kvm_t *kd;

	(void)uf;
	if (mf != NULL && strcmp(mf, _PATH_DEVNULL) != 0) {
		if (errout != NULL)
			(void)snprintf(errout, _POSIX2_LINE_MAX,
			    "%s%s%s: %s", prefix != NULL ? prefix : "",
			    prefix != NULL ? ": " : "", mf,
			    "kernel memory images are not supported");
		errno = EOPNOTSUPP;
		return (NULL);
	}
	if ((kd = calloc(1, sizeof(*kd))) == NULL) {
		if (errout != NULL)
			(void)snprintf(errout, _POSIX2_LINE_MAX, "%s",
			    strerror(errno));
		return (NULL);
	}
	return (kd);
}

kvm_t *
kvm_openfiles(const char *uf, const char *mf, const char *sf, int flag,
    char *errout)
{

	(void)sf;
	(void)flag;
	return (kopen(uf, mf, errout, NULL));
}

kvm_t *
kvm_open(const char *uf, const char *mf, const char *sf, int flag,
    const char *errstr)
{
	char errbuf[_POSIX2_LINE_MAX];
	kvm_t *kd;

	(void)sf;
	(void)flag;
	if ((kd = kopen(uf, mf, errbuf, NULL)) == NULL && errstr != NULL)
		(void)fprintf(stderr, "%s: %s\n", errstr, errbuf);
	return (kd);
}

int
kvm_close(kvm_t *kd)
{

	if (kd == NULL)
		return (0);
	free(kd->procs);
	free(kd->argv);
	free(kd->envv);
	free(kd);
	return (0);
}

char *
kvm_geterr(kvm_t *kd)
{

	return (kd->errbuf);
}

struct kinfo_proc *
kvm_getprocs(kvm_t *kd, int op, int arg, int *cnt)
{
	size_t n;
	int serrno;

	free(kd->procs);
	kd->procs = mkfb_kinfo_procs(op, arg, &n);
	/* As FreeBSD's sysctl: a process asked for by ID must exist. */
	if (kd->procs != NULL && n == 0 &&
	    (op & ~KERN_PROC_INC_THREAD) == KERN_PROC_PID) {
		free(kd->procs);
		kd->procs = NULL;
		errno = ESRCH;
	}
	if (kd->procs == NULL) {
		serrno = errno;
		(void)snprintf(kd->errbuf, sizeof(kd->errbuf),
		    "kvm_getprocs: %s", strerror(serrno));
		*cnt = 0;
		errno = serrno;
		return (NULL);
	}
	*cnt = (int)n;
	return (kd->procs);
}

char **
kvm_getargv(kvm_t *kd, const struct kinfo_proc *kp, int nchr)
{

	free(kd->argv);
	kd->argv = mkfb_proc_strings(kp->ki_pid, KERN_PROC_ARGS, nchr);
	return (kd->argv);
}

char **
kvm_getenvv(kvm_t *kd, const struct kinfo_proc *kp, int nchr)
{

	free(kd->envv);
	kd->envv = mkfb_proc_strings(kp->ki_pid, KERN_PROC_ENV, nchr);
	return (kd->envv);
}

/*
 * The swap devices: none are reported; the total is the host's swap,
 * which neither host gives in FreeBSD's per-device form.
 */
int
kvm_getswapinfo(kvm_t *kd, struct kvm_swap *swap, int maxswap, int flags)
{
	u_int total, used;
	int n, ndev;

	(void)kd;
	(void)flags;
	if (maxswap <= 0)
		return (0);
	memset(swap, 0, sizeof(*swap) * (size_t)maxswap);
	if (mkfb_swapinfo(&total, &used, &ndev) == -1)
		return (-1);
	/*
	 * The host gives the swap space as one sum, reported as one
	 * device; as in FreeBSD's, the entry after the last device is
	 * the total, and the return value is the number of devices.
	 */
	n = 0;
	if (ndev > 0 && maxswap > 1) {
		(void)strlcpy(swap[0].ksw_devname, "swap",
		    sizeof(swap[0].ksw_devname));
		swap[0].ksw_total = total;
		swap[0].ksw_used = used;
		n = 1;
	}
	(void)strlcpy(swap[n].ksw_devname, "total",
	    sizeof(swap[n].ksw_devname));
	swap[n].ksw_total = total;
	swap[n].ksw_used = used;
	return (n);
}
