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
 * Linux: the path must not leave the directory it starts from.
 * compat/beneath.c does the lookup with openat2(2) and RESOLVE_BENEATH
 * and reports a violation as EACCES, which FreeBSD's cp(1) also
 * reports for its ENOTCAPABLE.  The calls are renamed only after the
 * GNU C library has declared them.  fstatat(2) is renamed in
 * <sys/stat.h> (compat/stat.c).
 *
 * The GNU C library declares splice(2) here with _GNU_SOURCE; FreeBSD
 * has no such call, and diff(1) has a function of its own of that
 * name.  The host's declaration is renamed out of the way.
 */
#define	splice	mkfb_host_splice
#include_next <fcntl.h>
#undef	splice

#ifndef _MKFB_LINUX_FCNTL_H_
#define	_MKFB_LINUX_FCNTL_H_

#include <sys/cdefs.h>

#include <sys/stat.h>
#include <unistd.h>

/*
 * FreeBSD's O_VERIFY asks mac_veriexec(4) to check the file.  The host
 * has no veriexec, which on FreeBSD makes the flag a no-op.
 */
/* FreeBSD's and the GNU C library's name of O_SYNC; musl has none. */
#ifndef O_FSYNC
#define	O_FSYNC		O_SYNC
#endif

#ifndef O_VERIFY
#define	O_VERIFY	0
#endif
/* FreeBSD's O_SEARCH: a directory opened for lookups only. */
#ifndef O_SEARCH
#define	O_SEARCH	O_PATH
#endif
/*
 * FreeBSD's O_SHLOCK and O_EXLOCK: take a flock(2) lock on the file
 * as it is opened (compat/beneath.c).  Bits that Linux's open(2) does
 * not use; libmkfb removes them before the call.
 */
#ifndef O_SHLOCK
#define	O_SHLOCK	0x01000000
#endif
#ifndef O_EXLOCK
#define	O_EXLOCK	0x02000000
#endif
#ifndef O_RESOLVE_BENEATH
#define	O_RESOLVE_BENEATH	0x10000000	/* not a flag of Linux's */
#endif
#ifndef AT_RESOLVE_BENEATH
#define	AT_RESOLVE_BENEATH	0x40000000	/* not a flag of Linux's */
#endif

__BEGIN_DECLS
int	mkfb_openat(int, const char *, int, ...);
int	mkfb_open(const char *, int, ...);
int	mkfb_unlinkat(int, const char *, int);
int	mkfb_fchmodat(int, const char *, mode_t, int);
int	mkfb_fchownat(int, const char *, uid_t, gid_t, int);
int	mkfb_utimensat(int, const char *, const struct timespec *, int);
__END_DECLS

#define	openat		mkfb_openat
/*
 * Function-like, so that struct members named open are left alone;
 * not in C++, where calls such as stream.open() would be rewritten.
 * A call through a member, p->open(), would be rewritten too; none of
 * the sources built has one.
 */
#ifndef __cplusplus
#undef	open
#define	open(...)	mkfb_open(__VA_ARGS__)
#endif
#define	unlinkat	mkfb_unlinkat
#define	fchmodat	mkfb_fchmodat
#define	fchownat	mkfb_fchownat
#define	utimensat	mkfb_utimensat

#endif /* !_MKFB_LINUX_FCNTL_H_ */
