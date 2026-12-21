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
 * rresvport_af(3) where the C library lacks it (musl): a TCP socket
 * of the given family bound to a reserved port, which only the
 * superuser may have.  FreeBSD's kernel picks the port from the low
 * range (600 to 1023); here the ports are tried from *alport, or
 * 1023, down to 512, as rresvport(3) does on other systems.
 */
#include <mkfb_config.h>

#ifndef MKFB_HAVE_RRESVPORT_AF
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <errno.h>
#include <netdb.h>
#include <string.h>
#include <unistd.h>

int
rresvport_af(int *alport, int family)
{
	struct sockaddr_storage ss;
	struct sockaddr_in *sin;
	struct sockaddr_in6 *sin6;
	socklen_t len;
	in_port_t *portp;
	int port, s, serrno;

	memset(&ss, 0, sizeof(ss));
	switch (family) {
	case AF_INET:
		sin = (struct sockaddr_in *)&ss;
		sin->sin_family = AF_INET;
		portp = &sin->sin_port;
		len = sizeof(*sin);
		break;
	case AF_INET6:
		sin6 = (struct sockaddr_in6 *)&ss;
		sin6->sin6_family = AF_INET6;
		portp = &sin6->sin6_port;
		len = sizeof(*sin6);
		break;
	default:
		errno = EAFNOSUPPORT;
		return (-1);
	}
	if ((s = socket(family, SOCK_STREAM, 0)) == -1)
		return (-1);
	port = *alport;
	if (port <= 0 || port > IPPORT_RESERVED - 1)
		port = IPPORT_RESERVED - 1;
	for (; port >= IPPORT_RESERVED / 2; port--) {
		*portp = htons(port);
		if (bind(s, (struct sockaddr *)&ss, len) == 0) {
			*alport = port;
			return (s);
		}
		if (errno != EADDRINUSE)
			break;
	}
	serrno = errno;
	(void)close(s);
	errno = (port < IPPORT_RESERVED / 2) ? EAGAIN : serrno;
	return (-1);
}
#endif
