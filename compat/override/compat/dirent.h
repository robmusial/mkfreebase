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
 * mkfreebase: FreeBSD's struct dirent has d_namlen, the length of
 * d_name; the GNU C library's has not.  For the FreeBSD sources that
 * libmkfb builds (fts.c), readdir(3) returns FreeBSD's members through
 * compat/dirent.c.  Programs do not see this header.
 */
#include_next <dirent.h>

/*
 * FreeBSD's __opendir2(3), for fts.c.  The flags concern union mounts
 * and whiteouts, which the host does not have; compat/dirent.c opens
 * the directory with opendir(3).
 */
#ifndef DTF_NODUP
#define	DTF_HIDEW	0x0001
#define	DTF_NODUP	0x0002
#define	DTF_REWIND	0x0004
#define	MKFB_NEED_OPENDIR2
DIR	*__opendir2(const char *, int);
#endif

#if defined(__linux__) && !defined(MKFB_DIRENT_REAL)
#ifndef _MKFB_DIRENT_H_
#define	_MKFB_DIRENT_H_

#include <sys/types.h>

struct mkfb_dirent {
	ino_t		d_ino;
	off_t		d_off;
	unsigned short	d_reclen;
	unsigned char	d_type;
	unsigned short	d_namlen;
	char		d_name[256];
};

struct mkfb_dirent	*mkfb_readdir(DIR *);

#define	dirent		mkfb_dirent
#define	readdir(dirp)	mkfb_readdir(dirp)

#endif /* !_MKFB_DIRENT_H_ */
#endif
