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
 * mkfreebase: FreeBSD's <termios.h> includes <sys/ttycom.h>, which has
 * the TIOC ioctl(2) names; FreeBSD's cross-build headers map them to
 * Linux's.
 */
#include_next <termios.h>
#include <sys/ttycom.h>

#ifndef _MKFB_LINUX_TERMIOS_H_
#define	_MKFB_LINUX_TERMIOS_H_

#include <sys/cdefs.h>

#include <unistd.h>		/* _POSIX_VDISABLE */
/* CTRL() and the default characters; the GNU C library's <termios.h>
 * includes it, musl's does not. */
#include <sys/ttydefaults.h>

#ifndef __GLIBC__
/* musl's names of the members that FreeBSD and the GNU C library call
 * c_ispeed and c_ospeed. */
#define	c_ispeed	__c_ispeed
#define	c_ospeed	__c_ospeed
#endif

/*
 * Modes that FreeBSD's terminal driver has and Linux's has not.  As
 * flags with no bits, they read as off and setting them changes
 * nothing, so stty(1) lists FreeBSD's modes and accepts them.
 */
#ifndef ALTWERASE
#define	ALTWERASE	0
#endif
#ifndef NOKERNINFO
#define	NOKERNINFO	0
#endif
#ifndef MDMBUF
#define	MDMBUF		0
#endif

/*
 * FreeBSD's tcsetattr(3) flag that leaves the hardware settings alone
 * (fetch(1) and others set it when they turn echo off).  Linux has no
 * such flag; without it the call does the same for those programs.
 */
#ifndef TCSASOFT
#define	TCSASOFT	0
#endif

/*
 * FreeBSD's output mode that expands tabs to spaces (lpd(8) sets it
 * from printcap); Linux's is the tab delay TAB3.
 */
#ifndef OXTABS
#define	OXTABS		TAB3
#endif

/*
 * FreeBSD has two hardware flow control flags, CTS for output and RTS
 * for input, and CRTSCTS is both; Linux has one flag for both
 * directions.  CCTS_OFLOW is Linux's CRTSCTS and CRTS_IFLOW a bit
 * Linux's c_cflag does not use.  tcgetattr(3) and tcsetattr(3)
 * (compat/termios.c) report both when Linux's flag is on, and turn
 * Linux's flag on when either is set: ctsflow and rtsflow alone each
 * give full hardware flow control on Linux.
 */
#define	MKFB_CRTS_IFLOW	0x00004000
#undef	CRTSCTS
#define	CCTS_OFLOW	0x80000000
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
#define	CCAR_OFLOW	0
#endif
#ifndef CNO_RTSDTR
#define	CNO_RTSDTR	0
#endif

/*
 * Control characters that Linux lacks: indices of the C library's
 * c_cc[] that the kernel does not keep, so they read back as
 * _POSIX_VDISABLE (shown as <undef>) and setting them has no effect.
 */
#ifndef VDSUSP
#define	VDSUSP		(NCCS - 1)
#endif
#ifndef VSTATUS
#define	VSTATUS		(NCCS - 2)
#endif
#ifndef VERASE2
#define	VERASE2		(NCCS - 3)
#endif

/* FreeBSD's defaults (sys/sys/ttydefaults.h). */
#ifndef CDSUSP
#define	CDSUSP		('y' & 037)
#endif
#ifndef CSTATUS
#define	CSTATUS		('t' & 037)
#endif
#ifndef CERASE2
#define	CERASE2		('h' & 037)
#endif

/* FreeBSD's line discipline numbers, as Linux's (N_TTY, N_SLIP, N_PPP). */
#ifndef TTYDISC
#define	TTYDISC		0
#endif
#ifndef SLIPDISC
#define	SLIPDISC	1
#endif
#ifndef PPPDISC
#define	PPPDISC		3
#endif

#include <mkfb_config.h>
__BEGIN_DECLS
#ifndef MKFB_HAVE_CFMAKESANE
void	cfmakesane(struct termios *);
#endif
#ifndef MKFB_HAVE_TCSETSID
int	tcsetsid(int, pid_t);
#endif
__END_DECLS

/* Linux has no TIOCEXT; the request fails with ENOTTY. */
#ifndef TIOCEXT
#define	TIOCEXT		0x4d4b5401
#endif

#endif /* !_MKFB_LINUX_TERMIOS_H_ */
