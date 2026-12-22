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
 * mkfreebase: OpenBSD's <stdlib.h> with FreeBSD's declarations of the
 * functions that FreeBSD's tools/build compiles for every host that is
 * not FreeBSD (reallocf(3), getcap(3)) or for macOS only
 * (secure_getenv(3), which libmkfb has for OpenBSD).  OpenBSD's
 * cgetmatch(3) takes a pointer to char where FreeBSD's takes one to
 * const char; its declaration is renamed, so that FreeBSD's getcap.c
 * and its callers see FreeBSD's.  libegacy, which has FreeBSD's
 * getcap.c, comes before the C library in every link.  In C++,
 * <cstdlib> includes OpenBSD's header past this one, so OpenBSD's
 * declaration stands; FreeBSD's C++ code does not call it.
 */
#ifndef _MKFB_CB_OPENBSD_STDLIB_H_
#define	_MKFB_CB_OPENBSD_STDLIB_H_
#define	cgetmatch	__mkfb_openbsd_cgetmatch
#endif
#include_next <stdlib.h>
#ifndef _MKFB_CB_OPENBSD_STDLIB_H2_
#define	_MKFB_CB_OPENBSD_STDLIB_H2_
#undef cgetmatch

#include <sys/cdefs.h>
#include <sys/types.h>

__BEGIN_DECLS
#ifndef __cplusplus
int	 cgetmatch(const char *, const char *);
#endif
void	*reallocf(void *, size_t);
char	*secure_getenv(const char *);
__END_DECLS

#endif /* !_MKFB_CB_OPENBSD_STDLIB_H2_ */
