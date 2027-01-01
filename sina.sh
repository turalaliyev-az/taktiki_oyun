#!/bin/bash
# Avtomatik sınaq: ./sina.sh [cedvel|fizika|h0|h1|h2|h3|foto ...]   (boş = cedvel fizika h1 h2)
# Çıxış kodu: hamısı keçdisə 0, biri keçmədisə 1
cd "$(dirname "$0")"; ./qur.sh || exit 1
cd oyun; O="${SINAQ_QOVLUQ:-$(mktemp -d)}"; mkdir -p "$O/foto"
G="../muherrik/godot --log-file $O/jurnal.log" # oyunçunun öz jurnalları (user://logs) sınaqlarla dolmasın
timeout 60 $G --headless --path . --import > "$O/import.txt" 2>&1 || { cat "$O/import.txt"; exit 1; }
[ $# = 0 ] && set -- cedvel fizika h1 h2
P="--disable-vsync --windowed --resolution 1600x900"; B="--headless --fixed-fps 60"
declare -A IS; export __NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia
for t in "$@"; do case $t in
	cedvel) timeout 30 $G --headless --path . res://test/cedvel.tscn > "$O/$t.txt" 2>&1 & ;;
	foto) timeout 80 $G --path . $P -- foto "$O/foto" > "$O/$t.txt" 2>&1 & ;;
	hava_*) timeout 60 $G --path . $P -- gorunus "$O/foto" hava hava=${t:5} > "$O/$t.txt" 2>&1 & ;;
	gece_sekil) timeout 60 $G --path . $P -- gorunus "$O/foto" gece hava=4 > "$O/$t.txt" 2>&1 & ;;
	ilk_*) timeout 60 $G --path . $P -- gorunus "$O/foto" ilk hava=${t:4} > "$O/$t.txt" 2>&1 & ;;
	effekt_*) timeout 60 $G --path . $P -- gorunus "$O/foto" effekt hava=${t:7} > "$O/$t.txt" 2>&1 & ;;
	qol|esger|olum|muhit) timeout 60 $G --path . $P -- gorunus "$O/foto" $t > "$O/$t.txt" 2>&1 & ;;
	deste) timeout 40 $G --path . $P -- deste "$O/foto" > "$O/$t.txt" 2>&1 & ;;
	h?n?) timeout 90 $G $B --path . -- hucum ${t:1:1} hava=${t:3} > "$O/$t.txt" 2>&1 & ;;
	h?) timeout 90 $G $B --path . -- hucum ${t:1} > "$O/$t.txt" 2>&1 & ;;
	beyin_*|seri_*|donma_*) timeout 90 $G $B --path . -- ${t//_/ } > "$O/$t.txt" 2>&1 & ;;
	*) timeout 90 $G $B --path . -- $t > "$O/$t.txt" 2>&1 & ;;
esac; IS[$t]=$!; done
n=0; declare -A KOD; for t in "$@"; do wait ${IS[$t]}; KOD[$t]=$?; [ ${KOD[$t]} = 0 ] || n=1; done
for t in "$@"; do echo "=== $t (çıxış ${KOD[$t]})"; grep -vE "^$|Godot Engine|Vulkan" "$O/$t.txt" | cut -c1-${EN:-210} | awk '!s[$0]++' | head -${SAY:-40}; done
[ -n "$(ls "$O/foto")" ] && echo "Şəkillər: $O/foto"
exit $n
