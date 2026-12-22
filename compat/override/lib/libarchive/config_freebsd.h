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
 * mkfreebase: FreeBSD's configuration of libarchive
 * (lib/libarchive/config_freebsd.h), with what the host does not
 * have taken out or replaced by the host's equivalent:
 *
 * - FreeBSD's ACLs (POSIX.1e and NFSv4 through acl_*_np) and its
 *   extattr(2), on Linux and macOS: no ACLs are read or restored;
 *   extended attributes use the host's xattr(7) interface, as
 *   libarchive's own configure chooses on Linux and macOS.  NetBSD
 *   has FreeBSD's interfaces, and NetBSD's own libarchive uses them.
 * - FreeBSD's expat (bsdxml): the hosts' copies are not part of a
 *   system without another userland, so the xar format, the only one
 *   that needs XML, is left out.
 * - Linux: no file flags (st_flags, chflags); libarchive reads and
 *   restores the ext2 attributes with FS_IOC_GETFLAGS instead, as its
 *   configure chooses on Linux.  FreeBSD's cross-build <sys/stat.h>
 *   defines the BSD flag values (UF_NODUMP and the rest), which would
 *   make the names of libarchive's flag table ("nodump") stand for
 *   them and not for the ext2 attributes; they are taken out.  No
 *   birth time, no st_mtimespec, and statfs(2) from <sys/vfs.h>.
 * - macOS and NetBSD: no futimesat(2).
 * - NetBSD: archive_read_open_filename.c asks a device for its NetBSD
 *   disk label with DIOCGDINFO.  libmkfb's <sys/disklabel.h> is
 *   FreeBSD's, whose structure gives the request a size that NetBSD's
 *   kernel does not know, so the request fails before DISKPART() is
 *   used; NetBSD's definition of DISKPART() is given for the
 *   expression.
 */
#include_next "config_freebsd.h"

#ifndef __NetBSD__
#undef	ARCHIVE_ACL_FREEBSD
#undef	ARCHIVE_ACL_FREEBSD_NFS4
#undef	HAVE_ACL_ADD_FLAG_NP
#undef	HAVE_ACL_ADD_PERM
#undef	HAVE_ACL_CLEAR_FLAGS_NP
#undef	HAVE_ACL_CLEAR_PERMS
#undef	HAVE_ACL_CREATE_ENTRY
#undef	HAVE_ACL_DELETE_DEF_FILE
#undef	HAVE_ACL_ENTRY_T
#undef	HAVE_ACL_FREE
#undef	HAVE_ACL_GET_BRAND_NP
#undef	HAVE_ACL_GET_ENTRY
#undef	HAVE_ACL_GET_ENTRY_TYPE_NP
#undef	HAVE_ACL_GET_FD
#undef	HAVE_ACL_GET_FD_NP
#undef	HAVE_ACL_GET_FILE
#undef	HAVE_ACL_GET_FLAGSET_NP
#undef	HAVE_ACL_GET_FLAG_NP
#undef	HAVE_ACL_GET_LINK_NP
#undef	HAVE_ACL_GET_PERMSET
#undef	HAVE_ACL_GET_PERM_NP
#undef	HAVE_ACL_GET_QUALIFIER
#undef	HAVE_ACL_GET_TAG_TYPE
#undef	HAVE_ACL_INIT
#undef	HAVE_ACL_IS_TRIVIAL_NP
#undef	HAVE_ACL_PERMSET_T
#undef	HAVE_ACL_SET_ENTRY_TYPE_NP
#undef	HAVE_ACL_SET_FD
#undef	HAVE_ACL_SET_FD_NP
#undef	HAVE_ACL_SET_FILE
#undef	HAVE_ACL_SET_LINK_NP
#undef	HAVE_ACL_SET_QUALIFIER
#undef	HAVE_ACL_SET_TAG_TYPE
#undef	HAVE_ACL_T
#undef	HAVE_ACL_TAG_T
#undef	HAVE_DECL_ACL_SYNCHRONIZE
#undef	HAVE_DECL_ACL_TYPE_NFS4
#undef	HAVE_DECL_ACL_USER
#undef	HAVE_SYS_ACL_H
#endif

#undef	HAVE_BSDXML_H
#undef	HAVE_LIBBSDXML

#ifndef __NetBSD__

#undef	ARCHIVE_XATTR_FREEBSD
#undef	HAVE_DECL_EXTATTR_NAMESPACE_USER
#undef	HAVE_EXTATTR_GET_FD
#undef	HAVE_EXTATTR_GET_FILE
#undef	HAVE_EXTATTR_GET_LINK
#undef	HAVE_EXTATTR_LIST_FD
#undef	HAVE_EXTATTR_LIST_FILE
#undef	HAVE_EXTATTR_LIST_LINK
#undef	HAVE_EXTATTR_SET_FD
#undef	HAVE_EXTATTR_SET_LINK
#undef	HAVE_SYS_EXTATTR_H
#define	HAVE_SYS_XATTR_H 1
#define	HAVE_FGETXATTR 1
#define	HAVE_FLISTXATTR 1
#define	HAVE_FSETXATTR 1
#define	HAVE_GETXATTR 1
#define	HAVE_LISTXATTR 1
#endif

#ifdef __linux__
#define	ARCHIVE_XATTR_LINUX 1
#define	HAVE_LGETXATTR 1
#define	HAVE_LLISTXATTR 1
#define	HAVE_LSETXATTR 1
#undef	HAVE_CHFLAGS
#undef	HAVE_FCHFLAGS
#undef	HAVE_LCHFLAGS
#undef	HAVE_STRUCT_STAT_ST_FLAGS
#define	HAVE_LINUX_FS_H 1
#define	HAVE_WORKING_FS_IOC_GETFLAGS 1
#undef	HAVE_STRUCT_STAT_ST_BIRTHTIME
#undef	HAVE_STRUCT_STAT_ST_BIRTHTIMESPEC_TV_NSEC
#undef	HAVE_STRUCT_STAT_ST_MTIMESPEC_TV_NSEC
#undef	HAVE_STRUCT_STATFS_F_IOSIZE
#undef	HAVE_STRUCT_STATFS_F_NAMEMAX
#undef	HAVE_SYS_MOUNT_H
#define	HAVE_SYS_VFS_H 1
#include <sys/stat.h>
#undef	UF_SETTABLE
#undef	UF_NODUMP
#undef	UF_IMMUTABLE
#undef	UF_APPEND
#undef	UF_OPAQUE
#undef	UF_NOUNLINK
#undef	UF_SYSTEM
#undef	UF_SPARSE
#undef	UF_OFFLINE
#undef	UF_REPARSE
#undef	UF_ARCHIVE
#undef	UF_READONLY
#undef	UF_HIDDEN
#undef	SF_SETTABLE
#undef	SF_ARCHIVED
#undef	SF_IMMUTABLE
#undef	SF_APPEND
#undef	SF_NOUNLINK
#undef	SF_SNAPSHOT
#endif

#ifdef __NetBSD__
#undef	HAVE_FUTIMESAT
#ifndef DISKPART
#define	DISKPART(dev)	(minor(dev) % MAXPARTITIONS)
#endif
#endif

/*
 * OpenBSD has no extended attributes, lutimes(2) or futimesat(2);
 * libarchive then uses utimensat(2).  DISKPART() as on NetBSD, above.
 */
#ifdef __OpenBSD__
#undef	HAVE_SYS_XATTR_H
#undef	HAVE_FGETXATTR
#undef	HAVE_FLISTXATTR
#undef	HAVE_FSETXATTR
#undef	HAVE_GETXATTR
#undef	HAVE_LISTXATTR
#undef	HAVE_LUTIMES
#undef	HAVE_FUTIMESAT
#ifndef DISKPART
#define	DISKPART(dev)	(minor(dev) % MAXPARTITIONS)
#endif
#endif

#ifdef __APPLE__
#undef	HAVE_FUTIMESAT
#define	ARCHIVE_XATTR_DARWIN 1
#undef	HAVE_DECL_XATTR_NOFOLLOW
#define	HAVE_DECL_XATTR_NOFOLLOW 1
#endif
