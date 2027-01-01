#!/bin/bash
# C++ kodunu yığır (cpp/src -> oyun/bin/libtaktiki.so). Lazımdır: cmake, ninja, g++ (C++20)
set -e; cd "$(dirname "$0")"
[ -f cpp/build/build.ninja ] || cmake -S cpp -B cpp/build -G Ninja > /dev/null
ninja -C cpp/build --quiet taktiki
# Godot 4.8 genişlənməni ilk dəfə --import zamanı tapanda çıxışda çökür, siyahı əvvəlcədən yazılır
mkdir -p oyun/.godot; echo "res://taktiki.gdextension" > oyun/.godot/extension_list.cfg
