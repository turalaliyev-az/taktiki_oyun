#pragma once
#include "CoreMinimal.h"

/// Döyüş ekranının rəngləri (Ekran*.cpp)
namespace EkranReng {
inline const FLinearColor Ag(.86f, .90f, .86f, .92f), Boz(.72f, .78f, .74f, .92f), Qirmizi(1, .30f, .18f, .95f), Yasil(.50f, .95f, .68f, .95f), Kehreba(1, .66f, .20f, .95f), Mavi(.38f, .78f, 1, .95f), Kolge(0, 0, 0, .48f);
inline FLinearColor Sol(FLinearColor C, double A) { C.A *= float(A); return C; }
}
