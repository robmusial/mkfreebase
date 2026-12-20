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
# bintrans: base64
printf 'hello world' | base64
printf 'hello world' | base64 -w 4
printf 'aGVsbG8gd29ybGQ=' | base64 -d; echo
printf 'not base64!' | base64 -d; echo $?
printf 'hello' | b64encode name
printf 'hello' | uuencode name
printf 'hello' | uuencode -m name
printf 'hello' | uuencode name | uudecode -p; echo
printf 'hello' | b64encode name | b64decode -p; echo
printf 'hello' | uuencode -o out name; cat out
printf 'begin 644 f\n%%:&5L;&\\\n`\nend\n' | uudecode; cat f; echo; stat -f %Lp f
printf 'garbage\n' | uudecode; echo $?
printf 'hello=world\n' | bintrans qp
printf 'hello=3Dworld=\n!\n' | bintrans qp -u
base64 nosuch; echo $?
bintrans; echo $?
bintrans nosuch; echo $?
printf 'x' | base64 --wrap=0; echo
printf '\377\376' | base64
