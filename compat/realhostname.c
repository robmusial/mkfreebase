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
 * mkfreebase: realhostname(3) and realhostname_sa(3) of FreeBSD's
 * libutil, for fingerd(8) and lpd(8).  FreeBSD's lib/libutil/
 * realhostname.c compares socket addresses by their sa_len, which
 * Linux's do not have; this version takes the length from the address
 * family on every host and otherwise does what FreeBSD's does: the
 * name of an address is used only if that name maps back to the same
 * address, and the local domain is trimmed from it (trimdomain(3),
 * FreeBSD's own lib/libutil/trimdomain.c).
 */

#include <sys/param.h>
#include <sys/socket.h>

#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <stdio.h>
#include <string.h>

#include <libutil.h>

static socklen_t
sa_length(const struct sockaddr *sa)
{

	switch (sa->sa_family) {
	case AF_INET:
		return (sizeof(struct sockaddr_in));
	case AF_INET6:
		return (sizeof(struct sockaddr_in6));
	default:
		return (0);
	}
}

int
realhostname(char *host, size_t hsize, const struct in_addr *ip)
{
	char trimmed[MAXHOSTNAMELEN], lookup[MAXHOSTNAMELEN];
	struct hostent *hp;
	int result;

	result = HOSTNAME_INVALIDADDR;
	hp = gethostbyaddr((const char *)ip, sizeof(*ip), AF_INET);
	if (hp != NULL) {
		strlcpy(trimmed, hp->h_name, sizeof(trimmed));
		trimdomain(trimmed, strlen(trimmed));
		if (strlen(trimmed) <= hsize) {
			strlcpy(lookup, hp->h_name, sizeof(lookup));
			hp = gethostbyname(lookup);
			if (hp == NULL)
				result = HOSTNAME_INVALIDNAME;
			else for (;; hp->h_addr_list++) {
				if (*hp->h_addr_list == NULL) {
					result = HOSTNAME_INCORRECTNAME;
					break;
				}
				if (memcmp(*hp->h_addr_list, ip,
				    sizeof(*ip)) == 0) {
					strncpy(host, trimmed, hsize);
					return (HOSTNAME_FOUND);
				}
			}
		}
	}
	strncpy(host, inet_ntoa(*ip), hsize);
	return (result);
}

/* Whether a, from the resolver, is the address b, ports aside. */
static int
same_address(const struct sockaddr *a, const struct sockaddr *b)
{
	const struct sockaddr_in *a4, *b4;
	const struct sockaddr_in6 *a6, *b6;

	if (a->sa_family != b->sa_family)
		return (0);
	if (a->sa_family == AF_INET) {
		a4 = (const struct sockaddr_in *)(const void *)a;
		b4 = (const struct sockaddr_in *)(const void *)b;
		return (a4->sin_addr.s_addr == b4->sin_addr.s_addr);
	}
	if (a->sa_family == AF_INET6) {
		a6 = (const struct sockaddr_in6 *)(const void *)a;
		b6 = (const struct sockaddr_in6 *)(const void *)b;
		/* The resolver may leave the scope out, as FreeBSD notes. */
		return (memcmp(&a6->sin6_addr, &b6->sin6_addr,
		    sizeof(a6->sin6_addr)) == 0 &&
		    (a6->sin6_scope_id == 0 ||
		    a6->sin6_scope_id == b6->sin6_scope_id));
	}
	return (0);
}

int
realhostname_sa(char *host, size_t hsize, struct sockaddr *addr, int addrlen)
{
	struct addrinfo hints, *res, *ores;
	struct sockaddr_in lsin;
	struct sockaddr_in6 *sin6;
	char buf[NI_MAXHOST];
	int result;

	result = HOSTNAME_INVALIDADDR;

	/* An IPv4 address mapped into IPv6 (RFC 2373) is taken as IPv4. */
	if (addr->sa_family == AF_INET6 &&
	    addrlen == (int)sizeof(struct sockaddr_in6)) {
		sin6 = (struct sockaddr_in6 *)(void *)addr;
		if (IN6_IS_ADDR_V4MAPPED(&sin6->sin6_addr)) {
			memset(&lsin, 0, sizeof(lsin));
			lsin.sin_family = AF_INET;
			lsin.sin_port = sin6->sin6_port;
			memcpy(&lsin.sin_addr, &sin6->sin6_addr.s6_addr[12],
			    sizeof(struct in_addr));
			addr = (struct sockaddr *)&lsin;
			addrlen = sizeof(lsin);
		}
	}

	if (getnameinfo(addr, (socklen_t)addrlen, buf, sizeof(buf), NULL, 0,
	    NI_NAMEREQD) != 0)
		goto numeric;
	memset(&hints, 0, sizeof(hints));
	hints.ai_family = addr->sa_family;
	hints.ai_flags = AI_CANONNAME | AI_PASSIVE;
	hints.ai_socktype = SOCK_STREAM;
	if (getaddrinfo(buf, NULL, &hints, &res) != 0) {
		result = HOSTNAME_INVALIDNAME;
		goto numeric;
	}
	for (ores = res;; res = res->ai_next) {
		if (res == NULL || res->ai_addr == NULL) {
			freeaddrinfo(ores);
			result = HOSTNAME_INCORRECTNAME;
			goto numeric;
		}
		if (sa_length(res->ai_addr) != (socklen_t)addrlen ||
		    !same_address(res->ai_addr, addr))
			continue;
		result = HOSTNAME_FOUND;
		if (ores->ai_canonname == NULL) {
			freeaddrinfo(ores);
			goto numeric;
		}
		strlcpy(buf, ores->ai_canonname, sizeof(buf));
		trimdomain(buf, hsize);
		if (strlen(buf) > hsize && addr->sa_family == AF_INET) {
			freeaddrinfo(ores);
			goto numeric;
		}
		strncpy(host, buf, hsize);
		break;
	}
	freeaddrinfo(ores);
	return (result);

numeric:
	if (getnameinfo(addr, (socklen_t)addrlen, buf, sizeof(buf), NULL, 0,
	    NI_NUMERICHOST) == 0)
		strncpy(host, buf, hsize);
	return (result);
}
