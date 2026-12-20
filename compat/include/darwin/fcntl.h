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
 * mkfreebase: macOS has no O_DIRECT (its counterpart is the F_NOCACHE
 * request of fcntl(2)).  As a flag with no bits, dd(1)'s iflag=direct
 * and oflag=direct read and write through the cache; the data are the
 * same.  O_PATH is O_SEARCH (below).
 */
#include_next <fcntl.h>

#ifndef _MKFB_DARWIN_FCNTL_H_
#define	_MKFB_DARWIN_FCNTL_H_

/*
 * FreeBSD's O_VERIFY asks mac_veriexec(4) to check the file.  The host
 * has no veriexec, which on FreeBSD makes the flag a no-op.
 */
#ifndef O_VERIFY
#define	O_VERIFY	0
#endif
#ifndef O_DIRECT
#define	O_DIRECT	0
#endif

/*
 * FreeBSD's O_PATH opens a file only to name it in the *at(2) calls.
 * macOS has no O_PATH; O_SEARCH, which it has, opens a directory for
 * the same use, with search permission.
 */
#ifndef O_PATH
#define	O_PATH		O_SEARCH
#endif

/*
 * With O_NOFOLLOW, FreeBSD fails on a symbolic link with EMLINK and
 * macOS with ELOOP (compat/darwin_open.c).  Function-like, so that
 * struct members named open are left alone; not in C++.
 */
#ifndef __cplusplus
int	mkfb_open(const char *, int, ...);
int	mkfb_openat(int, const char *, int, ...);
#undef	open
#define	open(...)	mkfb_open(__VA_ARGS__)
#define	openat(...)	mkfb_openat(__VA_ARGS__)
#endif

#endif /* !_MKFB_DARWIN_FCNTL_H_ */
