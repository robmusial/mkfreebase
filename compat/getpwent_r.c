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
 * FreeBSD's getpwent_r(3) on macOS and OpenBSD, on getpwent(3): the
 * entry is copied into the caller's buffer.  As on FreeBSD, the end of
 * the database gives 0 with *result set to NULL, and a buffer too
 * small for the entry gives ERANGE.
 */
#if defined(__APPLE__) || defined(__OpenBSD__)

#include <sys/types.h>
#include <errno.h>
#include <pwd.h>
#include <string.h>

static int
copystr(char **dst, const char *src, char **bp, char *end)
{
	size_t n;

	if (src == NULL) {
		*dst = NULL;
		return (0);
	}
	n = strlen(src) + 1;
	if ((size_t)(end - *bp) < n)
		return (-1);
	memcpy(*bp, src, n);
	*dst = *bp;
	*bp += n;
	return (0);
}

int
getpwent_r(struct passwd *pwd, char *buf, size_t len, struct passwd **result)
{
	struct passwd *p;
	char *bp, *end;
	int error, saved;

	*result = NULL;
	saved = errno;
	errno = 0;
	p = getpwent();
	error = errno;
	errno = saved;
	if (p == NULL)
		return (error);
	*pwd = *p;
	bp = buf;
	end = buf + len;
	if (copystr(&pwd->pw_name, p->pw_name, &bp, end) == -1 ||
	    copystr(&pwd->pw_passwd, p->pw_passwd, &bp, end) == -1 ||
	    copystr(&pwd->pw_class, p->pw_class, &bp, end) == -1 ||
	    copystr(&pwd->pw_gecos, p->pw_gecos, &bp, end) == -1 ||
	    copystr(&pwd->pw_dir, p->pw_dir, &bp, end) == -1 ||
	    copystr(&pwd->pw_shell, p->pw_shell, &bp, end) == -1)
		return (ERANGE);
	*result = pwd;
	return (0);
}

#endif /* __APPLE__ || __OpenBSD__ */
