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
 * FreeBSD's cfmakesane(3): set a termios structure to the system's
 * defaults for a terminal, from <sys/ttydefaults.h>.
 */
#include <sys/types.h>

#include <string.h>
#include <termios.h>
#include <unistd.h>
#include <sys/ttydefaults.h>

#include <mkfb_config.h>

#ifndef MKFB_HAVE_CFMAKESANE

void	cfmakesane(struct termios *);

void
cfmakesane(struct termios *t)
{
	int i;

	t->c_cflag = TTYDEF_CFLAG;
	t->c_iflag = TTYDEF_IFLAG;
	t->c_lflag = TTYDEF_LFLAG;
	t->c_oflag = TTYDEF_OFLAG;
	for (i = 0; i < NCCS; i++)
		t->c_cc[i] = _POSIX_VDISABLE;
	t->c_cc[VINTR] = CINTR;
	t->c_cc[VQUIT] = CQUIT;
	t->c_cc[VERASE] = CERASE;
	t->c_cc[VKILL] = CKILL;
	t->c_cc[VEOF] = CEOF;
	t->c_cc[VSTART] = CSTART;
	t->c_cc[VSTOP] = CSTOP;
	t->c_cc[VSUSP] = CSUSP;
#ifdef VREPRINT
	t->c_cc[VREPRINT] = CREPRINT;
#endif
#ifdef VDISCARD
	t->c_cc[VDISCARD] = CDISCARD;
#endif
#ifdef VWERASE
	t->c_cc[VWERASE] = CWERASE;
#endif
#ifdef VLNEXT
	t->c_cc[VLNEXT] = CLNEXT;
#endif
	t->c_cc[VMIN] = CMIN;
	t->c_cc[VTIME] = CTIME;
	(void)cfsetispeed(t, TTYDEF_SPEED);
	(void)cfsetospeed(t, TTYDEF_SPEED);
}

#endif /* !MKFB_HAVE_CFMAKESANE */
