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
 * mkfreebase: FreeBSD's <sys/mount.h> on OpenBSD: OpenBSD's, with its
 * struct statfs, struct fid, struct fhandle and their functions
 * renamed out of the way, then FreeBSD's
 * (compat/include/common/sys/mkfb_statfs.h, compat/statfs.c).
 * OpenBSD's structures have FreeBSD's names and other layouts.  Only
 * compat/openbsd_native.c, which defines MKFB_NATIVE, sees OpenBSD's
 * names.
 */
#ifdef MKFB_NATIVE
#include_next <sys/mount.h>
#else

#ifndef _MKFB_OPENBSD_SYS_MOUNT_H_
#define	_MKFB_OPENBSD_SYS_MOUNT_H_

#include <sys/types.h>

#define	statfs		__mkfb_openbsd_statfs
#define	fstatfs		__mkfb_openbsd_fstatfs
#define	fhstatfs	__mkfb_openbsd_fhstatfs
#define	getfsstat	__mkfb_openbsd_getfsstat
#define	getmntinfo	__mkfb_openbsd_getmntinfo
#define	fid		__mkfb_openbsd_fid
#define	fhandle		__mkfb_openbsd_fhandle
#define	fhandle_t	__mkfb_openbsd_fhandle_t
#define	fhstat		__mkfb_openbsd_fhstat
#define	getfh		__mkfb_openbsd_getfh
#define	fhopen		__mkfb_openbsd_fhopen
#include_next <sys/mount.h>
#undef	statfs
#undef	fstatfs
#undef	fhstatfs
#undef	getfsstat
#undef	getmntinfo
#undef	fid
#undef	fhandle
#undef	fhandle_t
#undef	fhstat
#undef	getfh
#undef	fhopen

#include <sys/mkfb_statfs.h>

/* FreeBSD's nmount(2) (compat/nmount.c). */
struct iovec;
int	nmount(struct iovec *, unsigned int, int);

#endif /* !_MKFB_OPENBSD_SYS_MOUNT_H_ */
#endif /* MKFB_NATIVE */
