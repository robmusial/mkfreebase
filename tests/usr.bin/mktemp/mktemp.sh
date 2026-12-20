#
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
# mktemp: mktemp
f=$(mktemp) && [ -f "$f" ] && echo file && stat -f %Lp "$f" && rm "$f"
d=$(mktemp -d) && [ -d "$d" ] && echo dir && stat -f %Lp "$d" && rmdir "$d"
f=$(mktemp t.XXXXXX) && echo "${#f}" && rm "$f"
f=$(mktemp -u t.XXXXXX) && [ ! -e "$f" ] && echo unsafe
f=$(mktemp -t pre) && basename "$f" | sed 's/\..*//' && rm "$f"
f=$(mktemp -p . ) && dirname "$f" && rm "$f"
mktemp -Z; echo $?
mktemp /nonexistent/dir/XXXXXX 2>&1 | sed 's|dir/[^:]*|dir/N|'
mktemp -d -q /nonexistent/dir/XXXXXX; echo $?
f=$(mktemp fixed) && echo "$f"; mktemp fixed; echo $?
