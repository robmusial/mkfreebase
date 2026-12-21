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
 * mkfreebase: gai_strerror(3) with FreeBSD's messages
 * (compat/gai_strerror.c); the hosts word them differently and number
 * the errors differently.
 */
#include_next <netdb.h>

#ifndef _MKFB_NETDB_H_
#define	_MKFB_NETDB_H_

#include <sys/cdefs.h>
#include <mkfb_config.h>

/* FreeBSD's and the GNU C library's <netdb.h> have it; musl's not. */
#ifndef _PATH_SERVICES
#define	_PATH_SERVICES	"/etc/services"
#endif

/* rresvport_af(3), which musl lacks (compat/rresvport.c). */
#ifndef MKFB_HAVE_RRESVPORT_AF
__BEGIN_DECLS
int	rresvport_af(int *, int);
__END_DECLS
#endif

/* rcmd(3), which musl lacks (compat/rcmd.c). */
#ifndef MKFB_HAVE_RCMD
__BEGIN_DECLS
int	rcmd(char **, int, const char *, const char *, const char *, int *);
__END_DECLS
#endif

/* innetgr(3) and getnetgrent(3), which musl lacks (compat/innetgr.c). */
#ifndef MKFB_HAVE_INNETGR
__BEGIN_DECLS
int	innetgr(const char *, const char *, const char *, const char *);
void	setnetgrent(const char *);
int	getnetgrent(char **, char **, char **);
void	endnetgrent(void);
__END_DECLS
#endif

#if !defined(__cplusplus) && !defined(MKFB_GAI_STRERROR_REAL)
const char	*mkfb_gai_strerror(int);
#undef	gai_strerror
#define	gai_strerror(e)	mkfb_gai_strerror(e)
#endif

#endif /* !_MKFB_NETDB_H_ */
