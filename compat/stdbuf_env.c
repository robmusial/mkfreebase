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
 * putenv(3) for FreeBSD's stdbuf(1).  stdbuf preloads libstdbuf into
 * the command it runs by appending FreeBSD's path of the library,
 * /usr/lib/libstdbuf.so, to LD_PRELOAD (usr.bin/stdbuf/stdbuf.c,
 * appendenv()).  Here the library is below the install root, so the
 * path is moved there.  macOS's dynamic linker reads
 * DYLD_INSERT_LIBRARIES, not LD_PRELOAD, so on macOS the library is
 * added to that variable as well.  stdbuf's header override
 * (compat/override/usr.bin/stdbuf/stdlib.h) renames its calls of
 * putenv(3) to this function; no other program uses it.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef MKFB_ROOT
#define	MKFB_ROOT	""
#endif

#define	PRELOAD		"LD_PRELOAD="
#define	LIBSTDBUF	"/usr/lib/libstdbuf.so"

int	mkfb_stdbuf_putenv(char *);

int
mkfb_stdbuf_putenv(char *string)
{
	char *moved;
	size_t len, plen, llen;
#ifdef __APPLE__
	const char *cur;
	char *dyld;
#endif

	len = strlen(string);
	plen = strlen(PRELOAD);
	llen = strlen(LIBSTDBUF);
	/* Only LD_PRELOAD=[...:]/usr/lib/libstdbuf.so is changed. */
	if (strncmp(string, PRELOAD, plen) != 0 || len < plen + llen ||
	    strcmp(string + len - llen, LIBSTDBUF) != 0 ||
	    (len > plen + llen && string[len - llen - 1] != ':'))
		return (putenv(string));
	if (asprintf(&moved, "%.*s%s%s", (int)(len - llen), string,
	    MKFB_ROOT, LIBSTDBUF) < 0)
		return (-1);
#ifdef __APPLE__
	cur = getenv("DYLD_INSERT_LIBRARIES");
	if (asprintf(&dyld, "DYLD_INSERT_LIBRARIES=%s%s%s%s",
	    cur != NULL ? cur : "", cur != NULL && *cur != '\0' ? ":" : "",
	    MKFB_ROOT, LIBSTDBUF) < 0) {
		free(moved);
		return (-1);
	}
	if (putenv(dyld) != 0) {
		free(dyld);
		free(moved);
		return (-1);
	}
#endif
	return (putenv(moved));
}
