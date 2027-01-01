#!/bin/bash
# Arxa planda: əvvəl hazırlıq mərhələləri ($1), sonra yoxlama ($2: foto|doyus, $3: saniyə). Terminal bağlansa da davam edir.
D=/media/tural/D/UnrealLayihe
systemctl --user reset-failed sinaq 2>/dev/null
exec systemd-run --user --unit=sinaq --collect -p WorkingDirectory=$D -p Nice=2 -E DISPLAY=$DISPLAY -E XAUTHORITY=$XAUTHORITY -E WAYLAND_DISPLAY=$WAYLAND_DISPLAY -E XDG_RUNTIME_DIR=$XDG_RUNTIME_DIR \
	bash -c "rm -f log/sinaq_${2:-foto}.log; if [ '${1:-yox}' != yox ]; then ./hazirla.sh $1 '-LogCmds=LogNavigation Verbose' > log/haz.log 2>&1; fi; ./sina.sh ${2:-foto} ${3:-60} ${*:4}"
