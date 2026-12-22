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
 * mkfreebase: values of FreeBSD's <sys/param.h> that the host's may
 * lack.
 */
#include_next <sys/param.h>

#ifndef _MKFB_SYS_PARAM_H_
#define	_MKFB_SYS_PARAM_H_

/*
 * FreeBSD's <sys/param.h> includes <sys/limits.h> outside the kernel,
 * so the programs find CHAR_MAX and the rest without <limits.h>.
 */
#if defined(__NetBSD__) || defined(__OpenBSD__)
#include <limits.h>
#endif

/* The kernel's fixed-point scale (load averages, ps(1)'s %cpu). */
#ifndef FSHIFT
#define	FSHIFT		11
#endif
#ifndef FSCALE
#define	FSCALE		(1 << FSHIFT)
#endif

#ifndef SPECNAMELEN
#define	SPECNAMELEN	255
#endif

/*
 * FreeBSD versions from which the kernel has a feature (newfs(8)
 * compares getosreldate(3) with the metadata check hash ones).
 */
#ifndef P_OSREL_CK_CYLGRP
#define	P_OSREL_CK_CYLGRP		1200046
#define	P_OSREL_CK_SUPERBLOCK		1300000
#define	P_OSREL_CK_INODE		1300005
#endif

/*
 * Disk blocks of DEV_BSIZE bytes (512 on both hosts), for libufs.
 * macOS's btodb() and dbtob() take the device's block size as a
 * second argument, and its MAXBSIZE is 1 MB; FreeBSD's are used, as
 * the UFS code expects them (libufs asserts its buffer holds
 * MAXBSIZE).
 */
#ifdef __APPLE__
#undef btodb
#undef dbtob
#undef MAXBSIZE
#define	MAXBSIZE	65536
#endif
#ifndef DEV_BSHIFT
#define	DEV_BSHIFT	9
#endif
#ifndef btodb
#define	btodb(bytes)	((daddr_t)((unsigned long long)(bytes) >> DEV_BSHIFT))
#endif
#ifndef dbtob
#define	dbtob(db)	((off_t)(db) << DEV_BSHIFT)
#endif

#endif /* !_MKFB_SYS_PARAM_H_ */
