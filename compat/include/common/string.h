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
 * mkfreebase: FreeBSD's strverscmp(3) and memrchr(3), where the host
 * lacks them; the functions are FreeBSD's lib/libc/string/strverscmp.c
 * and memrchr.c.
 */
#include_next <string.h>

#ifndef _MKFB_STRING_H_
#define	_MKFB_STRING_H_

#include <sys/cdefs.h>

#include <mkfb_config.h>

#ifndef MKFB_HAVE_STRVERSCMP
int	strverscmp(const char *, const char *);
#endif
#ifndef MKFB_HAVE_MEMRCHR
void	*memrchr(const void *, int, size_t);
#endif

/* FreeBSD declares strmode(3) here, NetBSD in <unistd.h>. */
#ifdef __NetBSD__
#include <sys/types.h>
__BEGIN_DECLS
void	strmode(mode_t, char *);
__END_DECLS
#endif

/*
 * strerror(3) and strerror_r(3) with FreeBSD's messages
 * (compat/strerror.c); strerror_r(3) is the POSIX one, returning int,
 * as on FreeBSD.
 */
#ifndef MKFB_STRERROR_REAL
#include <stddef.h>
__BEGIN_DECLS
char	*mkfb_strerror(int);
int	mkfb_strerror_r(int, char *, size_t);
char	*mkfb_strsignal(int);
__END_DECLS
/*
 * C only: C++ code names these std::strerror, which the renaming would
 * break, and keeps the host's messages (the test framework, ATF).
 */
#ifndef __cplusplus
#undef	strerror
#undef	strerror_r
#define	strerror(e)		mkfb_strerror(e)
#define	strerror_r(e, b, l)	mkfb_strerror_r((e), (b), (l))
/* FreeBSD's descriptions of the signals (compat/signal.c). */
#undef	strsignal
#define	strsignal(s)		mkfb_strsignal(s)
#endif
#endif

#endif /* !_MKFB_STRING_H_ */
