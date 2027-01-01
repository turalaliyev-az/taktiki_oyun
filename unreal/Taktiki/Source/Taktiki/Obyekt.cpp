#include "Obyekt.h"

#include "Canli.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Effekt.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Gulle.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Oyuncu.h"
#include "Partlayis.h"
#include "Ses.h"
#include "Sound/SoundWave.h"
#include "TaktikiOyun.h"

namespace {
UStaticMesh *Mdl(const TCHAR *A) { return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Model/%s.%s"), A, A)); }
} // namespace

// ---------- anbar / çən ----------
AAnbar::AAnbar() {
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Kok"));
	bReplicates = true;
	bAlwaysRelevant = true;
}
void AAnbar::GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const {
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AAnbar, bDagildi);
	DOREPLIFETIME(AAnbar, bYanir);
	DOREPLIFETIME(AAnbar, bCen);
}
void AAnbar::BeginPlay() {
	Super::BeginPlay();
	if (!HasAuthority()) Yig(), OnRep_Hal();
}
void AAnbar::OnRep_Hal() {
	if (!HasActorBegunPlay() && !HasAuthority() && !Hisse.Num()) return;
	if (bYanir && !bOd) {
		bOd = true;
		if (AEffekt *F = AEffekt::Al(this)) F->Yandir(GetActorLocation() / METR + FVector(0, 0, .3), .8, 90);
	}
	if (bDagildi) {
		for (auto &C : Hisse) C->DestroyComponent();
		Hisse.Reset();
	}
}
void AAnbar::Qur(bool b) {
	bCen = b;
	Can = b ? 6 : 14;
	Yig();
}
void AAnbar::Yig() {
	const bool b = bCen;
	auto Qoy = [this](const TCHAR *M, const FVector &P, double Yaw, double Bb = 1) {
		auto *C = NewObject<UStaticMeshComponent>(this);
		C->SetStaticMesh(Mdl(M));
		C->SetupAttachment(RootComponent);
		C->SetRelativeTransform(FTransform(FRotator(0, Yaw, 0), P, FVector(Bb)));
		C->SetCollisionProfileName(TEXT("BlockAll"));
		C->RegisterComponent();
		AddInstanceComponent(C);
		Hisse.Add(C);
	};
	if (b) { // yanacaq çəlləkləri
		for (int32 I = 0; I < 3; I++)
			for (int32 J = 0; J < 3; J++) Qoy(TEXT("celek"), FVector(I * 64 - 64 + J % 2 * 8, J * 64 - 64, 0), I * 40 + J * 77);
		for (int32 I = 0; I < 2; I++) Qoy(TEXT("celek"), FVector(I * 64 - 30, 0, 89), I * 90);
	} else { // sursat qutuları
		const FVector O = Mdl(TEXT("qutu_herbi"))->GetBoundingBox().GetSize(); // bir-birinə söykənmiş üç qat
		for (int32 K = 0; K < 3; K++)
			for (int32 I = 0; I < 4 - K; I++)
				for (int32 J = 0; J < 2; J++) Qoy(TEXT("qutu_herbi"), FVector((J - .5) * (O.X + 6), (I - (3 - K) * .5) * (O.Y + 5), K * (O.Z + .5)), (I * 7 + J * 5 + K * 3) % 5 - 2);
		for (int32 I = 0; I < 3; I++) Qoy(TEXT("patron_qutusu"), FVector(130, I * 50 - 50, 0), I * 31);
	}
}
void AAnbar::Alis() {
	if (YanT >= 0 || bDagildi) return;
	YanT = bCen ? 2.2 : 4.5;
	Qalan = bCen ? 2 : 7;
	bYanir = true;
	OnRep_Hal();
	ATaktikiOyun::Mesaj(this, bCen ? TEXT("Yanacaq alışdı, uzaqlaş!") : TEXT("Sursat yanır, uzaqlaş!"));
}
void AAnbar::GulleDeydi(const FGulle &B, double Dr) {
	if (!HasAuthority()) return;
	if (B.Sahib.IsValid() && B.Sahib->Teref == 1) return;
	if ((Can -= bCen ? 1 : .7) <= 0) {
		Vuran = B.Sahib;
		Alis();
	}
}
void AAnbar::Partladi(double Kpa, const FVector &, ACanli *Kim) {
	if (Kpa < 90 || bDagildi || !HasAuthority()) return;
	Vuran = Kim;
	Alis();
	YanT = FMath::Min(YanT, .35);
}
void AAnbar::Tick(float Dt) {
	Super::Tick(Dt);
	if (YanT < 0 || (YanT -= Dt) > 0) return;
	const FVector P = GetActorLocation() / METR + FVector(0, 0, .8);
	if (!bDagildi) {
		bDagildi = true;
		OnRep_Hal();
		Partlayis::Partlat(GetWorld(), P, bCen ? 9 : 16, 2, 900, Vuran.Get());
		YanT = .7;
		return;
	}
	if (Qalan-- <= 0) { // qalan mərmilər bir-bir partlayır
		YanT = -1;
		return;
	}
	Partlayis::Partlat(GetWorld(), P + FVector(Ixtiyari(-4, 4), Ixtiyari(-4, 4), Ixtiyari(-.5, 1)), Ixtiyari(.3, 1.6), .1, 300, Vuran.Get());
	YanT = Ixtiyari(.3, 2.4);
}

// ---------- yük maşını ----------
AMasin::AMasin() {
	PrimaryActorTick.bCanEverTick = true;
	Kok = CreateDefaultSubobject<USceneComponent>(TEXT("Kok"));
	RootComponent = Kok;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Kok);
	Mesh->SetRelativeRotation(FRotator(0, 90, 0)); // modelin burnu Unreal -Y tərəfdədir
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCanEverAffectNavigation(false); // gedən maşın yol torunu hər kadr dəyişməsin
	Qab = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Qab"));
	Qab->SetupAttachment(Kok);
	Qab->SetRelativeRotation(FRotator(0, 90, 0));
	Qab->SetVisibility(false);
	Qab->SetHiddenInGame(true);
	Qab->SetCastShadow(false);
	Qab->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Qab->SetCanEverAffectNavigation(false);
	for (int32 I = 0; I < 2; I++) {
		auto *F = CreateDefaultSubobject<USpotLightComponent>(FName(*FString::Printf(TEXT("Fara%d"), I)));
		F->SetupAttachment(Kok);
		F->SetRelativeLocationAndRotation(FVector(360, I ? 85 : -85, 105), FRotator(-5, 0, 0));
		F->SetIntensityUnits(ELightUnits::Candelas);
		F->SetIntensity(9000);
		F->SetAttenuationRadius(4500);
		F->SetOuterConeAngle(24);
		F->SetInnerConeAngle(8);
		F->SetCastShadows(I == 0);
		F->VolumetricScatteringIntensity = 2;
		Fara.Add(F);
	}
	Ses_ = CreateDefaultSubobject<UAudioComponent>(TEXT("Ses"));
	Ses_->SetupAttachment(Kok);
	Ses_->bAutoActivate = false;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicatingMovement(true);
	SetNetUpdateFrequency(60);
}
void AMasin::GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const {
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AMasin, bDagildi);
	DOREPLIFETIME(AMasin, bMuherrik);
	DOREPLIFETIME(AMasin, bDayandi);
}
void AMasin::BeginPlay() {
	Super::BeginPlay();
	Mesh->SetStaticMesh(Mdl(TEXT("masin")));
	Qab->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Xerite/Mesh/masin_qab.masin_qab")));
}
/// Yanma və dağılma görüntüsü: server və müştəri
void AMasin::OnRep_Hal() {
	AEffekt *F = AEffekt::Al(this);
	if (bMuherrik && !bOd) {
		bOd = true;
		if (F) F->Yandir((GetActorLocation() + GetActorForwardVector() * 250) / METR + FVector(0, 0, 1), .35, 60);
	}
	if (!bDagildi || bYandi) return;
	bYandi = true;
	if (F) F->Yandir(GetActorLocation() / METR + FVector(0, 0, .6), 1.1, 180);
	for (auto &X : Fara) X->SetVisibility(false);
	Mesh->SetOverlayMaterial(nullptr);
	for (int32 I = 0; I < Mesh->GetNumMaterials(); I++) Mesh->SetMaterial(I, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Material/yanmis.yanmis")));
}
void AMasin::Qur(const TArray<FVector> &Yl, double Geri, double Sr, int32 Sn) {
	Yol = Yl;
	Vm = Sr;
	Sira = Sn;
	S = -Geri;
	for (int32 I = 1; I < Yol.Num(); I++) Uz += FVector::Dist2D(Yol[I - 1], Yol[I]) / METR;
	SetActorLocation(Nokte(S));
}
FVector AMasin::Nokte(double Sx) const {
	if (Sx <= 0) return Yol[0] + (Yol[1] - Yol[0]).GetSafeNormal2D() * Sx * METR;
	for (int32 I = 1; I < Yol.Num(); I++) {
		const double L = FVector::Dist2D(Yol[I - 1], Yol[I]) / METR;
		if (Sx <= L || I == Yol.Num() - 1) return FMath::Lerp(Yol[I - 1], Yol[I], FMath::Clamp(Sx / L, 0.0, 1.0));
		Sx -= L;
	}
	return Yol.Last();
}
void AMasin::Dayan() {
	if (bDayandi) return;
	bDayandi = true;
	DusT = Ixtiyari(1.0, 2.2);
}
void AMasin::GulleDeydi(const FGulle &B, double Dr) {
	if (!HasAuthority()) return;
	if (B.Sahib.IsValid() && B.Sahib->Teref == 1) return;
	Dayan();
	if (Dr > .001 && ++Zerbe > 26 && !bMuherrik) { // mühərrik
		bMuherrik = true;
		OnRep_Hal();
	}
}
void AMasin::Partladi(double Kpa, const FVector &, ACanli *Kim) {
	if (!HasAuthority()) return;
	if (Kpa > 8) Dayan();
	if (Kpa < 130 || bDagildi) return;
	bDagildi = true;
	const FVector P = GetActorLocation() / METR;
	OnRep_Hal();
	SetActorRotation(GetActorRotation() + FRotator(Ixtiyari(-4, 4), Ixtiyari(-14, 14), Ixtiyari(-7, 7)));
	Partlayis::Partlat(GetWorld(), P + FVector(0, 0, 1.2), 3, 1.5, 500, Kim);
}
void AMasin::SesYenile() {
	if (!Ses_->IsPlaying() && !bDagildi && !bMuherrik) {
		if (auto *W = LoadObject<USoundWave>(nullptr, TEXT("/Game/Ses/muherrik.muherrik"), nullptr, LOAD_NoWarn | LOAD_Quiet)) {
			W->bLooping = true;
			Ses_->SetSound(W);
			Ses_->Play();
		}
	}
	const double M = FVector::Dist(Ses::Dinleyici(GetWorld()), GetActorLocation()) / METR;
	Ses_->SetVolumeMultiplier(float(FMath::Min(1.0, 14 / FMath::Max(M, 1.0)) * (bDagildi || bMuherrik ? 0 : .5 + .5 * V / Vm)));
	Ses_->SetPitchMultiplier(float(.8 + .4 * V / Vm));
}
void AMasin::Tick(float Dt) {
	Super::Tick(Dt);
	if (!HasAuthority()) { // yeri serverdən gəlir, burada yalnız səsi hesablanır
		V = FMath::FInterpConstantTo(V, bDayandi || bDagildi ? 0 : Vm, Dt, bDayandi ? 7 : 2.5);
		SesYenile();
		return;
	}
	if (!Yol.Num()) return;
	SesYenile();
	V = FMath::FInterpConstantTo(V, bDayandi || bDagildi ? 0 : Vm, Dt, bDayandi ? 7 : 2.5);
	if (V > .05 && !bCatdi) {
		S += V * Dt;
		auto Yer = [&](const FVector &P) {
			FHitResult H;
			FCollisionQueryParams Q(NAME_None, false, this);
			return GetWorld()->LineTraceSingleByChannel(H, FVector(P.X, P.Y, P.Z + 1500), FVector(P.X, P.Y, P.Z - 4000), ECC_Visibility, Q) ? FVector(H.ImpactPoint) : P;
		};
		const FVector A = Yer(Nokte(S + 2)), B = Yer(Nokte(S - 2)), D = A - B;
		SetActorLocation(FMath::VInterpTo(GetActorLocation(), (A + B) * .5, Dt, V < 1 ? 50 : 12));
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), D.Rotation(), Dt, 5));
		if (S > Uz - 2) bCatdi = true;
	}
	if (DusT > 0 && (DusT -= Dt) <= 0 && Dusdu) {
		Qab->SetCanEverAffectNavigation(true); // dayanıb: əsgərlər yanından dolanır
		Dusdu(this);
	}
}

// ---------- bayraq ----------
ABayraq::ABayraq() {
	PrimaryActorTick.bCanEverTick = true;
	Direk = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Direk"));
	RootComponent = Direk;
	Direk->SetMobility(EComponentMobility::Movable);
	Direk->SetCollisionProfileName(TEXT("BlockAll"));
	Direk->SetCanEverAffectNavigation(false);
	Parca = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Parca"));
	Parca->SetupAttachment(Direk);
	Parca->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Parca->SetCanEverAffectNavigation(false);
	Parca->SetBoundsScale(1.4f);
	Parca->SetVisibility(false);
	bReplicates = true;
	bAlwaysRelevant = true;
}
void ABayraq::GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const {
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABayraq, bQalxir);
}
void ABayraq::BeginPlay() {
	Super::BeginPlay();
	Direk->SetStaticMesh(Mdl(TEXT("bayraq_direk")));
	Parca->SetStaticMesh(Mdl(TEXT("bayraq")));
	Parca->SetRelativeLocation(FVector(6, 0, Y));
}
void ABayraq::OnRep_Qalx() { Parca->SetVisibility(bQalxir); }
void ABayraq::Et(AOyuncu *O) {
	if (bQalxir) return;
	bQalxir = true;
	OnRep_Qalx();
	ATaktikiOyun::Mesaj(this, TEXT("Bayraq qalxır!"));
}
void ABayraq::Hazir() {
	bQalxir = true;
	Y = HUND;
	Parca->SetRelativeLocation(FVector(6, 0, Y));
	OnRep_Qalx();
}
void ABayraq::Tick(float Dt) {
	Super::Tick(Dt);
	if (!bQalxir || Y >= HUND) return;
	Y = FMath::Min(Y + (HUND - ALT) / 7 * Dt, HUND); // yeddi saniyəyə dirəyin başına çatır
	Parca->SetRelativeLocation(FVector(6, 0, Y));
	if ((SesT -= Dt) < 0) { // kəndir çarxı
		SesT = .55;
		Ses::Cal(this, TEXT("toxunma"), GetActorLocation() + FVector(0, 0, 120), 1.2, 4);
	}
}

// ---------- əl ilə götürülən ----------
AEsyaEl::AEsyaEl() {
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetCollisionProfileName(TEXT("BlockAll"));
	Mesh->SetCanEverAffectNavigation(false);
	Isiq = CreateDefaultSubobject<UPointLightComponent>(TEXT("Isiq"));
	Isiq->SetupAttachment(Mesh);
	Isiq->SetRelativeLocation(FVector(0, 0, 70));
	Isiq->SetIntensityUnits(ELightUnits::Candelas);
	Isiq->SetIntensity(1.2f);
	Isiq->SetAttenuationRadius(220);
	Isiq->SetLightColor(FLinearColor(.4f, 1, .6f));
	Isiq->SetCastShadows(false);
	bReplicates = true;
	bAlwaysRelevant = true;
}
void AEsyaEl::GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const {
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AEsyaEl, bSened);
	DOREPLIFETIME(AEsyaEl, bGoturuldu);
}
void AEsyaEl::BeginPlay() {
	Super::BeginPlay();
	if (!HasAuthority()) Qur(bSened), OnRep_Gotur();
}
void AEsyaEl::Qur(bool b) {
	bSened = b;
	Mesh->SetStaticMesh(Mdl(b ? TEXT("sened") : TEXT("qutu_herbi")));
}
FString AEsyaEl::ElYazi() const { return bSened ? TEXT("sənədləri götür") : TEXT("sursat götür"); }
void AEsyaEl::Et(AOyuncu *O) {
	if (bSened) {
		bGoturuldu = true;
		SetActorHiddenInGame(true);
		Ses::Cal(this, TEXT("toxunma"), GetActorLocation(), 2, 3);
		ATaktikiOyun::Mesaj(this, TEXT("Sənədlər götürüldü"));
	} else if (GetWorld()->GetTimeSeconds() - SonT > 2) {
		SonT = GetWorld()->GetTimeSeconds();
		O->KlientSursat(); // patronun sayını oyunçunun öz kompüteri aparır
	}
}
