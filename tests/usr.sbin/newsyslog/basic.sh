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

# newsyslog: its options, and the rotation of logs in this directory
# by a configuration that names them, run as the user (-r) and forced
# (-F), with no message of its own in the logs (B).  The verbose
# output names the directory, so the files are listed instead.
newsyslog -x; echo $?
printf 'one\ntwo\n' > a.log
printf 'x\n' > b1.log
printf 'y\n' > b2.log
printf '%s\t644\t3\t*\t*\tBN\n' "$PWD/a.log" > conf
printf '%s\t644\t2\t*\t*\tGBN\n' "$PWD/b*.log" >> conf
printf '%s\t644\t2\t*\t*\tGBN\n' "$PWD/none*.log" >> conf
newsyslog -r -F -f conf; echo $?
ls
cat a.log.0
newsyslog -r -F -f conf; echo $?
ls
cat a.log.1
printf 'relative.log\t644\t3\t*\t*\tN\n' > conf2
newsyslog -r -F -f conf2; echo $?
newsyslog -r -f nonexistent.conf; echo $?
