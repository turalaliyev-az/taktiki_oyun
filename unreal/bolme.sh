#!/bin/bash
# Bölmələrin sınağı. İstifadə: ./bolme.sh <hissələr> [əlavə açarlar]. Hissələr: 1 piyada, 2 artilleriya, 3 reaktiv, 4 Mi-24, 5 Su-25, 6 PUA, 7 qayıdış
# Şəkilsiz, ekran kartı olmadan: SAKIT=1 ./bolme.sh 24
D=/media/tural/D/UnrealLayihe; B=${1:-1234567}; shift
mkdir -p "$D/Taktiki/Saved/Sinaq"
E="-RenderOffscreen -windowed -ResX=${EN:-1600} -ResY=${HUND:-900}"; [ -n "$SAKIT" ] && E="-nullrhi -Sekilsiz"
timeout ${MUDDET:-280} "$D/oyna.sh" $E -Sinaq=bolme -Bolme="$B" -Ssenari=${SSENARI:-qarabag_0} -Qovluq="$D/Taktiki/Saved/Sinaq" -unattended -nopause -nosound -stdout -FullStdOutLogOutput "$@" > "$D/log/bolme_$B.log" 2>&1
echo "CIXIS $?" >> "$D/log/bolme_$B.log"
command grep -a "KEÇİD\|YOXLAMA\|NƏTİCƏ\|HƏDƏF\|BOMBA\|TUŞ\|UÇUŞ\|DƏSTƏ\|SINAĞI\|Su-25 can\|Mi-24 can\|Fatal\|Assert\|CIXIS\|signal" "$D/log/bolme_$B.log" | sed 's/.*Display: //' | cut -c1-200
