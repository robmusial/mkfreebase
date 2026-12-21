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
 * mkfreebase: dirname(3) and basename(3) of the GNU C library differ
 * from FreeBSD's in places POSIX leaves open: dirname("//") is "//"
 * there and "/" on FreeBSD.  libmkfb has FreeBSD's functions
 * (lib/libc/gen/dirname.c and basename.c) under these names.
 */
#include_next <libgen.h>

#ifndef _MKFB_LINUX_LIBGEN_H_
#define	_MKFB_LINUX_LIBGEN_H_

#include <sys/cdefs.h>

__BEGIN_DECLS
char	*mkfb_basename(char *);
char	*mkfb_dirname(char *);
__END_DECLS

/*
 * C only: C++ code declares its own functions of these names (dtc's
 * dirname(const std::string &)), which the renaming would split from
 * their calls.
 */
#ifndef __cplusplus
#undef	basename
#undef	dirname
#define	basename	mkfb_basename
#define	dirname		mkfb_dirname
#endif

#endif
