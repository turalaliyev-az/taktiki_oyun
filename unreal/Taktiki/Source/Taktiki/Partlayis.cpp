#include "Partlayis.h"

#include "Canli.h"
#include "Dron.h"
#include "Dunya.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Effekt.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Fizika.h"
#include "Esger.h"
#include "Gulle.h"
#include "Muhit.h"
#include "Net/UnrealNetwork.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Oyuncu.h"
#include "Ses.h"
#include "TaktikiOyun.h"
#include "Hava.h"
#include "Texnika.h"

namespace Partlayis {
double CariTnt = 0;
const TCHAR *CariAd = nullptr;
void Goster(UWorld *W, const FVector &P, double Tnt, double Polad, bool bTop) {
	Ses::Partlayis(W, P * METR, 6.7 * FMath::LogX(10.0, Tnt / 7.0) + 7.0);
	if (AEffekt *F = AEffekt::Al(W)) F->Partlayis(P, Tnt);
	if (W->GetNetMode() != NM_Client) return;
	for (TActorIterator<ALampa> I(W); I; ++I) { // lampalar hər kompüterdə ayrıca sönür
		const double R = FVector::Dist(I->GetActorLocation(), P * METR) / METR;
		if (R < 60) I->Partladi(Tezyiq(Tnt, FMath::Max(R, .5)), P, nullptr);
	}
	UGulleSistemi *Gs = W->GetSubsystem<UGulleSistemi>();
	if (Polad > 0)
		for (int32 I = 0; I < (bTop ? 30 : 12); I++) Gs->Qelpe(P + FVector(0, 0, .4), FVector(Qauss(0, 1), Qauss(0, 1), FMath::Abs(Qauss(0, .45))).GetSafeNormal() * Ixtiyari(700, 1100), bTop ? .01 : .0004, nullptr);
}
void Partlat(UWorld *W, const FVector &P, double Tnt, double Polad, int32 Sayi, ACanli *Sahib) {
	if (!W || W->GetNetMode() == NM_Client) return;
	Goster(W, P, Tnt, Polad, Sayi == 0);
	ATaktikiOyun::PartlayisYay(W, P, Tnt, Polad, Sayi == 0);
	auto Aciq = [W](const FVector &A, const FVector &B) {
		FHitResult H;
		return !W->LineTraceSingleByChannel(H, A * METR, B * METR, KANAL_BAXIS);
	};
	const TArray<ACanli *> Cn = ACanli::Hami(W); // nüsxə: dalğa siyahını dəyişə bilər
	UGulleSistemi *Gs = W->GetSubsystem<UGulleSistemi>();
	for (ACanli *K : Cn) {
		if (K->bIcerde) continue; // zirehin içindədir
		const FVector Q = K->Merkez() / METR;
		const double R = FVector::Dist(P, Q);
		if (R > 160) continue;
		const bool bSag = K->Sagdir();
		K->Dalga(Tezyiq(Tnt, R) * (Aciq(P + FVector(0, 0, .6), Q) ? 1.0 : .45), P, Sahib);
		if (bSag && CariAd && !K->Sagdir()) K->Beden.Sebeb = CariAd;
	}
	for (TActorIterator<AActor> I(W); I; ++I)
		if (IHedef *H = Cast<IHedef>(*I)) {
			double R;
			if (const AHava *Hv = Cast<AHava>(*I)) { // modelin boş hissələri mühərrikin ölçüsünü şişirdir, ona görə öz ölçüləri götürülür
				R = FMath::Max(FVector::Dist(Hv->GetActorLocation() / METR, P) - Hv->N().R * .6, 0.0);
			} else if (const ATexnika *Tx = Cast<ATexnika>(*I)) {
				const FVector L = Tx->GetActorTransform().InverseTransformPositionNoScale(P * METR) / METR, Kn(Tx->N().Uz, Tx->N().En, Tx->N().Hund);
				R = FMath::Sqrt(FBox(FVector(-Kn.X, -Kn.Y, 0), Kn).ComputeSquaredDistanceToPoint(L));
			} else {
				FVector O, E;
				I->GetActorBounds(false, O, E);
				R = FMath::Sqrt(FBox(O - E, O + E).ComputeSquaredDistanceToPoint(P * METR)) / METR;
			}
			if (R < 60) CariTnt = Tnt, H->Partladi(Tezyiq(Tnt, FMath::Max(R, .5)), P, Sahib);
			if (ATexnika *Tx = Cast<ATexnika>(*I); Tx && Sayi == 0 && Polad > 1.5) Tx->QelpeDeydi(Polad * 190, R, FMath::Clamp(FMath::Pow(Polad / 15, .33), .7, 1.7), P, Sahib);
		}
	for (ACanli *K : Cn)
		if (AEsger *E = Cast<AEsger>(K); E && E->Sagdir()) E->SesEsitdi(P * METR, 400);
	if (ADunya *D = ADunya::Al(W)) D->BinaZerbe(P, Tnt, Sahib);
	// Qəlpələr. Gurney sürəti ≈ 1030 m/s. Hər canlıya düşən gözlənilən say N·A/(4πr²)·yan dəstə əmsalı; dəyənlər real qəlpə kimi atılır.
	if (Polad <= 0) return;
	const bool bTop = Sayi == 0;
	const double N = bTop ? Polad * 190.0 : double(Sayi), Mn = bTop ? .0015 : .00008, Mx = bTop ? .012 : .0004, Uzq = bTop ? 130.0 : 25.0;
	for (ACanli *K : Cn) {
		const FVector Q = K->Merkez() / METR;
		const double R = FMath::Max(FVector::Dist(P, Q), 1.0);
		if (R > Uzq || K->bIcerde) continue;
		const double G = N * K->Sahe() / (4 * UE_DOUBLE_PI * R * R) * 1.6;
		const int32 Say = FMath::Min(int32(G) + (FMath::FRand() < G - int32(G) ? 1 : 0), 9);
		for (int32 I = 0; I < Say; I++) {
			const FVector Hd = Q + FVector(Qauss(0, .16), Qauss(0, .16), Qauss(0, .3) * K->Sahe() * 2), A = P + FVector(0, 0, .5);
			Gs->Qelpe(A, (Hd - A).GetSafeNormal() * Ixtiyari(750, 1150), Ixtiyari(Mn, Mx), Sahib);
		}
	}
	for (int32 I = 0; I < (bTop ? 30 : 12); I++) Gs->Qelpe(P + FVector(0, 0, .4), FVector(Qauss(0, 1), Qauss(0, 1), FMath::Abs(Qauss(0, .45))).GetSafeNormal() * Ixtiyari(700, 1100), Ixtiyari(Mn, Mx) * 1.5, Sahib);
}
} // namespace Partlayis

// ---------- qumbara ----------
namespace {
TArray<TWeakObjectPtr<AQumbara>> Qumbaralar;
}
const TArray<TWeakObjectPtr<AQumbara>> &AQumbara::Hami() {
	Qumbaralar.RemoveAll([](const TWeakObjectPtr<AQumbara> &Q) { return !Q.IsValid(); });
	return Qumbaralar;
}
AQumbara::AQumbara() {
	PrimaryActorTick.bCanEverTick = true;
	Kure = CreateDefaultSubobject<USphereComponent>(TEXT("Kure"));
	RootComponent = Kure;
	Kure->InitSphereRadius(3.4f);
	Kure->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Kure->SetCollisionObjectType(ECC_PhysicsBody);
	Kure->SetCollisionResponseToAllChannels(ECR_Ignore);
	Kure->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Kure->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
	Kure->SetCanEverAffectNavigation(false);
	Kure->SetLinearDamping(.05f);
	Kure->SetAngularDamping(2.5f);
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Kure);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCanEverAffectNavigation(false);
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicatingMovement(true);
	SetNetUpdateFrequency(60);
}
void AQumbara::GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const {
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(AQumbara, T, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(AQumbara, bTustu, COND_InitialOnly);
}
void AQumbara::BeginPlay() {
	Super::BeginPlay();
	if (!HasAuthority()) Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, bTustu ? TEXT("/Game/Model/qumbara_t.qumbara_t") : TEXT("/Game/Model/qumbara.qumbara")));
}
FVector AQumbara::Suret() const { return Kure->GetPhysicsLinearVelocity() / METR; }
AQumbara *AQumbara::At(ACanli *S, const FVector &P, const FVector &V, bool bT, bool bZb) {
	FActorSpawnParameters Sp;
	Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AQumbara *Q = S->GetWorld()->SpawnActor<AQumbara>(AQumbara::StaticClass(), P, FRotator(Ixtiyari(0, 360), Ixtiyari(0, 360), 0), Sp);
	if (!Q) return nullptr;
	Q->Sahib = S;
	Q->bTustu = bT;
	Q->bZerbe = bZb;
	Q->T = bT ? 1.8 : (bZb ? 15.0 : 4.0);
	Q->Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, bT ? TEXT("/Game/Model/qumbara_t.qumbara_t") : TEXT("/Game/Model/qumbara.qumbara")));
	auto *Fm = NewObject<UPhysicalMaterial>(Q);
	Fm->Friction = .8f;
	Fm->Restitution = .28f;
	Q->Kure->SetPhysMaterialOverride(Fm);
	Q->Kure->SetMassOverrideInKg(NAME_None, .4f);
	Q->Kure->SetUseCCD(true);
	Q->Kure->SetSimulatePhysics(true);
	Q->Kure->SetPhysicsLinearVelocity(V * METR);
	Q->Kure->SetPhysicsAngularVelocityInRadians(bZb ? FVector::ZeroVector : FVector(Ixtiyari(-9, 9), 3, Ixtiyari(-9, 9)));
	if (bZb) {
		Q->Kure->SetNotifyRigidBodyCollision(true);
		Q->Kure->OnComponentHit.AddDynamic(Q, &AQumbara::Deydi);
	}
	if (!bT) Qumbaralar.Add(Q);
	return Q;
}
void AQumbara::Deydi(UPrimitiveComponent *, AActor *A, UPrimitiveComponent *, FVector, const FHitResult &) {
	if (A != Sahib.Get()) T = 0;
}
void AQumbara::Tick(float Dt) {
	Super::Tick(Dt);
	if (bZerbe && HasAuthority() && T > 0 && T < 14.9) { // zirehli bədəndən sıçrayıb keçməsin: canlıya toxunma ayrıca yoxlanır
		const FVector P = GetActorLocation();
		FHitResult H;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(QumbaraZerbe), true, this);
		if (GetWorld()->LineTraceSingleByChannel(H, P, P + Suret() * METR * Dt * 1.2 - FVector(0, 0, 4), KANAL_GULLE, Q) && !Cast<class ADron>(H.GetActor())) T = 0;
	}
	// yerə dəyəndə səs
	SesT -= Dt;
	static const FName Kohne("v");
	const double Vz = Suret().Z;
	if (SesT < 0 && Vz > .4 && T > .1) {
		SesT = .35;
		Ses::Cal(this, TEXT("metal"), GetActorLocation(), -10, 3, 1.5);
	}
	if (bBitdi || (T -= Dt) > 0) return;
	if (!HasAuthority() && !bTustu) return;
	bBitdi = true;
	const FVector P = GetActorLocation() / METR + FVector(0, 0, .05);
	if (bTustu) { // gövdə yerdə qalır, tüstü buraxır
		Ses::Cal(this, TEXT("fit"), P * METR, 2, 6, .5);
		if (AEffekt *F = AEffekt::Al(this)) F->Perde(P);
		if (HasAuthority()) SetLifeSpan(60);
		return;
	}
	Partlayis::Partlat(GetWorld(), P, .24, .20, 1500, Sahib.Get());
	Destroy();
}

// ---------- qumbaraatan və raket ----------
AMermi::AMermi() {
	PrimaryActorTick.bCanEverTick = true;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCanEverAffectNavigation(false);
	Isiq = CreateDefaultSubobject<UPointLightComponent>(TEXT("Isiq"));
	Isiq->SetupAttachment(Mesh);
	Isiq->SetRelativeLocation(FVector(0, 60, 0)); // modelin arxası +y
	Isiq->SetIntensityUnits(ELightUnits::Candelas);
	Isiq->SetIntensity(900);
	Isiq->SetAttenuationRadius(2200);
	Isiq->SetLightColor(FLinearColor(1, .62f, .30f));
	Isiq->SetCastShadows(false);
	Isiq->SetVisibility(false);
	bReplicates = true;
	bAlwaysRelevant = true;
}
void AMermi::GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const {
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(AMermi, P0, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(AMermi, V0, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(AMermi, SilahNo, COND_InitialOnly);
}
void AMermi::BeginPlay() {
	Super::BeginPlay();
	if (!HasAuthority()) Qur();
}
void AMermi::Qur() {
	const TArray<FSilah> &L = Silahlar::Hami();
	const FSilah &Sl = L[FMath::Min<int32>(SilahNo, L.Num() - 1)];
	Patron = Sl.Patron;
	bRaket = Sl.Mermi == EMermi::Raket;
	P = P0;
	V = V0;
	Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, bRaket ? TEXT("/Game/Silah/mermi_rpg_govde.mermi_rpg_govde") : TEXT("/Game/Silah/mermi_40_govde.mermi_40_govde")));
	Yerles();
}
void AMermi::Yerles() {
	const FVector Y = V.GetSafeNormal();
	SetActorLocationAndRotation(P * METR, FRotationMatrix::MakeFromYZ(-Y, FMath::Abs(Y.Z) > .99 ? FVector::ForwardVector : FVector::UpVector).ToQuat());
}
AMermi *AMermi::At(ACanli *S, const FVector &P, const FVector &Yon, const FSilah &Sl) {
	FActorSpawnParameters Sp;
	Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AMermi *M = S->GetWorld()->SpawnActor<AMermi>(AMermi::StaticClass(), P * METR, FRotator::ZeroRotator, Sp);
	if (!M) return nullptr;
	M->Sahib = S;
	M->P0 = P;
	M->V0 = Yon * Balistika::Patron(Sl.Patron).V0 + S->GetVelocity() / METR;
	if (const AOyuncu *O = Cast<AOyuncu>(S); O && O->Yerli() && O->bAtNis) M->Nis = O->AtNis, M->NisK = 1e9;
	M->SilahNo = uint8(Silahlar::No(Sl.Ad));
	M->Qur();
	return M;
}
void AMermi::ArxaQaz(ACanli *S, const FVector &P, const FVector &Yon) {
	UWorld *W = S->GetWorld();
	if (AEffekt *F = AEffekt::Al(W))
		for (int32 I = 0; I < 9; I++) F->Tustu(P - Yon * (.3 + I * .42), .5 + .26 * I, 1.6 + .22 * I, .5, -Yon * (7.0 - I * .5) + FMath::VRand() * .5);
	if (!S->HasAuthority()) return;
	for (ACanli *K : TArray<ACanli *>(ACanli::Hami(W))) {
		if (K == S || !K->Sagdir()) continue;
		const FVector D = K->Merkez() / METR - P;
		const double R = D.Size();
		if (R < 7 && FVector::DotProduct(D.GetSafeNormal(), -Yon) > .84) K->Dalga(70.0 / FMath::Max(R, .8), P, S);
	}
}
void AMermi::Yaz(const FVector &Pp, const AActor *Kim) const {
	if (NisK >= 0) GetWorld()->GetSubsystem<UGulleSistemi>()->Yaz({ Patron, FVector::Dist(P0, Nis), FMath::Min(NisK, FVector::Dist(Pp, Nis)), Yas, GetNameSafe(Kim), Cast<ACanli>(Kim) != nullptr });
}
void AMermi::Tick(float Dtf) {
	Super::Tick(Dtf);
	if (bKor) return;
	const FPatron &D = Balistika::Patron(Patron);
	AEffekt *Fx = AEffekt::Al(this);
	const int32 N = FMath::Clamp(FMath::CeilToInt(Dtf * 120), 1, 8);
	const double H = double(Dtf) / N;
	for (int32 K = 0; K < N; K++) {
		const bool bMotor = D.MotorA > 0 && Yas >= D.MotorT0 && Yas < D.MotorT1;
		if (bMotor) V += V.GetSafeNormal() * D.MotorA * H;
		Yas += H;
		const Balistika::FAddim R = Balistika::Addim(P, V, D.BC * Balistika::BC_SI, D.Eyri, H);
		FHitResult X;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(Mermi), true, this);
		if (Yol < 3 && Sahib.IsValid()) Q.AddIgnoredActor(Sahib.Get());
		if (GetWorld()->LineTraceSingleByChannel(X, P * METR, R.P * METR, KANAL_GULLE, Q)) {
			const FVector Y = V.GetSafeNormal();
			Yol += FVector::Dist(P, X.ImpactPoint / METR);
			P = X.ImpactPoint / METR - Y * .06;
			Yerles();
			if (Yol < (bRaket ? 5 : 14)) { // qoruyucu hələ açılmayıb
				bKor = true;
				Isiq->SetVisibility(false);
				Ses::Cal(this, TEXT("metal"), P * METR, 0, 5, .8);
				if (HasAuthority()) SetLifeSpan(12);
				return;
			}
			if (!HasAuthority()) { // partlayışı server göndərir
				bKor = true;
				SetActorHiddenInGame(true);
				Isiq->SetVisibility(false);
				return;
			}
			ACanli *S = Sahib.Get();
			UWorld *W = GetWorld();
			const FVector Pp = P;
			const bool bR = bRaket;
			ATexnika *Tx = Cast<ATexnika>(X.GetActor());
			AHava *Hv = Cast<AHava>(X.GetActor());
			Yaz(Pp, X.GetActor());
			if (bR && Tx) Tx->Vur(330, Pp, Y, S, S ? S->Teref : -1);
			if (Hv) Hv->Vur(bR ? 1.2 : .5, Pp, S);
			Destroy();
			if (bR) Partlayis::Partlat(W, Pp, .65, .25, 500, S);
			else Partlayis::Partlat(W, Pp, .055, .16, 320, S);
			return;
		}
		if (const ADunya *Dn = ADunya::Al(this); Dn && HasAuthority() && !Dn->Toqqusur(R.P) && R.P.Z < Dn->Hund(R.P.X, R.P.Y)) {
			ACanli *S = Sahib.Get();
			UWorld *W = GetWorld();
			const FVector Pp(R.P.X, R.P.Y, Dn->Hund(R.P.X, R.P.Y) + .1);
			const bool bR = bRaket;
			Yaz(Pp, Dn);
			Destroy();
			if (bR) Partlayis::Partlat(W, Pp, .65, .25, 500, S);
			else Partlayis::Partlat(W, Pp, .055, .16, 320, S);
			return;
		}
		Yol += FVector::Dist(P, R.P);
		if (bMotor && Fx)
			for (; IzM < Yol; IzM += 1.6) Fx->Tustu(R.P - V.GetSafeNormal() * (Yol - IzM + .5), .42, 2.4, .30);
		if (!bMotor) IzM = Yol;
		if (NisK >= 0) NisK = FMath::Min(NisK, FMath::PointDistToSegment(Nis, P, R.P));
		P = R.P;
		V = R.V;
	}
	Yerles();
	Isiq->SetVisibility(D.MotorA > 0 && Yas >= D.MotorT0 && Yas < D.MotorT1);
	if (!HasAuthority()) return;
	if (bRaket && Yas > 4.5) { // özünüməhv
		Yaz(P, nullptr);
		ACanli *S = Sahib.Get();
		UWorld *W = GetWorld();
		const FVector Pp = P;
		Destroy();
		Partlayis::Partlat(W, Pp, .65, .25, 500, S);
	} else if (Yas > 12 || (P.Z < -60 && !ADunya::Al(this))) {
		Destroy();
	}
}

// ---------- partlayıcı yük ----------
AYuk::AYuk() {
	PrimaryActorTick.bCanEverTick = true;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCanEverAffectNavigation(false);
	Isiq = CreateDefaultSubobject<UPointLightComponent>(TEXT("Isiq"));
	Isiq->SetupAttachment(Mesh);
	Isiq->SetRelativeLocation(FVector(2.6, 0, 11));
	Isiq->SetIntensityUnits(ELightUnits::Candelas);
	Isiq->SetIntensity(.5f);
	Isiq->SetAttenuationRadius(160);
	Isiq->SetLightColor(FLinearColor(1, .08f, .04f));
	Isiq->SetCastShadows(false);
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicatingMovement(true);
}
void AYuk::GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const {
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AYuk, Sahib);
}
void AYuk::BeginPlay() {
	Super::BeginPlay();
	Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Model/yuk.yuk")));
}
AYuk *AYuk::Qoy(ACanli *S, const FVector &P, const FVector &N, AActor *Hara) {
	FActorSpawnParameters Sp;
	Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AYuk *Y = S->GetWorld()->SpawnActor<AYuk>(AYuk::StaticClass(), P, FRotationMatrix::MakeFromZX(N, FMath::Abs(N.Z) > .9 ? S->GetActorForwardVector() : FVector::UpVector).Rotator(), Sp);
	if (!Y) return nullptr;
	Y->Sahib = S;
	if (Hara && Hara->GetRootComponent() && Hara->GetRootComponent()->Mobility == EComponentMobility::Movable) Y->AttachToActor(Hara, FAttachmentTransformRules::KeepWorldTransform);
	Ses::Cal(Y, TEXT("daraq_otur"), P, 0, 3);
	return Y;
}
void AYuk::Tick(float Dt) {
	Super::Tick(Dt);
	Yas += Dt;
	const double D = T >= 0 ? FMath::Clamp(T * .12, .12, 1.0) : 1.6;
	Isiq->SetVisibility(FMath::Fmod(Yas, D) < .08);
	if (T < 0 || !HasAuthority()) return;
	if ((SesT -= Dt) < 0) {
		SesT = D;
		Ses::Cal(this, TEXT("klik"), GetActorLocation(), 2, 5, 1.6);
	}
	if ((T -= Dt) <= 0) Partla();
}
void AYuk::Partla() {
	const FVector P = GetActorLocation() / METR + GetActorUpVector() * .15;
	UWorld *W = GetWorld();
	ACanli *S = Sahib;
	ATexnika *Tx = Cast<ATexnika>(GetAttachParentActor());
	Destroy();
	Partlayis::Partlat(W, P, TNT, .35, 700, S);
	if (!Tx) // altına, dayaqlarının yanına qoyulub
		for (ATexnika *X : ATexnika::Hami(W))
			if (const FVector L = X->GetActorTransform().InverseTransformPositionNoScale(P * METR) / METR; X->Sagdir() && !X->Agir() && FMath::Abs(L.X) < X->N().Uz + .9 && FMath::Abs(L.Y) < X->N().En + 1.1) Tx = X;
	if (Tx && Tx->Sagdir()) Tx->Dagit(!Tx->Agir(), S); // gövdəyə bərkidilmiş yük: texnika sıradan çıxır
}
