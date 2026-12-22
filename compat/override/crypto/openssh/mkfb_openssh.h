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
 * mkfb_openssh.h: the host's differences from the config.h that
 * FreeBSD generated for its own system (crypto/openssh/config.h).
 * The patched config.h includes this header at its end, so that each
 * inclusion of config.h ends with the same adjustments.  Only what the
 * host lacks, and neither libmkfb nor libegacy provides, is turned
 * off here; OpenSSH's own portability layer (openbsd-compat) then
 * provides it, as it does on other systems.
 */

#ifndef __FreeBSD__

/* Kernel and C library facilities that only FreeBSD has. */
#undef	SOCK_HAS_LEN
#undef	HAVE_NET_IF_TUN_H
#undef	SSH_TUN_FREEBSD
#undef	HAVE_SYS_TIMERS_H
#undef	HAVE_FLOATINGPOINT_H
#undef	HAVE_NLIST
#undef	HAVE_AUTH_HOSTOK
#undef	HAVE_AUTH_TIMEOK
#undef	HAVE_TIMINGSAFE_BCMP
#undef	HAVE__GETLONG
#undef	HAVE__GETSHORT

/* FreeBSD builds OpenSSH with PAM; without PAM's headers, without. */
#ifdef MKFB_WITHOUT_PAM
#undef	HAVE_LIBPAM
#undef	USE_PAM
#undef	HAVE_SECURITY_PAM_APPL_H
#undef	HAVE_PAM_GETENVLIST
#undef	HAVE_PAM_PUTENV
#endif

/*
 * OpenSSL's ENGINE interface, which some OpenSSL packages leave out:
 * without its header, or with the header but built without it
 * (OPENSSL_NO_ENGINE, RHEL 10 and its rebuilds).
 */
#if __has_include(<openssl/opensslconf.h>)
#include <openssl/opensslconf.h>
#endif
#if !__has_include(<openssl/engine.h>) || defined(OPENSSL_NO_ENGINE)
#undef	USE_OPENSSL_ENGINE
#endif

#if !__has_include(<rpc/types.h>)
#undef	HAVE_RPC_TYPES_H
#endif

/*
 * LibreSSL (OpenBSD's) has EVP_CIPHER_CTX_get_iv(3) and
 * EVP_CIPHER_CTX_set_iv(3), OpenSSL 3's names for which FreeBSD's
 * configuration chose EVP_CIPHER_CTX_get_updated_iv(3); OpenSSH uses
 * either.
 */
#if __has_include(<openssl/opensslv.h>)
#include <openssl/opensslv.h>
#endif
#ifdef LIBRESSL_VERSION_NUMBER
#undef	HAVE_EVP_CIPHER_CTX_GET_UPDATED_IV
#undef	HAVE_EVP_CIPHER_CTX_IV
#undef	HAVE_EVP_CIPHER_CTX_IV_NOCONST
#define	HAVE_EVP_CIPHER_CTX_GET_IV 1
#define	HAVE_EVP_CIPHER_CTX_SET_IV 1
#endif

/* sshd's pid file, below the install root (MKFB_ROOT, mkfb.post.mk). */
#undef	_PATH_SSH_PIDDIR
#define	_PATH_SSH_PIDDIR MKFB_ROOT "/var/run"

#ifdef __linux__
#undef	HAVE_BINDRESVPORT_SA
#undef	HAVE_MEMSET_S
#undef	HAVE_SETGROUPENT
#undef	HAVE_SETPASSENT
#undef	HAVE_SIGVEC
#undef	HAVE_SYS_ERRLIST
#undef	HAVE_STRUCT_PASSWD_PW_CHANGE
#undef	HAVE_STRUCT_PASSWD_PW_CLASS
#undef	HAVE_STRUCT_PASSWD_PW_EXPIRE
/* Tracing is turned off with prctl(2), not procctl(2). */
#undef	HAVE_PROCCTL
#undef	HAVE_SYS_PROCCTL_H
#define	HAVE_PRCTL 1
#define	HAVE_SYS_PRCTL_H 1
/* The host's tunnel devices. */
#define	SSH_TUN_LINUX 1
#define	SSH_TUN_PREPEND_AF 1
/* Passwords and their expiry are in the host's shadow file. */
#define	HAVE_SHADOW_H 1
#define	HAS_SHADOW_EXPIRE 1
#define	HAVE_PTY_H 1
#define	HAVE_SYS_SYSMACROS_H 1
#undef	LOCKED_PASSWD_PREFIX
#define	LOCKED_PASSWD_PREFIX "!"
/*
 * libmkfb's struct dirent (compat/include/linux/dirent.h) is a macro;
 * it has to be in effect before openbsd-compat/glob.h names the type.
 */
#include <dirent.h>
#endif /* __linux__ */

/*
 * NetBSD still has arc4random_stir(3), which FreeBSD removed; without
 * this, openbsd-compat.h defines a macro of that name before NetBSD's
 * <stdlib.h> declares the function.  NetBSD has no setresuid(2) or
 * setresgid(2); libmkfb has them (compat/setresuid.c), so OpenSSH
 * finds them as configured for FreeBSD.
 */
#ifdef __NetBSD__
#define	HAVE_ARC4RANDOM_STIR 1
#endif

/*
 * OpenBSD has getexecpath(3), for which openbsd-compat.h would define
 * a macro before <unistd.h> declares the function.  Its
 * getrrsetbyname(3) is hidden (compat/include/openbsd/netdb.h), and
 * OpenSSH's own on ldns is used, as on FreeBSD.
 */
#ifdef __OpenBSD__
#define	HAVE_GETEXECPATH 1
#endif

#endif /* !__FreeBSD__ */
