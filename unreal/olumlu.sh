#!/bin/bash
# Əsl döyüş, ölümlü oyunçu (bot oynayır, -Olmez yoxdur): yaradan sonra donma olmamalıdır. 2 oyun eyni vaxtda, şəkilsiz. İstifadə: ./olumlu.sh <saniyə> <ssenari>...  Nəticə: log/olumlu.log
D=/media/tural/D/UnrealLayihe; M=$1; shift
for S in "$@"; do timeout $((M+60)) $D/oyna.sh -nullrhi -nosound -Sinaq=doyus -Muddet=$M -Ssenari=$S -unattended -stdout -FullStdOutLogOutput > $D/log/olumlu_$S.log 2>&1 & sleep 2; done; wait
for S in "$@"; do echo "== $S: $(grep -ac 'OYUNÇU YARA' $D/log/olumlu_$S.log) yara"; grep -ahE "ayıl!|ƏMƏLİYYAT .*(UĞUR|MƏĞLUB)|SINAQ nəticə|Fatal" $D/log/olumlu_$S.log | sed 's/.*Display: //'; done > $D/log/olumlu.log
