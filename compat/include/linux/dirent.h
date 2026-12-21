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
 * d_name; the GNU C library's has not.  readdir(3) returns FreeBSD's
 * members through compat/dirent.c, under the renamed structure.
 */
#include_next <dirent.h>

#if !defined(_MKFB_LINUX_DIRENT_H_) && !defined(MKFB_DIRENT_REAL)
#define	_MKFB_LINUX_DIRENT_H_

#include <sys/cdefs.h>

#include <sys/types.h>

struct mkfb_dirent {
	ino_t		d_ino;
	off_t		d_off;
	unsigned short	d_reclen;
	unsigned char	d_type;
	unsigned short	d_namlen;
	char		d_name[256];
};

__BEGIN_DECLS
struct mkfb_dirent	*mkfb_readdir(DIR *);
int	mkfb_closedir(DIR *);
__END_DECLS

#define	dirent		mkfb_dirent
#define	readdir(dirp)	mkfb_readdir(dirp)
#define	closedir(dirp)	mkfb_closedir(dirp)

/*
 * FreeBSD's scandir(3) family, from its own scandir.c built for this
 * struct dirent (compat/Makefile); fdscandir(3) is FreeBSD's only.
 */
__BEGIN_DECLS
int	mkfb_scandir(const char *, struct mkfb_dirent ***,
	    int (*)(const struct mkfb_dirent *),
	    int (*)(const struct mkfb_dirent **, const struct mkfb_dirent **));
int	mkfb_fdscandir(int, struct mkfb_dirent ***,
	    int (*)(const struct mkfb_dirent *),
	    int (*)(const struct mkfb_dirent **, const struct mkfb_dirent **));
int	mkfb_scandirat(int, const char *, struct mkfb_dirent ***,
	    int (*)(const struct mkfb_dirent *),
	    int (*)(const struct mkfb_dirent **, const struct mkfb_dirent **));
int	mkfb_alphasort(const struct mkfb_dirent **,
	    const struct mkfb_dirent **);
int	mkfb_versionsort(const struct mkfb_dirent **,
	    const struct mkfb_dirent **);
__END_DECLS

/*
 * The size of an entry with a name of d_namlen bytes, as FreeBSD's
 * <sys/dirent.h> defines it, for this struct dirent.
 */
#define	_GENERIC_DIRSIZ(dp)						\
	((sizeof(struct mkfb_dirent) - 256) + (((dp)->d_namlen + 1 + 7) & ~7))

/* FreeBSD's fdclosedir(3): free the DIR and return its descriptor. */
__BEGIN_DECLS
int	mkfb_fdclosedir(DIR *);
__END_DECLS
#define	fdclosedir	mkfb_fdclosedir

#define	scandir		mkfb_scandir
#define	fdscandir	mkfb_fdscandir
#define	scandirat	mkfb_scandirat
#define	alphasort	mkfb_alphasort
#define	versionsort	mkfb_versionsort

#endif

/* FreeBSD's MAXNAMLEN, which musl's <dirent.h> lacks. */
#ifndef MAXNAMLEN
#define	MAXNAMLEN	255
#endif
