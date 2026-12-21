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
 * execvp(3), execlp(3) and execvpe(3) of FreeBSD's lib/libc/gen/exec.c,
 * unchanged, on musl (compat/include/linux/unistd.h).  FreeBSD's, like
 * the GNU C library's, run a file that execve(2) refuses with ENOEXEC
 * (a script without an interpreter line) with sh; musl's fail, so
 * env, nice, find -exec, xargs and the others could not run one.
 * The sh is FreeBSD's, below the install root: BusyBox's refuses to
 * run under the script's name, which FreeBSD's execvp(3) gives it.
 * <limits.h> defines __GLIBC__ on the GNU C library.
 */
#include <limits.h>

#if defined(__linux__) && !defined(__GLIBC__)
#define	MKFB_EXEC_REAL
#define	execl		mkfb_execl
#define	execle		mkfb_execle
#define	execlp		mkfb_execlp
#define	execv		mkfb_execv
#define	execvp		mkfb_execvp
#define	execvP		mkfb_execvP
#define	execvpe		mkfb_execvpe
#define	__libc_execvpe	mkfb_libc_execvpe
#define	_execve		execve

#include <alloca.h>
#include <paths.h>

#undef	_PATH_BSHELL
#define	_PATH_BSHELL	MKFB_ROOT "/bin/sh"

int	mkfb_execvP(const char *, const char *, char * const *);
int	mkfb_libc_execvpe(const char *, char * const *, char * const *);

#include "exec.c"
#endif
