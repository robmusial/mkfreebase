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
 * mkfreebase: OpenBSD's process table, counters and mounted file
 * systems, read through its own sysctl nodes (kern.proc, kern.cp_time,
 * vm.uvmexp and others) and getfsstat(2) into the plain structures of
 * compat/bsd_native.h.  Compiled with MKFB_NATIVE, so that the
 * compatibility headers give OpenBSD's <sys/sysctl.h>, <sys/proc.h>
 * and <sys/mount.h> (compat/include/openbsd).
 */
#ifdef __OpenBSD__

#include <sys/param.h>
#include <sys/types.h>
#include <sys/mount.h>
#include <sys/proc.h>
#include <sys/resource.h>
#include <sys/sched.h>
#include <sys/swap.h>
#include <sys/sysctl.h>
#include <sys/time.h>
#include <uvm/uvmexp.h>

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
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
fill(const struct kinfo_proc *p, struct mkfb_bsd_proc *np, time_t now)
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
	if ((p->p_psflags & PS_CONTROLT) != 0)
		np->flags |= MKFB_BSD_CTTY;
	if ((p->p_psflags & PS_PPWAIT) != 0)
		np->flags |= MKFB_BSD_PPWAIT;
	if ((p->p_psflags & PS_SYSTEM) != 0)
		np->flags |= MKFB_BSD_SYSTEM;
	if ((p->p_psflags & PS_TRACED) != 0)
		np->flags |= MKFB_BSD_TRACED;
	if ((p->p_psflags & PS_EXITING) != 0)
		np->flags |= MKFB_BSD_WEXIT;
	if ((p->p_psflags & PS_SUGID) != 0)
		np->flags |= MKFB_BSD_SUGID;
	/* OpenBSD's state is its main thread's; a zombie has PS_ZOMBIE. */
	if ((p->p_psflags & PS_ZOMBIE) != 0)
		np->state = MKFB_BSD_ZOMB;
	else
		switch (p->p_stat) {
		case SIDL:
			np->state = MKFB_BSD_IDL;
			break;
		case SRUN:
		case SONPROC:
			np->state = MKFB_BSD_RUN;
			break;
		case SSTOP:
			np->state = MKFB_BSD_STOP;
			break;
		case SZOMB:
		case SDEAD:
			np->state = MKFB_BSD_ZOMB;
			break;
		default:
			np->state = MKFB_BSD_SLEEP;
			break;
		}
	np->nice = p->p_nice - HOST_NZERO;
	np->jobc = p->p_jobc;
	np->cpuid = (int)p->p_cpuid;
	np->nlwps = 1;
	COPY(np->comm, p->p_comm);
	COPY(np->wmesg, p->p_wmesg);
	COPY(np->login, p->p_login);
	COPY(np->emul, p->p_emul);
	np->start_sec = (int64_t)p->p_ustart_sec;
	np->start_usec = (int32_t)p->p_ustart_usec;
	np->vsize = (uint64_t)p->p_vm_map_size;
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
	/*
	 * OpenBSD no longer counts the time in core, which FreeBSD's
	 * ps(1) and top(1) need above 0 to show a share of the
	 * processor: the age of the process, as on Linux and macOS.
	 */
	np->swtime = now > (time_t)p->p_ustart_sec ?
	    (uint32_t)(now - (time_t)p->p_ustart_sec) : 1;
	np->estcpu = p->p_estcpu;
	/* OpenBSD's signal sets are 32 bits, FreeBSD's first word. */
	np->siglist[0] = (uint32_t)p->p_siglist;
	np->sigmask[0] = p->p_sigmask;
	np->sigignore[0] = p->p_sigignore;
	np->sigcatch[0] = p->p_sigcatch;
}

int
mkfb_bsd_procs(int pid, struct mkfb_bsd_proc **pp, size_t *countp)
{
	/*
	 * KERN_PROC_ALL leaves the kernel's own threads out, which
	 * FreeBSD lists as processes; KERN_PROC_KTHREAD has them too.
	 */
	int mib[6] = { CTL_KERN, KERN_PROC, KERN_PROC_KTHREAD, 0,
	    sizeof(struct kinfo_proc), 0 };
	struct kinfo_proc *kp = NULL;
	struct mkfb_bsd_proc *np;
	size_t len, n, i;
	time_t now;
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
	now = time(NULL);
	for (i = 0; i < n; i++)
		fill(&kp[i], &np[i], now);
	free(kp);
	*pp = np;
	*countp = n;
	return (0);
}

/*
 * kern.proc_args gives an array of pointers into the same buffer,
 * ending with NULL, followed by the strings; they are returned one
 * after the other, each with its NUL, as NetBSD's node gives them.
 */
char *
mkfb_bsd_procargs(int pid, int env, size_t *lenp)
{
	int mib[4] = { CTL_KERN, KERN_PROC_ARGS, pid,
	    env ? KERN_PROC_ENV : KERN_PROC_ARGV };
	char **vec, *buf, *p;
	size_t len, total, n;
	int i;

	len = 64 * 1024;
	for (;;) {
		if ((vec = malloc(len)) == NULL)
			return (NULL);
		if (sysctl(mib, 4, vec, &len, NULL, 0) == 0)
			break;
		free(vec);
		if (errno != ENOMEM || len >= 64 * 1024 * 1024)
			return (NULL);
		len *= 2;
	}
	total = 0;
	for (i = 0; vec[i] != NULL; i++)
		total += strlen(vec[i]) + 1;
	if ((buf = malloc(total + 1)) == NULL) {
		free(vec);
		return (NULL);
	}
	p = buf;
	for (i = 0; vec[i] != NULL; i++) {
		n = strlen(vec[i]) + 1;
		memcpy(p, vec[i], n);
		p += n;
	}
	*p = '\0';
	free(vec);
	*lenp = total;
	return (buf);
}

/* The processor architecture, uname(1)'s -p: the host's own name. */
const char *
mkfb_bsd_machine_arch(void)
{
	return (MACHINE_ARCH);
}

/* OpenBSD does not record the path of a process's executable. */
int
mkfb_bsd_pathname(int pid, char *buf, size_t size)
{
	(void)pid;
	(void)buf;
	(void)size;
	errno = ENOENT;
	return (-1);
}

int
mkfb_bsd_fscale(void)
{
	return (FSCALE);
}

int
mkfb_bsd_boottime(int64_t *sec, int32_t *usec)
{
	int mib[2] = { CTL_KERN, KERN_BOOTTIME };
	struct timeval tv;
	size_t len = sizeof(tv);

	if (sysctl(mib, 2, &tv, &len, NULL, 0) == -1)
		return (-1);
	*sec = (int64_t)tv.tv_sec;
	*usec = (int32_t)tv.tv_usec;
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
 * OpenBSD counts six states (user, nice, sys, spin, intr, idle);
 * FreeBSD five, in that order without spin, which is time in the
 * kernel and is added to sys.
 */
static void
cpstates(const uint64_t *t, long *out)
{
	out[0] = (long)t[CP_USER];
	out[1] = (long)t[CP_NICE];
	out[2] = (long)(t[CP_SYS] + t[CP_SPIN]);
	out[3] = (long)t[CP_INTR];
	out[4] = (long)t[CP_IDLE];
}

int
mkfb_bsd_cptime(long *times, int ncpu, int total)
{
	int mib[3] = { CTL_KERN, KERN_CPTIME, 0 };
	long lt[CPUSTATES];
	uint64_t t[CPUSTATES];
	size_t len;
	int cpu, i;

	if (total) {
		len = sizeof(lt);
		if (sysctl(mib, 2, lt, &len, NULL, 0) == -1)
			return (-1);
		for (i = 0; i < CPUSTATES; i++)
			t[i] = (uint64_t)lt[i];
		cpstates(t, times);
		return (0);
	}
	mib[1] = KERN_CPTIME2;
	for (cpu = 0; cpu < ncpu; cpu++) {
		mib[2] = cpu;
		len = sizeof(t);
		if (sysctl(mib, 3, t, &len, NULL, 0) == -1)
			memset(t, 0, sizeof(t));
		cpstates(t, &times[cpu * 5]);
	}
	return (0);
}

int
mkfb_bsd_vm(struct mkfb_bsd_vm *v)
{
	int mib[2] = { CTL_VM, VM_UVMEXP };
	struct uvmexp u;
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

/* OpenBSD's mount flags and FreeBSD's values of the same flags. */
static const struct {
	uint32_t	ob;
	uint64_t	fb;
} flagmap[] = {
	{ MNT_RDONLY,		0x0000000000000001ULL },
	{ MNT_SYNCHRONOUS,	0x0000000000000002ULL },
	{ MNT_NOEXEC,		0x0000000000000004ULL },
	{ MNT_NOSUID,		0x0000000000000008ULL },
	{ MNT_ASYNC,		0x0000000000000040ULL },
	{ MNT_EXRDONLY,		0x0000000000000080ULL },
	{ MNT_EXPORTED,		0x0000000000000100ULL },
	{ MNT_DEFEXPORTED,	0x0000000000000200ULL },
	{ MNT_EXPORTANON,	0x0000000000000400ULL },
	{ MNT_LOCAL,		0x0000000000001000ULL },
	{ MNT_QUOTA,		0x0000000000002000ULL },
	{ MNT_ROOTFS,		0x0000000000004000ULL },
	{ MNT_NOATIME,		0x0000000010000000ULL },
	{ MNT_SOFTDEP,		0x0000000000200000ULL },
};

static void
fsfill(const struct statfs *sf, struct mkfb_bsd_fs *f)
{
	size_t i;

	memset(f, 0, sizeof(*f));
	for (i = 0; i < sizeof(flagmap) / sizeof(flagmap[0]); i++)
		if (sf->f_flags & flagmap[i].ob)
			f->flags |= flagmap[i].fb;
	f->bsize = sf->f_bsize;
	f->iosize = sf->f_iosize;
	f->blocks = sf->f_blocks;
	f->bfree = sf->f_bfree;
	f->bavail = sf->f_bavail;
	f->files = sf->f_files;
	f->ffree = (int64_t)sf->f_ffree;
	f->syncwrites = sf->f_syncwrites;
	f->asyncwrites = sf->f_asyncwrites;
	f->syncreads = sf->f_syncreads;
	f->asyncreads = sf->f_asyncreads;
	memcpy(f->fsid, &sf->f_fsid, sizeof(f->fsid));
	f->namemax = sf->f_namemax;
	f->owner = sf->f_owner;
	COPY(f->fstypename, sf->f_fstypename);
	COPY(f->mntfromname, sf->f_mntfromname);
	COPY(f->mntonname, sf->f_mntonname);
}

int
mkfb_bsd_statfs(const char *path, int fd, struct mkfb_bsd_fs *f)
{
	struct statfs sf;

	if ((path != NULL ? statfs(path, &sf) : fstatfs(fd, &sf)) == -1)
		return (-1);
	fsfill(&sf, f);
	return (0);
}

int
mkfb_bsd_getfsstat(struct mkfb_bsd_fs *f, int n, int wait)
{
	struct statfs *sf;
	int i, got;

	got = getfsstat(NULL, 0, MNT_NOWAIT);
	if (got == -1 || f == NULL)
		return (got);
	if ((sf = calloc((size_t)got + 1, sizeof(*sf))) == NULL)
		return (-1);
	got = getfsstat(sf, (got + 1) * sizeof(*sf),
	    wait ? MNT_WAIT : MNT_NOWAIT);
	for (i = 0; i < got && i < n; i++)
		fsfill(&sf[i], &f[i]);
	free(sf);
	return (got == -1 ? -1 : i);
}

/*
 * vfs.generic.conf.<n> for each type number up to
 * vfs.generic.maxtypenum.  Returns 1 with the type's name, number,
 * reference count and whether it is a network file system (NFS, the
 * only one OpenBSD has), 0 past the last, -1 on error; a number
 * without a file system gives an empty name, which the caller skips.
 */
int
mkfb_bsd_vfsconf(int i, char *name, size_t size, int *refcount,
    int *network)
{
	int mib[4] = { CTL_VFS, VFS_GENERIC, VFS_MAXTYPENUM, 0 };
	struct vfsconf vfc;
	size_t len;
	int max;

	len = sizeof(max);
	if (sysctl(mib, 3, &max, &len, NULL, 0) == -1)
		return (-1);
	if (i > max)
		return (0);
	mib[2] = VFS_CONF;
	mib[3] = i;
	len = sizeof(vfc);
	if (sysctl(mib, 4, &vfc, &len, NULL, 0) == -1) {
		name[0] = '\0';
		return (errno == EOPNOTSUPP || errno == ENOENT ? 1 : -1);
	}
	(void)strlcpy(name, vfc.vfc_name, size);
	*refcount = (int)vfc.vfc_refcount;
	*network = strcmp(vfc.vfc_name, "nfs") == 0;
	return (1);
}

#endif /* __OpenBSD__ */
