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
 * mkfreebase: FreeBSD's funopen(3) family on Linux (compat/funopen.c).
 */
#include_next <stdio.h>

#if !defined(_MKFB_LINUX_STDIO_H_) && !defined(MKFB_STDIO_REAL)
#define	_MKFB_LINUX_STDIO_H_

#include <sys/cdefs.h>

#include <sys/types.h>

/*
 * FreeBSD's programs size some buffers that hold a path name with
 * BUFSIZ, which is 1024 there, as is PATH_MAX (lpd checks it).  Linux
 * has a PATH_MAX of 4096; the GNU C library's BUFSIZ is 8192, musl's
 * 1024.  With musl the GNU C library's value is used.  The C library
 * itself does not depend on it: setbuf(3) takes at least BUFSIZ bytes.
 */
#if !defined(__GLIBC__) && BUFSIZ < 8192
#undef	BUFSIZ
#define	BUFSIZ	8192
#endif

/*
 * musl buffers stdout by line until its first write, also when it is
 * not a terminal; compat/stdout_fbf.c gives it FreeBSD's buffering
 * before main().  The reference makes every program link that file.
 */
#if !defined(__GLIBC__) && !defined(__cplusplus) && \
    !defined(_MKFB_STDOUT_FBF_REF)
#define	_MKFB_STDOUT_FBF_REF
extern const int mkfb_stdout_fbf;
static const int *const mkfb_stdout_fbf_ref
    __attribute__((__used__)) = &mkfb_stdout_fbf;
#endif

/* FILE is declared, as FreeBSD's <stdio.h> says (tcp_wrappers' tcpd.h). */
#ifndef _STDFILE_DECLARED
#define	_STDFILE_DECLARED
#endif

__BEGIN_DECLS
FILE	*funopen(const void *, int (*)(void *, char *, int),
	    int (*)(void *, const char *, int), off_t (*)(void *, off_t, int),
	    int (*)(void *));
__END_DECLS
#define	fropen(cookie, fn)	funopen(cookie, fn, 0, 0, 0)
#define	fwopen(cookie, fn)	funopen(cookie, 0, fn, 0, 0)

/*
 * fopen(3) with FreeBSD's /dev/stdin, /dev/stdout and /dev/stderr,
 * which duplicate the descriptor (compat/devfd.c).  Not in C++.
 */
#ifndef __cplusplus
__BEGIN_DECLS
FILE	*mkfb_fopen(const char * __restrict, const char * __restrict);
__END_DECLS
#define	fopen	mkfb_fopen
#endif

/*
 * sys_errlist[] and sys_nerr, which the GNU C library removed in 2.32
 * (compat/errlst.awk): FreeBSD's messages by the host's numbers.
 */
__BEGIN_DECLS
/* FreeBSD's fmtcheck(3), from its C library (compat/Makefile). */
const char	*fmtcheck(const char *, const char *)
		    __attribute__((__format_arg__(2)));
__END_DECLS

__BEGIN_DECLS
extern const char *const	mkfb_sys_errlist[];
extern const int		mkfb_sys_nerr;
__END_DECLS
#define	sys_errlist	mkfb_sys_errlist
#define	sys_nerr	mkfb_sys_nerr

#endif
