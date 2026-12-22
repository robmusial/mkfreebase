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
 * mkfreebase: FreeBSD's <unistd.h> declares fflagstostr(3) and
 * strtofflags(3) with u_long flags; OpenBSD's C library has both with
 * u_int32_t flags.  OpenBSD's declarations are renamed out of the way,
 * and libmkfb has FreeBSD's, from its C library
 * (lib/libc/gen/strtofflags.c).  And AT_RESOLVE_BENEATH for the calls
 * declared here (compat/beneath_bsd.c), and SEEK_DATA and SEEK_HOLE
 * (compat/seekhole.c).
 */
#define	fflagstostr	__mkfb_openbsd_fflagstostr
#define	strtofflags	__mkfb_openbsd_strtofflags
#include_next <unistd.h>
#undef	fflagstostr
#undef	strtofflags

#ifndef _MKFB_OPENBSD_UNISTD_H_
#define	_MKFB_OPENBSD_UNISTD_H_

#include <sys/cdefs.h>
#include <sys/types.h>

__BEGIN_DECLS
char	*fflagstostr(u_long);
int	 strtofflags(char **, u_long *, u_long *);
__END_DECLS

#include <mkfb_beneath.h>
#include <mkfb_seekhole.h>

/*
 * A program built with MKFB_NO_PLEDGE does not call pledge(2), as on
 * FreeBSD, which has none (mk/mkfb.post.mk names the programs).
 */
#ifdef MKFB_NO_PLEDGE
#define	pledge(promises, execpromises)	0
#endif

#endif /* !_MKFB_OPENBSD_UNISTD_H_ */
