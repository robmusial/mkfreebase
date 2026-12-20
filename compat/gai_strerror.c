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
 * FreeBSD's messages of gai_strerror(3) (lib/libc/net/gai_strerror.c),
 * for the host's error numbers, which differ from FreeBSD's.  An error
 * the host has and FreeBSD has not keeps the host's message.
 */
#define	MKFB_GAI_STRERROR_REAL
#include <netdb.h>

const char	*mkfb_gai_strerror(int);

const char *
mkfb_gai_strerror(int ecode)
{

	switch (ecode) {
	case 0:
		return ("Success");
#ifdef EAI_ADDRFAMILY
	case EAI_ADDRFAMILY:
		return ("Address family for hostname not supported");
#endif
	case EAI_AGAIN:
		return ("Name could not be resolved at this time");
	case EAI_BADFLAGS:
		return ("Flags parameter had an invalid value");
	case EAI_FAIL:
		return ("Non-recoverable failure in name resolution");
	case EAI_FAMILY:
		return ("Address family not recognized");
	case EAI_MEMORY:
		return ("Memory allocation failure");
#if defined(EAI_NODATA) && EAI_NODATA != EAI_NONAME
	case EAI_NODATA:
		return ("No address associated with hostname");
#endif
	case EAI_NONAME:
		return ("Name does not resolve");
	case EAI_SERVICE:
		return ("Service was not recognized for socket type");
	case EAI_SOCKTYPE:
		return ("Intended socket type was not recognized");
	case EAI_SYSTEM:
		return ("System error returned in errno");
#ifdef EAI_BADHINTS
	case EAI_BADHINTS:
		return ("Invalid value for hints");
#endif
#ifdef EAI_PROTOCOL
	case EAI_PROTOCOL:
		return ("Resolved protocol is unknown");
#endif
	case EAI_OVERFLOW:
		return ("Argument buffer overflow");
	}
	return (gai_strerror(ecode));
}
