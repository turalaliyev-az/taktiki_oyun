#!/bin/bash
# Mühərriksiz açılan müstəqil oyun hazırlayır. İstifadə: ./paketle.sh [Development|Shipping]
# Development (susmaya görə): paket/Linux, jurnal yazır, xətanı tapmaq olur. ./basla.sh bunu açır
# Shipping: buraxilis/Linux, jurnalsız, başqasına vermək üçün
D=/media/tural/D/UnrealLayihe; UE=/media/tural/D/UnrealEngine/Linux_Unreal_Engine_5.9.0
N=${1:-Development}; Y=paket; [ "$N" = Shipping ] && Y=buraxilis
"$UE/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun -project="$D/Taktiki/Taktiki.uproject" -noP4 -platform=Linux -clientconfig=$N -build -cook -stage -pak -iostore -compressed -package -archive -archivedirectory="$D/$Y" -utf8output -unattended "${@:2}" | tee "$D/log/paket_son.log"
K=${PIPESTATUS[0]}
# material kompilyasiya olunmayıbsa, oyunda standart material görünür: belə paket hazır sayılmır
if command grep -aiE "Failed to compile Material" "$D/log/paket_son.log" | sort -u | head; command grep -qaiE "Failed to compile Material" "$D/log/paket_son.log"; then echo "XƏTA: material kompilyasiya olunmadı"; exit 3; fi
# internet otağı üçün kanal proqramı oyunun yanında olsun
if [ "$K" = 0 ]; then
	mkdir -p "$D/$Y/Linux/alet"; C=$(command -v cloudflared) && cp -L --remove-destination "$C" "$D/$Y/Linux/alet/cloudflared" && chmod 755 "$D/$Y/Linux/alet/cloudflared" || echo "XƏBƏRDARLIQ: cloudflared yoxdur, internet otağı açılmayacaq"
	cp "$D/dosta/OXU.txt" "$D/$Y/Linux/OXU.txt"; cp "$D/dosta/cloudflared-LICENSE.txt" "$D/$Y/Linux/alet/"
fi
exit "$K"
