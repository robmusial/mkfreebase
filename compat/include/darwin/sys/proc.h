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
 * mkfreebase: macOS's <sys/proc.h> has the process flags and states of
 * the BSDs, with FreeBSD's values; these are the ones FreeBSD added,
 * for struct kinfo_proc's ki_flag and ki_stat (sys/user.h).
 */
#include_next <sys/proc.h>

#ifndef _MKFB_DARWIN_SYS_PROC_H_
#define	_MKFB_DARWIN_SYS_PROC_H_

#ifndef P_KPROC
#define	P_KPROC		0x00000004	/* Kernel process. */
#endif
#ifndef P_HADTHREADS
#define	P_HADTHREADS	0x00000080	/* Has had threads. */
#endif
#ifndef P_JAILED
#define	P_JAILED	0x01000000	/* Process is in jail. */
#endif
/* macOS defines P_INMEM as 0 ("obsolete"); FreeBSD's is a flag. */
#if !defined(P_INMEM) || P_INMEM == 0
#undef	P_INMEM
#define	P_INMEM		0x10000000	/* Loaded into memory, always set. */
#endif
#ifndef SWAIT
#define	SWAIT	6		/* Waiting for interrupt. */
#endif
#ifndef SLOCK
#define	SLOCK	7		/* Blocked on a lock. */
#endif
#ifndef NOCPU
#define	NOCPU	(-1)		/* Not on a CPU. */
#endif

#endif /* !_MKFB_DARWIN_SYS_PROC_H_ */
