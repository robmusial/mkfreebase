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
 * mkfreebase: FreeBSD's disk ioctl(2) requests that FreeBSD's
 * cross-build <sys/disk.h> for Linux does not map: DIOCGSECTORSIZE is
 * Linux's BLKSSZGET (fifolog(8)), DIOCGDELETE its BLKDISCARD.
 */
#include_next <sys/disk.h>

#ifndef _MKFB_LINUX_SYS_DISK_H_
#define	_MKFB_LINUX_SYS_DISK_H_

#include <linux/fs.h>

#ifndef DIOCGSECTORSIZE
#define	DIOCGSECTORSIZE	BLKSSZGET
#endif
/*
 * Deleting (trimming) a range of the device, given as two 64-bit
 * numbers, start and length, as for Linux's BLKDISCARD (fsck_ffs(8)).
 */
#ifndef DIOCGDELETE
#define	DIOCGDELETE	BLKDISCARD
#endif
/*
 * The firmware's geometry, which Linux does not give through these
 * requests: FreeBSD's numbers, which fail on Linux, as they fail on a
 * FreeBSD device without one (newfs_msdos then takes a default).
 */
#ifndef DIOCGFWSECTORS
#define	DIOCGFWSECTORS	_IOR('d', 130, u_int)
#endif
#ifndef DIOCGFWHEADS
#define	DIOCGFWHEADS	_IOR('d', 131, u_int)
#endif

#endif /* !_MKFB_LINUX_SYS_DISK_H_ */
