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
 * mkfreebase: limits that FreeBSD's <limits.h> defines and the host's
 * may not.  The values are FreeBSD's (sys/sys/syslimits.h,
 * sys/x86/include/_limits.h).
 */
#include_next <limits.h>

#ifndef _MKFB_LIMITS_H_
#define	_MKFB_LIMITS_H_

#ifndef ARG_MAX
#define	ARG_MAX		(2 * 256 * 1024)
#endif
#ifndef UQUAD_MAX
#define	UQUAD_MAX	__UINT64_MAX__
#endif
#ifndef QUAD_MAX
#define	QUAD_MAX	__INT64_MAX__
#endif
#ifndef QUAD_MIN
#define	QUAD_MIN	(-__INT64_MAX__ - 1)
#endif
#ifndef SIZE_T_MAX
#define	SIZE_T_MAX	__SIZE_MAX__
#endif
/*
 * off_t is a signed 64-bit type on both hosts, as on FreeBSD.  FreeBSD's
 * cross-build headers give OFF_MAX as UINT64_MAX on Linux
 * (tools/build/cross-build/include/linux/limits.h), with which dd's
 * check for an offset that overflows never fires.
 */
/*
 * FreeBSD's default nice value is 0 (sys/param.h), and its programs
 * compare nice values in -20 to 19 against it: ps(1) marks a process
 * below it with '<'.  glibc and macOS define NZERO as 20.
 */
#undef	NZERO
#define	NZERO		0
#undef	OFF_MAX
#undef	OFF_MIN
#define	OFF_MAX		__INT64_MAX__
#define	OFF_MIN		(-__INT64_MAX__ - 1)

/*
 * The message catalogue limits are FreeBSD's (include/limits.h).  glibc
 * gives several as INT_MAX, and nl(1) declares a buffer of NL_TEXTMAX
 * bytes on the stack, 2 GB with glibc's value.
 */
#undef	NL_ARGMAX
#undef	NL_MSGMAX
#undef	NL_SETMAX
#undef	NL_TEXTMAX
#undef	NL_LANGMAX
#undef	NL_NMAX
#define	NL_ARGMAX	4096
#define	NL_MSGMAX	32767
#define	NL_SETMAX	255
#define	NL_TEXTMAX	2048
#define	NL_LANGMAX	31
#define	NL_NMAX		1

#endif /* !_MKFB_LIMITS_H_ */
