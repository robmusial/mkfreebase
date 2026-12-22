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
 * mkfreebase: FreeBSD's strtoimax(3) and strtoumax(3) set errno to
 * EINVAL when the string has no number, as its strtol(3) does; see
 * <stdlib.h> in this directory.  macOS's do so already.
 */
#include_next <inttypes.h>

#ifndef _MKFB_INTTYPES_H_
#define	_MKFB_INTTYPES_H_

#include <sys/cdefs.h>

#if (defined(__linux__) || defined(__NetBSD__) || defined(__OpenBSD__)) && \
    !defined(__cplusplus)
__BEGIN_DECLS
intmax_t	mkfb_strtoimax(const char *, char **, int);
uintmax_t	mkfb_strtoumax(const char *, char **, int);
__END_DECLS
#undef	strtoimax
#undef	strtoumax
#define	strtoimax	mkfb_strtoimax
#define	strtoumax	mkfb_strtoumax
#endif

#endif /* !_MKFB_INTTYPES_H_ */
