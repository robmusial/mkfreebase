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
 * The err(3) family with FreeBSD's messages (compat/strerror.c) and
 * output, as lib/libc/gen/err.c writes it: "program: message: error".
 * FreeBSD's own err.c cannot be compiled here unchanged (it reads the
 * kernel's extended errors), and the GNU C library's err(3) uses the
 * host's messages.  compat/include/common/err.h gives these functions
 * the public names.
 */
#define	MKFB_ERR_REAL
#include <errno.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

const char	*getprogname(void);
char	*mkfb_strerror(int);

void	mkfb_err_set_file(void *);
void	mkfb_err_set_exit(void (*)(int));
void	mkfb_err(int, const char *, ...);
void	mkfb_verr(int, const char *, va_list);
void	mkfb_errc(int, int, const char *, ...);
void	mkfb_verrc(int, int, const char *, va_list);
void	mkfb_errx(int, const char *, ...);
void	mkfb_verrx(int, const char *, va_list);
void	mkfb_warn(const char *, ...);
void	mkfb_vwarn(const char *, va_list);
void	mkfb_warnc(int, const char *, ...);
void	mkfb_vwarnc(int, const char *, va_list);
void	mkfb_warnx(const char *, ...);
void	mkfb_vwarnx(const char *, va_list);

static FILE *err_file;
static void (*err_exit)(int);

void
mkfb_err_set_file(void *fp)
{

	err_file = fp != NULL ? fp : stderr;
}

void
mkfb_err_set_exit(void (*ef)(int))
{

	err_exit = ef;
}

static void
verrno(int code, const char *fmt, va_list ap)
{

	if (err_file == NULL)
		mkfb_err_set_file(NULL);
	fprintf(err_file, "%s: ", getprogname());
	if (fmt != NULL) {
		vfprintf(err_file, fmt, ap);
		fprintf(err_file, ": ");
	}
	fprintf(err_file, "%s\n", mkfb_strerror(code));
}

static void
doexit(int eval)
{

	if (err_exit)
		err_exit(eval);
	exit(eval);
}

void
mkfb_verrc(int eval, int code, const char *fmt, va_list ap)
{

	verrno(code, fmt, ap);
	doexit(eval);
}

void
mkfb_verr(int eval, const char *fmt, va_list ap)
{

	mkfb_verrc(eval, errno, fmt, ap);
}

void
mkfb_err(int eval, const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	mkfb_verrc(eval, errno, fmt, ap);
	va_end(ap);
}

void
mkfb_errc(int eval, int code, const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	mkfb_verrc(eval, code, fmt, ap);
	va_end(ap);
}

void
mkfb_verrx(int eval, const char *fmt, va_list ap)
{

	if (err_file == NULL)
		mkfb_err_set_file(NULL);
	fprintf(err_file, "%s: ", getprogname());
	if (fmt != NULL)
		vfprintf(err_file, fmt, ap);
	fprintf(err_file, "\n");
	doexit(eval);
}

void
mkfb_errx(int eval, const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	mkfb_verrx(eval, fmt, ap);
	va_end(ap);
}

void
mkfb_vwarnc(int code, const char *fmt, va_list ap)
{
	int serrno;

	serrno = errno;
	verrno(code, fmt, ap);
	errno = serrno;
}

void
mkfb_vwarn(const char *fmt, va_list ap)
{

	mkfb_vwarnc(errno, fmt, ap);
}

void
mkfb_warn(const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	mkfb_vwarnc(errno, fmt, ap);
	va_end(ap);
}

void
mkfb_warnc(int code, const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	mkfb_vwarnc(code, fmt, ap);
	va_end(ap);
}

void
mkfb_vwarnx(const char *fmt, va_list ap)
{
	int serrno;

	serrno = errno;
	if (err_file == NULL)
		mkfb_err_set_file(NULL);
	fprintf(err_file, "%s: ", getprogname());
	if (fmt != NULL)
		vfprintf(err_file, fmt, ap);
	fprintf(err_file, "\n");
	errno = serrno;
}

void
mkfb_warnx(const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	mkfb_vwarnx(fmt, ap);
	va_end(ap);
}
