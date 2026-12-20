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
 * readdir(3) with FreeBSD's d_namlen (compat/include/linux/dirent.h),
 * and FreeBSD's __opendir2(3) for the FreeBSD sources in libmkfb
 * (compat/override/compat/dirent.h).
 */
#define	MKFB_DIRENT_REAL
#include <sys/types.h>

#include <dirent.h>
#include <string.h>

#ifdef MKFB_NEED_OPENDIR2
DIR *
__opendir2(const char *name, int flags)
{
	(void)flags;
	return (opendir(name));
}
#endif

#ifdef __linux__

#include <stdlib.h>
#include <unistd.h>

struct mkfb_dirent {
	ino_t		d_ino;
	off_t		d_off;
	unsigned short	d_reclen;
	unsigned char	d_type;
	unsigned short	d_namlen;
	char		d_name[256];
};

struct mkfb_dirent *mkfb_readdir(DIR *);
int	mkfb_closedir(DIR *);

/*
 * One entry for each open directory: readdir(3)'s result stays valid
 * until the next call on the same directory, as POSIX says, also when
 * a program reads several directories at once.
 */
struct ent {
	DIR			*dirp;
	struct mkfb_dirent	de;
	struct ent		*next;
};
static struct ent *ents;

struct mkfb_dirent *
mkfb_readdir(DIR *dirp)
{
	struct dirent *de;
	struct ent *e;
	size_t len;

	if ((de = readdir(dirp)) == NULL)
		return (NULL);
	for (e = ents; e != NULL; e = e->next)
		if (e->dirp == dirp)
			break;
	if (e == NULL) {
		if ((e = calloc(1, sizeof(*e))) == NULL)
			return (NULL);
		e->dirp = dirp;
		e->next = ents;
		ents = e;
	}
	len = strlen(de->d_name);
	if (len >= sizeof(e->de.d_name))
		len = sizeof(e->de.d_name) - 1;
	e->de.d_ino = de->d_ino;
	e->de.d_off = de->d_off;
	e->de.d_reclen = de->d_reclen;
	e->de.d_type = de->d_type;
	e->de.d_namlen = (unsigned short)len;
	memcpy(e->de.d_name, de->d_name, len);
	e->de.d_name[len] = '\0';
	return (&e->de);
}

int
mkfb_closedir(DIR *dirp)
{
	struct ent **ep, *e;

	for (ep = &ents; (e = *ep) != NULL; ep = &e->next)
		if (e->dirp == dirp) {
			*ep = e->next;
			free(e);
			break;
		}
	return (closedir(dirp));
}

/*
 * FreeBSD's fdclosedir(3).  The GNU C library cannot free a DIR and
 * keep its descriptor open: the descriptor is duplicated, the
 * directory closed, and the copy moved back to the same number.
 */
int mkfb_fdclosedir(DIR *);

int
mkfb_fdclosedir(DIR *dirp)
{
	int fd, nfd;

	fd = dirfd(dirp);
	if ((nfd = dup(fd)) == -1)
		return (-1);
	(void)mkfb_closedir(dirp);
	if (dup2(nfd, fd) == -1) {
		(void)close(nfd);
		return (-1);
	}
	(void)close(nfd);
	return (fd);
}

#endif /* __linux__ */
