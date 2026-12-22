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
 * mkfreebase: FreeBSD's O_RESOLVE_BENEATH and AT_RESOLVE_BENEATH on
 * NetBSD and OpenBSD: the path must not leave the directory it starts
 * from.  compat/beneath_bsd.c does the lookup; the calls that take the
 * flags are renamed to it.  open(2) and openat(2) also fail with
 * FreeBSD's EMLINK for a symbolic link opened with O_NOFOLLOW.
 * Included by <fcntl.h>, <sys/stat.h> and <unistd.h> in
 * compat/include/netbsd and compat/include/openbsd.  The flag values
 * are bits that neither system uses.
 */
#ifndef _MKFB_BENEATH_H_
#define	_MKFB_BENEATH_H_

#include <sys/cdefs.h>
#include <sys/types.h>

#ifndef O_RESOLVE_BENEATH
#define	O_RESOLVE_BENEATH	0x40000000
#endif
#ifndef AT_RESOLVE_BENEATH
#define	AT_RESOLVE_BENEATH	0x40000000
#endif

struct stat;
struct timespec;

__BEGIN_DECLS
int	mkfb_open(const char *, int, ...);
int	mkfb_openat(int, const char *, int, ...);
int	mkfb_fstatat(int, const char *, struct stat *, int);
int	mkfb_unlinkat(int, const char *, int);
int	mkfb_fchmodat(int, const char *, mode_t, int);
int	mkfb_fchownat(int, const char *, uid_t, gid_t, int);
int	mkfb_utimensat(int, const char *, const struct timespec *, int);
__END_DECLS

/* Not in compat/beneath_bsd.c, which calls the host's. */
#ifndef MKFB_BENEATH_IMPL
#define	openat		mkfb_openat
#define	fstatat		mkfb_fstatat
#define	unlinkat	mkfb_unlinkat
#define	fchmodat	mkfb_fchmodat
#define	fchownat	mkfb_fchownat
#define	utimensat	mkfb_utimensat
/*
 * Function-like, so that struct members named open are left alone;
 * not in C++, where calls such as stream.open() would be rewritten.
 */
#ifndef __cplusplus
#undef	open
#define	open(...)	mkfb_open(__VA_ARGS__)
#endif
#endif

#endif /* !_MKFB_BENEATH_H_ */
