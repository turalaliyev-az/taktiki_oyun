#!/bin/bash
# Termal, lazer, dron, xəritə, topçu və işıq raketi sınağı (əsl düymələrlə). İstifadə: ./cihaz.sh <ssenari>...   Ssenarilər növbə ilə işləyir: iki oyun birdən 6 GB video yaddaşa sığmır.
D=/media/tural/D/UnrealLayihe; mkdir -p "$D/Taktiki/Saved/Sinaq/cihaz"
for S in "$@"; do
	timeout 150 "$D/oyna.sh" -RenderOffscreen -windowed -ResX=1600 -ResY=900 -Sinaq=cihaz -Ssenari="$S" -Qovluq="$D/Taktiki/Saved/Sinaq" -unattended -nopause -stdout -FullStdOutLogOutput > "$D/log/cihaz_$S.log" 2>&1
done
K=0
for S in "$@"; do
	echo "== $S"; L="$D/log/cihaz_$S.log"
	grep -ahE "CİHAZ|LogTaktiki: (Error|Warning)|XƏBƏR|SINAQ cihaz|Fatal|Assertion" "$L" | sed 's/^\[[^]]*\]\[[^]]*\]//; s/LogTaktiki: Display: //' | cut -c1-220
	grep -ahiE "Failed to compile Material|\.ush.*error:" "$L" | cut -c1-260
	grep -qaiE "Failed to compile Material" "$L" && K=1
	grep -qa "CİHAZ nəticə: 0 səhv" "$L" || K=1
	python3 -I "$D/goruntu.py" "$D/Taktiki/Saved/Sinaq/cihaz" "$S" || K=1
done
[ $K = 0 ] && echo "NƏTİCƏ: YAXŞI" || echo "NƏTİCƏ: XƏTA VAR"
exit $K
