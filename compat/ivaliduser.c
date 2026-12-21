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
 * mkfreebase: __ivaliduser_sa(), the check of a hosts.equiv(5) style
 * file that FreeBSD's libc exports for lpd(8), which reads
 * /etc/hosts.lpd and /etc/hosts.equiv with it.  Neither host's C
 * library exports it.  It follows FreeBSD's lib/libc/net/rcmd.c: lines
 * of a host and an optional user, each matched literally, by "+" for
 * all, by "+@netgroup", or refused by "-" and "-@netgroup"; a host
 * matches when one of its addresses is the remote address.  NIS is not
 * used for netgroups, as in FreeBSD's libc built without YP.
 */

#include <sys/param.h>
#include <sys/socket.h>

#include <netinet/in.h>
#include <ctype.h>
#include <netdb.h>
#include <stdio.h>
#include <string.h>
#include <mkfb_config.h>

#ifndef MKFB_HAVE_INNETGR
/* musl has no netgroups: no host or user is in one, as without NIS. */
#define	innetgr(group, host, user, domain)	0
#endif

int	__ivaliduser_sa(FILE *, const struct sockaddr *, socklen_t,
	    const char *, const char *);

/* Whether the address a is the address b, ports aside. */
static int
same_address(const struct sockaddr *a, const struct sockaddr *b)
{
	const struct sockaddr_in *a4, *b4;
	const struct sockaddr_in6 *a6, *b6;

	if (a->sa_family != b->sa_family)
		return (0);
	switch (a->sa_family) {
	case AF_INET:
		a4 = (const struct sockaddr_in *)(const void *)a;
		b4 = (const struct sockaddr_in *)(const void *)b;
		return (a4->sin_addr.s_addr == b4->sin_addr.s_addr);
	case AF_INET6:
		a6 = (const struct sockaddr_in6 *)(const void *)a;
		b6 = (const struct sockaddr_in6 *)(const void *)b;
		return (memcmp(&a6->sin6_addr, &b6->sin6_addr,
		    sizeof(a6->sin6_addr)) == 0 &&
		    (a6->sin6_scope_id == 0 || b6->sin6_scope_id == 0 ||
		    a6->sin6_scope_id == b6->sin6_scope_id));
	default:
		return (0);
	}
}

/* Whether one of the addresses of host lhost is raddr. */
static int
checkhost(const struct sockaddr *raddr, const char *lhost)
{
	struct addrinfo hints, *res, *r;
	int found;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = raddr->sa_family;
	hints.ai_socktype = SOCK_DGRAM;
	if (getaddrinfo(lhost, "0", &hints, &res) != 0)
		return (0);
	found = 0;
	for (r = res; r != NULL; r = r->ai_next) {
		if (same_address(r->ai_addr, raddr)) {
			found = 1;
			break;
		}
	}
	freeaddrinfo(res);
	return (found);
}

int
__ivaliduser_sa(FILE *hostf, const struct sockaddr *raddr, socklen_t salen,
    const char *luser, const char *ruser)
{
	char buf[MAXHOSTNAMELEN + 128];		/* host and login */
	char hname[MAXHOSTNAMELEN];
	char *user, *p;
	int ch, hostok, userok;

	hostok = userok = 0;
	/* The host's name, for netgroups. */
	if (getnameinfo(raddr, salen, hname, sizeof(hname), NULL, 0,
	    NI_NAMEREQD) != 0)
		hname[0] = '\0';

	while (fgets(buf, sizeof(buf), hostf) != NULL) {
		p = buf;
		/* A line that is too long is skipped. */
		if (strchr(p, '\n') == NULL) {
			while ((ch = getc(hostf)) != '\n' && ch != EOF)
				;
			continue;
		}
		if (*p == '\n' || *p == '#')
			continue;
		while (*p != '\n' && *p != ' ' && *p != '\t' && *p != '\0') {
			*p = tolower((unsigned char)*p);
			p++;
		}
		if (*p == ' ' || *p == '\t') {
			*p++ = '\0';
			while (*p == ' ' || *p == '\t')
				p++;
			user = p;
			while (*p != '\n' && *p != ' ' && *p != '\t' &&
			    *p != '\0')
				p++;
		} else
			user = p;
		*p = '\0';

		switch (buf[0]) {
		case '+':
			if (buf[1] == '\0')
				hostok = 1;
			else if (buf[1] == '@')
				hostok = hname[0] != '\0' &&
				    innetgr(&buf[2], hname, NULL, NULL);
			else
				hostok = checkhost(raddr, &buf[1]);
			break;
		case '-':
			if (buf[1] == '@') {
				if (hname[0] == '\0' ||
				    innetgr(&buf[2], hname, NULL, NULL))
					return (-1);
			} else if (checkhost(raddr, &buf[1]))
				return (-1);
			break;
		default:
			hostok = checkhost(raddr, buf);
			break;
		}
		switch (*user) {
		case '+':
			if (user[1] == '\0')
				userok = 1;
			else if (user[1] == '@')
				userok = innetgr(user + 2, NULL, ruser, NULL);
			else
				userok = strcmp(ruser, user + 1) == 0;
			break;
		case '-':
			if (hostok) {
				if (user[1] == '\0')
					return (-1);
				if (user[1] == '@') {
					if (innetgr(user + 2, NULL, ruser,
					    NULL))
						return (-1);
				} else if (strcmp(ruser, user + 1) == 0)
					return (-1);
			}
			break;
		default:
			if (hostok)
				userok = strcmp(ruser,
				    *user != '\0' ? user : luser) == 0;
			break;
		}
		if (hostok && userok)
			return (0);
	}
	return (-1);
}
