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
 * mkfreebase: the reaper requests of FreeBSD's procctl(2), which
 * timeout(1) uses.  On Linux, compat/procctl.c uses the child
 * subreaper of prctl(2) and finds descendants in /proc.  macOS has no
 * subreaper: descendants whose parent exits go to launchd, out of the
 * caller's reach.
 */
#ifndef _MKFB_SYS_PROCCTL_H_
#define	_MKFB_SYS_PROCCTL_H_

#include <sys/types.h>
#include <sys/wait.h>

#ifndef P_PID
#define	P_PID		0
#endif

#define	PROC_REAP_ACQUIRE	2
#define	PROC_REAP_RELEASE	3
#define	PROC_REAP_STATUS	4
#define	PROC_REAP_GETPIDS	5
#define	PROC_REAP_KILL		6
#define	PROC_NO_NEW_PRIVS_CTL	19
#define	PROC_NO_NEW_PRIVS_STATUS 20

#define	PROC_NO_NEW_PRIVS_ENABLE	1
#define	PROC_NO_NEW_PRIVS_DISABLE	2

#define	REAPER_STATUS_OWNED	0x00000001
#define	REAPER_STATUS_REALINIT	0x00000002

#define	REAPER_KILL_CHILDREN	0x00000001
#define	REAPER_KILL_SUBTREE	0x00000002

struct procctl_reaper_status {
	u_int	rs_flags;
	u_int	rs_children;
	u_int	rs_descendants;
	pid_t	rs_reaper;
	pid_t	rs_pid;
	u_int	rs_pad0[15];
};

struct procctl_reaper_kill {
	int	rk_sig;
	u_int	rk_flags;
	pid_t	rk_subtree;
	u_int	rk_killed;
	pid_t	rk_fpid;
	u_int	rk_pad0[15];
};

int	procctl(int, id_t, int, void *);

#endif /* !_MKFB_SYS_PROCCTL_H_ */
