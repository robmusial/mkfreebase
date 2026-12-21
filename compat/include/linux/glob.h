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
 * mkfreebase: glob(3) on Linux with libmkfb's struct dirent and
 * struct stat (FreeBSD's members; compat/include/linux/dirent.h and
 * sys/stat.h).  With GLOB_ALTDIRFUNC the GNU C library's glob(3) calls
 * the program's directory and stat functions and reads the results in
 * its own layout; mkfb_glob() (compat/glob.c) converts them.  The two
 * headers come first, so that glob_t names the program's types.
 */
#include <sys/stat.h>
#include <dirent.h>

#include_next <glob.h>

#if !defined(_MKFB_LINUX_GLOB_H_) && !defined(MKFB_GLOB_REAL)
#define	_MKFB_LINUX_GLOB_H_

/*
 * musl's glob(3) has no brace expansion; a pattern with braces
 * matches them literally there (ftp's mget and the like).
 */
#ifndef GLOB_BRACE
#define	GLOB_BRACE	0
#endif

#include <sys/cdefs.h>

__BEGIN_DECLS
int	mkfb_glob(const char *, int, int (*)(const char *, int), glob_t *);
__END_DECLS

#undef	glob
#define	glob(pattern, flags, errfunc, pglob)				\
	mkfb_glob(pattern, flags, errfunc, pglob)

#endif
