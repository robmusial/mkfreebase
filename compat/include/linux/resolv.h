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
 * mkfreebase: b64_ntop(3) and b64_pton(3), which FreeBSD's bintrans
 * calls, where the host's <resolv.h> lacks them (musl).  The GNU C
 * library has them.
 */
#include_next <resolv.h>

#ifndef _MKFB_LINUX_RESOLV_H_
#define	_MKFB_LINUX_RESOLV_H_

#include <sys/cdefs.h>
#include <sys/types.h>
#include <mkfb_config.h>

#ifndef MKFB_HAVE_B64_NTOP
__BEGIN_DECLS
int	b64_ntop(unsigned char const *, size_t, char *, size_t);
int	b64_pton(char const *, unsigned char *, size_t);
__END_DECLS
#endif

/*
 * FreeBSD's names for the same functions (OpenSSH), where the C
 * library does not map one name to the other already (the GNU C
 * library defines b64_ntop as __b64_ntop).
 */
#if !defined(b64_ntop) && !defined(__b64_ntop)
#define	__b64_ntop	b64_ntop
#endif
#if !defined(b64_pton) && !defined(__b64_pton)
#define	__b64_pton	b64_pton
#endif

#endif /* !_MKFB_LINUX_RESOLV_H_ */
