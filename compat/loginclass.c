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
 * FreeBSD's login classes of processes (getloginclass(2),
 * setloginclass(2)), setlogin(2), rtprio(2) and cpuset_setaffinity(2)
 * where the host has no counterpart.  The calls fail with ENOSYS, as
 * they would on a FreeBSD kernel without them.
 */
#include <sys/types.h>

#include <errno.h>
#include <stddef.h>
#include <unistd.h>

#include <mkfb_config.h>
#include <sys/cpuset.h>
#include <sys/rtprio.h>

int
getloginclass(char *name, size_t len)
{
	(void)name;
	(void)len;
	errno = ENOSYS;
	return (-1);
}

int
setloginclass(const char *name)
{
	(void)name;
	errno = ENOSYS;
	return (-1);
}

#ifdef __linux__
int
setlogin(const char *name)
{
	(void)name;
	errno = ENOSYS;
	return (-1);
}
#endif

int
rtprio(int function, pid_t pid, struct rtprio *rtp)
{
	(void)function;
	(void)pid;
	(void)rtp;
	errno = ENOSYS;
	return (-1);
}

int
cpuset(cpusetid_t *setid)
{
	(void)setid;
	errno = ENOSYS;
	return (-1);
}

int
cpuset_setaffinity(cpulevel_t level, cpuwhich_t which, id_t id,
    size_t setsize, const cpuset_t *mask)
{
	(void)level;
	(void)which;
	(void)id;
	(void)setsize;
	(void)mask;
	errno = ENOSYS;
	return (-1);
}
