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
 * strptime(3) with FreeBSD's %s, the seconds since the Epoch, on
 * musl, whose strptime(3) accepts %s but leaves *tm unchanged.  The
 * format is taken apart at each %s: the parts between are given to
 * the C library's strptime(3) in turn, and %s reads the number and
 * sets *tm to that time in the local time zone, as FreeBSD does.
 */
#if defined(__linux__) && !defined(__GLIBC__)

#define	MKFB_TIME_REAL
#include <ctype.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

char	*mkfb_strptime(const char * __restrict, const char * __restrict,
	    struct tm * __restrict);

char *
mkfb_strptime(const char * __restrict buf, const char * __restrict fmt,
    struct tm * __restrict tm)
{
	const char *p, *s;
	char *part, *end;
	long long v;
	time_t t;
	size_t n;

	if (strstr(fmt, "%s") == NULL)
		return (strptime(buf, fmt, tm));
	if ((part = malloc(strlen(fmt) + 1)) == NULL)
		return (NULL);
	for (p = fmt; *p != '\0';) {
		/* The next %s that is not part of %%. */
		for (s = p; *s != '\0'; s++) {
			if (s[0] == '%' && s[1] == '%') {
				s++;
				continue;
			}
			if (s[0] == '%' && s[1] == 's')
				break;
		}
		if (s > p) {
			n = (size_t)(s - p);
			memcpy(part, p, n);
			part[n] = '\0';
			if ((buf = strptime(buf, part, tm)) == NULL)
				break;
		}
		if (*s == '\0')
			break;
		while (isspace((unsigned char)*buf))
			buf++;
		errno = 0;
		v = strtoll(buf, &end, 10);
		t = (time_t)v;
		if (end == buf || errno != 0 || localtime_r(&t, tm) == NULL) {
			buf = NULL;
			break;
		}
		buf = end;
		p = s + 2;
	}
	free(part);
	return ((char *)buf);
}

#endif /* __linux__ && !__GLIBC__ */
