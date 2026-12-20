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
# cp: cp
echo data > f; mkdir -p d/e; echo x > d/e/g; ln -s f sl
cp f f2; cat f2
cp f nosuchdir/x; echo $?
cp nosuch x; echo $?
cp d d2; echo $?
cp -R d d2; ls -R d2
cp -n f2 f; echo $?
cp -v f f3
cp -P sl sl2; readlink sl2
cp sl plain; [ -L plain ] || echo not a link
cp -R sl sl3; readlink sl3
cp -RL sl sl4; [ -L sl4 ] || echo not a link
cp -l f hard; stat -f %l f
cp -s f soft; readlink soft
chmod 640 f; cp -p f fp; stat -f %Lp fp
touch -t 202001020304.05 f; cp -p f fp2; stat -f %m fp2
cp f f; echo $?
cp; echo $?
cp f; echo $?
cp f f2 f3; echo $?
cp -i f f2 < /dev/null; echo $?
cp f d; ls d
cp -a d da; ls -R da
umask 077; cp f um; stat -f %Lp um
