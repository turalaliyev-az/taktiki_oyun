#!/bin/bash
# Paketin kadr sürəti, pəncərəsiz 1920x1080: ./fps.sh <saniyə> "<ssenari> <keyfiyyət 0-3> <daxili %>" ... Yekun: log/fps.log
D=/media/tural/D/UnrealLayihe; M=$1; shift; : > $D/log/fps.log
for X in "$@"; do set -- $X; R=; [[ $1 == m_* ]] && R=-Rejim=2
	timeout $((M+60)) $D/basla.sh -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -Sinaq=doyus -UserDir=$D/Taktiki/Saved/Sinaq/fps_u -Muddet=$M -Ssenari=$1 -Keyfiyyet=$2 -Miqyas=$3 $R -Olmez -Sekilsiz -unattended -stdout -FullStdOutLogOutput > $D/log/fps_son.log 2>&1
	echo "$1 k$2 $3%: $(grep -a 'SINAQ doyus' $D/log/fps_son.log | sed 's/.*doyus: //')  gecikmə $(grep -ac GECİKMƏ $D/log/fps_son.log)" | tee -a $D/log/fps.log
done
