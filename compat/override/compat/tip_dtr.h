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
 * FreeBSD's TIOCSDTR and TIOCCDTR raise and drop a serial line's Data
 * Terminal Ready; Linux does it with TIOCMBIS and TIOCMBIC and the
 * modem bit TIOCM_DTR.  tip(1) and cu(1) call ioctl(2) with three
 * arguments everywhere; for their directories only (mk/mkfb.post.mk)
 * the two requests are given numbers of their own and ioctl() turns
 * them into Linux's.
 */
#ifndef _MKFB_TIP_DTR_H_
#define	_MKFB_TIP_DTR_H_

#include <sys/ioctl.h>
#include <termios.h>

#ifndef TIOCSDTR
#define	TIOCSDTR	0x7fde0001UL
#define	TIOCCDTR	0x7fde0002UL

static inline int
mkfb_tip_ioctl(int fd, unsigned long req, void *arg)
{
	int bits = TIOCM_DTR;

	if (req == TIOCSDTR)
		return (ioctl(fd, TIOCMBIS, &bits));
	if (req == TIOCCDTR)
		return (ioctl(fd, TIOCMBIC, &bits));
	return (ioctl(fd, req, arg));
}

#define	ioctl(fd, req, arg)	mkfb_tip_ioctl((fd), (req), (void *)(arg))
#endif /* !TIOCSDTR */

#endif /* !_MKFB_TIP_DTR_H_ */
