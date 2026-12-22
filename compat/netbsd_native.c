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
 * mkfreebase: NetBSD's process table and counters, read through its
 * own sysctl nodes (kern.proc2, kern.proc_args, kern.cp_time,
 * vm.uvmexp2 and others) into the plain structures of
 * compat/bsd_native.h.  Compiled with MKFB_NATIVE, so that the
 * compatibility headers give NetBSD's <sys/sysctl.h> and <sys/proc.h>
 * (compat/include/netbsd/sys/sysctl.h).
 */
#ifdef __NetBSD__

#include <sys/param.h>
#include <sys/types.h>
#include <sys/sysctl.h>
#include <sys/proc.h>
#include <sys/lwp.h>
#include <sys/resource.h>
#include <sys/sched.h>
#include <sys/swap.h>
#include <sys/time.h>
#include <uvm/uvm_extern.h>

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "bsd_native.h"

#define	COPY(d, s)	(void)strlcpy((d), (s), sizeof(d))

/*
 * The kernel reports nice values above its own NZERO, 20.  The macro
 * cannot be used for it: compat/include/common/limits.h gives the
 * programs FreeBSD's, which is 0.
 */
#define	HOST_NZERO	20

static void
fill(const struct kinfo_proc2 *p, struct mkfb_bsd_proc *np)
{
	int i;

	memset(np, 0, sizeof(*np));
	np->pid = p->p_pid;
	np->ppid = p->p_ppid;
	np->pgid = p->p__pgid;
	np->sid = p->p_sid;
	np->tpgid = p->p_tpgid;
	np->uid = p->p_uid;
	np->ruid = p->p_ruid;
	np->svuid = p->p_svuid;
	np->gid = p->p_gid;
	np->rgid = p->p_rgid;
	np->svgid = p->p_svgid;
	np->ngroups = p->p_ngroups < MKFB_BSD_NGROUPS ? p->p_ngroups :
	    MKFB_BSD_NGROUPS;
	for (i = 0; i < np->ngroups; i++)
		np->groups[i] = p->p_groups[i];
	np->tdev = p->p_tdev == (uint32_t)NODEV ? UINT64_MAX :
	    (uint64_t)p->p_tdev;
	if ((p->p_flag & P_CONTROLT) != 0)
		np->flags |= MKFB_BSD_CTTY;
	if ((p->p_flag & P_PPWAIT) != 0)
		np->flags |= MKFB_BSD_PPWAIT;
	if ((p->p_flag & P_SYSTEM) != 0)
		np->flags |= MKFB_BSD_SYSTEM;
	if ((p->p_flag & P_TRACED) != 0)
		np->flags |= MKFB_BSD_TRACED;
	if ((p->p_flag & P_WEXIT) != 0)
		np->flags |= MKFB_BSD_WEXIT;
	if ((p->p_flag & P_SUGID) != 0)
		np->flags |= MKFB_BSD_SUGID;
	/*
	 * NetBSD keeps a process SACTIVE while it lives; its threads say
	 * whether it runs: one on a processor or runnable is running.
	 */
	switch (p->p_realstat) {
	case SIDL:
		np->state = MKFB_BSD_IDL;
		break;
	case SSTOP:
		np->state = MKFB_BSD_STOP;
		break;
	case SZOMB:
	case SDEAD:
	case SDYING:
		np->state = MKFB_BSD_ZOMB;
		break;
	default:
		np->state = p->p_stat == LSRUN || p->p_stat == LSONPROC ?
		    MKFB_BSD_RUN : MKFB_BSD_SLEEP;
		break;
	}
	np->nice = p->p_nice - HOST_NZERO;
	np->jobc = p->p_jobc;
	np->cpuid = (int)p->p_cpuid;
	np->nlwps = (int)p->p_nlwps;
	COPY(np->comm, p->p_comm);
	COPY(np->wmesg, p->p_wmesg);
	COPY(np->login, p->p_login);
	COPY(np->emul, p->p_ename);
	np->start_sec = (int64_t)p->p_ustart_sec;
	np->start_usec = (int32_t)p->p_ustart_usec;
	/* A count of pages in 32 bits; not to be extended with a sign. */
	np->vsize = (uint64_t)(uint32_t)p->p_vm_vsize *
	    (uint64_t)getpagesize();
	np->rss = (uint64_t)p->p_vm_rssize;
	np->tsize = (uint64_t)p->p_vm_tsize;
	np->dsize = (uint64_t)p->p_vm_dsize;
	np->ssize = (uint64_t)p->p_vm_ssize;
	np->utime_sec = (int64_t)p->p_uutime_sec;
	np->utime_usec = (int32_t)p->p_uutime_usec;
	np->stime_sec = (int64_t)p->p_ustime_sec;
	np->stime_usec = (int32_t)p->p_ustime_usec;
	np->rtime_sec = (int64_t)p->p_rtime_sec;
	np->rtime_usec = (int32_t)p->p_rtime_usec;
	np->minflt = p->p_uru_minflt;
	np->majflt = p->p_uru_majflt;
	np->nvcsw = p->p_uru_nvcsw;
	np->nivcsw = p->p_uru_nivcsw;
	np->inblock = p->p_uru_inblock;
	np->oublock = p->p_uru_oublock;
	np->msgsnd = p->p_uru_msgsnd;
	np->msgrcv = p->p_uru_msgrcv;
	np->nsignals = p->p_uru_nsignals;
	np->nswap = p->p_uru_nswap;
	np->maxrss = p->p_uru_maxrss;
	np->pctcpu = p->p_pctcpu;
	np->slptime = p->p_slptime;
	np->swtime = p->p_swtime;
	np->estcpu = p->p_estcpu;
	memcpy(np->siglist, &p->p_siglist, sizeof(np->siglist));
	memcpy(np->sigmask, &p->p_sigmask, sizeof(np->sigmask));
	memcpy(np->sigignore, &p->p_sigignore, sizeof(np->sigignore));
	memcpy(np->sigcatch, &p->p_sigcatch, sizeof(np->sigcatch));
}

int
mkfb_bsd_procs(int pid, struct mkfb_bsd_proc **pp, size_t *countp)
{
	int mib[6] = { CTL_KERN, KERN_PROC2, KERN_PROC_ALL, 0,
	    sizeof(struct kinfo_proc2), 0 };
	struct kinfo_proc2 *kp = NULL;
	struct mkfb_bsd_proc *np;
	size_t len, n, i;
	int tries;

	if (pid > 0) {
		mib[2] = KERN_PROC_PID;
		mib[3] = pid;
	}
	for (tries = 0; tries < 8; tries++) {
		if (sysctl(mib, 6, NULL, &len, NULL, 0) == -1) {
			free(kp);
			return (-1);
		}
		len += len / 8 + sizeof(*kp);
		free(kp);
		if ((kp = malloc(len)) == NULL)
			return (-1);
		mib[5] = (int)(len / sizeof(*kp));
		if (sysctl(mib, 6, kp, &len, NULL, 0) == 0)
			break;
		if (errno != ENOMEM) {
			free(kp);
			return (-1);
		}
	}
	if (tries == 8) {
		/* The table grew each time; the buffer is not filled. */
		free(kp);
		errno = ENOMEM;
		return (-1);
	}
	n = len / sizeof(*kp);
	if ((np = calloc(n + 1, sizeof(*np))) == NULL) {
		free(kp);
		return (-1);
	}
	for (i = 0; i < n; i++)
		fill(&kp[i], &np[i]);
	free(kp);
	*pp = np;
	*countp = n;
	return (0);
}

char *
mkfb_bsd_procargs(int pid, int env, size_t *lenp)
{
	int mib[4] = { CTL_KERN, KERN_PROC_ARGS, pid,
	    env ? KERN_PROC_ENV : KERN_PROC_ARGV };
	char *buf;
	size_t len;

	if (sysctl(mib, 4, NULL, &len, NULL, 0) == -1)
		return (NULL);
	if ((buf = malloc(len + 1)) == NULL)
		return (NULL);
	if (sysctl(mib, 4, buf, &len, NULL, 0) == -1) {
		free(buf);
		return (NULL);
	}
	buf[len] = '\0';
	*lenp = len;
	return (buf);
}

/*
 * The names of the file system types, separated by spaces.  The node
 * is made when the kernel starts and has no fixed number, so it is
 * found by name.
 */
char *
mkfb_bsd_fstypes(void)
{
	char *list;
	size_t len;

	if (sysctlbyname("vfs.generic.fstypes", NULL, &len, NULL, 0) == -1 ||
	    (list = malloc(len + 1)) == NULL)
		return (NULL);
	if (sysctlbyname("vfs.generic.fstypes", list, &len, NULL, 0) == -1) {
		free(list);
		return (NULL);
	}
	list[len] = '\0';
	return (list);
}

/* The processor architecture, uname(1)'s -p: the host's own name. */
const char *
mkfb_bsd_machine_arch(void)
{
	return (MACHINE_ARCH);
}

int
mkfb_bsd_pathname(int pid, char *buf, size_t size)
{
	int mib[4] = { CTL_KERN, KERN_PROC_ARGS, pid, KERN_PROC_PATHNAME };
	size_t len = size;

	return (sysctl(mib, 4, buf, &len, NULL, 0));
}

int
mkfb_bsd_fscale(void)
{
	int mib[2] = { CTL_KERN, KERN_FSCALE }, v;
	size_t len = sizeof(v);

	return (sysctl(mib, 2, &v, &len, NULL, 0) == -1 ? 2048 : v);
}

int
mkfb_bsd_boottime(int64_t *sec, int32_t *usec)
{
	int mib[2] = { CTL_KERN, KERN_BOOTTIME };
	struct timespec ts;
	size_t len = sizeof(ts);

	if (sysctl(mib, 2, &ts, &len, NULL, 0) == -1)
		return (-1);
	*sec = (int64_t)ts.tv_sec;
	*usec = (int32_t)(ts.tv_nsec / 1000);
	return (0);
}

int
mkfb_bsd_clockrate(int *hz, int *tick, int *stathz, int *profhz)
{
	int mib[2] = { CTL_KERN, KERN_CLOCKRATE };
	struct clockinfo ci;
	size_t len = sizeof(ci);

	if (sysctl(mib, 2, &ci, &len, NULL, 0) == -1)
		return (-1);
	*hz = ci.hz;
	*tick = ci.tick;
	*stathz = ci.stathz;
	*profhz = ci.profhz;
	return (0);
}

/*
 * kern.cp_time: the totals of all processors, or one processor's with a
 * third name, as unsigned 64-bit counters in FreeBSD's order (CP_USER,
 * CP_NICE, CP_SYS, CP_INTR, CP_IDLE).
 */
int
mkfb_bsd_cptime(long *times, int ncpu, int total)
{
	int mib[3] = { CTL_KERN, KERN_CP_TIME, 0 };
	uint64_t t[CPUSTATES];
	size_t len;
	int cpu, i;

	if (total) {
		len = sizeof(t);
		if (sysctl(mib, 2, t, &len, NULL, 0) == -1)
			return (-1);
		for (i = 0; i < CPUSTATES; i++)
			times[i] = (long)t[i];
		return (0);
	}
	for (cpu = 0; cpu < ncpu; cpu++) {
		mib[2] = cpu;
		len = sizeof(t);
		if (sysctl(mib, 3, t, &len, NULL, 0) == -1)
			memset(t, 0, sizeof(t));
		for (i = 0; i < CPUSTATES; i++)
			times[cpu * CPUSTATES + i] = (long)t[i];
	}
	return (0);
}

int
mkfb_bsd_vm(struct mkfb_bsd_vm *v)
{
	int mib[2] = { CTL_VM, VM_UVMEXP2 };
	struct uvmexp_sysctl u;
	size_t len = sizeof(u);

	if (sysctl(mib, 2, &u, &len, NULL, 0) == -1)
		return (-1);
	memset(v, 0, sizeof(*v));
	v->pagesize = (uint64_t)u.pagesize;
	v->npages = (uint64_t)u.npages;
	v->free = (uint64_t)u.free;
	v->active = (uint64_t)u.active;
	v->inactive = (uint64_t)u.inactive;
	v->wired = (uint64_t)u.wired;
	v->swapins = (uint64_t)u.swapins;
	v->swapouts = (uint64_t)u.swapouts;
	v->pageins = (uint64_t)u.pageins;
	v->pgswapin = (uint64_t)u.pgswapin;
	v->pgswapout = (uint64_t)u.pgswapout;
	v->faults = (uint64_t)u.faults;
	v->intrs = (uint64_t)u.intrs;
	v->swtch = (uint64_t)u.swtch;
	v->softs = (uint64_t)u.softs;
	v->syscalls = (uint64_t)u.syscalls;
	v->forks = (uint64_t)u.forks;
	return (0);
}

int
mkfb_bsd_loadavg(uint32_t *ld, long *fscale)
{
	int mib[2] = { CTL_VM, VM_LOADAVG };
	struct loadavg la;
	size_t len = sizeof(la);

	if (sysctl(mib, 2, &la, &len, NULL, 0) == -1)
		return (-1);
	ld[0] = la.ldavg[0];
	ld[1] = la.ldavg[1];
	ld[2] = la.ldavg[2];
	*fscale = la.fscale;
	return (0);
}

int
mkfb_bsd_swap(uint64_t *total, uint64_t *used, int *ndev)
{
	struct swapent *se;
	int i, n, bpp;

	*total = *used = 0;
	*ndev = 0;
	if ((n = swapctl(SWAP_NSWAP, NULL, 0)) <= 0)
		return (n);
	if ((se = calloc((size_t)n, sizeof(*se))) == NULL)
		return (-1);
	if ((n = swapctl(SWAP_STATS, se, n)) == -1) {
		free(se);
		return (-1);
	}
	/* se_nblks and se_inuse count DEV_BSIZE blocks. */
	bpp = getpagesize() / DEV_BSIZE;
	for (i = 0; i < n; i++) {
		*total += (uint64_t)se[i].se_nblks / (uint64_t)bpp;
		*used += (uint64_t)se[i].se_inuse / (uint64_t)bpp;
	}
	*ndev = n;
	free(se);
	return (0);
}

int
mkfb_bsd_physmem(int64_t *bytes)
{
	int mib[2] = { CTL_HW, HW_PHYSMEM64 };
	size_t len = sizeof(*bytes);

	return (sysctl(mib, 2, bytes, &len, NULL, 0));
}

#endif /* __NetBSD__ */
