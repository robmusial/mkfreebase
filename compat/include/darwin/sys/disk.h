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
 * mkfreebase: FreeBSD's disk ioctl(2) requests on macOS, for
 * newfs_msdos(8), mkuzip(8) and fifolog(8).  The sector size is
 * macOS's DKIOCGETBLOCKSIZE, of the same type.  The others have
 * FreeBSD's numbers, which macOS does not know: the requests fail,
 * as they do on a regular file, and the programs take the file's size
 * or their defaults, as for an image file.
 */
#include_next <sys/disk.h>

#ifndef _MKFB_DARWIN_SYS_DISK_H_
#define	_MKFB_DARWIN_SYS_DISK_H_

#include <sys/types.h>
#include <sys/ioccom.h>

#ifndef DIOCGSECTORSIZE
#define	DIOCGSECTORSIZE	DKIOCGETBLOCKSIZE
#endif
#ifndef DIOCGMEDIASIZE
#define	DIOCGMEDIASIZE	_IOR('d', 129, off_t)
#endif
#ifndef DIOCGFWSECTORS
#define	DIOCGFWSECTORS	_IOR('d', 130, u_int)
#endif
/* FreeBSD's number, which macOS refuses; fsck_ffs(8) ignores that. */
#ifndef DIOCGDELETE
#define	DIOCGDELETE	_IOW('d', 136, off_t[2])
#endif
#ifndef DIOCGFWHEADS
#define	DIOCGFWHEADS	_IOR('d', 131, u_int)
#endif

#endif /* !_MKFB_DARWIN_SYS_DISK_H_ */
