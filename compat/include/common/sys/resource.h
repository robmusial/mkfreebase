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
 * mkfreebase: FreeBSD's resource limits that the host lacks.  The
 * values are not limits of the host's, so getrlimit(2) and
 * setrlimit(2) fail with EINVAL for them, which FreeBSD's programs
 * report as an unsupported limit.
 */
#include_next <sys/resource.h>

#include <sys/cdefs.h>
#include <stdint.h>

#ifndef _MKFB_SYS_RESOURCE_H_
#define	_MKFB_SYS_RESOURCE_H_

/*
 * FreeBSD's load averages (the vm.loadavg sysctl), which macOS has in
 * <sys/sysctl.h>, and NetBSD and OpenBSD in <sys/resource.h>.
 */
#if !defined(__APPLE__) && !defined(__NetBSD__) && !defined(__OpenBSD__)
struct loadavg {
	uint32_t	ldavg[3];
	long		fscale;
};
#endif

/* FreeBSD's setrlimit(2): compat/rlimit.c. */
__BEGIN_DECLS
int	mkfb_setrlimit(int, const struct rlimit *);
__END_DECLS
#define	setrlimit(r, l)	mkfb_setrlimit((r), (l))

/* FreeBSD's processor states (kern.cp_time, compat/vmstats.c). */
#ifndef CPUSTATES
#define	CP_USER		0
#define	CP_NICE		1
#define	CP_SYS		2
#define	CP_INTR		3
#define	CP_IDLE		4
#define	CPUSTATES	5
#endif

#ifndef RLIMIT_SBSIZE
#define	RLIMIT_SBSIZE	0x4d4b0009
#endif
#ifndef RLIMIT_VMEM
/* macOS's RLIMIT_AS is its RLIMIT_RSS, which FreeBSD keeps apart. */
#if defined(RLIMIT_AS) && (!defined(RLIMIT_RSS) || RLIMIT_AS != RLIMIT_RSS)
#define	RLIMIT_VMEM	RLIMIT_AS
#else
#define	RLIMIT_VMEM	0x4d4b000a
#endif
#endif
#ifndef RLIMIT_NPTS
#define	RLIMIT_NPTS	0x4d4b000b
#endif
#ifndef RLIMIT_SWAP
#define	RLIMIT_SWAP	0x4d4b000c
#endif
#ifndef RLIMIT_KQUEUES
#define	RLIMIT_KQUEUES	0x4d4b000d
#endif
#ifndef RLIMIT_UMTXP
#define	RLIMIT_UMTXP	0x4d4b000e
#endif
#ifndef RLIMIT_PIPEBUF
#define	RLIMIT_PIPEBUF	0x4d4b000f
#endif

#endif /* !_MKFB_SYS_RESOURCE_H_ */
