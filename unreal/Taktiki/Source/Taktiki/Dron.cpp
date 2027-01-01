#include "Dron.h"

#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Effekt.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Esger.h"
#include "Fizika.h"
#include "Net/UnrealNetwork.h"
#include "Oyuncu.h"
#include "Partlayis.h"
#include "Ses.h"
#include "Sound/SoundWave.h"
#include "TaktikiOyun.h"

ADron::ADron() {
	PrimaryActorTick.bCanEverTick = true;
	Qab = CreateDefaultSubobject<UBoxComponent>(TEXT("Qab"));
	RootComponent = Qab;
	Qab->InitBoxExtent(FVector(24, 26, 9));
	Qab->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Qab->SetCollisionObjectType(ECC_WorldDynamic);
	Qab->SetCollisionResponseToAllChannels(ECR_Ignore);
	Qab->SetCollisionResponseToChannel(KANAL_GULLE, ECR_Block);
	Qab->SetCanEverAffectNavigation(false);
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Qab);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCanEverAffectNavigation(false);
	Mesh->SetOwnerNoSee(true); // öz kamerasına düşməsin
	for (int32 I = 0; I < 4; I++) {
		auto *C = CreateDefaultSubobject<UStaticMeshComponent>(FName(*FString::Printf(TEXT("Per%d"), I)));
		C->SetupAttachment(Mesh);
		C->SetRelativeLocation(FVector((I < 2 ? 1 : -1) * 15.5, (I % 2 ? 1 : -1) * 17, 4.9));
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCanEverAffectNavigation(false);
		C->SetCastShadow(false);
		C->SetOwnerNoSee(true);
		Per.Add(C);
	}
	Kam = CreateDefaultSubobject<UCameraComponent>(TEXT("Kamera"));
	Kam->SetupAttachment(Qab);
	Kam->SetRelativeLocation(FVector(13, 0, -4));
	Kam->SetFieldOfView(62);
	Kam->bUsePawnControlRotation = false;
	Ses_ = CreateDefaultSubobject<UAudioComponent>(TEXT("Ses"));
	Ses_->SetupAttachment(Qab);
	Ses_->bAutoActivate = false;
	Ses_->bOverrideAttenuation = true;
	Ses_->AttenuationOverrides.bAttenuate = false;
	Ses_->AttenuationOverrides.bSpatialize = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(30);
}
void ADron::GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const {
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADron, Pilot);
	DOREPLIFETIME(ADron, bDusdu);
	DOREPLIFETIME_CONDITION(ADron, Nt, COND_SkipOwner);
}
void ADron::BeginPlay() {
	Super::BeginPlay();
	Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Model/dron.dron")));
	for (auto &C : Per) C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Model/dron_per.dron_per")));
	if (auto *W = LoadObject<USoundWave>(nullptr, TEXT("/Game/Ses/dron.dron"), nullptr, LOAD_NoWarn | LOAD_Quiet)) {
		W->bLooping = true;
		Ses_->SetSound(W);
		Ses_->SetVolumeMultiplier(.001f);
		Ses_->Play();
	}
	V = FVector(0, 0, 3.5);
}
ADron *ADron::Burax(AOyuncu *O, const FVector &P, double Yaw) {
	FActorSpawnParameters Sp;
	Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Sp.Owner = O;
	ADron *D = O->GetWorld()->SpawnActorDeferred<ADron>(ADron::StaticClass(), FTransform(FRotator(0, Yaw, 0), P), O, O, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!D) return nullptr;
	D->Pilot = O;
	D->Nt.P = P;
	D->Nt.Yaw = float(Yaw);
	D->FinishSpawning(FTransform(FRotator(0, Yaw, 0), P));
	return D;
}

// ---------- rabitə ----------
/// Alınan siqnalın küydən üstünlüyü. Sərbəst fəzada itki: 20·lg(d km) + 20·lg(f MHz) + 32.44 dB
double ADron::Rabite() const {
	const ATaktikiOyun *G = ATaktikiOyun::Al(this);
	if (!Pilot || !G) return 1;
	auto Dbm = [](double W) { return 10 * FMath::LogX(10.0, W * 1000); };
	auto Itki = [](double M) { return 20 * FMath::LogX(10.0, FMath::Max(M, 1.0) / 1000) + 20 * FMath::LogX(10.0, 2400.0) + 32.44; };
	const FVector P = GetActorLocation(), O = Pilot->GetActorLocation();
	double Kuy = FMath::Pow(10.0, -100 / 10.0);
	if (const AStansiya *S = G->Stansiya(); S && S->bIsleyir && G->S && G->S->bReb) { // 60 Vt geniş zolaqlı maneə; 24 dB: tezlik sıçrayışının qazancı
		const double M = FMath::Min(FVector::Dist(S->GetActorLocation(), P), FVector::Dist(S->GetActorLocation(), O)) / METR;
		Kuy += FMath::Pow(10.0, (Dbm(60) - Itki(M) - 24) / 10);
	}
	const double Snr = Dbm(2) - Itki(FVector::Dist(P, O) / METR) - 10 * FMath::LogX(10.0, Kuy);
	return FMath::Clamp((Snr - 2) / 14, 0.0, 1.0) * (bGorus ? 1 : .75);
}

// ---------- pilotun idarəsi ----------
void ADron::Dondur(double X, double Y) {
	const double K = FMath::Tan(FMath::DegreesToRadians(Kam->FieldOfView * .5)) / FMath::Tan(FMath::DegreesToRadians(44.0));
	AddActorWorldRotation(FRotator(0, FMath::RadiansToDegrees(X * K), 0));
	Meyl = FMath::Clamp(Meyl + Y * K, -1.55, .35);
}
void ADron::Yaxinlas(int32 N) { Kam->SetFieldOfView(float(FMath::Clamp(Kam->FieldOfView * FMath::Pow(N > 0 ? .84 : 1.19, FMath::Abs(N)), 8.0, 62.0))); }
double ADron::Boyutme() const { return FMath::Tan(FMath::DegreesToRadians(31.0)) / FMath::Tan(FMath::DegreesToRadians(Kam->FieldOfView * .5)); }
void ADron::Qayit(const TCHAR *Niye) {
	if (bEvde) return;
	bEvde = true;
	QayT = 0;
	if (Niye) ATaktikiOyun::MesajY(this, Niye, TEXT("Dron"));
}
bool ADron::NisanYeri(FHitResult &H) const {
	FCollisionQueryParams Q(SCENE_QUERY_STAT(DronNisan), false, this);
	const FVector A = Kam->GetComponentLocation();
	return GetWorld()->LineTraceSingleByChannel(H, A, A + Kam->GetForwardVector() * 150000, KANAL_GULLE, Q);
}
double ADron::Hund() const {
	FHitResult H;
	const FVector A = GetActorLocation();
	return GetWorld()->LineTraceSingleByChannel(H, A, A - FVector(0, 0, 40000), KANAL_BAXIS) ? H.Distance / METR : 0;
}
bool ADron::DusmeYeri(FVector &P) const {
	FVector A = GetActorLocation() - FVector(0, 0, 14), W = V * METR;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(DronAtma), false, this);
	constexpr double H = .09;
	for (int32 I = 0; I < 90; I++) {
		const FVector B = A + W * H - FVector(0, 0, 490 * H * H);
		W.Z -= 980 * H;
		W *= 1 - .05 * H;
		FHitResult X;
		if (GetWorld()->LineTraceSingleByChannel(X, A, B, KANAL_GULLE, Q)) {
			P = X.ImpactPoint;
			return true;
		}
		A = B;
	}
	return false;
}
void ADron::At() {
	if (bEvde || bDusdu) return;
	if (Qumbara <= 0) {
		ATaktikiOyun::MesajY(this, TEXT("Asqı boşdur. Qayıtsın (G): yenidən yüklənir."), TEXT("Dron"));
		return;
	}
	Qumbara--;
	Ses::Ui(this, TEXT("klik"), -6, .8);
	ServerAt(GetActorLocation() - FVector(0, 0, 14), V);
}
void ADron::ServerAt_Implementation(FVector_NetQuantize100 P, FVector_NetQuantize100 Vs) {
	if (Pilot && Pilot->Sagdir() && !bDusdu && FVector::Dist(P, GetActorLocation()) < 1500) AQumbara::At(Pilot, P, Vs, false, true);
}
void ADron::ServerYer_Implementation(const FDronNet &X) {
	if (bDusdu) return;
	Nt = X;
}
void ADron::ServerBitdi_Implementation() {
	if (Pilot && Pilot->Dron == this) Pilot->Dron = nullptr;
	Destroy();
}

/// Uçuş: istənilən sürətə tədricən çatır, külək aparır, divara toxunanda geri itələnir
void ADron::Uc(double Dt) {
	if (bBitdi) return;
	const FVector P = GetActorLocation(), O = Pilot->GetActorLocation();
	Batareya -= Dt;
	if ((EsitT -= Dt) <= 0) {
		EsitT = .3;
		FHitResult H;
		bGorus = !GetWorld()->LineTraceSingleByChannel(H, Pilot->Goz() + FVector(0, 0, 30), P, KANAL_BAXIS);
	}
	Keyf = FMath::FInterpTo(Keyf, Rabite(), Dt, 5);
	ItkiT = Keyf < .12 ? ItkiT + Dt : FMath::Max(ItkiT - Dt * 2, 0.0);
	if (ItkiT > 3 && !bEvde) {
		Qayit(Keyf < .12 && ATaktikiOyun::Al(this)->S->bReb ? TEXT("Rabitə itdi: düşmənin maneə stansiyası işləyir. Avtomatik qayıdış.") : TEXT("Rabitə itdi. Avtomatik qayıdış."));
		Pilot->DronaKec(false);
	}
	if (Batareya < 40) Qayit(TEXT("Batareya azdır, qayıdır."));
	FVector Ist = FVector::ZeroVector;
	if (bEvde) { // əvvəl hündürlük, sonra pilotun üstü, sonra eniş
		const FVector Q = (O + FVector(0, 0, 2200) - P) / METR;
		const double Yt = Q.Size2D();
		Ist = Q.GetClampedToMaxSize(13);
		if (Yt > 4 && Q.Z > 5) Ist = FVector(Ist.X * .25, Ist.Y * .25, 7);
		if (Yt < 3.5) Ist = FVector(Q.X, Q.Y, -6);
		if ((Yt < 3.5 && P.Z < O.Z + 190) || (QayT += Dt) > 70) {
			bBitdi = true; // server silənə qədər bir neçə kadr keçir: təkrar sayılmasın
			Pilot->DronBitdi(true);
			ServerBitdi();
			return;
		}
	} else if (Pilot->Dronda() && Keyf > .12) {
		auto B = [this](const FKey &K) { return Pilot->DuymeBasili(K) ? 1.0 : 0.0; };
		const double Sr = (B(EKeys::LeftShift) > 0 ? 19 : 11) * FMath::Clamp(Kam->FieldOfView / 62, .30, 1.0);
		Ist = FRotator(0, GetActorRotation().Yaw, 0).RotateVector(FVector(B(EKeys::W) - B(EKeys::S), B(EKeys::D) - B(EKeys::A), 0).GetClampedToMaxSize(1) * Sr);
		Ist.Z = (B(EKeys::SpaceBar) - B(EKeys::LeftControl)) * 6;
	}
	V = FMath::Lerp(V, Ist + Balistika::Kulek * .10, FMath::Clamp(Dt * 2.0, 0.0, 1.0));
	FHitResult H;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(DronUc), false, this);
	Q.AddIgnoredActor(Pilot);
	const FVector Yeni = P + V * Dt * METR;
	if (GetWorld()->SweepSingleByChannel(H, P, Yeni, FQuat::Identity, KANAL_BAXIS, FCollisionShape::MakeSphere(26), Q)) {
		if (H.bStartPenetrating) SetActorLocation(P + H.Normal * (H.PenetrationDepth + 1));
		else SetActorLocation(H.Location + H.Normal * 1);
		V = (V - H.Normal * FVector::DotProduct(V, H.Normal)) * .6 + H.Normal * .6;
	} else {
		SetActorLocation(FVector(Yeni.X, Yeni.Y, FMath::Min(Yeni.Z, O.Z + 15000)));
	}
	Kam->SetWorldRotation(FRotator(FMath::RadiansToDegrees(Meyl), GetActorRotation().Yaw, 0)); // kamera sabitləşdirilib
	if ((TaraT -= Dt) <= 0) {
		TaraT = .35;
		Tara();
	}
	FDronNet X;
	X.P = GetActorLocation();
	X.V = V * METR;
	X.Yaw = float(GetActorRotation().Yaw);
	if (HasAuthority()) Nt = X;
	else if ((NetT -= Dt) <= 0) NetT = .05, ServerYer(X);
}
/// Kadrda seçilən düşmənlər bütün komandaya göstərilir
void ADron::Tara() {
	FHitResult H;
	NisanM = NisanYeri(H) ? H.Distance / METR : -1;
	Gorunen = 0;
	if (!Pilot->Dronda() || Keyf < .3) return;
	const AMuhit *Mh = AMuhit::Al(GetWorld());
	const FVector A = Kam->GetComponentLocation(), I = Kam->GetForwardVector();
	const double Fv = FMath::DegreesToRadians(Kam->FieldOfView), C = FMath::Cos(Fv * .52);
	TArray<ACanli *> L;
	for (ACanli *K : ACanli::Hami(GetWorld())) {
		const AEsger *E = Cast<AEsger>(K);
		if (K->Teref == Pilot->Teref || !K->Sagdir() || (E && !E->Doyuscu())) continue;
		const FVector D = K->Merkez() - A;
		const double M = D.Size() / METR;
		if (M > 420 || FVector::DotProduct(D.GetSafeNormal(), I) < C || 1.7 / M / (2 * FMath::Tan(Fv * .5)) < .0065) continue;
		if (Mh && Mh->Gecedir() && !Pilot->Istilik() && M > 25 && Mh->Isiqlanma(K->Merkez()) < .15) continue; // gecə adi kamera seçmir
		if (GetWorld()->LineTraceSingleByChannel(H, A, K->Merkez() + FVector(0, 0, 25), KANAL_BAXIS)) continue;
		L.Add(K);
	}
	Gorunen = L.Num();
	if (L.Num()) Pilot->ServerKesf(L);
}

// ---------- zədə ----------
void ADron::GulleDeydi(const FGulle &, double) {
	if (!HasAuthority() || bDusdu) return;
	if (AEffekt *F = AEffekt::Al(this)) F->Qigilcim(GetActorLocation() / METR, FVector::UpVector);
	if (--Can <= 0) Vuruldu_();
}
void ADron::Partladi(double Kpa, const FVector &, ACanli *) {
	if (HasAuthority() && !bDusdu && Kpa > 14) Vuruldu_();
}
void ADron::Vuruldu_() {
	bDusdu = true;
	if (Pilot && Pilot->Dron == this && !Pilot->Yerli()) Pilot->KlientDronItdi();
	OnRep_Dusdu();
	SetLifeSpan(45);
}
void ADron::OnRep_Dusdu() {
	if (!bDusdu) return;
	if (!Pilot || !Pilot->Yerli()) V = FVector(Nt.V) / METR;
	Ses::Cal(this, TEXT("metal"), GetActorLocation(), 4, 8);
	if (AEffekt *F = AEffekt::Al(this))
		for (int32 I = 0; I < 3; I++) F->Qigilcim(GetActorLocation() / METR, FMath::VRand());
	if (Pilot && Pilot->Yerli()) Pilot->DronBitdi(false);
}
/// Vurulandan sonra: fırlana-fırlana düşür, yerdə qalır
void ADron::Dus(double Dt) {
	Ses_->SetVolumeMultiplier(FMath::FInterpTo(Ses_->VolumeMultiplier, 0.f, float(Dt), 3));
	if (YerdeT >= 0) return;
	V.Z -= 9.81 * Dt;
	V *= 1 - .25 * Dt;
	const FVector P = GetActorLocation(), B = P + V * Dt * METR;
	FHitResult H;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(DronDus), false, this);
	if (GetWorld()->LineTraceSingleByChannel(H, P, B - FVector(0, 0, 6), KANAL_BAXIS, Q)) {
		YerdeT = 0;
		SetActorLocationAndRotation(H.ImpactPoint + H.ImpactNormal * 5, FRotationMatrix::MakeFromZX(H.ImpactNormal, GetActorForwardVector()).ToQuat() * FQuat(FVector::ForwardVector, .45));
		Ses::Cal(this, TEXT("metal"), P, 2, 7);
		if (AEffekt *F = AEffekt::Al(this)) {
			F->Toz(H.ImpactPoint / METR, H.ImpactNormal, EMat::Torpaq, 1);
			F->Qigilcim(H.ImpactPoint / METR, H.ImpactNormal);
			F->Yandir(H.ImpactPoint / METR, .12, 12);
		}
		return;
	}
	SetActorLocation(B);
	AddActorLocalRotation(FRotator(210 * Dt, 340 * Dt, 160 * Dt));
}

void ADron::Tick(float Dtf) {
	Super::Tick(Dtf);
	const double Dt = FMath::Min(double(Dtf), .05);
	if (bDusdu) return Dus(Dt);
	if (HasAuthority() && (!Pilot || !Pilot->Sagdir())) return Vuruldu_();
	const bool bMenim = Pilot && Pilot->Yerli();
	if (bMenim) {
		Uc(Dt);
		if (!IsValid(this) || IsActorBeingDestroyed()) return;
	} else {
		V = FVector(Nt.V) / METR;
		SetActorLocationAndRotation(FMath::VInterpTo(GetActorLocation(), FVector(Nt.P) + V * METR * .06, Dt, 10), FRotator(0, FMath::FixedTurn(GetActorRotation().Yaw, Nt.Yaw, Dt * 300), 0));
	}
	if (HasAuthority() && (NetT -= Dt) <= 0) { // düşmən vızıltını eşidir, görəndə atır
		NetT = .5;
		for (ACanli *K : ACanli::Hami(GetWorld()))
			if (AEsger *E = Cast<AEsger>(K); E && Pilot && E->Teref != Pilot->Teref) E->DronEsitdi(this);
	}
	// görünüş və səs
	const FVector Yv = GetActorRotation().UnrotateVector(V);
	Mesh->SetRelativeRotation(FMath::RInterpTo(Mesh->GetRelativeRotation(), FRotator(-Yv.X * 1.5, 0, Yv.Y * 1.5), Dtf, 5));
	PerA = FMath::Fmod(PerA + Dt * 5200, 360.0);
	for (int32 I = 0; I < Per.Num(); I++) Per[I]->SetRelativeRotation(FRotator(0, (I == 0 || I == 3 ? 1 : -1) * PerA + I * 50, 0));
	const double M = FVector::Dist(Ses::Dinleyici(GetWorld()), GetActorLocation()) / METR;
	Ses_->SetVolumeMultiplier(float(FMath::Max(.55 * FMath::Min(1.0, 5 / FMath::Max(M, .5)) * (1 - .85 * Ses::Kar) * Ses::Ana, .0011)));
	Ses_->SetPitchMultiplier(float(FMath::FInterpTo(double(Ses_->PitchMultiplier), .94 + .012 * V.Size() + .02 * FMath::Max(V.Z, 0.0), Dt, 4)));
}
