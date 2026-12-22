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
 * FreeBSD's strtol(3) family on the GNU C library, NetBSD and OpenBSD:
 * errno is EINVAL when no number was converted
 * (lib/libc/stdlib/strtol.c, "noconv"), which their functions report
 * only through the end pointer.  macOS's functions set EINVAL as
 * FreeBSD's do.
 */
#if defined(__linux__) || defined(__NetBSD__) || defined(__OpenBSD__)

#include <errno.h>
#include <inttypes.h>
#include <stdlib.h>

#undef strtol
#undef strtoll
#undef strtoul
#undef strtoull
#undef strtoimax
#undef strtoumax

#define	MKFB_STRTO(name, type)						\
type									\
mkfb_##name(const char *nptr, char **endptr, int base)			\
{									\
	char *end;							\
	type v;								\
									\
	/* glibc stores no end for a base that is not valid. */	\
	end = (char *)(uintptr_t)nptr;					\
	v = name(nptr, &end, base);					\
	if (end == nptr)						\
		errno = EINVAL;						\
	if (endptr != NULL)						\
		*endptr = end;						\
	return (v);							\
}

MKFB_STRTO(strtol, long)
MKFB_STRTO(strtoll, long long)
MKFB_STRTO(strtoul, unsigned long)
MKFB_STRTO(strtoull, unsigned long long)
MKFB_STRTO(strtoimax, intmax_t)
MKFB_STRTO(strtoumax, uintmax_t)

#endif /* __linux__ || __NetBSD__ || __OpenBSD__ */
