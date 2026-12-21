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
 * catgets(3) and catclose(3) on musl, for the catalogue a failed
 * catopen(3) returns (compat/include/linux/nl_types.h).
 */
#if defined(__linux__) && !defined(__GLIBC__)

#define	MKFB_CATGETS_REAL
#include <errno.h>
#include <nl_types.h>
#include <stddef.h>

char	*mkfb_catgets(nl_catd, int, int, const char *);
int	mkfb_catclose(nl_catd);

char *
mkfb_catgets(nl_catd catd, int set_id, int msg_id, const char *s)
{

	if (catd == (nl_catd)-1 || catd == NULL)
		return ((char *)s);
	return (catgets(catd, set_id, msg_id, s));
}

int
mkfb_catclose(nl_catd catd)
{

	if (catd == (nl_catd)-1 || catd == NULL) {
		errno = EBADF;
		return (-1);
	}
	return (catclose(catd));
}

#endif /* __linux__ && !__GLIBC__ */
