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
 * NetBSD and OpenBSD have the chflags(2) family with fewer flags than
 * FreeBSD, and their file systems store whatever bit they are given:
 * "chflags uunlink" would succeed, ls(1) would show the flag, and the
 * file could be removed all the same.  As FreeBSD's chflags(2) on a
 * file system without a flag, the calls here fail with EOPNOTSUPP for
 * a flag that the host does not have (compat/include/netbsd/sys/stat.h
 * and its OpenBSD counterpart rename the calls to these).
 *
 * NetBSD has no chflagsat(2): a path relative to a directory
 * descriptor is resolved through the path that F_GETPATH gives for
 * the directory.  OpenBSD has no lchflags(2); it is chflagsat(2) of
 * the link.
 */
#if defined(__NetBSD__) || defined(__OpenBSD__)

#define	MKFB_CHFLAGS_IMPL

#include <sys/param.h>
#include <sys/stat.h>

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

int	mkfb_chflags(const char *, unsigned long);
int	mkfb_lchflags(const char *, unsigned long);
int	mkfb_fchflags(int, unsigned long);
int	mkfb_chflagsat(int, const char *, unsigned long, int);

/*
 * The flags of the host's own <sys/stat.h>, by FreeBSD's values, and
 * the flags that FreeBSD's UFS only stores (UF_SYSTEM, UF_SPARSE,
 * UF_OFFLINE, UF_REPARSE, UF_ARCHIVE, UF_READONLY and UF_HIDDEN),
 * which the host's file system stores as well.  A flag that FreeBSD
 * enforces and the host does not know (UF_NOUNLINK, SF_NOUNLINK) is
 * refused: the host would store it and protect nothing.
 */
#define	STORED_FLAGS	(0x00000080 | 0x00000100 | 0x00000200 | 0x00000400 | \
	0x00000800 | 0x00001000 | 0x00008000)
#ifdef __NetBSD__
#define	HOST_FLAGS	(0x00000001 | 0x00000002 | 0x00000004 | 0x00000008 | \
	0x00010000 | 0x00020000 | 0x00040000 | 0x00200000 | 0x00400000 | \
	0x00800000)
#else
#define	HOST_FLAGS	(0x00000001 | 0x00000002 | 0x00000004 | 0x00000008 | \
	0x00010000 | 0x00020000 | 0x00040000)
#endif

static int
unsupported(unsigned long flags)
{
	if ((flags & ~(unsigned long)(HOST_FLAGS | STORED_FLAGS)) == 0)
		return (0);
	errno = EOPNOTSUPP;
	return (1);
}

int
mkfb_chflags(const char *path, unsigned long flags)
{
	if (unsupported(flags))
		return (-1);
#ifdef __NetBSD__
	return (chflags(path, flags));
#else
	return (chflags(path, (unsigned int)flags));
#endif
}

int
mkfb_lchflags(const char *path, unsigned long flags)
{
	if (unsupported(flags))
		return (-1);
#ifdef __NetBSD__
	return (lchflags(path, flags));
#else
	return (chflagsat(AT_FDCWD, path, (unsigned int)flags,
	    AT_SYMLINK_NOFOLLOW));
#endif
}

int
mkfb_fchflags(int fd, unsigned long flags)
{
	if (unsupported(flags))
		return (-1);
#ifdef __NetBSD__
	return (fchflags(fd, flags));
#else
	return (fchflags(fd, (unsigned int)flags));
#endif
}

int
mkfb_chflagsat(int fd, const char *path, unsigned long flags, int atflag)
{
#ifdef __NetBSD__
	char dir[MAXPATHLEN], full[MAXPATHLEN];
#endif

	if ((atflag & ~AT_SYMLINK_NOFOLLOW) != 0) {
		errno = EINVAL;
		return (-1);
	}
	if (unsupported(flags))
		return (-1);
#ifdef __NetBSD__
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
#else
	return (chflagsat(fd, path, (unsigned int)flags, atflag));
#endif
}

#endif /* __NetBSD__ || __OpenBSD__ */
