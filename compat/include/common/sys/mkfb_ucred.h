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
 * mkfreebase: FreeBSD's struct xucred (sys/sys/ucred.h), which inetd's
 * ident service fills from the net.inet.tcp.getcred sysctl.  Linux,
 * NetBSD and OpenBSD have neither FreeBSD's structure nor the sysctl
 * (<sys/ucred.h> in each one's directory includes this one); the
 * sysctl fails, and ident answers UNKNOWN-ERROR, as FreeBSD's does
 * when the lookup fails.
 */
#include_next <sys/ucred.h>

#ifndef _MKFB_SYS_UCRED_H_
#define	_MKFB_SYS_UCRED_H_

#include <sys/types.h>

#ifndef XU_NGROUPS
#define	XU_NGROUPS	16
#endif

struct xucred {
	u_int	cr_version;
	uid_t	cr_uid;
	short	cr_ngroups;
	union {
		struct {
			gid_t	cr_gid;
			gid_t	cr_sgroups[XU_NGROUPS - 1];
		};
		gid_t	cr_groups[XU_NGROUPS];
	};
	union {
		void	*_cr_unused1;
		pid_t	cr_pid;
	};
};
#define	XUCRED_VERSION	0

#endif /* !_MKFB_SYS_UCRED_H_ */
