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
 * mkfreebase: nc(1) names FreeBSD's socket options that Linux does not
 * have.  TCP_NOOPT (-O, no TCP options), TCP_STATS (statistics, not
 * built here) and SO_SETFIB (-V, FreeBSD's routing tables) get values
 * no system uses, so setsockopt(2) with them fails with ENOPROTOOPT,
 * as it would on a FreeBSD kernel without them.  On macOS the same
 * holds for TCP_MD5SIG (-S) and IP_BINDANY, whose setsockopt(2) calls
 * fail.  IP_BINDANY (bind to an address that is not local, -b) is
 * Linux's IP_FREEBIND, and SO_REUSEPORT_LB (balanced reuse of a port,
 * --lb) Linux's SO_REUSEPORT, which balances.  Included before nc's sources by
 * mk/mkfb.post.mk.
 */
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>

#ifndef SO_SETFIB
#define	SO_SETFIB	(-3)
#endif
#if !defined(IP_BINDANY) && defined(IP_FREEBIND)
#define	IP_BINDANY	IP_FREEBIND
#endif
#ifndef IP_BINDANY
#define	IP_BINDANY	(-4)
#endif
#if !defined(SO_REUSEPORT_LB)
#define	SO_REUSEPORT_LB	SO_REUSEPORT
#endif

#ifndef TCP_NOOPT
#define	TCP_NOOPT	(-1)
#endif
#ifndef TCP_STATS
#define	TCP_STATS	(-2)
#endif
#ifndef TCP_MD5SIG
#define	TCP_MD5SIG	(-5)
#endif
