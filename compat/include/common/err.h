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
 * mkfreebase: the err(3) family with FreeBSD's messages and output
 * on every host (compat/err.c).  The names are function-like macros,
 * so that variables and members named err are left alone.
 */
#include_next <err.h>

#if !defined(_MKFB_ERR_H_) && !defined(MKFB_ERR_REAL)
#define	_MKFB_ERR_H_

#include <sys/cdefs.h>

#include <stdarg.h>

__BEGIN_DECLS
void	mkfb_err_set_file(void *);
void	mkfb_err_set_exit(void (*)(int));
void	mkfb_err(int, const char *, ...) __attribute__((__noreturn__,
	    __format__(__printf__, 2, 3)));
void	mkfb_verr(int, const char *, va_list) __attribute__((__noreturn__,
	    __format__(__printf__, 2, 0)));
void	mkfb_errc(int, int, const char *, ...) __attribute__((__noreturn__,
	    __format__(__printf__, 3, 4)));
void	mkfb_verrc(int, int, const char *, va_list)
	    __attribute__((__noreturn__, __format__(__printf__, 3, 0)));
void	mkfb_errx(int, const char *, ...) __attribute__((__noreturn__,
	    __format__(__printf__, 2, 3)));
void	mkfb_verrx(int, const char *, va_list) __attribute__((__noreturn__,
	    __format__(__printf__, 2, 0)));
void	mkfb_warn(const char *, ...) __attribute__((__format__(__printf__,
	    1, 2)));
void	mkfb_vwarn(const char *, va_list)
	    __attribute__((__format__(__printf__, 1, 0)));
void	mkfb_warnc(int, const char *, ...)
	    __attribute__((__format__(__printf__, 2, 3)));
void	mkfb_vwarnc(int, const char *, va_list)
	    __attribute__((__format__(__printf__, 2, 0)));
void	mkfb_warnx(const char *, ...) __attribute__((__format__(__printf__,
	    1, 2)));
void	mkfb_vwarnx(const char *, va_list)
	    __attribute__((__format__(__printf__, 1, 0)));
__END_DECLS

#define	err_set_file(fp)	mkfb_err_set_file(fp)
#define	err_set_exit(ef)	mkfb_err_set_exit(ef)
#define	err(...)		mkfb_err(__VA_ARGS__)
#define	verr(...)		mkfb_verr(__VA_ARGS__)
/*
 * Not in C++: libc++ constructs std::errc values as errc(n), which a
 * macro of that name would rewrite.  C++ code gets the host's errc.
 */
#ifndef __cplusplus
#define	errc(...)		mkfb_errc(__VA_ARGS__)
#define	verrc(...)		mkfb_verrc(__VA_ARGS__)
#endif
#define	errx(...)		mkfb_errx(__VA_ARGS__)
#define	verrx(...)		mkfb_verrx(__VA_ARGS__)
#define	warn(...)		mkfb_warn(__VA_ARGS__)
#define	vwarn(...)		mkfb_vwarn(__VA_ARGS__)
#define	warnc(...)		mkfb_warnc(__VA_ARGS__)
#define	vwarnc(...)		mkfb_vwarnc(__VA_ARGS__)
#define	warnx(...)		mkfb_warnx(__VA_ARGS__)
#define	vwarnx(...)		mkfb_vwarnx(__VA_ARGS__)

#endif
