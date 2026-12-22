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
 * mkfreebase: the file flags of FreeBSD's <sys/stat.h> that OpenBSD's
 * lacks, with FreeBSD's values, which OpenBSD does not use.  The flags
 * both have (UF_NODUMP, UF_IMMUTABLE, UF_APPEND, UF_OPAQUE,
 * SF_ARCHIVED, SF_IMMUTABLE, SF_APPEND) have the same values on both;
 * OpenBSD's chflags(2) refuses the others.  The time of creation and
 * S_IFWHT, below.  And
 * AT_RESOLVE_BENEATH (compat/beneath_bsd.c).
 */
#include_next <sys/stat.h>

#ifndef _MKFB_OPENBSD_SYS_STAT_H_
#define	_MKFB_OPENBSD_SYS_STAT_H_

#ifndef UF_NOUNLINK
#define	UF_NOUNLINK	0x00000010
#endif
#ifndef UF_SYSTEM
#define	UF_SYSTEM	0x00000080
#endif
#ifndef UF_SPARSE
#define	UF_SPARSE	0x00000100
#endif
#ifndef UF_OFFLINE
#define	UF_OFFLINE	0x00000200
#endif
#ifndef UF_REPARSE
#define	UF_REPARSE	0x00000400
#endif
#ifndef UF_ARCHIVE
#define	UF_ARCHIVE	0x00000800
#endif
#ifndef UF_READONLY
#define	UF_READONLY	0x00001000
#endif
#ifndef UF_HIDDEN
#define	UF_HIDDEN	0x00008000
#endif
#ifndef SF_NOUNLINK
#define	SF_NOUNLINK	0x00100000
#endif
#ifndef SF_SNAPSHOT
#define	SF_SNAPSHOT	0x00200000
#endif

/*
 * FreeBSD's names of the time of a file's creation; OpenBSD's struct
 * stat has the member, with names reserved to the implementation.
 */
#ifndef st_birthtim
#define	st_birthtim		__st_birthtim
#endif
#ifndef st_birthtime
#define	st_birthtime		__st_birthtim.tv_sec
#endif
#ifndef st_birthtimespec
#define	st_birthtimespec	__st_birthtim
#endif

/*
 * FreeBSD's whiteout file type (union mounts), which OpenBSD lacks;
 * fts(3) tests for it, and no file has it.
 */
#ifndef S_IFWHT
#define	S_IFWHT		0160000
#endif
#ifndef S_ISWHT
#define	S_ISWHT(m)	(((m) & 0170000) == S_IFWHT)
#endif

#include <mkfb_beneath.h>

#endif /* !_MKFB_OPENBSD_SYS_STAT_H_ */
