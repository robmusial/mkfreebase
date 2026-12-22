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
 * mkfreebase: FreeBSD's fmtcheck(3), which OpenBSD lacks; libmkfb has
 * FreeBSD's (lib/libc/gen/fmtcheck.c).  FreeBSD's <stdio.h> also
 * defines va_list, for vdprintf(3), and headers rely on it
 * (<blocklist.h>); OpenBSD's uses __va_list only.
 */
#include_next <stdio.h>

#ifndef _MKFB_OPENBSD_STDIO_H_
#define	_MKFB_OPENBSD_STDIO_H_

#include <sys/cdefs.h>

#ifndef _MKFB_OPENBSD_VA_LIST
#define	_MKFB_OPENBSD_VA_LIST
typedef	__va_list	va_list;
#endif

__BEGIN_DECLS
const char	*fmtcheck(const char *, const char *)
		    __attribute__((__format_arg__(2)));
__END_DECLS

#endif /* !_MKFB_OPENBSD_STDIO_H_ */
