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
 * FreeBSD's utmpx(3) interface on OpenBSD, which has none and keeps
 * the older utmp(5) files: /var/run/utmp for the sessions now active,
 * /var/log/wtmp for the log and /var/log/lastlog, indexed by user ID,
 * for the last logins.  The entries are translated into FreeBSD's
 * struct utmpx (compat/include/openbsd/utmpx.h) as they are read.
 *
 * In the log, OpenBSD marks a boot with the line "~" and the name
 * "reboot", a shutdown with "~" and "shutdown", the clock before and
 * after date(1) changed it with "|" and "{", and a logout with an
 * empty name.  pututxline(3) writes those records of time to the log;
 * OpenBSD's login(3) and logout(3), not this file, record sessions.
 */
#ifdef __OpenBSD__

#include <sys/types.h>
#include <sys/stat.h>
#include <sys/time.h>

#include <errno.h>
#include <fcntl.h>
#include <pwd.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <utmp.h>
#include <utmpx.h>

static FILE	*utfp;
static int	 utdb = UTXDB_ACTIVE;
static uid_t	 utuid;
static struct utmpx utx;

/* Copy a field that need not end with a NUL. */
static void
copy(char *to, size_t tosize, const char *from, size_t fromsize)
{
	size_t n;

	n = strnlen(from, fromsize);
	if (n > tosize)
		n = tosize;
	memset(to, 0, tosize);
	memcpy(to, from, n);
}

static int
isline(const struct utmp *u, const char *line)
{
	return (strncmp(u->ut_line, line, sizeof(u->ut_line)) == 0);
}

static int
isname(const struct utmp *u, const char *name)
{
	return (strncmp(u->ut_name, name, sizeof(u->ut_name)) == 0);
}

/* Read the next lastlog entry with a login, as a USER_PROCESS. */
static struct utmpx *
nextlast(void)
{
	struct lastlog ll;
	struct passwd *pw;

	/* The entries are read in order; utuid is the next one's user. */
	for (;;) {
		if (fread(&ll, sizeof(ll), 1, utfp) != 1)
			return (NULL);
		utuid++;
		if (ll.ll_time == 0 || (pw = getpwuid(utuid - 1)) == NULL)
			continue;
		memset(&utx, 0, sizeof(utx));
		utx.ut_type = USER_PROCESS;
		utx.ut_tv.tv_sec = ll.ll_time;
		copy(utx.ut_user, sizeof(utx.ut_user) - 1, pw->pw_name,
		    strlen(pw->pw_name));
		copy(utx.ut_line, sizeof(utx.ut_line) - 1, ll.ll_line,
		    sizeof(ll.ll_line));
		copy(utx.ut_host, sizeof(utx.ut_host) - 1, ll.ll_host,
		    sizeof(ll.ll_host));
		return (&utx);
	}
}

struct utmpx *
getutxent(void)
{
	struct utmp u;
	short type;

	if (utfp == NULL) {
		setutxent();
		if (utfp == NULL)
			return (NULL);
	}
	if (utdb == UTXDB_LASTLOGIN)
		return (nextlast());
	for (;;) {
		if (fread(&u, sizeof(u), 1, utfp) != 1)
			return (NULL);
		if (utdb == UTXDB_ACTIVE) {
			if (u.ut_name[0] == '\0')
				continue;
			type = USER_PROCESS;
		} else if (isline(&u, "~")) {
			if (isname(&u, "reboot"))
				type = BOOT_TIME;
			else if (isname(&u, "shutdown"))
				type = SHUTDOWN_TIME;
			else
				continue;
		} else if (isline(&u, "|"))
			type = OLD_TIME;
		else if (isline(&u, "{"))
			type = NEW_TIME;
		else if (u.ut_name[0] != '\0')
			type = USER_PROCESS;
		else
			type = DEAD_PROCESS;
		memset(&utx, 0, sizeof(utx));
		utx.ut_type = type;
		utx.ut_tv.tv_sec = u.ut_time;
		if (type == USER_PROCESS || type == DEAD_PROCESS) {
			copy(utx.ut_line, sizeof(utx.ut_line) - 1, u.ut_line,
			    sizeof(u.ut_line));
			copy(utx.ut_id, sizeof(utx.ut_id), u.ut_line,
			    sizeof(u.ut_line));
		}
		if (type == USER_PROCESS) {
			copy(utx.ut_user, sizeof(utx.ut_user) - 1, u.ut_name,
			    sizeof(u.ut_name));
			copy(utx.ut_host, sizeof(utx.ut_host) - 1, u.ut_host,
			    sizeof(u.ut_host));
		}
		return (&utx);
	}
}

/* As FreeBSD's (lib/libc/gen/getutxent.c). */
struct utmpx *
getutxid(const struct utmpx *id)
{
	struct utmpx *ut;

	while ((ut = getutxent()) != NULL) {
		switch (id->ut_type) {
		case BOOT_TIME:
		case OLD_TIME:
		case NEW_TIME:
		case SHUTDOWN_TIME:
			if (ut->ut_type == id->ut_type)
				return (ut);
			break;
		case USER_PROCESS:
		case INIT_PROCESS:
		case LOGIN_PROCESS:
		case DEAD_PROCESS:
			switch (ut->ut_type) {
			case USER_PROCESS:
			case INIT_PROCESS:
			case LOGIN_PROCESS:
			case DEAD_PROCESS:
				if (memcmp(ut->ut_id, id->ut_id,
				    sizeof(ut->ut_id)) == 0)
					return (ut);
				break;
			}
			break;
		}
	}
	return (NULL);
}

struct utmpx *
getutxline(const struct utmpx *line)
{
	struct utmpx *ut;

	while ((ut = getutxent()) != NULL)
		if ((ut->ut_type == USER_PROCESS ||
		    ut->ut_type == LOGIN_PROCESS) &&
		    strncmp(ut->ut_line, line->ut_line,
		    sizeof(ut->ut_line)) == 0)
			return (ut);
	return (NULL);
}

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

/*
 * The records of time go to the log in OpenBSD's form: the clock's
 * carry the name "date", as those of OpenBSD's date(1) do.  A record
 * that could not be written whole is taken out again, as logwtmp(3)
 * does.  Sessions are OpenBSD's login(3) and logout(3)'s to record;
 * they are refused.
 */
struct utmpx *
pututxline(const struct utmpx *ut)
{
	static struct utmpx copyut;
	struct stat sb;
	struct utmp u;
	const char *line, *name;
	ssize_t n;
	int fd, serrno;

	line = name = "";
	switch (ut->ut_type) {
	case BOOT_TIME:
		line = "~";
		name = "reboot";
		break;
	case SHUTDOWN_TIME:
		line = "~";
		name = "shutdown";
		break;
	case OLD_TIME:
		line = "|";
		name = "date";
		break;
	case NEW_TIME:
		line = "{";
		name = "date";
		break;
	default:
		errno = EPERM;
		return (NULL);
	}
	memset(&u, 0, sizeof(u));
	(void)strncpy(u.ut_line, line, sizeof(u.ut_line));
	(void)strncpy(u.ut_name, name, sizeof(u.ut_name));
	u.ut_time = ut->ut_tv.tv_sec;
	if ((fd = open(_PATH_WTMP, O_WRONLY | O_APPEND | O_CLOEXEC)) == -1)
		return (NULL);
	if (fstat(fd, &sb) == -1) {
		serrno = errno;
		(void)close(fd);
		errno = serrno;
		return (NULL);
	}
	n = write(fd, &u, sizeof(u));
	if (n != (ssize_t)sizeof(u)) {
		serrno = n == -1 ? errno : EIO;
		(void)ftruncate(fd, sb.st_size);
		(void)close(fd);
		errno = serrno;
		return (NULL);
	}
	(void)close(fd);
	copyut = *ut;
	return (&copyut);
}

/* As FreeBSD's: back to the sessions now active. */
void
setutxent(void)
{
	(void)setutxdb(UTXDB_ACTIVE, NULL);
}

void
endutxent(void)
{
	if (utfp != NULL) {
		(void)fclose(utfp);
		utfp = NULL;
	}
}

/*
 * As FreeBSD's (lib/libc/gen/getutxent.c): the file is opened here,
 * and an error is fopen(3)'s.  The buffer holds whole entries, so that
 * none is read in part while the file is written.
 */
int
setutxdb(int db, const char *file)
{
	size_t size;

	size = sizeof(struct utmp);
	switch (db) {
	case UTXDB_ACTIVE:
		if (file == NULL)
			file = _PATH_UTMP;
		break;
	case UTXDB_LASTLOGIN:
		if (file == NULL)
			file = _PATH_LASTLOG;
		size = sizeof(struct lastlog);
		break;
	case UTXDB_LOG:
		if (file == NULL)
			file = _PATH_WTMP;
		break;
	default:
		errno = EINVAL;
		return (-1);
	}
	endutxent();
	if ((utfp = fopen(file, "re")) == NULL)
		return (-1);
	(void)setvbuf(utfp, NULL, _IOFBF, BUFSIZ / size * size);
	utdb = db;
	utuid = 0;
	return (0);
}

#endif /* __OpenBSD__ */
