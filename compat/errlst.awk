# Copyright (c) 2026 Rob Musial
# Author: Rob Musial <rob@musials.net>
# SPDX-License-Identifier: BSD-2-Clause
#
# Redistribution and use in source and binary forms, with or without
# modification, are permitted provided that the following conditions are met:
#
# 1. Redistributions of source code must retain the above copyright notice, this
#    list of conditions and the following disclaimer.
#
# 2. Redistributions in binary form must reproduce the above copyright notice,
#    this list of conditions and the following disclaimer in the documentation
#    and/or other materials provided with the distribution.
#
# THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
# AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
# IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
# DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
# FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
# DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
# SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
# CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
# OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
# OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
#
# errlst.awk: write C source with FreeBSD's error messages, keyed by
# the names of the errors, so that they are compiled with the host's
# numbers.  Run as
#
#	awk -f errlst.awk sys/sys/errno.h lib/libc/gen/errlst.c
#
# with both files from FreeBSD's tree.  errno.h gives the name of each
# number; errlst.c gives the messages in the order of the numbers.
# mkfb_errmsg() takes the host's number of an error;
# mkfb_errmsg_freebsd() takes FreeBSD's, for perror(1), whose argument
# is a FreeBSD error number.

FNR == 1 { file++ }

file == 1 && $1 == "#define" && $2 ~ /^E[A-Z0-9]+$/ && $3 ~ /^[0-9]+$/ {
	if (!($3 in name))
		name[$3] = $2
	next
}

file == 2 && /sys_errlist\[\] = \{/ { intable = 1; n = 0; next }
file == 2 && intable && /^\};/ { intable = 0; next }
file == 2 && intable && /^[ \t]*("|__uprefix)/ {
	if ($0 ~ /^[ \t]*"/) {
		msg = $0
		sub(/^[ \t]*"/, "", msg)
		sub(/",.*$/, "", msg)
		if (n in name)
			entry[++count] = name[n] "\t" msg
		num[n] = msg
		if (n > maxn)
			maxn = n
	}
	n++
}

END {
	print "/* Written by compat/errlst.awk from FreeBSD's errlst.c. */"
	print "#include <errno.h>"
	print "#include <stddef.h>"
	print ""
	print "const char\t*mkfb_errmsg(int);"
	print ""
	print "const char *"
	print "mkfb_errmsg(int e)"
	print "{"
	print ""
	print "\tif (e == 0)"
	print "\t\treturn (\"No error: 0\");"
	for (i = 1; i <= count; i++) {
		split(entry[i], f, "\t")
		print "#ifdef " f[1]
		print "\tif (e == " f[1] ")"
		print "\t\treturn (\"" f[2] "\");"
		print "#endif"
	}
	print "\treturn (NULL);"
	print "}"
	print ""
	print "/*"
	print " * sys_errlist[] and sys_nerr, which the GNU C library removed in"
	print " * 2.32: FreeBSD's messages, by the host's numbers (ckdist(1))."
	print " */"
	print "const char *const\tmkfb_sys_errlist[] = {"
	print "\t[0] = \"No error: 0\","
	for (i = 1; i <= count; i++) {
		split(entry[i], f, "\t")
		print "#ifdef " f[1]
		print "\t[" f[1] "] = \"" f[2] "\","
		print "#endif"
	}
	print "};"
	print "const int\tmkfb_sys_nerr ="
	print "    (int)(sizeof(mkfb_sys_errlist) / sizeof(mkfb_sys_errlist[0]));"
	print ""
	print "/* The message of FreeBSD's error number e, not the host's. */"
	print "const char\t*mkfb_errmsg_freebsd(int);"
	print ""
	print "const char *"
	print "mkfb_errmsg_freebsd(int e)"
	print "{"
	print ""
	print "\tswitch (e) {"
	for (i = 0; i <= maxn; i++)
		if (i in num)
			print "\tcase " i ":\n\t\treturn (\"" num[i] "\");"
	print "\t}"
	print "\treturn (NULL);"
	print "}"
}
