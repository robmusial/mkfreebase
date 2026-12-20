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
# tr: classes
echo 'Hello, World 123' | tr '[:lower:]' '[:upper:]'
echo 'Hello, World 123' | tr -d '[:digit:]'
echo 'Hello, World 123' | tr -cd '[:alpha:]\n'
echo 'aabbccdd' | tr -s 'a-c'
echo 'hello' | tr 'a-y' 'b-z'
echo 'hello' | tr -c 'el\n' x
echo 'a b	c' | tr '[:space:]' _; echo
echo 'hello' | tr 'el' '[x*]'
echo 'hello' | tr '[=e=]' E
echo 'hello' | tr 'h\145' 'HE'
echo 'Hello' | tr '[:upper:][:lower:]' '[:lower:][:upper:]'
echo 'a.b,c' | tr -d '[:punct:]'
echo 'hello' | tr -ds l o
echo 'hello' | tr '[:alpha:]' '[:digit:]'; echo $?
echo 'hello' | tr; echo $?
echo 'hello' | tr a; echo $?
echo 'hello' | tr '[:nosuch:]' x; echo $?
echo 'hello' | tr a-c z-x; echo $?
