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
 * FreeBSD's chflags(2) family on Linux.  The flags Linux has a
 * counterpart for are set with the FS_IOC_SETFLAGS ioctl: nodump
 * (FS_NODUMP_FL), schg (FS_IMMUTABLE_FL) and sappnd (FS_APPEND_FL);
 * compat/stat.c reports the same three in st_flags.  The kernel lets
 * only a privileged process set the last two, as FreeBSD does for its
 * system flags.  Other flags, and any flag on a symbolic link, fail
 * with EOPNOTSUPP, as on a FreeBSD file system without them; clearing
 * all flags of a file that has none succeeds.
 */
#ifdef __linux__

#include <sys/types.h>
#include <sys/ioctl.h>
#include <sys/stat.h>

#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

#include <linux/fs.h>

int	mkfb_is_opath(int);
void	mkfb_fd_path(char *, size_t, int);

#define	UF_NODUMP	0x00000001
#define	SF_IMMUTABLE	0x00020000
#define	SF_APPEND	0x00040000
#define	MAPPED		(UF_NODUMP | SF_IMMUTABLE | SF_APPEND)

static int
setfd(int fd, unsigned long flags)
{
	int lf, nf;

	if (ioctl(fd, FS_IOC_GETFLAGS, &lf) == -1) {
		if (errno == ENOTTY || errno == EINVAL)
			errno = EOPNOTSUPP;
		return (flags == 0 && errno == EOPNOTSUPP ? 0 : -1);
	}
	nf = lf & ~(FS_NODUMP_FL | FS_IMMUTABLE_FL | FS_APPEND_FL);
	if (flags & UF_NODUMP)
		nf |= FS_NODUMP_FL;
	if (flags & SF_IMMUTABLE)
		nf |= FS_IMMUTABLE_FL;
	if (flags & SF_APPEND)
		nf |= FS_APPEND_FL;
	if (nf == lf)
		return (0);
	return (ioctl(fd, FS_IOC_SETFLAGS, &nf));
}

int
chflagsat(int dirfd, const char *path, unsigned long flags, int atflag)
{
	struct stat sb;
	int fd, rv, serrno;

	if (flags & ~(unsigned long)MAPPED) {
		errno = EOPNOTSUPP;
		return (-1);
	}
	if (fstatat(dirfd, path, &sb, atflag & AT_SYMLINK_NOFOLLOW) == -1)
		return (-1);
	if (S_ISLNK(sb.st_mode)) {
		if (flags == 0)
			return (0);
		errno = EOPNOTSUPP;
		return (-1);
	}
	if ((fd = openat(dirfd, path, O_RDONLY | O_NONBLOCK | O_NOCTTY |
	    O_CLOEXEC | ((atflag & AT_SYMLINK_NOFOLLOW) ? O_NOFOLLOW : 0))) ==
	    -1)
		return (-1);
	rv = setfd(fd, flags);
	serrno = errno;
	(void)close(fd);
	errno = serrno;
	return (rv);
}

int
chflags(const char *path, unsigned long flags)
{

	return (chflagsat(AT_FDCWD, path, flags, 0));
}

int
lchflags(const char *path, unsigned long flags)
{

	return (chflagsat(AT_FDCWD, path, flags, AT_SYMLINK_NOFOLLOW));
}

int
fchflags(int fd, unsigned long flags)
{

	if (flags & ~(unsigned long)MAPPED) {
		errno = EOPNOTSUPP;
		return (-1);
	}
	/* An O_SEARCH (O_PATH) descriptor allows no ioctl: reopen it. */
	if (mkfb_is_opath(fd)) {
		char path[32];
		int rfd, rv, serrno;

		mkfb_fd_path(path, sizeof(path), fd);
		if ((rfd = open(path, O_RDONLY | O_NONBLOCK | O_NOCTTY |
		    O_CLOEXEC)) == -1)
			return (-1);
		rv = setfd(rfd, flags);
		serrno = errno;
		(void)close(rfd);
		errno = serrno;
		return (rv);
	}
	return (setfd(fd, flags));
}

#endif /* __linux__ */
