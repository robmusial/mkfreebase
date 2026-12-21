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
 * mkfreebase: with musl, the character classes and case changes of
 * FreeBSD's C locale, in which the characters 0x80 to 0xff have no
 * class and no other case (compat/c_locale.c).  The GNU C library's
 * C locale has the same.
 */
#include_next <wctype.h>

#if !defined(_MKFB_LINUX_WCTYPE_H_) && !defined(MKFB_MB_REAL) && \
    !defined(__cplusplus) && !defined(__GLIBC__)
#define	_MKFB_LINUX_WCTYPE_H_

#include <sys/cdefs.h>

__BEGIN_DECLS
int	mkfb_iswalnum(wint_t);
int	mkfb_iswalpha(wint_t);
int	mkfb_iswblank(wint_t);
int	mkfb_iswcntrl(wint_t);
int	mkfb_iswdigit(wint_t);
int	mkfb_iswgraph(wint_t);
int	mkfb_iswlower(wint_t);
int	mkfb_iswprint(wint_t);
int	mkfb_iswpunct(wint_t);
int	mkfb_iswspace(wint_t);
int	mkfb_iswupper(wint_t);
int	mkfb_iswxdigit(wint_t);
int	mkfb_iswctype(wint_t, wctype_t);
wint_t	mkfb_towlower(wint_t);
wint_t	mkfb_towupper(wint_t);
__END_DECLS

#undef	iswalnum
#undef	iswalpha
#undef	iswblank
#undef	iswcntrl
#undef	iswdigit
#undef	iswgraph
#undef	iswlower
#undef	iswprint
#undef	iswpunct
#undef	iswspace
#undef	iswupper
#undef	iswxdigit
#undef	iswctype
#undef	towlower
#undef	towupper
#define	iswalnum	mkfb_iswalnum
#define	iswalpha	mkfb_iswalpha
#define	iswblank	mkfb_iswblank
#define	iswcntrl	mkfb_iswcntrl
#define	iswdigit	mkfb_iswdigit
#define	iswgraph	mkfb_iswgraph
#define	iswlower	mkfb_iswlower
#define	iswprint	mkfb_iswprint
#define	iswpunct	mkfb_iswpunct
#define	iswspace	mkfb_iswspace
#define	iswupper	mkfb_iswupper
#define	iswxdigit	mkfb_iswxdigit
#define	iswctype	mkfb_iswctype
#define	towlower	mkfb_towlower
#define	towupper	mkfb_towupper

#endif
