#!/bin/bash
# Tüstü, partlayış və yanğın şəkillərini yenidən hesablayır (cpp/alet/tustu_bisir.cpp -> oyun/tekstur/fx). Bir neçə dəqiqə çəkir.
# ./tustu.sh [partlayis|torpaq|bulud|yanma]
set -e; cd "$(dirname "$0")"; mkdir -p cpp/build
g++ -std=c++20 -O3 -march=native -ffast-math -fopenmp cpp/alet/tustu_bisir.cpp -o cpp/build/tustu_bisir -lz
exec cpp/build/tustu_bisir "${TUSTU_QOVLUQ:-oyun/tekstur/fx}" "${1:-hamisi}"
