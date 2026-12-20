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
 * mkfreebase: Linux has no SIGINFO.  FreeBSD's programs print their
 * progress when they receive it.  Linux itself defines SIGINFO as
 * SIGPWR on the architectures that have one (alpha, sparc); do the
 * same.  No terminal driver on Linux sends it, so the programs show
 * their progress after "kill -INFO" only.
 */
#include_next <signal.h>

#ifndef _MKFB_LINUX_SIGNAL_H_
#define	_MKFB_LINUX_SIGNAL_H_

#ifndef SIGINFO
#define	SIGINFO		SIGPWR
#endif

/*
 * Since version 2.34 the GNU C library makes SIGSTKSZ a call of
 * sysconf(3) with _GNU_SOURCE, so it cannot size an array at file
 * scope, as GNU diff3's c-stack.c does.  FreeBSD's is a constant,
 * MINSIGSTKSZ + 32768: 34816 on amd64, which covers the signal frames
 * of Linux on x86_64 and aarch64.
 */
#undef	SIGSTKSZ
#define	SIGSTKSZ	34816

#endif /* !_MKFB_LINUX_SIGNAL_H_ */
