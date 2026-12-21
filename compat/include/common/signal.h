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
 * mkfreebase: FreeBSD's sig2str(3), str2sig(3), sys_signame and
 * sys_nsig.  FreeBSD's sys_signame holds the names in upper case
 * without "SIG"; macOS's holds them in lower case and the GNU C
 * library has none, so both systems use the table in
 * compat/signal.c.
 */
#include_next <signal.h>

#ifndef _MKFB_SIGNAL_H_
#define	_MKFB_SIGNAL_H_

#include <sys/cdefs.h>

#include <mkfb_config.h>

/*
 * FreeBSD's 4.2BSD signal mask functions, which musl's C library
 * lacks (compat/sigsetmask.c).
 */
#ifndef MKFB_HAVE_SIGSETMASK
#ifndef sigmask
#define	sigmask(m)	(1 << ((m) - 1))
#endif
__BEGIN_DECLS
int	sigblock(int);
int	siggetmask(void);
int	sigsetmask(int);
__END_DECLS
#endif

#ifndef MKFB_HAVE_SIG2STR
#define	SIG2STR_MAX	32
int	sig2str(int, char *);
int	str2sig(const char * __restrict, int * __restrict);
#endif

#undef sys_signame
#undef sys_nsig
#define	sys_signame	mkfb_sys_signame
#define	sys_nsig	mkfb_sys_nsig
extern const char *mkfb_sys_signame[];
extern const int mkfb_sys_nsig;

/*
 * signal(3) as FreeBSD's kernel allows it: SIG_DFL for SIGKILL and
 * SIGSTOP, which is their action already, succeeds; Linux and macOS
 * fail with EINVAL.  time(1) sets SIG_DFL for the signal that killed
 * its child before it raises the signal itself.
 */
__BEGIN_DECLS
void	(*mkfb_signal(int, void (*)(int)))(int);
__END_DECLS
#define	signal(s, h)	mkfb_signal((s), (h))

#endif /* !_MKFB_SIGNAL_H_ */
