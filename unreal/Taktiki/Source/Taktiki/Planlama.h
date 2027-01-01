#pragma once
#include "CoreMinimal.h"

class SWidget;
class UTaktikiGi;

/// Planlama otağı: bütün Qarabağın xəritəsi, seçilən yerin üçölçülü görünüşündə qüvvələrin yerləşdirilməsi, planın simulyasiyası
namespace Planlama {
TSharedRef<SWidget> Yarat(UTaktikiGi *Gi);
/// Sınaq üçün: "yer 7", "planla", "hazir?", "oynat", "vaxt 120", "elave 2", "doyus"
FString Emr(const FString &S);
}
