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
 * mkfreebase: FreeBSD declares initgroups(3) and setgroups(2) in
 * <unistd.h>; the GNU C library in <grp.h>, setgroups with its own
 * prototype, which is the one declared here.
 */
#include_next <unistd.h>

#ifndef _MKFB_LINUX_UNISTD_H_
#define	_MKFB_LINUX_UNISTD_H_

#include <sys/cdefs.h>

#include <sys/types.h>

__BEGIN_DECLS
int	initgroups(const char *, gid_t);
int	setgroups(size_t, const gid_t *);
__END_DECLS

/* On a descriptor opened with O_SEARCH (O_PATH) as well (compat/opath.c). */
#ifndef MKFB_UNISTD_REAL
__BEGIN_DECLS
int	mkfb_fchown(int, uid_t, gid_t);
__END_DECLS
#undef	fchown
#define	fchown		mkfb_fchown

/*
 * Linux reports an unset NIS domain name as "(none)", FreeBSD as an
 * empty string (compat/ypdomain.c).
 */
__BEGIN_DECLS
int	mkfb_getdomainname(char *, int);
__END_DECLS
#undef	getdomainname
#define	getdomainname	mkfb_getdomainname
#endif

/*
 * musl's execvp(3), execlp(3) and execvpe(3) do not run a file
 * without an interpreter line with sh, as FreeBSD's do
 * (compat/mkfb_exec.c).
 */
#if !defined(__GLIBC__) && !defined(MKFB_EXEC_REAL)
__BEGIN_DECLS
int	mkfb_execlp(const char *, const char *, ...);
int	mkfb_execvp(const char *, char * const *);
int	mkfb_execvpe(const char *, char * const *, char * const *);
__END_DECLS
#undef	execlp
#define	execlp		mkfb_execlp
#undef	execvp
#define	execvp		mkfb_execvp
#undef	execvpe
#define	execvpe		mkfb_execvpe
#endif

#endif /* !_MKFB_LINUX_UNISTD_H_ */
