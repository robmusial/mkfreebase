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
 * mkfreebase: OpenBSD's <unistd.h> for FreeBSD's cross-build headers
 * (tools/build/cross-build/include/common/unistd.h), which include it
 * next and then declare closefrom(2) as FreeBSD's, returning void.
 * OpenBSD's returns int; its declaration is renamed here, so that the
 * two do not conflict.  A call of the void function still reaches
 * OpenBSD's closefrom, whose return value it ignores.  It also adds
 * FreeBSD's eaccess(2) and lchflags(2), which OpenBSD lacks.
 */
#define	closefrom	__mkfb_openbsd_closefrom
#include_next <unistd.h>
#undef closefrom

#ifndef _MKFB_CB_OPENBSD_UNISTD_H_
#define	_MKFB_CB_OPENBSD_UNISTD_H_

#include <sys/stat.h>

#include <fcntl.h>

/*
 * FreeBSD's eaccess(2), as FreeBSD's cross-build headers give it for
 * macOS (tools/build/cross-build/include/mac/unistd.h).
 */
static __inline int
eaccess(const char *path, int mode)
{
	return (faccessat(AT_FDCWD, path, mode, AT_EACCESS));
}

/* FreeBSD's lchflags(2), as OpenBSD's chflagsat(2) of the link. */
static __inline int
lchflags(const char *path, unsigned long flags)
{
	return (chflagsat(AT_FDCWD, path, (unsigned int)flags,
	    AT_SYMLINK_NOFOLLOW));
}

#endif /* !_MKFB_CB_OPENBSD_UNISTD_H_ */
