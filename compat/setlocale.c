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
 * setlocale(3) on musl with FreeBSD's default for an empty name
 * (compat/include/linux/locale.h): a category that LC_ALL, its own
 * variable and LANG leave unset or empty gets the C locale.
 *
 * musl has UTF-8 locales only and takes every name for one, so that
 * de_DE.ISO8859-1 reads bytes as UTF-8.  A name with a codeset other
 * than UTF-8 names a locale the host does not have: setlocale(3) fails
 * for it and the locale stays as it was, as on a FreeBSD or GNU system
 * without that locale.
 */
#if defined(__linux__) && !defined(__GLIBC__)

#define	MKFB_SETLOCALE_REAL
#include <locale.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

char	*mkfb_setlocale(int, const char *);

static const struct {
	int		cat;
	const char	*name;
} categories[] = {
	{ LC_CTYPE,	"LC_CTYPE" },
	{ LC_NUMERIC,	"LC_NUMERIC" },
	{ LC_TIME,	"LC_TIME" },
	{ LC_COLLATE,	"LC_COLLATE" },
	{ LC_MONETARY,	"LC_MONETARY" },
	{ LC_MESSAGES,	"LC_MESSAGES" },
};

/* The locale name the environment gives a category, or "C". */
static const char *
env_locale(const char *name)
{
	const char *v;

	if ((v = getenv("LC_ALL")) != NULL && *v != '\0')
		return (v);
	if ((v = getenv(name)) != NULL && *v != '\0')
		return (v);
	if ((v = getenv("LANG")) != NULL && *v != '\0')
		return (v);
	return ("C");
}

/* Whether the name has a codeset that is not UTF-8. */
static int
other_codeset(const char *name)
{
	const char *p;
	size_t len;

	if ((p = strchr(name, '.')) == NULL)
		return (0);
	p++;
	len = strcspn(p, "@");
	return (!((len == 5 && strncasecmp(p, "UTF-8", len) == 0) ||
	    (len == 4 && strncasecmp(p, "UTF8", len) == 0)));
}

char *
mkfb_setlocale(int category, const char *locale)
{
	const char *name;
	size_t i;

	if (locale == NULL)
		return (setlocale(category, locale));
	if (*locale != '\0') {
		if (other_codeset(locale))
			return (NULL);
		return (setlocale(category, locale));
	}
	if (category != LC_ALL) {
		for (i = 0; i < sizeof(categories) / sizeof(categories[0]); i++)
			if (categories[i].cat == category) {
				name = env_locale(categories[i].name);
				if (other_codeset(name))
					return (NULL);
				return (setlocale(category, name));
			}
		return (setlocale(category, locale));
	}
	for (i = 0; i < sizeof(categories) / sizeof(categories[0]); i++)
		if (other_codeset(env_locale(categories[i].name)))
			return (NULL);
	for (i = 0; i < sizeof(categories) / sizeof(categories[0]); i++)
		if (setlocale(categories[i].cat,
		    env_locale(categories[i].name)) == NULL)
			return (NULL);
	return (setlocale(LC_ALL, NULL));
}

#endif /* __linux__ && !__GLIBC__ */
