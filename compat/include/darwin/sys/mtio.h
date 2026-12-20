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
 * mkfreebase: the magnetic tape requests of FreeBSD's <sys/mtio.h>
 * that dd(1) and pax(1) use (sys/sys/mtio.h).  macOS has no tape driver; the
 * requests are made only on a device that FIODTYPE reports as a tape,
 * which never happens there.
 */
#ifndef _MKFB_SYS_MTIO_H_
#define	_MKFB_SYS_MTIO_H_

#include <sys/types.h>
#include <sys/ioccom.h>
#include <sys/ioctl.h>		/* FreeBSD's <sys/ioccom.h> declares ioctl(2) */
#include <stdint.h>

struct mtop {
	short	mt_op;
	int32_t	mt_count;
};

#define	MTWEOF		0
#define	MTFSF		1
#define	MTBSF		2
#define	MTFSR		3
#define	MTBSR		4

#define	MTIOCTOP	_IOW('m', 1, struct mtop)

/*
 * FreeBSD's tape status, which pax(1) asks for to tell a tape from
 * another character device: the request fails on every device here.
 */
struct mtget {
	short	mt_type;
	short	mt_dsreg;
	short	mt_erreg;
	short	mt_resid;
	int32_t	mt_blksiz;
	int32_t	mt_density;
	uint32_t mt_comp;
	int32_t	mt_blksiz0;
	int32_t	mt_blksiz1;
	int32_t	mt_blksiz2;
	int32_t	mt_blksiz3;
	int32_t	mt_density0;
	int32_t	mt_density1;
	int32_t	mt_density2;
	int32_t	mt_density3;
	uint32_t mt_comp0;
	uint32_t mt_comp1;
	uint32_t mt_comp2;
	uint32_t mt_comp3;
	int32_t	mt_fileno;
	int32_t	mt_blkno;
};

#define	MTIOCGET	_IOR('m', 2, struct mtget)

#endif /* !_MKFB_SYS_MTIO_H_ */
