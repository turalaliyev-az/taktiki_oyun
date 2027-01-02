#!/bin/bash
# Avtomatik yoxlama. İstifadə: ./sina.sh foto|doyus|olum|giris [saniyə] [əlavə açarlar]. Şəkillər: Taktiki/Saved/Sinaq
D=/media/tural/D/UnrealLayihe; N=${1:-foto}; M=${2:-60}; shift 2
mkdir -p "$D/Taktiki/Saved/Sinaq"
# Sınaq pəncərəsiz işləyir ki, kompüterdə işləyənə mane olmasın. -Pencere: ekranda göstər
E="-RenderOffscreen -windowed -ResX=${EN:-1600} -ResY=${HUND:-900}"; [[ " $* " == *" -TamEkran "* ]] && E="-RenderOffscreen -windowed -ResX=1920 -ResY=1080"
[[ " $* " == *" -Pencere "* ]] && E=${E#-RenderOffscreen }
[ -n "$SAKIT" ] && E="-nullrhi -nosound -Sekilsiz" # ekran kartı olmadan; LOGAD: log faylının adı (eyni vaxtda bir neçə sınaq üçün)
L="$D/log/sinaq_${LOGAD:-$N}.log"
timeout 1500 "$D/oyna.sh" $E -Sinaq="$N" -Muddet="$M" -Qovluq="$D/Taktiki/Saved/Sinaq" -unattended -nopause -stdout -FullStdOutLogOutput "$@" > "$L" 2>&1
echo "CIXIS $?" >> "$L"
