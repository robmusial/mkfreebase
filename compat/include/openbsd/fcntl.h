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
 * mkfreebase: FreeBSD's O_VERIFY asks mac_veriexec(4) to check the
 * file.  OpenBSD has no such facility; as on a FreeBSD without
 * veriexec, the flag does nothing.  O_SEARCH and O_DIRECT, below.  And
 * O_RESOLVE_BENEATH (compat/beneath_bsd.c).
 */
#include_next <fcntl.h>

#ifndef _MKFB_OPENBSD_FCNTL_H_
#define	_MKFB_OPENBSD_FCNTL_H_

#ifndef O_VERIFY
#define	O_VERIFY	0
#endif

/*
 * O_SEARCH opens a directory for searching only, without asking for
 * permission to read it; OpenBSD has no such mode, and a directory is
 * opened for reading instead, which needs that permission.  O_DIRECT,
 * which asks to bypass the buffer cache (dd(1)'s direct flags), is a
 * hint that OpenBSD does not have; it does nothing.
 */
#ifndef O_SEARCH
#define	O_SEARCH	O_RDONLY
#endif
#ifndef O_DIRECT
#define	O_DIRECT	0
#endif

#include <mkfb_beneath.h>

#endif /* !_MKFB_OPENBSD_FCNTL_H_ */
