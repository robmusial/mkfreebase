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
 * Calls on a descriptor that FreeBSD allows on one opened with
 * O_SEARCH, and Linux does not on one opened with O_PATH, which is
 * O_SEARCH here (compat/include/linux/fcntl.h): cp(1) sets the time,
 * mode, owner and flags of a directory it created through the
 * descriptor it opened with O_DIRECTORY | O_SEARCH.  On an O_PATH
 * descriptor the call goes through the descriptor's name in
 * /proc/self/fd, or AT_EMPTY_PATH where Linux has it.
 */
#ifdef __linux__

#define	MKFB_STAT_REAL
#define	MKFB_UNISTD_REAL
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

int	mkfb_fchmod(int, mode_t);
int	mkfb_fchown(int, uid_t, gid_t);
int	mkfb_futimens(int, const struct timespec[2]);
int	mkfb_is_opath(int);
void	mkfb_fd_path(char *, size_t, int);

int
mkfb_is_opath(int fd)
{
	int fl;

	return ((fl = fcntl(fd, F_GETFL)) != -1 && (fl & O_PATH) != 0);
}

void
mkfb_fd_path(char *buf, size_t len, int fd)
{

	(void)snprintf(buf, len, "/proc/self/fd/%d", fd);
}

int
mkfb_fchmod(int fd, mode_t mode)
{
	char path[32];

	if (!mkfb_is_opath(fd))
		return (fchmod(fd, mode));
	mkfb_fd_path(path, sizeof(path), fd);
	return (fchmodat(AT_FDCWD, path, mode, 0));
}

int
mkfb_fchown(int fd, uid_t owner, gid_t group)
{

	if (!mkfb_is_opath(fd))
		return (fchown(fd, owner, group));
	return (fchownat(fd, "", owner, group, AT_EMPTY_PATH));
}

int
mkfb_futimens(int fd, const struct timespec times[2])
{
	char path[32];

	if (!mkfb_is_opath(fd))
		return (futimens(fd, times));
	mkfb_fd_path(path, sizeof(path), fd);
	return (utimensat(AT_FDCWD, path, times, 0));
}

#endif /* __linux__ */
