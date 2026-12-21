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
 * mkfreebase: getnetconfigent(3), freenetconfigent(3), rpcb_set(3) and
 * rpcb_unset(3), as FreeBSD's libc has them, for inetd(8).
 *
 * getnetconfigent() returns the entries of FreeBSD's default
 * /etc/netconfig for udp, tcp, udp6 and tcp6; macOS has no such file,
 * and the other entries are not used here.
 *
 * rpcb_set() and rpcb_unset() send the RPCBPROC_SET and RPCBPROC_UNSET
 * calls of rpcbind's version 3 protocol (RFC 1833), as FreeBSD's do:
 * first through rpcbind's local socket, then, if that cannot be
 * reached, over UDP to the loopback address.  The call and its reply
 * are encoded here; neither host has a library for it that every
 * system has (glibc dropped its RPC code, and macOS's is the older
 * portmapper interface).
 */

#include <sys/types.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/un.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include <errno.h>
#include <poll.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include <rpc/rpc.h>

#define	RPCBPROG		100000
#define	RPCBVERS		3
#define	RPCBPROC_SET		1
#define	RPCBPROC_UNSET		2
#define	RPCB_PORT		111
#define	RPCB_TIMEOUT		60	/* seconds, FreeBSD's tottimeout */
#define	RPCB_UDP_RETRY		5	/* seconds between UDP sends */
#define	RPCB_BUFSIZE		1024

static char nc_udp[] = "udp", nc_tcp[] = "tcp", nc_udp6[] = "udp6",
    nc_tcp6[] = "tcp6", nc_inet[] = "inet", nc_inet6[] = "inet6",
    nc_none[] = "-";

static const struct netconfig nctab[] = {
	{ nc_udp, NC_TPI_CLTS, NC_VISIBLE, nc_inet, nc_udp, nc_none,
	    0, NULL, { 0 } },
	{ nc_tcp, NC_TPI_COTS_ORD, NC_VISIBLE, nc_inet, nc_tcp, nc_none,
	    0, NULL, { 0 } },
	{ nc_udp6, NC_TPI_CLTS, NC_VISIBLE, nc_inet6, nc_udp, nc_none,
	    0, NULL, { 0 } },
	{ nc_tcp6, NC_TPI_COTS_ORD, NC_VISIBLE, nc_inet6, nc_tcp, nc_none,
	    0, NULL, { 0 } },
};

struct netconfig *
getnetconfigent(const char *netid)
{
	struct netconfig *nc;
	size_t i;

	if (netid == NULL)
		return (NULL);
	for (i = 0; i < sizeof(nctab) / sizeof(nctab[0]); i++) {
		if (strcmp(nctab[i].nc_netid, netid) != 0)
			continue;
		if ((nc = malloc(sizeof(*nc))) == NULL)
			return (NULL);
		*nc = nctab[i];
		return (nc);
	}
	return (NULL);
}

void
freenetconfigent(struct netconfig *nc)
{

	free(nc);
}

struct xdrbuf {
	unsigned char	b[RPCB_BUFSIZE];
	size_t		len;
	int		err;
};

static void
put_u32(struct xdrbuf *x, uint32_t v)
{

	if (x->len + 4 > sizeof(x->b)) {
		x->err = 1;
		return;
	}
	x->b[x->len++] = v >> 24;
	x->b[x->len++] = v >> 16;
	x->b[x->len++] = v >> 8;
	x->b[x->len++] = v;
}

static void
put_str(struct xdrbuf *x, const char *s)
{
	size_t n, pad;

	n = strlen(s);
	pad = (4 - n % 4) % 4;
	put_u32(x, (uint32_t)n);
	if (x->err || x->len + n + pad > sizeof(x->b)) {
		x->err = 1;
		return;
	}
	memcpy(x->b + x->len, s, n);
	memset(x->b + x->len + n, 0, pad);
	x->len += n + pad;
}

static uint32_t
get_u32(const unsigned char *p)
{

	return ((uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 |
	    (uint32_t)p[2] << 8 | p[3]);
}

/*
 * The result of a reply: 1 for TRUE, 0 for FALSE, -1 for a reply that
 * is not an accepted, successful reply to the call with this xid.
 */
static int
reply_result(const unsigned char *p, size_t n, uint32_t xid)
{
	uint32_t vlen;
	size_t off;

	/* xid, REPLY, MSG_ACCEPTED, verifier flavor and length */
	if (n < 20 || get_u32(p) != xid || get_u32(p + 4) != 1 ||
	    get_u32(p + 8) != 0)
		return (-1);
	vlen = get_u32(p + 16);
	if (vlen > 400)
		return (-1);
	off = 20 + ((vlen + 3) & ~3U);
	/* accept_stat SUCCESS, then the bool_t result */
	if (n < off + 8 || get_u32(p + off) != 0)
		return (-1);
	return (get_u32(p + off + 4) != 0);
}

static int
wait_fd(int fd, int ms)
{
	struct pollfd pfd;
	int r;

	pfd.fd = fd;
	pfd.events = POLLIN;
	do {
		r = poll(&pfd, 1, ms);
	} while (r < 0 && errno == EINTR);
	return (r);
}

static ssize_t
read_full(int fd, unsigned char *p, size_t n, time_t deadline)
{
	size_t got;
	ssize_t r;
	time_t now;

	for (got = 0; got < n; got += (size_t)r) {
		now = time(NULL);
		if (now >= deadline ||
		    wait_fd(fd, (int)(deadline - now) * 1000) <= 0)
			return (-1);
		r = read(fd, p + got, n - got);
		if (r < 0 && errno == EINTR) {
			r = 0;
			continue;
		}
		if (r <= 0)
			return (-1);
	}
	return ((ssize_t)got);
}

/* The call through rpcbind's local socket, with record marking. */
static int
call_local(const struct xdrbuf *x, uint32_t xid)
{
	struct sockaddr_un sun;
	unsigned char mark[4], reply[RPCB_BUFSIZE];
	uint32_t rm, len;
	size_t total;
	time_t deadline;
	int fd, res, last;

	if ((fd = socket(AF_UNIX, SOCK_STREAM, 0)) < 0)
		return (-2);
	memset(&sun, 0, sizeof(sun));
	sun.sun_family = AF_UNIX;
	strlcpy(sun.sun_path, _PATH_RPCBINDSOCK, sizeof(sun.sun_path));
	if (connect(fd, (struct sockaddr *)&sun, sizeof(sun)) < 0) {
		close(fd);
		return (-2);
	}
	rm = 0x80000000U | (uint32_t)x->len;
	mark[0] = rm >> 24;
	mark[1] = rm >> 16;
	mark[2] = rm >> 8;
	mark[3] = rm;
	if (write(fd, mark, 4) != 4 ||
	    write(fd, x->b, x->len) != (ssize_t)x->len) {
		close(fd);
		return (-1);
	}
	deadline = time(NULL) + RPCB_TIMEOUT;
	total = 0;
	do {
		if (read_full(fd, mark, 4, deadline) < 0)
			break;
		rm = get_u32(mark);
		last = (rm & 0x80000000U) != 0;
		len = rm & 0x7fffffffU;
		if (len > sizeof(reply) - total ||
		    read_full(fd, reply + total, len, deadline) < 0) {
			total = 0;
			break;
		}
		total += len;
	} while (!last);
	close(fd);
	if (total == 0)
		return (-1);
	res = reply_result(reply, total, xid);
	return (res < 0 ? -1 : res);
}

/* The call over UDP to rpcbind on the loopback address. */
static int
call_udp(const struct xdrbuf *x, uint32_t xid)
{
	struct sockaddr_in sin;
	unsigned char reply[RPCB_BUFSIZE];
	time_t deadline, now;
	ssize_t n;
	int fd, r, res;

	if ((fd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
		return (-1);
	memset(&sin, 0, sizeof(sin));
	sin.sin_family = AF_INET;
	sin.sin_port = htons(RPCB_PORT);
	sin.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	if (connect(fd, (struct sockaddr *)&sin, sizeof(sin)) < 0) {
		close(fd);
		return (-1);
	}
	deadline = time(NULL) + RPCB_TIMEOUT;
	res = -1;
	while ((now = time(NULL)) < deadline) {
		if (send(fd, x->b, x->len, 0) < 0)
			break;
		r = wait_fd(fd, RPCB_UDP_RETRY * 1000);
		if (r < 0)
			break;
		if (r == 0)
			continue;
		if ((n = recv(fd, reply, sizeof(reply), 0)) < 0)
			break;		/* ECONNREFUSED: no rpcbind */
		if ((res = reply_result(reply, (size_t)n, xid)) >= 0)
			break;
	}
	close(fd);
	return (res < 0 ? 0 : res);
}

static bool_t
rpcb_call(uint32_t proc, rpcprog_t prog, rpcvers_t vers, const char *netid,
    const char *uaddr)
{
	struct xdrbuf x;
	struct timeval tv;
	char owner[32];
	uint32_t xid;
	int r;

	gettimeofday(&tv, NULL);
	xid = (uint32_t)getpid() ^ (uint32_t)tv.tv_sec ^ (uint32_t)tv.tv_usec;
	(void)snprintf(owner, sizeof(owner), "%d", (int)geteuid());
	memset(&x, 0, sizeof(x));
	put_u32(&x, xid);
	put_u32(&x, 0);			/* CALL */
	put_u32(&x, 2);			/* RPC version */
	put_u32(&x, RPCBPROG);
	put_u32(&x, RPCBVERS);
	put_u32(&x, proc);
	put_u32(&x, 0);			/* AUTH_NONE credentials */
	put_u32(&x, 0);
	put_u32(&x, 0);			/* AUTH_NONE verifier */
	put_u32(&x, 0);
	put_u32(&x, prog);		/* struct rpcb */
	put_u32(&x, vers);
	put_str(&x, netid);
	put_str(&x, uaddr);
	put_str(&x, owner);
	if (x.err)
		return (FALSE);
	if ((r = call_local(&x, xid)) == -2)
		r = call_udp(&x, xid);
	return (r > 0 ? TRUE : FALSE);
}

/* taddr2uaddr(3) for the inet and inet6 transports. */
static int
uaddr(const struct netbuf *nb, char *buf, size_t size)
{
	const struct sockaddr *sa;
	const struct sockaddr_in *sin;
	const struct sockaddr_in6 *sin6;
	char host[INET6_ADDRSTRLEN];
	unsigned int port;

	sa = nb->buf;
	if (sa == NULL)
		return (-1);
	if (sa->sa_family == AF_INET &&
	    nb->len >= sizeof(struct sockaddr_in)) {
		sin = nb->buf;
		if (inet_ntop(AF_INET, &sin->sin_addr, host,
		    sizeof(host)) == NULL)
			return (-1);
		port = ntohs(sin->sin_port);
	} else if (sa->sa_family == AF_INET6 &&
	    nb->len >= sizeof(struct sockaddr_in6)) {
		sin6 = nb->buf;
		if (inet_ntop(AF_INET6, &sin6->sin6_addr, host,
		    sizeof(host)) == NULL)
			return (-1);
		port = ntohs(sin6->sin6_port);
	} else
		return (-1);
	if (snprintf(buf, size, "%s.%u.%u", host, port >> 8, port & 0xff) >=
	    (int)size)
		return (-1);
	return (0);
}

bool_t
rpcb_set(rpcprog_t prog, rpcvers_t vers, const struct netconfig *nconf,
    const struct netbuf *address)
{
	char ua[INET6_ADDRSTRLEN + 16];

	if (nconf == NULL || address == NULL)
		return (FALSE);
	if (uaddr(address, ua, sizeof(ua)) < 0)
		return (FALSE);
	return (rpcb_call(RPCBPROC_SET, prog, vers, nconf->nc_netid, ua));
}

bool_t
rpcb_unset(rpcprog_t prog, rpcvers_t vers, const struct netconfig *nconf)
{

	return (rpcb_call(RPCBPROC_UNSET, prog, vers,
	    nconf != NULL ? nconf->nc_netid : "", ""));
}
