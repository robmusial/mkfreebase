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
 * The NIS domain name as FreeBSD's C library gives it, for the GNU C
 * library.  Linux reports a domain name that was never set as
 * "(none)"; FreeBSD's is an empty string.  yp_get_default_domain(3),
 * which the GNU C library lacks (tcp_wrappers' netgroup matching
 * calls it), is FreeBSD's lib/libc/yp/yplib.c without its lock.
 */
#define	MKFB_UNISTD_REAL
#include <string.h>
#include <unistd.h>

#ifdef __linux__

#define	YPERR_NODOM	12		/* <rpcsvc/ypclnt.h> */
#define	YPMAXDOMAIN	64		/* <rpcsvc/yp_prot.h> */

int	mkfb_getdomainname(char *, int);
int	yp_get_default_domain(char **);

int
mkfb_getdomainname(char *name, int namelen)
{

	if (getdomainname(name, (size_t)namelen) == -1)
		return (-1);
	if (namelen > 0 && strcmp(name, "(none)") == 0)
		name[0] = '\0';
	return (0);
}

static char _yp_domain[YPMAXDOMAIN];

int
yp_get_default_domain(char **domp)
{

	*domp = NULL;
	if (_yp_domain[0] == '\0')
		if (mkfb_getdomainname(_yp_domain, sizeof _yp_domain))
			return (YPERR_NODOM);
	*domp = _yp_domain;
	return (0);
}

#endif /* __linux__ */
