#!/bin/bash
# Avtomatik sınaq: ./sina.sh [fizika|h0|h1|h2|h3|foto ...]   (boş = fizika h1 h2)
cd "$(dirname "$0")/oyun"; G=../muherrik/godot; O="${SINAQ_QOVLUQ:-$(mktemp -d)}"; mkdir -p "$O/foto"
X=$( { timeout 60 $G --headless --path . --import; timeout 20 $G --headless --path . -- yoxla; } 2>&1 | grep -E "Parse Error|Compile Error|at: GDScript" | sort -u)
[ -n "$X" ] && { echo "$X"; exit 1; }
[ $# = 0 ] && set -- cedvel fizika h1 h2
for t in "$@"; do case $t in
	cedvel) timeout 30 $G --headless --path . -s test/fizika.gd > "$O/$t.txt" 2>&1 & ;;
	foto) timeout 80 $G --path . --disable-vsync --windowed --resolution 1600x900 -- foto "$O/foto" > "$O/$t.txt" 2>&1 & ;;
	qol|esger|olum|muhit) __NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia timeout 60 $G --path . --disable-vsync --windowed --resolution 1600x900 -- gorunus "$O/foto" $t > "$O/$t.txt" 2>&1 & ;;
	deste) __NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia timeout 40 $G --path . --disable-vsync --windowed --resolution 1600x900 -- deste "$O/foto" > "$O/$t.txt" 2>&1 & ;;
	h?) timeout 90 $G --headless --path . --fixed-fps 60 -- hucum ${t:1} > "$O/$t.txt" 2>&1 & ;;
	beyin_*|seri_*) timeout 90 $G --headless --path . --fixed-fps 60 -- ${t//_/ } > "$O/$t.txt" 2>&1 & ;;
	*) timeout 90 $G --headless --path . --fixed-fps 60 -- $t > "$O/$t.txt" 2>&1 & ;;
esac; done; wait
for t in "$@"; do echo "=== $t"; grep -vE "^$|Godot Engine|Vulkan" "$O/$t.txt" | cut -c1-${EN:-210} | awk '!s[$0]++' | head -${SAY:-40}; done
