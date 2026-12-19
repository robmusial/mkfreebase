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
 * mkfreebase: struct stat on Linux has no birth time.  Until the
 * compatibility library reads it with statx(2), st_birthtim names the
 * inode change time, as on FreeBSD file systems that do not record
 * the birth time.  Recorded as a known difference in
 * notes/build-design.md.
 */
#include_next <sys/stat.h>

#ifndef _MKFB_SYS_STAT_H_
#define	_MKFB_SYS_STAT_H_

#ifndef st_birthtim
#define	st_birthtim	st_ctim
#endif
#define	st_birthtimespec	st_birthtim
#define	st_birthtime		st_birthtim.tv_sec
#define	st_birthtimensec	st_birthtim.tv_nsec

/*
 * Linux keeps file flags (chattr(1)) outside struct stat, and FreeBSD's
 * flags have no Linux counterpart that chflags(2) could set.  st_flags
 * names a spare member that the kernel leaves zero: no flags set.
 */
#ifndef st_flags
#define	st_flags	__glibc_reserved[0]
#endif
/* The file's generation number, which FreeBSD shows only to root. */
#ifndef st_gen
#define	st_gen		__glibc_reserved[1]
#endif

/* FreeBSD's whiteouts (union file systems); Linux reports none. */
#ifndef S_IFWHT
#define	S_IFWHT		0160000
#endif
#ifndef S_ISWHT
#define	S_ISWHT(m)	(((m) & 0170000) == S_IFWHT)
#endif

int	chflags(const char *, unsigned long);
int	lchflags(const char *, unsigned long);
int	fchflags(int, unsigned long);
int	chflagsat(int, const char *, unsigned long, int);

#endif /* !_MKFB_SYS_STAT_H_ */
