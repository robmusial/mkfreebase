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
 * strerror(3), strerror_r(3) and perror(3) with FreeBSD's messages on
 * every host (decided 2026-12-19).  The messages come from FreeBSD's
 * lib/libc/gen/errlst.c through compat/errlst.awk, keyed by name;
 * errors that FreeBSD does not have keep the host's message.
 * compat/include/common/string.h and stdio.h give these functions
 * the public names.
 */
#define	MKFB_STRERROR_REAL
#include <errno.h>
#include <stdio.h>
#include <string.h>

const char	*mkfb_errmsg(int);
const char	*mkfb_errmsg_freebsd(int);
char	*mkfb_strerror(int);
char	*mkfb_strerror_freebsd(int);
int	mkfb_strerror_r(int, char *, size_t);
void	mkfb_perror(const char *);

int
mkfb_strerror_r(int errnum, char *buf, size_t len)
{
	const char *msg;
	size_t n;

	if ((msg = mkfb_errmsg(errnum)) == NULL) {
		if (errnum < 0 || errnum > 4095) {
			n = (size_t)snprintf(buf, len, "Unknown error: %d",
			    errnum);
			return (n >= len ? ERANGE : EINVAL);
		}
		msg = strerror(errnum);
	}
	n = strlcpy(buf, msg, len);
	return (n >= len ? ERANGE : 0);
}

char *
mkfb_strerror(int errnum)
{
	static char buf[128];

	(void)mkfb_strerror_r(errnum, buf, sizeof(buf));
	return (buf);
}

/*
 * strerror(3) of FreeBSD's error number errnum, as FreeBSD's C library
 * gives it, for perror(1) (compat/override/compat/perror_errnum.h).
 */
char *
mkfb_strerror_freebsd(int errnum)
{
	static char buf[128];
	const char *msg;

	if ((msg = mkfb_errmsg_freebsd(errnum)) == NULL) {
		(void)snprintf(buf, sizeof(buf), "Unknown error: %d", errnum);
		errno = EINVAL;
		return (buf);
	}
	(void)strlcpy(buf, msg, sizeof(buf));
	return (buf);
}

void
mkfb_perror(const char *s)
{
	char msg[128];
	int serrno;

	serrno = errno;
	(void)mkfb_strerror_r(serrno, msg, sizeof(msg));
	if (s != NULL && *s != '\0')
		(void)fprintf(stderr, "%s: %s\n", s, msg);
	else
		(void)fprintf(stderr, "%s\n", msg);
	errno = serrno;
}
