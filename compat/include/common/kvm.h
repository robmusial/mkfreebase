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
 * mkfreebase: FreeBSD's <kvm.h>.  libmkfb gives the part of libkvm that
 * reads processes (kvm_openfiles(3) on the running system,
 * kvm_getprocs(3), kvm_getargv(3), kvm_getenvv(3)), from the host's
 * process information (compat/kvm.c); the hosts have no kernel memory
 * image in FreeBSD's format to read.
 */
#ifndef _MKFB_KVM_H_
#define	_MKFB_KVM_H_

#include <sys/types.h>
#include <stdint.h>

/* FreeBSD's types of kernel addresses (sys/types.h). */
typedef	uint64_t	kvaddr_t;
typedef	uint64_t	kpaddr_t;
typedef	int64_t		kssize_t;
#define	_SIZE_T_DECLARED
#define	_SSIZE_T_DECLARED

#include "../../../upstream/freebsd/lib/libkvm/kvm.h"

#endif /* !_MKFB_KVM_H_ */
