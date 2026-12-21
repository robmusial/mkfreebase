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
 * The RPC program number database (getrpcent(3) and the others)
 * where the C library lacks it (musl): the entries of /etc/rpc, as
 * FreeBSD's C library reads them without NIS.  A line holds a name,
 * a number and aliases; "#" starts a comment.
 */
#include <mkfb_config.h>

#ifndef MKFB_HAVE_GETRPCBYNAME
#include <rpc/rpcent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define	MAXALIASES	35
#define	RPCDB		"/etc/rpc"

static FILE *rpcf;
static int stayopen;
static char line[BUFSIZ + 1];
static char *aliases[MAXALIASES];
static struct rpcent ent;

void
setrpcent(int f)
{

	if (rpcf == NULL)
		rpcf = fopen(RPCDB, "re");
	else
		rewind(rpcf);
	stayopen |= f;
}

void
endrpcent(void)
{

	if (rpcf != NULL && !stayopen) {
		fclose(rpcf);
		rpcf = NULL;
	}
}

struct rpcent *
getrpcent(void)
{
	char *p, *cp, **q;

	if (rpcf == NULL && (rpcf = fopen(RPCDB, "re")) == NULL)
		return (NULL);
	while (fgets(line, sizeof(line), rpcf) != NULL) {
		if ((p = strpbrk(line, "#\n")) != NULL)
			*p = '\0';
		p = line + strspn(line, " \t");
		if (*p == '\0')
			continue;
		ent.r_name = p;
		p += strcspn(p, " \t");
		if (*p == '\0')
			continue;
		*p++ = '\0';
		p += strspn(p, " \t");
		if (*p == '\0')
			continue;
		cp = p;
		p += strcspn(p, " \t");
		if (*p != '\0')
			*p++ = '\0';
		ent.r_number = atoi(cp);
		q = ent.r_aliases = aliases;
		while (*p != '\0') {
			p += strspn(p, " \t");
			if (*p == '\0')
				break;
			if (q < &aliases[MAXALIASES - 1])
				*q++ = p;
			p += strcspn(p, " \t");
			if (*p != '\0')
				*p++ = '\0';
		}
		*q = NULL;
		return (&ent);
	}
	return (NULL);
}

struct rpcent *
getrpcbyname(const char *name)
{
	struct rpcent *r;
	char **a;

	setrpcent(0);
	while ((r = getrpcent()) != NULL) {
		if (strcmp(r->r_name, name) == 0)
			break;
		for (a = r->r_aliases; *a != NULL; a++)
			if (strcmp(*a, name) == 0)
				goto found;
	}
found:
	endrpcent();
	return (r);
}

struct rpcent *
getrpcbynumber(int number)
{
	struct rpcent *r;

	setrpcent(0);
	while ((r = getrpcent()) != NULL)
		if (r->r_number == number)
			break;
	endrpcent();
	return (r);
}
#endif
