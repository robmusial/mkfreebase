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
 * readdir(3) with FreeBSD's d_namlen and FreeBSD's __opendir2(3), for
 * the FreeBSD sources in libmkfb (see compat/override/compat/dirent.h).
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


struct mkfb_dirent {
	ino_t		d_ino;
	off_t		d_off;
	unsigned short	d_reclen;
	unsigned char	d_type;
	unsigned short	d_namlen;
	char		d_name[256];
};

struct mkfb_dirent *mkfb_readdir(DIR *);

/* Valid until the next call in the same thread, which is what fts needs. */
static __thread struct mkfb_dirent ent;

struct mkfb_dirent *
mkfb_readdir(DIR *dirp)
{
	struct dirent *de;
	size_t len;

	if ((de = readdir(dirp)) == NULL)
		return (NULL);
	len = strlen(de->d_name);
	if (len >= sizeof(ent.d_name))
		len = sizeof(ent.d_name) - 1;
	ent.d_ino = de->d_ino;
	ent.d_off = de->d_off;
	ent.d_reclen = de->d_reclen;
	ent.d_type = de->d_type;
	ent.d_namlen = (unsigned short)len;
	memcpy(ent.d_name, de->d_name, len);
	ent.d_name[len] = '\0';
	return (&ent);
}

#endif /* __linux__ */
