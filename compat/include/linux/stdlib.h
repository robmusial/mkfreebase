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
 * mkfreebase: FreeBSD's C locale for the multibyte conversions of the
 * GNU C library and musl, below; the rest of FreeBSD's <stdlib.h> is
 * compat/include/common/stdlib.h.
 */
#include_next <stdlib.h>

#include <sys/cdefs.h>

/*
 * The multibyte conversions of FreeBSD's C locale, in which every
 * byte is a character (compat/c_locale.c).
 */
#if !defined(_MKFB_LINUX_STDLIB_MB_H_) && !defined(MKFB_MB_REAL) && \
    !defined(__cplusplus)
#define	_MKFB_LINUX_STDLIB_MB_H_
__BEGIN_DECLS
int	mkfb_mblen(const char *, size_t);
size_t	mkfb_mbstowcs(wchar_t * __restrict, const char * __restrict, size_t);
int	mkfb_mbtowc(wchar_t * __restrict, const char * __restrict, size_t);
size_t	mkfb_wcstombs(char * __restrict, const wchar_t * __restrict, size_t);
int	mkfb_wctomb(char *, wchar_t);
__END_DECLS
#undef	mblen
#undef	mbstowcs
#undef	mbtowc
#undef	wcstombs
#undef	wctomb
#define	mblen		mkfb_mblen
#define	mbstowcs	mkfb_mbstowcs
#define	mbtowc		mkfb_mbtowc
#define	wcstombs	mkfb_wcstombs
#define	wctomb		mkfb_wctomb
#endif

/*
 * realpath(3) on musl is FreeBSD's, which leaves the path that failed
 * in the caller's buffer (compat/mkfb_realpath.c).
 */
#if !defined(_MKFB_LINUX_STDLIB_REALPATH_H_) && !defined(__GLIBC__) && \
    !defined(__cplusplus)
#define	_MKFB_LINUX_STDLIB_REALPATH_H_
__BEGIN_DECLS
char	*mkfb_realpath(const char * __restrict, char * __restrict);
__END_DECLS
#undef	realpath
#define	realpath	mkfb_realpath
#endif
