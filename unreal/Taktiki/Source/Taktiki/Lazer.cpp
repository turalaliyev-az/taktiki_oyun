#include "Lazer.h"

#include "Canli.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Gulle.h"
#include "Muhit.h"

ALazer::ALazer() {
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork; // silahların yeri bu kadrda artıq hesablanıb
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Kok"));
	for (int32 I = 0; I < 2; I++) {
		auto *C = CreateDefaultSubobject<UInstancedStaticMeshComponent>(I ? TEXT("Iq") : TEXT("Gorunen"));
		C->SetupAttachment(RootComponent);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->SetCanEverAffectNavigation(false);
		C->SetNumCustomDataFloats(1);
		C->bAffectDistanceFieldLighting = C->bAffectDynamicIndirectLighting = false;
		Sua[I] = C;
	}
}
void ALazer::Qur(UWorld *W) {
	if (TActorIterator<ALazer>(W)) return;
	ALazer *L = W->SpawnActor<ALazer>();
	for (int32 I = 0; L && I < 2; I++) {
		L->Sua[I]->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Model/cubuq.cubuq")));
		L->Sua[I]->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, I ? TEXT("/Game/Material/lazer_iq.lazer_iq") : TEXT("/Game/Material/lazer.lazer")));
	}
}
void ALazer::Yaz(int32 I, const TArray<FHisse> &L) {
	UInstancedStaticMeshComponent *C = Sua[I];
	const int32 N0 = C->GetInstanceCount();
	if (!L.Num() && !C->IsVisible()) return;
	C->SetVisibility(L.Num() > 0);
	if (!L.Num()) return;
	TArray<FTransform> T;
	for (const FHisse &X : L) T.Add(X.T);
	const FTransform Gizli(FQuat::Identity, FVector(0, 0, -5000), FVector(.0001));
	while (T.Num() < N0) T.Add(Gizli);
	if (T.Num() > N0) {
		TArray<FTransform> Y;
		Y.Init(Gizli, T.Num() - N0);
		C->AddInstances(Y, false, true);
	}
	for (int32 K = 0; K < L.Num(); K++) C->SetCustomDataValue(K, 0, L[K].Guc, false);
	C->BatchUpdateInstancesTransforms(0, T, true, true, true);
}
void ALazer::Tick(float Dt) {
	Super::Tick(Dt);
	const APlayerController *Pc = GetWorld()->GetFirstPlayerController();
	const AMuhit *M = AMuhit::Al(GetWorld());
	if (!Pc || !M) return;
	FVector Gz;
	FRotator Gr;
	Pc->GetPlayerViewPoint(Gz, Gr);
	Gz /= METR;
	// şüa yalnız havadakı tozdan və damcılardan görünür: gündüz demək olar ki, itir
	const float Hv = M->Gun == EGun::Gunduz ? .10f : M->Gun == EGun::Seher ? .38f : M->Gun == EGun::Yagis ? .34f : M->Gun == EGun::Qurub ? .20f : .32f;
	const double Ek = Pc->PlayerCameraManager ? FMath::Tan(FMath::DegreesToRadians(Pc->PlayerCameraManager->GetFOVAngle() * .5)) / .84 : 1; // optikada yaxınlaşanda ekrandakı qalınlıq dəyişmir
	TArray<FHisse> L[2];
	const bool bC = M->CihazVar(); // gecə cihazında lazer parıldayır: şüa qalın, ləkə iri görünür
	for (const ACanli *K : ACanli::Hami(GetWorld())) {
		if (!K->LzNov || !K->Sagdir() || K->Yixilib()) continue;
		const int32 I = K->LzNov == 2;
		if (I && !M->CihazVar()) continue;
		FVector A, Y;
		K->LazerXetti(A, Y);
		FHitResult H;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(Lazer), true, K);
		const bool bD = GetWorld()->LineTraceSingleByChannel(H, A, A + Y * 60000, KANAL_GULLE, Q);
		const double U = bD ? H.Distance / METR : 600;
		A /= METR;
		const FQuat Dn = Y.ToOrientationQuat();
		static const double Sr[] = { 0, 1.2, 3.5, 9, 22, 50, 110, 260, 600 };
		for (int32 S = 0; S + 1 < int32(UE_ARRAY_COUNT(Sr)) && Sr[S] < U; S++) { // hissələr: uzaqda şüa bir pikseldən nazik olub itməsin
			const double a = Sr[S], b = FMath::Min(Sr[S + 1], U);
			const FVector Or = A + Y * (a + b) * .5;
			const double R = FMath::Max(.0011, FVector::Dist(Gz, FMath::ClosestPointOnSegment(Gz, A + Y * a, A + Y * b)) * (bC ? .0017 : .00085) * Ek + (b - a) * .00006);
			L[I].Add({ FTransform(Dn, Or * METR, FVector(b - a, R * 2, R * 2)), float((I ? 3.2 : bC ? 1.6 : Hv) * FMath::Exp(-(a + b) * .5 / 130)) });
		}
		if (!bD) continue;
		const FVector P = A + Y * U, Bx = (Gz - P).GetSafeNormal();
		const double Gm = FVector::Dist(Gz, P);
		if (K != Pc->GetPawn()) { // başqasının ləkəsi divarın arxasında qala bilər
			FHitResult Gh;
			FCollisionQueryParams Gq(SCENE_QUERY_STAT(LazerGz), true, K);
			Gq.AddIgnoredActor(Pc->GetPawn());
			if (GetWorld()->LineTraceSingleByChannel(Gh, Gz * METR, (P + Bx * .15) * METR, KANAL_GULLE, Gq)) continue;
		}
		// yarpaqlar ləkəni örtməsin deyə disk baxış xətti boyu irəli çəkilir, ekrandakı ölçüsü dəyişmir
		const double Ir = .03 + Gm * .15, Ol = 1 - Ir / FMath::Max(Gm, .1), R = FMath::Max(.0035 + U * .00022, Gm * (bC ? .0040 : .0024) * Ek) * FMath::Max(Ol, .2);
		const FQuat Db = Bx.ToOrientationQuat();
		L[I].Add({ FTransform(Db, (P + Bx * (Ir + .002)) * METR, FVector(.002, R * 2, R * 2)), bC ? 14.f : 7.f });
		L[I].Add({ FTransform(Db, (P + Bx * Ir) * METR, FVector(.002, R * 5, R * 5)), bC ? 1.1f : .42f });
	}
	for (int32 I = 0; I < 2; I++) Yaz(I, L[I]);
}
