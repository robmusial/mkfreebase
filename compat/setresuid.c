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
 *
 * With all three IDs the same, which is how the programs here give up
 * a privilege for good (OpenSSH, traceroute6(8), bsdlabel(8)),
 * setuid(2) does it: it sets the real, the effective and the saved ID,
 * for the superuser and for a process whose real ID is the one asked
 * for.  setreuid(2) alone would not do: it sets the saved ID, to the
 * new effective one, only when it changes the real ID, so that a
 * set-user-ID program that drops to its real ID would keep the saved
 * one, and could take the privilege back.
 *
 * The other cases go to setreuid(2) when its rule gives what was asked
 * for: a saved ID equal to the new effective ID when the real ID
 * changes, and a saved ID left alone (-1) when it does not.  NetBSD
 * has no call for anything else, and none to read the saved ID; the
 * call then fails with EPERM and changes nothing.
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
	const uid_t none = (uid_t)-1;
	int changes;

	if (ruid != none && ruid == euid && euid == suid) {
		if (setuid(ruid) == 0)
			return (0);
		if (errno != EPERM)
			return (-1);
		/* Not the real ID: setreuid(2) changes it, below. */
	}
	changes = ruid != none && ruid != getuid();
	if (suid == none ? changes :
	    (!changes || suid != (euid != none ? euid : geteuid()))) {
		errno = EPERM;
		return (-1);
	}
	return (setreuid(ruid, euid));
}

int
setresgid(gid_t rgid, gid_t egid, gid_t sgid)
{
	const gid_t none = (gid_t)-1;
	int changes;

	if (rgid != none && rgid == egid && egid == sgid) {
		if (setgid(rgid) == 0)
			return (0);
		if (errno != EPERM)
			return (-1);
		/* Not the real ID: setregid(2) changes it, below. */
	}
	changes = rgid != none && rgid != getgid();
	if (sgid == none ? changes :
	    (!changes || sgid != (egid != none ? egid : getegid()))) {
		errno = EPERM;
		return (-1);
	}
	return (setregid(rgid, egid));
}

#endif /* __NetBSD__ */
