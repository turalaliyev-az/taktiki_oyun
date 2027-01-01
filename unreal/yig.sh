#!/bin/bash
# Unreal layihəsini yığır. İstifadə: ./yig.sh [Editor|Oyun]
UE="/media/tural/D/UnrealEngine/Linux_Unreal_Engine_5.9.0"; P="/media/tural/D/UnrealLayihe/Taktiki/Taktiki.uproject"
T=TaktikiEditor; [ "$1" = Oyun ] && T=Taktiki
exec "$UE/Engine/Build/BatchFiles/Linux/Build.sh" $T Linux Development -Project="$P" -WaitMutex "${@:2}"
