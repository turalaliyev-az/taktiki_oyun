#include "Vitrin.h"

#include "Components/SceneCaptureComponent2D.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshSocket.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"

AVitrin::AVitrin() {
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Kok"));
	Donen = CreateDefaultSubobject<USceneComponent>(TEXT("Donen"));
	Donen->SetupAttachment(RootComponent);
	Kam = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("Kam"));
	Kam->SetupAttachment(RootComponent);
	Kam->FOVAngle = 22;
	Kam->bCaptureEveryFrame = true;
	Kam->bCaptureOnMovement = false;
	Kam->bAlwaysPersistRenderingState = true;
	Kam->CaptureSource = SCS_FinalColorLDR;
	Kam->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
	FEngineShowFlags &F = Kam->ShowFlags;
	F.SetAtmosphere(false);
	F.SetFog(false);
	F.SetVolumetricFog(false);
	F.SetCloud(false);
	F.SetMotionBlur(false);
	F.SetBloom(false);
	F.SetLocalExposure(false);
	FPostProcessSettings &P = Kam->PostProcessSettings;
	P.bOverride_AutoExposureMethod = P.bOverride_AutoExposureBias = P.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	P.AutoExposureMethod = AEM_Manual;
	P.AutoExposureBias = 1.f; // qara silahlar da fonda aydın seçilsin
	P.AutoExposureApplyPhysicalCameraExposure = false;
	// əsas, doldurucu, arxa və alt işıq (kandela); gün işığından ayrı kanal
	struct FI { FVector P; float G; FLinearColor R; float B; };
	const FI L[] = { { { 210, 120, 190 }, 46, { 1, .95f, .88f }, 34 }, { { 260, -190, 40 }, 16, { .72f, .84f, 1 }, 34 }, { { -170, -40, 170 }, 70, { .80f, .90f, 1 }, 34 }, { { 60, 160, -190 }, 9, { 1, .80f, .60f }, 40 } };
	for (const FI &X : L) {
		auto *S = CreateDefaultSubobject<USpotLightComponent>(FName(*FString::Printf(TEXT("Isiq%d"), Isiq.Num())));
		S->SetupAttachment(RootComponent);
		S->SetRelativeLocationAndRotation(X.P, (-X.P).Rotation());
		S->SetIntensityUnits(ELightUnits::Candelas);
		S->SetIntensity(X.G);
		S->SetLightColor(X.R);
		S->SetOuterConeAngle(X.B);
		S->SetInnerConeAngle(X.B * .6f);
		S->SetAttenuationRadius(900);
		S->SetSourceRadius(22);
		S->SetCastShadows(Isiq.Num() == 0);
		S->LightingChannels.bChannel0 = false;
		S->LightingChannels.bChannel1 = true;
		Isiq.Add(S);
	}
}
AVitrin *AVitrin::Al(UWorld *W) {
	if (TActorIterator<AVitrin> I(W); I) return *I;
	return W->SpawnActor<AVitrin>(FVector(0, 0, 90000), FRotator::ZeroRotator);
}
void AVitrin::Goster(const FSilah &S) {
	if (!Rt) {
		Rt = NewObject<UTextureRenderTarget2D>(this);
		Rt->ClearColor = FLinearColor(0, 0, 0, 1);
		Rt->TargetGamma = 1; // sRGB hədəf qammanı özü tətbiq edir
		Rt->InitCustomFormat(EN, HUN, PF_B8G8R8A8, false);
		Kam->TextureTarget = Rt;
	}
	for (UStaticMeshComponent *C : Hisse) C->DestroyComponent();
	Hisse.Reset();
	Kam->ShowOnlyComponents.Reset();
	struct FH { const TCHAR *Ad; gd::Vector3 P; };
	const FH L[] = { { TEXT("govde"), {} }, { TEXT("surgu"), S.surgu0 }, { TEXT("daraq"), S.daraq0 }, { TEXT("tetik"), S.tetik0 }, { TEXT("cekme"), {} } };
	UStaticMesh *G = nullptr;
	FBox Q(ForceInit);
	for (const FH &X : L) {
		if (S.Tek() && FCString::Strcmp(X.Ad, TEXT("daraq")) == 0) continue; // tək patron yalnız doldurmada görünür
		if (!S.bCekme && FCString::Strcmp(X.Ad, TEXT("cekme")) == 0) continue;
		UStaticMesh *M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Silah/%s_%s.%s_%s"), S.Fayl, X.Ad, S.Fayl, X.Ad), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!M) continue;
		if (!G) G = M;
		FVector P = gd::UeP(X.P);
		if (S.bKod) {
			const UStaticMeshSocket *Sk = G->FindSocket(FName(*(FString(TEXT("p_")) + X.Ad)));
			P = Sk ? FVector(Sk->RelativeLocation) : FVector::ZeroVector;
		}
		auto *C = NewObject<UStaticMeshComponent>(this);
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(M);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetupAttachment(Donen);
		C->SetRelativeLocation(P);
		C->LightingChannels.bChannel0 = false;
		C->LightingChannels.bChannel1 = true;
		C->RegisterComponent();
		Hisse.Add(C);
		Kam->ShowOnlyComponents.Add(C);
		Q += M->GetBoundingBox().ShiftBy(P);
	}
	if (!Q.IsValid) return;
	for (UStaticMeshComponent *C : Hisse) C->AddRelativeLocation(-Q.GetCenter());
	const FVector O = Q.GetSize();
	const double Tn = FMath::Tan(FMath::DegreesToRadians(Kam->FOVAngle * .5)), U = FMath::Max(O.Y * .56, O.Z * .60 * EN / HUN) / Tn;
	Kam->SetRelativeLocationAndRotation(FVector(U + 12, 0, U * .05), FRotator(-2.9, 180, 0));
}
void AVitrin::Tick(float Dt) {
	Super::Tick(Dt);
	T += FMath::Min(Dt, .05f);
	Donen->SetRelativeRotation(FRotator(0, 26 * FMath::Sin(T * .55), 0));
}
