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
 * lpathconf(2): pathconf(2) for a symbolic link itself.  On Linux, an
 * O_PATH descriptor opened without following the link; on macOS,
 * which has no O_PATH, the same with O_SYMLINK.
 */
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

#include <mkfb_config.h>

#ifndef MKFB_HAVE_LPATHCONF

long
lpathconf(const char *path, int name)
{
	long rv;
	int fd, serrno;

#if defined(O_PATH)
	fd = open(path, O_PATH | O_NOFOLLOW | O_CLOEXEC);
#elif defined(O_SYMLINK)
	fd = open(path, O_RDONLY | O_SYMLINK | O_CLOEXEC);
#else
	return (pathconf(path, name));
#endif
	if (fd == -1)
		return (-1);
	rv = fpathconf(fd, name);
	serrno = errno;
	(void)close(fd);
	errno = serrno;
	return (rv);
}

#endif /* !MKFB_HAVE_LPATHCONF */
