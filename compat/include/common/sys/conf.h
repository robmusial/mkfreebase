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
 * mkfreebase: the user-visible part of FreeBSD's <sys/conf.h>: the
 * device types that the FIODTYPE ioctl(2) reports.  The host has no
 * FIODTYPE with FreeBSD's meaning (Linux has none; macOS reports one
 * number, not FreeBSD's flags), so programs that include this header
 * call compat/conf.c for ioctl(2), which answers FIODTYPE itself and
 * passes every other request to the host.
 */
#ifndef _MKFB_SYS_CONF_H_
#define	_MKFB_SYS_CONF_H_

#include <sys/ioctl.h>
#include <sys/filio.h>	/* FreeBSD's cross-build one defines FIODTYPE */

#define	D_TAPE		0x0001
#define	D_DISK		0x0002
#define	D_TTY		0x0004
#define	D_MEM		0x0008
#define	D_TYPEMASK	0xffff

#undef FIODTYPE
#define	FIODTYPE	0x4d4b4654UL	/* not a request of the host's */

int	mkfb_ioctl(int, unsigned long, ...);
#define	ioctl		mkfb_ioctl

#endif /* !_MKFB_SYS_CONF_H_ */
