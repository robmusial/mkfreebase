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
 * mkfreebase: what compat/netbsd_native.c and compat/openbsd_native.c
 * read from the host's own sysctl nodes and system calls, in plain C
 * types.  The compatibility headers give FreeBSD's <sys/sysctl.h>,
 * <sys/proc.h> and struct statfs, whose names the hosts' share with
 * other values and layouts, so the two are never seen together: the
 * native files see only the host's, the other sources of libmkfb only
 * FreeBSD's, and this header neither.
 */
#ifndef _MKFB_BSD_NATIVE_H_
#define	_MKFB_BSD_NATIVE_H_

#include <stddef.h>
#include <stdint.h>

/* A process's state, as FreeBSD's ps(1) shows it. */
#define	MKFB_BSD_IDL	1
#define	MKFB_BSD_RUN	2
#define	MKFB_BSD_SLEEP	3
#define	MKFB_BSD_STOP	4
#define	MKFB_BSD_ZOMB	5

/* Its flags. */
#define	MKFB_BSD_CTTY	0x01	/* has a controlling terminal */
#define	MKFB_BSD_PPWAIT	0x02	/* parent waits for exec or exit */
#define	MKFB_BSD_SYSTEM	0x04	/* kernel process */
#define	MKFB_BSD_TRACED	0x08	/* traced */
#define	MKFB_BSD_WEXIT	0x10	/* exiting */
#define	MKFB_BSD_SUGID	0x20	/* had set-id privileges */

#define	MKFB_BSD_NGROUPS	16

struct mkfb_bsd_proc {
	int32_t		pid, ppid, pgid, sid, tpgid;
	uint32_t	uid, ruid, svuid, gid, rgid, svgid;
	int		ngroups;
	uint32_t	groups[MKFB_BSD_NGROUPS];
	uint64_t	tdev;		/* UINT64_MAX: none */
	int		flags;		/* MKFB_BSD_ */
	int		state;		/* MKFB_BSD_ */
	int		nice;		/* -20 to 20 */
	int		jobc;
	int		cpuid;
	int		nlwps;
	char		comm[24];
	char		wmesg[9];
	char		login[33];
	char		emul[17];
	int64_t		start_sec;
	int32_t		start_usec;
	uint64_t	vsize;		/* bytes */
	uint64_t	rss;		/* pages */
	uint64_t	tsize, dsize, ssize;	/* pages */
	int64_t		utime_sec, stime_sec, rtime_sec;
	int32_t		utime_usec, stime_usec, rtime_usec;
	uint64_t	minflt, majflt, nvcsw, nivcsw, inblock, oublock;
	uint64_t	msgsnd, msgrcv, nsignals, nswap, maxrss;
	uint32_t	pctcpu;		/* scaled by fscale */
	uint32_t	slptime, swtime;
	uint64_t	estcpu;
	uint32_t	siglist[4], sigmask[4], sigignore[4], sigcatch[4];
};

/* The processes (all, or one PID): a malloc(3)ed array. */
int	mkfb_bsd_procs(int, struct mkfb_bsd_proc **, size_t *);
/*
 * A process's arguments (env 0) or environment (env 1): a malloc(3)ed
 * buffer of NUL-terminated strings, their total size in *lenp.
 */
char	*mkfb_bsd_procargs(int, int, size_t *);
/* The path of a process's executable. */
int	mkfb_bsd_pathname(int, char *, size_t);
/* The processor architecture (hw.machine_arch). */
const char *mkfb_bsd_machine_arch(void);
/* The scheduler's fixed-point scale (kern.fscale). */
int	mkfb_bsd_fscale(void);
/* The time of the last boot. */
int	mkfb_bsd_boottime(int64_t *, int32_t *);
/* The clock rates (kern.clockrate): hz, tick, stathz, profhz. */
int	mkfb_bsd_clockrate(int *, int *, int *, int *);
/* CPU ticks in FreeBSD's order (user, nice, sys, intr, idle). */
int	mkfb_bsd_cptime(long *, int, int);
/* Memory counters, in pages. */
struct mkfb_bsd_vm {
	uint64_t	pagesize, npages, free, active, inactive, wired;
	uint64_t	swapins, swapouts, pageins, pgswapin, pgswapout;
	uint64_t	faults, intrs, swtch, softs, syscalls, forks;
};
int	mkfb_bsd_vm(struct mkfb_bsd_vm *);
/* The load averages: the fixed-point values and their scale. */
int	mkfb_bsd_loadavg(uint32_t *, long *);
/* Swap space, in pages, and the number of swap devices. */
int	mkfb_bsd_swap(uint64_t *, uint64_t *, int *);
/* Physical memory in bytes (hw.physmem64). */
int	mkfb_bsd_physmem(int64_t *);

/*
 * OpenBSD's struct statfs, which has FreeBSD's name, read by
 * compat/openbsd_native.c.  The mount flags are FreeBSD's values.
 */
#define	MKFB_BSD_FSNAMELEN	16
#define	MKFB_BSD_MNAMELEN	1024
struct mkfb_bsd_fs {
	uint64_t	flags;
	uint64_t	bsize, iosize, blocks, bfree, files;
	int64_t		bavail, ffree;
	uint64_t	syncwrites, asyncwrites, syncreads, asyncreads;
	int32_t		fsid[2];
	uint32_t	namemax;
	uint32_t	owner;
	char		fstypename[MKFB_BSD_FSNAMELEN];
	char		mntfromname[MKFB_BSD_MNAMELEN];
	char		mntonname[MKFB_BSD_MNAMELEN];
};
/* statfs(2) of a path, or of a descriptor when the path is NULL. */
int	mkfb_bsd_statfs(const char *, int, struct mkfb_bsd_fs *);
/* getfsstat(2): the count with a NULL buffer; wait as MNT_WAIT. */
int	mkfb_bsd_getfsstat(struct mkfb_bsd_fs *, int, int);
/* The file system types the kernel knows, by index from 0 (OpenBSD). */
int	mkfb_bsd_vfsconf(int, char *, size_t, int *, int *);
/*
 * The same as one allocated string, the names separated by spaces
 * (NetBSD's vfs.generic.fstypes).
 */
char	*mkfb_bsd_fstypes(void);

#endif /* !_MKFB_BSD_NATIVE_H_ */
