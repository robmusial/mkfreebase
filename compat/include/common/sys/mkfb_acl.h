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
 * mkfreebase: FreeBSD's ACL interface (acl(3)) without ACLs.  The
 * pathconf(2) names _PC_ACL_EXTENDED and _PC_ACL_NFS4 fail with EINVAL
 * (compat/include/common/unistd.h), so FreeBSD's programs treat every
 * file system as one without ACLs and never reach these functions;
 * if they do, the functions fail with EOPNOTSUPP.  For Linux and
 * OpenBSD (<sys/acl.h> in each one's directory includes this one);
 * Linux's POSIX.1e draft ACLs (libacl) are not used yet, and OpenBSD
 * has no ACLs.
 */
#ifndef _MKFB_SYS_ACL_H_
#define	_MKFB_SYS_ACL_H_

#include <sys/types.h>

typedef void	*acl_t;
typedef void	*acl_entry_t;
typedef int	acl_type_t;
typedef int	acl_tag_t;
typedef int	acl_perm_t;

#define	ACL_TYPE_ACCESS_OLD	0x00000000
#define	ACL_TYPE_DEFAULT_OLD	0x00000001
#define	ACL_TYPE_ACCESS		0x00000002
#define	ACL_TYPE_DEFAULT	0x00000003
#define	ACL_TYPE_NFS4		0x00000004

#define	ACL_BRAND_UNKNOWN	0
#define	ACL_BRAND_POSIX		1
#define	ACL_BRAND_NFS4		2

int	acl_free(void *);
acl_t	acl_get_fd_np(int, acl_type_t);
acl_t	acl_get_file(const char *, acl_type_t);
acl_t	acl_get_link_np(const char *, acl_type_t);
int	acl_set_fd(int, acl_t);
int	acl_set_fd_np(int, acl_t, acl_type_t);
int	acl_set_file(const char *, acl_type_t, acl_t);
int	acl_set_link_np(const char *, acl_type_t, acl_t);
int	acl_is_trivial_np(const acl_t, int *);
char	*acl_to_text(acl_t, ssize_t *);
char	*acl_to_text_np(acl_t, ssize_t *, int);

/*
 * The names under which FreeBSD's file systems keep ACLs as extended
 * attributes (restore(8) recognizes them in a dump).
 */
#ifndef POSIX1E_ACL_ACCESS_EXTATTR_NAME
#define	POSIX1E_ACL_ACCESS_EXTATTR_NAMESPACE	EXTATTR_NAMESPACE_SYSTEM
#define	POSIX1E_ACL_ACCESS_EXTATTR_NAME		"posix1e.acl_access"
#define	POSIX1E_ACL_DEFAULT_EXTATTR_NAMESPACE	EXTATTR_NAMESPACE_SYSTEM
#define	POSIX1E_ACL_DEFAULT_EXTATTR_NAME	"posix1e.acl_default"
#define	NFS4_ACL_EXTATTR_NAMESPACE		EXTATTR_NAMESPACE_SYSTEM
#define	NFS4_ACL_EXTATTR_NAME			"nfs4.acl"
#endif

#endif /* !_MKFB_SYS_ACL_H_ */
