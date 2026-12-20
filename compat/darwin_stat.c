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
 * mkfreebase: stat(2) of FreeBSD's /dev/stdin, /dev/stdout, /dev/stderr
 * and /dev/fd/0 to 2 on macOS.  On FreeBSD these are character devices
 * of devfs, whatever the descriptor is open on; macOS reports the file
 * the descriptor is open on, so that compress(1), told to write to
 * /dev/stdout redirected to a file, takes it for a regular file and
 * removes its input.  They are reported as /dev/null with the device
 * numbers FreeBSD 15.2 gives them, as on Linux (compat/stat.c).
 */
#ifdef __APPLE__

#include <sys/stat.h>
#include <string.h>

#undef	stat

int	mkfb_stat(const char * __restrict, struct stat * __restrict);

static const char *const devfd[][2] = {
	{ "/dev/stdin", "/dev/fd/0" },
	{ "/dev/stdout", "/dev/fd/1" },
	{ "/dev/stderr", "/dev/fd/2" },
};

int
mkfb_stat(const char * __restrict path, struct stat * __restrict sb)
{
	size_t n;

	for (n = 0; n < sizeof(devfd) / sizeof(devfd[0]); n++) {
		if (strcmp(path, devfd[n][0]) != 0 &&
		    strcmp(path, devfd[n][1]) != 0)
			continue;
		if (stat("/dev/null", sb) != 0)
			return (-1);
		sb->st_rdev = 0x1c + 2 * n;
		return (0);
	}
	return (stat(path, sb));
}

#endif /* __APPLE__ */
