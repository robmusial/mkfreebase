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
 * mkfreebase: FreeBSD's names that NetBSD's <termios.h> lacks, and its
 * tcsetsid(3) and cfmakesane(3), which libmkfb has.  FreeBSD's <termios.h> includes
 * <sys/ttycom.h>, whose <sys/ioccom.h> declares ioctl(2); programs
 * that include only <termios.h> call it.
 */

#include_next <termios.h>

#ifndef _MKFB_NETBSD_TERMIOS_H_
#define	_MKFB_NETBSD_TERMIOS_H_

#include <sys/ioctl.h>
#include <mkfb_config.h>

/*
 * FreeBSD's second erase character, VERASE2, at FreeBSD's index, which
 * is a spare one in NetBSD's c_cc[]; the driver does not use it.
 */
#ifndef VERASE2
#define	VERASE2		7
#endif
#ifndef CERASE2
#define	CERASE2		('h' & 037)
#endif

/* FreeBSD's tab expansion is NetBSD's OXTABS, as it is FreeBSD's. */
#ifndef TABDLY
#define	TABDLY		OXTABS
#endif
#ifndef TAB0
#define	TAB0		0
#endif
#ifndef TAB3
#define	TAB3		OXTABS
#endif

/*
 * Modes that FreeBSD's terminal driver has and NetBSD's has not.  As
 * flags with no bits, they read as off and setting them changes
 * nothing, so stty(1) lists FreeBSD's modes and accepts them.
 * Carrier flow control is NetBSD's MDMBUF.
 */
/*
 * FreeBSD has two hardware flow control flags, CTS for output and RTS
 * for input, and CRTSCTS is both; NetBSD has one flag for both
 * directions, and names it CCTS_OFLOW and CRTS_IFLOW as well, so that
 * stty(1)'s cases for the two collide.  CRTS_IFLOW is a bit NetBSD's
 * c_cflag does not use; tcgetattr(3) and tcsetattr(3)
 * (compat/termios.c) report both when NetBSD's flag is on, and turn
 * NetBSD's flag on when either is set.
 */
#define	MKFB_CRTS_IFLOW	0x00040000
#undef	CCTS_OFLOW
#undef	CRTS_IFLOW
#undef	CRTSCTS
#define	CCTS_OFLOW	0x00010000
#define	CRTS_IFLOW	MKFB_CRTS_IFLOW
#define	CRTSCTS		(CCTS_OFLOW | CRTS_IFLOW)
__BEGIN_DECLS
int	mkfb_tcgetattr(int, struct termios *);
int	mkfb_tcsetattr(int, int, const struct termios *);
__END_DECLS
#define	tcgetattr(fd, t)	mkfb_tcgetattr((fd), (t))
#define	tcsetattr(fd, a, t)	mkfb_tcsetattr((fd), (a), (t))

#ifndef CDTR_IFLOW
#define	CDTR_IFLOW	0
#endif
#ifndef CDSR_OFLOW
#define	CDSR_OFLOW	0
#endif
#ifndef CCAR_OFLOW
#define	CCAR_OFLOW	MDMBUF
#endif
#ifndef CNO_RTSDTR
#define	CNO_RTSDTR	0
#endif
#ifndef IUTF8
#define	IUTF8		0
#endif

__BEGIN_DECLS
#ifndef MKFB_HAVE_TCSETSID
int	tcsetsid(int, pid_t);
#endif
#ifndef MKFB_HAVE_CFMAKESANE
void	cfmakesane(struct termios *);
#endif
__END_DECLS

#endif /* !_MKFB_NETBSD_TERMIOS_H_ */
