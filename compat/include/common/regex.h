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
 * mkfreebase: FreeBSD's <regex.h> (include/regex.h) and FreeBSD's
 * regex(3) on every host, in place of the host's, whose flag values
 * and behaviour differ (the GNU C library's REG_NEWLINE and REG_NOSUB
 * are swapped against FreeBSD's; macOS uses TRE).
 *
 * FreeBSD has two builds of the same sources, libc's and libregex's
 * (with GNU extensions, for grep), which it tells apart by symbol
 * versions.  Here they are told apart by name: mkfb_regcomp and the
 * rest are libc's, compiled into libmkfb; mkfb_libregex_regcomp and
 * the rest are libregex's, for the directories that link libregex
 * (MKFB_LIBREGEX, set by mk/mkfb.post.mk).
 */
#ifndef _MKFB_REGEX_H_
#define	_MKFB_REGEX_H_

#include <sys/types.h>
#include <stddef.h>

#ifdef MKFB_LIBREGEX
#define	regcomp		mkfb_libregex_regcomp
#define	regerror	mkfb_libregex_regerror
#define	regexec		mkfb_libregex_regexec
#define	regfree		mkfb_libregex_regfree
#else
#define	regcomp		mkfb_regcomp
#define	regerror	mkfb_regerror
#define	regexec		mkfb_regexec
#define	regfree		mkfb_regfree
#endif

/* FreeBSD's header names the types by FreeBSD's internal names. */
#define	__size_t	size_t
#define	__off_t		off_t
#include "../../../upstream/freebsd/include/regex.h"
#undef __size_t
#undef __off_t

#endif /* !_MKFB_REGEX_H_ */
