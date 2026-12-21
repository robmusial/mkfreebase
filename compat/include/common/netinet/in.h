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
 * mkfreebase: FreeBSD's IPPORT_MAX, the largest port number, which
 * libfetch checks ports against; the hosts do not define it.
 */
#include_next <netinet/in.h>

#ifndef _MKFB_NETINET_IN_H_
#define	_MKFB_NETINET_IN_H_

/*
 * The RFC 3542 routing header functions, which musl's C library lacks
 * (FreeBSD's lib/libc/net/rthdr.c, built by compat/mkfb_rthdr.c).
 */
#include <sys/cdefs.h>
#include <mkfb_config.h>
#ifndef MKFB_HAVE_INET6_RTH_INIT
__BEGIN_DECLS
socklen_t	inet6_rth_space(int, int);
void	*inet6_rth_init(void *, socklen_t, int, int);
int	inet6_rth_add(void *, const struct in6_addr *);
int	inet6_rth_reverse(const void *, void *);
int	inet6_rth_segments(const void *);
struct in6_addr	*inet6_rth_getaddr(const void *, int);
__END_DECLS
#endif

#ifndef IPPORT_MAX
#define	IPPORT_MAX	65535
#endif

#endif /* !_MKFB_NETINET_IN_H_ */
