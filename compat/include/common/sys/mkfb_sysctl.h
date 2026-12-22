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
 * mkfreebase: FreeBSD's sysctl(3) on Linux, NetBSD and OpenBSD, for the
 * names that FreeBSD's portable programs read: the kernel's name,
 * release, version and host name, the machine, the number of CPUs, the
 * page size, the size of memory, the clock rates and the standard
 * PATH.  The answers come from uname(2) and sysconf(3), and on NetBSD
 * and OpenBSD from their own sysctl nodes; other names fail with
 * ENOENT.  This header takes the
 * place of FreeBSD's cross-build <sys/sysctl.h>, which answers one
 * name only.
 */
#ifndef _MKFB_SYS_SYSCTL_H_
#define	_MKFB_SYS_SYSCTL_H_

#include <sys/types.h>

#define	CTL_MAXNAME	24

#define	CTL_UNSPEC	0
#define	CTL_KERN	1
#define	CTL_VM		2
#define	CTL_VFS		3
#define	CTL_NET		4
#define	CTL_DEBUG	5
#define	CTL_HW		6
#define	CTL_MACHDEP	7
#define	CTL_USER	8
#define	CTL_P1003_1B	9

#define	KERN_OSTYPE	1
#define	KERN_OSRELEASE	2
#define	KERN_OSREV	3
#define	KERN_VERSION	4
#define	KERN_MAXVNODES	5
#define	KERN_MAXPROC	6
#define	KERN_MAXFILES	7
#define	KERN_ARGMAX	8
#define	KERN_SECURELVL	9
#define	KERN_HOSTNAME	10
#define	KERN_HOSTID	11
#define	KERN_CLOCKRATE	12
#define	KERN_PROC	14
#define	KERN_BOOTTIME	21
#define	KERN_OSRELDATE	24

/* kern.proc: the processes (compat/kinfo_proc.c). */
#define	KERN_PROC_ALL		0	/* everything */
#define	KERN_PROC_PID		1	/* by process id */
#define	KERN_PROC_PGRP		2	/* by process group id */
#define	KERN_PROC_SESSION	3	/* by session of pid */
#define	KERN_PROC_TTY		4	/* by controlling tty */
#define	KERN_PROC_UID		5	/* by effective uid */
#define	KERN_PROC_RUID		6	/* by real uid */
#define	KERN_PROC_ARGS		7	/* get/set arguments/proctitle */
#define	KERN_PROC_PROC		8	/* only return procs */
#define	KERN_PROC_RGID		10	/* by real group id */
#define	KERN_PROC_GID		11	/* by effective group id */
#define	KERN_PROC_PATHNAME	12	/* path to executable */
#define	KERN_PROC_INC_THREAD	0x10	/* include threads */
#define	KERN_PROC_ENV		35	/* get environment */
#define	KERN_PROC_RLIMIT	37	/* process resource limits */

#define	HW_MACHINE	1
#define	HW_MODEL	2
#define	HW_NCPU		3
#define	HW_BYTEORDER	4
#define	HW_PHYSMEM	5
#define	HW_USERMEM	6
#define	HW_PAGESIZE	7
#define	HW_FLOATINGPT	10
#define	HW_MACHINE_ARCH	11
#define	HW_REALMEM	12

#define	USER_CS_PATH	1

/*
 * kern.clockrate, from FreeBSD's <sys/time.h>.  Linux has no such
 * clock rates; the answer is FreeBSD's on amd64 (compat/sysctl.c).
 */
#ifndef _MKFB_STRUCT_CLOCKINFO
#define	_MKFB_STRUCT_CLOCKINFO
struct clockinfo {
	int	hz;		/* clock frequency */
	int	tick;		/* micro-seconds per hz tick */
	int	spare;
	int	stathz;		/* statistics clock frequency */
	int	profhz;		/* profiling clock frequency */
};
#endif

int	mkfb_sysctl(const int *, u_int, void *, size_t *, const void *, size_t);
int	mkfb_sysctlbyname(const char *, void *, size_t *, const void *,
	    size_t);
int	mkfb_sysctlnametomib(const char *, int *, size_t *);

#define	sysctl		mkfb_sysctl
#define	sysctlbyname	mkfb_sysctlbyname
#define	sysctlnametomib	mkfb_sysctlnametomib

#endif /* !_MKFB_SYS_SYSCTL_H_ */
