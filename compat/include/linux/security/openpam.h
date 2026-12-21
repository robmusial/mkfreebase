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
 * mkfreebase: FreeBSD's PAM library is OpenPAM; Linux's is Linux-PAM,
 * which has no <security/openpam.h>.  This header gives the OpenPAM
 * functions that FreeBSD's programs here use: openpam_nullconv(3), a
 * conversation that answers nothing; openpam_free_envlist(3), which
 * frees the list pam_getenvlist(3) returns; and openpam_ttyconv(3),
 * the conversation on the terminal, which is Linux-PAM's misc_conv(3)
 * in libpam_misc.
 */
#ifndef _MKFB_SECURITY_OPENPAM_H_
#define	_MKFB_SECURITY_OPENPAM_H_

#include <security/pam_appl.h>
#include <security/pam_misc.h>
#include <stdlib.h>

static inline int
openpam_nullconv(int n, const struct pam_message **msg,
    struct pam_response **resp, void *data)
{

	(void)n;
	(void)msg;
	(void)resp;
	(void)data;
	return (PAM_CONV_ERR);
}

static inline void
openpam_free_envlist(char **envlist)
{
	char **env;

	if (envlist == NULL)
		return;
	for (env = envlist; *env != NULL; env++)
		free(*env);
	free(envlist);
}

#define	openpam_ttyconv	misc_conv

#endif /* !_MKFB_SECURITY_OPENPAM_H_ */
