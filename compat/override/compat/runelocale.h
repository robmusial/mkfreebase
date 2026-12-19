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
 * mkfreebase: lib/libc/regex/regcomp.c reads the encoding of the
 * current locale from FreeBSD's _CurrentRuneLocale.  The host's
 * nl_langinfo(CODESET) gives the same name ("UTF-8").  Included before
 * regcomp.c with -include, for libmkfb's and libregex's builds.
 */
#ifndef _MKFB_RUNELOCALE_H_
#define	_MKFB_RUNELOCALE_H_

/* macOS has FreeBSD's _CurrentRuneLocale and its __encoding. */
#ifndef __APPLE__
#include <langinfo.h>

struct mkfb_runelocale {
	const char	*__encoding;
};

static inline const struct mkfb_runelocale *
mkfb_current_runelocale(void)
{
	static struct mkfb_runelocale rl;

	rl.__encoding = nl_langinfo(CODESET);
	return (&rl);
}

#define	_CurrentRuneLocale	(mkfb_current_runelocale())
#endif /* !__APPLE__ */

#endif /* !_MKFB_RUNELOCALE_H_ */
