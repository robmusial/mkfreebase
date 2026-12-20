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
 * The parts of FreeBSD's lib/libc/include/libc_private.h that
 * libmkfb's copies of libc sources need (qsort.c, readpassphrase.c): C11's Annex K types, under names that do
 * not clash with a host's own typedefs, and the runtime-constraint
 * handler.  libmkfb has no set_constraint_handler_s(3), so the
 * handler is the one FreeBSD has until a program sets one: none.
 */
#ifndef _MKFB_LIBC_PRIVATE_H_
#define	_MKFB_LIBC_PRIVATE_H_

#include <stddef.h>
#include <stdint.h>

#define	errno_t		int
#define	rsize_t		size_t
#ifndef RSIZE_MAX
#define	RSIZE_MAX	(SIZE_MAX >> 1)
#endif

#define	__throw_constraint_handler_s(msg, error)	((void)(msg), (void)(error))

/* sigaction(2) without the threading library's wrapper
 * (compat/readpassphrase: lib/libc/gen/readpassphrase.c). */
#define	__libc_sigaction	sigaction

#endif /* !_MKFB_LIBC_PRIVATE_H_ */
