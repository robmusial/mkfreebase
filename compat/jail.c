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
 * libjail, for a host without jails: only prison 0, the host itself,
 * exists.  The functions answer as FreeBSD's do on a system that has
 * no jails, with the kernel's error messages.
 */

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <jail.h>
#include <sys/jail.h>

char jail_errmsg[JAIL_ERRMSGLEN];

int
jail_getid(const char *name)
{
	char *ep;
	unsigned long jid;

	jail_errmsg[0] = '\0';
	jid = strtoul(name, &ep, 10);
	if (*name != '\0' && *ep == '\0') {
		if (jid == 0)
			return (0);
		snprintf(jail_errmsg, JAIL_ERRMSGLEN, "jail %d not found",
		    (int)jid);
	} else
		snprintf(jail_errmsg, JAIL_ERRMSGLEN,
		    "jail \"%s\" not found", name);
	errno = ENOENT;
	return (-1);
}

char *
jail_getname(int jid)
{

	snprintf(jail_errmsg, JAIL_ERRMSGLEN, "jail %d not found", jid);
	errno = ENOENT;
	return (NULL);
}

int
jail_attach(int jid)
{

	(void)jid;
	errno = EINVAL;
	return (-1);
}

int
jail_remove(int jid)
{

	(void)jid;
	errno = EINVAL;
	return (-1);
}
