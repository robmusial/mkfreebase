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
 * mkfreebase: FreeBSD's process descriptors (procdesc(4)), which the
 * host lacks, for the programs that only start a child and wait for
 * it (diff -l runs pr(1) so).  A process descriptor is a descriptor
 * open on /dev/null, which compat/procdesc.c maps to the child's
 * process ID.  Closing it does not end the child, as on FreeBSD; the
 * programs built wait for their children first.
 */
#ifndef _MKFB_SYS_PROCDESC_H_
#define	_MKFB_SYS_PROCDESC_H_

#include <sys/cdefs.h>

#include <sys/types.h>
#include <signal.h>
#include <spawn.h>

#define	PD_DAEMON	0x00000001
#define	PD_CLOEXEC	0x00000002
#define	PD_ALLOWED_AT_FORK	(PD_DAEMON | PD_CLOEXEC)

struct __wrusage;

__BEGIN_DECLS
pid_t	mkfb_pdfork(int *, int);
int	mkfb_pdkill(int, int);
int	mkfb_pdgetpid(int, pid_t *);
int	mkfb_pdwait(int, int *, int, struct __wrusage *, siginfo_t *);
int	mkfb_posix_spawnattr_setprocdescp_np(const posix_spawnattr_t *,
	    int *, int);
int	mkfb_posix_spawn(pid_t *, const char *,
	    const posix_spawn_file_actions_t *, const posix_spawnattr_t *,
	    char *const [], char *const []);
__END_DECLS

#define	pdfork		mkfb_pdfork
#define	pdkill		mkfb_pdkill
#define	pdgetpid	mkfb_pdgetpid
#define	pdwait		mkfb_pdwait
#define	posix_spawnattr_setprocdescp_np	mkfb_posix_spawnattr_setprocdescp_np
#define	posix_spawn	mkfb_posix_spawn

#endif /* !_MKFB_SYS_PROCDESC_H_ */
