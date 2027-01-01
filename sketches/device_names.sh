#!/bin/bash
# SPDX-License-Identifier: MPL-2.0
# A function of ours that only the simulator gets (it sits inside #ifdef PLAT_HOST) and the device's code calls: the FM-1's linker refuses it,
# and nothing else before that says so. Reads each sketch as the device build does (no PLAT_HOST); needs no device toolchain.
#   sketches/device_names.sh [SKETCH...]   (from the top; all of them without names; seconds)
set -uo pipefail
cd "$(dirname "$0")/.."
[ $# -gt 0 ] || set -- $(ls sketches/*/core.c | cut -d/ -f2)
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT; bad=0
for s in "$@"; do
    D=$T/$s; mkdir -p "$D"; cp sketches/common/*.[ch] parts/*.h "$D/"
    for n in $(cat "sketches/$s/SCENES" 2>/dev/null); do mkdir -p "$D/$n"; cp sketches/common/*.h sketches/"$n"/*.[ch] "$D/$n/"; done
    cp sketches/"$s"/*.[ch] "$D/"
    missing=$(LC_ALL=C ${CC:-cc} -fsyntax-only -std=gnu99 -Wimplicit-function-declaration -Ifm1-base/include -Ifm1-base/lib -I"$D" "$D/app.c" 2>&1 \
        | grep -oE "(implicit declaration of|undeclared) function '[a-z_0-9]+'" | grep -oE "'[^']+'" | tr -d "'" | sort -u)
    for f in $missing; do      # the platform's own functions aren't known here either: only ours count, and a static one (the rest link from core.c)
        at=$(grep -rnE "^static (inline )?[a-z_0-9]+ \**$f\(.*[^;]$" "$D" | head -1)
        [ -n "$at" ] && { echo "$s: $f() is called on the FM-1 and only the simulator has it (${at#"$D"/})"; bad=1; }
    done
done
[ $bad = 0 ] && echo "nothing the FM-1 calls is the simulator's alone: ok"
exit $bad
