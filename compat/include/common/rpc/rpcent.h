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
 * mkfreebase: FreeBSD's <rpc/rpcent.h>, the RPC program number
 * database (getrpcent(3) and the others).  The GNU C library declares
 * the same functions in <rpc/netdb.h>, macOS in <netdb.h>, NetBSD in
 * its <rpc/rpcent.h>, OpenBSD in <rpc/rpc.h>.
 */
#ifndef _MKFB_RPC_RPCENT_H_
#define	_MKFB_RPC_RPCENT_H_

#include <mkfb_config.h>

#if !defined(MKFB_HAVE_GETRPCBYNAME)
/* musl's C library has no RPC database (compat/rpcent.c). */
#include <sys/cdefs.h>
struct rpcent {
	char	*r_name;
	char	**r_aliases;
	int	r_number;
};
__BEGIN_DECLS
struct rpcent	*getrpcbyname(const char *);
struct rpcent	*getrpcbynumber(int);
struct rpcent	*getrpcent(void);
void	setrpcent(int);
void	endrpcent(void);
__END_DECLS
#elif defined(__linux__)
#include <rpc/netdb.h>
#elif defined(__NetBSD__)
#include_next <rpc/rpcent.h>
#elif defined(__OpenBSD__)
#include <rpc/rpc.h>
#else
#include <netdb.h>
#endif

#endif /* !_MKFB_RPC_RPCENT_H_ */
