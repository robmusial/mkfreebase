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
# stat: formats
printf 'hello\n' > f
chmod 640 f
touch -t 202001020304.05 f
ln -s f l
mkdir d
stat -f '%Sp %Lp %OLp %z %HT %N' f
# A symbolic link's mode and a directory's size are the system's.
stat -f '%HT %N' l d
stat -f '%Sp %Lp' d
stat -f '%Sm' -t '%Y-%m-%d %H:%M:%S' f
stat -f '%m %Sm %a' -t %s f | awk '{ print $1, $2 }'
stat -L -f '%Sp %N' l
stat -f '%N -> %Y' l
stat -f '%T %ST' f l d
stat -f '%Mp%Lp %#p' f | cut -c1-20
stat -f '%10z|%-10z|%010z' f
stat -f '%Su %Sg' f | awk '{ print NF }'
stat -f '%Xp %Op %Dp' f | awk '{ print NF }'
stat -n -f '%N' f; echo
stat nosuch; echo $?
stat -q nosuch; echo $?
stat -f '%Q' f; echo $?
stat -s f | tr ' ' '\n' | sed -n 's/=.*//p' | tr '\n' ' '; echo
readlink l; echo $?
readlink f; echo $?
readlink -n l; echo
readlink -f l | sed "s|.*/||"
