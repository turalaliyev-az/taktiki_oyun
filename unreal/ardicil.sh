#!/bin/bash
# Arxa planda ardıcıl iş: ./ardicil.sh "<mərhələlər|yox> [açarlar]" "<sınaq> <saniyə> [açarlar]" ...
# Hər sınağın jurnalı: log/sinaq_<sınaq>_<ssenari>.log. Yekun: log/ardicil.log
D=/media/tural/D/UnrealLayihe
if [ "$1" = --icra ]; then
	shift; cd "$D"; : > log/ardicil.log
	H=$1; shift
	if [ "${H%% *}" != yox ]; then ./hazirla.sh $H > log/haz.log 2>&1; echo "HAZIRLIQ $?" >> log/ardicil.log; fi
	for X in "$@"; do
		set -- $X; N=$1; S=$(grep -o 'Ssenari=[a-z]*' <<< "$X" | cut -d= -f2)
		./sina.sh $X; mv "log/sinaq_$N.log" "log/sinaq_${N}_$S.log"
		echo "$X: $(tail -1 "log/sinaq_${N}_$S.log")" >> log/ardicil.log
	done
	echo BITDI >> log/ardicil.log; exit
fi
systemctl --user reset-failed sinaq 2>/dev/null
exec systemd-run --user --unit=sinaq --collect -p WorkingDirectory=$D -p Nice=2 -E DISPLAY=$DISPLAY -E XAUTHORITY=$XAUTHORITY -E WAYLAND_DISPLAY=$WAYLAND_DISPLAY -E XDG_RUNTIME_DIR=$XDG_RUNTIME_DIR "$D/ardicil.sh" --icra "$@"
