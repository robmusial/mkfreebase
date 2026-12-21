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
 * mkfreebase: FreeBSD's <sys/types.h> brings struct timespec and
 * sigset_t in (through <sys/select.h>); macOS's does not.
 */
#include_next <sys/types.h>
#include <sys/_types/_timespec.h>
#include <sys/_types/_sigset_t.h>

#ifndef _MKFB_DARWIN_LWPID_T_
#define	_MKFB_DARWIN_LWPID_T_
/* FreeBSD's thread ID type, which <sys/user.h> uses. */
typedef	int	lwpid_t;
#endif

#ifndef _MKFB_DARWIN_SYS_TYPES_DECLS_
#define	_MKFB_DARWIN_SYS_TYPES_DECLS_
/*
 * FreeBSD's <sys/types.h> declares ftruncate(), lseek(), mmap() and
 * truncate() for programs that do not include <unistd.h> or
 * <sys/mman.h> (dump(8)); the declarations match macOS's.
 */
__BEGIN_DECLS
int	 ftruncate(int, off_t);
off_t	 lseek(int, off_t, int);
void	*mmap(void *, size_t, int, int, int, off_t);
int	 truncate(const char *, off_t);
__END_DECLS
#endif
