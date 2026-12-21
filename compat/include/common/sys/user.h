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
 * mkfreebase: FreeBSD's <sys/user.h> outside the kernel: struct
 * kinfo_proc, the description of a process that FreeBSD's kernel gives
 * through the sysctl kern.proc and libkvm's kvm_getprocs(3), with its
 * flags.  The members are FreeBSD's, in FreeBSD's order, with the
 * host's types where FreeBSD's are its own (sigset_t, struct rusage);
 * libmkfb fills them from the host's process information
 * (compat/kinfo_proc.c).  FreeBSD's header also describes the kernel's
 * own structures, which no program outside the kernel uses.
 */

/*
 * While the C library's <sys/procfs.h> is read, its own <sys/user.h>
 * (compat/include/linux/sys/procfs.h).
 */
#ifdef _MKFB_SYS_PROCFS_READING
#include_next <sys/user.h>
#else

#ifndef _MKFB_SYS_USER_H_
#define	_MKFB_SYS_USER_H_

#include <sys/cdefs.h>

#include <sys/types.h>
#include <sys/param.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <sys/priority.h>
#include <sys/proc.h>
#include <sys/rtprio.h>

#include <signal.h>
#include <stdint.h>

#ifndef MAXCOMLEN
#define	MAXCOMLEN	19
#endif

/*
 * fixpt_t, segsz_t and lwpid_t come from <sys/types.h> (glibc's with
 * compat/include/linux/sys/types.h, macOS's with
 * compat/include/darwin/sys/types.h).  macOS has vm_size_t (Mach);
 * glibc does not.
 */
#ifdef __APPLE__
#include <mach/machine/vm_types.h>
#else
typedef	size_t		vm_size_t;
#endif

#define	KI_NSPARE_INT	2
#define	KI_NSPARE_LONG	12
#define	KI_NSPARE_PTR	4

#define	WMESGLEN	8		/* size of returned wchan message */
#define	LOCKNAMELEN	8		/* size of returned lock name */
#define	TDNAMLEN	16		/* size of returned thread name */
#define	COMMLEN		19		/* size of returned ki_comm name */
#define	KI_EMULNAMELEN	16		/* size of returned ki_emul */
#define	KI_NGROUPS	16		/* number of groups in ki_groups */
#define	LOGNAMELEN	17		/* size of returned ki_login */
#define	LOGINCLASSLEN	17		/* size of returned ki_loginclass */

#define	OCOMMLEN	TDNAMLEN
#define	ki_ocomm	ki_tdname

#define	KI_CRF_CAPABILITY_MODE	0x00000001
#define	KI_CRF_GRP_OVERFLOW	0x80000000

struct pargs;
struct proc;
struct user;
struct vnode;
struct filedesc;
struct vmspace;
struct pcb;
struct thread;
struct pwddesc;

struct kinfo_proc {
	int	ki_structsize;		/* size of this structure */
	int	ki_layout;		/* reserved: layout identifier */
	struct	pargs *ki_args;		/* address of command arguments */
	struct	proc *ki_paddr;		/* address of proc */
	struct	user *ki_addr;		/* kernel virtual addr of u-area */
	struct	vnode *ki_tracep;	/* pointer to trace file */
	struct	vnode *ki_textvp;	/* pointer to executable file */
	struct	filedesc *ki_fd;	/* pointer to open file info */
	struct	vmspace *ki_vmspace;	/* pointer to kernel vmspace struct */
	const void *ki_wchan;		/* sleep address */
	pid_t	ki_pid;			/* Process identifier */
	pid_t	ki_ppid;		/* parent process id */
	pid_t	ki_pgid;		/* process group id */
	pid_t	ki_tpgid;		/* tty process group id */
	pid_t	ki_sid;			/* Process session ID */
	pid_t	ki_tsid;		/* Terminal session ID */
	short	ki_jobc;		/* job control counter */
	short	ki_spare_short1;	/* unused (just here for alignment) */
	uint32_t ki_tdev_freebsd11;	/* controlling tty dev */
	sigset_t ki_siglist;		/* Signals arrived but not delivered */
	sigset_t ki_sigmask;		/* Current signal mask */
	sigset_t ki_sigignore;		/* Signals being ignored */
	sigset_t ki_sigcatch;		/* Signals being caught by user */
	uid_t	ki_uid;			/* effective user id */
	uid_t	ki_ruid;		/* Real user id */
	uid_t	ki_svuid;		/* Saved effective user id */
	gid_t	ki_rgid;		/* Real group id */
	gid_t	ki_svgid;		/* Saved effective group id */
	short	ki_ngroups;		/* number of groups */
	short	ki_spare_short2;	/* unused (just here for alignment) */
	gid_t	ki_groups[KI_NGROUPS];	/* groups */
	vm_size_t ki_size;		/* virtual size */
	intptr_t ki_rssize;		/* current resident set size in pages */
	intptr_t ki_swrss;		/* resident set size before last swap */
	intptr_t ki_tsize;		/* text size (pages) XXX */
	intptr_t ki_dsize;		/* data size (pages) XXX */
	intptr_t ki_ssize;		/* stack size (pages) */
	u_short	ki_xstat;		/* Exit status for wait & stop signal */
	u_short	ki_acflag;		/* Accounting flags */
	fixpt_t ki_pctcpu;		/* %cpu for process during ki_swtime */
	u_int	ki_estcpu;		/* Time averaged value of ki_cpticks */
	u_int	ki_slptime;		/* Time since last blocked */
	u_int	ki_swtime;		/* Time swapped in or out */
	u_int	ki_cow;			/* number of copy-on-write faults */
	uint64_t ki_runtime;		/* Real time in microsec */
	struct	timeval ki_start;	/* starting time */
	struct	timeval ki_childtime;	/* time used by process children */
	long	ki_flag;		/* P_* flags */
	long	ki_kiflag;		/* KI_* flags (below) */
	int	ki_traceflag;		/* Kernel trace points */
	char	ki_stat;		/* S* process status */
	signed char ki_nice;		/* Process "nice" value */
	char	ki_lock;		/* Process lock (prevent swap) count */
	char	ki_rqindex;		/* Run queue index */
	u_char	ki_oncpu_old;		/* Which cpu we are on (legacy) */
	u_char	ki_lastcpu_old;		/* Last cpu we were on (legacy) */
	char	ki_tdname[TDNAMLEN+1];	/* thread name */
	char	ki_wmesg[WMESGLEN+1];	/* wchan message */
	char	ki_login[LOGNAMELEN+1];	/* setlogin name */
	char	ki_lockname[LOCKNAMELEN+1]; /* lock name */
	char	ki_comm[COMMLEN+1];	/* command name */
	char	ki_emul[KI_EMULNAMELEN+1];  /* emulation name */
	char	ki_loginclass[LOGINCLASSLEN+1]; /* login class */
	char	ki_moretdname[MAXCOMLEN-TDNAMLEN+1];	/* more thread name */
	char	ki_sparestrings[38];	/* spare string space */
	int	ki_spareints[KI_NSPARE_INT];	/* spare room for growth */
	pid_t	ki_reaper;		/* pid of reaper process */
	pid_t	ki_reapsubtree;		/* reaper subtree id */
	uint64_t ki_tdev;		/* controlling tty dev */
	int	ki_oncpu;		/* Which cpu we are on */
	int	ki_lastcpu;		/* Last cpu we were on */
	int	ki_tracer;		/* Pid of tracing process */
	int	ki_flag2;		/* P2_* flags */
	int	ki_fibnum;		/* Default FIB number */
	u_int	ki_cr_flags;		/* Credential flags */
	int	ki_jid;			/* Process jail ID */
	int	ki_numthreads;		/* number of threads in total */
	lwpid_t ki_tid;		/* thread id */
	struct	priority ki_pri;	/* process priority */
	struct	rusage ki_rusage;	/* process rusage statistics */
	struct	rusage ki_rusage_ch;	/* rusage of children processes */
	struct	pcb *ki_pcb;		/* kernel virtual addr of pcb */
	void	*ki_kstack;		/* kernel virtual addr of stack */
	void	*ki_udata;		/* User convenience pointer */
	struct	thread *ki_tdaddr;	/* address of thread */
	struct	pwddesc *ki_pd;		/* pointer to process paths info */
	void	*ki_uerrmsg;		/* address of the ext err msg place */
	void	*ki_spareptrs[KI_NSPARE_PTR];	/* spare room for growth */
	long	ki_sparelongs[KI_NSPARE_LONG];	/* spare room for growth */
	long	ki_sflag;		/* PS_* flags */
	long	ki_tdflags;		/* kthread flag */
};

#define	ki_childstime	ki_rusage_ch.ru_stime
#define	ki_childutime	ki_rusage_ch.ru_utime

/* ki_kiflag */
#define	KI_CTTY		0x00000001	/* controlling tty vnode active */
#define	KI_SLEADER	0x00000002	/* session leader */
#define	KI_LOCKBLOCK	0x00000004	/* proc blocked on lock ki_lockname */

/* ki_sflag (FreeBSD's PS_ flags) */
#define	PS_INMEM	0x00001		/* Loaded into memory. */

/* ki_tdflags (FreeBSD's TDF_ flags) */
#ifndef TDF_SINTR
#define	TDF_SINTR	0x00000008	/* Sleep is interruptible. */
#define	TDF_IDLETD	0x00000020	/* A per-CPU idle thread. */
#endif

__BEGIN_DECLS
/*
 * The processes that the sysctl kern.proc reports for a request
 * (compat/kinfo_proc.c): a malloc(3)ed array, or NULL with errno set.
 */
struct kinfo_proc *mkfb_kinfo_procs(int, int, size_t *);
char	**mkfb_proc_strings(pid_t, int, int);
__END_DECLS

#endif /* !_MKFB_SYS_USER_H_ */
#endif /* _MKFB_SYS_PROCFS_READING */
