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
 * lseek(2) with FreeBSD's SEEK_DATA and SEEK_HOLE on hosts that have
 * neither (NetBSD, OpenBSD; compat/include/common/mkfb_seekhole.h).
 * The answers are those FreeBSD gives for a file system that does not
 * report holes: the whole file is data, followed by the virtual hole
 * at its end.
 */
#if defined(__NetBSD__) || defined(__OpenBSD__)

#define	MKFB_SEEKHOLE_IMPL

#include <sys/types.h>
#include <sys/stat.h>

#include <errno.h>
#include <unistd.h>

#include <mkfb_seekhole.h>

off_t
mkfb_lseek(int fd, off_t offset, int whence)
{
	struct stat sb;

	if (whence != SEEK_DATA && whence != SEEK_HOLE)
		return (lseek(fd, offset, whence));
	if (fstat(fd, &sb) == -1)
		return (-1);
	if (S_ISFIFO(sb.st_mode) || S_ISSOCK(sb.st_mode)) {
		errno = ESPIPE;
		return (-1);
	}
	if (!S_ISREG(sb.st_mode) || offset < 0) {
		errno = EINVAL;
		return (-1);
	}
	if (offset >= sb.st_size) {
		errno = ENXIO;
		return (-1);
	}
	return (lseek(fd, whence == SEEK_DATA ? offset : sb.st_size,
	    SEEK_SET));
}

#endif /* __NetBSD__ || __OpenBSD__ */
