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
# ls: long
mkdir d && cd d
printf 'hello\n' > f
touch -t 202001020304.05 f
chmod 640 f
ln -s f l
ls -l f | awk '{ print $1, $2, $5, $6, $7, $8, $9 }'
ls -lT f | awk '{ print $1, $5, $6, $7, $8, $9, $10 }'
ls -l -D '%Y-%m-%d %H:%M' f | awk '{ print $1, $5, $6, $7, $8 }'
ls -ld -D %s . | awk '{ print substr($1, 1, 1) }'
# A symbolic link has no mode of its own on Linux.
ls -l l | awk '{ print substr($1, 1, 1), $(NF-2), $(NF-1), $NF }'
ls -lL l | awk '{ print $1, $5, $NF }'
ls -lh f | awk '{ print $5 }'
chmod 4755 f; ls -l f | cut -c1-10
chmod 1777 .; ls -ld . | cut -c1-10
chmod 755 .
touch -t 199912312359.59 old
ls -t
ls -tr
ls -S
ls -lt | awk 'NR > 1 { print $NF }'
