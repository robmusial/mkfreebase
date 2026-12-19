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
 * FreeBSD's mac(3) on a system without the MAC framework: what FreeBSD
 * does when no MAC policy is loaded.
 */
#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include <sys/mac.h>

struct mac {
	char	*m_text;
};

static int
nosys(void)
{
	errno = ENOSYS;
	return (-1);
}

int
mac_prepare(mac_t *mac, const char *elements)
{
	if ((*mac = calloc(1, sizeof(**mac))) == NULL)
		return (-1);
	if (((*mac)->m_text = strdup(elements)) == NULL) {
		free(*mac);
		*mac = NULL;
		return (-1);
	}
	return (0);
}

int
mac_prepare_type(mac_t *mac, const char *name)
{
	(void)name;
	return (mac_prepare(mac, ""));
}

int
mac_prepare_file_label(mac_t *mac)
{
	return (mac_prepare_type(mac, "file"));
}

int
mac_prepare_ifnet_label(mac_t *mac)
{
	return (mac_prepare_type(mac, "ifnet"));
}

int
mac_prepare_process_label(mac_t *mac)
{
	return (mac_prepare_type(mac, "process"));
}

int
mac_free(mac_t mac)
{
	if (mac != NULL)
		free(mac->m_text);
	free(mac);
	return (0);
}

int
mac_from_text(mac_t *mac, const char *text)
{
	return (mac_prepare(mac, text));
}

int
mac_to_text(mac_t mac, char **text)
{
	if ((*text = strdup(mac->m_text)) == NULL)
		return (-1);
	return (0);
}

int
mac_is_present(const char *policyname)
{
	(void)policyname;
	return (0);
}

int
mac_get_fd(int fd, mac_t m)
{
	(void)fd;
	(void)m;
	return (nosys());
}

int
mac_get_file(const char *p, mac_t m)
{
	(void)p;
	(void)m;
	return (nosys());
}

int
mac_get_link(const char *p, mac_t m)
{
	(void)p;
	(void)m;
	return (nosys());
}

int
mac_get_peer(int fd, mac_t m)
{
	(void)fd;
	(void)m;
	return (nosys());
}

int
mac_get_pid(pid_t pid, mac_t m)
{
	(void)pid;
	(void)m;
	return (nosys());
}

int
mac_get_proc(mac_t m)
{
	(void)m;
	return (nosys());
}

int
mac_set_fd(int fd, const mac_t m)
{
	(void)fd;
	(void)m;
	return (nosys());
}

int
mac_set_file(const char *p, const mac_t m)
{
	(void)p;
	(void)m;
	return (nosys());
}

int
mac_set_link(const char *p, const mac_t m)
{
	(void)p;
	(void)m;
	return (nosys());
}

int
mac_set_proc(const mac_t m)
{
	(void)m;
	return (nosys());
}

