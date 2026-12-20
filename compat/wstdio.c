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
 * Wide-character stdio on byte-oriented streams, for the GNU C library
 * (see compat/include/linux/wchar.h).  Characters are converted with
 * mbrtowc(3) and wcrtomb(3) in the current locale.  As in FreeBSD's
 * C library, an invalid or incomplete sequence makes fgetwc(3) return
 * WEOF with errno set to EILSEQ and the stream's error indicator set,
 * and leaves the bytes of the sequence unread.
 */
#define	MKFB_WCHAR_REAL
#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#ifdef __GLIBC__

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

/* The largest result of one wide printf call, in wide characters. */
#define	WPRINTF_MAX	(1024 * 1024)

static void
seterr(FILE *fp)
{

	fp->_flags |= _IO_ERR_SEEN;
	errno = EILSEQ;
}

wint_t
mkfb_fgetwc(FILE *fp)
{
	mbstate_t mbs;
	unsigned char buf[MB_LEN_MAX];
	wchar_t wc;
	size_t n, r;
	int c;

	memset(&mbs, 0, sizeof(mbs));
	flockfile(fp);
	for (n = 0;;) {
		if ((c = getc_unlocked(fp)) == EOF) {
			if (n == 0) {
				funlockfile(fp);
				return (WEOF);
			}
			break;
		}
		buf[n++] = (unsigned char)c;
		r = mbrtowc(&wc, (const char *)&buf[n - 1], 1, &mbs);
		if (r == (size_t)-2 && n < sizeof(buf))
			continue;
		if (r == (size_t)-2 || r == (size_t)-1)
			break;
		funlockfile(fp);
		return (r == 0 ? L'\0' : (wint_t)wc);
	}
	/* Leave the sequence unread, as FreeBSD's fgetwc(3) does. */
	while (n > 0)
		(void)ungetc(buf[--n], fp);
	seterr(fp);
	funlockfile(fp);
	return (WEOF);
}

wint_t
mkfb_getwchar(void)
{

	return (mkfb_fgetwc(stdin));
}

wchar_t *
mkfb_fgetws(wchar_t * __restrict ws, int n, FILE * __restrict fp)
{
	wchar_t *p;
	wint_t wc;

	if (n <= 0) {
		errno = EINVAL;
		return (NULL);
	}
	for (p = ws; n > 1; n--) {
		if ((wc = mkfb_fgetwc(fp)) == WEOF) {
			if (p == ws || ferror(fp))
				return (NULL);
			break;
		}
		*p++ = (wchar_t)wc;
		if (wc == L'\n')
			break;
	}
	*p = L'\0';
	return (ws);
}

wint_t
mkfb_ungetwc(wint_t wc, FILE *fp)
{
	mbstate_t mbs;
	char buf[MB_LEN_MAX];
	size_t n;

	if (wc == WEOF)
		return (WEOF);
	memset(&mbs, 0, sizeof(mbs));
	if ((n = wcrtomb(buf, (wchar_t)wc, &mbs)) == (size_t)-1) {
		seterr(fp);
		return (WEOF);
	}
	while (n > 0)
		if (ungetc((unsigned char)buf[--n], fp) == EOF)
			return (WEOF);
	return (wc);
}

wint_t
mkfb_fputwc(wchar_t wc, FILE *fp)
{
	mbstate_t mbs;
	char buf[MB_LEN_MAX];
	size_t n;

	memset(&mbs, 0, sizeof(mbs));
	if ((n = wcrtomb(buf, wc, &mbs)) == (size_t)-1) {
		seterr(fp);
		return (WEOF);
	}
	if (fwrite(buf, 1, n, fp) != n)
		return (WEOF);
	return ((wint_t)wc);
}

wint_t
mkfb_putwchar(wchar_t wc)
{

	return (mkfb_fputwc(wc, stdout));
}

int
mkfb_fputws(const wchar_t * __restrict ws, FILE * __restrict fp)
{

	for (; *ws != L'\0'; ws++)
		if (mkfb_fputwc(*ws, fp) == WEOF)
			return (-1);
	return (0);
}

int
mkfb_vfwprintf(FILE * __restrict fp, const wchar_t * __restrict fmt,
    va_list ap)
{
	va_list aq;
	wchar_t *buf, *nbuf;
	size_t size;
	int n;

	buf = NULL;
	for (size = 256;; size *= 2) {
		if ((nbuf = realloc(buf, size * sizeof(*buf))) == NULL) {
			free(buf);
			return (-1);
		}
		buf = nbuf;
		va_copy(aq, ap);
		n = vswprintf(buf, size, fmt, aq);
		va_end(aq);
		if (n >= 0)
			break;
		/* vswprintf(3) cannot tell a short buffer from an error. */
		if (size >= WPRINTF_MAX) {
			free(buf);
			seterr(fp);
			return (-1);
		}
	}
	if (mkfb_fputws(buf, fp) != 0)
		n = -1;
	free(buf);
	return (n);
}

int
mkfb_vwprintf(const wchar_t * __restrict fmt, va_list ap)
{

	return (mkfb_vfwprintf(stdout, fmt, ap));
}

int
mkfb_fwprintf(FILE * __restrict fp, const wchar_t * __restrict fmt, ...)
{
	va_list ap;
	int n;

	va_start(ap, fmt);
	n = mkfb_vfwprintf(fp, fmt, ap);
	va_end(ap);
	return (n);
}

int
mkfb_wprintf(const wchar_t * __restrict fmt, ...)
{
	va_list ap;
	int n;

	va_start(ap, fmt);
	n = mkfb_vfwprintf(stdout, fmt, ap);
	va_end(ap);
	return (n);
}

#endif /* __GLIBC__ */

#if defined(__GLIBC__) || defined(__APPLE__)
#ifdef __GLIBC__
#define	FGETWLN	fgetwln
#define	GETWC	mkfb_fgetwc
#else
#define	FGETWLN	mkfb_fgetwln
#define	GETWC	fgetwc
#endif

wchar_t	*FGETWLN(FILE * __restrict, size_t * __restrict);

/*
 * FreeBSD's fgetwln(3): the next line of the stream, newline included,
 * in a buffer that the next call overwrites, not terminated with a
 * null character.  FreeBSD keeps a buffer per stream; one buffer is
 * shared here, which the programs that call it (rev) never notice,
 * since they use a line before reading the next.  On macOS it
 * replaces Apple's, which returns the part of a line before an
 * invalid sequence instead of failing as FreeBSD's does.
 */
wchar_t *
FGETWLN(FILE * __restrict fp, size_t * __restrict lenp)
{
	static wchar_t *buf;
	static size_t size;
	wchar_t *nb;
	size_t len;
	wint_t wc;

	len = 0;
	while ((wc = GETWC(fp)) != WEOF) {
		if (len == size) {
			nb = reallocarray(buf, size == 0 ? 128 : size * 2,
			    sizeof(*buf));
			if (nb == NULL)
				break;
			buf = nb;
			size = size == 0 ? 128 : size * 2;
		}
		buf[len++] = (wchar_t)wc;
		if (wc == L'\n')
			break;
	}
	*lenp = len;
	if (len == 0 || (wc == WEOF && ferror(fp)))
		return (NULL);
	return (buf);
}
#endif /* __GLIBC__ || __APPLE__ */
