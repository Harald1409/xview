#!/bin/bash
# Build everything and install it below ci-out/root. Logs go to ci-out/logs.
cd "$(dirname "$0")/.." || exit 1
OUT=$PWD/ci-out
[ -e "$OUT" ] && { echo "$OUT exists already, remove it first"; exit 1; }
mkdir -p "$OUT/logs" "$OUT/examples" "$OUT/exdata"
export OPENWINHOME=/usr/openwin
export IMAKE_EXTRA_INCLUDES=-I/usr/include/tirpc
cd xview-3.2p1.4 || exit 1

for t in libs clients contrib olvwm instlibs instclients instolvwm; do
    echo "== $t"
    # only for installing: the makefiles would add it twice
    [[ $t = inst* ]] && export DESTDIR=$OUT/root
    if ! bash Build-LinuxXView.bash $t > "$OUT/logs/build-$t.log" 2>&1; then
        grep -nE 'error|\*\*\*' "$OUT/logs/build-$t.log" | head -20
        tail -30 "$OUT/logs/build-$t.log"
        echo "FAILED: $t"; exit 1
    fi
done

for f in bin/{clock,cmdtool,olvwm,olwm,props,shelltool,textedit} \
         lib/lib{xview,olgx}.so include/xview/xview.h; do
    [ -s "$OUT/root/usr/openwin/$f" ] || { echo "FAILED: $f is not installed"; exit 1; }
done

find contrib/examples -type f -perm -u+x | while read -r f; do
    file -b "$f" | grep -q ELF && cp "$f" "$OUT/examples/"
done
find contrib/examples -name '*.bm' -exec cp {} "$OUT/exdata/" \;
echo "built for $(uname -m), $(getconf LONG_BIT)-bit, $(ls "$OUT/examples" | wc -l) example programs"
