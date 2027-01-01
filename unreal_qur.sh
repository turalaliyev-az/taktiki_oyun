#!/bin/bash
# Epic-in saytından yüklənmiş Unreal Engine arxivini açır və redaktoru başladır.
# İstifadə: ./unreal_qur.sh [arxivin yolu]   (yol verilməsə, ~/Downloads qovluğunda və qoşulmuş disklərdə axtarır)
#           YALNIZ_AC=1 ./unreal_qur.sh      (yalnız açır, redaktoru başlatmır)
# Arxiv: https://www.unrealengine.com/linux  (Epic hesabı ilə daxil olmaq lazımdır)
# Sistem diski boş qalsın deyə əvvəlcə qoşulmuş disklərə (/media/$USER/*) açılır, ev qovluğu son seçimdir.
# Unreal-ın keşi də ~/.config/Epic keçidi ilə həmin diskdədir. Layihə: unreal/Taktiki
set -e
A="${1:-$(ls -t "$HOME"/Downloads/Linux_Unreal_Engine_*.zip "$HOME"/Linux_Unreal_Engine_*.zip /media/"$USER"/*/Linux_Unreal_Engine_*.zip 2>/dev/null | head -1 || true)}"
AD="$(basename "${A:-yox}" .zip)"; E=Engine/Binaries/Linux/UnrealEditor; H=
for d in "$HOME/UnrealEngine" /media/"$USER"/*/UnrealEngine; do # artıq açılıbsa
	for q in "$d"/*/; do [ -x "$q$E" ] && [ -f "$q.tam" ] && { [ "$AD" = yox ] || [ "$(basename "$q")" = "$AD" ]; } && H="${q%/}"; done
done
if [ -z "$H" ]; then
	[ -f "$A" ] || { echo "Linux_Unreal_Engine_*.zip arxivi tapılmadı (~/Downloads və qoşulmuş disklər)"; echo "Əvvəlcə https://www.unrealengine.com/linux səhifəsindən yükləyin."; exit 1; }
	echo "Arxiv oxunur: $A"
	L=$(unzip -l "$A" | tail -1 | awk '{print $1}')
	[[ "$L" =~ ^[0-9]+$ ]] || { echo "Arxiv oxunmur, yükləmə yarımçıq ola bilər."; exit 1; }
	for d in /media/"$USER"/* "$(dirname "$A")" "$HOME"; do
		[ -w "$d" ] || continue
		B=$(df --output=avail -B1 "$d" | tail -1); echo "$d: boş $((B / 1000000000)) GB, lazım $((L / 1000000000)) + 25 GB ehtiyat"
		[ "$B" -gt $((L + 25000000000)) ] && { H="$d/UnrealEngine/$AD"; break; }
	done
	[ -n "$H" ] || { echo "Heç bir diskdə yer çatmır."; exit 1; }
	[ -e "$H" ] && { echo "$H artıq var, amma tam deyil. Baxıb özünüz silin, sonra yenidən başladın."; exit 1; }
	echo "Açılır: $H"; mkdir -p "$H"
	# unzip bir nüvə işlədir, ona görə böyük hissələr ayrı proseslərdə açılır; sonuncu ikisi qalan hər şeyi götürür
	mkdir -p "$H/Engine/Plugins" "$H/Engine/Binaries"
	HS=("Engine/Binaries/Linux/*" "Engine/Plugins/Experimental/*" "Engine/Plugins/MetaHuman/*" "Engine/Intermediate/* Engine/Plugins/VirtualProduction/*"
		"Engine/Source/* Engine/Extras/*" "Engine/Plugins/Runtime/* Engine/Plugins/Animation/*" "Engine/Binaries/ThirdParty/* Engine/Binaries/DotNET/*")
	set -f; PID=() # naxışlar unzip üçündür, bash onları açmamalıdır
	for h in "${HS[@]}"; do unzip -q "$A" $h -d "$H" & PID+=($!); done
	unzip -q "$A" "Engine/Plugins/*" -x ${HS[*]} -d "$H" & PID+=($!)
	unzip -q "$A" -x "Engine/Plugins/*" ${HS[*]} -d "$H" & PID+=($!)
	set +f; X=0
	for q in "${PID[@]}"; do wait "$q" || { k=$?; [ $k = 11 ] || X=$k; }; done # 11: bu versiyada belə qovluq yoxdur
	[ $X = 0 ] || { echo "Arxiv tam açılmadı (unzip kodu $X)."; exit 1; }
	N=$(unzip -Z1 "$A" | grep -vc '/$'); M=$(find "$H" ! -type d | wc -l)
	[ "$N" = "$M" ] || { echo "Fayl sayı düz gəlmir: arxivdə $N, diskdə $M"; exit 1; }
	[ -f "$H/$E" ] || { echo "UnrealEditor tapılmadı: $H"; exit 1; }
	touch "$H/.tam"
fi
echo "Hazırdır: $H"
[ -n "$YALNIZ_AC" ] && exit 0
export __NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia __VK_LAYER_NV_optimus=NVIDIA_only
P="$(cd "$(dirname "$0")" && pwd)/unreal/Taktiki/Taktiki.uproject"
[ -f "$P" ] && exec "$H/$E" "$P"
exec "$H/$E"
