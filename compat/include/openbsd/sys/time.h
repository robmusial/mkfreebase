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
 * mkfreebase: OpenBSD's <sys/time.h> has a struct clockinfo without
 * FreeBSD's spare member; the structure is renamed out of the way and
 * FreeBSD's comes with FreeBSD's <sys/sysctl.h>
 * (compat/include/common/sys/mkfb_sysctl.h).  Only
 * compat/openbsd_native.c, which defines MKFB_NATIVE, sees OpenBSD's
 * name.  And FreeBSD's lutimes(2), below.
 */
#ifndef MKFB_NATIVE
#define	clockinfo	__mkfb_openbsd_clockinfo
#endif
#include_next <sys/time.h>
#ifndef MKFB_NATIVE
#undef	clockinfo

/*
 * FreeBSD's lutimes(2), which OpenBSD lacks, as utimensat(2) of the
 * link (pax).
 */
#ifndef _MKFB_OPENBSD_LUTIMES
#define	_MKFB_OPENBSD_LUTIMES
#include <sys/stat.h>
#include <fcntl.h>

static __inline int
lutimes(const char *path, const struct timeval tv[2])
{
	struct timespec ts[2];

	if (tv == NULL)
		return (utimensat(AT_FDCWD, path, NULL, AT_SYMLINK_NOFOLLOW));
	TIMEVAL_TO_TIMESPEC(&tv[0], &ts[0]);
	TIMEVAL_TO_TIMESPEC(&tv[1], &ts[1]);
	return (utimensat(AT_FDCWD, path, ts, AT_SYMLINK_NOFOLLOW));
}
#endif
#endif
