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
 * FreeBSD's struct passwd from the host's (see
 * compat/include/linux/pwd.h).
 */
#ifdef __linux__

#define	MKFB_PWD_REAL
#include <pwd.h>
#undef MKFB_PWD_REAL

#include <sys/types.h>

#include <errno.h>
#include <mkfb_config.h>
#include <stddef.h>
#include <string.h>
#include <time.h>

/* FreeBSD's structure, as in compat/include/linux/pwd.h. */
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
#define	_PW_F_SHELL	0x00008
#define	_PW_F_HOME	0x00010
#define	_PW_F_UID	0x00020
#define	_PW_F_GID	0x00040

struct passwd	*mkfb_getpwnam(const char *);
struct passwd	*mkfb_getpwuid(uid_t);
struct passwd	*mkfb_getpwent(void);
int		 mkfb_getpwnam_r(const char *, struct passwd *, char *, size_t,
		    struct passwd **);
int		 mkfb_getpwuid_r(uid_t, struct passwd *, char *, size_t,
		    struct passwd **);
int		 mkfb_getpwent_r(struct passwd *, char *, size_t,
		    struct passwd **);

static char empty[] = "";

static struct passwd *
convert(const struct mkfb_host_passwd *h, struct passwd *f)
{
	if (h == NULL)
		return (NULL);
	memset(f, 0, sizeof(*f));
	f->pw_name = h->pw_name;
	f->pw_passwd = h->pw_passwd;
	f->pw_uid = h->pw_uid;
	f->pw_gid = h->pw_gid;
	f->pw_class = empty;
	f->pw_gecos = h->pw_gecos;
	f->pw_dir = h->pw_dir;
	f->pw_shell = h->pw_shell;
	f->pw_fields = _PW_F_GECOS | _PW_F_PASSWD | _PW_F_SHELL | _PW_F_HOME |
	    _PW_F_UID | _PW_F_GID;
	return (f);
}

static __thread struct passwd ent;

struct passwd *
mkfb_getpwnam(const char *name)
{
	return (convert(getpwnam(name), &ent));
}

struct passwd *
mkfb_getpwuid(uid_t uid)
{
	return (convert(getpwuid(uid), &ent));
}

struct passwd *
mkfb_getpwent(void)
{
	return (convert(getpwent(), &ent));
}

#define	REENTRANT(call) do {						\
	struct mkfb_host_passwd h, *hp;					\
	int error;							\
									\
	error = (call);							\
	if (error != 0 || hp == NULL) {					\
		*result = NULL;						\
		return (error);						\
	}								\
	*result = convert(hp, pwd);					\
	return (0);							\
} while (0)

int
mkfb_getpwnam_r(const char *name, struct passwd *pwd, char *buf,
    size_t len, struct passwd **result)
{
	REENTRANT(getpwnam_r(name, &h, buf, len, &hp));
}

int
mkfb_getpwuid_r(uid_t uid, struct passwd *pwd, char *buf, size_t len,
    struct passwd **result)
{
	REENTRANT(getpwuid_r(uid, &h, buf, len, &hp));
}

#ifndef MKFB_HAVE_GETPWENT_R
/*
 * musl has no getpwent_r(3): getpwent(3), with the entry copied into
 * the caller's buffer, as compat/getpwent_r.c does on macOS.  The end
 * of the database gives 0 with *result set to NULL, and a buffer too
 * small for the entry gives ERANGE, as the GNU C library's does.
 */
static int
hostcopy(char **dst, const char *src, char **bp, char *end)
{
	size_t n;

	if (src == NULL) {
		*dst = NULL;
		return (0);
	}
	n = strlen(src) + 1;
	if ((size_t)(end - *bp) < n)
		return (-1);
	memcpy(*bp, src, n);
	*dst = *bp;
	*bp += n;
	return (0);
}

static int
host_getpwent_r(struct mkfb_host_passwd *pwd, char *buf, size_t len,
    struct mkfb_host_passwd **result)
{
	struct mkfb_host_passwd *p;
	char *bp, *end;
	int error, saved;

	*result = NULL;
	saved = errno;
	errno = 0;
	p = getpwent();
	error = errno;
	errno = saved;
	if (p == NULL)
		return (error);
	*pwd = *p;
	bp = buf;
	end = buf + len;
	if (hostcopy(&pwd->pw_name, p->pw_name, &bp, end) == -1 ||
	    hostcopy(&pwd->pw_passwd, p->pw_passwd, &bp, end) == -1 ||
	    hostcopy(&pwd->pw_gecos, p->pw_gecos, &bp, end) == -1 ||
	    hostcopy(&pwd->pw_dir, p->pw_dir, &bp, end) == -1 ||
	    hostcopy(&pwd->pw_shell, p->pw_shell, &bp, end) == -1)
		return (ERANGE);
	*result = pwd;
	return (0);
}
#define	getpwent_r	host_getpwent_r
#endif /* !MKFB_HAVE_GETPWENT_R */

int
mkfb_getpwent_r(struct passwd *pwd, char *buf, size_t len,
    struct passwd **result)
{
	REENTRANT(getpwent_r(&h, buf, len, &hp));
}

#endif /* __linux__ */
