#pragma once
#include "Fizika.h"

class UTexture2D;
class UMaterialInterface;
class UPhysicalMaterial;
class UStaticMesh;

/// Hazırlıq mərhələləri. Mənbə: Godot layihəsinin `oyun` qovluğu.
namespace Hazirliq {
extern FString Menbe; ///< .../taktiki_oyun/oyun

// Teksturlar.cpp
void Teksturlar();
void Planlar();
UTexture2D *Tekstur(const FString &Ad); ///< /Game/Tekstur/<Ad>

// Materiallar.cpp
void Materiallar();
UPhysicalMaterial *FizMat(EMat M);
UMaterialInterface *Mat(const FString &Ad); ///< /Game/Material/<Ad>

// Modeller.cpp
void Modeller();
void Tebiet();   ///< yalnız ağac, kol və qayalar
void Bayraq();
void Silahlar(); ///< Silahlar*.cpp: kodla qurulan silah modelləri
bool Esgerler();
bool BedenFizikasi(); ///< Beden.cpp: zərbə zonaları və reqdoll oynaqları
bool Mocap();         ///< Mocap.cpp: mühərrikdəki aktyor hərəkəti yazıları -> /Game/Mocap
bool OzGovdeler(); ///< OzGovde.cpp: aşağı baxanda görünən başsız, qolsuz gövdə
void Sesler();
void SesIdxal(const TArray<FString> &F); ///< wav faylları -> /Game/Ses
void Texnika(); ///< TexnikaModel.cpp: tank, PDM, helikopter, təyyarə, paraşüt və onların səsləri
UStaticMesh *Model(const FString &Ad); ///< /Game/Model/<Ad>

// XeriteQur.cpp
void Xerite(const FString &Ad); ///< Baza, Kend, Korpu, Susa
} // namespace Hazirliq
