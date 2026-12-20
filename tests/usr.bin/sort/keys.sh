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
# sort: keys
printf '10\n9\n100\n-1\n1.5\n1e2\n' > n
sort n
sort -n n
sort -g n
sort -rn n
printf '1K\n1M\n999\n1G\n10\n' | sort -h
printf 'v1.10\nv1.9\nv1.2a\nv1.2\n' | sort -V
printf 'feb\nJAN\nmar\ndec\n' | sort -M
printf 'b 2\na 2\nc 1\n' | sort -k2,2n -k1,1r
printf 'b:2\na:2\nc:1\n' | sort -t: -k2
printf 'b\nA\na\nB\n' | sort -f
printf 'b\nA\na\nB\n' | sort
printf 'a\na\nb\n' | sort -u
printf 'a b\na  a\n' | sort -b -k2
printf 'a-b\naa\n' | sort -d
printf 'x\0a\0m\0' | sort -z | tr '\0' ' '; echo
printf 'a\nc\n' > s1; printf 'b\nd\n' > s2; sort -m s1 s2
