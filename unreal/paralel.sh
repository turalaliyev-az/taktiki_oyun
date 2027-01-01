#!/bin/bash
# Əməliyyatların məntiqini şəkilsiz, eyni vaxtda yoxlayır. İstifadə: ./paralel.sh <saniyə> <ssenari> [<ssenari> ...] (ən çoxu 3-ü birdən, hamısı botla və ölməz oyunçu ilə)
# CELD=1: oyun vaxtı sabit addımla, kompüterin gücü çatdığı qədər sürətlə gedir (uzun döyüşü tez yoxlamaq üçün)
# Nəticə: log/par_<ssenari>.log, yekun: log/paralel.log. Arxa planda: systemd vahidi "paralel"
D=/media/tural/D/UnrealLayihe
if [ "$1" != --icra ]; then
	systemctl --user reset-failed paralel 2>/dev/null; : > $D/log/paralel.log
	exec systemd-run --user --unit=paralel --collect -p WorkingDirectory=$D -p Nice=5 -E DISPLAY=$DISPLAY -E XAUTHORITY=$XAUTHORITY -E XDG_RUNTIME_DIR=$XDG_RUNTIME_DIR $D/paralel.sh --icra "$@"
fi
M=$2; shift 2
bir() {
	timeout $((M+90)) $D/oyna.sh -nullrhi -nosound -Sinaq=doyus -Muddet=$M -Ssenari=$1 -Olmez ${CELD:+-benchmark -fps=30} -unattended -stdout -FullStdOutLogOutput > $D/log/par_$1.log 2>&1
	echo "$1: $(grep -a 'SINAQ nəticə' $D/log/par_$1.log | sed 's/.*nəticə //')  ilişmə $(grep -ac İLİŞDİ $D/log/par_$1.log)" >> $D/log/paralel.log
}
for S in "$@"; do while [ $(jobs -r | wc -l) -ge 3 ]; do sleep 1; done; bir $S & sleep 4; done
wait; echo BITDI >> $D/log/paralel.log
