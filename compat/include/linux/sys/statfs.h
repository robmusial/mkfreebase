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
 * mkfreebase: FreeBSD's struct statfs, statfs(2), fstatfs(2),
 * getfsstat(2) and getmntinfo(3) on Linux.  The structure and the
 * values are FreeBSD's (sys/sys/mount.h); compat/statfs.c fills them
 * from statvfs(3) and /proc/self/mountinfo.  This header stands in
 * for the GNU C library's <sys/statfs.h>, whose struct statfs has the
 * same name and another layout, so the two are never used together.
 */
#ifndef _MKFB_SYS_STATFS_H_
#define	_MKFB_SYS_STATFS_H_

#include <sys/types.h>
#include <sys/stat.h>
#include <stdint.h>

#ifndef __GLIBC__
/*
 * musl defines fsid_t only in its own <sys/statfs.h>, which this file
 * replaces; glibc defines it in <sys/types.h>.  This is musl's type.
 */
typedef struct __fsid_t {
	int	__val[2];
} fsid_t;
#endif

#define	MFSNAMELEN	16
#define	MNAMELEN	1024
#define	STATFS_VERSION	0x20140518
#define	MAXFIDSZ	16

struct statfs {
	uint32_t f_version;
	uint32_t f_type;
	uint64_t f_flags;
	uint64_t f_bsize;
	uint64_t f_iosize;
	uint64_t f_blocks;
	uint64_t f_bfree;
	int64_t	 f_bavail;
	uint64_t f_files;
	int64_t	 f_ffree;
	uint64_t f_syncwrites;
	uint64_t f_asyncwrites;
	uint64_t f_syncreads;
	uint64_t f_asyncreads;
	uint32_t f_nvnodelistsize;
	uint32_t f_spare0;
	uint64_t f_spare[9];
	uint32_t f_namemax;
	uid_t	 f_owner;
	fsid_t	 f_fsid;
	char	 f_charspare[80];
	char	 f_fstypename[MFSNAMELEN];
	char	 f_mntfromname[MNAMELEN];
	char	 f_mntonname[MNAMELEN];
};

struct fid {
	u_short	fid_len;
	u_short	fid_data0;
	char	fid_data[MAXFIDSZ];
};

struct fhandle {
	fsid_t		fh_fsid;
	struct fid	fh_fid;
};
typedef struct fhandle	fhandle_t;

/* The GNU C library's <sys/mount.h> has MNT_FORCE with another value. */
#undef MNT_FORCE

#define	MNT_RDONLY	0x0000000000000001ULL
#define	MNT_SYNCHRONOUS	0x0000000000000002ULL
#define	MNT_NOEXEC	0x0000000000000004ULL
#define	MNT_NOSUID	0x0000000000000008ULL
#define	MNT_NFS4ACLS	0x0000000000000010ULL
#define	MNT_UNION	0x0000000000000020ULL
#define	MNT_ASYNC	0x0000000000000040ULL
#define	MNT_SUIDDIR	0x0000000000100000ULL
#define	MNT_SOFTDEP	0x0000000000200000ULL
#define	MNT_NOSYMFOLLOW	0x0000000000400000ULL
#define	MNT_GJOURNAL	0x0000000002000000ULL
#define	MNT_MULTILABEL	0x0000000004000000ULL
#define	MNT_ACLS	0x0000000008000000ULL
#define	MNT_NOATIME	0x0000000010000000ULL
#define	MNT_NOCLUSTERR	0x0000000040000000ULL
#define	MNT_NOCLUSTERW	0x0000000080000000ULL
#define	MNT_SUJ		0x0000000100000000ULL
#define	MNT_AUTOMOUNTED	0x0000000200000000ULL
#define	MNT_UNTRUSTED	0x0000000800000000ULL
#define	MNT_NAMEDATTR	0x0000020000000000ULL
#define	MNT_EXRDONLY	0x0000000000000080ULL
#define	MNT_EXPORTED	0x0000000000000100ULL
#define	MNT_DEFEXPORTED	0x0000000000000200ULL
#define	MNT_EXPORTANON	0x0000000000000400ULL
#define	MNT_EXKERB	0x0000000000000800ULL
#define	MNT_EXPUBLIC	0x0000000020000000ULL
#define	MNT_EXTLS	0x0000004000000000ULL
#define	MNT_EXTLSCERT	0x0000008000000000ULL
#define	MNT_EXTLSCERTUSER 0x0000010000000000ULL
#define	MNT_LOCAL	0x0000000000001000ULL
#define	MNT_QUOTA	0x0000000000002000ULL
#define	MNT_ROOTFS	0x0000000000004000ULL
#define	MNT_USER	0x0000000000008000ULL
#define	MNT_IGNORE	0x0000000000800000ULL
#define	MNT_VERIFIED	0x0000000400000000ULL
#define	MNT_UPDATE	0x0000000000010000ULL
#define	MNT_DELEXPORT	0x0000000000020000ULL
#define	MNT_RELOAD	0x0000000000040000ULL
#define	MNT_FORCE	0x0000000000080000ULL
#define	MNT_SNAPSHOT	0x0000000001000000ULL
#define	MNT_NONBUSY	0x0000000004000000ULL
#define	MNT_BYFSID	0x0000000008000000ULL
#define	MNT_NOCOVER	0x0000001000000000ULL
#define	MNT_EMPTYDIR	0x0000002000000000ULL
#define	MNT_RECURSE	0x0000100000000000ULL
#define	MNT_DEFERRED	0x0000200000000000ULL

#define	MNT_VISFLAGMASK	(MNT_RDONLY	| MNT_SYNCHRONOUS | MNT_NOEXEC	| \
			MNT_NOSUID	| MNT_UNION	| MNT_SUJ	| \
			MNT_ASYNC	| MNT_EXRDONLY	| MNT_EXPORTED	| \
			MNT_DEFEXPORTED	| MNT_EXPORTANON| MNT_EXKERB	| \
			MNT_LOCAL	| MNT_USER	| MNT_QUOTA	| \
			MNT_ROOTFS	| MNT_NOATIME	| MNT_NOCLUSTERR| \
			MNT_NOCLUSTERW	| MNT_SUIDDIR	| MNT_SOFTDEP	| \
			MNT_IGNORE	| MNT_EXPUBLIC	| MNT_NOSYMFOLLOW | \
			MNT_GJOURNAL	| MNT_MULTILABEL | MNT_ACLS	| \
			MNT_NFS4ACLS	| MNT_AUTOMOUNTED | MNT_VERIFIED | \
			MNT_UNTRUSTED	| MNT_NAMEDATTR)

#define	MNT_WAIT	1
#define	MNT_NOWAIT	2
#define	MNT_LAZY	3
#define	MNT_SUSPEND	4

struct vfsops;
struct vfsconf;

struct xvfsconf {
	struct vfsops	*vfc_vfsops;
	char		 vfc_name[MFSNAMELEN];
	int		 vfc_typenum;
	int		 vfc_refcount;
	int		 vfc_flags;
	struct vfsconf	*vfc_next;
};

#define	VFCF_STATIC	0x00010000
#define	VFCF_NETWORK	0x00020000
#define	VFCF_READONLY	0x00040000
#define	VFCF_SYNTHETIC	0x00080000
#define	VFCF_LOOPBACK	0x00100000
#define	VFCF_UNICODE	0x00200000
#define	VFCF_JAIL	0x00400000
#define	VFCF_DELEGADMIN	0x00800000

int	getvfsbyname(const char *, struct xvfsconf *);
int	mkfb_vfsconflist(struct xvfsconf *, size_t *);

int	mkfb_statfs(const char *, struct statfs *);
int	mkfb_fstatfs(int, struct statfs *);
int	mkfb_getfsstat(struct statfs *, long, int);
int	mkfb_getmntinfo(struct statfs **, int);
int	mkfb_fhstat(const struct fhandle *, struct stat *);
int	mkfb_getfh(const char *, fhandle_t *);

#define	statfs(path, buf)		mkfb_statfs((path), (buf))
#define	fstatfs(fd, buf)		mkfb_fstatfs((fd), (buf))
#define	getfsstat(buf, size, mode)	mkfb_getfsstat((buf), (size), (mode))
#define	getmntinfo(bufp, mode)		mkfb_getmntinfo((bufp), (mode))
#define	fhstat(fhp, sb)			mkfb_fhstat((fhp), (sb))
#define	getfh(path, fhp)		mkfb_getfh((path), (fhp))

#endif /* !_MKFB_SYS_STATFS_H_ */
