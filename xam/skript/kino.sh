#!/bin/bash
# kino.sh <ad> <fps> <arg...> ; çıxış k/<ad>.avi
S="${SINAQ_QOVLUQ:-/tmp/taktiki_kino}"; mkdir -p "$S/k"; cd "$(dirname "$0")/../../oyun"; ad=$1; f=$2; shift 2
export __NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia
timeout 100 ../muherrik/godot --path . --windowed --resolution 1600x900 --write-movie $S/k/$ad.avi --fixed-fps $f --disable-vsync -- "$@" > $S/k/$ad.txt 2>&1
grep -E "ERROR|Naməlum|VAXT BİTDİ" $S/k/$ad.txt | sort | uniq -c | sort -rn | head -8
