#!/bin/bash
# Hazır oyunu (paket/Linux) başladır. Mühərrik lazım deyil
D=$(dirname "$(readlink -f "$0")")
[ -x "$D/paket/Linux/Taktiki.sh" ] || { echo "Paket yoxdur. Əvvəlcə: ./paketle.sh"; exit 1; }
# sistem NVIDIA sürücüsünü yeniləyib, amma kompüter söndürülüb-yandırılmayıb: nüvədə köhnə sürücü qalır və heç bir 3D oyun açılmır
YUKLU=$(cat /sys/module/nvidia/version 2>/dev/null); DISKDE=$(ls /usr/lib/x86_64-linux-gnu/libnvidia-glcore.so.* 2>/dev/null | head -1 | sed 's/.*\.so\.//')
if [ -n "$YUKLU" ] && [ -n "$DISKDE" ] && [ "$YUKLU" != "$DISKDE" ]; then
	M="NVIDIA sürücüsü yenilənib ($YUKLU → $DISKDE). Oyunun açılması üçün kompüteri söndürüb-yandır."
	echo "$M" >&2
	[ -n "$DISPLAY$WAYLAND_DISPLAY" ] && [[ " $* " != *" -unattended "* ]] && command -v zenity >/dev/null && zenity --warning --title="Taktiki Oyun" --width=420 --text="$M" 2>/dev/null
	exit 1
fi
export __NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia __VK_LAYER_NV_optimus=NVIDIA_only
[ -d /media/tural/D/UnrealKes ] && export __GL_SHADER_DISK_CACHE_PATH=/media/tural/D/UnrealKes/nvidia __GL_SHADER_DISK_CACHE_SKIP_CLEANUP=1
exec prlimit --core=1 "$D/paket/Linux/Taktiki.sh" "$@"
