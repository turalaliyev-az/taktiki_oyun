#!/bin/bash
# İnternet otağının sınağı: bir proqram otaq açıb kod alır, o biri həmin kodla (kanal və birbaşa UDP) qoşulur. Hər ikisi görüntüsüzdür
# İstifadə: ./internet.sh <saniyə> <ssenari> <rejim 1|2> [-KanalRele: birbaşa yol bağlanır, oyun yalnız kanal ilə gedir]
# YERLI=29990: Cloudflare olmadan, kanal kompüterin içindən. PAKET=1: hazır paketlə. Jurnallar: log/net_ev.log, log/net_dost.log
D=/media/tural/D/UnrealLayihe; M=$1; S=$2; R=$3; shift 3
OYUN=$D/oyna.sh
Q=$D/Taktiki/Saved/Sinaq; KF=$D/Taktiki/Saved/Sinaq/kanal_kod.txt; [ -n "$PAKET" ] && OYUN=$D/basla.sh KF=$D/paket/Linux/Taktiki/Saved/Sinaq/kanal_kod.txt; [ -n "$KOD" ] && KF=$KOD; rm -f "$KF"
[ -n "$YERLI" ] && set -- "$@" -KanalYerli=$YERLI
U="-nullrhi -Qovluq=$Q -unattended -nopause -stdout -FullStdOutLogOutput"
timeout 300 "$OYUN" $U -Sinaq=doyus -Muddet=$((M+35)) -Ssenari=$S -Rejim=$R -Ad=Server -KanalEv "$@" > "$D/log/net_ev.log" 2>&1 & A=$!
for I in $(seq 200); do [ -s "$KF" ] && break; kill -0 $A 2>/dev/null || break; sleep .5; done
[ -s "$KF" ] || { echo "KOD ALINMADI"; kill $A; exit 1; }
timeout 200 "$OYUN" $U -Sinaq=doyus -Muddet=$M -Qosul=$(cat "$KF") -Ad=Dost "$@" > "$D/log/net_dost.log" 2>&1; echo "DOST $?" >> "$D/log/net_dost.log"
wait $A; echo "EV $?" >> "$D/log/net_ev.log"
