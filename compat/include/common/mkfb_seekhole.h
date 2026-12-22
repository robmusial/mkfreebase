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
 * mkfreebase: FreeBSD's SEEK_DATA and SEEK_HOLE (stat(1) -h, and
 * libmkfb's copy_file_range(2)) on hosts that have neither: lseek(2)
 * is libmkfb's (compat/seekhole.c), which answers them as FreeBSD does
 * for a file system without holes and passes the rest on.  Included
 * by <unistd.h> in compat/include/netbsd and compat/include/openbsd.
 * The values are FreeBSD's; the hosts' lseek(2) refuses them.
 */
#ifndef _MKFB_SEEKHOLE_H_
#define	_MKFB_SEEKHOLE_H_

#include <sys/cdefs.h>
#include <sys/types.h>

#ifndef SEEK_DATA
#define	SEEK_DATA	3
#endif
#ifndef SEEK_HOLE
#define	SEEK_HOLE	4
#endif

__BEGIN_DECLS
off_t	mkfb_lseek(int, off_t, int);
__END_DECLS

/* Not in compat/seekhole.c, which calls the host's. */
#ifndef MKFB_SEEKHOLE_IMPL
#define	lseek(fd, offset, whence)	mkfb_lseek((fd), (offset), (whence))
#endif

#endif /* !_MKFB_SEEKHOLE_H_ */
