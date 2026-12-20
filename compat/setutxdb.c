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
 * FreeBSD's setutxdb(3) and getutxuser(3): choose the database that getutxent(3) and
 * the others read.  The host's active sessions and its log have
 * FreeBSD's meaning; the host has no database of last logins in
 * utmpx format.
 */
#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <string.h>
#include <unistd.h>
#include <utmpx.h>

#include <mkfb_config.h>

#ifndef MKFB_HAVE_SETUTXDB

#ifndef _PATH_UTMPX
#define	_PATH_UTMPX	"/var/run/utmp"
#endif
#ifndef _PATH_WTMPX
#define	_PATH_WTMPX	"/var/log/wtmp"
#endif

int
setutxdb(int db, const char *file)
{
	int fd;

	switch (db) {
	case UTXDB_ACTIVE:
		if (file == NULL)
			file = _PATH_UTMPX;
		break;
	case UTXDB_LOG:
		if (file == NULL)
			file = _PATH_WTMPX;
		break;
	case UTXDB_LASTLOGIN:
		if (file == NULL) {
			errno = ENOENT;
			return (-1);
		}
		break;
	default:
		errno = EINVAL;
		return (-1);
	}
	/*
	 * FreeBSD's opens the file here and fails as open(2) does.  The
	 * host's utmpxname(3) only records the name.
	 */
	if ((fd = open(file, O_RDONLY | O_CLOEXEC)) == -1)
		return (-1);
	(void)close(fd);
	/* glibc's returns 0 on success, Apple's returns 1. */
#ifdef __linux__
	if (utmpxname(file) != 0)
		return (-1);
#else
	if (utmpxname(file) == 0)
		return (-1);
#endif
	setutxent();
	return (0);
}

/*
 * FreeBSD's getutxuser(3): the next entry of a user's session in the
 * database setutxdb(3) chose (lib/libc/gen/getutxent.c).
 */
struct utmpx *
getutxuser(const char *user)
{
	struct utmpx *ut;

	while ((ut = getutxent()) != NULL)
		if (ut->ut_type == USER_PROCESS &&
		    strncmp(ut->ut_user, user, sizeof(ut->ut_user)) == 0)
			return (ut);
	return (NULL);
}

#endif /* !MKFB_HAVE_SETUTXDB */
