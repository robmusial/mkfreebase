#!/bin/sh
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
# survey-userland.sh: survey FreeBSD's program directories for roadmap
# step 4.  It runs FreeBSD's own bootstrap stages (tools/build/make.py
# with the targets _worldtmp, _legacy and _bootstrap-tools), then tries
# to build every program directory of bin/, sbin/, usr.bin/ and
# usr.sbin/, and the programs under cddl/ and gnu/, on its own in the
# bootstrap-tools environment, and writes
# one line of facts per directory.  This is a study tool, not the
# project's build infrastructure (roadmap step 6).
#
# Usage: scripts/survey-userland.sh objdir [classes]
#
#   objdir   an empty or earlier-used directory for all build output,
#            outside the source tree (several GB are not needed; about
#            1 GB is).
#   classes  optional file of "dir<TAB>class<TAB>note" lines; when given,
#            the class and note are added to each line of the output.
#
# Output: objdir/userland.tsv, tab-separated, a header line and then
# one line per directory:
#   dir default prog progs scripts libadd import spdx_gpl_cddl
#   kernel_headers build cause [class note]
# "default" is yes when the parent Makefile builds the directory in
# FreeBSD's default build for amd64.  "build" is ok (a program was
# linked), script (nothing to compile), or fail; "cause" is the first
# reason found in the log.
#
# Environment: JOBS (default: the number of CPUs), TARGET and
# TARGET_ARCH (default: amd64), CROSS_BINDIR (default: /usr/bin).

set -eu

if [ $# -lt 1 ] || [ $# -gt 2 ]; then
	echo "usage: $0 objdir [classes]" >&2
	exit 64
fi

top=$(cd "$(dirname "$0")/.." && pwd -P)
src=$top/upstream/freebsd
mkdir -p "$1"
obj=$(cd "$1" && pwd -P)
classes=${2:-}
if [ -n "$classes" ]; then
	classes=$(cd "$(dirname "$classes")" && pwd -P)/$(basename "$classes")
fi
jobs=${JOBS:-$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 1)}
target=${TARGET:-amd64}
target_arch=${TARGET_ARCH:-amd64}
cross_bindir=${CROSS_BINDIR:-/usr/bin}
LC_ALL=C
export LC_ALL

if [ ! -f "$src/tools/build/make.py" ]; then
	echo "$0: $src is not a FreeBSD source tree" >&2
	exit 1
fi

# 1. FreeBSD's bootstrap stages, one after another (they must not run
# in parallel: _bootstrap-tools cleans the tree _legacy works in).
for stage in _worldtmp _legacy _bootstrap-tools; do
	echo "survey: $stage"
	(cd "$src" && env MAKEOBJDIRPREFIX="$obj" ./tools/build/make.py \
	    --no-clean --cross-bindir="$cross_bindir" \
	    TARGET="$target" TARGET_ARCH="$target_arch" -j"$jobs" "$stage") \
	    > "$obj/stage$stage.log" 2>&1 || {
		echo "$0: $stage failed; see $obj/stage$stage.log" >&2
		exit 1
	}
done

bmake=$obj/bmake-install/bin/bmake
worldtmp=$obj$src/$target.$target_arch/tmp

# 2. The program directories, and the ones the default build builds.
list=$obj/dirs.txt
(cd "$src" && { ls -d bin/*/ sbin/*/ usr.bin/*/ usr.sbin/*/ |
    sed 's,/$,,' | grep -v '/tests$'
    find cddl gnu -name Makefile -exec grep -l -E '^PROG(_CXX)?[[:space:]]*=' {} + |
    sed 's,/Makefile$,,' | sort; }) > "$list"
(cd "$src" && for p in bin sbin usr.bin usr.sbin cddl/sbin cddl/usr.bin \
    cddl/usr.sbin cddl/usr.libexec gnu/usr.bin; do
	(cd "$p" && MAKEFLAGS= "$bmake" -m "$src/share/mk" \
	    MACHINE="$target" MACHINE_ARCH="$target_arch" MK_AUTO_OBJ=no \
	    -V SUBDIR 2>/dev/null) | tr ' ' '\n' |
	    grep -v -e '^$' -e '^\.WAIT$' | sed "s,^,$p/,"
done) | sort -u > "$obj/default.txt"

# 3. Build each directory alone, as Makefile.inc1 builds a bootstrap
# tool, but with its own object directory and without installing.
cat > "$obj/build-one.sh" <<EOF
#!/bin/sh
d=\$1
log=$obj/survey/\$(echo "\$d" | tr / _).log
cd "$src/\$d" || exit 1
env INSTALL="sh $src/tools/install.sh" TOOLS_PREFIX="$worldtmp" \\
    WORLDTMP="$worldtmp" \\
    PATH="$worldtmp/legacy/usr/sbin:$worldtmp/legacy/usr/bin:$worldtmp/legacy/bin:/usr/bin:/bin" \\
    MAKEFLAGS="-m $src/tools/build/mk -m $src/share/mk" \\
    "$bmake" MAKEOBJDIRPREFIX="$obj/survey-obj" BOOTSTRAPPING=0 \\
    -DNO_CPU_CFLAGS -DNO_PIC -DNO_SHARED MK_TESTS=no MK_MAN=no \\
    MK_WERROR=no MK_SSP=no MK_CTF=no MK_AUTO_OBJ=yes -j1 all \\
    > "\$log" 2>&1
echo "\$d \$?" >> "$obj/survey/results.txt"
EOF
chmod +x "$obj/build-one.sh"
rm -rf "$obj/survey" "$obj/survey-obj"
mkdir -p "$obj/survey"
echo "survey: building $(wc -l < "$list" | tr -d ' ') directories"
xargs -n 1 -P "$jobs" "$obj/build-one.sh" < "$list"

# 4. One line of facts per directory.
cause() {
	if grep -q 'cannot find -l' "$1"; then
		printf 'missing library: %s' "$(grep -o 'cannot find -l[A-Za-z0-9_]*' \
		    "$1" | sed 's/cannot find -l//' | sort -u | tr '\n' ' ')"
	elif grep -q 'undefined reference' "$1"; then
		printf 'undefined: %s' "$(grep -o "undefined reference to \`[^']*" \
		    "$1" | sed 's/.*`//' | sort -u | head -5 | tr '\n' ' ')"
	elif grep -q 'fatal error: .*No such file' "$1"; then
		printf 'missing header: %s' "$(grep -o 'fatal error: [^:]*' "$1" |
		    sed 's/fatal error: //' | sort -u | head -3 | tr '\n' ' ')"
	elif grep -q 'error:' "$1"; then
		grep -m 1 -o 'error: .*' "$1" | cut -c 8-100 | tr '\t' ' '
	elif grep -q 'Do not include' "$1"; then
		printf 'Makefile adds $(SRCTOP)/sys or /include to CFLAGS'
	else
		grep -m 1 -E "don.t know how to make|No such file|Error" "$1" |
		    cut -c 1-100 | tr '\t' ' '
	fi
}

out=$obj/userland.tsv
{
hdr='dir	default	prog	progs	scripts	libadd	import	spdx_gpl_cddl'
hdr="$hdr	kernel_headers	build	cause"
[ -z "$classes" ] || hdr="$hdr	class	note"
printf '%s\n' "$hdr"
sort "$obj/survey/results.txt" | while read -r d rc; do
	f=$(cd "$src/$d" && MAKEFLAGS= "$bmake" -m "$src/share/mk" \
	    MACHINE="$target" MACHINE_ARCH="$target_arch" MK_AUTO_OBJ=no \
	    -V '${PROG}${PROG_CXX}	${PROGS}	${SCRIPTS}	${LIBADD}' \
	    2>/dev/null | head -1 | tr -s ' ')
	[ -n "$f" ] || f='			'
	imp=$(grep -rhoE '(contrib|crypto)/[A-Za-z0-9_.+-]+' "$src/$d" \
	    --include='Makefile*' 2>/dev/null | grep -v 'netbsd-tests' |
	    sort -u | tr '\n' ' ')
	lic=$(grep -rhoE 'SPDX-License-Identifier: *[^*]*' "$src/$d" \
	    --include='*.[chyl]' 2>/dev/null | grep -iE 'GPL|CDDL' |
	    sed 's/SPDX-License-Identifier: *//' | sort -u | tr '\n' ' ')
	kh=$(grep -rhoE '#include <(sys/(sysctl|jail|linker|module|disklabel|mdioctl|cpuset|rctl|procctl|procdesc|vmmeter|user|kenv|ktrace|umtx|mac|extattr|pmc|capsicum|event|acl|ucred|domainset|kerneldump|reboot|timepps|conf|ata|disk|ioctl)|kvm|libgeom|camlib|jail|net/(if_var|if_dl|route|if_media|pfvar|if_types)|netinet6?/[a-z_]*var|dev/[^>]*|geom/[^>]*|cam/[^>]*|libusb|libprocstat|devstat|libxo/xo|libcasper)\.h>' \
	    "$src/$d" --include='*.[ch]' --include='*.cc' 2>/dev/null |
	    sed -E 's/#include <//; s/\.h>//' | sort -u | tr '\n' ' ')
	def=no
	grep -qx "$d" "$obj/default.txt" && def=yes
	n=$(find "$obj/survey-obj$src/$d" -type f -perm -u+x 2>/dev/null |
	    xargs file 2>/dev/null | grep -c -E 'ELF|Mach-O' || true)
	log=$obj/survey/$(echo "$d" | tr / _).log
	if [ "$rc" -eq 0 ] && [ "$n" -gt 0 ]; then
		b=ok; c=
	elif [ "$rc" -eq 0 ]; then
		b=script; c=
	else
		b=fail; c=$(cause "$log")
	fi
	line=$(printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s' "$d" "$def" "$f" \
	    "$imp" "$lic" "$kh" "$b" "$c" | sed 's/ *	/	/g; s/ *$//')
	if [ -n "$classes" ]; then
		cl=$(awk -F '\t' -v d="$d" '$1 == d { print $2 "\t" $3 }' \
		    "$classes")
		[ -n "$cl" ] || cl="?	"
		line="$line	$cl"
	fi
	printf '%s\n' "$line"
done
} > "$out"

echo "survey: $(awk -F '\t' '$10 == "ok"' "$out" | wc -l | tr -d ' ') ok," \
    "$(awk -F '\t' '$10 == "script"' "$out" | wc -l | tr -d ' ') scripts," \
    "$(awk -F '\t' '$10 == "fail"' "$out" | wc -l | tr -d ' ') failed;" \
    "see $out"
