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
 * FreeBSD's funopen(3) on glibc's fopencookie(3).  The functions the
 * caller gives take and return int and off_t, as FreeBSD's do;
 * fopencookie's take size_t and return ssize_t, and its seek function
 * returns the new offset through a pointer.
 */
#ifdef __linux__

#define	MKFB_STDIO_REAL
#include <sys/types.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

FILE	*funopen(const void *, int (*)(void *, char *, int),
	    int (*)(void *, const char *, int), off_t (*)(void *, off_t, int),
	    int (*)(void *));

struct funcookie {
	void	*cookie;
	int	(*readfn)(void *, char *, int);
	int	(*writefn)(void *, const char *, int);
	off_t	(*seekfn)(void *, off_t, int);
	int	(*closefn)(void *);
};

static ssize_t
fc_read(void *c, char *buf, size_t n)
{
	struct funcookie *fc = c;

	return (fc->readfn(fc->cookie, buf, n > INT_MAX ? INT_MAX : (int)n));
}

static ssize_t
fc_write(void *c, const char *buf, size_t n)
{
	struct funcookie *fc = c;

	return (fc->writefn(fc->cookie, buf, n > INT_MAX ? INT_MAX : (int)n));
}

static int
fc_seek(void *c, off64_t *off, int whence)
{
	struct funcookie *fc = c;
	off_t rv;

	if ((rv = fc->seekfn(fc->cookie, (off_t)*off, whence)) == -1)
		return (-1);
	*off = rv;
	return (0);
}

static int
fc_close(void *c)
{
	struct funcookie *fc = c;
	int rv;

	rv = fc->closefn != NULL ? fc->closefn(fc->cookie) : 0;
	free(fc);
	return (rv);
}

FILE *
funopen(const void *cookie, int (*readfn)(void *, char *, int),
    int (*writefn)(void *, const char *, int),
    off_t (*seekfn)(void *, off_t, int), int (*closefn)(void *))
{
	cookie_io_functions_t io = { NULL, NULL, NULL, fc_close };
	struct funcookie *fc;
	const char *mode;
	FILE *fp;

	if (readfn == NULL && writefn == NULL) {
		errno = EINVAL;
		return (NULL);
	}
	if ((fc = malloc(sizeof(*fc))) == NULL)
		return (NULL);
	fc->cookie = (void *)(uintptr_t)cookie;
	fc->readfn = readfn;
	fc->writefn = writefn;
	fc->seekfn = seekfn;
	fc->closefn = closefn;
	if (readfn != NULL)
		io.read = fc_read;
	if (writefn != NULL)
		io.write = fc_write;
	if (seekfn != NULL)
		io.seek = fc_seek;
	if (readfn != NULL && writefn != NULL)
		mode = "r+";
	else if (readfn != NULL)
		mode = "r";
	else
		mode = "w";
	if ((fp = fopencookie(fc, mode, io)) == NULL)
		free(fc);
	return (fp);
}

#endif /* __linux__ */
