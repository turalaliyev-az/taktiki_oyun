#include "Muhit.h"

#include "Net/UnrealNetwork.h"

#include "Canli.h"
#include "Components/AudioComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Dron.h"
#include "Dunya.h"
#include "GameFramework/PlayerController.h"
#include "Obyekt.h"
#include "Components/StaticMeshComponent.h"
#include "Effekt.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialParameterCollection.h"
#include "Partlayis.h"
#include "Ses.h"
#include "Sound/SoundWave.h"

AMuhit::AMuhit() {
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Kok"));
	RootComponent->SetMobility(EComponentMobility::Movable);
	Gunes = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Gunes"));
	Gunes->SetupAttachment(RootComponent);
	Gunes->SetMobility(EComponentMobility::Movable);
	Gunes->DynamicShadowDistanceMovableLight = 40000;
	Gunes->bUseTemperature = false;
	Goy = CreateDefaultSubobject<USkyLightComponent>(TEXT("GoyIsigi"));
	Goy->SetupAttachment(RootComponent);
	Goy->SetMobility(EComponentMobility::Movable);
	Goy->bRealTimeCapture = true;
	Goy->bLowerHemisphereIsBlack = true;
	Goy->SkyDistanceThreshold = 100000;
	Duman = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Duman"));
	Duman->SetupAttachment(RootComponent);
	Pp = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Ekran"));
	Pp->SetupAttachment(RootComponent);
	Pp->bUnbound = true;
	Kure = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Goy"));
	Kure->SetupAttachment(RootComponent);
	Kure->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Kure->SetCastShadow(false);
	Kure->SetRelativeScale3D(FVector(9000));
	Kure->bAffectDistanceFieldLighting = false;
	Kure->bAffectDynamicIndirectLighting = false;
	Kure->SetCanEverAffectNavigation(false);
}
AMuhit *AMuhit::Al(const UWorld *W) {
	static TWeakObjectPtr<AMuhit> M;
	if (M.IsValid() && M->GetWorld() == W) return M.Get();
	for (TActorIterator<AMuhit> I(W); I; ++I) M = *I;
	return M.Get();
}
bool AMuhit::Suda(const FVector &Ayaq) const {
	if (const ADunya *D = ADunya::Al(this)) return D->Suda(Ayaq);
	return Ayaq.Z < (SuY - .15) * METR;
}
void AMuhit::BeginPlay() {
	Super::BeginPlay();
	EkranM = UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Material/M_Cihaz.M_Cihaz")), this);
	Pp->Settings.WeightedBlendables.Array.Reset();
	Pp->Settings.WeightedBlendables.Array.Add(FWeightedBlendable(1, EkranM));
	GoyM = UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Material/M_Goy.M_Goy")), this);
	Kure->SetMaterial(0, GoyM);
}

namespace {
/// Havanın göstəriciləri. Don: göy şəklinin dönməsi; şəkildəki günəş/ay ilə işığın istiqaməti üst-üstə düşür
struct FHava {
	const TCHAR *Sema;
	float SemaGuc, Don;
	FRotator Isiq;
	FLinearColor Reng;
	float Guc, Bucaq, Sepelenme;
	float DumanS, DumanH, DumanHecm;
	FLinearColor DumanR, DumanG;
	FLinearColor Goy;
	float Alov;
};
const FHava &Hava(EGun G) {
	static const FHava H[5] = {
		{ TEXT("sema_gunduz"), 1, .5911f - 127.f / 360, FRotator(-48.5, -53, 0), FLinearColor(1, .93f, .82f), 9, .53f, 1, .006f, .10f, .8f, FLinearColor(.30f, .37f, .48f), FLinearColor(.35f, .30f, .22f), FLinearColor(.62f, .70f, .82f), 3.f },
		{ TEXT("sema_seher"), 1, .6128f - 25.f / 360, FRotator(-8, -155, 0), FLinearColor(1, .72f, .48f), 3.2f, .8f, 1.6f, .030f, .06f, 2.4f, FLinearColor(.24f, .25f, .28f), FLinearColor(.45f, .30f, .18f), FLinearColor(.50f, .50f, .55f), 1.6f },
		{ TEXT("sema_qurub"), 1, .6050f - 200.f / 360, FRotator(-6.5, 20, 0), FLinearColor(1, .52f, .24f), 3.6f, .9f, 1.3f, .010f, .09f, 1.3f, FLinearColor(.18f, .16f, .18f), FLinearColor(.50f, .26f, .12f), FLinearColor(.40f, .36f, .38f), 1.5f },
		{ TEXT("sema_yagis"), .55f, .4673f - 140.f / 360, FRotator(-50, -40, 0), FLinearColor(.80f, .88f, 1), .9f, 12, .6f, .018f, .05f, 1.4f, FLinearColor(.20f, .22f, .25f), FLinearColor(.05f, .05f, .05f), FLinearColor(.55f, .60f, .68f), 1.4f },
		{ TEXT("sema_gece"), .055f, .5994f - 140.f / 360, FRotator(-21, -40, 0), FLinearColor(.62f, .76f, 1), .13f, .6f, 1.2f, .010f, .10f, 1.6f, FLinearColor(.0035f, .0050f, .0080f), FLinearColor(.004f, .005f, .008f), FLinearColor(.010f, .013f, .018f), .22f },
	};
	return H[int32(G)];
}
} // namespace

void AMuhit::Qur(EGun Gn) {
	Gun = Gn;
	bGc = Gn == EGun::Gece;
	const FHava &H = Hava(Gn);
	if (auto *T = LoadObject<UTexture>(nullptr, *FString::Printf(TEXT("/Game/Tekstur/%s.%s"), H.Sema, H.Sema))) GoyM->SetTextureParameterValue(TEXT("T"), T);
	GoyM->SetScalarParameterValue(TEXT("Guc"), H.SemaGuc);
	GoyM->SetScalarParameterValue(TEXT("Don"), H.Don);
	Gunes->SetWorldRotation(H.Isiq);
	Gunes->SetLightColor(H.Reng);
	Gunes->SetIntensity(H.Guc);
	Gunes->SetLightSourceAngle(H.Bucaq);
	Gunes->SetVolumetricScatteringIntensity(H.Sepelenme);
	Goy->SetIntensity(1);
	const bool bDy = ADunya::Al(this) != nullptr; // açıq dünyada üfüq onlarla kilometrdir
	Duman->SetFogDensity(bDy ? .00022f + H.DumanS * .012f : H.DumanS);
	Duman->SetFogHeightFalloff(bDy ? .010f : H.DumanH);
	Duman->SetFogInscatteringColor(H.DumanR);
	Duman->SetDirectionalInscatteringColor(H.DumanG);
	Duman->SetFogMaxOpacity(.92f);
	Duman->SetVolumetricFog(true);
	Duman->SetVolumetricFogScatteringDistribution(.45f);
	Duman->SetVolumetricFogExtinctionScale(H.DumanHecm);
	Duman->SetVolumetricFogDistance(9000);
	FxYon = -H.Isiq.Vector();
	FxGunes = H.Reng * H.Guc * (Gn == EGun::Gunduz ? .55f : .8f);
	FxGoy = H.Goy;
	FxAlov = H.Alov;
	if (AEffekt *F = AEffekt::Al(this)) F->Isiqlandir(this);
	const bool bYag = Gn == EGun::Yagis;
	if (auto *C = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/Material/MPC_Hava.MPC_Hava"))) UKismetMaterialLibrary::SetScalarParameterValue(this, C, TEXT("Yas"), bYag ? 1.f : 0.f);
	if (bYag && !Yagis) {
		Yagis = NewObject<UStaticMeshComponent>(this, TEXT("Yagis"));
		Yagis->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Model/yagis.yagis")));
		Yagis->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Yagis->SetCastShadow(false);
		Yagis->SetCanEverAffectNavigation(false);
		Yagis->bAffectDistanceFieldLighting = Yagis->bAffectDynamicIndirectLighting = false;
		Yagis->SetBoundsScale(3);
		Yagis->SetUsingAbsoluteLocation(true);
		Yagis->SetUsingAbsoluteRotation(true);
		Yagis->SetupAttachment(RootComponent);
		Yagis->RegisterComponent();
		YagisM = Yagis->CreateDynamicMaterialInstance(0);
		YagisM->SetVectorParameterValue(TEXT("Kulek"), FLinearColor(float(Balistika::Kulek.X * .6), float(Balistika::Kulek.Y * .6), 0));
		YagisM->SetVectorParameterValue(TEXT("Reng"), H.Goy * .9f);
	}
	if (Yagis) Yagis->SetVisibility(bYag);
	for (TActorIterator<ALampa> I(GetWorld()); I; ++I) I->Yandir(bGc);
	Ekspozisiya();
}

void AMuhit::Tick(float Dt) {
	Super::Tick(Dt);
	if (bIst && (IstT -= Dt) <= 0) {
		IstT = .25;
		IstilikYay(true);
	}
	const APlayerController *Pc = GetWorld()->GetFirstPlayerController();
	if (!Pc) return;
	FVector K; // yağış kameranın ətrafındadır (dronda da)
	FRotator Kr;
	Pc->GetPlayerViewPoint(K, Kr);
	if (K.IsNearlyZero()) return;
	if ((DamT -= Dt) < 0) { // başın üstü örtülüdürsə yağış yaxında görünmür, səsi boğulur
		DamT = .25;
		FHitResult H;
		Dam = GetWorld()->LineTraceSingleByChannel(H, K, K + FVector(0, 0, 2500), ECC_Visibility) ? 1 : 0;
	}
	auto Dovr = [&](TObjectPtr<UAudioComponent> &C, const TCHAR *Ad, double Guc, double Hz) {
		if (!C && Guc > 0) {
			auto *W = LoadObject<USoundWave>(nullptr, *FString::Printf(TEXT("/Game/Ses/%s.%s"), Ad, Ad), nullptr, LOAD_NoWarn | LOAD_Quiet);
			if (!W) return;
			W->bLooping = true;
			C = NewObject<UAudioComponent>(this);
			C->bAutoDestroy = false;
			C->bAllowSpatialization = false;
			C->SetSound(W);
			C->SetVolumeMultiplier(0.001f);
			C->RegisterComponent();
			C->SetLowPassFilterEnabled(true);
			C->Play();
		}
		if (!C) return;
		C->SetVolumeMultiplier(FMath::FInterpTo(C->VolumeMultiplier, float(FMath::Max(Guc * Ses::Ana * (1 - .85 * Ses::Kar), .001)), Dt, 3));
		C->SetLowPassFilterFrequency(float(Hz));
	};
	const bool bYag = Gun == EGun::Yagis;
	Dovr(YagisSes, TEXT("yagis"), bYag ? (Dam > 0 ? .32 : .55) : 0, Dam > 0 ? 1600 : 14000);
	Dovr(KulekSes, TEXT("kulek"), (Dam > 0 ? .05 : .16) * (bYag ? 1.3 : 1), Dam > 0 ? 500 : 6000);
	if (!bYag || !Yagis) return;
	Yagis->SetWorldLocation(K);
	YagisM->SetVectorParameterValue(TEXT("Kam"), FLinearColor(float(FMath::Fmod(K.X, 1600.0)), float(FMath::Fmod(K.Y, 1600.0)), float(FMath::Fmod(K.Z, 1200.0))));
	YagisM->SetScalarParameterValue(TEXT("Yaxin"), FMath::FInterpTo(YagisM->K2_GetScalarParameterValue(TEXT("Yaxin")), Dam > 0 ? 520.f : 40.f, Dt, 6));
}

// ---------- fon səsi ----------
ASesDovr::ASesDovr() {
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Kok"));
	C = CreateDefaultSubobject<UAudioComponent>(TEXT("C"));
	C->SetupAttachment(RootComponent);
	C->bAutoActivate = false;
}
void ASesDovr::Tick(float Dt) {
	Super::Tick(Dt);
	const FVector D = ::Ses::Dinleyici(GetWorld());
	FVector P = GetActorLocation();
	for (const FVector &N : Noqte)
		if (FVector::DistSquared(N, D) < FVector::DistSquared(P, D)) P = N;
	if (!C->IsPlaying()) {
		auto *W = LoadObject<USoundWave>(nullptr, *FString::Printf(TEXT("/Game/Ses/%s.%s"), *Ses, *Ses), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!W) return;
		W->bLooping = true;
		C->SetSound(W);
		C->Play();
	}
	C->SetWorldLocation(P);
	C->SetVolumeMultiplier(float(FMath::Max(Guc * FMath::Min(1.0, Vahid * METR / FMath::Max(FVector::Dist(P, D), 1.0)) * ::Ses::Ana * (1 - .85 * ::Ses::Kar), .0011)));
}

void AMuhit::Cihaz(bool b) {
	bCihaz = b;
	if (EkranM) EkranM->SetScalarParameterValue(TEXT("Cihaz"), b ? 1.f : 0.f);
	Ekspozisiya();
}

void AMuhit::Parazit(double K) {
	if (EkranM) EkranM->SetScalarParameterValue(TEXT("Parazit"), float(FMath::Clamp(K, 0.0, 1.0)));
}
void AMuhit::Istilik(bool b) {
	if (EkranM) {
		EkranM->SetScalarParameterValue(TEXT("Istilik"), b ? 1.f : 0.f);
		FLinearColor G(FxYon.GetSafeNormal()); // günəşin qızdırdığı səthlər
		G.A = Gun == EGun::Gunduz ? .17f : Gun == EGun::Qurub ? .09f : Gun == EGun::Seher ? .04f : 0.f;
		EkranM->SetVectorParameterValue(TEXT("GunYon"), G);
		EkranM->SetScalarParameterValue(TEXT("GunG"), G.A);
	}
	if (bIst == b) return;
	bIst = b;
	IstT = 0;
	if (!b) IstilikYay(false);
}
/// İsti cisimlərin temperaturu stensil buferinə yazılır (0..1 -> 1..255)
void AMuhit::IstilikYay(bool b) {
	auto Hamisi = [b](const AActor *A, double T) {
		TInlineComponentArray<UStaticMeshComponent *> L(A);
		for (UStaticMeshComponent *C : L) ACanli::IstiQoy(C, b && T > 0, T);
	};
	for (ACanli *K : ACanli::Hami(GetWorld())) K->Isti(b);
	for (TActorIterator<AMasin> I(GetWorld()); I; ++I) Hamisi(*I, I->bDagildi ? .95 : .52);
	for (TActorIterator<AAnbar> I(GetWorld()); I; ++I) Hamisi(*I, I->bDagildi ? .80 : I->bYanir ? .9 : 0);
	for (TActorIterator<AStansiya> I(GetWorld()); I; ++I) Hamisi(*I, I->bIsleyir ? .55 : .35);
	for (TActorIterator<ADron> I(GetWorld()); I; ++I) Hamisi(*I, .62);
	for (TActorIterator<ALampa> I(GetWorld()); I; ++I) Hamisi(*I, I->bYanir ? .78 : 0);
	for (TActorIterator<AIsiqRaketi> I(GetWorld()); I; ++I) Hamisi(*I, 1);
	for (const auto &Q : AQumbara::Hami()) Hamisi(Q.Get(), .5);
}

void AMuhit::Ekspozisiya() {
	FPostProcessSettings &S = Pp->Settings;
	S.bOverride_AutoExposureMethod = true;
	S.AutoExposureMethod = AEM_Histogram;
	S.bOverride_AutoExposureMinBrightness = S.bOverride_AutoExposureMaxBrightness = S.bOverride_AutoExposureBias = true;
	S.bOverride_AutoExposureSpeedUp = S.bOverride_AutoExposureSpeedDown = true;
	// EV100 həddləri: göz qaranlığa tam uyğunlaşa bilmir, cihaz isə çox zəif işığı gücləndirir
	if (!bGc) {
		S.AutoExposureMinBrightness = -1.f;
		S.AutoExposureMaxBrightness = 5.f;
		S.AutoExposureBias = .38f;
	} else if (bCihaz) {
		S.AutoExposureMinBrightness = -9.5f;
		S.AutoExposureMaxBrightness = 2.f;
		S.AutoExposureBias = .3f;
	} else {
		S.AutoExposureMinBrightness = -4.6f;
		S.AutoExposureMaxBrightness = 2.f;
		S.AutoExposureBias = -1.3f;
	}
	S.AutoExposureSpeedUp = bCihaz ? 8.f : 3.f;
	S.AutoExposureSpeedDown = bCihaz ? 6.f : 1.2f;
	S.bOverride_BloomIntensity = true;
	S.BloomIntensity = bCihaz ? 1.4f : .45f;
	S.bOverride_VignetteIntensity = true;
	S.VignetteIntensity = .25f;
	S.bOverride_FilmGrainIntensity = true;
	S.FilmGrainIntensity = bGc && !bCihaz ? .35f : .08f;
	S.bOverride_ColorSaturation = true;
	S.ColorSaturation = bGc ? FVector4(.82, .82, .82, 1) : FVector4(1.08, 1.08, 1.08, 1);
	S.bOverride_ColorContrast = true;
	S.ColorContrast = FVector4(1.10, 1.10, 1.10, 1);
	S.bOverride_LumenSceneLightingQuality = S.bOverride_LumenFinalGatherQuality = true;
	S.LumenSceneLightingQuality = 1;
	S.LumenFinalGatherQuality = 1;
}

double AMuhit::Isiqlanma(const FVector &P) const {
	double En = 0;
	if (bGc)
		for (TActorIterator<AIsiqRaketi> I(GetWorld()); I; ++I) {
			FHitResult H;
			if (I->Yanir() && FVector::Dist2D(I->GetActorLocation(), P) < 16000 && !GetWorld()->LineTraceSingleByChannel(H, I->GetActorLocation() - FVector(0, 0, 40), P, KANAL_BAXIS)) return .85;
		}
	for (TActorIterator<ALampa> I(GetWorld()); I; ++I) {
		if (!I->bYanir) continue;
		const FVector L = I->Isiq->GetComponentLocation(), V = P - L;
		const double Uz = I->Isiq->AttenuationRadius, M = V.Size();
		if (M > Uz) continue;
		const double C = M > 50 ? FVector::DotProduct(I->Isiq->GetForwardVector(), V / M) : 1, K = FMath::Cos(FMath::DegreesToRadians(I->Isiq->OuterConeAngle));
		if (C < K) continue;
		const double Q = FMath::Sqrt(1 - M / Uz) * Hamar(K, FMath::Lerp(K, 1.0, .5), C);
		FHitResult H;
		if (Q > En && !GetWorld()->LineTraceSingleByChannel(H, L + V.GetSafeNormal() * 60, P, KANAL_BAXIS)) En = Q;
	}
	return En;
}
double AMuhit::Gorunme(const ACanli *D, double M, bool bCh) const {
	const double Hava = FMath::Exp(-3.912 * M / (bGc ? 5000.0 : 20000.0));
	if (!bGc) return Hava;
	double Q = bCh ? .6 : Isiq();
	if (Q < .95) Q = FMath::Max(Q, FMath::Lerp(Q, 1.0, Isiqlanma(D->Merkez())));
	return Q * Hava;
}

// ---------- lampa ----------
ALampa::ALampa() {
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetCanEverAffectNavigation(false);
	Isiq = CreateDefaultSubobject<USpotLightComponent>(TEXT("Isiq"));
	Isiq->SetupAttachment(Mesh);
	Isiq->SetMobility(EComponentMobility::Movable);
	Isiq->SetRelativeLocation(FVector(0, 0, -6));
	Isiq->SetIntensityUnits(ELightUnits::Candelas);
	Isiq->SourceRadius = 6;
	Isiq->SetVisibility(false);
	Isiq->MaxDrawDistance = 14000;
	Isiq->MaxDistanceFadeRange = 2500;
	Isiq->VolumetricScatteringIntensity = 1.6f;
	Dolgu = CreateDefaultSubobject<UPointLightComponent>(TEXT("Dolgu"));
	Dolgu->SetupAttachment(Mesh);
	Dolgu->SetMobility(EComponentMobility::Movable);
	Dolgu->SetRelativeLocation(FVector(0, 0, -110));
	Dolgu->SetIntensityUnits(ELightUnits::Candelas);
	Dolgu->SetAttenuationRadius(520);
	Dolgu->SetCastShadows(false); // kölgəli variant otaqda 15 FPS aparırdı
	Dolgu->SourceRadius = 45;
	Dolgu->SetVisibility(false);
	Dolgu->MaxDrawDistance = 5000;
	Dolgu->MaxDistanceFadeRange = 1000;
	Dolgu->VolumetricScatteringIntensity = 0;
}
void ALampa::Yandir(bool b) {
	bYanir = b && bSag;
	Isiq->SetIntensity(Guc);
	Isiq->SetVisibility(bYanir);
	Dolgu->SetLightColor(Isiq->GetLightColor());
	Dolgu->SetIntensity(DolguGuc);
	Dolgu->SetVisibility(bYanir && DolguGuc > 0);
	const FString M = bYanir ? TEXT("lampa") : TEXT("lampa_sonuk");
	const int32 No = Mesh->GetMaterialIndex(TEXT("lampa"));
	if (No != INDEX_NONE) Mesh->SetMaterial(No, LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Material/%s.%s"), *M, *M)));
}
void ALampa::GulleDeydi(const FGulle &, double) {
	if (!bSag) return;
	const bool bY = bYanir;
	bSag = false;
	Yandir(false);
	const FVector P = GetActorLocation() / METR;
	if (AEffekt *F = AEffekt::Al(this)) {
		F->Toz(P, FVector::DownVector, EMat::Suse, 1.2);
		if (bY) F->Qigilcim(P, FVector::DownVector);
	}
	Ses::Cal(this, TEXT("suse"), GetActorLocation(), 0, 7);
}

void ALampa::Partladi(double Kpa, const FVector &, ACanli *) {
	if (Kpa > 9 && bSag) GulleDeydi(FGulle(), 0);
}

// ---------- işıq raketi ----------
AIsiqRaketi::AIsiqRaketi() {
	PrimaryActorTick.bCanEverTick = true;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCastShadow(false);
	Mesh->SetCanEverAffectNavigation(false);
	Isiq = CreateDefaultSubobject<USpotLightComponent>(TEXT("Isiq"));
	Isiq->SetupAttachment(Mesh);
	Isiq->SetRelativeLocationAndRotation(FVector(0, 0, -14), FRotator(-90, 0, 0));
	Isiq->SetIntensityUnits(ELightUnits::Candelas);
	Isiq->SetIntensity(0);
	Isiq->SetAttenuationRadius(36000);
	Isiq->SetOuterConeAngle(76);
	Isiq->SetInnerConeAngle(50);
	Isiq->SetLightColor(FLinearColor(1, .86f, .64f));
	Isiq->SetSourceRadius(5);
	Isiq->VolumetricScatteringIntensity = .8f;
	bReplicates = true;
	bAlwaysRelevant = true;
}
void AIsiqRaketi::GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const {
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(AIsiqRaketi, P0, COND_InitialOnly);
}
AIsiqRaketi *AIsiqRaketi::At(UWorld *W, const FVector &Yer) {
	AIsiqRaketi *R = W->SpawnActor<AIsiqRaketi>(Yer, FRotator::ZeroRotator);
	if (!R) return nullptr;
	R->P0 = Yer + FVector(0, 0, 12500);
	R->SetLifeSpan(39);
	return R;
}
void AIsiqRaketi::Tick(float Dt) {
	Super::Tick(Dt);
	if (!bSes) {
		bSes = true;
		Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Model/isiq_raketi.isiq_raketi")));
		Ses::Cal(this, TEXT("raket_isiq_a"), P0 - FVector(0, 0, 9000), 6, 25);
	}
	Yas += Dt;
	constexpr double ALIS = 1.3, SON = 35;
	const double Y = FMath::Max(Yas - ALIS, 0.0);
	FVector P = P0 + (Balistika::Kulek * .7 * Y + FVector(FMath::Sin(Y * .9) * .7, FMath::Cos(Y * .7) * .7, -2.9 * Y)) * METR;
	if (Yas < ALIS) P.Z -= 7000 * FMath::Square(1 - Yas / ALIS); // qalxır
	SetActorLocationAndRotation(P, FRotator(FMath::Sin(Y * 1.1) * 5, Y * 20, FMath::Cos(Y * .9) * 5));
	Guc = Yas < ALIS ? 0 : FMath::Min(Y / .5, 1.0) * FMath::Clamp((SON - Yas) / 4, 0.0, 1.0);
	Isiq->SetWorldRotation(FRotator(-90 + FMath::Sin(Y * 1.1) * 3, 0, 0));
	Isiq->SetIntensity(float(36000 * Guc * (.9 + .1 * FMath::PerlinNoise1D(float(Yas * 9)))));
	Isiq->SetVisibility(Guc > 0);
	if (Guc > .1 && (TusT -= Dt) <= 0) {
		TusT = .28;
		if (AEffekt *F = AEffekt::Al(this)) F->Tustu(P / METR + FVector(0, 0, .6), .9, 5, .35, FVector(0, 0, .4));
	}
}

// ---------- maneə stansiyası ----------
AStansiya::AStansiya() {
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	bReplicates = true;
	bAlwaysRelevant = true;
}
void AStansiya::GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const {
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AStansiya, bIsleyir);
}
void AStansiya::GulleDeydi(const FGulle &, double Derinlik) {
	if (HasAuthority() && bIsleyir && Derinlik > .003 && --Can <= 0) Xarab();
}
void AStansiya::Partladi(double Kpa, const FVector &, ACanli *) {
	if (HasAuthority() && bIsleyir && Kpa > 320) Xarab();
}
void AStansiya::Xarab() {
	bIsleyir = false;
	OnRep_Isleyir();
}
void AStansiya::OnRep_Isleyir() {
	if (bIsleyir) return;
	if (AEffekt *F = AEffekt::Al(this)) {
		const FVector P = GetActorLocation() / METR + FVector(0, 0, 1.1);
		F->Toz(P, FVector::UpVector, EMat::Polad, 3);
		for (int32 I = 0; I < 5; I++) F->Qigilcim(P, FVector::UpVector);
		F->Yandir(P - FVector(0, 0, .6), .32, 40);
	}
}

// ---------- instancing ----------
AYigim::AYigim() {
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Kok"));
	RootComponent->SetMobility(EComponentMobility::Static);
}
UInstancedStaticMeshComponent *AYigim::Elave(UStaticMesh *M, const TArray<FTransform> &T, bool bToqqusma, float UzaqM, bool bKolge) {
	if (!M || !T.Num()) return nullptr;
	auto *C = NewObject<UInstancedStaticMeshComponent>(this, MakeUniqueObjectName(this, UInstancedStaticMeshComponent::StaticClass(), M->GetFName()), RF_Transactional);
	C->SetStaticMesh(M);
	C->SetMobility(EComponentMobility::Static);
	C->SetupAttachment(RootComponent);
	C->SetCollisionProfileName(bToqqusma ? TEXT("BlockAll") : TEXT("NoCollision"));
	C->SetCastShadow(bKolge);
	C->SetCanEverAffectNavigation(bToqqusma);
	C->WorldPositionOffsetDisableDistance = bToqqusma ? 6000 : 2500; // külək yalnız yaxında hesablanır
	C->ShadowCacheInvalidationBehavior = EShadowCacheInvalidationBehavior::Rigid;
	if (UzaqM > 0) C->SetCullDistances(int32(UzaqM * METR * .85), int32(UzaqM * METR));
	AddInstanceComponent(C);
	C->RegisterComponent();
	C->AddInstances(T, false, true);
	Hisse.Add(C);
	return C;
}
