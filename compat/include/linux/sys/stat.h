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
 * mkfreebase: FreeBSD's struct stat on Linux.  The GNU C library's has
 * no birth time and no file flags, so "stat" is renamed here, struct
 * tag and functions alike, to libmkfb's (compat/stat.c), which fills
 * a structure with FreeBSD's members from statx(2): st_birthtim is the
 * file's birth time where the file system records it, and {-1, 0},
 * as on FreeBSD, where it does not; st_flags reports Linux's
 * immutable, append-only and nodump attributes as FreeBSD's flags.
 */
#include_next <sys/stat.h>

#if !defined(_MKFB_SYS_STAT_H_) && !defined(MKFB_STAT_REAL)
#define	_MKFB_SYS_STAT_H_

#include <sys/cdefs.h>
#include <stdint.h>
#include <time.h>

struct mkfb_stat {
	dev_t		st_dev;
	ino_t		st_ino;
	nlink_t		st_nlink;
	mode_t		st_mode;
	uid_t		st_uid;
	gid_t		st_gid;
	dev_t		st_rdev;
	off_t		st_size;
	blksize_t	st_blksize;
	blkcnt_t	st_blocks;
	struct timespec	st_atim;
	struct timespec	st_mtim;
	struct timespec	st_ctim;
	struct timespec	st_birthtim;
	uint32_t	st_flags;
	uint64_t	st_gen;
};

__BEGIN_DECLS
int	mkfb_stat(const char * __restrict, struct mkfb_stat * __restrict);
int	mkfb_lstat(const char * __restrict, struct mkfb_stat * __restrict);
int	mkfb_fstat(int, struct mkfb_stat *);
int	mkfb_fstatat(int, const char *, struct mkfb_stat *, int);
int	chflags(const char *, unsigned long);
int	lchflags(const char *, unsigned long);
int	fchflags(int, unsigned long);
int	chflagsat(int, const char *, unsigned long, int);
/* On a descriptor opened with O_SEARCH (O_PATH) as well (compat/opath.c). */
int	mkfb_fchmod(int, mode_t);
int	mkfb_futimens(int, const struct timespec[2]);
__END_DECLS

#undef	stat
#undef	lstat
#undef	fstat
#undef	fstatat
#define	stat		mkfb_stat
#define	lstat		mkfb_lstat
#define	fstat		mkfb_fstat
#define	fstatat		mkfb_fstatat
#undef	fchmod
#undef	futimens
#define	fchmod		mkfb_fchmod
#define	futimens	mkfb_futimens

#define	st_birthtimespec	st_birthtim
#define	st_birthtime		st_birthtim.tv_sec
#define	st_birthtimensec	st_birthtim.tv_nsec

/* FreeBSD's whiteouts (union file systems); Linux reports none. */
#ifndef S_IFWHT
#define	S_IFWHT		0160000
#endif
#ifndef S_ISWHT
#define	S_ISWHT(m)	(((m) & 0170000) == S_IFWHT)
#endif

#endif /* !_MKFB_SYS_STAT_H_ */
