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
 * FreeBSD's devname(3) and fdevname(3) where the host lacks them.
 * FreeBSD asks the kernel for the name; here /dev and its
 * subdirectories are searched for a node of the same type and number.
 * A device without a node gets FreeBSD's fallback name, "#" with the
 * type letter and the number in hexadecimal.
 */
#include <sys/param.h>
#include <sys/types.h>
#include <sys/stat.h>

#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <mkfb_config.h>

#if !defined(MKFB_HAVE_DEVNAME) || !defined(MKFB_HAVE_FDEVNAME_R)

static int
search(const char *dir, const char *prefix, dev_t dev, mode_t type,
    char *buf, int len, int depth)
{
	char path[PATH_MAX], name[PATH_MAX];
	struct dirent *de;
	struct stat sb;
	DIR *d;
	int found = 0;

	if ((d = opendir(dir)) == NULL)
		return (0);
	while (!found && (de = readdir(d)) != NULL) {
		if (de->d_name[0] == '.')
			continue;
		(void)snprintf(path, sizeof(path), "%s/%s", dir, de->d_name);
		(void)snprintf(name, sizeof(name), "%s%s", prefix, de->d_name);
		if (lstat(path, &sb) == -1)
			continue;
		if (S_ISDIR(sb.st_mode)) {
			if (depth > 0) {
				(void)strlcat(name, "/", sizeof(name));
				found = search(path, name, dev, type, buf, len,
				    depth - 1);
			}
		} else if ((sb.st_mode & S_IFMT) == type &&
		    sb.st_rdev == dev) {
			(void)strlcpy(buf, name, len);
			found = 1;
		}
	}
	(void)closedir(d);
	return (found);
}

#ifndef MKFB_HAVE_DEVNAME
char *
devname_r(dev_t dev, mode_t type, char *buf, int len)
{
	if (search("/dev", "", dev, type & S_IFMT, buf, len, 2))
		return (buf);
	if (dev == (dev_t)-1)
		(void)strlcpy(buf, "#NODEV", len);
	else
		(void)snprintf(buf, len, "#%c%#jx",
		    S_ISCHR(type) ? 'C' : 'B', (uintmax_t)dev);
	return (buf);
}

char *
devname(dev_t dev, mode_t type)
{
	static char buf[SPECNAMELEN + 1];

	return (devname_r(dev, type, buf, sizeof(buf)));
}
#endif /* !MKFB_HAVE_DEVNAME */

#ifndef MKFB_HAVE_FDEVNAME_R
char *
fdevname_r(int fd, char *buf, int len)
{
	struct stat sb;

	if (fstat(fd, &sb) == -1)
		return (NULL);
	if (!S_ISCHR(sb.st_mode)) {
		errno = EINVAL;
		return (NULL);
	}
	if (!search("/dev", "", sb.st_rdev, S_IFCHR, buf, len, 2)) {
		errno = EINVAL;
		return (NULL);
	}
	return (buf);
}

char *
fdevname(int fd)
{
	static char buf[SPECNAMELEN + 1];

	return (fdevname_r(fd, buf, sizeof(buf)));
}
#endif /* !MKFB_HAVE_FDEVNAME_R */

#endif
