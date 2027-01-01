#!/bin/bash
# Qarabağ dünyasının açıq mənbələrini yükləyir: SRTM relyef (NASA, ictimai), ESA WorldCover örtük (CC BY 4.0), OpenStreetMap (ODbL). Hamısı yuk/ qovluğuna
cd "$(dirname "$(readlink -f "$0")")/yuk" || exit 1
al() { [ -s "$2" ] || { curl -sfL --retry 3 -m 900 -o "$2.yarim" "$1" && mv "$2.yarim" "$2"; } && echo "hazır: $2" || echo "ALINMADI: $2"; }
for N in 38 39 40; do for E in 45 46 47; do al "https://s3.amazonaws.com/elevation-tiles-prod/skadi/N$N/N${N}E0$E.hgt.gz" "N${N}E0$E.hgt.gz" & done; wait; done
al https://esa-worldcover.s3.amazonaws.com/v200/2021/map/ESA_WorldCover_10m_2021_v200_N39E045_Map.tif ortuk_N39.tif &
al https://esa-worldcover.s3.amazonaws.com/v200/2021/map/ESA_WorldCover_10m_2021_v200_N36E045_Map.tif ortuk_N36.tif &
al https://download.geofabrik.de/asia/azerbaijan-latest.osm.pbf osm.pbf &
wait
echo BITDI
