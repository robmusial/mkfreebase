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
 * mkfreebase: FreeBSD's strftime(3) has conversions that the GNU C
 * library's lacks: %+ (the date(1) format of the locale) and %v (day,
 * month and year, "%e-%b-%Y").  compat/strftime.c expands them and
 * passes the rest to the host's strftime(3).
 */
#include_next <time.h>

#if !defined(_MKFB_LINUX_TIME_H_) && !defined(MKFB_TIME_REAL)
#define	_MKFB_LINUX_TIME_H_

#include <sys/cdefs.h>

#include <stddef.h>

__BEGIN_DECLS
size_t	mkfb_strftime(char * __restrict, size_t, const char * __restrict,
	    const struct tm * __restrict);
__END_DECLS
/* C only: C++ code names it std::strftime. */
#ifndef __cplusplus
#define	strftime	mkfb_strftime
#endif

/* FreeBSD's %s on musl (compat/strptime.c). */
#if !defined(__GLIBC__) && !defined(__cplusplus)
__BEGIN_DECLS
char	*mkfb_strptime(const char * __restrict, const char * __restrict,
	    struct tm * __restrict);
__END_DECLS
#define	strptime	mkfb_strptime
#endif

#endif
