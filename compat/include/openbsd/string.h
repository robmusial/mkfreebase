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
 * mkfreebase: FreeBSD's string functions that OpenBSD lacks:
 * strchrnul(3) and mempcpy(3), and strnstr(3), which libmkfb has from
 * FreeBSD's C library (lib/libc/string/strnstr.c).  FreeBSD's header
 * also defines ssize_t, for swab(3); mkimg(1) relies on it.
 */
#include_next <string.h>

#ifndef _MKFB_OPENBSD_STRING_H_
#define	_MKFB_OPENBSD_STRING_H_

#include <sys/cdefs.h>
#include <sys/_types.h>

#ifndef _SSIZE_T_DEFINED_
#define	_SSIZE_T_DEFINED_
typedef	__ssize_t	ssize_t;
#endif

static __inline char *
strchrnul(const char *p, int ch)
{
	for (; *p != '\0' && *p != (char)ch; p++)
		;
	return ((char *)(__uintptr_t)p);
}

static __inline void *
mempcpy(void *__restrict dst, const void *__restrict src, size_t len)
{
	return ((char *)memcpy(dst, src, len) + len);
}

__BEGIN_DECLS
char	*strnstr(const char *, const char *, size_t);
__END_DECLS

#endif /* !_MKFB_OPENBSD_STRING_H_ */
