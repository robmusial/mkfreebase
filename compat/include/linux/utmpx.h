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
 * mkfreebase: on 64-bit Linux, struct utmpx's ut_tv is a pair of
 * 32-bit integers, not a struct timeval, so FreeBSD's
 * gettimeofday(&ut.ut_tv, NULL) does not compile.  Choose the function
 * by the argument's type: a struct timeval goes to gettimeofday(2),
 * anything else to compat/utmpx.c, which fills the pair.  ctime(3)
 * of ut_tv.tv_sec and FreeBSD's SHUTDOWN_TIME, below, likewise.
 * musl's struct utmpx has a member named __unused, which FreeBSD's
 * <sys/cdefs.h> defines as a macro (tools/build's workaround).
 */
#include "__unused_workaround_start.h"
#include_next <utmpx.h>
#include "__unused_workaround_end.h"

#ifndef _MKFB_UTMPX_H_
#define	_MKFB_UTMPX_H_

/*
 * The utmpx file's name, which the GNU C library gives as _PATH_UTMPX
 * (tcsh's watch reads the file).  musl keeps no such file; its own
 * <utmp.h> names /dev/null/utmp.
 */
#if !defined(_PATH_UTMPX) && !defined(__UTMPX_FILE) && !defined(UTMPX_FILE)
#include <utmp.h>
#define	_PATH_UTMPX	_PATH_UTMP
#endif

#include <sys/time.h>

int	mkfb_gettimeofday_ut(void *, void *);
#define	gettimeofday(tv, tz)						\
	_Generic((tv),							\
	    struct timeval *: gettimeofday,				\
	    default: mkfb_gettimeofday_ut)((tv), (tz))

/*
 * The same for ctime(3) of ut_tv.tv_sec, a 32-bit integer there
 * (getent utmpx): an argument that is not a time_t is converted.
 */
#include <stdint.h>
#include <time.h>

static __inline char *
mkfb_ctime_ut(const int32_t *t)
{
	time_t tt = *t;

	return (ctime(&tt));
}
/* Unsigned in newer versions of the GNU C library (Fedora 44). */
static __inline char *
mkfb_ctime_uut(const uint32_t *t)
{
	time_t tt = *t;

	return (ctime(&tt));
}
#define	ctime(t)							\
	_Generic((t),							\
	    const int32_t *: mkfb_ctime_ut,				\
	    int32_t *: mkfb_ctime_ut,					\
	    const uint32_t *: mkfb_ctime_uut,				\
	    uint32_t *: mkfb_ctime_uut,					\
	    default: ctime)(t)

/*
 * FreeBSD's record of a shutdown.  Linux writes none; a value that no
 * Linux record has, so that the programs' cases stay distinct.
 */
#ifndef SHUTDOWN_TIME
#define	SHUTDOWN_TIME	0x7f
#endif

#endif /* !_MKFB_UTMPX_H_ */
