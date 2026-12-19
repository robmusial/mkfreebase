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
 * FreeBSD's chflags(2) family where the host lacks it (Linux).  Linux
 * cannot set FreeBSD's file flags; as on a FreeBSD file system without
 * flags, clearing all flags succeeds and setting any fails with
 * EOPNOTSUPP.
 */
#ifdef __linux__

#include <sys/types.h>
#include <sys/stat.h>

#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

#undef fstatat

static int
check(int rv, unsigned long flags)
{
	if (rv == -1)
		return (-1);
	if (flags != 0) {
		errno = EOPNOTSUPP;
		return (-1);
	}
	return (0);
}

int
chflags(const char *path, unsigned long flags)
{
	struct stat sb;

	return (check(stat(path, &sb), flags));
}

int
lchflags(const char *path, unsigned long flags)
{
	struct stat sb;

	return (check(lstat(path, &sb), flags));
}

int
fchflags(int fd, unsigned long flags)
{
	struct stat sb;

	return (check(fstat(fd, &sb), flags));
}

int
chflagsat(int fd, const char *path, unsigned long flags, int atflag)
{
	struct stat sb;

	return (check(fstatat(fd, path, &sb, atflag), flags));
}

#endif /* __linux__ */
