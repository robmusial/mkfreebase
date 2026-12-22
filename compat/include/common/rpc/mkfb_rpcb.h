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
 * mkfreebase: the part of FreeBSD's transport-independent RPC that
 * inetd(8) uses to register its RPC services with rpcbind(8):
 * getnetconfigent(3), freenetconfigent(3), rpcb_set(3) and
 * rpcb_unset(3) (compat/rpcb.c).  glibc has no RPC library, and macOS
 * and OpenBSD have only the older portmapper interface.  Included by
 * rpc/rpc.h of each host.
 */
#ifndef _MKFB_RPC_RPCB_H_
#define	_MKFB_RPC_RPCB_H_

/*
 * bool_t, rpcprog_t, rpcvers_t and struct netbuf: FreeBSD's own
 * <rpc/types.h>, which build.sh stages for rpcgen.
 */
#include <rpc/types.h>

/* FreeBSD's include/netconfig.h. */
struct netconfig {
	char		*nc_netid;
	unsigned long	nc_semantics;
	unsigned long	nc_flag;
	char		*nc_protofmly;
	char		*nc_proto;
	char		*nc_device;
	unsigned long	nc_nlookups;
	char		**nc_lookups;
	unsigned long	nc_unused[9];
};

#define	NC_TPI_CLTS	1
#define	NC_TPI_COTS	2
#define	NC_TPI_COTS_ORD	3
#define	NC_TPI_RAW	4
#define	NC_NOFLAG	0x00
#define	NC_VISIBLE	0x01
#define	NC_BROADCAST	0x02

#ifndef _PATH_RPCBINDSOCK
#define	_PATH_RPCBINDSOCK	"/var/run/rpcbind.sock"
#endif

#ifdef __cplusplus
extern "C" {
#endif
struct netconfig *getnetconfigent(const char *);
void	freenetconfigent(struct netconfig *);
bool_t	rpcb_set(rpcprog_t, rpcvers_t, const struct netconfig *,
	    const struct netbuf *);
bool_t	rpcb_unset(rpcprog_t, rpcvers_t, const struct netconfig *);
#ifdef __cplusplus
}
#endif

#endif /* !_MKFB_RPC_RPCB_H_ */
