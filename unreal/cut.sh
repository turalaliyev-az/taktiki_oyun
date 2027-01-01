#!/bin/bash
# İki kompüterin əvəzinə iki proqram: biri otaq açır, o biri qoşulur. İstifadə: ./cut.sh <saniyə> <ssenari> <rejim 1|2> [əlavə açarlar]
# KOR=server (susmaya görə) və ya KOR=musteri: o tərəf şəkilsiz işləyir, çünki 6 GB qrafik yaddaş iki oyuna çatmır
# Jurnallar: log/cut_server.log, log/cut_musteri.log. Şəkillər: Saved/Sinaq/doyus_s_* və doyus_m_*
D=/media/tural/D/UnrealLayihe; M=$1; S=$2; R=$3; shift 3
OYUN=$D/oyna.sh; [ -n "$PAKET" ] && OYUN=$D/basla.sh # PAKET=1: hazır paketlə yoxla
KOR=${KOR:-server}; KS=; KM=; [ $KOR = server ] && KS=-nullrhi; [ $KOR = musteri ] && KM=-nullrhi
U="-RenderOffscreen -windowed -ResX=960 -ResY=540 -Sinaq=doyus -Qovluq=$D/Taktiki/Saved/Sinaq -unattended -nopause -stdout -FullStdOutLogOutput"
timeout 400 "$OYUN" $U $KS -Muddet=$((M+25)) -Ssenari=$S -Rejim=$R -Ad=Server "$@" > "$D/log/cut_server.log" 2>&1 & A=$!
for I in $(seq 120); do grep -q "ŞƏBƏKƏ server" "$D/log/cut_server.log" && break; kill -0 $A 2>/dev/null || break; sleep 1; done
timeout 300 "$OYUN" $U $KM -Muddet=$M -Qosul=127.0.0.1 -Ad=Dost "$@" > "$D/log/cut_musteri.log" 2>&1; echo "MUSTERI $?" >> "$D/log/cut_musteri.log"
wait $A; echo "SERVER $?" >> "$D/log/cut_server.log"
