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
 * rcmd(3) where the C library lacks it (musl), for the remote tape of
 * dump and restore (rdump, rrestore): the rsh protocol of FreeBSD's
 * lib/libc/net/rcmd.c over IPv4 or IPv6, from a reserved port, which
 * only the superuser may have.  The second channel for the remote
 * command's error output (fd2p) is not set up: with fd2p not NULL the
 * call fails with EOPNOTSUPP.  *ahost becomes the host's canonical
 * name, as there.
 */
#include <mkfb_config.h>

#ifndef MKFB_HAVE_RCMD
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <errno.h>
#include <netdb.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static char canonname[NI_MAXHOST];

static int
send_string(int s, const char *str)
{
	size_t len;

	len = strlen(str) + 1;
	return (write(s, str, len) == (ssize_t)len ? 0 : -1);
}

int
rcmd(char **ahost, int rport, const char *locuser, const char *remuser,
    const char *cmd, int *fd2p)
{
	struct addrinfo hints, *res, *ai;
	char serv[16], c;
	int s, lport, error;

	if (fd2p != NULL) {
		errno = EOPNOTSUPP;
		return (-1);
	}
	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_UNSPEC;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_CANONNAME;
	(void)snprintf(serv, sizeof(serv), "%d", ntohs((in_port_t)rport));
	if ((error = getaddrinfo(*ahost, serv, &hints, &res)) != 0) {
		fprintf(stderr, "rcmd: getaddrinfo: %s\n", gai_strerror(error));
		return (-1);
	}
	if (res->ai_canonname != NULL) {
		(void)strncpy(canonname, res->ai_canonname,
		    sizeof(canonname) - 1);
		*ahost = canonname;
	}
	s = -1;
	for (ai = res; ai != NULL; ai = ai->ai_next) {
		lport = IPPORT_RESERVED - 1;
		if ((s = rresvport_af(&lport, ai->ai_family)) == -1)
			continue;
		if (connect(s, ai->ai_addr, ai->ai_addrlen) == 0)
			break;
		(void)close(s);
		s = -1;
	}
	if (s == -1) {
		fprintf(stderr, "%s: %s\n", *ahost, strerror(errno));
		freeaddrinfo(res);
		return (-1);
	}
	freeaddrinfo(res);
	/* No second channel: an empty port number. */
	if (write(s, "", 1) != 1 || send_string(s, locuser) == -1 ||
	    send_string(s, remuser) == -1 || send_string(s, cmd) == -1) {
		fprintf(stderr, "rcmd: write: %s\n", strerror(errno));
		goto bad;
	}
	if (read(s, &c, 1) != 1) {
		fprintf(stderr, "rcmd: %s: %s\n", *ahost, strerror(errno));
		goto bad;
	}
	if (c != 0) {
		while (read(s, &c, 1) == 1) {
			(void)write(STDERR_FILENO, &c, 1);
			if (c == '\n')
				break;
		}
		goto bad;
	}
	return (s);
bad:
	(void)close(s);
	return (-1);
}
#endif
