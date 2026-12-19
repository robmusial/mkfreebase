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
 * mkfreebase: FreeBSD's second erase character, VERASE2, which macOS
 * lacks.  Index 19 is a spare one in macOS's c_cc[]; the driver does
 * not use it.
 */
#include_next <termios.h>

#ifndef _MKFB_DARWIN_TERMIOS_H_
#define	_MKFB_DARWIN_TERMIOS_H_

#ifndef VERASE2
#define	VERASE2		19
#endif
/* FreeBSD's "no RTS/DTR on open" mode; macOS's driver has none. */
#ifndef CNO_RTSDTR
#define	CNO_RTSDTR	0
#endif
#ifndef CERASE2
#define	CERASE2		('h' & 037)
#endif

#include <mkfb_config.h>
#ifndef MKFB_HAVE_TCSETSID
int	tcsetsid(int, pid_t);
#endif
#ifndef MKFB_HAVE_CFMAKESANE
void	cfmakesane(struct termios *);
#endif

#endif /* !_MKFB_DARWIN_TERMIOS_H_ */
