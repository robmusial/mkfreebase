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
 * mkfreebase: NetBSD's <sys/types.h> includes <machine/endian.h> and
 * with it <sys/endian.h>, whose byte order encoders and decoders
 * (be32dec(3) and the rest) FreeBSD has in <sys/endian.h> only.
 * Programs that do not include that header define functions of the
 * same names (mkimg(1), libarchive's cpio reader).  While NetBSD's
 * <sys/types.h> is read, NetBSD's functions are given other names;
 * an explicit #include <sys/endian.h> makes the FreeBSD names refer
 * to them again.  When NetBSD's header was read by name before
 * <sys/types.h> (its guard, _SYS_ENDIAN_H_, is set), the functions
 * have their own names, and nothing is renamed.
 */
#if defined(_MKFB_NETBSD_SYS_TYPES_IN) && defined(_SYS_ENDIAN_H_)

#include_next <sys/endian.h>

#elif defined(_MKFB_NETBSD_SYS_TYPES_IN)

#define	be16enc	__mkfb_netbsd_be16enc
#define	be32enc	__mkfb_netbsd_be32enc
#define	be64enc	__mkfb_netbsd_be64enc
#define	le16enc	__mkfb_netbsd_le16enc
#define	le32enc	__mkfb_netbsd_le32enc
#define	le64enc	__mkfb_netbsd_le64enc
#define	be16dec	__mkfb_netbsd_be16dec
#define	be32dec	__mkfb_netbsd_be32dec
#define	be64dec	__mkfb_netbsd_be64dec
#define	le16dec	__mkfb_netbsd_le16dec
#define	le32dec	__mkfb_netbsd_le32dec
#define	le64dec	__mkfb_netbsd_le64dec
#include_next <sys/endian.h>
#undef	be16enc
#undef	be32enc
#undef	be64enc
#undef	le16enc
#undef	le32enc
#undef	le64enc
#undef	be16dec
#undef	be32dec
#undef	be64dec
#undef	le16dec
#undef	le32dec
#undef	le64dec
#define	_MKFB_NETBSD_ENDIAN_HIDDEN

#else /* !_MKFB_NETBSD_SYS_TYPES_IN */

#include_next <sys/endian.h>
#if defined(_MKFB_NETBSD_ENDIAN_HIDDEN) && !defined(be16enc)
#define	be16enc	__mkfb_netbsd_be16enc
#define	be32enc	__mkfb_netbsd_be32enc
#define	be64enc	__mkfb_netbsd_be64enc
#define	le16enc	__mkfb_netbsd_le16enc
#define	le32enc	__mkfb_netbsd_le32enc
#define	le64enc	__mkfb_netbsd_le64enc
#define	be16dec	__mkfb_netbsd_be16dec
#define	be32dec	__mkfb_netbsd_be32dec
#define	be64dec	__mkfb_netbsd_be64dec
#define	le16dec	__mkfb_netbsd_le16dec
#define	le32dec	__mkfb_netbsd_le32dec
#define	le64dec	__mkfb_netbsd_le64dec
#endif

#endif /* _MKFB_NETBSD_SYS_TYPES_IN */
