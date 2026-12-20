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
 * O_RESOLVE_BENEATH and AT_RESOLVE_BENEATH on Linux (see
 * compat/include/linux/fcntl.h).
 */
#ifdef __linux__

#include <sys/types.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <sys/syscall.h>

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdarg.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>

#include <linux/openat2.h>

#undef openat
#undef open
#undef unlinkat
#undef fchmodat
#undef fchownat
#undef utimensat

/*
 * Whether open(2) takes a mode with these flags.  O_TMPFILE includes
 * O_DIRECTORY's bit, so all of its bits must be set: testing for any
 * of them would read a mode that the caller of an O_DIRECTORY open
 * did not pass, and openat2(2) fails with EINVAL on a mode without
 * O_CREAT or O_TMPFILE.
 */
#define	NEEDS_MODE(flags)						\
	(((flags) & O_CREAT) != 0 || ((flags) & O_TMPFILE) == O_TMPFILE)

static int
openat2_beneath(int dirfd, const char *path, int flags, mode_t mode)
{
	struct open_how how;
	int fd;

	memset(&how, 0, sizeof(how));
	how.flags = (uint64_t)flags;
	/*
	 * openat2(2) fails with EINVAL on mode bits beyond the permissions,
	 * which open(2) and FreeBSD's kernel ignore; cp(1) passes st_mode
	 * with the file type in it.
	 */
	if (NEEDS_MODE(flags))
		how.mode = mode & 07777;
	how.resolve = RESOLVE_BENEATH;
	fd = (int)syscall(SYS_openat2, dirfd, path, &how, sizeof(how));
	if (fd == -1 && errno == EXDEV)
		errno = EACCES;
	return (fd);
}

/*
 * Opening a socket fails with ENXIO on Linux and with EOPNOTSUPP on
 * FreeBSD, where tee(1) and others take EOPNOTSUPP as the sign to
 * connect(2) to the socket instead.
 */
static int
socket_errno(int dirfd, const char *path, int fd)
{
	struct stat sb;
	int serrno;

	if (fd != -1 || errno != ENXIO)
		return (fd);
	serrno = errno;
	if (fstatat(dirfd, path, &sb, 0) == 0 && S_ISSOCK(sb.st_mode))
		errno = EOPNOTSUPP;
	else
		errno = serrno;
	return (-1);
}

/*
 * With O_NOFOLLOW, a symbolic link as the last component fails with
 * EMLINK on FreeBSD and with ELOOP on Linux; cmp(1) and others take
 * EMLINK as the sign that the file is a link.  ELOOP stays for a
 * loop of links before the last component.
 */
static int
nofollow_errno(int dirfd, const char *path, int flags, int fd)
{
	struct stat sb;

	if (fd != -1 || errno != ELOOP || (flags & O_NOFOLLOW) == 0)
		return (fd);
	if (fstatat(dirfd, path, &sb, AT_SYMLINK_NOFOLLOW) == 0 &&
	    S_ISLNK(sb.st_mode))
		errno = EMLINK;
	else
		errno = ELOOP;
	return (-1);
}

int	mkfb_devfd(const char *, int);
int	mkfb_devfd_open(int, int);
static int lock_open(int, const char *, int, mode_t);

int
mkfb_openat(int dirfd, const char *path, int flags, ...)
{
	va_list ap;
	mode_t mode = 0;
	int n;

	if (NEEDS_MODE(flags)) {
		va_start(ap, flags);
		mode = (mode_t)va_arg(ap, int);
		va_end(ap);
	}
	if (path != NULL && path[0] == '/' &&
	    (n = mkfb_devfd(path, (flags & O_NOFOLLOW) != 0)) != -1)
		return (mkfb_devfd_open(n, flags));
	if ((flags & (O_SHLOCK | O_EXLOCK)) != 0)
		return (lock_open(dirfd, path, flags, mode));
	if (flags & O_RESOLVE_BENEATH)
		return (nofollow_errno(dirfd, path, flags,
		    socket_errno(dirfd, path, openat2_beneath(dirfd, path,
		    flags & ~O_RESOLVE_BENEATH, mode))));
	return (nofollow_errno(dirfd, path, flags,
	    socket_errno(dirfd, path, openat(dirfd, path, flags, mode))));
}

/*
 * FreeBSD's O_SHLOCK and O_EXLOCK: open, then lock the file with
 * flock(2), without waiting when O_NONBLOCK is given; the open fails
 * when the lock does.
 */
static int
lock_open(int dirfd, const char *path, int flags, mode_t mode)
{
	int fd, op, serrno;

	op = (flags & O_EXLOCK) != 0 ? LOCK_EX : LOCK_SH;
	if ((flags & O_NONBLOCK) != 0)
		op |= LOCK_NB;
	fd = mkfb_openat(dirfd, path, flags & ~(O_SHLOCK | O_EXLOCK), mode);
	if (fd == -1)
		return (-1);
	if (flock(fd, op) == -1) {
		serrno = errno;
		(void)close(fd);
		errno = serrno;
		return (-1);
	}
	return (fd);
}

int
mkfb_open(const char *path, int flags, ...)
{
	va_list ap;
	mode_t mode = 0;

	if (NEEDS_MODE(flags)) {
		va_start(ap, flags);
		mode = (mode_t)va_arg(ap, int);
		va_end(ap);
	}
	return (mkfb_openat(AT_FDCWD, path, flags, mode));
}

/*
 * Open the directory that holds the last component of path, beneath
 * dirfd, and point *base at that component.  Returns the descriptor,
 * which the caller closes if it is not dirfd, or -1.
 */
int	mkfb_parent_beneath(int, const char *, const char **);

int
mkfb_parent_beneath(int dirfd, const char *path, const char **base)
{
	char dir[PATH_MAX];
	const char *end, *slash;
	size_t len;

	/* The last component, with any slashes that follow it. */
	end = path + strlen(path);
	while (end > path && end[-1] == '/')
		end--;
	for (slash = end; slash > path && slash[-1] != '/'; slash--)
		;
	*base = slash;
	if (strncmp(slash, "..", 2) == 0 && (slash[2] == '/' ||
	    slash[2] == '\0')) {
		errno = EACCES;
		return (-1);
	}
	if (slash == path)
		return (dirfd);
	len = (size_t)(slash - path);
	if (len >= sizeof(dir)) {
		errno = ENAMETOOLONG;
		return (-1);
	}
	memcpy(dir, path, len);
	dir[len] = '\0';
	return (openat2_beneath(dirfd, dir, O_PATH | O_DIRECTORY | O_CLOEXEC,
	    0));
}

#define	BENEATH(call) do {						\
	const char *base;						\
	int pfd, rv, serrno;						\
									\
	if ((flags & AT_RESOLVE_BENEATH) == 0)				\
		return (call(dirfd, path));				\
	flags &= ~AT_RESOLVE_BENEATH;					\
	if ((pfd = mkfb_parent_beneath(dirfd, path, &base)) == -1)		\
		return (-1);						\
	rv = call(pfd, base);						\
	serrno = errno;							\
	if (pfd != dirfd)						\
		(void)close(pfd);					\
	errno = serrno;							\
	return (rv);							\
} while (0)

#define	UNLINKAT(d, p)	unlinkat((d), (p), flags)
#define	FCHMODAT(d, p)	fchmodat((d), (p), mode, flags)
#define	FCHOWNAT(d, p)	fchownat((d), (p), owner, group, flags)
#define	UTIMENSAT(d, p)	utimensat((d), (p), times, flags)

int
mkfb_unlinkat(int dirfd, const char *path, int flags)
{
	BENEATH(UNLINKAT);
}

int
mkfb_fchmodat(int dirfd, const char *path, mode_t mode, int flags)
{
	BENEATH(FCHMODAT);
}

int
mkfb_fchownat(int dirfd, const char *path, uid_t owner, gid_t group,
    int flags)
{
	BENEATH(FCHOWNAT);
}

int
mkfb_utimensat(int dirfd, const char *path, const struct timespec *times,
    int flags)
{
	BENEATH(UTIMENSAT);
}

#endif /* __linux__ */
