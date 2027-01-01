#!/bin/bash
# cut.sh-i arxa planda işlədir (vahid: cut). Açarlar cut.sh ilə eynidir, KOR dəyişəni də keçir
D=/media/tural/D/UnrealLayihe; rm -f $D/log/cut_server.log $D/log/cut_musteri.log
systemctl --user reset-failed cut 2>/dev/null
exec systemd-run --user --unit=cut --collect -p WorkingDirectory=$D -E KOR=${KOR:-server} -E PAKET=$PAKET -E SS=${SS:-doyus} -E SM=${SM:-doyus} -E DISPLAY=$DISPLAY -E XAUTHORITY=$XAUTHORITY -E WAYLAND_DISPLAY=$WAYLAND_DISPLAY -E XDG_RUNTIME_DIR=$XDG_RUNTIME_DIR $D/cut.sh "$@"
