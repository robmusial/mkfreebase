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
 * getfsstat(2) and getmntinfo(3) on Linux, NetBSD and OpenBSD.  The structure
 * and the values are FreeBSD's (sys/sys/mount.h); compat/statfs.c
 * fills them from statvfs(3), with /proc/self/mountinfo on Linux and
 * getvfsstat(2) on NetBSD.  On Linux this header stands in for the GNU
 * C library's <sys/statfs.h> (compat/include/linux/sys/statfs.h),
 * whose struct statfs has the same name and another layout, so the
 * two are never used together.  NetBSD has no struct statfs, but its
 * <sys/mount.h> has the MNT_ flags with its own values: each macro is
 * undefined before FreeBSD's is defined.
 */
#ifndef _MKFB_SYS_STATFS_H_
#define	_MKFB_SYS_STATFS_H_

#include <sys/types.h>
#include <sys/stat.h>
#include <stdint.h>

#if !defined(__GLIBC__) && !defined(__NetBSD__) && !defined(__OpenBSD__)
/*
 * musl defines fsid_t only in its own <sys/statfs.h>, which this file
 * replaces; glibc defines it in <sys/types.h>.  This is musl's type.
 */
typedef struct __fsid_t {
	int	__val[2];
} fsid_t;
#endif

#undef	MFSNAMELEN
#define	MFSNAMELEN	16
#undef	MNAMELEN
#define	MNAMELEN	1024
#undef	STATFS_VERSION
#define	STATFS_VERSION	0x20140518
#undef	MAXFIDSZ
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

#undef	MNT_RDONLY
#define	MNT_RDONLY	0x0000000000000001ULL
#undef	MNT_SYNCHRONOUS
#define	MNT_SYNCHRONOUS	0x0000000000000002ULL
#undef	MNT_NOEXEC
#define	MNT_NOEXEC	0x0000000000000004ULL
#undef	MNT_NOSUID
#define	MNT_NOSUID	0x0000000000000008ULL
#undef	MNT_NFS4ACLS
#define	MNT_NFS4ACLS	0x0000000000000010ULL
#undef	MNT_UNION
#define	MNT_UNION	0x0000000000000020ULL
#undef	MNT_ASYNC
#define	MNT_ASYNC	0x0000000000000040ULL
#undef	MNT_SUIDDIR
#define	MNT_SUIDDIR	0x0000000000100000ULL
#undef	MNT_SOFTDEP
#define	MNT_SOFTDEP	0x0000000000200000ULL
#undef	MNT_NOSYMFOLLOW
#define	MNT_NOSYMFOLLOW	0x0000000000400000ULL
#undef	MNT_GJOURNAL
#define	MNT_GJOURNAL	0x0000000002000000ULL
#undef	MNT_MULTILABEL
#define	MNT_MULTILABEL	0x0000000004000000ULL
#undef	MNT_ACLS
#define	MNT_ACLS	0x0000000008000000ULL
#undef	MNT_NOATIME
#define	MNT_NOATIME	0x0000000010000000ULL
#undef	MNT_NOCLUSTERR
#define	MNT_NOCLUSTERR	0x0000000040000000ULL
#undef	MNT_NOCLUSTERW
#define	MNT_NOCLUSTERW	0x0000000080000000ULL
#undef	MNT_SUJ
#define	MNT_SUJ		0x0000000100000000ULL
#undef	MNT_AUTOMOUNTED
#define	MNT_AUTOMOUNTED	0x0000000200000000ULL
#undef	MNT_UNTRUSTED
#define	MNT_UNTRUSTED	0x0000000800000000ULL
#undef	MNT_NAMEDATTR
#define	MNT_NAMEDATTR	0x0000020000000000ULL
#undef	MNT_EXRDONLY
#define	MNT_EXRDONLY	0x0000000000000080ULL
#undef	MNT_EXPORTED
#define	MNT_EXPORTED	0x0000000000000100ULL
#undef	MNT_DEFEXPORTED
#define	MNT_DEFEXPORTED	0x0000000000000200ULL
#undef	MNT_EXPORTANON
#define	MNT_EXPORTANON	0x0000000000000400ULL
#undef	MNT_EXKERB
#define	MNT_EXKERB	0x0000000000000800ULL
#undef	MNT_EXPUBLIC
#define	MNT_EXPUBLIC	0x0000000020000000ULL
#undef	MNT_EXTLS
#define	MNT_EXTLS	0x0000004000000000ULL
#undef	MNT_EXTLSCERT
#define	MNT_EXTLSCERT	0x0000008000000000ULL
#undef	MNT_EXTLSCERTUSER
#define	MNT_EXTLSCERTUSER 0x0000010000000000ULL
#undef	MNT_LOCAL
#define	MNT_LOCAL	0x0000000000001000ULL
#undef	MNT_QUOTA
#define	MNT_QUOTA	0x0000000000002000ULL
#undef	MNT_ROOTFS
#define	MNT_ROOTFS	0x0000000000004000ULL
#undef	MNT_USER
#define	MNT_USER	0x0000000000008000ULL
#undef	MNT_IGNORE
#define	MNT_IGNORE	0x0000000000800000ULL
#undef	MNT_VERIFIED
#define	MNT_VERIFIED	0x0000000400000000ULL
#undef	MNT_UPDATE
#define	MNT_UPDATE	0x0000000000010000ULL
#undef	MNT_DELEXPORT
#define	MNT_DELEXPORT	0x0000000000020000ULL
#undef	MNT_RELOAD
#define	MNT_RELOAD	0x0000000000040000ULL
#undef	MNT_FORCE
#define	MNT_FORCE	0x0000000000080000ULL
#undef	MNT_SNAPSHOT
#define	MNT_SNAPSHOT	0x0000000001000000ULL
#undef	MNT_NONBUSY
#define	MNT_NONBUSY	0x0000000004000000ULL
#undef	MNT_BYFSID
#define	MNT_BYFSID	0x0000000008000000ULL
#undef	MNT_NOCOVER
#define	MNT_NOCOVER	0x0000001000000000ULL
#undef	MNT_EMPTYDIR
#define	MNT_EMPTYDIR	0x0000002000000000ULL
#undef	MNT_RECURSE
#define	MNT_RECURSE	0x0000100000000000ULL
#undef	MNT_DEFERRED
#define	MNT_DEFERRED	0x0000200000000000ULL

#undef	MNT_VISFLAGMASK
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

#undef	MNT_WAIT
#define	MNT_WAIT	1
#undef	MNT_NOWAIT
#define	MNT_NOWAIT	2
#undef	MNT_LAZY
#define	MNT_LAZY	3
#undef	MNT_SUSPEND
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

#undef	VFCF_STATIC
#define	VFCF_STATIC	0x00010000
#undef	VFCF_NETWORK
#define	VFCF_NETWORK	0x00020000
#undef	VFCF_READONLY
#define	VFCF_READONLY	0x00040000
#undef	VFCF_SYNTHETIC
#define	VFCF_SYNTHETIC	0x00080000
#undef	VFCF_LOOPBACK
#define	VFCF_LOOPBACK	0x00100000
#undef	VFCF_UNICODE
#define	VFCF_UNICODE	0x00200000
#undef	VFCF_JAIL
#define	VFCF_JAIL	0x00400000
#undef	VFCF_DELEGADMIN
#define	VFCF_DELEGADMIN	0x00800000

int	getvfsbyname(const char *, struct xvfsconf *);
int	mkfb_vfsconflist(struct xvfsconf *, size_t *);

int	mkfb_statfs(const char *, struct statfs *);
int	mkfb_fstatfs(int, struct statfs *);
int	mkfb_getfsstat(struct statfs *, long, int);
int	mkfb_getmntinfo(struct statfs **, int);
int	mkfb_fhstat(const struct fhandle *, struct stat *);
int	mkfb_getfh(const char *, fhandle_t *);

#undef	statfs
#define	statfs(path, buf)		mkfb_statfs((path), (buf))
#undef	fstatfs
#define	fstatfs(fd, buf)		mkfb_fstatfs((fd), (buf))
#undef	getfsstat
#define	getfsstat(buf, size, mode)	mkfb_getfsstat((buf), (size), (mode))
#undef	getmntinfo
#define	getmntinfo(bufp, mode)		mkfb_getmntinfo((bufp), (mode))
#undef	fhstat
#define	fhstat(fhp, sb)			mkfb_fhstat((fhp), (sb))
#undef	getfh
#define	getfh(path, fhp)		mkfb_getfh((path), (fhp))

#endif /* !_MKFB_SYS_STATFS_H_ */
