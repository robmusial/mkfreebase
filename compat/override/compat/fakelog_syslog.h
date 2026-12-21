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
 * mkfreebase: tcpdchk(8) and tcpdmatch(8) print libwrap's messages
 * with a syslog(3) of their own (fakelog.c), which calls their
 * vsyslog().  macOS's <syslog.h> gives syslog the symbol name
 * syslog$DARWIN_EXTSN, which libwrap calls; fakelog.c does not include
 * <syslog.h>, so its syslog has the plain name, and libwrap's messages
 * would go to the system log.  fakelog's syslog is also declared
 * syslog(int, ...), and on Apple's arm64 the format, a named argument
 * in libwrap's call, is not where it reads it.  The function here has
 * syslog's own prototype and macOS's name, and passes the message to
 * fakelog's vsyslog().  Included before fakelog.c on macOS by
 * mk/mkfb.post.mk.
 */
#ifndef _MKFB_FAKELOG_SYSLOG_H_
#define	_MKFB_FAKELOG_SYSLOG_H_

#include <stdarg.h>

void	vsyslog(int, char *, va_list);
void	mkfb_fakelog_syslog(int, const char *, ...)
	    __asm("_syslog$DARWIN_EXTSN");

void
mkfb_fakelog_syslog(int severity, const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	vsyslog(severity, (char *)fmt, ap);
	va_end(ap);
}

#endif /* !_MKFB_FAKELOG_SYSLOG_H_ */
