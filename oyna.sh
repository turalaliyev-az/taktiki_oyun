#!/bin/bash
# Oyunu başladır (varsa NVIDIA kartı ilə). C++ kodu dəyişibsə, əvvəlcə yığır
cd "$(dirname "$0")"; export __NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia
L=oyun/bin/libtaktiki.so
if [ ! -f $L ] || [ ! -f oyun/.godot/extension_list.cfg ] || [ -n "$(find cpp/src cpp/CMakeLists.txt -newer $L -print -quit)" ]; then ./qur.sh || exit 1; fi
exec ./muherrik/godot --path oyun "$@"
