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
 * mkfreebase: functions of FreeBSD's <stdlib.h> that the host's may
 * lack, and FreeBSD's qsort(3).
 */
#include_next <stdlib.h>

#ifndef _MKFB_STDLIB_H_
#define	_MKFB_STDLIB_H_

#include <sys/types.h>
#include <mkfb_config.h>

/* rpmatch(3): libegacy has FreeBSD's; musl does not declare one. */
#ifndef MKFB_HAVE_RPMATCH
__BEGIN_DECLS
int	rpmatch(const char *);
__END_DECLS
#endif

#ifndef MKFB_HAVE_GETBSIZE
char	*getbsize(int *, long *);
#endif
#ifndef MKFB_HAVE_DEVNAME
char	*devname(dev_t, mode_t);
char	*devname_r(dev_t, mode_t, char *, int);
#endif
#ifndef MKFB_HAVE_QSORT_S
/* errno_t and rsize_t, written as the types they are. */
int	qsort_s(void *, size_t, size_t,
	    int (*)(const void *, const void *, void *), void *);
#endif
#ifndef MKFB_HAVE_RECALLOCARRAY
void	*recallocarray(void *, size_t, size_t, size_t);
#endif
#ifndef MKFB_HAVE_FDEVNAME_R
char	*fdevname(int);
char	*fdevname_r(int, char *, int);
#endif


/*
 * The mkstemp(3) family of the GNU C library and OpenBSD fails with
 * EINVAL unless the template ends in six X's; FreeBSD's takes any
 * number, none included, as mktemp(1) relies on.  libmkfb has
 * FreeBSD's functions (lib/libc/stdio/mktemp.c) under these names,
 * with mkostempsat(3), which the host lacks.
 */
#if defined(__linux__) || defined(__OpenBSD__)
__BEGIN_DECLS
char	*mkfb_mkdtemp(char *);
int	mkfb_mkostemp(char *, int);
int	mkfb_mkostemps(char *, int, int);
int	mkfb_mkostempsat(int, char *, int, int);
int	mkfb_mkstemp(char *);
int	mkfb_mkstemps(char *, int);
char	*mkfb_mktemp(char *);
__END_DECLS

#undef	mkdtemp
#undef	mkostemp
#undef	mkostemps
#undef	mkstemp
#undef	mkstemps
#undef	mktemp
#define	mkdtemp		mkfb_mkdtemp
#define	mkostemp	mkfb_mkostemp
#define	mkostemps	mkfb_mkostemps
#define	mkostempsat	mkfb_mkostempsat
#define	mkstemp		mkfb_mkstemp
#define	mkstemps	mkfb_mkstemps
#define	mktemp		mkfb_mktemp
#endif

/*
 * realpath(3) on OpenBSD is FreeBSD's, which leaves the path that
 * failed in the caller's buffer (compat/mkfb_realpath.c); musl's is in
 * compat/include/linux/stdlib.h.
 */
#if defined(__OpenBSD__) && !defined(__cplusplus)
__BEGIN_DECLS
char	*mkfb_realpath(const char * __restrict, char * __restrict);
__END_DECLS
#undef	realpath
#define	realpath	mkfb_realpath
#endif

/*
 * FreeBSD's strtol(3) family sets errno to EINVAL when the string has
 * no number; the GNU C library's, NetBSD's and OpenBSD's leave errno
 * alone.  FreeBSD's programs test errno after the call (stdbuf's
 * library, for one, and every "errno = 0; strtol(); if (errno != 0)"),
 * so the functions are wrapped (compat/strtol.c).  C only: the C++
 * headers name the functions themselves.
 */
#if (defined(__linux__) || defined(__NetBSD__) || defined(__OpenBSD__)) && \
    !defined(__cplusplus)
__BEGIN_DECLS
long	mkfb_strtol(const char *, char **, int);
long long
	mkfb_strtoll(const char *, char **, int);
unsigned long
	mkfb_strtoul(const char *, char **, int);
unsigned long long
	mkfb_strtoull(const char *, char **, int);
__END_DECLS
#undef	strtol
#undef	strtoll
#undef	strtoq
#undef	strtoul
#undef	strtoull
#undef	strtouq
#define	strtol		mkfb_strtol
#define	strtoll		mkfb_strtoll
#define	strtoq		mkfb_strtoll
#define	strtoul		mkfb_strtoul
#define	strtoull	mkfb_strtoull
#define	strtouq		mkfb_strtoull
#endif

/*
 * FreeBSD's qsort(3) on every host (compat/qsort.c).  qsort is not
 * stable: elements that compare equal come out in an order that
 * depends on the algorithm, and programs print that order (rcorder(8)
 * among them).  C only: C++ code names it std::qsort.
 */
#ifndef __cplusplus
void	mkfb_qsort(void *, size_t, size_t,
	    int (*)(const void *, const void *));
#undef	qsort
#define	qsort	mkfb_qsort
#endif

#endif /* !_MKFB_STDLIB_H_ */
