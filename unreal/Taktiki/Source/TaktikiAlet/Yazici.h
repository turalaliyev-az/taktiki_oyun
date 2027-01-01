#pragma once
#include "Umumi.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

/// Layihə fayllarının (.uasset) yaradılması və saxlanması
namespace Yazici {
template <class T> T *Yeni(const FString &Yol) {
	UPackage *P = CreatePackage(*Yol);
	P->FullyLoad();
	const FString Ad = FPackageName::GetLongPackageAssetName(Yol);
	if (T *Kohne = FindObject<T>(P, *Ad)) {
		// eyni ad altında yenidən qurulur: köhnə obyekt kənara qoyulur ki, istinadlar qarışmasın
		Kohne->Rename(nullptr, GetTransientPackage(), REN_DontCreateRedirectors | REN_NonTransactional);
	}
	return NewObject<T>(P, *Ad, RF_Public | RF_Standalone);
}
inline bool Saxla(UObject *O) {
	UPackage *P = O->GetOutermost();
	P->MarkPackageDirty();
	FAssetRegistryModule::AssetCreated(O);
	const FString F = FPackageName::LongPackageNameToFilename(P->GetName(), FPackageName::GetAssetPackageExtension());
	FSavePackageArgs A;
	A.TopLevelFlags = RF_Public | RF_Standalone;
	A.SaveFlags = SAVE_NoError;
	const bool b = UPackage::SavePackage(P, O, *F, A);
	if (!b) UE_LOG(LogTaktiki, Error, TEXT("Saxlanmadı: %s"), *F);
	return b;
}
} // namespace Yazici
