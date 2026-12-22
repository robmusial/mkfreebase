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
 * strtofflags(3), which NetBSD has as flags_to_string(3) and
 * string_to_flags(3) in libutil; libmkfb has FreeBSD's, from its C
 * library (lib/libc/gen/strtofflags.c).  And AT_RESOLVE_BENEATH for
 * the calls declared here (compat/beneath_bsd.c).
 */
/*
 * A program that defines vfork as fork before it includes this header
 * (tcsh's config_p.h) would turn NetBSD's declaration,
 * "pid_t vfork(void) __RENAME(__vfork14)", into one of fork(2) under
 * vfork(2)'s symbol, and every fork(2) of the program into a
 * vfork(2).  The macro is set aside while NetBSD's header is read.
 */
#pragma push_macro("vfork")
#undef	vfork
#include_next <unistd.h>
#pragma pop_macro("vfork")

#ifndef _MKFB_NETBSD_UNISTD_H_
#define	_MKFB_NETBSD_UNISTD_H_

#include <sys/cdefs.h>
#include <sys/types.h>

__BEGIN_DECLS
char	*fflagstostr(u_long);
int	 strtofflags(char **, u_long *, u_long *);
/* FreeBSD's setresuid(2) and setresgid(2) (compat/setresuid.c). */
int	 setresuid(uid_t, uid_t, uid_t);
int	 setresgid(gid_t, gid_t, gid_t);
__END_DECLS

#include <mkfb_beneath.h>
/* SEEK_DATA and SEEK_HOLE (compat/seekhole.c). */
#include <mkfb_seekhole.h>

#endif /* !_MKFB_NETBSD_UNISTD_H_ */
