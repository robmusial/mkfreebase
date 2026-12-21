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
 * mkfreebase: FreeBSD's ALIGN() and ALIGNBYTES, which FreeBSD's
 * <sys/param.h> gets from <machine/param.h> and glibc's lacks.  Both
 * of FreeBSD's 64-bit platforms (amd64 and arm64) align to 8 bytes.
 */

/*
 * The GNU C library's <sys/param.h> reaches <bits/struct_mutex.h>,
 * which in some versions (Ubuntu's 2.43) has a member named __unused,
 * the name of a macro of FreeBSD's <sys/cdefs.h>.  In C that is a
 * warning, in C++ an error.  For C++ the C library's thread types are
 * read first, with the macro set aside; FreeBSD's <sys/cdefs.h> is
 * read before, so that it does not define the macro in between.
 */
#if defined(__cplusplus) && __has_include(<bits/pthreadtypes.h>)
#include <sys/cdefs.h>
#ifdef __unused
#define	_MKFB_PARAM_UNUSED
#undef	__unused
#endif
#include <bits/pthreadtypes.h>
#ifdef _MKFB_PARAM_UNUSED
#undef	_MKFB_PARAM_UNUSED
#define	__unused	__attribute__((__unused__))
#endif
#endif
#include_next <sys/param.h>

#ifndef _MKFB_LINUX_SYS_PARAM_H_
#define	_MKFB_LINUX_SYS_PARAM_H_

#include <stdint.h>

/*
 * FreeBSD's <sys/param.h> includes <sys/signal.h>, and the GNU C
 * library's includes <signal.h>; programs rely on it (rm, du, wc).
 * musl's does not.
 */
#include <signal.h>

/* FreeBSD's and the GNU C library's; musl has none. */
#ifndef NODEV
#define	NODEV		((dev_t)-1)
#endif

#ifndef ALIGNBYTES
#define	ALIGNBYTES	(sizeof(long) - 1)
#endif
#ifndef ALIGN
#define	ALIGN(p)	(((uintptr_t)(p) + ALIGNBYTES) & ~ALIGNBYTES)
#endif

#endif /* !_MKFB_LINUX_SYS_PARAM_H_ */
