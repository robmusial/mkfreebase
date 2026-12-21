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
 * mkfreebase: parts of FreeBSD's <sys/mount.h> that macOS lacks.
 * MNT_IGNORE marks file systems that df(1) leaves out; macOS has no
 * such flag, nor soft updates (MNT_SOFTDEP, which fsck_ffs(8) tests
 * before a background check).  FreeBSD's sysctl vfs.conflist, the file system types
 * with their flags, comes from compat/darwin_sysctl.c.
 */
#include_next <sys/mount.h>

#ifndef _MKFB_DARWIN_SYS_MOUNT_H_
#define	_MKFB_DARWIN_SYS_MOUNT_H_

#include <sys/stat.h>

#ifndef MNT_IGNORE
#define	MNT_IGNORE	0
#endif
#ifndef MNT_SOFTDEP
#define	MNT_SOFTDEP	0
#endif

struct vfsops;

struct xvfsconf {
	struct vfsops	*vfc_vfsops;
	char		 vfc_name[MFSNAMELEN];
	int		 vfc_typenum;
	int		 vfc_refcount;
	int		 vfc_flags;
	struct vfsconf	*vfc_next;
};

#ifndef VFCF_NETWORK
#define	VFCF_NETWORK	0x00020000
#endif
#ifndef VFCF_SYNTHETIC
#define	VFCF_SYNTHETIC	0x00080000
#endif
#ifndef VFCF_STATIC
#define	VFCF_STATIC	0x00010000
#endif
#ifndef VFCF_READONLY
#define	VFCF_READONLY	0x00040000
#endif
#ifndef VFCF_LOOPBACK
#define	VFCF_LOOPBACK	0x00100000
#endif
#ifndef VFCF_UNICODE
#define	VFCF_UNICODE	0x00200000
#endif
#ifndef VFCF_JAIL
#define	VFCF_JAIL	0x00400000
#endif
#ifndef VFCF_DELEGADMIN
#define	VFCF_DELEGADMIN	0x00800000
#endif
#ifndef VFCF_SBDRY
#define	VFCF_SBDRY	0x01000000
#endif
#ifndef VFCF_FILEMOUNT
#define	VFCF_FILEMOUNT	0x02000000
#endif

int	fhstat(const fhandle_t *, struct stat *);

/* FreeBSD's nmount(2) (compat/nmount.c). */
struct iovec;
int	nmount(struct iovec *, unsigned int, int);

#endif /* !_MKFB_DARWIN_SYS_MOUNT_H_ */
