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
 * mkfreebase: FreeBSD's <netdb.h> declares the netgroup(3) functions,
 * which OpenBSD declares in <netgroup.h>.  innetgr(3) is also declared
 * here: a program's own <netgroup.h> can come first on the search path
 * and hide OpenBSD's (OpenSSH's openbsd-compat has one).
 *
 * FreeBSD has no getrrsetbyname(3); OpenBSD's, and its structures, are
 * read under other names, so that OpenSSH builds its own on ldns, as
 * on FreeBSD.  The function names can already be OpenSSH's macros
 * (ssh_namespace.h), which are kept.
 */
#pragma push_macro("getrrsetbyname")
#pragma push_macro("freerrset")
#undef	getrrsetbyname
#undef	freerrset
#define	getrrsetbyname	__mkfb_openbsd_getrrsetbyname
#define	freerrset	__mkfb_openbsd_freerrset
#define	rrsetinfo	__mkfb_openbsd_rrsetinfo
#define	rdatainfo	__mkfb_openbsd_rdatainfo
#include_next <netdb.h>
#undef	getrrsetbyname
#undef	freerrset
#undef	rrsetinfo
#undef	rdatainfo
#pragma pop_macro("getrrsetbyname")
#pragma pop_macro("freerrset")

#ifndef _MKFB_OPENBSD_NETDB_H_
#define	_MKFB_OPENBSD_NETDB_H_

#include <sys/cdefs.h>
#include <netgroup.h>

__BEGIN_DECLS
int	innetgr(const char *, const char *, const char *, const char *);
__END_DECLS

#endif /* !_MKFB_OPENBSD_NETDB_H_ */
