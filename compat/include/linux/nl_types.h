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
 * mkfreebase: catgets(3) and catclose(3) given the catalogue that a
 * failed catopen(3) returns, (nl_catd)-1.  FreeBSD's catgets(3) then
 * returns the default string and its catclose(3) fails with EBADF;
 * musl's read through the invalid pointer (tcsh without its message
 * catalogue).  compat/catgets.c checks first.
 */
#include_next <nl_types.h>

#if !defined(_MKFB_LINUX_NL_TYPES_H_) && !defined(MKFB_CATGETS_REAL) && \
    !defined(__GLIBC__)
#define	_MKFB_LINUX_NL_TYPES_H_

#include <sys/cdefs.h>

__BEGIN_DECLS
char	*mkfb_catgets(nl_catd, int, int, const char *);
int	mkfb_catclose(nl_catd);
__END_DECLS

#define	catgets		mkfb_catgets
#define	catclose	mkfb_catclose

#endif
