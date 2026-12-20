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
# chmod: chmod
touch f; mkdir d; touch d/g
chmod 600 f; stat -f %Lp f
chmod u+x f; stat -f %Lp f
chmod go+r f; stat -f %Lp f
chmod a-x,u+w f; stat -f %Lp f
chmod =r f; stat -f %Lp f
chmod u=rw,g=u,o=g f; stat -f %Lp f
chmod +t d; stat -f %Lp d
# Without g+s: it needs the file's group to be one of the user's.
chmod u+s f; stat -f %Lp f
chmod 0 f; stat -f %Lp f
chmod a+X f d; stat -f %Lp f d
chmod -R 700 d; stat -f %Lp d d/g
chmod -v 644 f
chmod -vv 600 f
chmod 999 f; echo $?
chmod bogus f; echo $?
chmod 644 nosuch; echo $?
chmod -f 644 nosuch; echo $?
chmod; echo $?
chmod 644; echo $?
chmod g-w,o-rwx,u+rwx f; stat -f %Lp f
chmod +w f; stat -f %Lp f
