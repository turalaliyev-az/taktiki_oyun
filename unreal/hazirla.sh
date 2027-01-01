#!/bin/bash
# Oyun fayllarını (tekstura, material, model, əsgər, səs, xəritə) Godot layihəsindən hazırlayır.
# İstifadə: ./hazirla.sh [tekstur,material,model,esger,ses,xerite]
UE=/media/tural/D/UnrealEngine/Linux_Unreal_Engine_5.9.0
exec "$UE/Engine/Binaries/Linux/UnrealEditor-Cmd" /media/tural/D/UnrealLayihe/Taktiki/Taktiki.uproject -run=Hazirla -Menbe=/home/tural/taktiki_oyun/oyun ${1:+-Is=$1} -unattended -nopause -nosplash -AllowCommandletRendering -notraceserver "${@:2}" -stdout -FullStdOutLogOutput
