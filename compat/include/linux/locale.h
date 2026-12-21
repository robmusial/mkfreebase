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
 * mkfreebase: setlocale(3) with an empty name on musl.  FreeBSD, like
 * POSIX and the GNU C library, takes a category that no environment
 * variable names (LC_ALL, the category's own, LANG) to be the C
 * locale; musl takes it to be C.UTF-8, so that FreeBSD's programs
 * read bytes as UTF-8 where FreeBSD reads them one by one.
 * compat/setlocale.c gives such a category the C locale.
 */
#include_next <locale.h>

#if !defined(_MKFB_LINUX_LOCALE_H_) && !defined(MKFB_SETLOCALE_REAL) && \
    !defined(__GLIBC__) && !defined(__cplusplus)
#define	_MKFB_LINUX_LOCALE_H_

#include <sys/cdefs.h>

__BEGIN_DECLS
char	*mkfb_setlocale(int, const char *);
__END_DECLS

#undef	setlocale
#define	setlocale	mkfb_setlocale

#endif
