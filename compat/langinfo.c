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
 * D_MD_ORDER for nl_langinfo(3), where the host lacks it.  FreeBSD
 * reads it from the locale's LC_TIME data; the host's locales have no
 * such field, so take the order of %d and %m (or %e) in D_FMT.
 */
#include <langinfo.h>
#include <string.h>

#include <mkfb_config.h>

#ifndef MKFB_HAVE_D_MD_ORDER

#undef nl_langinfo

char *
mkfb_nl_langinfo(nl_item item)
{
	static char md[] = "md", dm[] = "dm";
	const char *fmt, *d, *m;

	if (item != D_MD_ORDER)
		return (nl_langinfo(item));
	fmt = nl_langinfo(D_FMT);
	if (fmt == NULL)
		return (md);
	d = strstr(fmt, "%d");
	if (d == NULL)
		d = strstr(fmt, "%e");
	m = strstr(fmt, "%m");
	if (d != NULL && m != NULL && d < m)
		return (dm);
	return (md);
}

#endif /* !MKFB_HAVE_D_MD_ORDER */
