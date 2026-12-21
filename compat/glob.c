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
 * glob(3) for programs built with libmkfb's struct dirent and struct
 * stat on Linux (compat/include/linux/glob.h).  Without
 * GLOB_ALTDIRFUNC it is the GNU C library's glob(3).  With it, the
 * GNU C library calls the program's gl_opendir, gl_readdir,
 * gl_closedir, gl_lstat and gl_stat and reads their results in its
 * own layout; here it calls functions that call the program's and
 * convert the results.  restore(8) uses this for its interactive
 * mode.
 */
#ifdef __linux__

#define	MKFB_DIRENT_REAL
#define	MKFB_STAT_REAL
#define	MKFB_GLOB_REAL
#include <sys/types.h>
#include <sys/stat.h>

#include <dirent.h>
#include <errno.h>
#include <glob.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* libmkfb's structures (compat/include/linux/dirent.h, sys/stat.h). */
struct mkfb_dirent {
	ino_t		d_ino;
	off_t		d_off;
	unsigned short	d_reclen;
	unsigned char	d_type;
	unsigned short	d_namlen;
	char		d_name[256];
};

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

int	mkfb_glob(const char *, int, int (*)(const char *, int), glob_t *);

#ifdef GLOB_ALTDIRFUNC
/* The program's functions, for the glob(3) call in progress. */
static __thread struct {
	void			*(*opendir)(const char *);
	struct mkfb_dirent	*(*readdir)(void *);
	void			(*closedir)(void *);
	int			(*lstat)(const char *, struct mkfb_stat *);
	int			(*stat)(const char *, struct mkfb_stat *);
} prog;

struct shimdir {
	void		*dir;
	struct dirent	de;
};

static void *
shim_opendir(const char *path)
{
	struct shimdir *s;
	void *dir;

	if ((dir = prog.opendir(path)) == NULL)
		return (NULL);
	if ((s = calloc(1, sizeof(*s))) == NULL) {
		prog.closedir(dir);
		errno = ENOMEM;
		return (NULL);
	}
	s->dir = dir;
	return (s);
}

static struct dirent *
shim_readdir(void *p)
{
	struct shimdir *s = p;
	struct mkfb_dirent *m;
	size_t n;

	if ((m = prog.readdir(s->dir)) == NULL)
		return (NULL);
	memset(&s->de, 0, sizeof(s->de));
	s->de.d_ino = m->d_ino;
	s->de.d_off = m->d_off;
	s->de.d_reclen = sizeof(s->de);
	s->de.d_type = m->d_type;
	n = m->d_namlen;
	if (n >= sizeof(s->de.d_name))
		n = sizeof(s->de.d_name) - 1;
	memcpy(s->de.d_name, m->d_name, n);
	s->de.d_name[n] = '\0';
	return (&s->de);
}

static void
shim_closedir(void *p)
{
	struct shimdir *s = p;

	prog.closedir(s->dir);
	free(s);
}

static int
shim_conv(int r, const struct mkfb_stat *m, struct stat *sb)
{

	if (r != 0)
		return (r);
	memset(sb, 0, sizeof(*sb));
	sb->st_dev = m->st_dev;
	sb->st_ino = m->st_ino;
	sb->st_nlink = m->st_nlink;
	sb->st_mode = m->st_mode;
	sb->st_uid = m->st_uid;
	sb->st_gid = m->st_gid;
	sb->st_rdev = m->st_rdev;
	sb->st_size = m->st_size;
	sb->st_blksize = m->st_blksize;
	sb->st_blocks = m->st_blocks;
	sb->st_atim = m->st_atim;
	sb->st_mtim = m->st_mtim;
	sb->st_ctim = m->st_ctim;
	return (0);
}

static int
shim_lstat(const char *path, struct stat *sb)
{
	struct mkfb_stat m;

	return (shim_conv(prog.lstat(path, &m), &m, sb));
}

static int
shim_stat(const char *path, struct stat *sb)
{
	struct mkfb_stat m;

	return (shim_conv(prog.stat(path, &m), &m, sb));
}
#endif /* GLOB_ALTDIRFUNC */

int
mkfb_glob(const char *pattern, int flags, int (*errfunc)(const char *, int),
    glob_t *pglob)
{
#ifdef GLOB_ALTDIRFUNC
	glob_t saved;
	int r;

	if ((flags & GLOB_ALTDIRFUNC) == 0)
		return (glob(pattern, flags, errfunc, pglob));
	saved = *pglob;
	prog.opendir = (void *(*)(const char *))pglob->gl_opendir;
	prog.readdir = (struct mkfb_dirent *(*)(void *))pglob->gl_readdir;
	prog.closedir = pglob->gl_closedir;
	prog.lstat = (int (*)(const char *, struct mkfb_stat *))
	    pglob->gl_lstat;
	prog.stat = (int (*)(const char *, struct mkfb_stat *))pglob->gl_stat;
	pglob->gl_opendir = shim_opendir;
	pglob->gl_readdir = (void *)shim_readdir;
	pglob->gl_closedir = shim_closedir;
	pglob->gl_lstat = (void *)shim_lstat;
	pglob->gl_stat = (void *)shim_stat;
	r = glob(pattern, flags, errfunc, pglob);
	pglob->gl_opendir = saved.gl_opendir;
	pglob->gl_readdir = saved.gl_readdir;
	pglob->gl_closedir = saved.gl_closedir;
	pglob->gl_lstat = saved.gl_lstat;
	pglob->gl_stat = saved.gl_stat;
	return (r);
#else
	/*
	 * musl has no GLOB_ALTDIRFUNC; a program that needs it (restore)
	 * does not build there.
	 */
	return (glob(pattern, flags, errfunc, pglob));
#endif
}

#endif /* __linux__ */
