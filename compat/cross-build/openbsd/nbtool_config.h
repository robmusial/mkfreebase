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
 * mkfreebase: the configuration that FreeBSD's copies of NetBSD's
 * sources (lib/libnetbsd, mtree, makefs) read when HAVE_NBTOOL_CONFIG_H
 * is defined, for an OpenBSD host, as FreeBSD's cross-build headers
 * have it for Linux and macOS (tools/build/cross-build/include/mac).
 * OpenBSD has struct stat's file flags, struct statfs with
 * f_fstypename, and fstatvfs(2); not pwcache_userdb(3), a public
 * birth time or statvfs's f_iosize.
 */
#ifndef _MKFB_NBTOOL_CONFIG_H_
#define	_MKFB_NBTOOL_CONFIG_H_

#define	HAVE_ERR_H 1
#define	HAVE_STRUCT_STAT_ST_FLAGS 1
#define	HAVE_STRUCT_STATFS_F_FSTYPENAME 1
#define	HAVE_NETDB_H 1
#define	HAVE_STRLCPY 1
#define	HAVE_STRUCT_STAT_ST_MTIMENSEC 1
#define	HAVE_FSTATVFS 1

/*
 * OpenBSD's <sys/stat.h>, like FreeBSD's, makes st_mtimespec a macro
 * for st_mtim.  mtree's NODE has a member of that name (contrib/mtree/
 * mtree.h); reading <sys/stat.h> first, as this header is read first,
 * gives the member and its uses the same name.
 */
#include <sys/stat.h>

#endif /* !_MKFB_NBTOOL_CONFIG_H_ */
