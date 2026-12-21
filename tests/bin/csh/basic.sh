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

# csh (tcsh): its options, and a few of its own commands, without the
# user's startup files (-f).
csh -fc 'echo $?prompt'; echo $?
csh -fc 'set a = (one two three); echo $#a $a[2]'; echo $?
csh -fc '@ b = 2 + 3 * 4; echo $b'; echo $?
csh -fc 'foreach i (x y z)
echo $i
end'; echo $?
csh -fc 'if (-d /) echo dir'; echo $?
csh -fc 'set x = abc; echo $x:u; echo ${x}d'; echo $?
csh -fc 'exit 3'; echo $?
csh -fc 'echo $undefinedvariable'; echo $?
csh -fc 'echo "unmatched'; echo $?
csh -fc 'printf "%s-%d\n" a 5'; echo $?
csh -fc 'repeat 2 echo r'; echo $?
csh -fc 'setenv FOO bar; printenv FOO'; echo $?
csh -fc 'alias ll echo listed; ll x'; echo $?
csh -x; echo $?
