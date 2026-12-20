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
# dd: dd
printf 'hello world\n' > in
dd if=in of=out status=none; cat out
dd if=in bs=1 count=5 status=none; echo
dd if=in bs=1 skip=6 status=none
dd if=in of=out bs=1 seek=6 conv=notrunc status=none; cat out
dd if=in conv=ucase status=none
dd if=in conv=swab status=none | od -c | head -1
dd if=in bs=4 2>&1 >/dev/null | head -2
dd if=in ibs=3 obs=5 2>&1 >/dev/null | head -2
dd if=in cbs=4 conv=block status=none | od -c | head -2
dd if=/dev/zero bs=1k count=2 status=none | wc -c
dd if=in of=/dev/null bs=5 count=1 2>&1 | head -2
dd if=nosuch; echo $?
dd bogus=1; echo $?
dd if=in bs=0; echo $?
dd if=in conv=nosuch; echo $?
dd if=in count=x; echo $?
dd if=in bs=1 count=1 status=noxfer 2>&1; echo
dd if=in bs=2k count=1 skip=1 status=none; echo $?
dd if=in of=out2 oflag=excl status=none; dd if=in of=out2 oflag=excl status=none; echo $?
dd if=in iflag=fullblock bs=1m status=none | wc -c
