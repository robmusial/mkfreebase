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
 * FreeBSD's /dev/stdin, /dev/stdout and /dev/stderr on Linux.  On
 * FreeBSD they are symbolic links to /dev/fd/0, 1 and 2, which devfs
 * provides as character devices (crw-rw-rw-, root and wheel) when
 * fdescfs(4) is not mounted, and opening one duplicates the
 * descriptor, with its offset.  On Linux they lead through /proc to
 * the file the descriptor is open on: stat(2) reports a redirected
 * standard output as a regular file, and open(2) opens that file
 * anew, truncating it with O_TRUNC.  compress(1), which names
 * /dev/stdout, then took its own output for an existing file.
 *
 * libmkfb's open(2), fopen(3) and stat(2) family (compat/beneath.c,
 * compat/stat.c) call these functions for the three devices.  The
 * higher numbers of /dev/fd stay the host's, as on FreeBSD with
 * fdescfs mounted.
 */
#ifdef __linux__

#define	MKFB_STDIO_REAL
#include <sys/types.h>

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int	mkfb_devfd(const char *, int);
int	mkfb_devfd_open(int, int);
FILE	*mkfb_fopen(const char * __restrict, const char * __restrict);

/*
 * The descriptor that path names (0, 1 or 2), or -1.  With nofollow,
 * only /dev/fd/0, 1 and 2, the devices themselves; /dev/stdin and the
 * others are symbolic links on FreeBSD as well.
 */
int
mkfb_devfd(const char *path, int nofollow)
{
	static const char *const links[] = {
		"/dev/stdin", "/dev/stdout", "/dev/stderr"
	};
	int i;

	if (path == NULL || strncmp(path, "/dev/", 5) != 0)
		return (-1);
	if (strncmp(path, "/dev/fd/", 8) == 0 && path[8] >= '0' &&
	    path[8] <= '2' && path[9] == '\0')
		return (path[8] - '0');
	if (nofollow)
		return (-1);
	for (i = 0; i < 3; i++)
		if (strcmp(path, links[i]) == 0)
			return (i);
	return (-1);
}

/*
 * Open descriptor n as FreeBSD's devfs does: a duplicate, if the
 * access asked for is one the descriptor allows.
 */
int
mkfb_devfd_open(int n, int flags)
{
	int fl, acc;

	if ((fl = fcntl(n, F_GETFL)) == -1)
		return (-1);
	acc = flags & O_ACCMODE;
	if (((acc == O_RDONLY || acc == O_RDWR) &&
	    (fl & O_ACCMODE) == O_WRONLY) ||
	    ((acc == O_WRONLY || acc == O_RDWR) &&
	    (fl & O_ACCMODE) == O_RDONLY)) {
		errno = EACCES;
		return (-1);
	}
	return (fcntl(n, (flags & O_CLOEXEC) != 0 ? F_DUPFD_CLOEXEC :
	    F_DUPFD, 0));
}

FILE *
mkfb_fopen(const char * __restrict path, const char * __restrict mode)
{
	FILE *fp;
	int fd, flags, n;

	if ((n = mkfb_devfd(path, 0)) == -1)
		return (fopen(path, mode));
	if (strchr(mode, '+') != NULL)
		flags = O_RDWR;
	else if (mode[0] == 'r')
		flags = O_RDONLY;
	else
		flags = O_WRONLY;
	if (strchr(mode, 'e') != NULL)
		flags |= O_CLOEXEC;
	if ((fd = mkfb_devfd_open(n, flags)) == -1)
		return (NULL);
	if ((fp = fdopen(fd, mode)) == NULL)
		(void)close(fd);
	return (fp);
}

#endif /* __linux__ */
