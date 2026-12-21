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
 * socket(2) and socketpair(2) with FreeBSD's SOCK_CLOEXEC and
 * SOCK_NONBLOCK in the type, on macOS, which lacks them: the call
 * without the flags, then the flags with fcntl(2).  Unlike FreeBSD's,
 * the descriptors exist for a moment without FD_CLOEXEC.
 */
#ifdef __APPLE__

#define	MKFB_SOCKET_REAL
#include <sys/socket.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

static int
mkfb_sockflags(int s, int type)
{
	int fl;

	if ((type & SOCK_CLOEXEC) && fcntl(s, F_SETFD, FD_CLOEXEC) == -1)
		return (-1);
	if (type & SOCK_NONBLOCK) {
		if ((fl = fcntl(s, F_GETFL)) == -1 ||
		    fcntl(s, F_SETFL, fl | O_NONBLOCK) == -1)
			return (-1);
	}
	return (0);
}

int
mkfb_socket(int domain, int type, int protocol)
{
	int s, serrno;

	s = socket(domain, type & ~(SOCK_CLOEXEC | SOCK_NONBLOCK),
	    protocol);
	if (s == -1)
		return (-1);
	if (mkfb_sockflags(s, type) == -1) {
		serrno = errno;
		(void)close(s);
		errno = serrno;
		return (-1);
	}
	return (s);
}

int
mkfb_socketpair(int domain, int type, int protocol, int *sv)
{
	int serrno;

	if (socketpair(domain, type & ~(SOCK_CLOEXEC | SOCK_NONBLOCK),
	    protocol, sv) == -1)
		return (-1);
	if (mkfb_sockflags(sv[0], type) == -1 ||
	    mkfb_sockflags(sv[1], type) == -1) {
		serrno = errno;
		(void)close(sv[0]);
		(void)close(sv[1]);
		errno = serrno;
		return (-1);
	}
	return (0);
}

#endif /* __APPLE__ */
