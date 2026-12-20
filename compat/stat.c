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
 * The stat(2) family on Linux with FreeBSD's struct stat (see
 * compat/include/linux/sys/stat.h), from statx(2).  fstatat(2) also
 * takes FreeBSD's AT_RESOLVE_BENEATH (compat/beneath.c).
 */
#ifdef __linux__

#define	MKFB_STAT_REAL
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>

#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <unistd.h>

#undef fstatat

/* FreeBSD's structure and flags, as the header defines them. */
struct mkfb_stat {
	dev_t		st_dev;
	ino_t		st_ino;
	nlink_t		st_nlink;
	mode_t		st_mode;
	uid_t		st_uid;
	gid_t		st_gid;
	dev_t		st_rdev;
	off_t		st_size;
	blksize_t	st_blksize;
	blkcnt_t	st_blocks;
	struct timespec	st_atim;
	struct timespec	st_mtim;
	struct timespec	st_ctim;
	struct timespec	st_birthtim;
	uint32_t	st_flags;
	uint64_t	st_gen;
};

#define	UF_NODUMP	0x00000001
#define	SF_IMMUTABLE	0x00020000
#define	SF_APPEND	0x00040000
#ifndef AT_RESOLVE_BENEATH
#define	AT_RESOLVE_BENEATH	0x40000000	/* compat/include/linux/fcntl.h */
#endif

int	mkfb_parent_beneath(int, const char *, const char **);
int	mkfb_stat(const char * __restrict, struct mkfb_stat * __restrict);
int	mkfb_lstat(const char * __restrict, struct mkfb_stat * __restrict);
int	mkfb_fstat(int, struct mkfb_stat *);
int	mkfb_fstatat(int, const char *, struct mkfb_stat *, int);

static struct timespec
ts(const struct statx_timestamp *t)
{
	struct timespec r;

	r.tv_sec = t->tv_sec;
	r.tv_nsec = t->tv_nsec;
	return (r);
}

static void
fromstatx(struct mkfb_stat *sb, const struct statx *x)
{

	memset(sb, 0, sizeof(*sb));
	sb->st_dev = makedev(x->stx_dev_major, x->stx_dev_minor);
	sb->st_ino = x->stx_ino;
	sb->st_nlink = x->stx_nlink;
	sb->st_mode = x->stx_mode;
	sb->st_uid = x->stx_uid;
	sb->st_gid = x->stx_gid;
	sb->st_rdev = makedev(x->stx_rdev_major, x->stx_rdev_minor);
	sb->st_size = (off_t)x->stx_size;
	sb->st_blksize = x->stx_blksize;
	sb->st_blocks = (blkcnt_t)x->stx_blocks;
	sb->st_atim = ts(&x->stx_atime);
	sb->st_mtim = ts(&x->stx_mtime);
	sb->st_ctim = ts(&x->stx_ctime);
	if (x->stx_mask & STATX_BTIME)
		sb->st_birthtim = ts(&x->stx_btime);
	else {
		/* What FreeBSD reports where the file system has none. */
		sb->st_birthtim.tv_sec = -1;
		sb->st_birthtim.tv_nsec = 0;
	}
	if (x->stx_attributes_mask & x->stx_attributes &
	    STATX_ATTR_IMMUTABLE)
		sb->st_flags |= SF_IMMUTABLE;
	if (x->stx_attributes_mask & x->stx_attributes & STATX_ATTR_APPEND)
		sb->st_flags |= SF_APPEND;
	if (x->stx_attributes_mask & x->stx_attributes & STATX_ATTR_NODUMP)
		sb->st_flags |= UF_NODUMP;
}

/* fromstat: where statx(2) is missing (old kernels, some sandboxes). */
static void
fromstat(struct mkfb_stat *sb, const struct stat *st)
{

	memset(sb, 0, sizeof(*sb));
	sb->st_dev = st->st_dev;
	sb->st_ino = st->st_ino;
	sb->st_nlink = st->st_nlink;
	sb->st_mode = st->st_mode;
	sb->st_uid = st->st_uid;
	sb->st_gid = st->st_gid;
	sb->st_rdev = st->st_rdev;
	sb->st_size = st->st_size;
	sb->st_blksize = st->st_blksize;
	sb->st_blocks = st->st_blocks;
	sb->st_atim = st->st_atim;
	sb->st_mtim = st->st_mtim;
	sb->st_ctim = st->st_ctim;
	sb->st_birthtim.tv_sec = -1;
	sb->st_birthtim.tv_nsec = 0;
}

int	mkfb_devfd(const char *, int);

static int
dostat(int fd, const char *path, struct mkfb_stat *sb, int flags)
{
	struct statx x;
	struct stat st;
	int n;

	/*
	 * FreeBSD's /dev/fd/0, 1 and 2 are character devices of devfs,
	 * whatever the descriptor is open on (compat/devfd.c): reported
	 * as /dev/null with the device numbers FreeBSD 15.2 gives them.
	 */
	if (path != NULL && path[0] == '/' && (n = mkfb_devfd(path,
	    (flags & AT_SYMLINK_NOFOLLOW) != 0)) != -1) {
		if (dostat(AT_FDCWD, "/dev/null", sb, 0) != 0)
			return (-1);
		sb->st_rdev = 0x1c + 2 * n;
		return (0);
	}

	if (statx(fd, path, flags | AT_STATX_SYNC_AS_STAT,
	    STATX_BASIC_STATS | STATX_BTIME, &x) == 0) {
		fromstatx(sb, &x);
		return (0);
	}
	if (errno != ENOSYS)
		return (-1);
	if (fstatat(fd, path, &st, flags) != 0)
		return (-1);
	fromstat(sb, &st);
	return (0);
}

int
mkfb_fstatat(int fd, const char *path, struct mkfb_stat *sb, int flags)
{
	const char *base;
	int pfd, rv, serrno;

	if ((flags & AT_RESOLVE_BENEATH) == 0)
		return (dostat(fd, path, sb, flags));
	flags &= ~AT_RESOLVE_BENEATH;
	if ((pfd = mkfb_parent_beneath(fd, path, &base)) == -1)
		return (-1);
	rv = dostat(pfd, base, sb, flags);
	serrno = errno;
	if (pfd != fd)
		(void)close(pfd);
	errno = serrno;
	return (rv);
}

int
mkfb_stat(const char * __restrict path, struct mkfb_stat * __restrict sb)
{

	return (dostat(AT_FDCWD, path, sb, 0));
}

int
mkfb_lstat(const char * __restrict path, struct mkfb_stat * __restrict sb)
{

	return (dostat(AT_FDCWD, path, sb, AT_SYMLINK_NOFOLLOW));
}

int
mkfb_fstat(int fd, struct mkfb_stat *sb)
{

	return (dostat(fd, "", sb, AT_EMPTY_PATH));
}

#endif /* __linux__ */
