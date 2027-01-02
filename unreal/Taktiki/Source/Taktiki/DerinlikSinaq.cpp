// Görüntü ilə toqquşmanın uyğunluğu: gözün gördüyü səthlə güllənin dayandığı yer eynidirmi.
// -Sinaq=derinlik -Say=600. Ekran kartı lazımdır (səhnənin dərinliyi oxunur).
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Dunya.h"
#include "Engine/SceneCapture2D.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Esger.h"
#include "Oyuncu.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Silah.h"
#include "Sinaq.h"
#include "TaktikiOyun.h"
#include "UObject/UObjectIterator.h"

void ASinaq::Derinlikler(float Dt) {
	AOyuncu *O = G->Oyuncu();
	if (!O) return;
	struct FSay { int32 N = 0; double Cem = 0; FString Nm; };
	static TMap<FString, FSay> Maneslr, Bosluq; // güllə görünməyən şeyə dəyir; güllə görünən şeydən keçir
	static double Gz = 0;
	static int32 Say = 600, Oldu = 0, Duz = 0, Cehd = 0;
	static TWeakObjectPtr<ASceneCapture2D> Km;
	static UTextureRenderTarget2D *Rt = nullptr;
	static TArray<FVector> Yerler;
	static FRandomStream Rn(21);
	constexpr int32 En_ = 32;
	UWorld *W = GetWorld();
	Gz += Dt;
	if (Gz < (ADunya::Al(this) ? 25 : 6)) return;
	if (!Km.IsValid()) {
		FParse::Value(FCommandLine::Get(), TEXT("-Say="), Say);
		Rt = NewObject<UTextureRenderTarget2D>();
		Rt->AddToRoot();
		Rt->RenderTargetFormat = RTF_RGBA32f;
		Rt->InitAutoFormat(En_, En_);
		Km = W->SpawnActor<ASceneCapture2D>();
		USceneCaptureComponent2D *C = Km->GetCaptureComponent2D();
		C->TextureTarget = Rt;
		C->CaptureSource = SCS_SceneDepth;
		C->bCaptureEveryFrame = C->bCaptureOnMovement = false;
		C->FOVAngle = 1;
		for (ACanli *K : ACanli::Hami(W)) {
			C->HiddenActors.Add(K);
			if (!ADunya::Al(this)) Yerler.Add(K->Ayaq());
		}
		Yerler.Add(O->Ayaq());
	}
	USceneCaptureComponent2D *C = Km->GetCaptureComponent2D();
	FCollisionQueryParams Q(NAME_None, true);
	Q.bReturnPhysicalMaterial = true;
	for (ACanli *K : ACanli::Hami(W)) Q.AddIgnoredActor(K);
	for (int32 I = 0; I < 5 && Oldu < Say && Cehd < Say * 40; I++) {
		Cehd++;
		FVector A = Yerler[Rn.RandHelper(Yerler.Num())] + FVector(Rn.FRandRange(-1, 1), Rn.FRandRange(-1, 1), 0) * (ADunya::Al(this) ? 12000 : 1500);
		FHitResult H;
		if (!W->LineTraceSingleByChannel(H, A + FVector(0, 0, ADunya::Al(this) ? 20000 : 150), A - FVector(0, 0, 30000), KANAL_GULLE, Q) || H.ImpactNormal.Z < .7) continue;
		A = H.ImpactPoint + FVector(0, 0, Rn.FRand() < .6 ? 162 : Rn.FRand() < .5 ? 105 : 45);
		if (W->OverlapAnyTestByChannel(A, FQuat::Identity, KANAL_GULLE, FCollisionShape::MakeSphere(25))) continue;
		const FRotator Ry(Rn.FRandRange(-4, 5), Rn.FRandRange(-180, 180), 0);
		const FVector Y = Ry.Vector();
		double Uz = -1;
		FVector P = A;
		for (int32 J = 0; J < 8; J++) {
			if (!W->LineTraceSingleByChannel(H, P, A + Y * 120000, KANAL_GULLE, Q)) break;
			if (const UPhysicalMaterial *M = H.PhysMaterial.Get(); M && int32(M->SurfaceType) == int32(EMat::Suse) + 1) {
				P = H.ImpactPoint + Y * 2;
				continue;
			}
			Uz = FVector::Dist(A, H.ImpactPoint);
			break;
		}
		C->SetWorldLocationAndRotation(A, Ry);
		C->CaptureScene();
		TArray<FLinearColor> Px;
		Rt->GameThread_GetRenderTargetResource()->ReadLinearColorPixels(Px, FReadSurfaceDataFlags(RCM_MinMax), FIntRect(0, 0, En_, En_));
		if (Px.Num() < En_ * En_) continue;
		double Dmin = 1e12, Dmax = 0;
		for (int32 V = En_ / 2 - 4; V < En_ / 2 + 4; V++)
			for (int32 U = En_ / 2 - 4; U < En_ / 2 + 4; U++) Dmin = FMath::Min(Dmin, double(Px[V * En_ + U].R)), Dmax = FMath::Max(Dmax, double(Px[V * En_ + U].R));
		Oldu++;
		if (Uz < 0) Uz = 1e9;
		const double Hdd = 20 + Uz * .01; // yerə yapışan baxışda bir piksel uzağa düşür
		if (Uz < 100000 && Uz < Dmin - Hdd && Uz < Dmin * .97) {
			const UPrimitiveComponent *Cp = H.GetComponent();
			const auto *Sm = Cast<UStaticMeshComponent>(Cp);
			FSay &X = Maneslr.FindOrAdd(FString::Printf(TEXT("%s/%s"), *GetNameSafe(H.GetActor() ? H.GetActor()->GetClass() : nullptr), Sm && Sm->GetStaticMesh() ? *Sm->GetStaticMesh()->GetName() : *GetNameSafe(Cp)));
			X.N++, X.Cem += (Dmin - Uz) / METR;
			if (X.N <= 3) X.Nm += FString::Printf(TEXT(" [%.1f m-də dayanır, görünən %.1f m; göz %.1f %.1f %.1f, istiqamət %.1f %.1f]"), Uz / METR, FMath::Min(Dmin / METR, 9999.0), A.X / METR, A.Y / METR, A.Z / METR, Ry.Yaw, Ry.Pitch);
		} else if (Dmax < 100000 && Uz > Dmax + Hdd && Uz > Dmax * 1.03) {
			const FVector Pd = A + Y * (Dmin + Dmax) * .5;
			FString Ad = TEXT("?");
			double Kic = 1e30;
			for (TObjectIterator<UPrimitiveComponent> Cp; Cp; ++Cp) {
				if (Cp->GetWorld() != W || !Cp->IsRegistered() || !Cp->IsVisible() || !Cp->GetOwner() || Cp->GetOwner()->IsHidden() || Cp->GetOwner() == O) continue;
				if (!Cp->Bounds.GetBox().ExpandBy(10).IsInsideOrOn(Pd)) continue;
				auto Bax_ = [&](const FBox &Bx, const FString &Nm) {
					if (Bx.ExpandBy(10).IsInsideOrOn(Pd) && Bx.GetVolume() < Kic) Kic = Bx.GetVolume(), Ad = Nm;
				};
				const auto *Sm = Cast<UStaticMeshComponent>(*Cp);
				if (const auto *Is = Cast<UInstancedStaticMeshComponent>(*Cp); Is && Is->GetStaticMesh()) {
					for (const int32 N : Is->GetInstancesOverlappingSphere(Pd, 10)) {
						FTransform Tr;
						Is->GetInstanceTransform(N, Tr, true);
						Bax_(Is->GetStaticMesh()->GetBoundingBox().TransformBy(Tr), Is->GetStaticMesh()->GetName());
					}
				} else Bax_(Cp->Bounds.GetBox(), FString::Printf(TEXT("%s/%s"), *Cp->GetOwner()->GetClass()->GetName(), Sm && Sm->GetStaticMesh() ? *Sm->GetStaticMesh()->GetName() : *Cp->GetName()));
			}
			FSay &X = Bosluq.FindOrAdd(Ad);
			X.N++, X.Cem += FMath::Min((Uz - Dmax) / METR, 1000.0);
			if (X.N <= 2) X.Nm += FString::Printf(TEXT(" [görünən %.1f m, güllə %.1f m; göz %.1f %.1f %.1f, istiqamət %.1f %.1f]"), Dmax / METR, FMath::Min(Uz / METR, 9999.0), A.X / METR, A.Y / METR, A.Z / METR, Ry.Yaw, Ry.Pitch);
		} else Duz++;
	}
	if (Oldu < Say && Cehd < Say * 40) return;
	auto Yaz = [](const TCHAR *Bs, TMap<FString, FSay> &L) {
		L.ValueSort([](const FSay &X, const FSay &Y) { return X.N > Y.N; });
		int32 N = 0;
		for (const auto &X : L) {
			N += X.Value.N;
			UE_LOG(LogTaktiki, Display, TEXT("DƏRİNLİK %s: %-40s %3d dəfə, orta %.1f m%s"), Bs, *X.Key, X.Value.N, X.Value.Cem / X.Value.N, *X.Value.Nm);
		}
		return N;
	};
	const int32 Mn = Yaz(TEXT("GÖRÜNMƏZ MANEƏ"), Maneslr), Bs = Yaz(TEXT("güllə keçir"), Bosluq);
	UE_LOG(LogTaktiki, Display, TEXT("DƏRİNLİK NƏTİCƏ: %s, %d istiqamət: düz %d, görünməz maneə %d, güllə keçən %d"), Mn * 200 <= Oldu && Oldu ? TEXT("YAXŞI") : TEXT("PİS"), Oldu, Duz, Mn, Bs);
	Bitir();
}
