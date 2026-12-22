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
 * mkfreebase: NetBSD's ctype(3) functions fault on a negative argument
 * other than EOF, on purpose, and read past their table for one above
 * 255, while FreeBSD's find such a value in no class and toupper(3)
 * and tolower(3) return it unchanged.  FreeBSD's programs pass a plain
 * char that can be negative (awk's isspace((int) *s), for one), so the
 * functions are wrapped to behave as FreeBSD's do.  Inline functions,
 * so that the argument is evaluated once; C only, as <cctype>
 * undefines the macros.
 */
#include_next <ctype.h>

#if !defined(_MKFB_NETBSD_CTYPE_H_) && !defined(__cplusplus)
#define	_MKFB_NETBSD_CTYPE_H_

#define	_MKFB_CTYPE_IS(name)						\
static __inline int							\
mkfb_##name(int __c)							\
{									\
									\
	return (__c < 0 || __c > 255 ? 0 : name(__c));				\
}
#define	_MKFB_CTYPE_TO(name)						\
static __inline int							\
mkfb_##name(int __c)							\
{									\
									\
	return (__c < 0 || __c > 255 ? __c : name(__c));				\
}

_MKFB_CTYPE_IS(isalnum)
_MKFB_CTYPE_IS(isalpha)
_MKFB_CTYPE_IS(isblank)
_MKFB_CTYPE_IS(iscntrl)
_MKFB_CTYPE_IS(isdigit)
_MKFB_CTYPE_IS(isgraph)
_MKFB_CTYPE_IS(islower)
_MKFB_CTYPE_IS(isprint)
_MKFB_CTYPE_IS(ispunct)
_MKFB_CTYPE_IS(isspace)
_MKFB_CTYPE_IS(isupper)
_MKFB_CTYPE_IS(isxdigit)
_MKFB_CTYPE_TO(tolower)
_MKFB_CTYPE_TO(toupper)

#undef	_MKFB_CTYPE_IS
#undef	_MKFB_CTYPE_TO

#undef	isalnum
#undef	isalpha
#undef	isblank
#undef	iscntrl
#undef	isdigit
#undef	isgraph
#undef	islower
#undef	isprint
#undef	ispunct
#undef	isspace
#undef	isupper
#undef	isxdigit
#undef	tolower
#undef	toupper
#define	isalnum(c)	mkfb_isalnum(c)
#define	isalpha(c)	mkfb_isalpha(c)
#define	isblank(c)	mkfb_isblank(c)
#define	iscntrl(c)	mkfb_iscntrl(c)
#define	isdigit(c)	mkfb_isdigit(c)
#define	isgraph(c)	mkfb_isgraph(c)
#define	islower(c)	mkfb_islower(c)
#define	isprint(c)	mkfb_isprint(c)
#define	ispunct(c)	mkfb_ispunct(c)
#define	isspace(c)	mkfb_isspace(c)
#define	isupper(c)	mkfb_isupper(c)
#define	isxdigit(c)	mkfb_isxdigit(c)
#define	tolower(c)	mkfb_tolower(c)
#define	toupper(c)	mkfb_toupper(c)

#endif /* !_MKFB_NETBSD_CTYPE_H_ */
