#!/bin/bash
# Unreal sınaq səhnəsini açır. İstifadə: ./oyna.sh [əlavə açarlar], məsələn: ./oyna.sh -gunduz
UE=/media/tural/D/UnrealEngine/Linux_Unreal_Engine_5.9.0
export __GL_SHADER_DISK_CACHE_PATH=/media/tural/D/UnrealKes/nvidia __GL_SHADER_DISK_CACHE_SKIP_CLEANUP=1 # şeyder keşi də sistem diskində yığılmasın
export __NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia __VK_LAYER_NV_optimus=NVIDIA_only
exec prlimit --core=1 "$UE/Engine/Binaries/Linux/UnrealEditor" /media/tural/D/UnrealLayihe/Taktiki/Taktiki.uproject /Game/Xerite/Baza -game -notraceserver -nosplash "$@"
