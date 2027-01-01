#!/bin/bash
# Hazır oyunu (paket/Linux) başladır. Mühərrik lazım deyil
D=$(dirname "$(readlink -f "$0")")
[ -x "$D/paket/Linux/Taktiki.sh" ] || { echo "Paket yoxdur. Əvvəlcə: ./paketle.sh"; exit 1; }
export __NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia __VK_LAYER_NV_optimus=NVIDIA_only
[ -d /media/tural/D/UnrealKes ] && export __GL_SHADER_DISK_CACHE_PATH=/media/tural/D/UnrealKes/nvidia __GL_SHADER_DISK_CACHE_SKIP_CLEANUP=1
exec prlimit --core=1 "$D/paket/Linux/Taktiki.sh" "$@"
