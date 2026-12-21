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
 * The 4.2BSD signal mask functions sigblock(), siggetmask() and
 * sigsetmask() where the C library lacks them (musl), on top of
 * sigprocmask(2).  As on FreeBSD, the mask holds signals 1 to 32.
 */
#include <signal.h>
#include <mkfb_config.h>

#ifndef MKFB_HAVE_SIGSETMASK
static void
mask_to_set(int mask, sigset_t *set)
{
	int sig;

	sigemptyset(set);
	for (sig = 1; sig <= 32; sig++)
		if (mask & sigmask(sig))
			sigaddset(set, sig);
}

static int
set_to_mask(const sigset_t *set)
{
	int mask, sig;

	mask = 0;
	for (sig = 1; sig <= 32; sig++)
		if (sigismember(set, sig) == 1)
			mask |= sigmask(sig);
	return (mask);
}

static int
change_mask(int how, int mask)
{
	sigset_t set, oset;

	mask_to_set(mask, &set);
	sigemptyset(&oset);
	(void)sigprocmask(how, &set, &oset);
	return (set_to_mask(&oset));
}

int
sigblock(int mask)
{

	return (change_mask(SIG_BLOCK, mask));
}

int
sigsetmask(int mask)
{

	return (change_mask(SIG_SETMASK, mask));
}

int
siggetmask(void)
{

	return (change_mask(SIG_BLOCK, 0));
}
#endif
