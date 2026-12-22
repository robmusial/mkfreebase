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
 * realpath(3) of FreeBSD's lib/libc/stdlib/realpath.c, unchanged, on
 * musl (compat/include/linux/stdlib.h) and OpenBSD
 * (compat/include/common/stdlib.h).  When it fails, FreeBSD's leaves
 * the path that caused the failure in the caller's buffer, as the GNU
 * C library's and NetBSD's do, and readlink -f prints it for a
 * symbolic link to a missing file; musl's and OpenBSD's leave the
 * buffer as it was.  <limits.h> defines __GLIBC__ on the GNU C
 * library.
 */
#include <limits.h>

#if (defined(__linux__) && !defined(__GLIBC__)) || defined(__OpenBSD__)
#include <sys/cdefs.h>

/* <libsys.h> and <ssp/ssp.h> are FreeBSD's own; neither is needed. */
#define	_LIBSYS_H_
#define	_SSP_SSP_H_
#define	__ssp_real(fun)	mkfb_ ## fun
#ifndef __noinline
#define	__noinline	__attribute__((__noinline__))
#endif
/* FreeBSD's kernel resolves the path first; there is none to ask. */
#define	__sys___realpathat(fd, path, buf, size, flags)	(-1)

char	*mkfb_realpath(const char * __restrict, char * __restrict);

#include "realpath.c"
#endif
