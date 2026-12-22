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
 * mkfreebase: FreeBSD's disk ioctl(2) requests that NetBSD lacks, with
 * numbers that NetBSD's drivers refuse, as a FreeBSD device without
 * the feature does: the firmware's geometry (newfs_msdos(8) then takes
 * a default) and DIOCGDELETE (fsck_ffs(8) then does not trim).  They
 * are FreeBSD's numbers except for DIOCGFWHEADS: FreeBSD's 131 is
 * NetBSD's DIOCMWEDGES, which succeeds on a disk opened for writing
 * and looks for wedges on it; 250 is no request of NetBSD's.  NetBSD
 * has DIOCGSECTORSIZE and DIOCGMEDIASIZE.
 */
#include_next <sys/disk.h>

#ifndef _MKFB_NETBSD_SYS_DISK_H_
#define	_MKFB_NETBSD_SYS_DISK_H_

#include <sys/types.h>
#include <sys/ioctl.h>
#include <sys/dkio.h>

#ifndef DIOCGFWSECTORS
#define	DIOCGFWSECTORS	_IOR('d', 130, u_int)
#endif
#ifndef DIOCGFWHEADS
#define	DIOCGFWHEADS	_IOR('d', 250, u_int)
#endif
#ifndef DIOCGDELETE
#define	DIOCGDELETE	_IOW('d', 136, off_t[2])
#endif

#endif /* !_MKFB_NETBSD_SYS_DISK_H_ */
