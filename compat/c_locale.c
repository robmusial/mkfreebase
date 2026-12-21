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
 * The multibyte conversions of the C and POSIX locales, as FreeBSD's C
 * library has them, for the GNU C library.  FreeBSD's C locale has
 * the "NONE" encoding: every byte is one character whose code is the
 * byte's value, and every wide character from 0 to UCHAR_MAX is one
 * byte (lib/libc/locale/none.c).  The GNU C library's C locale is
 * ASCII and rejects the bytes 0x80 to 0xff with EILSEQ, so FreeBSD's
 * programs fail on them there ("Illegal byte sequence") where FreeBSD
 * reads them.  In a locale whose character set is the GNU C library's
 * ASCII these functions behave as FreeBSD's "NONE"; in any other
 * locale they are the GNU C library's (compat/include/linux/wchar.h
 * and stdlib.h).
 *
 * musl's C locale is byte-based as well, but reads the bytes 0x80 to
 * 0xff as the wide characters 0xdf80 to 0xdfff, and classes and
 * changes the case of the wide characters 0x80 to 0xff as Unicode
 * does.  The same conversions are used with musl, whose C locale's
 * character set is "ASCII", and so are the character classes of
 * FreeBSD's C locale: none for 0x80 to 0xff, and no case change
 * (compat/include/linux/wctype.h).
 */
#define	MKFB_MB_REAL
#include <errno.h>
#include <langinfo.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

#ifdef __linux__

size_t	mkfb_mbrlen(const char * __restrict, size_t, mbstate_t * __restrict);
size_t	mkfb_mbrtowc(wchar_t * __restrict, const char * __restrict, size_t,
	    mbstate_t * __restrict);
size_t	mkfb_mbsnrtowcs(wchar_t * __restrict, const char ** __restrict,
	    size_t, size_t, mbstate_t * __restrict);
size_t	mkfb_mbsrtowcs(wchar_t * __restrict, const char ** __restrict,
	    size_t, mbstate_t * __restrict);
size_t	mkfb_mbstowcs(wchar_t * __restrict, const char * __restrict, size_t);
int	mkfb_mblen(const char *, size_t);
int	mkfb_mbtowc(wchar_t * __restrict, const char * __restrict, size_t);
size_t	mkfb_wcrtomb(char * __restrict, wchar_t, mbstate_t * __restrict);
size_t	mkfb_wcsnrtombs(char * __restrict, const wchar_t ** __restrict,
	    size_t, size_t, mbstate_t * __restrict);
size_t	mkfb_wcsrtombs(char * __restrict, const wchar_t ** __restrict,
	    size_t, mbstate_t * __restrict);
size_t	mkfb_wcstombs(char * __restrict, const wchar_t * __restrict, size_t);
int	mkfb_wctomb(char *, wchar_t);
wint_t	mkfb_btowc(int);
int	mkfb_wctob(wint_t);

/* Whether the current locale is the C library's ASCII one. */
static int
bytes_locale(void)
{
	const char *cs;

	if (MB_CUR_MAX != 1)
		return (0);
	cs = nl_langinfo(CODESET);
	return (strcmp(cs, "ANSI_X3.4-1968") == 0 || strcmp(cs, "ASCII") == 0);
}

size_t
mkfb_mbrtowc(wchar_t * __restrict pwc, const char * __restrict s, size_t n,
    mbstate_t * __restrict ps)
{

	if (!bytes_locale())
		return (mbrtowc(pwc, s, n, ps));
	if (s == NULL)
		return (0);
	if (n == 0)
		return ((size_t)-2);
	if (pwc != NULL)
		*pwc = (unsigned char)*s;
	return (*s == '\0' ? 0 : 1);
}

size_t
mkfb_mbrlen(const char * __restrict s, size_t n, mbstate_t * __restrict ps)
{

	if (!bytes_locale())
		return (mbrlen(s, n, ps));
	return (mkfb_mbrtowc(NULL, s, n, ps));
}

int
mkfb_mbtowc(wchar_t * __restrict pwc, const char * __restrict s, size_t n)
{

	if (!bytes_locale())
		return (mbtowc(pwc, s, n));
	if (s == NULL)
		return (0);
	if (n == 0) {
		errno = EILSEQ;
		return (-1);
	}
	if (pwc != NULL)
		*pwc = (unsigned char)*s;
	return (*s == '\0' ? 0 : 1);
}

int
mkfb_mblen(const char *s, size_t n)
{

	if (!bytes_locale())
		return (mblen(s, n));
	return (mkfb_mbtowc(NULL, s, n));
}

size_t
mkfb_mbsnrtowcs(wchar_t * __restrict dst, const char ** __restrict src,
    size_t nms, size_t len, mbstate_t * __restrict ps)
{
	const char *s;
	size_t nchr;

	if (!bytes_locale())
		return (mbsnrtowcs(dst, src, nms, len, ps));
	if (dst == NULL)
		return (strnlen(*src, nms));
	s = *src;
	nchr = 0;
	while (len-- > 0 && nms-- > 0) {
		if ((*dst++ = (unsigned char)*s++) == L'\0') {
			*src = NULL;
			return (nchr);
		}
		nchr++;
	}
	*src = s;
	return (nchr);
}

size_t
mkfb_mbsrtowcs(wchar_t * __restrict dst, const char ** __restrict src,
    size_t len, mbstate_t * __restrict ps)
{

	if (!bytes_locale())
		return (mbsrtowcs(dst, src, len, ps));
	return (mkfb_mbsnrtowcs(dst, src, SIZE_MAX, len, ps));
}

size_t
mkfb_mbstowcs(wchar_t * __restrict dst, const char * __restrict src,
    size_t n)
{
	const char *s;

	if (!bytes_locale())
		return (mbstowcs(dst, src, n));
	s = src;
	return (mkfb_mbsnrtowcs(dst, &s, SIZE_MAX, n, NULL));
}

size_t
mkfb_wcrtomb(char * __restrict s, wchar_t wc, mbstate_t * __restrict ps)
{

	if (!bytes_locale())
		return (wcrtomb(s, wc, ps));
	if (s == NULL)
		return (1);
	if (wc < 0 || wc > UCHAR_MAX) {
		errno = EILSEQ;
		return ((size_t)-1);
	}
	*s = (unsigned char)wc;
	return (1);
}

int
mkfb_wctomb(char *s, wchar_t wc)
{

	if (!bytes_locale())
		return (wctomb(s, wc));
	if (s == NULL)
		return (0);
	return ((int)mkfb_wcrtomb(s, wc, NULL));
}

size_t
mkfb_wcsnrtombs(char * __restrict dst, const wchar_t ** __restrict src,
    size_t nwc, size_t len, mbstate_t * __restrict ps)
{
	const wchar_t *s;
	size_t nbytes;

	if (!bytes_locale())
		return (wcsnrtombs(dst, src, nwc, len, ps));
	s = *src;
	nbytes = 0;
	if (dst == NULL) {
		for (; nwc-- > 0; s++) {
			if (*s < 0 || *s > UCHAR_MAX) {
				errno = EILSEQ;
				return ((size_t)-1);
			}
			if (*s == L'\0')
				return (nbytes);
			nbytes++;
		}
		return (nbytes);
	}
	while (len-- > 0 && nwc-- > 0) {
		if (*s < 0 || *s > UCHAR_MAX) {
			*src = s;
			errno = EILSEQ;
			return ((size_t)-1);
		}
		if ((*dst++ = (unsigned char)*s++) == '\0') {
			*src = NULL;
			return (nbytes);
		}
		nbytes++;
	}
	*src = s;
	return (nbytes);
}

size_t
mkfb_wcsrtombs(char * __restrict dst, const wchar_t ** __restrict src,
    size_t len, mbstate_t * __restrict ps)
{

	if (!bytes_locale())
		return (wcsrtombs(dst, src, len, ps));
	return (mkfb_wcsnrtombs(dst, src, SIZE_MAX, len, ps));
}

size_t
mkfb_wcstombs(char * __restrict dst, const wchar_t * __restrict src,
    size_t n)
{
	const wchar_t *s;

	if (!bytes_locale())
		return (wcstombs(dst, src, n));
	s = src;
	return (mkfb_wcsnrtombs(dst, &s, SIZE_MAX, n, NULL));
}

wint_t
mkfb_btowc(int c)
{

	if (!bytes_locale())
		return (btowc(c));
	if (c == EOF)
		return (WEOF);
	return ((unsigned char)c);
}

int
mkfb_wctob(wint_t wc)
{

	if (!bytes_locale())
		return (wctob(wc));
	if (wc == WEOF || wc > UCHAR_MAX)
		return (EOF);
	return ((int)wc);
}

#ifndef __GLIBC__
/* FreeBSD's C locale classes the characters 0x80 to 0xff as nothing. */
static int
high_byte(wint_t wc)
{

	return (wc >= 0x80 && wc <= UCHAR_MAX && bytes_locale());
}

#define	MKFB_ISW(name)							\
int	mkfb_##name(wint_t);						\
int									\
mkfb_##name(wint_t wc)							\
{									\
									\
	return (high_byte(wc) ? 0 : name(wc));				\
}

MKFB_ISW(iswalnum)
MKFB_ISW(iswalpha)
MKFB_ISW(iswblank)
MKFB_ISW(iswcntrl)
MKFB_ISW(iswdigit)
MKFB_ISW(iswgraph)
MKFB_ISW(iswlower)
MKFB_ISW(iswprint)
MKFB_ISW(iswpunct)
MKFB_ISW(iswspace)
MKFB_ISW(iswupper)
MKFB_ISW(iswxdigit)

int	mkfb_iswctype(wint_t, wctype_t);
wint_t	mkfb_towlower(wint_t);
wint_t	mkfb_towupper(wint_t);

int
mkfb_iswctype(wint_t wc, wctype_t desc)
{

	return (high_byte(wc) ? 0 : iswctype(wc, desc));
}

wint_t
mkfb_towlower(wint_t wc)
{

	return (high_byte(wc) ? wc : towlower(wc));
}

wint_t
mkfb_towupper(wint_t wc)
{

	return (high_byte(wc) ? wc : towupper(wc));
}
#endif /* !__GLIBC__ */

#endif /* __linux__ */
