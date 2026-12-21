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
 * stdout's buffering on musl.  FreeBSD's stdio, like the GNU C
 * library's, buffers stdout fully from the start when it is not a
 * terminal.  musl decides at the first write, and until then writes
 * at a newline: a program's first line goes out inside printf(3), and
 * a write error is lost to a program that checks fflush(3) alone, as
 * FreeBSD's do (pwd, uniq and cmp to a closed pipe).  The buffering
 * is set before main() instead.  A program that stdbuf(1) runs keeps
 * what libstdbuf has set (_STDBUF_O).  <stdio.h> refers to
 * mkfb_stdout_fbf, so that every program links this file.
 */
#include <limits.h>

#if defined(__linux__) && !defined(__GLIBC__)
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

const int mkfb_stdout_fbf = 1;

static void __attribute__((__constructor__))
mkfb_stdout_init(void)
{
	int serrno;

	serrno = errno;
	if (getenv("_STDBUF_O") == NULL && !isatty(STDOUT_FILENO))
		(void)setvbuf(stdout, NULL, _IOFBF, 0);
	errno = serrno;
}
#endif
