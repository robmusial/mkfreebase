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
 * FreeBSD's cpuset_getaffinity(2) for a process or a thread, the only
 * use that FreeBSD's portable programs make of it.
 */
#include <sys/types.h>

#include <errno.h>
#include <string.h>
#include <unistd.h>

#include <sys/cpuset.h>

#ifdef __linux__
int
cpuset_getaffinity(cpulevel_t level, cpuwhich_t which, id_t id,
    size_t setsize, cpuset_t *mask)
{
	if (level != CPU_LEVEL_WHICH ||
	    (which != CPU_WHICH_TID && which != CPU_WHICH_PID)) {
		errno = EINVAL;
		return (-1);
	}
	/* sched_getaffinity(2) takes 0, not -1, for the caller. */
	return (sched_getaffinity(id == (id_t)-1 ? 0 : (pid_t)id, setsize,
	    mask));
}
#else
int
cpuset_getaffinity(cpulevel_t level, cpuwhich_t which, id_t id,
    size_t setsize, cpuset_t *mask)
{
	long n, i;

	(void)level;
	(void)which;
	(void)id;
	if (setsize < sizeof(*mask)) {
		errno = ERANGE;
		return (-1);
	}
	memset(mask, 0, setsize);
	n = sysconf(_SC_NPROCESSORS_ONLN);
	if (n < 1)
		n = 1;
	for (i = 0; i < n && i < CPU_SETSIZE; i++)
		CPU_SET(i, mask);
	return (0);
}

int
mkfb_cpu_count(const cpuset_t *mask)
{
	int i, n = 0;

	for (i = 0; i < CPU_SETSIZE; i++)
		if (CPU_ISSET(i, mask))
			n++;
	return (n);
}
#endif
