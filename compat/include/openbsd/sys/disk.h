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
 * mkfreebase: FreeBSD's disk ioctl(2) requests, with FreeBSD's
 * numbers, which OpenBSD's drivers refuse as a FreeBSD device without
 * the feature does: the sector size and the size of the medium
 * (programs then fall back on the size of the file), the firmware's
 * geometry (newfs_msdos(8) then takes a default) and DIOCGDELETE
 * (fsck_ffs(8) then does not trim).  OpenBSD's <sys/disk.h> is the
 * kernel's and is not read; its requests are in <sys/dkio.h>.
 */
#ifndef _MKFB_OPENBSD_SYS_DISK_H_
#define	_MKFB_OPENBSD_SYS_DISK_H_

#include <sys/types.h>
#include <sys/ioccom.h>

#define	DIOCGSECTORSIZE	_IOR('d', 128, u_int)
#define	DIOCGMEDIASIZE	_IOR('d', 129, off_t)
#define	DIOCGFWSECTORS	_IOR('d', 130, u_int)
#define	DIOCGFWHEADS	_IOR('d', 131, u_int)
#define	DIOCGFLUSH	_IO('d', 135)
#define	DIOCGDELETE	_IOW('d', 136, off_t[2])
#define	DIOCGSTRIPESIZE	_IOR('d', 139, off_t)
#define	DIOCGSTRIPEOFFSET _IOR('d', 140, off_t)

#endif /* !_MKFB_OPENBSD_SYS_DISK_H_ */
