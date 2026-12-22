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
 * mkfreebase: FreeBSD's cpuset_getaffinity(2) on macOS and NetBSD, which
 * have no CPU affinity of FreeBSD's kind: every process may run on every
 * CPU that is online (compat/cpuset.c).
 */
#ifndef _MKFB_SYS_CPUSET_H_
#define	_MKFB_SYS_CPUSET_H_

#include <sys/types.h>
#include <strings.h>

#define	CPU_SETSIZE	256
#define	_MKFB_CPU_BITS	(sizeof(unsigned long) * 8)

typedef struct {
	unsigned long	__bits[CPU_SETSIZE / (sizeof(unsigned long) * 8)];
} cpuset_t;
typedef int		cpulevel_t;
typedef int		cpuwhich_t;
typedef int		cpusetid_t;

#define	CPU_ZERO(p)	bzero((p), sizeof(*(p)))
#define	CPU_SET(n, p)	((p)->__bits[(n) / _MKFB_CPU_BITS] |=		\
			    1UL << ((n) % _MKFB_CPU_BITS))
#define	CPU_CLR(n, p)	((p)->__bits[(n) / _MKFB_CPU_BITS] &=		\
			    ~(1UL << ((n) % _MKFB_CPU_BITS)))
#define	CPU_ISSET(n, p)	(((p)->__bits[(n) / _MKFB_CPU_BITS] &		\
			    (1UL << ((n) % _MKFB_CPU_BITS))) != 0)
#define	CPU_COUNT(p)	mkfb_cpu_count(p)

#define	CPU_LEVEL_ROOT		1
#define	CPU_LEVEL_CPUSET	2
#define	CPU_LEVEL_WHICH		3

#define	CPU_WHICH_TID		1
#define	CPU_WHICH_PID		2

#define	CPU_WHICH_CPUSET	3

int	cpuset(cpusetid_t *);
int	cpuset_getaffinity(cpulevel_t, cpuwhich_t, id_t, size_t, cpuset_t *);
int	cpuset_setaffinity(cpulevel_t, cpuwhich_t, id_t, size_t,
	    const cpuset_t *);
int	mkfb_cpu_count(const cpuset_t *);

#endif /* !_MKFB_SYS_CPUSET_H_ */
