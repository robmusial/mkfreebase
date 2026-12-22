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
 * mkfreebase: FreeBSD's contrib/ldns/ldns/config.h, ldns's configure
 * result for FreeBSD's OpenSSL.  LibreSSL, OpenBSD's, has none of
 * OpenSSL's DANE functions and has EVP_PKEY_get_base_id(3) under its
 * older name, EVP_PKEY_base_id(3), which ldns also knows, and no
 * Ed448: DANE and Ed448 are left out, as ldns's configure leaves them
 * out for such a library.
 */
#include_next <ldns/config.h>

#include <openssl/opensslv.h>

#ifdef LIBRESSL_VERSION_NUMBER
#undef	USE_DANE
#undef	USE_DANE_TA_USAGE
#undef	USE_DANE_VERIFY
#undef	HAVE_EVP_PKEY_GET_BASE_ID
#undef	USE_ED448
#undef	HAVE_DECL_NID_ED448
#define	HAVE_DECL_NID_ED448 0
#endif
