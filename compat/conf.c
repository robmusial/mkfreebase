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
 * ioctl(2) for programs that include <sys/conf.h>: FIODTYPE reports
 * FreeBSD's device type flags (D_DISK, D_TAPE, D_TTY, D_MEM), worked
 * out from the host's device numbers; every other request goes to the
 * host.
 */
#include <sys/types.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#ifdef __linux__
#include <sys/sysmacros.h>
#endif
#ifdef __APPLE__
#include <sys/filio.h>
#endif

#include <errno.h>
#include <stdarg.h>
#include <unistd.h>

#ifdef __APPLE__
/* The host's request, before <sys/conf.h> replaces the name. */
static const unsigned long fiodtype_darwin = FIODTYPE;
#endif

#include <sys/conf.h>

#undef ioctl

static int
devtype(int fd)
{
	struct stat sb;
	int type = 0;

	if (fstat(fd, &sb) == -1)
		return (-1);
	if (S_ISBLK(sb.st_mode))
		return (D_DISK);
	if (!S_ISCHR(sb.st_mode)) {
		errno = ENOTTY;
		return (-1);
	}
	if (isatty(fd))
		return (D_TTY);
#ifdef __linux__
	switch (major(sb.st_rdev)) {
	case 1:		/* mem, kmem, null, zero, random, ... */
		type = D_MEM;
		break;
	case 9:		/* SCSI tape */
	case 37:	/* IDE tape */
		type = D_TAPE;
		break;
	}
#endif
#ifdef __APPLE__
	{
		int native;

		/* macOS: 1 tape, 2 disk, 3 tty (bsd/sys/conf.h). */
		if (ioctl(fd, fiodtype_darwin, &native) == 0) {
			if (native == 1)
				type = D_TAPE;
			else if (native == 2)
				type = D_DISK;
			else if (native == 3)
				type = D_TTY;
		}
		if (type == 0 && major(sb.st_rdev) == 3)
			type = D_MEM;	/* null, zero, mem */
	}
#endif
	return (type);
}

int
mkfb_ioctl(int fd, unsigned long request, ...)
{
	va_list ap;
	void *arg;
	int type;

	va_start(ap, request);
	arg = va_arg(ap, void *);
	va_end(ap);
	if (request != FIODTYPE)
		return (ioctl(fd, request, arg));
	if ((type = devtype(fd)) == -1)
		return (-1);
	*(int *)arg = type;
	return (0);
}
