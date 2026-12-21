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
 * strftime(3) with FreeBSD's %+ and %v on Linux (see
 * compat/include/linux/time.h).  For %+ FreeBSD takes the locale's
 * date_fmt; the GNU C library has it as _DATE_FMT, and the C locale's
 * is FreeBSD's "%a %b %e %H:%M:%S %Z %Y", which is used where the host
 * has none (musl).  musl's strftime(3) also lacks %k and %l, the hour
 * on the 24-hour and the 12-hour clock padded with a space, which are
 * put in here as text.
 */
#ifdef __linux__

#define	MKFB_TIME_REAL
#include <langinfo.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#undef nl_langinfo

size_t	mkfb_strftime(char * __restrict, size_t, const char * __restrict,
	    const struct tm * __restrict);

size_t
mkfb_strftime(char * __restrict s, size_t maxsize,
    const char * __restrict format, const struct tm * __restrict tm)
{
	const char *p, *ins, *datefmt;
	char *fmt, *q;
	size_t len, n, rv;
#ifndef __GLIBC__
	char hour[3];
	int h;
#endif

	if (strstr(format, "%+") == NULL && strstr(format, "%v") == NULL
#ifndef __GLIBC__
	    && strstr(format, "%k") == NULL && strstr(format, "%l") == NULL
#endif
	    )
		return (strftime(s, maxsize, format, tm));
#ifdef _DATE_FMT
	datefmt = nl_langinfo(_DATE_FMT);
#else
	datefmt = NULL;		/* musl has no date_fmt */
#endif
	if (datefmt == NULL || *datefmt == '\0')
		datefmt = "%a %b %e %H:%M:%S %Z %Y";
	/* Each conversion of two characters grows to at most this. */
	len = strlen(datefmt) > 8 ? strlen(datefmt) : 8;
	n = strlen(format) * len / 2 + 1;
	if ((fmt = malloc(n)) == NULL)
		return (0);
	for (p = format, q = fmt; *p != '\0'; p++) {
		if (p[0] == '%' && p[1] == '%') {
			*q++ = *p++;
			*q++ = *p;
			continue;
		}
		ins = NULL;
		if (p[0] == '%' && p[1] == '+')
			ins = datefmt;
		else if (p[0] == '%' && p[1] == 'v')
			ins = "%e-%b-%Y";
#ifndef __GLIBC__
		else if (p[0] == '%' && (p[1] == 'k' || p[1] == 'l')) {
			h = tm->tm_hour;
			if (p[1] == 'l' && (h %= 12) == 0)
				h = 12;
			hour[0] = h < 10 ? ' ' : (char)('0' + h / 10);
			hour[1] = (char)('0' + h % 10);
			hour[2] = '\0';
			ins = hour;
		}
#endif
		if (ins != NULL) {
			len = strlen(ins);
			memcpy(q, ins, len);
			q += len;
			p++;
		} else
			*q++ = *p;
	}
	*q = '\0';
	rv = strftime(s, maxsize, fmt, tm);
	free(fmt);
	return (rv);
}

#endif /* __linux__ */
