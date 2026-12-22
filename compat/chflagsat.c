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
 * chflagsat(2) where the host has the chflags(2) family but not this
 * one.  macOS: open the file relative to the directory and change the
 * flags through the descriptor.
 */
#ifdef __APPLE__

#include <sys/types.h>
#include <sys/stat.h>

#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

int	chflagsat(int, const char *, unsigned long, int);

int
chflagsat(int fd, const char *path, unsigned long flags, int atflag)
{
	int ofd, rv, serrno, oflags = O_RDONLY | O_CLOEXEC;

	if ((atflag & ~AT_SYMLINK_NOFOLLOW) != 0) {
		errno = EINVAL;
		return (-1);
	}
	if (atflag & AT_SYMLINK_NOFOLLOW)
		oflags |= O_SYMLINK;
	if ((ofd = openat(fd, path, oflags)) == -1)
		return (-1);
	rv = fchflags(ofd, (unsigned int)flags);
	serrno = errno;
	(void)close(ofd);
	errno = serrno;
	return (rv);
}

#endif /* __APPLE__ */

/*
 * NetBSD has chflags(2) and lchflags(2) but no chflagsat(2): a path
 * relative to a directory descriptor is resolved through the path
 * that F_GETPATH gives for the directory.
 */
#ifdef __NetBSD__

#include <sys/param.h>
#include <sys/stat.h>

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

int	chflagsat(int, const char *, unsigned long, int);

int
chflagsat(int fd, const char *path, unsigned long flags, int atflag)
{
	char dir[MAXPATHLEN], full[MAXPATHLEN];

	if ((atflag & ~AT_SYMLINK_NOFOLLOW) != 0) {
		errno = EINVAL;
		return (-1);
	}
	if (fd != AT_FDCWD && path[0] != '/') {
		if (fcntl(fd, F_GETPATH, dir) == -1)
			return (-1);
		if (snprintf(full, sizeof(full), "%s/%s", dir, path) >=
		    (int)sizeof(full)) {
			errno = ENAMETOOLONG;
			return (-1);
		}
		path = full;
	}
	if (atflag & AT_SYMLINK_NOFOLLOW)
		return (lchflags(path, flags));
	return (chflags(path, flags));
}

#endif /* __NetBSD__ */
