#!/bin/bash
# Mühərriksiz açılan müstəqil oyun hazırlayır. İstifadə: ./paketle.sh [Development|Shipping]
# Development (susmaya görə): paket/Linux, jurnal yazır, xətanı tapmaq olur. ./basla.sh bunu açır
# Shipping: buraxilis/Linux, jurnalsız, başqasına vermək üçün
D=/media/tural/D/UnrealLayihe; UE=/media/tural/D/UnrealEngine/Linux_Unreal_Engine_5.9.0
N=${1:-Development}; Y=paket; [ "$N" = Shipping ] && Y=buraxilis
exec "$UE/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun -project="$D/Taktiki/Taktiki.uproject" -noP4 -platform=Linux -clientconfig=$N -build -cook -stage -pak -iostore -compressed -package -archive -archivedirectory="$D/$Y" -utf8output -unattended "${@:2}"
