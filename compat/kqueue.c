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
 * kqueue(2) and kevent(2) where the host lacks them (see
 * compat/include/linux/sys/event.h).  kqueue(2) gives a descriptor
 * that can be closed, and kevent(2) fails with ENOSYS.  Programs that
 * have another way when kevent(2) fails, as tail -f has (it polls once
 * a second, as for files on NFS), then take it; FreeBSD's programs
 * that treat a failing kqueue(2) as fatal would otherwise stop.
 */
#include <errno.h>
#include <time.h>

#ifdef __linux__
#include <sys/epoll.h>
#include <sys/event.h>

int
kqueue(void)
{

	return (epoll_create1(EPOLL_CLOEXEC));
}

int
kevent(int kq, const struct kevent *changelist, int nchanges,
    struct kevent *eventlist, int nevents, const struct timespec *timeout)
{
	(void)kq;
	(void)changelist;
	(void)nchanges;
	(void)eventlist;
	(void)nevents;
	(void)timeout;
	errno = ENOSYS;
	return (-1);
}
#endif
