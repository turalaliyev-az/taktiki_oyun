#!/bin/bash
# Oyunu başladır (varsa NVIDIA kartı ilə)
cd "$(dirname "$0")"; export __NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia
exec ./muherrik/godot --path oyun "$@"
