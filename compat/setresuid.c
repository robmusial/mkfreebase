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
 * FreeBSD's setresuid(2) and setresgid(2) on NetBSD, which has neither.
 * setreuid(2) sets the real and effective IDs, and sets the saved ID
 * to the new effective one whenever the real ID is set; the saved ID
 * asked for must be that, or be left alone (-1), and the call fails
 * with EPERM otherwise.  OpenSSH, the caller, sets all three to one ID.
 */
#ifdef __NetBSD__

#include <sys/types.h>

#include <errno.h>
#include <unistd.h>

int	setresuid(uid_t, uid_t, uid_t);
int	setresgid(gid_t, gid_t, gid_t);

int
setresuid(uid_t ruid, uid_t euid, uid_t suid)
{
	uid_t neweuid;

	neweuid = euid != (uid_t)-1 ? euid : geteuid();
	if (suid != (uid_t)-1 && (suid != neweuid || ruid == (uid_t)-1)) {
		errno = EPERM;
		return (-1);
	}
	return (setreuid(ruid, euid));
}

int
setresgid(gid_t rgid, gid_t egid, gid_t sgid)
{
	gid_t newegid;

	newegid = egid != (gid_t)-1 ? egid : getegid();
	if (sgid != (gid_t)-1 && (sgid != newegid || rgid == (gid_t)-1)) {
		errno = EPERM;
		return (-1);
	}
	return (setregid(rgid, egid));
}

#endif /* __NetBSD__ */
