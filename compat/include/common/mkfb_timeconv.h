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
 * mkfreebase: FreeBSD's <timeconv.h> (include/timeconv.h), conversions
 * between time_t and fixed-width times, for the hosts without the
 * header (Linux, NetBSD, OpenBSD; <timeconv.h> in each one's directory
 * includes this one).  macOS has the header.
 */
#ifndef _MKFB_TIMECONV_H_
#define	_MKFB_TIMECONV_H_

#include <stdint.h>
#include <time.h>

typedef int32_t	__time32_t;
typedef int64_t	__time64_t;

static inline time_t
_time32_to_time(__time32_t t32)
{
	return ((time_t)t32);
}

static inline __time32_t
_time_to_time32(time_t t)
{
	return ((__time32_t)t);
}

static inline time_t
_time64_to_time(__time64_t t64)
{
	return ((time_t)t64);
}

static inline __time64_t
_time_to_time64(time_t t)
{
	return ((__time64_t)t);
}

static inline long
_time_to_long(time_t t)
{
	return ((long)t);
}

static inline time_t
_long_to_time(long tlong)
{
	return ((time_t)tlong);
}

static inline int
_time_to_int(time_t t)
{
	return ((int)t);
}

static inline time_t
_int_to_time(int tint)
{
	return ((time_t)tint);
}

#endif /* !_MKFB_TIMECONV_H_ */
