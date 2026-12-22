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
 * tcgetattr(3) and tcsetattr(3) on Linux, NetBSD and OpenBSD with
 * FreeBSD's two hardware flow control flags (see the <termios.h> of
 * each in compat/include).
 */
#if defined(__linux__) || defined(__NetBSD__) || defined(__OpenBSD__)

#include <termios.h>

#undef tcgetattr
#undef tcsetattr

int
mkfb_tcgetattr(int fd, struct termios *t)
{

	if (tcgetattr(fd, t) == -1)
		return (-1);
	/*
	 * The bit is this library's and can have reached the kernel
	 * through a call that is not wrapped (openpty(3) in script(1));
	 * it says nothing there.
	 */
	t->c_cflag &= ~(tcflag_t)MKFB_CRTS_IFLOW;
	if (t->c_cflag & CCTS_OFLOW)
		t->c_cflag |= MKFB_CRTS_IFLOW;
	return (0);
}

int
mkfb_tcsetattr(int fd, int action, const struct termios *t)
{
	struct termios lt;

	lt = *t;
	if (lt.c_cflag & (CCTS_OFLOW | MKFB_CRTS_IFLOW))
		lt.c_cflag |= CCTS_OFLOW;
	lt.c_cflag &= ~(tcflag_t)MKFB_CRTS_IFLOW;
	return (tcsetattr(fd, action, &lt));
}

#endif /* __linux__ || __NetBSD__ || __OpenBSD__ */

/* FreeBSD's tcsetsid(3), as lib/libc/gen/termios.c has it. */
#include <mkfb_config.h>
#ifndef MKFB_HAVE_TCSETSID
#include <sys/ioctl.h>
#include <errno.h>
#include <termios.h>
#include <unistd.h>

int
tcsetsid(int fd, pid_t pid)
{

	if (pid != getsid(0)) {
		errno = EINVAL;
		return (-1);
	}
	return (ioctl(fd, TIOCSCTTY, NULL));
}
#endif
