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
# find: basic
mkdir -p t/a/b t/c; touch t/f1 t/a/f2 t/a/b/f3; ln -s f1 t/sl; printf 'hello\n' > t/c/big
touch -t 202001020304.05 t/f1
find -s t
find -s t -type f
find -s t -type d
find -s t -type l
find -s t -name 'f*'
find -s t -iname 'F*'
find -s t -path '*a/b*'
find -s t -maxdepth 1
find -s t -mindepth 2
find -s t -depth
find -s t -name a -prune -o -print
find -s t -empty
find -s t -size +0 -type f
find -s t -size -1c -type f
find -s t -newer t/f1 -type f | wc -l
find -s t -type f -exec echo got {} \;
find -s t -type f -exec echo all {} +
find -s t -type f -print0 | tr '\0' '|'; echo
find -s t -regex '.*/f[12]'
find -s -E t -regex '.*/f(1|3)'
find -s t -links 1 -type f | wc -l
find -s t ! -type d
find -s t \( -name f1 -o -name f2 \)
find -s t -name f3 -ls | awk '{ print $3, $NF }'
find -s t -perm -u+r -type f | wc -l
find -s t -type f -name big -exec cat {} \;
find -s t -name f1 -delete; find -s t -name f1
find -s t -d 1
find -s t -type f -printf '%f %s\n' 2>&1 | head -3
