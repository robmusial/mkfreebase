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
 * mkfreebase: macOS has the POSIX.1e draft interface of FreeBSD's
 * acl(3), with its own extended ACLs, but not FreeBSD's NFSv4 ACL
 * type nor acl_is_trivial_np(3).  The pathconf(2) names for ACLs fail
 * with EINVAL on macOS (compat/include/common/unistd.h), so FreeBSD's
 * programs do not copy macOS's ACLs yet.
 */
#include_next <sys/acl.h>

#ifndef _MKFB_SYS_ACL_H_
#define	_MKFB_SYS_ACL_H_

#ifndef ACL_TYPE_NFS4
#define	ACL_TYPE_NFS4	0x4d4b0004
#endif

int	acl_is_trivial_np(const acl_t, int *);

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
