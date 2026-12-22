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
 * mkfreebase: OpenBSD has no <utmpx.h>; it keeps the older utmp(5),
 * wtmp and lastlog files.  This is FreeBSD's header, and libmkfb reads
 * OpenBSD's files through FreeBSD's interface
 * (compat/utmpx_openbsd.c).
 */
#ifndef _MKFB_OPENBSD_UTMPX_H_
#define	_MKFB_OPENBSD_UTMPX_H_

#include <sys/types.h>
#include <sys/time.h>

#include "../../../upstream/freebsd/include/utmpx.h"

/*
 * The file of the active sessions, which programs watch for logins
 * by its time of modification (tcsh's watch); it is OpenBSD's utmp.
 */
#include <utmp.h>
#ifndef _PATH_UTMPX
#define	_PATH_UTMPX	_PATH_UTMP
#endif

#endif /* !_MKFB_OPENBSD_UTMPX_H_ */
