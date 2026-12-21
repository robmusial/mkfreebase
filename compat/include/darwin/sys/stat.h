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
 * mkfreebase: macOS names FreeBSD's st_birthtim st_birthtimespec, and
 * FreeBSD's /dev/std* are character devices.
 */
#include_next <sys/stat.h>

#ifndef _MKFB_SYS_STAT_H_
#define	_MKFB_SYS_STAT_H_

#ifndef st_birthtim
#define	st_birthtim	st_birthtimespec
#endif
#ifndef st_birthtimensec
#define	st_birthtimensec	st_birthtimespec.tv_nsec
#endif

/* FreeBSD's archive flag; macOS has none, and the bit is unused. */
#ifndef UF_ARCHIVE
#define	UF_ARCHIVE	0x00000800
#endif
/* FreeBSD's snapshot flag (mkuzip(8)); unused on macOS as well. */
#ifndef SF_SNAPSHOT
#define	SF_SNAPSHOT	0x00200000
#endif

int	chflagsat(int, const char *, unsigned long, int);

/*
 * FreeBSD's /dev/stdin, /dev/stdout and /dev/stderr are character
 * devices whatever the descriptor is open on (compat/darwin_stat.c).
 */
#ifndef __cplusplus
int	mkfb_stat(const char * __restrict, struct stat * __restrict);
#define	stat(path, sb)	mkfb_stat(path, sb)
#endif

#endif /* !_MKFB_SYS_STAT_H_ */
