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
 * O_RESOLVE_BENEATH and AT_RESOLVE_BENEATH on NetBSD and OpenBSD,
 * whose kernels have no such lookup (compat/include/common/
 * mkfb_beneath.h).  The path is resolved here one component at a
 * time, as FreeBSD's kernel resolves it: an absolute path, or a ".."
 * or a symbolic link that would lead above the starting directory,
 * fails.  FreeBSD reports that with ENOTCAPABLE; these hosts have no
 * such error, and EACCES is reported, as on Linux (cp(1) treats both
 * alike).  Directories are opened with O_NOFOLLOW, and the last
 * component is used with O_NOFOLLOW or AT_SYMLINK_NOFOLLOW once it is
 * known not to be a symbolic link, so that a link put in place
 * during the lookup is not followed.  A path that ends with a slash
 * names a directory: a symbolic link there is followed, and anything
 * else than a directory fails with ENOTDIR.
 */
#if defined(__NetBSD__) || defined(__OpenBSD__)

#define	MKFB_BENEATH_IMPL

#include <sys/types.h>
#include <sys/stat.h>

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdarg.h>
#include <string.h>
#include <unistd.h>

#define	BENEATH_MAXDEPTH	128	/* directories open at once */
#define	BENEATH_MAXLINKS	32	/* symbolic links followed */

int	mkfb_open(const char *, int, ...);
int	mkfb_openat(int, const char *, int, ...);
int	mkfb_fstatat(int, const char *, struct stat *, int);
int	mkfb_unlinkat(int, const char *, int);
int	mkfb_fchmodat(int, const char *, mode_t, int);
int	mkfb_fchownat(int, const char *, uid_t, gid_t, int);
int	mkfb_utimensat(int, const char *, const struct timespec *, int);

static void
closeall(int *fds, int depth)
{
	int serrno;

	serrno = errno;
	while (depth > 0)
		(void)close(fds[depth--]);
	errno = serrno;
}

/*
 * Resolve path below dirfd.  On success *pfd is the directory that
 * holds the last component (dirfd itself, or a descriptor the caller
 * closes) and last its name, which is not a symbolic link when follow
 * is set.
 */
static int
beneath(int dirfd, const char *path, int follow, int *pfd,
    char last[NAME_MAX + 1])
{
	static char dot[] = ".";
	char buf[PATH_MAX], link[PATH_MAX], *comp, *rest;
	int fds[BENEATH_MAXDEPTH + 1];
	struct stat st;
	ssize_t n;
	size_t len;
	int depth, fd, final, links, mustdir;

	if (path[0] == '\0') {
		errno = ENOENT;
		return (-1);
	}
	if (path[0] == '/') {
		errno = EACCES;
		return (-1);
	}
	if (strlcpy(buf, path, sizeof(buf)) >= sizeof(buf)) {
		errno = ENAMETOOLONG;
		return (-1);
	}
	fds[0] = dirfd;
	depth = 0;
	links = 0;
	rest = buf;
	for (;;) {
		while (*rest == '/')
			rest++;
		comp = rest;
		len = strcspn(comp, "/");
		rest = comp + len;
		mustdir = *rest == '/';
		while (*rest == '/')
			rest++;
		/* The last component; with a slash after it, a directory. */
		final = *rest == '\0';
		mustdir = mustdir && final;
		comp[len] = '\0';
		if (len > NAME_MAX) {
			errno = ENAMETOOLONG;
			goto fail;
		}
		if (strcmp(comp, "..") == 0) {
			if (depth == 0) {
				errno = EACCES;
				goto fail;
			}
			(void)close(fds[depth--]);
			if (final) {
				comp = dot;
				break;
			}
			continue;
		}
		if (strcmp(comp, ".") == 0) {
			if (final)
				break;
			continue;
		}
		if (fstatat(fds[depth], comp, &st, AT_SYMLINK_NOFOLLOW) == -1) {
			if (final && !mustdir && errno == ENOENT)
				break;
			goto fail;
		}
		if (S_ISLNK(st.st_mode) && (!final || mustdir || follow)) {
			/* Go on with the link's text, then the rest. */
			if (++links > BENEATH_MAXLINKS) {
				errno = ELOOP;
				goto fail;
			}
			n = readlinkat(fds[depth], comp, link,
			    sizeof(link) - 1);
			if (n == -1)
				goto fail;
			link[n] = '\0';
			if (n == 0 || link[0] == '/') {
				errno = n == 0 ? ENOENT : EACCES;
				goto fail;
			}
			if (!final || mustdir) {
				/* The rest is empty after a last slash. */
				if ((size_t)n + 1 + strlen(rest) >= sizeof(link)) {
					errno = ENAMETOOLONG;
					goto fail;
				}
				link[n] = '/';
				(void)strlcpy(link + n + 1, rest,
				    sizeof(link) - n - 1);
			}
			(void)strlcpy(buf, link, sizeof(buf));
			rest = buf;
			continue;
		}
		if (final) {
			if (mustdir && !S_ISDIR(st.st_mode)) {
				errno = ENOTDIR;
				goto fail;
			}
			break;
		}
		if (depth == BENEATH_MAXDEPTH) {
			errno = ENAMETOOLONG;
			goto fail;
		}
		fd = openat(fds[depth], comp,
		    O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
		if (fd == -1)
			goto fail;
		fds[++depth] = fd;
	}
	(void)strlcpy(last, comp, NAME_MAX + 1);
	*pfd = fds[depth];
	closeall(fds, depth - 1);
	return (0);

fail:
	closeall(fds, depth);
	return (-1);
}

static void
done(int dirfd, int pfd)
{
	int serrno;

	if (pfd != dirfd) {
		serrno = errno;
		(void)close(pfd);
		errno = serrno;
	}
}

/*
 * With O_NOFOLLOW, a symbolic link as the last component fails with
 * EMLINK on FreeBSD, with ELOOP on OpenBSD and with EFTYPE on NetBSD;
 * cmp(1) and others take EMLINK as the sign that the file is a link.
 * The error stays for anything else.
 */
static int
nofollow_errno(int dirfd, const char *path, int flags, int fd)
{
	struct stat sb;
	int serrno;

	if (fd != -1 || (flags & O_NOFOLLOW) == 0)
		return (fd);
#ifdef __NetBSD__
	if (errno != EFTYPE)
		return (-1);
#else
	if (errno != ELOOP)
		return (-1);
#endif
	serrno = errno;
	if (fstatat(dirfd, path, &sb, AT_SYMLINK_NOFOLLOW) == 0 &&
	    S_ISLNK(sb.st_mode))
		errno = EMLINK;
	else
		errno = serrno;
	return (-1);
}

int
mkfb_openat(int dirfd, const char *path, int flags, ...)
{
	char last[NAME_MAX + 1];
	va_list ap;
	mode_t mode;
	int fd, pfd;

	mode = 0;
	if (flags & O_CREAT) {
		va_start(ap, flags);
		mode = (mode_t)va_arg(ap, int);
		va_end(ap);
	}
	if ((flags & O_RESOLVE_BENEATH) == 0)
		return (nofollow_errno(dirfd, path, flags,
		    openat(dirfd, path, flags, mode)));
	flags &= ~O_RESOLVE_BENEATH;
	if (beneath(dirfd, path, (flags & O_NOFOLLOW) == 0, &pfd, last) == -1)
		return (-1);
	fd = nofollow_errno(pfd, last, flags,
	    openat(pfd, last, flags | O_NOFOLLOW, mode));
	done(dirfd, pfd);
	return (fd);
}

int
mkfb_open(const char *path, int flags, ...)
{
	va_list ap;
	mode_t mode;

	mode = 0;
	if (flags & O_CREAT) {
		va_start(ap, flags);
		mode = (mode_t)va_arg(ap, int);
		va_end(ap);
	}
	return (mkfb_openat(AT_FDCWD, path, flags, mode));
}

/*
 * The calls that take AT_ flags, with AT_RESOLVE_BENEATH: resolve,
 * then call fn on the parent with the last component, without
 * following it.
 */
#define	BENEATH_AT(fn, dirfd, path, flags, ...) do {			\
	char last[NAME_MAX + 1];					\
	int pfd, rv;							\
									\
	if (beneath((dirfd), (path),					\
	    ((flags) & AT_SYMLINK_NOFOLLOW) == 0, &pfd, last) == -1)	\
		return (-1);						\
	rv = fn(pfd, last, __VA_ARGS__);				\
	done((dirfd), pfd);						\
	return (rv);							\
} while (0)

#define	AT_FLAGS(flags)	(((flags) & ~AT_RESOLVE_BENEATH) | AT_SYMLINK_NOFOLLOW)

int
mkfb_fstatat(int dirfd, const char *path, struct stat *sb, int flags)
{
	if ((flags & AT_RESOLVE_BENEATH) == 0)
		return (fstatat(dirfd, path, sb, flags));
	BENEATH_AT(fstatat, dirfd, path, flags, sb, AT_FLAGS(flags));
}

int
mkfb_unlinkat(int dirfd, const char *path, int flags)
{
	if ((flags & AT_RESOLVE_BENEATH) == 0)
		return (unlinkat(dirfd, path, flags));
	flags &= ~AT_RESOLVE_BENEATH;
	BENEATH_AT(unlinkat, dirfd, path, flags | AT_SYMLINK_NOFOLLOW, flags);
}

int
mkfb_fchmodat(int dirfd, const char *path, mode_t mode, int flags)
{
	if ((flags & AT_RESOLVE_BENEATH) == 0)
		return (fchmodat(dirfd, path, mode, flags));
	BENEATH_AT(fchmodat, dirfd, path, flags, mode, AT_FLAGS(flags));
}

int
mkfb_fchownat(int dirfd, const char *path, uid_t owner, gid_t group,
    int flags)
{
	if ((flags & AT_RESOLVE_BENEATH) == 0)
		return (fchownat(dirfd, path, owner, group, flags));
	BENEATH_AT(fchownat, dirfd, path, flags, owner, group,
	    AT_FLAGS(flags));
}

int
mkfb_utimensat(int dirfd, const char *path, const struct timespec *times,
    int flags)
{
	if ((flags & AT_RESOLVE_BENEATH) == 0)
		return (utimensat(dirfd, path, times, flags));
	BENEATH_AT(utimensat, dirfd, path, flags, times, AT_FLAGS(flags));
}

#endif /* __NetBSD__ || __OpenBSD__ */
