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
 * mkfreebase: FreeBSD's C library builds its sources with
 * lib/libc/include/namespace.h, which renames public functions to
 * FreeBSD's internal names (_open, _close and others).  libmkfb builds
 * some of those sources (fts.c) against the host's C library, so the
 * internal names here go back to the public ones.
 */
#ifndef _MKFB_NAMESPACE_H_
#define	_MKFB_NAMESPACE_H_

#define	_close		close
#define	_fstat		fstat
#define	_fstatfs	fstatfs
#define	_open		open
#define	_openat		openat
#define	_read		read
#define	_write		write

/*
 * lib/libc/gen/gen-private.h describes FreeBSD's DIR, which the host's
 * is not.  Its guard keeps it out; dirfd(3) is the public way to the
 * descriptor.
 */
#define	_GEN_PRIVATE_H_
#define	_dirfd(dirp)	dirfd(dirp)

#endif /* !_MKFB_NAMESPACE_H_ */
