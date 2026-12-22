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
 * mkfreebase: FreeBSD's <sys/proc.h> outside the kernel: the process
 * flags (P_*) and states (S*) of struct kinfo_proc's ki_flag and
 * ki_stat, with FreeBSD's values.  The GNU C library has no such
 * header; NetBSD's and OpenBSD's have their own values, for their own
 * process structures, which these hosts' compatibility sources read
 * through a file of their own (compat/netbsd_native.c).
 */
#ifndef _MKFB_SYS_PROC_H_
#define	_MKFB_SYS_PROC_H_

#include <sys/types.h>
#include <sys/user.h>

#define	P_ADVLOCK	0x00000001	/* Process may hold a POSIX advisory lock. */
#define	P_CONTROLT	0x00000002	/* Has a controlling terminal. */
#define	P_KPROC		0x00000004	/* Kernel process. */
#define	P_IDLEPROC	0x00000008	/* Container for system idle threads. */
#define	P_PPWAIT	0x00000010	/* Parent is waiting for child to exec/exit. */
#define	P_PROFIL	0x00000020	/* Has started profiling. */
#define	P_STOPPROF	0x00000040	/* Has thread requesting to stop profiling. */
#define	P_HADTHREADS	0x00000080	/* Has had threads. */
#define	P_SUGID		0x00000100	/* Had set id privileges since last exec. */
#define	P_SYSTEM	0x00000200	/* System proc: no sigs or stats. */
#define	P_SINGLE_EXIT	0x00000400	/* Threads suspending should exit. */
#define	P_TRACED	0x00000800	/* Debugged process being traced. */
#define	P_WAITED	0x00001000	/* Someone is waiting for us. */
#define	P_WEXIT		0x00002000	/* Working on exiting. */
#define	P_EXEC		0x00004000	/* Process called exec. */
#define	P_WKILLED	0x00008000	/* Killed, go to kernel/user boundary ASAP. */
#define	P_CONTINUED	0x00010000	/* Proc has continued from a stopped state. */
#define	P_STOPPED_SIG	0x00020000	/* Stopped due to SIGSTOP/SIGTSTP. */
#define	P_STOPPED_TRACE	0x00040000	/* Stopped because of tracing. */
#define	P_STOPPED_SINGLE 0x00080000	/* Only 1 thread can continue. */
#define	P_PROTECTED	0x00100000	/* Do not kill on memory overcommit. */
#define	P_SIGEVENT	0x00200000	/* Process pending signals changed. */
#define	P_SINGLE_BOUNDARY 0x00400000	/* Threads should suspend at user boundary. */
#define	P_HWPMC		0x00800000	/* Process is using HWPMCs */
#define	P_JAILED	0x01000000	/* Process is in jail. */
#define	P_TOTAL_STOP	0x02000000	/* Stopped in stop_all_proc. */
#define	P_INEXEC	0x04000000	/* Process is in execve(). */
#define	P_STATCHILD	0x08000000	/* Child process stopped or exited. */
#define	P_INMEM		0x10000000	/* Loaded into memory, always set. */

#define	P_STOPPED	(P_STOPPED_SIG|P_STOPPED_SINGLE|P_STOPPED_TRACE)

#define	SIDL	1		/* Process being created by fork. */
#define	SRUN	2		/* Currently runnable. */
#define	SSLEEP	3		/* Sleeping on an address. */
#define	SSTOP	4		/* Process debugging or suspension. */
#define	SZOMB	5		/* Awaiting collection by parent. */
#define	SWAIT	6		/* Waiting for interrupt. */
#define	SLOCK	7		/* Blocked on a lock. */
#define	NOCPU	(-1)		/* Not on a CPU. */

#endif /* !_MKFB_SYS_PROC_H_ */
