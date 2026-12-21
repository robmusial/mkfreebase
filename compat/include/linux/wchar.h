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
 * mkfreebase: the GNU C library gives each stream an orientation on its
 * first use, byte or wide, and then fails the functions of the other
 * kind on it.  FreeBSD's C library lets a program mix getc(3) and
 * getwc(3), or printf(3) and putwchar(3), on one stream, and cat, cut,
 * fold, paste, sort, tr and others do so.  compat/wstdio.c implements
 * the wide-character stdio functions on top of the byte functions, so
 * that a stream stays byte-oriented and both kinds work, as on FreeBSD.
 */
#include_next <wchar.h>

#if !defined(_MKFB_LINUX_WCHAR_H_) && !defined(MKFB_WCHAR_REAL) && \
    defined(__GLIBC__)
#define	_MKFB_LINUX_WCHAR_H_

#include <sys/cdefs.h>

#include <stdarg.h>
#include <stdio.h>

__BEGIN_DECLS
wint_t	mkfb_fgetwc(FILE *);
wchar_t	*mkfb_fgetws(wchar_t * __restrict, int, FILE * __restrict);
wint_t	mkfb_fputwc(wchar_t, FILE *);
int	mkfb_fputws(const wchar_t * __restrict, FILE * __restrict);
int	mkfb_fwprintf(FILE * __restrict, const wchar_t * __restrict, ...);
wint_t	mkfb_getwchar(void);
wint_t	mkfb_putwchar(wchar_t);
wint_t	mkfb_ungetwc(wint_t, FILE *);
int	mkfb_vfwprintf(FILE * __restrict, const wchar_t * __restrict,
	    va_list);
int	mkfb_vwprintf(const wchar_t * __restrict, va_list);
int	mkfb_wprintf(const wchar_t * __restrict, ...);
/*
 * FreeBSD's, which the GNU C library lacks (compat/wstdio.c; linked
 * before libegacy's copy from libbsd, which reads with the host's
 * fgetwc(3)).  C only: FreeBSD's cross-build <stdio.h> declares it
 * with __WCHAR_TYPE__, which is not wchar_t in C++.
 */
#ifndef __cplusplus
wchar_t	*fgetwln(FILE * __restrict, size_t * __restrict);
#endif
__END_DECLS

#undef	fgetwc
#undef	fgetws
#undef	fputwc
#undef	fputws
#undef	fwprintf
#undef	getwc
#undef	getwchar
#undef	putwc
#undef	putwchar
#undef	ungetwc
#undef	vfwprintf
#undef	vwprintf
#undef	wprintf
#define	fgetwc		mkfb_fgetwc
#define	fgetws		mkfb_fgetws
#define	fputwc		mkfb_fputwc
#define	fputws		mkfb_fputws
#define	fwprintf	mkfb_fwprintf
#define	getwc		mkfb_fgetwc
#define	getwchar	mkfb_getwchar
#define	putwc		mkfb_fputwc
#define	putwchar	mkfb_putwchar
#define	ungetwc		mkfb_ungetwc
#define	vfwprintf	mkfb_vfwprintf
#define	vwprintf	mkfb_vwprintf
#define	wprintf		mkfb_wprintf

#endif

/*
 * fgetwln(3) on a C library other than GNU's (musl): libegacy has
 * libbsd's copy; FreeBSD's cross-build <stdio.h> declares it only
 * when <wchar.h> was read first.
 */
#if !defined(__GLIBC__) && !defined(__cplusplus) && \
    !defined(_MKFB_LINUX_WCHAR_FGETWLN_)
#define	_MKFB_LINUX_WCHAR_FGETWLN_
#include <stdio.h>
__BEGIN_DECLS
wchar_t	*fgetwln(FILE * __restrict, size_t * __restrict);
__END_DECLS
#endif

/*
 * The multibyte conversions of FreeBSD's C locale, in which every
 * byte is a character (compat/c_locale.c).
 */
#if !defined(_MKFB_LINUX_WCHAR_MB_H_) && !defined(MKFB_MB_REAL) && \
    !defined(__cplusplus) && defined(__GLIBC__)
#define	_MKFB_LINUX_WCHAR_MB_H_
__BEGIN_DECLS
size_t	mkfb_mbrlen(const char * __restrict, size_t, mbstate_t * __restrict);
size_t	mkfb_mbrtowc(wchar_t * __restrict, const char * __restrict, size_t,
	    mbstate_t * __restrict);
size_t	mkfb_mbsnrtowcs(wchar_t * __restrict, const char ** __restrict,
	    size_t, size_t, mbstate_t * __restrict);
size_t	mkfb_mbsrtowcs(wchar_t * __restrict, const char ** __restrict,
	    size_t, mbstate_t * __restrict);
size_t	mkfb_wcrtomb(char * __restrict, wchar_t, mbstate_t * __restrict);
size_t	mkfb_wcsnrtombs(char * __restrict, const wchar_t ** __restrict,
	    size_t, size_t, mbstate_t * __restrict);
size_t	mkfb_wcsrtombs(char * __restrict, const wchar_t ** __restrict,
	    size_t, mbstate_t * __restrict);
wint_t	mkfb_btowc(int);
int	mkfb_wctob(wint_t);
__END_DECLS
#undef	mbrlen
#undef	mbrtowc
#undef	mbsnrtowcs
#undef	mbsrtowcs
#undef	wcrtomb
#undef	wcsnrtombs
#undef	wcsrtombs
#undef	btowc
#undef	wctob
#define	mbrlen		mkfb_mbrlen
#define	mbrtowc		mkfb_mbrtowc
#define	mbsnrtowcs	mkfb_mbsnrtowcs
#define	mbsrtowcs	mkfb_mbsrtowcs
#define	wcrtomb		mkfb_wcrtomb
#define	wcsnrtombs	mkfb_wcsnrtombs
#define	wcsrtombs	mkfb_wcsrtombs
#define	btowc		mkfb_btowc
#define	wctob		mkfb_wctob
#endif
