#!/bin/bash
# Oyunçuya güllə dəyəndən sonra hərəkət, atəş və sarğı işləyirmi: 10 hal, 3 oyun eyni vaxtda, şəkilsiz (təxminən 1 dəqiqə). Nəticə: log/zerbe.log
D=/media/tural/D/UnrealLayihe; OYUN=$D/oyna.sh; [ -n "$PAKET" ] && OYUN=$D/basla.sh # PAKET=1: hazır paketlə
bir() { timeout 110 $OYUN -nullrhi -nosound -Sinaq=zerbe -Ssenari=${S:-susa} -Ilk=$1 -Son=$2 -Qovluq=$D/Taktiki/Saved/Sinaq/zp_$1 ${PAKET:+-UserDir=$D/Taktiki/Saved/Sinaq/zp_$1/u} -Sekilsiz -unattended -stdout -FullStdOutLogOutput > $D/log/zerbe_$1.log 2>&1; }
bir 0 2 & sleep 2; bir 3 5 & sleep 2; bir 6 9 & wait
grep -ahE "ZƏRBƏ|Fatal|Assertion|Həlak" $D/log/zerbe_[036].log | sed 's/.*Display: //' > $D/log/zerbe.log
echo "səhv: $(grep -c SƏHV $D/log/zerbe.log), bitən: $(grep -c nəticə $D/log/zerbe.log)/3" >> $D/log/zerbe.log
