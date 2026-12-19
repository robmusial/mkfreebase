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
 * ppoll(2) on macOS, which has no system call for it: the signal mask
 * is set, poll(2) waits, and the mask is put back.  Unlike FreeBSD's
 * ppoll(2) the two steps are not atomic.  A signal that the new mask
 * unblocks and that arrives before poll(2) starts is handled at once,
 * and poll(2) then waits for its full time.  sh(1), the one user so
 * far, checks for a caught signal before it calls ppoll().
 */
#ifdef __APPLE__

#include <sys/types.h>
#include <errno.h>
#include <limits.h>
#include <poll.h>
#include <signal.h>
#include <time.h>

int
ppoll(struct pollfd *fds, nfds_t nfds, const struct timespec *ts,
    const sigset_t *mask)
{
	sigset_t omask;
	long long ms;
	int error, rv;

	if (ts == NULL)
		ms = -1;
	else if (ts->tv_sec < 0 || ts->tv_nsec < 0 ||
	    ts->tv_nsec >= 1000000000L) {
		errno = EINVAL;
		return (-1);
	} else {
		/* Round up, so that a short wait does not become none. */
		ms = (long long)ts->tv_sec * 1000 +
		    (ts->tv_nsec + 999999) / 1000000;
		if (ms > INT_MAX)
			ms = INT_MAX;
	}
	if (mask != NULL && sigprocmask(SIG_SETMASK, mask, &omask) == -1)
		return (-1);
	rv = poll(fds, nfds, (int)ms);
	error = errno;
	if (mask != NULL)
		(void)sigprocmask(SIG_SETMASK, &omask, NULL);
	errno = error;
	return (rv);
}

#endif /* __APPLE__ */
