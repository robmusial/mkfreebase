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
 * mkfreebase: FreeBSD's <paths.h> names FreeBSD's own programs that
 * others run, such as mv(1) running cp(1) and rm(1).  Those are the
 * programs in the install root (MKFB_ROOT), not the host's.  Paths of
 * the host's system (the shell, devices, mail spools) stay the host's.
 */
#include_next <paths.h>

#ifndef _MKFB_PATHS_H_
#define	_MKFB_PATHS_H_

#ifndef MKFB_ROOT
#define	MKFB_ROOT	""
#endif

#undef _PATH_CP
#define	_PATH_CP	MKFB_ROOT "/bin/cp"
#undef _PATH_RM
#define	_PATH_RM	MKFB_ROOT "/bin/rm"
#undef _PATH_WALL
#define	_PATH_WALL	MKFB_ROOT "/usr/bin/wall"
/* mksnap_ffs(8), which dump -L runs; not built (it needs nmount(2)). */
#undef _PATH_MKSNAP_FFS
#define	_PATH_MKSNAP_FFS	MKFB_ROOT "/sbin/mksnap_ffs"
/* FreeBSD's UFS suspension device (growfs(8) on a mounted file system). */
#ifndef _PATH_UFSSUSPEND
#define	_PATH_UFSSUSPEND	"/dev/ufssuspend"
#endif

/*
 * FreeBSD's prefix of the ports, where calendar(1) and fortune(6) look
 * for more data files (getlocalbase(3) reads LOCALBASE first).
 */
/* musl's <paths.h> lacks it. */
#ifndef _PATH_CSHELL
#define	_PATH_CSHELL	"/bin/csh"
#endif
#ifndef _PATH_LOCALBASE
#define	_PATH_LOCALBASE	"/usr/local"
#endif

/* FreeBSD's default tape device, which pax's tar mode names. */
#ifndef _PATH_DEFTAPE
#define	_PATH_DEFTAPE	"/dev/sa0"
#endif

#endif /* !_MKFB_PATHS_H_ */
