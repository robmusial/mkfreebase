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
 * FreeBSD's fdscandir(3) and scandirat(3), for hosts whose C library
 * has scandir(3) but not these (NetBSD; OpenBSD, which has
 * scandirat(3) and lacks fdscandir(3)).  As FreeBSD's,
 * fdscandir() reads the directory from the descriptor's current
 * offset and leaves the descriptor open.
 */
#if defined(__NetBSD__) || defined(__OpenBSD__)

#include <sys/types.h>

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef int	select_fn(const struct dirent *);
typedef int	compar_fn(const struct dirent **, const struct dirent **);

static int
scandir_dirp(DIR *dirp, struct dirent ***namelist, select_fn *select,
    compar_fn *dcomp)
{
	struct dirent *d, *p, **names, **n;
	size_t arraysz, numitems, size;
	int serrno;

	numitems = 0;
	arraysz = 32;
	names = malloc(arraysz * sizeof(*names));
	if (names == NULL)
		return (-1);
	/* As FreeBSD's scandir(3): an error of readdir(3) is one here. */
	for (;;) {
		errno = 0;
		if ((d = readdir(dirp)) == NULL) {
			if (errno != 0)
				goto fail;
			break;
		}
		if (select != NULL && !(*select)(d))
			continue;
		if (numitems >= arraysz) {
			n = reallocarray(names, arraysz * 2, sizeof(*names));
			if (n == NULL)
				goto fail;
			names = n;
			arraysz *= 2;
		}
		size = offsetof(struct dirent, d_name) + d->d_namlen + 1;
		if ((p = malloc(size)) == NULL)
			goto fail;
		memcpy(p, d, size);
		names[numitems++] = p;
	}
	if (numitems > 0 && dcomp != NULL)
		qsort(names, numitems, sizeof(*names),
		    (int (*)(const void *, const void *))dcomp);
	*namelist = names;
	return ((int)numitems);

fail:
	serrno = errno;
	while (numitems > 0)
		free(names[--numitems]);
	free(names);
	errno = serrno;
	return (-1);
}

static int
scandir_fd(int fd, struct dirent ***namelist, select_fn *select,
    compar_fn *dcomp)
{
	DIR *dirp;
	int ret, serrno;

	if ((dirp = fdopendir(fd)) == NULL) {
		serrno = errno;
		(void)close(fd);
		errno = serrno;
		return (-1);
	}
	ret = scandir_dirp(dirp, namelist, select, dcomp);
	serrno = errno;
	(void)closedir(dirp);
	errno = serrno;
	return (ret);
}

int
fdscandir(int dirfd, struct dirent ***namelist, select_fn *select,
    compar_fn *dcomp)
{
	int fd;

	/* The duplicate shares the offset and is closed with the DIR. */
	if ((fd = fcntl(dirfd, F_DUPFD_CLOEXEC, 0)) == -1)
		return (-1);
	return (scandir_fd(fd, namelist, select, dcomp));
}

#ifdef __NetBSD__
int
scandirat(int dirfd, const char *dirname, struct dirent ***namelist,
    select_fn *select, compar_fn *dcomp)
{
	int fd;

	fd = openat(dirfd, dirname, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	if (fd == -1)
		return (-1);
	return (scandir_fd(fd, namelist, select, dcomp));
}
#endif /* __NetBSD__ */

#endif /* __NetBSD__ || __OpenBSD__ */
