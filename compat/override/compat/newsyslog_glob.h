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
 * mkfreebase: FreeBSD's glob_t has gl_matchc, the number of paths that
 * matched the pattern, which newsyslog(8) reads after a glob(3) with
 * GLOB_NOCHECK: 0 when the pattern matched nothing and gl_pathv holds
 * only the pattern itself.  The GNU C library has no such field.
 * newsyslog on Linux is compiled with this header first; it puts a
 * glob_t with gl_matchc in place of the host's, around the host's
 * glob(3) (libmkfb's on Linux, compat/glob.c).
 */
#ifndef _MKFB_NEWSYSLOG_GLOB_H_
#define	_MKFB_NEWSYSLOG_GLOB_H_

#include <glob.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
	size_t	gl_pathc;
	size_t	gl_matchc;
	char	**gl_pathv;
	glob_t	mkfb_glob;
	char	*mkfb_nocheck[2];
} mkfb_nsl_glob_t;

static inline int
mkfb_nsl_glob(const char *pattern, int flags,
    int (*errfunc)(const char *, int), mkfb_nsl_glob_t *g)
{
	int r;

	memset(g, 0, sizeof(*g));
	r = glob(pattern, flags & ~GLOB_NOCHECK, errfunc, &g->mkfb_glob);
	if (r == 0) {
		g->gl_pathc = g->gl_matchc = g->mkfb_glob.gl_pathc;
		g->gl_pathv = g->mkfb_glob.gl_pathv;
		return (0);
	}
	if (r != GLOB_NOMATCH || (flags & GLOB_NOCHECK) == 0)
		return (r);
	if ((g->mkfb_nocheck[0] = strdup(pattern)) == NULL)
		return (GLOB_NOSPACE);
	g->gl_pathc = 1;
	g->gl_matchc = 0;
	g->gl_pathv = g->mkfb_nocheck;
	return (0);
}

static inline void
mkfb_nsl_globfree(mkfb_nsl_glob_t *g)
{

	if (g->gl_pathv == g->mkfb_nocheck)
		free(g->mkfb_nocheck[0]);
	else if (g->gl_pathv != NULL)
		globfree(&g->mkfb_glob);
	g->gl_pathv = NULL;
}

#define	glob_t		mkfb_nsl_glob_t
#undef	glob
#define	glob(p, f, e, g)	mkfb_nsl_glob(p, f, e, g)
#define	globfree(g)	mkfb_nsl_globfree(g)

#endif /* !_MKFB_NEWSYSLOG_GLOB_H_ */
