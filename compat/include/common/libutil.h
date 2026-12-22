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
 * mkfreebase: FreeBSD's <libutil.h>.  FreeBSD's cross-build headers
 * declare part of it; the rest of what the programs use is declared
 * here, and the functions are FreeBSD's own (lib/libutil), compiled
 * into libmkfb.
 */
#include <stdint.h>	/* for FreeBSD's cross-build <libutil.h> */
#include_next <libutil.h>

#ifndef _MKFB_LIBUTIL_H_
#define	_MKFB_LIBUTIL_H_

#include <sys/types.h>
#include <stddef.h>
#include <stdint.h>

/*
 * openpty(3), forkpty(3) and login_tty(3), which FreeBSD declares
 * here: the GNU C library in <pty.h> and <utmp.h>, macOS in <util.h>.
 * NetBSD's and OpenBSD's <util.h> declare other functions of FreeBSD's
 * libutil differently (pidfile_read(3)); the three are declared here,
 * as those systems have them in libutil.
 */
#ifdef __linux__
#include <pty.h>
#include <utmp.h>
#elif defined(__APPLE__)
#include <util.h>
#elif defined(__NetBSD__) || defined(__OpenBSD__)
struct termios;
struct winsize;
__BEGIN_DECLS
int	openpty(int *, int *, char *, struct termios *, struct winsize *);
pid_t	forkpty(int *, char *, struct termios *, struct winsize *);
int	login_tty(int);
__END_DECLS
#endif

int	humanize_number(char *, size_t, int64_t, const char *, int, int);
int	flopen(const char *, int, ...);
int	flopenat(int, const char *, int, ...);

struct pidfh;
struct pidfh *pidfile_open(const char *, mode_t, pid_t *);
int	pidfile_write(struct pidfh *);
int	pidfile_close(struct pidfh *);
int	pidfile_remove(struct pidfh *);
int	pidfile_fileno(const struct pidfh *);
int	pidfile_signal(const char *, int, pid_t *);
int	_secure_path(const char *, uid_t, gid_t);
const char *getlocalbase(void);

/* realhostname(3), for fingerd and lpd (compat/realhostname.c). */
struct in_addr;
struct sockaddr;
int	realhostname(char *, size_t, const struct in_addr *);
int	realhostname_sa(char *, size_t, struct sockaddr *, int);
void	trimdomain(char *, size_t);

#ifndef HOSTNAME_FOUND
#define	HOSTNAME_FOUND		0
#define	HOSTNAME_INCORRECTNAME	1
#define	HOSTNAME_INVALIDADDR	2
#define	HOSTNAME_INVALIDNAME	3
#endif

#ifndef HN_DECIMAL
#define	HN_DECIMAL		0x01
#define	HN_NOSPACE		0x02
#define	HN_B			0x04
#define	HN_DIVISOR_1000		0x08
#define	HN_IEC_PREFIXES		0x10
#define	HN_GETSCALE		0x10
#define	HN_AUTOSCALE		0x20
#endif
/* NetBSD's <util.h> has the others, with FreeBSD's values. */
#ifndef HN_IEC_PREFIXES
#define	HN_IEC_PREFIXES		0x10
#endif

#endif /* !_MKFB_LIBUTIL_H_ */
