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
 * mkfreebase: FreeBSD's clock ids that the hosts lack: the _FAST and
 * _PRECISE variants of CLOCK_REALTIME and CLOCK_MONOTONIC (grdc(6)
 * reads CLOCK_REALTIME_FAST) and CLOCK_SECOND.  The _FAST clocks are
 * Linux's _COARSE ones, which give the time of the last tick, as
 * FreeBSD's do; macOS has no such clock and gets the ordinary one.
 */
#include_next <time.h>

#ifndef _MKFB_TIME_H_
#define	_MKFB_TIME_H_

#if defined(__linux__)
#ifndef CLOCK_REALTIME_FAST
#define	CLOCK_REALTIME_FAST	CLOCK_REALTIME_COARSE
#endif
#ifndef CLOCK_MONOTONIC_FAST
#define	CLOCK_MONOTONIC_FAST	CLOCK_MONOTONIC_COARSE
#endif
#ifndef CLOCK_SECOND
#define	CLOCK_SECOND		CLOCK_MONOTONIC_COARSE
#endif
#else
#ifndef CLOCK_REALTIME_FAST
#define	CLOCK_REALTIME_FAST	CLOCK_REALTIME
#endif
#ifndef CLOCK_MONOTONIC_FAST
#define	CLOCK_MONOTONIC_FAST	CLOCK_MONOTONIC
#endif
#ifndef CLOCK_SECOND
#define	CLOCK_SECOND		CLOCK_MONOTONIC
#endif
#endif
#ifndef CLOCK_REALTIME_PRECISE
#define	CLOCK_REALTIME_PRECISE	CLOCK_REALTIME
#endif
#ifndef CLOCK_MONOTONIC_PRECISE
#define	CLOCK_MONOTONIC_PRECISE	CLOCK_MONOTONIC
#endif

/* strptime_l(3), which musl's C library lacks (compat/strptime_l.c). */
#include <mkfb_config.h>
#ifndef MKFB_HAVE_STRPTIME_L
#include <sys/cdefs.h>
#include <locale.h>
__BEGIN_DECLS
char	*strptime_l(const char * __restrict, const char * __restrict,
	    struct tm * __restrict, locale_t);
__END_DECLS
#endif

#endif /* !_MKFB_TIME_H_ */
