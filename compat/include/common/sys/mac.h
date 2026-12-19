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
 * mkfreebase: FreeBSD's MAC framework (mac(3)) needs FreeBSD's kernel.
 * The functions behave as on a FreeBSD system without a MAC policy:
 * labels can be prepared and freed, and getting or setting one fails
 * with ENOSYS.
 */
#ifndef _MKFB_SYS_MAC_H_
#define	_MKFB_SYS_MAC_H_

#include <sys/types.h>

struct mac;
typedef struct mac	*mac_t;

int	mac_free(mac_t);
int	mac_from_text(mac_t *, const char *);
int	mac_get_fd(int, mac_t);
int	mac_get_file(const char *, mac_t);
int	mac_get_link(const char *, mac_t);
int	mac_get_peer(int, mac_t);
int	mac_get_pid(pid_t, mac_t);
int	mac_get_proc(mac_t);
int	mac_is_present(const char *);
int	mac_prepare(mac_t *, const char *);
int	mac_prepare_file_label(mac_t *);
int	mac_prepare_ifnet_label(mac_t *);
int	mac_prepare_process_label(mac_t *);
int	mac_prepare_type(mac_t *, const char *);
int	mac_set_fd(int, const mac_t);
int	mac_set_file(const char *, const mac_t);
int	mac_set_link(const char *, const mac_t);
int	mac_set_proc(const mac_t);
int	mac_to_text(mac_t, char **);

#endif /* !_MKFB_SYS_MAC_H_ */
