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
# xargs: xargs
printf 'a b c\nd e\n' | xargs
printf 'a b c\nd e\n' | xargs -n 2
printf 'a b c\nd e\n' | xargs -L 1 echo line
printf 'a\nb\n' | xargs -I % echo '<%>'
printf 'a\0b c\0' | xargs -0 -n 1 echo
printf 'a b\n' | xargs -t echo
printf "a 'b c' \"d e\" f\\ g\n" | xargs -n 1 echo
printf '' | xargs echo empty
printf '' | xargs -r echo empty; echo $?
printf 'a b c d\n' | xargs -n 2 -x echo
printf 'a\nb\n' | xargs -J % echo pre % post
printf 'a b\n' | xargs false; echo $?
printf 'a b\n' | xargs nosuchcommand_mkfb; echo $?
printf 'a b\n' | xargs sh -c 'exit 255'; echo $?
printf 'a b\n' | xargs /; echo $?
printf 'a\nb\nc\n' | xargs -P 1 -n 1 echo
printf "a 'b\n" | xargs echo; echo $?
printf 'a b c\n' | xargs -s 6 echo; echo $?
printf 'x\ny\n' | xargs -E y echo
printf 'a b c\n' | xargs -n 1 -R 1 -I % echo %
xargs -Z; echo $?
printf 'a b\n' | xargs -o echo; echo $?
