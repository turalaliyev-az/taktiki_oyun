// Xəritələrin yaradılması və saxlanması
#include "XeriteQur.h"
#include "NavMesh/RecastNavMesh.h"

namespace Hazirliq {
void Xerite(const FString &Ad) {
	struct FX { const TCHAR *Ad; void (*Qur)(Xr::FQur &); FVector Bas; FVector2D Merkez, Olcu; double Y = 4, Hun = 48; }; // Bas: x, z, yaw; yol tapma sahəsi: mərkəz, ölçü, hündürlük (m)
	static const FX L[] = {
		{ TEXT("Baza"), Xr::BazaQur, { -3, 46, 0 }, { 0, -36 }, { 150, 200 } },
		{ TEXT("Kend"), Xr::KendQur, { -92, 34, 0 }, { -12, 3 }, { 236, 216 } },
		{ TEXT("Korpu"), Xr::KorpuQur, { -66, -14, 0 }, { -12, -26 }, { 280, 176 } },
		{ TEXT("Susa"), Xr::SusaQur, { -74, 108, 0 }, { 0, -9 }, { 190, 258 }, -14, 76 },
		{ TEXT("Qarabag"), Xr::QarabagQur, { 0, 0, 0 }, { 0, 0 }, { 1420, 1420 }, 0, 1100 },
	};
	const FX *X = nullptr;
	for (const FX &K : L)
		if (Ad == K.Ad) X = &K;
	if (!X) {
		UE_LOG(LogTaktiki, Error, TEXT("Belə xəritə yoxdur: %s"), *Ad);
		return;
	}
	UWorld *W = UEditorLoadingAndSavingUtils::NewBlankMap(false);
	if (!W) {
		UE_LOG(LogTaktiki, Error, TEXT("Yeni xəritə yaradılmadı"));
		return;
	}
	W->GetWorldSettings()->bForceNoPrecomputedLighting = true;
	Xr::FQur Q;
	Q.W = W;
	Q.XrAd = Ad;
	X->Qur(Q);
	AMuhit *M = W->SpawnActor<AMuhit>();
	M->Kure->SetStaticMesh(Model(TEXT("goy")));
	M->SetActorLabel(TEXT("Muhit"));
	M->SuY = Q.SuY;
	W->SpawnActor<APlayerStart>(GV(X->Bas.X, Xr::Yer(X->Bas.X, X->Bas.Y) + 1.2, X->Bas.Y), FRotator(0, -90, 0));

	// yol tapma sahəsi: baza və dövrə vuran əsgərlərin marşrutu
	ANavMeshBoundsVolume *V = W->SpawnActor<ANavMeshBoundsVolume>(GV(X->Merkez.X, X->Y, X->Merkez.Y), FRotator::ZeroRotator);
	auto *Kb = NewObject<UCubeBuilder>();
	Kb->X = float(X->Olcu.X * METR);
	Kb->Y = float(X->Olcu.Y * METR);
	Kb->Z = float(X->Hun * METR);
	UActorFactory::CreateBrushForVolumeActor(V, Kb);
	V->PostEditChange();
	// mesh-lərin toqquşma forması hazır olmayınca naviqasiya onları qeydiyyata almır
	FAssetCompilingManager::Get().FinishAllCompilation();
	if (!FNavigationSystem::GetCurrent<UNavigationSystemV1>(W)) FNavigationSystem::AddNavigationSystemToWorld(*W, FNavigationSystemRunMode::EditorMode);
	if (auto *N = FNavigationSystem::GetCurrent<UNavigationSystemV1>(W)) {
		if (Ad == TEXT("Qarabag")) { // böyük sahə: iri xana, iri parça; tor oyunda qurulur
			auto *Rc = Cast<ARecastNavMesh>(N->GetDefaultNavDataInstance(FNavigationSystem::Create));
			if (Rc) {
				for (uint8 I = 0; I < uint8(ENavigationDataResolution::MAX); I++) Rc->SetCellSize(ENavigationDataResolution(I), 24), Rc->SetCellHeight(ENavigationDataResolution(I), 12);
				Rc->TileSizeUU = 3072;
			} else UE_LOG(LogTaktiki, Error, TEXT("Qarabağ: yol toru aktoru yoxdur"));
		}
		N->OnNavigationBoundsUpdated(V);
		N->RemoveNavigationBuildLock(uint8(~0), UNavigationSystemV1::ELockRemovalRebuildAction::NoRebuild);
		for (int32 I = 0; I < 3; I++) N->Tick(.1f);
		N->Build();
		UE_LOG(LogTaktiki, Display, TEXT("yol şəbəkəsi: %s"), N->GetDefaultNavDataInstance() ? *N->GetDefaultNavDataInstance()->GetName() : TEXT("YOXDUR"));
	} else UE_LOG(LogTaktiki, Error, TEXT("Naviqasiya sistemi yoxdur"));
	const bool b = UEditorLoadingAndSavingUtils::SaveMap(W, TEXT("/Game/Xerite/") + Ad);
	UE_LOG(LogTaktiki, Display, TEXT("xəritə %s: %d obyekt, %d mesh, saxlandı: %d"), *Ad, Q.Say, Q.Anbar.Num(), b);
}
} // namespace Hazirliq
