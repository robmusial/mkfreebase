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
 * mkfreebase: parts of FreeBSD's <unistd.h> that the host's may lack.
 *
 * FreeBSD's cross-build <unistd.h> defines check_utility_compat(3) as
 * an inline function that always returns 1, which suits the bootstrap
 * tools but puts expr(1) into its FreeBSD 4 mode for good.  That
 * definition is renamed out of the way here; libmkfb has FreeBSD's
 * own function (lib/libc/gen/check_utility_compat.c).
 */
#define	check_utility_compat	mkfb_bootstrap_check_utility_compat
#include_next <unistd.h>
#undef	check_utility_compat
#include <sys/cdefs.h>
/* With C linkage: in C++ the header may be read inside extern "C" too. */
__BEGIN_DECLS
int	check_utility_compat(const char *);
__END_DECLS

#ifndef _MKFB_UNISTD_H_
#define	_MKFB_UNISTD_H_

#include <sys/types.h>
#include <mkfb_config.h>

__BEGIN_DECLS

#ifndef MKFB_HAVE_LPATHCONF
long	lpathconf(const char *, int);
#endif
#ifndef MKFB_HAVE_GETOSRELDATE
int	getosreldate(void);
#endif
/*
 * FreeBSD's setproctitle(3), which Linux and macOS lack: a no-op
 * there (compat/setproctitle.c); NetBSD and OpenBSD have it.  fetch(1)
 * shows its progress in the title.
 */
void	setproctitle(const char *, ...);
int	crypt_set_format(const char *);
/* FreeBSD's feature_present(3) (compat/feature_present.c). */
int	feature_present(const char *);
#ifdef __linux__
/* FreeBSD's getpeereid(3) (compat/getpeereid.c). */
int	getpeereid(int, uid_t *, gid_t *);
#endif
int	getloginclass(char *, size_t);
int	setloginclass(const char *);
#ifdef __linux__
int	setlogin(const char *);
#endif
/*
 * copy_file_range(2) that keeps holes, as FreeBSD's does
 * (compat/copy_file_range.c).
 */
ssize_t	mkfb_copy_file_range(int, off_t *, int, off_t *, size_t,
	    unsigned int);
#undef	copy_file_range
#define	copy_file_range	mkfb_copy_file_range

/*
 * pathconf(2) names for ACLs.  The values are not names the host
 * knows, so pathconf(2) fails with EINVAL, which FreeBSD's programs
 * take as "no ACLs on this file system".
 */
#ifndef _PC_ACL_EXTENDED
#define	_PC_ACL_EXTENDED	0x4d4b0001
#endif
#ifndef _PC_ACL_NFS4
#define	_PC_ACL_NFS4		0x4d4b0002
#endif
#ifndef _PC_MIN_HOLE_SIZE
#define	_PC_MIN_HOLE_SIZE	0x4d4b0003
#endif

#ifndef MKFB_HAVE_PIPE2
int	pipe2(int [2], int);
#endif
#ifndef MKFB_HAVE_UNDELETE
int	undelete(const char *);
#endif
/* funlinkat(2), which pidfile(3) calls (compat/funlinkat.c). */
int	funlinkat(int, const char *, int, int);

__END_DECLS

#endif /* !_MKFB_UNISTD_H_ */
