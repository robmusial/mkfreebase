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
 * mkfreebase: FreeBSD's contrib/diff/config.h, GNU diff's configure
 * result for FreeBSD, says that stdio has the *_unlocked functions.
 * macOS lacks five of them, NetBSD and OpenBSD eight; GNU diff's
 * unlocked-io.h then uses the plain ones.  macOS's <ucontext.h>
 * refuses to be included without _XOPEN_SOURCE, and OpenBSD has none;
 * c-stack.c only includes it.
 */
#include_next <config.h>

#if defined(__NetBSD__) || defined(__OpenBSD__)
#undef	HAVE_DECL_CLEARERR_UNLOCKED
#define	HAVE_DECL_CLEARERR_UNLOCKED 0
#undef	HAVE_DECL_FEOF_UNLOCKED
#define	HAVE_DECL_FEOF_UNLOCKED 0
#undef	HAVE_DECL_FERROR_UNLOCKED
#define	HAVE_DECL_FERROR_UNLOCKED 0
#endif
#if defined(__APPLE__) || defined(__NetBSD__) || defined(__OpenBSD__)
#undef	HAVE_DECL_FFLUSH_UNLOCKED
#define	HAVE_DECL_FFLUSH_UNLOCKED 0
#undef	HAVE_DECL_FPUTC_UNLOCKED
#define	HAVE_DECL_FPUTC_UNLOCKED 0
#undef	HAVE_DECL_FPUTS_UNLOCKED
#define	HAVE_DECL_FPUTS_UNLOCKED 0
#undef	HAVE_DECL_FREAD_UNLOCKED
#define	HAVE_DECL_FREAD_UNLOCKED 0
#undef	HAVE_DECL_FWRITE_UNLOCKED
#define	HAVE_DECL_FWRITE_UNLOCKED 0
#endif
#if defined(__APPLE__) || defined(__OpenBSD__)
#undef	HAVE_UCONTEXT_H
#endif
