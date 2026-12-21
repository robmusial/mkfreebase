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
 * mkfreebase: macOS has sysctl(3).  FreeBSD's cross-build <sys/sysctl.h>
 * replaces it unless BOOTSTRAPPING_WANT_NATIVE_SYSCTL is defined.
 * FreeBSD's vfs.conflist, which macOS lacks, comes from
 * compat/darwin_sysctl.c.
 */
#ifndef BOOTSTRAPPING_WANT_NATIVE_SYSCTL
#define	BOOTSTRAPPING_WANT_NATIVE_SYSCTL
#endif
/*
 * macOS's struct kinfo_proc is not FreeBSD's (sys/user.h); its own is
 * darwin_kinfo_proc here.
 */
#define	kinfo_proc	darwin_kinfo_proc
#include_next <sys/sysctl.h>
#undef	kinfo_proc

#ifndef _MKFB_DARWIN_SYS_SYSCTL_H_
#define	_MKFB_DARWIN_SYS_SYSCTL_H_

/*
 * kern.proc requests that FreeBSD has and macOS has not, or has with
 * another meaning; mkfb_sysctl() answers kern.proc with FreeBSD's
 * (compat/kinfo_proc.c).
 */
#undef	KERN_PROC_ARGS
#define	KERN_PROC_ARGS		7	/* get/set arguments/proctitle */
#define	KERN_PROC_PROC		8	/* only return procs */
#define	KERN_PROC_RGID		10	/* by real group id */
#define	KERN_PROC_GID		11	/* by effective group id */
#define	KERN_PROC_PATHNAME	12	/* path to executable */
#define	KERN_PROC_INC_THREAD	0x10	/* include threads */
#define	KERN_PROC_ENV		35	/* get environment */
#define	KERN_PROC_RLIMIT	37	/* process resource limits */

#include <stddef.h>

int	mkfb_sysctl(int *, u_int, void *, size_t *, void *, size_t);
int	mkfb_sysctlbyname(const char *, void *, size_t *, void *, size_t);
#define	sysctl		mkfb_sysctl
#define	sysctlbyname	mkfb_sysctlbyname

#endif /* !_MKFB_DARWIN_SYS_SYSCTL_H_ */
