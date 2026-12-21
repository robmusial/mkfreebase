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
 * mkfreebase: FreeBSD's struct passwd has members that the GNU C
 * library's lacks (pw_change, pw_class, pw_expire, pw_fields).  The
 * host's structure is renamed while its header is read; FreeBSD's
 * takes the name, and the functions that return it are
 * compat/passwd.c, which copy the host's entries.  The added members
 * are 0 or "", as for an account without them on FreeBSD.
 */
#ifndef _MKFB_PWD_H_
#define	_MKFB_PWD_H_

/* FreeBSD's <pwd.h> (tools/build) uses __unused; musl has no cdefs. */
#include <sys/cdefs.h>
#define	passwd	mkfb_host_passwd
#include_next <pwd.h>
#undef passwd

#ifndef MKFB_PWD_REAL

#include <sys/types.h>
#include <stddef.h>
#include <time.h>

struct passwd {
	char	*pw_name;
	char	*pw_passwd;
	uid_t	pw_uid;
	gid_t	pw_gid;
	time_t	pw_change;
	char	*pw_class;
	char	*pw_gecos;
	char	*pw_dir;
	char	*pw_shell;
	time_t	pw_expire;
	int	pw_fields;
};

#define	_PW_F_GECOS	0x00001
#define	_PW_F_PASSWD	0x00002
#define	_PW_F_CLASS	0x00004
#define	_PW_F_SHELL	0x00008
#define	_PW_F_HOME	0x00010
#define	_PW_F_UID	0x00020
#define	_PW_F_GID	0x00040
#define	_PW_F_CHANGE	0x00080
#define	_PW_F_EXPIRE	0x00100

/* FreeBSD's names of the bits of pw_fields (include/pwd.h). */
#define	_PWF(x)		(1 << x)
#define	_PWF_NAME	_PWF(0)
#define	_PWF_PASSWD	_PWF(1)
#define	_PWF_UID	_PWF(2)
#define	_PWF_GID	_PWF(3)
#define	_PWF_CHANGE	_PWF(4)
#define	_PWF_CLASS	_PWF(5)
#define	_PWF_GECOS	_PWF(6)
#define	_PWF_DIR	_PWF(7)
#define	_PWF_SHELL	_PWF(8)
#define	_PWF_EXPIRE	_PWF(9)
#define	_PWF_SOURCE	0x3000
#define	_PWF_FILES	0x1000
#define	_PWF_NIS	0x2000
#define	_PWF_HESIOD	0x3000

struct passwd	*mkfb_getpwnam(const char *);
struct passwd	*mkfb_getpwuid(uid_t);
struct passwd	*mkfb_getpwent(void);
int		 mkfb_getpwnam_r(const char *, struct passwd *, char *, size_t,
		    struct passwd **);
int		 mkfb_getpwuid_r(uid_t, struct passwd *, char *, size_t,
		    struct passwd **);
int		 mkfb_getpwent_r(struct passwd *, char *, size_t,
		    struct passwd **);

/*
 * pwcache(3) takes lookup functions.  FreeBSD's cross-build <pwd.h>
 * declared it above for the host's structure; libmkfb has its own copy
 * of FreeBSD's contrib/libc-pwcache, built for FreeBSD's.
 */
int		 mkfb_pwcache_userdb(int (*)(int), void (*)(void),
		    struct passwd *(*)(const char *), struct passwd *(*)(uid_t));
#define	pwcache_userdb	mkfb_pwcache_userdb

#define	getpwnam	mkfb_getpwnam
#define	getpwuid	mkfb_getpwuid
#define	getpwent	mkfb_getpwent
#define	getpwnam_r	mkfb_getpwnam_r
#define	getpwuid_r	mkfb_getpwuid_r
#define	getpwent_r	mkfb_getpwent_r

#endif /* !MKFB_PWD_REAL */
#endif /* !_MKFB_PWD_H_ */
