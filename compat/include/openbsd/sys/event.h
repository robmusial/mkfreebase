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
 * mkfreebase: FreeBSD's kqueuex(2) with KQUEUE_CLOEXEC (daemon(8)), as
 * OpenBSD's kqueue1(2) with O_CLOEXEC.  OpenBSD's header needs
 * <sys/types.h> first; FreeBSD's includes what it needs.
 */
#include <sys/types.h>
#include_next <sys/event.h>

#ifndef _MKFB_OPENBSD_SYS_EVENT_H_
#define	_MKFB_OPENBSD_SYS_EVENT_H_

#include <errno.h>
#include <fcntl.h>

#ifndef KQUEUE_CLOEXEC
#define	KQUEUE_CLOEXEC	0x00000001
#endif

static __inline int
kqueuex(unsigned int flags)
{
	if ((flags & ~KQUEUE_CLOEXEC) != 0) {
		errno = EINVAL;
		return (-1);
	}
	return (kqueue1((flags & KQUEUE_CLOEXEC) != 0 ? O_CLOEXEC : 0));
}

#endif /* !_MKFB_OPENBSD_SYS_EVENT_H_ */
