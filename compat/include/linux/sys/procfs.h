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
 * mkfreebase: the C library's <sys/procfs.h> includes <sys/user.h> for
 * its register structures, but compat/include/common/sys/user.h,
 * FreeBSD's struct kinfo_proc, hides that header.  On aarch64 the GNU
 * C library's <signal.h> reaches <sys/procfs.h> through
 * <sys/ucontext.h>, so FreeBSD's <sys/user.h>, which includes
 * <signal.h> itself, would be read while the C library's <signal.h>
 * is only half read.  While <sys/procfs.h> is read, <sys/user.h> is
 * the C library's own.  On x86_64 the GNU C library's <sys/user.h>
 * also defines PAGE_SIZE and other macros, and its <signal.h> does
 * not include <sys/procfs.h>; there the program's own <sys/user.h> is
 * left as it is.
 */
#if !defined(__x86_64__) && !defined(__i386__)
#define	_MKFB_SYS_PROCFS_READING
#endif
#include_next <sys/procfs.h>
#undef	_MKFB_SYS_PROCFS_READING
