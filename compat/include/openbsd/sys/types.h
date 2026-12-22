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
 * mkfreebase: FreeBSD's lwpid_t, the type of a thread's number, which
 * OpenBSD lacks.  OpenBSD's <sys/types.h> includes <sys/endian.h>,
 * FreeBSD's does not: programs that define FreeBSD's byte order
 * functions themselves (mkimg's endian.h) include only <sys/types.h>.
 * compat/include/openbsd/sys/endian.h adds those functions only when
 * it is included by name.
 */
#define	_MKFB_OPENBSD_SYS_TYPES_IN
#include_next <sys/types.h>
#undef	_MKFB_OPENBSD_SYS_TYPES_IN

#ifndef _MKFB_OPENBSD_SYS_TYPES_H_
#define	_MKFB_OPENBSD_SYS_TYPES_H_

#ifndef _LWPID_T_DECLARED
typedef	__int32_t	lwpid_t;
#define	_LWPID_T_DECLARED
#endif

#endif /* !_MKFB_OPENBSD_SYS_TYPES_H_ */
