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
 * mkfreebase: FreeBSD's EDOOFUS ("Programming error"), which
 * pidfile(3) reports, and EINTEGRITY ("Integrity check failed"),
 * which libufs reports; NetBSD has neither.  They have the numbers
 * Linux gets for them (compat/include/linux/errno.h).  FreeBSD's
 * <sys/errno.h> also declares errno outside the kernel (top(1)
 * includes only it); NetBSD's <errno.h> does.
 */
#include_next <sys/errno.h>

#ifndef _MKFB_NETBSD_SYS_ERRNO_H_
#define	_MKFB_NETBSD_SYS_ERRNO_H_

#ifndef EDOOFUS
#define	EDOOFUS		1088	/* FreeBSD's 88 */
#endif
#ifndef EINTEGRITY
#define	EINTEGRITY	1097	/* FreeBSD's 97 */
#endif

#include <errno.h>

#endif /* !_MKFB_NETBSD_SYS_ERRNO_H_ */
