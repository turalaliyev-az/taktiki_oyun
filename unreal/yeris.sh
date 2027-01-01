#!/bin/bash
# Əsgərin hərəkətləri: seriya şəkil və ayağın yerdə sürüşməsi. İstifadə: ./yeris.sh [yan|on|arxa] [əlavə açarlar, məs. -Hal=yan_sag]. Nəticə: log/yeris_<tərəf>.log, şəkillər Saved/Sinaq/yeris
D=/media/tural/D/UnrealLayihe; Y=${1:-yan}; shift
timeout 170 $D/oyna.sh -RenderOffscreen -windowed -ResX=480 -ResY=600 -nosound -Sinaq=yeris -Yer=$Y -Ssenari=${S:-simsek} -Qovluq=$D/Taktiki/Saved/Sinaq -unattended -nopause -stdout -FullStdOutLogOutput "$@" > $D/log/yeris_$Y.log 2>&1
grep -ah "YERİŞ" $D/log/yeris_$Y.log | sed 's/.*Display: //'
