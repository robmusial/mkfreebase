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
 * mkfreebase: FreeBSD's SOCK_CLOEXEC and SOCK_NONBLOCK, the flags that
 * socket(2) and socketpair(2) take with the type, which macOS lacks
 * (compat/darwin_socket.c).  The values are FreeBSD's.
 */
#include_next <sys/socket.h>

#ifndef _MKFB_DARWIN_SYS_SOCKET_H_
#define	_MKFB_DARWIN_SYS_SOCKET_H_

#ifndef SOCK_CLOEXEC
#define	SOCK_CLOEXEC	0x10000000
#define	SOCK_NONBLOCK	0x20000000

#ifndef MKFB_SOCKET_REAL
__BEGIN_DECLS
int	mkfb_socket(int, int, int);
int	mkfb_socketpair(int, int, int, int *);
__END_DECLS
#define	socket(d, t, p)		mkfb_socket(d, t, p)
#define	socketpair(d, t, p, v)	mkfb_socketpair(d, t, p, v)
#endif
#endif /* !SOCK_CLOEXEC */

#endif /* !_MKFB_DARWIN_SYS_SOCKET_H_ */
