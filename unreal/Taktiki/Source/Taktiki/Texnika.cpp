#include "Texnika.h"

#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dunya.h"
#include "Effekt.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Esger.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Hava.h"
#include "Menyu.h"
#include "Minik.h"
#include "Oyuncu.h"
#include "Partlayis.h"
#include "Qosun.h"
#include "Ses.h"
#include "Sound/SoundWave.h"
#include "TaktikiOyun.h"
#include "YerMesh.h"
#include "Zerbe.h"

const FTexNov &TexNov(ETex T) {
	static const FTexNov L[] = {
		{ TEXT("T-72 tankı"), TEXT("tank"), 13.5, 2.2, 1.7, 26, 22, 6, -6, 14, 1.75, 3.45, 2.25, 430, 75, 40, 42, true, 2600 },
		{ TEXT("Piyada döyüş maşını"), TEXT("pdm"), 16, 3.2, 2.4, 34, 35, 30, -5, 55, 1.55, 3.25, 2.1, 32, 16, 14, 8, true, 2000 },
		{ TEXT("Osa zenit kompleksi"), TEXT("osa"), 15, 3, 1.9, 26, 40, 30, -2, 40, 1.38, 4.5, 2.9, 8, 7, 7, 5, false, 900 },
		{ TEXT("122 mm-lik haubitsa"), TEXT("top"), 0, 0, 1, 0, 8, 5, -6, 65, .8, 1.4, 1.6, 5, 4, 3, 3, false, 2200 },
		{ TEXT("Reaktiv qurğu BM-21"), TEXT("rszo"), 18, 3, 1.6, 24, 12, 8, 0, 55, 1.25, 3.7, 2.8, 6, 5, 5, 4, false, 900 },
		{ TEXT("Özüyeriyən haubitsa 2S1"), TEXT("s1"), 16.5, 3, 2.1, 32, 20, 9, -3, 70, 1.42, 3.6, 2.4, 20, 15, 10, 9, true, 2200 },
		{ TEXT("Özüyeriyən haubitsa 2S3"), TEXT("s3"), 16, 3, 1.9, 28, 18, 8, -4, 60, 1.62, 3.5, 2.85, 30, 16, 15, 12, true, 2200 },
		{ TEXT("120 mm-lik minaatan"), TEXT("mina"), 0, 0, 1, 0, 24, 16, 45, 82, .6, .9, 1.5, 3, 3, 3, 3, false, 600 },
		{ TEXT("Alov qurğusu TOS-1A"), TEXT("tos"), 13, 2.2, 1.6, 24, 10, 7, 0, 60, 1.75, 3.45, 2.9, 430, 60, 40, 9, true, 900 },
		{ TEXT("Reaktiv qurğu Smerç"), TEXT("smerc"), 16, 2.6, 1.3, 17, 8, 6, 0, 55, 1.5, 5.9, 3.2, 7, 6, 5, 4, false, 900 },
		{ TEXT("Yük maşını"), TEXT("yuk"), 19, 3, 1.9, 26, 1, 1, 0, 1, 1.25, 3.7, 2.7, 4, 3, 3, 3, false, 300 },
	};
	return L[int32(T)];
}

FUcusM MermiUcusu(FName Pt, double M) {
	static TMap<FName, TArray<FUcusM>> B; // hər 50 m üçün
	TArray<FUcusM> *L = B.Find(Pt);
	if (!L) {
		L = &B.Add(Pt);
		TArray<double> Ms;
		for (int32 I = 1; I <= 90; I++) Ms.Add(I * 50);
		const double Vt = Balistika::Patron(Pt).V0;
		L->Add({ 0, 0 });
		for (const auto &S : Balistika::Cedvel(Pt, Ms, Vt)) L->Add({ S.T, FMath::Abs(S.Dusme) });
		if (L->Num() < 2) L->Add({ .1, .05 });
	}
	const double U = FMath::Clamp(M / 50, 0.0, L->Num() - 1.0);
	const int32 I = FMath::Min(int32(U), L->Num() - 2);
	return { FMath::Lerp((*L)[I].T, (*L)[I + 1].T, U - I), FMath::Lerp((*L)[I].Dusme, (*L)[I + 1].Dusme, U - I) };
}

namespace {
TMap<TWeakObjectPtr<const UWorld>, TArray<ATexnika *>> Siyahi;
double Ferq(double A, double B) { return FMath::FindDeltaAngleDegrees(A, B); }
double Yaxin(double X, double H, double Ad) { return X + FMath::Clamp(H - X, -Ad, Ad); }
} // namespace
const TArray<ATexnika *> &ATexnika::Hami(const UWorld *W) { return Siyahi.FindOrAdd(W); }

ATexnika::ATexnika() {
	PrimaryActorTick.bCanEverTick = true;
	Qab = CreateDefaultSubobject<UBoxComponent>(TEXT("Qab")); // əsgərləri saxlayan qutu; güllə gövdənin öz üçbucaqlarına dəyir
	RootComponent = Qab;
	Qab->SetMobility(EComponentMobility::Movable);
	Qab->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Qab->SetCollisionObjectType(ECC_Vehicle);
	Qab->SetCollisionResponseToAllChannels(ECR_Ignore);
	Qab->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	Qab->SetCanEverAffectNavigation(false);
	Qab->CanCharacterStepUpOn = ECB_No;
	auto M = [this](const TCHAR *A, USceneComponent *Kime) {
		auto *C = CreateDefaultSubobject<UStaticMeshComponent>(A);
		C->SetupAttachment(Kime);
		C->SetMobility(EComponentMobility::Movable);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCanEverAffectNavigation(false);
		C->SetGenerateOverlapEvents(false);
		return C;
	};
	Govde = M(TEXT("Govde"), Qab);
	Ged[0] = M(TEXT("GedSol"), Govde);
	Ged[1] = M(TEXT("GedSag"), Govde);
	Qulle = M(TEXT("Qulle"), Govde);
	Lule = M(TEXT("Lule"), Qulle);
	Kam = CreateDefaultSubobject<UCameraComponent>(TEXT("Kam"));
	Kam->SetupAttachment(Qab);
	Kam->SetUsingAbsoluteLocation(true);
	Kam->SetUsingAbsoluteRotation(true);
	Kam->bConstrainAspectRatio = false;
	auto S = [this](const TCHAR *A) {
		auto *C = CreateDefaultSubobject<UAudioComponent>(A);
		C->SetupAttachment(RootComponent);
		C->bAutoActivate = false;
		C->bOverrideAttenuation = true;
		C->AttenuationOverrides.bAttenuate = false;
		C->AttenuationOverrides.bSpatialize = true;
		return C;
	};
	SesM = S(TEXT("SesM"));
	SesT = S(TEXT("SesT"));
}
void ATexnika::BeginPlay() {
	Super::BeginPlay();
	Siyahi.FindOrAdd(GetWorld()).Add(this);
}
void ATexnika::EndPlay(const EEndPlayReason::Type R) {
	if (Surucu) Dus();
	if (auto *L = Siyahi.Find(GetWorld())) L->Remove(this);
	if (R != EEndPlayReason::Destroyed) Siyahi.Remove(GetWorld());
	Super::EndPlay(R);
}
ATexnika *ATexnika::Yarat(UWorld *W, ETex T, int32 Tr, const FVector2D &P, double Yw) {
	FActorSpawnParameters Sp;
	Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ATexnika *X = W->SpawnActor<ATexnika>(ATexnika::StaticClass(), FVector(P.X, P.Y, 0) * METR, FRotator(0, Yw, 0), Sp);
	if (!X) return nullptr;
	X->P2 = P;
	X->Yaw = Yw;
	X->Z = X->YerZ(P.X, P.Y);
	X->Qur(T, Tr);
	X->Hereket(0); // relyefin üstünə oturur (haubitsa sonra heç tərpənmir)
	return X;
}
void ATexnika::Qur(ETex T, int32 Tr) {
	Nov = T;
	Teref = Tr;
	Ad = N().Ad;
	auto Yk = [&](const TCHAR *H) { const FString A = FString::Printf(TEXT("%s_%s"), N().Model, H); return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Texnika/%s.%s"), *A, *A), nullptr, LOAD_NoWarn | LOAD_Quiet); };
	UStaticMesh *G = Yk(TEXT("govde"));
	if (!G) {
		UE_LOG(LogTaktiki, Error, TEXT("texnika modeli yoxdur: %s"), N().Model);
		return;
	}
	Govde->SetStaticMesh(G);
	auto Nq = [&](const TCHAR *A) { const auto *S = Govde->GetSocketByName(A); return S ? Govde->GetSocketTransform(A, RTS_Component).GetLocation() : FVector::ZeroVector; };
	Ged[0]->SetStaticMesh(Yk(TEXT("gedis_sol")));
	Ged[1]->SetStaticMesh(Yk(TEXT("gedis_sag")));
	Ged[0]->SetRelativeLocation(Nq(TEXT("p_gedis_sol")));
	Ged[1]->SetRelativeLocation(Nq(TEXT("p_gedis_sag")));
	Qulle->SetStaticMesh(Yk(TEXT("qulle")));
	Lule->SetStaticMesh(Yk(TEXT("lule")));
	const FVector Pq = Nq(TEXT("p_qulle")), Pl = Nq(TEXT("p_lule"));
	Qulle->SetRelativeLocation(Pq);
	Lule->SetRelativeLocation(Pl - Pq);
	for (UStaticMeshComponent *C : { Govde.Get(), Qulle.Get() }) {
		C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		C->SetCollisionObjectType(ECC_Vehicle);
		C->SetCollisionResponseToAllChannels(ECR_Ignore);
		C->SetCollisionResponseToChannel(KANAL_GULLE, ECR_Block);
		C->SetCollisionResponseToChannel(KANAL_BAXIS, ECR_Block);
		C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	}
	for (UStaticMeshComponent *C : { Govde.Get(), Ged[0].Get(), Ged[1].Get(), Qulle.Get(), Lule.Get() }) {
		C->SetCustomPrimitiveDataFloat(0, 0);
		C->SetCustomPrimitiveDataFloat(1, 0);
		C->SetCustomPrimitiveDataFloat(2, Teref == 0 ? 0.f : 1.f);
	}
	ACanli::IstiQoy(Govde, true, .55);
	ACanli::IstiQoy(Qulle, true, .45);
	ACanli::IstiQoy(Lule, true, .4);
	for (auto &X : Ged) ACanli::IstiQoy(X, true, .6);
	Qab->SetBoxExtent(FVector(N().Uz * 100, N().En * 100, N().Hund * 32));
	Govde->SetRelativeLocation(FVector(0, 0, 0));
	Srs.Reset();
	if (Nov == ETex::TANK) Srs = { { "125 OF", TEXT("qəlpəli-fuqas"), 16, 7.5, 1 }, { "125 BK", TEXT("kumulyativ"), 12, 7.5, 1 }, { "125 BPS", TEXT("altkalibrli"), 11, 7.5, 1 } };
	else if (Nov == ETex::PDM) Srs = { { "30x165", TEXT("30 mm"), 340, .20, 6 }, { "9M113", TEXT("idarə olunan raket"), 4, 11, 1 } };
	else if (Luleli()) Srs = { { "122 OF", TEXT("qəlpəli-fuqas"), 40, 11, 1 } };
	static const double Bc[3] = { 1.7, 1, .65 };
	const UTaktikiGi *Gi = GetGameInstance<UTaktikiGi>();
	Lz = Teref == 1 ? Bc[Gi ? FMath::Clamp(Gi->Sx->Cetinlik, 0, 2) : 1] : 1;
	NisYon = FRotator(0, Yaw, 0).Vector();
	BaxYaw = Yaw;
	auto Dv = [](UAudioComponent *C, const TCHAR *A) {
		if (auto *W = LoadObject<USoundWave>(nullptr, *FString::Printf(TEXT("/Game/Ses/%s.%s"), A, A), nullptr, LOAD_NoWarn | LOAD_Quiet)) W->bLooping = true, C->SetSound(W);
	};
	Dv(SesM, TEXT("tx_dizel"));
	Dv(SesT, N().bTirtil ? TEXT("tx_tirtil") : TEXT("muherrik"));
	GorunusYenile(0);
}

// ---------- yer və maneə ----------
double ATexnika::YerZ(double X, double Y) const {
	const ADunya *D = ADunya::Al(this);
	const double H = D ? D->Hund(X, Y) : 0;
	if (D && !D->Toqqusur(FVector(X, Y, H))) return H;
	FHitResult R;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(TexYer), false, this);
	const double Z0 = D ? FMath::Max(H, FMath::Min(Z + 1.3, H + 3)) : Z;
	return GetWorld()->LineTraceSingleByObjectType(R, FVector(X, Y, Z0 + 1.2) * METR, FVector(X, Y, Z0 - 8) * METR, FCollisionObjectQueryParams(ECC_WorldStatic), Q) && !R.bStartPenetrating && R.ImpactNormal.Z > .5 ? R.ImpactPoint.Z / METR : D ? H : Z;
}
/// Yeni yerdə gövdə nəyəsə dəyir? Ağac və kol yıxılır, bina və daş saxlayır
bool ATexnika::Mane(const FVector2D &P, double Yw) {
	UWorld *W = GetWorld();
	TArray<FOverlapResult> L;
	const FQuat R = FQuat(FVector::UpVector, FMath::DegreesToRadians(Yw - Yaw)) * Meyl;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(TexMane), false, this);
	W->OverlapMultiByObjectType(L, FVector(P.X, P.Y, Z) * METR + R.GetUpVector() * 125, R, FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionShape::MakeBox(FVector(N().Uz * 96, N().En * 96, 55)), Q);
	bool b = false;
	ADunya *D = ADunya::Al(this);
	for (const FOverlapResult &X : L) {
		UPrimitiveComponent *C = X.GetComponent();
		if (!C || C->IsA<UYerMesh>()) continue;
		if (D && X.GetActor() == D) {
			if (!D->AgacYix(C, X.ItemIndex, SuretV())) b = true;
			else V *= .93;
		} else if (const auto *S = Cast<UStaticMeshComponent>(C); !S || !S->GetStaticMesh() || !S->GetStaticMesh()->GetName().StartsWith(TEXT("yer_"))) {
			b = true;
		}
	}
	for (const ATexnika *T : Hami(W)) { // başqa maşın (yanmışı da)
		if (T == this || FVector2D::Distance(T->P2, P) > N().Uz + T->N().Uz) continue;
		const FVector2D U = (P - T->P2).GetRotated(-T->Yaw);
		if (FMath::Abs(U.X) < N().Uz * .8 + T->N().Uz && FMath::Abs(U.Y) < N().En + T->N().En && FVector2D::Distance(T->P2, P) < FVector2D::Distance(T->P2, P2)) b = true;
	}
	return b;
}
void ATexnika::Hereket(double Dt) {
	if (Yerisiz()) QazI = SukI = 0;
	if (bDagildi || bDayanib) QazI = 0, SukI = 0;
	const double Mx = Meyl.GetForwardVector().Z; // müsbət: yoxuş
	const ADunya *D = ADunya::Al(this);
	double Vm = QazI >= 0 ? N().Suret * FMath::Clamp(1 - Mx * 1.9, .22, 1.15) : N().Geri;
	if (D) {
		Qarabag::FNoqte Nq;
		Qarabag::FTorpaq::Al().Yer(P2.X + D->M0.X, P2.Y + D->M0.Y, 2, &Nq);
		if (Nq.Yol > 1) Vm *= .72; // yoldan kənar
		if (Nq.Su < -1) Vm *= .35;
	}
	Vm *= 1 - .35 * FMath::Abs(SukI);
	const double Is = QazI * Vm;
	V = Yaxin(V, Is, (FMath::Abs(Is) < FMath::Abs(V) || Is * V < 0 ? 4.5 : N().Tecil) * Dt);
	const double Dn = SukI * N().Donme * (N().bTirtil ? FMath::Lerp(1.0, .62, FMath::Min(FMath::Abs(V) / 9, 1.0)) : FMath::Clamp(FMath::Abs(V) / 4, 0.0, 1.0)) * (V < -.3 ? -1 : 1);
	const double Yy = Yaw + Dn * Dt;
	const FVector2D On(FMath::Cos(FMath::DegreesToRadians(Yy)), FMath::Sin(FMath::DegreesToRadians(Yy)));
	if (FMath::Abs(V) > .02 || FMath::Abs(Dn) > .5) {
		const FVector2D Pn = P2 + On * V * Dt;
		if (!Mane(Pn, Yy)) {
			P2 = Pn, Yaw = Yy;
		} else {
			if (FMath::Abs(V) > 3) {
				YelV -= V * 2.2;
				Ses::Cal(this, TEXT("metal"), GetActorLocation(), 6, 8, .5);
			}
			V = 0;
		}
		const double Yr = FMath::DegreesToRadians(Dn) * N().En * .85;
		Faz[0] += (V + Yr) * Dt, Faz[1] += (V - Yr) * Dt; // ekran oxlarında müsbət dönmə sağadır: sol tırtıl sürətlidir
	}
	// relyef: dörd dayaq və mərkəz
	const FVector2D Yn(-On.Y, On.X);
	const double U = N().Uz * .68, E = N().En * .8;
	const FVector2D Qb = P2 + On * U, Ar = P2 - On * U;
	const double A = YerZ(Qb.X - Yn.X * E, Qb.Y - Yn.Y * E), B = YerZ(Qb.X + Yn.X * E, Qb.Y + Yn.Y * E), C = YerZ(Ar.X - Yn.X * E, Ar.Y - Yn.Y * E), F = YerZ(Ar.X + Yn.X * E, Ar.Y + Yn.Y * E), O = YerZ(P2.X, P2.Y);
	const double Zh = FMath::Max((A + B + C + F) / 4, O - .22);
	const FVector Xo = FVector(On.X * 2 * U, On.Y * 2 * U, (A + B - C - F) / 2).GetSafeNormal(), Yo = FVector(Yn.X * 2 * E, Yn.Y * 2 * E, (B + F - A - C) / 2).GetSafeNormal();
	const FQuat Hq = FRotationMatrix::MakeFromXY(Xo, Yo).ToQuat();
	if (Dt <= 0 || FMath::Abs(Zh - Z) > 3) Z = Zh, ZV = 0, Meyl = Hq;
	ZV += ((Zh - Z) * 190 - ZV * 21) * Dt;
	Z += ZV * Dt;
	if (Z < Zh - .18) Z = Zh - .18, ZV = FMath::Max(ZV, 0.0);
	Meyl = FQuat::Slerp(Meyl, Hq, FMath::Clamp(Dt * 9, 0.0, 1.0));
	// təcildə əyilmə, atəşdə silkələnmə
	const double At = Dt > 0 ? (V - SonV) / Dt : 0;
	SonV = V;
	YelV += (-Yel * 60 - YelV * 6 + FMath::Clamp(At, -8.0, 8.0) * 34) * Dt;
	YanV += (-YanY * 60 - YanV * 6) * Dt;
	Yel = FMath::Clamp(Yel + YelV * Dt, -5.0, 5.0), YanY = FMath::Clamp(YanY + YanV * Dt, -5.0, 5.0);
	SetActorLocationAndRotation(FVector(P2.X, P2.Y, Z) * METR, Meyl * FRotator(Yel, 0, YanY).Quaternion());
	Qab->SetRelativeScale3D(FVector::OneVector);
	if (FMath::Abs(V) < .5) return;
	// altında qalanlar
	for (ACanli *K : TArray<ACanli *>(ACanli::Hami(GetWorld()))) {
		if (!K->Sagdir() || K->bIcerde) continue;
		const FVector L = GetActorTransform().InverseTransformPosition(K->Ayaq()) / METR;
		if (FMath::Abs(L.X) > N().Uz + .2 || FMath::Abs(L.Y) > N().En || L.Z < -1.5 || L.Z > 1.6) continue;
		if (FMath::Abs(V) > 2.5 && (K->Teref != Teref || Surucu)) K->Dalga(420, GetActorLocation() / METR, Surucu);
		else K->AddActorWorldOffset(GetActorRightVector() * FMath::Sign(L.Y + .01) * 14, true);
	}
}

// ---------- nişan və atəş ----------
FVector ATexnika::LuleUcu() const {
	const FVector A = Govde->GetSocketTransform(TEXT("n_agiz"), RTS_Component).GetLocation() - Govde->GetSocketTransform(TEXT("p_lule"), RTS_Component).GetLocation();
	return Lule->GetComponentTransform().TransformPosition(A);
}
FVector ATexnika::LuleYonu() const { return Lule->GetForwardVector(); }
FVector ATexnika::Nisanla(const FVector &P, FName Pt, const FVector &Sr) const {
	const FVector A = Lule->GetComponentLocation();
	const double M = FVector::Dist(A, P) / METR;
	const FUcusM U = MermiUcusu(Pt, M);
	return (P + Sr * U.T * METR + FVector(0, 0, U.Dusme * METR) - SuretV() * U.T * METR - A).GetSafeNormal();
}
double ATexnika::LuleXeta() const { return FMath::Acos(FMath::Clamp(FVector::DotProduct(LuleYonu(), NisYon), -1.0, 1.0)); }
bool ATexnika::Gorunur(const UWorld *W, const FVector &A, const FVector &B, const AActor *Kim, const AActor *Kimi) {
	const ADunya *D = ADunya::Al(W);
	if (D && !D->Toqqusur(A / METR) && !D->Toqqusur(B / METR)) return Qarabag::FTorpaq::Al().Gorunur(D->Qb(A), A.Z / METR - D->Hund(A.X / METR, A.Y / METR), D->Qb(B), B.Z / METR - D->Hund(B.X / METR, B.Y / METR));
	FHitResult H;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(TexGorus), true);
	if (Kim) Q.AddIgnoredActor(Kim);
	if (Kimi) Q.AddIgnoredActor(Kimi);
	if (W->LineTraceSingleByChannel(H, A, B, KANAL_BAXIS, Q)) return false;
	if (const AEffekt *F = AEffekt::Al(W); F && F->Kecirilme(A / METR, B / METR) < .2) return false;
	return !D || Qarabag::FTorpaq::Al().Gorunur(D->Qb(A), A.Z / METR - D->Hund(A.X / METR, A.Y / METR), D->Qb(B), B.Z / METR - D->Hund(B.X / METR, B.Y / METR));
}
void ATexnika::Silah(double Dt) {
	if (bDagildi) return;
	if (Nov == ETex::OSA) { // axtarış radarı fırlanır, raket konteynerləri hədəfə dönür
		RadarA = FMath::Fmod(RadarA + Dt * 200, 360.0);
		Lule->SetRelativeRotation(FRotator(0, RadarA, 0));
		const FVector L = GetActorTransform().InverseTransformVectorNoScale(NisYon);
		QYaw = FMath::UnwindDegrees(QYaw + FMath::Clamp(Ferq(QYaw, L.Rotation().Yaw), -N().QulleD * Dt, N().QulleD * Dt));
		Qulle->SetRelativeRotation(FRotator(0, QYaw, 0));
		return;
	}
	// sabitləşdirici: lülə gövdənin hərəkətindən asılı olmadan istənilən istiqaməti saxlayır
	const FRotator L = Govde->GetComponentTransform().InverseTransformVectorNoScale(NisYon).Rotation();
	const double Ky = Yerisiz() ? .5 : 1;
	QYaw = FMath::UnwindDegrees(QYaw + FMath::Clamp(Ferq(QYaw, L.Yaw), -N().QulleD * Ky * Dt, N().QulleD * Ky * Dt));
	LPit = Yaxin(LPit, FMath::Clamp(FRotator::NormalizeAxis(L.Pitch), N().LuleAlt, N().LuleUst), N().LuleD * Dt);
	Geri = FMath::Max(Geri - Dt * (Nov == ETex::PDM ? 5 : 1.1), 0.0);
	Qulle->SetRelativeRotation(FRotator(0, QYaw, 0));
	Lule->SetRelativeRotation(FRotator(LPit, 0, 0));
	const FVector Pl = Govde->GetSocketTransform(TEXT("p_lule"), RTS_Component).GetLocation() - Govde->GetSocketTransform(TEXT("p_qulle"), RTS_Component).GetLocation();
	Lule->SetRelativeLocation(Pl - FRotator(LPit, 0, 0).Vector() * Geri * (Nov == ETex::PDM ? 6 : 34));
	DolT = FMath::Max(DolT - Dt, 0.0);
	SalvoT -= Dt;
	PulT -= Dt;
	if (bSilahsiz || !Srs.Num()) return;
	if (bAt && DolT <= 0 && SalvoQ <= 0 && Srs[Sc].Say > 0) SalvoQ = Surucu ? 1 : Srs[Sc].Salvo;
	if (SalvoQ > 0 && SalvoT <= 0) AtesAc();
	if (bPul && PulT <= 0 && !Artilleriya()) Pulemyot(Dt);
}
void ATexnika::AtesAc() {
	FSursat &S = Srs[Sc];
	if (S.Say <= 0) {
		SalvoQ = 0;
		return;
	}
	S.Say--;
	SalvoQ--;
	const bool bKicik = S.Patron == "30x165";
	SalvoT = bKicik ? .2 : .1;
	if (SalvoQ <= 0) DolT = Surucu && bKicik ? .18 : bKicik ? Ixtiyari(1.2, 2.4) : S.Doldur * (Surucu ? .9 : Ixtiyari(1, 1.25));
	const FVector A = LuleUcu(), Yn = LuleYonu();
	AEffekt *F = AEffekt::Al(this);
	if (S.Patron == "9M113") { // idarə olunan tank əleyhinə raket
		const FVector R = Qulle->GetComponentTransform().TransformPosition(Govde->GetSocketTransform(TEXT("n_raket"), RTS_Component).GetLocation() - Govde->GetSocketTransform(TEXT("p_qulle"), RTS_Component).GetLocation());
		ARaket::At(GetWorld(), ARaket::TEQR, Teref, R, NisYon, Surucu ? nullptr : Hd.Get(), Surucu ? NisanP : HedefNq, Surucu, this);
		Ses::Ates(this, R, false, TEXT("tx_raket"));
		return;
	}
	const double Ms = (bKicik ? .0011 : .00022) * (Surucu ? 1 : 1);
	const FVector Yx = (Yn + FVector(Qauss(0, Ms), Qauss(0, Ms), Qauss(0, Ms))).GetSafeNormal();
	if (!bBatareya && TusT <= 0) GetWorld()->GetSubsystem<UGulleSistemi>()->AtMermi(A / METR, Yx * Balistika::Patron(S.Patron).V0 + SuretV(), S.Patron, Surucu, Teref, this, true);
	Geri = 1;
	if (!bKicik) { // geri təpmə gövdəni silkələyir
		const double Q = FMath::DegreesToRadians(QYaw);
		YelV += 30 * FMath::Cos(Q), YanV += 26 * FMath::Sin(Q);
		if (!Artilleriya()) V -= .5 * FMath::Cos(Q);
	}
	if (F) {
		F->AgizAlovu(A / METR, Yn, false);
		if (!bKicik) {
			for (int32 I = 0; I < 9; I++) F->Tustu(A / METR + Yn * (.6 + I * .75), 1.5 + .32 * I, 2.2 + .25 * I, .42, Yn * (13.0 - I) + FMath::VRand() * 1.2);
			for (int32 I = 0; I < 14; I++) { // lülənin altından qalxan toz
				const double B = I * UE_DOUBLE_TWO_PI / 14;
				FVector P = A / METR + FVector(FMath::Cos(B), FMath::Sin(B), 0) * 2.2;
				P.Z = YerZ(P.X, P.Y) + .3;
				F->Tustu(P, 1.6, 2.6, .30, FVector(FMath::Cos(B), FMath::Sin(B), .25) * 5);
			}
		} else {
			F->Tustu(A / METR + Yn * .5, .5, .7, .25, Yn * 5);
		}
	}
	Ses::Ates(this, A, Surucu && !bKicik ? true : false, bKicik ? TEXT("tx_otuz") : TEXT("tx_top"), Nov == ETex::MINA ? 1.5 : Nov == ETex::S3 ? .88 : 1, bKicik ? 4 : Nov == ETex::MINA ? 5 : 9);
	for (ACanli *K : TArray<ACanli *>(ACanli::Hami(GetWorld()))) {
		if (AEsger *E = Cast<AEsger>(K); E && E->Sagdir() && E->Teref != Teref) E->SesEsitdi(GetActorLocation(), bKicik ? 350 : 600);
		if (!bKicik && K->Sagdir() && !K->bIcerde && FVector::Dist(K->Merkez(), A) < 500) K->Dalga(14, A / METR, Surucu); // lülənin zərbə dalğası
	}
}
void ATexnika::BatareyaAtesi(FVector *Agiz) {
	if (bDagildi) return;
	if (Agiz) *Agiz = LuleUcu() / METR;
	if (!Reaktiv()) {
		if (!Srs.Num()) return;
		Srs[Sc].Say++; // sursatı batareya sayır
		SalvoQ = 1;
		AtesAc();
		return;
	}
	// paketin növbəti borusu
	static const int32 Sut[3] = { 10, 8, 4 };
	static const double Ara[3] = { 15.2, 26.2, 40 };
	const int32 Tp = Nov == ETex::RSZO ? 0 : Nov == ETex::TOS ? 1 : 2, Cm = BoruSay(Nov), St = Sut[Tp], Cr = Cm / St, N = BoruN++ % Cm;
	const FVector Yn = LuleYonu(), A = LuleUcu() + Lule->GetRightVector() * (((N * 3) % St - (St - 1) * .5) * Ara[Tp]) + Lule->GetUpVector() * ((N / St - (Cr - 1) * .5) * Ara[Tp]);
	if (Agiz) *Agiz = A / METR;
	YelV += Ixtiyari(4, 9) * (Tp == 0 ? 1 : Tp == 1 ? .7 : 1.3);
	if (AEffekt *F = AEffekt::Al(this)) {
		const FVector Ar = (A - Yn * 330) / METR; // borunun arxasından çıxan qaz və toz
		for (int32 I = 0; I < 5; I++) F->Tustu(Ar - Yn * (.5 + I * 1.3), 2.0 + .7 * I, 2.8 + .6 * I, .55, -Yn * (17.0 - 2 * I) + FMath::VRand() * 2);
		const FVector Yr = Ar - Yn.GetSafeNormal2D() * 3; // reaktiv axın yerdən toz qaldırır
		F->Toz(FVector(Yr.X, Yr.Y, YerZ(Yr.X, Yr.Y)), (FVector(0, 0, .8) - Yn.GetSafeNormal2D()).GetSafeNormal(), EMat::Qum, 6);
		F->AgizAlovu(A / METR, Yn, false);
	}
	Ses::Ates(this, A, false, TEXT("tx_rszo"), Ixtiyari(.94, 1.06) * (Tp == 0 ? 1 : Tp == 1 ? .78 : .62), Tp == 2 ? 11 : 8);
	KecT = 0;
}
void ATexnika::Pulemyot(double) {
	PulT = .085;
	const FVector A = Lule->GetComponentTransform().TransformPosition(Govde->GetSocketTransform(TEXT("n_pulemyot"), RTS_Component).GetLocation() - Govde->GetSocketTransform(TEXT("p_lule"), RTS_Component).GetLocation());
	const FVector Hn = Surucu ? (NisanP - A).GetSafeNormal() : (HedefNq - A).GetSafeNormal();
	const double M = FVector::Dist(A, Surucu ? NisanP : HedefNq) / METR;
	FVector Yn = (Hn + FVector(0, 0, MermiUcusu("7.62x54R", FMath::Min(M, 1500.0)).Dusme / FMath::Max(M, 10.0))).GetSafeNormal();
	if (FVector::DotProduct(Yn, LuleYonu()) < .996) return;
	static uint32 Say = 0;
	Yn = (Yn + FVector(Qauss(0, .0012), Qauss(0, .0012), Qauss(0, .0012)) * (Surucu ? 1 : 1.9 * Lz)).GetSafeNormal();
	GetWorld()->GetSubsystem<UGulleSistemi>()->AtMermi(A / METR, Yn * 845 + SuretV(), "7.62x54R", Surucu, Teref, this, ++Say % 4 == 0);
	if (AEffekt *F = AEffekt::Al(this)) F->AgizAlovu(A / METR, Yn, false);
	Ses::Ates(this, A, false, TEXT("7_62x54R"), 1, 0);
}

// ---------- süni intellekt ----------
void ATexnika::Get(const TArray<FVector2D> &Y) {
	Yol = Y;
	Yi = 0;
	bSabit = false;
}
void ATexnika::Xeber(const FVector &P) {
	BilT = 0;
	BilY = P;
}
void ATexnika::HedefSec() {
	AActor *En = nullptr;
	double Ex = 0;
	const FVector G = Qulle->GetComponentLocation() + FVector(0, 0, 60);
	const AMuhit *Mh = AMuhit::Al(GetWorld());
	const double Gn = Mh && Mh->Gecedir() ? .55 : 1;
	auto Bax = [&](AActor *A, const FVector &P, double Uz, double Cm) {
		const double M = FVector::Dist(P, G) / METR;
		if (M > Uz) return;
		const double X = Cm * (1.25 - M / Uz) * (Hd == A ? 1.5 : 1);
		if (X <= Ex || !Gorunur(GetWorld(), G, P, this, A)) return;
		Ex = X, En = A;
	};
	for (ATexnika *T : Hami(GetWorld()))
		if (T->Teref != Teref && !T->Susub()) Bax(T, T->Merkez(), N().Gorus * Gn * (T->bSabit && FMath::Abs(T->V) < .5 ? .55 : 1), Luleli() ? 2 : T->Nov == ETex::TANK || T->Nov == ETex::PDM ? 3 : 2);
	if (!Luleli() && bGozetci)
		for (ACanli *K : ACanli::Hami(GetWorld())) {
			const AEsger *E = Cast<AEsger>(K);
			if (K->Teref == Teref || !K->Sagdir() || K->bIcerde || (E && !E->Doyuscu())) continue;
			Bax(K, K->Merkez(), (K->Durus == 0 ? 520 : K->Durus == 1 ? 330 : 160) * Gn * (K->GetVelocity().Size() > 150 ? 1.2 : .8), E && E->Silah.Mermi == EMermi::Raket ? 2.6 : 1);
		}
	if (Nov == ETex::PDM) // alçaqdan uçan helikopterə 30 mm top işləyir
		for (AHava *H : AHava::Hami(GetWorld()))
			if (H->Teref != Teref && H->Sagdir() && H->Heli() && H->bPilot) Bax(H, H->GetActorLocation(), 1500, 2.4);
	if (En != Hd.Get()) {
		Hd = En;
		HdT = 0;
		GorT = En ? Ixtiyari(.8, 2.2) + FVector::Dist(En->GetActorLocation(), G) / METR / 900 : 0;
	}
}
void ATexnika::Suni(double Dt) {
	QazI = SukI = 0;
	bAt = bPul = false;
	BilT += Dt;
	TusT = FMath::Max(TusT - Dt, 0.0);
	if (bBatareya || (Artilleriya() && (TusT > 0 || Nov == ETex::MINA || Yol.Num()))) {
		if (Yol.Num() && !bSabit) Surucu_(Dt, false, 0);
		return;
	}
	if (Reaktiv() || Nov == ETex::YUK) { // yürüş vəziyyəti: paket yatıq, atəşi döyüş rəhbəri açır
		if (BilT > 14) NisYon = GetActorForwardVector();
		if (Yol.Num() && !bSabit) Surucu_(Dt, false, 0);
		return;
	}
	if (Nov == ETex::OSA) { // hava hədəfi
		if ((AxT -= Dt) <= 0) {
			AxT = .5;
			AHava *En = nullptr;
			double M = 9000 * METR;
			for (AHava *H : AHava::Hami(GetWorld())) {
				if (H->Teref == Teref || !H->Sagdir()) continue;
				const double D = FVector::Dist(H->GetActorLocation(), GetActorLocation());
				if (D < M && H->YerdenHund() > 18 && Gorunur(GetWorld(), Merkez() + FVector(0, 0, 200), H->GetActorLocation(), this, H)) M = D, En = H;
			}
			if (En != Hd.Get()) Hd = En, GorT = En && En->bPilot ? Ixtiyari(8, 12) : Ixtiyari(4, 7); // oyunçuya tutulduğunu görüb alçalmağa vaxt qalır
		}
		if (AHava *H = Cast<AHava>(Hd.Get())) {
			NisYon = (H->GetActorLocation() - GetActorLocation()).GetSafeNormal();
			if (!bSilahsiz) H->KilidT = .5;
			if ((GorT -= Dt) <= 0 && !bSilahsiz) {
				GorT = Ixtiyari(11, 16);
				const FVector A = Qulle->GetComponentTransform().TransformPosition(FVector(150, (FMath::FRand() < .5 ? -1 : 1) * 100, 45));
				ARaket::At(GetWorld(), ARaket::ZENIT, Teref, A, (NisYon + FVector(0, 0, .35)).GetSafeNormal(), H, H->GetActorLocation(), nullptr, this);
				Ses::Ates(this, A, false, TEXT("tx_raket"), .8, 6);
				if (H->Teref == 0 && !H->bPilot) ATaktikiOyun::Mesaj(this, FString::Printf(TEXT("Raket atıldı! %s istilik tələləri buraxır"), *H->Ad), TEXT("Pilot"));
			}
		}
		return;
	}
	if ((AxT -= Dt) <= 0) AxT = Ixtiyari(.45, .7), HedefSec();
	AActor *H = Hd.Get();
	const ATexnika *T = Cast<ATexnika>(H);
	const ACanli *K = Cast<ACanli>(H);
	const AHava *Hh = Cast<AHava>(H);
	if ((T && !T->Sagdir()) || (K && !K->Sagdir()) || (Hh && !Hh->Sagdir())) H = nullptr, Hd = nullptr;
	double M = 0;
	if (H) {
		HdT += Dt;
		HedefNq = T ? T->Merkez() + FVector(0, 0, 10) : Hh ? Hh->GetActorLocation() + FVector(0, 0, 120) : K->Merkez();
		M = FVector::Dist(HedefNq, GetActorLocation()) / METR;
		// döyüş sursatı
		if (Nov == ETex::TANK && DolT <= 0) {
			const int32 Is = !T ? 0 : T->Nov == ETex::TANK ? (Srs[2].Say ? 2 : 1) : T->Nov == ETex::PDM ? 1 : 0;
			Sc = Srs[Is].Say ? Is : Srs[0].Say ? 0 : Srs[1].Say ? 1 : 2;
		} else if (Nov == ETex::PDM) {
			Sc = T && T->Nov == ETex::TANK && Srs[1].Say && M > 150 ? 1 : 0;
		}
		// nişan səhvi vaxt keçdikcə azalır
		const double Xt = (T ? .0016 : Hh ? .0048 : .0026) * Lz * (1 + 3.5 * FMath::Exp(-HdT * .45)) * (1 + FMath::Abs(V) * .07);
		const double Tt = GetWorld()->GetTimeSeconds() * .6 + No * 7;
		const FVector Xy(FMath::PerlinNoise1D(Tt) * 2, FMath::PerlinNoise1D(Tt + 31) * 2, FMath::PerlinNoise1D(Tt + 77) * 1.2);
		FVector Nq = HedefNq + Xy * Xt * M * METR;
		if (K && Nov == ETex::TANK && Sc == 0) Nq.Z = K->Ayaq().Z; // qəlpəli mərmi ayağının altına
		NisYon = Nisanla(Nq, Srs[Sc].Patron == "9M113" ? FName("125 BPS") : Srs[Sc].Patron, T ? T->SuretV() : Hh ? Hh->V : K->GetVelocity() / METR);
		GorT -= Dt;
		const bool bUst = LuleXeta() < FMath::Max(.0022, (T ? 1.2 : Hh ? 4 : .7) / FMath::Max(M, 20.0));
		const bool bPiyada = K != nullptr;
		if (bAtes && GorT <= 0 && bUst) {
			if (Nov == ETex::TANK) bAt = !bPiyada || (M > 90 && HdT > 3);
			else bAt = true;
		}
		bPul = bAtes && GorT <= 0 && bPiyada && M < 750 && LuleXeta() < .05 && FMath::Fmod(GetWorld()->GetTimeSeconds() + No * 1.7, 3.1) < 1.3;
		for (const ACanli *D : ACanli::Hami(GetWorld())) { // öz adamımızın yanına top atmır
			if (D->Teref != Teref || !D->Sagdir() || D->bIcerde) continue;
			if (FVector::Dist(D->Merkez(), HedefNq) < (Nov == ETex::PDM ? 900 : 2600)) bAt = false;
			const FVector Q = FMath::ClosestPointOnSegment(D->Merkez(), LuleUcu(), HedefNq);
			if (FVector::Dist(Q, D->Merkez()) < 220) bAt = bPul = false;
		}
	} else if (BilT < 12) {
		NisYon = (BilY - Qulle->GetComponentLocation()).GetSafeNormal();
	} else {
		NisYon = (GetActorForwardVector() + FVector(0, 0, .02)).RotateAngleAxis(FMath::Sin(GetWorld()->GetTimeSeconds() * .22 + No) * (bSabit ? 24 : 10), FVector::UpVector);
	}
	Surucu_(Dt, H != nullptr, M);
}
void ATexnika::Surucu_(double Dt, bool H, double M) {
	if (bSabit || !Yol.IsValidIndex(Yi)) return;
	while (Yi < Yol.Num() - 1 && FVector2D::Distance(Yol[Yi], P2) < 7) Yi++;
	const FVector2D Ht = Yol[Yi];
	const double Uz = FVector2D::Distance(Ht, P2);
	if (Yi == Yol.Num() - 1 && Uz < 5) {
		Yol.Reset();
		return;
	}
	if (GeriT > 0) { // ilişib: geri çəkilib yan keçir
		GeriT -= Dt;
		QazI = -1, SukI = TikN % 2 ? .6 : -.6;
		return;
	}
	const FVector2D Is = (Ht - P2).GetSafeNormal();
	const double Fb = Ferq(Yaw, FMath::RadiansToDegrees(FMath::Atan2(Is.Y, Is.X)));
	SukI = FMath::Clamp(Fb / 22, -1.0, 1.0);
	QazI = FMath::Abs(Fb) > 55 ? (N().bTirtil ? 0 : .35) : FMath::Lerp(1.0, .35, FMath::Abs(Fb) / 55);
	if (Yi == Yol.Num() - 1) QazI *= FMath::Clamp(Uz / 25, .25, 1.0);
	// hədəf görünəndə qısa dayanma və yavaş irəliləmə
	if (H && M < N().Gorus && HdT > .5) {
		const bool bGozle = Nov == ETex::TANK ? DolT < 2.2 : true;
		QazI *= bGozle ? 0 : .45;
		if ((DurT += Dt) > 26) QazI = FMath::Max(QazI, .5); // eyni yerdə əbədi qalmır
		if (DurT > 34) DurT = 0;
	} else {
		DurT = 0;
	}
	// öndəki dost maşın və əsgər
	for (const ATexnika *D : Hami(GetWorld())) {
		if (D == this || D->bDagildi) continue;
		const FVector2D U = (D->P2 - P2).GetRotated(-Yaw);
		if (U.X > 0 && U.X < 15 && FMath::Abs(U.Y) < 3.6 && (D->No < No || D->V > .5)) QazI = FMath::Min(QazI, U.X < 11 ? 0.0 : .4);
	}
	for (const ACanli *D : ACanli::Hami(GetWorld())) {
		if (D->Teref != Teref || !D->Sagdir() || D->bIcerde) continue;
		const FVector2D U = (FVector2D(D->GetActorLocation()) / METR - P2).GetRotated(-Yaw);
		if (U.X > 0 && U.X < N().Uz + 5 && FMath::Abs(U.Y) < N().En + .8) QazI = FMath::Min(QazI, 0.0);
	}
	// gözlənilən zərbənin zonasına girmir
	if (const UZerbeSistemi *Zs = UZerbeSistemi::Al(this); Zs && Teref == 0 && QazI > 0) {
		const FVector Qb(P2.X + GetActorForwardVector().X * 30, P2.Y + GetActorForwardVector().Y * 30, 0);
		if (const FZerbe *Zb = Zs->Tehluke(Qb); Zb && Zb->T < 25 && FVector::Dist2D(Zb->P, FVector(P2.X, P2.Y, 0)) > Zb->R) QazI = 0;
	}
	if (QazI > .2) {
		TikT += Dt;
		if (FVector2D::Distance(TikY, P2) > 2.5) TikT = 0, TikY = P2;
		if (TikT > 3.5) {
			TikT = 0, TikN++;
			GeriT = 2.2;
			if (TikN % 3 == 0 && Yi < Yol.Num() - 1) Yi++;
		}
	}
}

// ---------- oyunçu ----------
FString ATexnika::ElYazi() const { return Nov == ETex::TANK ? TEXT("tanka min") : Nov == ETex::PDM ? TEXT("maşına min") : TEXT("min"); }
bool ATexnika::Hazirdir() const { return Sagdir() && Teref == 0 && !Surucu && (Nov == ETex::TANK || Nov == ETex::PDM) && FMath::Abs(V) < 3; }
void ATexnika::Min(AOyuncu *O) {
	if (!O || Surucu || bDagildi) return;
	Surucu = O;
	O->Min(this);
	BaxYaw = O->GetActorRotation().Yaw, BaxPit = -3;
	bNisangah = false;
	Hd = nullptr;
	Icinde.Reset();
	if (Nov == ETex::PDM)
		if (const ATaktikiOyun *G = ATaktikiOyun::Al(this))
			for (AEsger *E : G->Deste)
				if (E && E->Doyuscu() && FVector::Dist(E->GetActorLocation(), GetActorLocation()) < 4000) E->Icerde(this), Icinde.Add(E);
	ATaktikiOyun::MesajY(this, Icinde.Num() ? FString::Printf(TEXT("Dəstə maşındadır (%d nəfər)"), Icinde.Num()) : FString(TEXT("W A S D sür, sağ düymə optika, F düş")), Ad);
}
void ATexnika::Dus() {
	AOyuncu *O = Surucu;
	Surucu = nullptr;
	bNisangah = false;
	Lule->SetVisibility(true);
	QazI = SukI = 0;
	bAt = bPul = false;
	auto Yer = [&](double X, double Y) {
		const FVector P = GetActorTransform().TransformPositionNoScale(FVector(X, Y, 0) * METR) / METR;
		return FVector(P.X, P.Y, YerZ(P.X, P.Y)) * METR;
	};
	if (IsValid(O)) O->Dus(Yer(-N().Uz * .2, -(N().En + 1.1)), GetActorRotation().Yaw - 90);
	for (int32 I = 0; I < Icinde.Num(); I++)
		if (Icinde[I]) Icinde[I]->Cole(Yer(-N().Uz - 1.4 - .9 * (I / 2), I % 2 ? .9 : -.9), GetActorRotation().Yaw + 180);
	Icinde.Reset();
	if (!Yol.Num()) bSabit = true;
}
void ATexnika::Dondur(double X, double Y) {
	const double K = bNisangah ? 1 / Boyutme : 1;
	BaxYaw = FMath::UnwindDegrees(BaxYaw + FMath::RadiansToDegrees(X) * K);
	BaxPit = FMath::Clamp(BaxPit + FMath::RadiansToDegrees(Y) * K, -40.0, 40.0);
}
void ATexnika::Idare(double Dt) {
	AOyuncu *O = Surucu;
	if (!O->Sagdir()) {
		Dus();
		return;
	}
	auto B = [O](const FKey &K) { return O->DuymeBasili(K); };
	auto I = [O](const FKey &K) { return O->DuymeIndi(K); };
	QazI = O->Sn.bVar ? O->Sn.Get.Y : B(EKeys::W) - B(EKeys::S);
	SukI = O->Sn.bVar ? O->Sn.Get.X : B(EKeys::D) - B(EKeys::A);
	if (B(EKeys::SpaceBar)) QazI = 0, V = Yaxin(V, 0, 7 * Dt);
	const bool bXr = O->bXerite;
	bNisangah = O->Sn.bVar ? O->Sn.bNisan : !bXr && B(EKeys::RightMouseButton);
	if (const int32 C = I(EKeys::MouseScrollUp) - I(EKeys::MouseScrollDown); C && !bXr) Boyutme = FMath::Clamp(Boyutme * (C > 0 ? 1.6 : 1 / 1.6), 2.0, 12.0);
	if (Boyutme < 2) Boyutme = 3.2;
	for (int32 K = 0; K < Srs.Num(); K++)
		if (static const FKey L[3] = { EKeys::One, EKeys::Two, EKeys::Three }; O->TopcuT <= 0 && I(L[K]) && K != Sc) {
			Sc = K;
			if (Srs[K].Doldur > 1) DolT = Srs[K].Doldur * .9;
			Ses::Ui(this, TEXT("klik"), -10);
		}
	bAt = O->Sn.bVar ? O->Sn.bAtes : !bXr && B(EKeys::LeftMouseButton);
	bPul = !bXr && (B(EKeys::E) || B(EKeys::MiddleMouseButton));
	if (I(EKeys::G) && !TustuAt()) ATaktikiOyun::MesajY(this, TEXT("Tüstü qumbaraları qurtarıb"), Ad);
	if (I(EKeys::F)) Dus();
}
void ATexnika::Kamera(double Dt) {
	const FRotator R(BaxPit, BaxYaw, 0);
	FVector A;
	if (bNisangah) {
		const FVector L = Govde->GetSocketTransform(TEXT("n_goz"), RTS_Component).GetLocation() - Govde->GetSocketTransform(TEXT("p_qulle"), RTS_Component).GetLocation();
		A = Qulle->GetComponentTransform().TransformPosition(L + FVector(25, 0, 10));
	} else { // qüllənin arxasında, divarın içinə girmir
		const FVector Mk = GetActorLocation() + FVector(0, 0, N().Hund * 100 + 90);
		A = Mk - R.Vector() * 1050 + FVector(0, 0, 90);
		FHitResult H;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(TexKam), false, this);
		if (GetWorld()->SweepSingleByObjectType(H, Mk, A, FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionShape::MakeSphere(25), Q)) A = H.Location;
		if (const ADunya *D = ADunya::Al(this)) A.Z = FMath::Max(A.Z, (D->Hund(A.X / METR, A.Y / METR) + .6) * METR);
	}
	Lule->SetOwnerNoSee(false);
	Lule->SetVisibility(!bNisangah); // nişangahın görüntüsünü öz lüləsi örtməsin
	Kam->SetWorldLocationAndRotation(A, R);
	Kam->SetFieldOfView(float(bNisangah ? 70 / Boyutme : Surucu->BazaFov));
	// nişan nöqtəsi: kameranın baxdığı yer
	const FVector Yn = R.Vector();
	FHitResult H;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(TexNis), true, this);
	FVector Nq = A + Yn * 300000;
	if (GetWorld()->LineTraceSingleByChannel(H, A + Yn * 300, A + Yn * 400000, KANAL_GULLE, Q)) Nq = H.ImpactPoint;
	if (const ADunya *D = ADunya::Al(this)) {
		FVector C;
		if (Qarabag::FTorpaq::Al().Sua(FVector(A.X / METR + D->M0.X, A.Y / METR + D->M0.Y, A.Z / METR + D->H0), Yn, 4000, C)) {
			const FVector Cy = FVector(C.X - D->M0.X, C.Y - D->M0.Y, C.Z - D->H0) * METR;
			if (FVector::Dist(A, Cy) < FVector::Dist(A, Nq)) Nq = Cy;
		}
	}
	NisanP = Nq;
	NisanM = FVector::Dist(Nq, LuleUcu()) / METR;
	NisYon = Nisanla(Nq, Srs.Num() && Srs[Sc].Patron != "9M113" ? Srs[Sc].Patron : FName("125 BPS"), FVector::ZeroVector);
}

// ---------- zədə ----------
void ATexnika::GulleDeydi(const FGulle &B, double Dr) {
	if (bDagildi || B.bQelpe) return;
	Vur(Dr * 1000, B.P, B.V.GetSafeNormal(), B.Sahib.Get(), B.Teref);
}
void ATexnika::Vur(double Des, const FVector &P, const FVector &Yn, ACanli *Kim, int32 KTr) {
	if (bDagildi) return;
	if (KTr == Teref && !Surucu && Kim == nullptr) return;
	const FVector L = GetActorTransform().InverseTransformVectorNoScale(-Yn);
	const double Yb = FMath::Abs(FMath::RadiansToDegrees(FMath::Atan2(L.Y, L.X)));
	const TCHAR *Tr = TEXT("yan");
	double Zr = N().Yan;
	if (L.Z > .72) Zr = N().Dam, Tr = TEXT("üst");
	else if (Yb < 38) Zr = N().Alin, Tr = TEXT("alın");
	else if (Yb > 140) Zr = N().Arxa, Tr = TEXT("arxa");
	Zr *= Ixtiyari(.9, 1.22);
	const bool bIri = Des > 20;
	if (bIri) UE_LOG(LogTaktiki, Display, TEXT("%s (tərəf %d) zərbə aldı: %s, deşmə %.0f mm, zireh %.0f mm"), *Ad, Teref, Tr, Des, Zr);
	if (Kim || KTr >= 0) Xeber((P - Yn * 300) * METR);
	if (Des < Zr) {
		if (bIri && P.Z < GetActorLocation().Z / METR + 1 && FMath::FRand() < .22 && !bDayanib) bDayanib = true;
		else if (bIri) Tab(TEXT("zireh deşilmədi"));
		ZedeDe();
		return;
	}
	const double Ag = (bIri ? Ixtiyari(.42, 1.0) * FMath::Min(1.4, .75 + .25 * Des / Zr) : .012) * (Nov == ETex::TANK ? .9 : 1.25);
	Can -= L.Z > .72 && Des > Zr * 6 ? FMath::Max(Ag, Ixtiyari(.8, 1.3)) : Ag; // idarə olunan bomba nazik damı deşib içəridə partlayır
	YelV += Ixtiyari(-12, 12), YanV += Ixtiyari(-12, 12);
	if (bIri) {
		if (FMath::FRand() < .3) bDayanib = true;
		if (FMath::FRand() < (Nov == ETex::OSA || Artilleriya() ? .6 : .25)) bSilahsiz = true;
	}
	if (Can <= 0) Dagit(bIri && Nov == ETex::TANK && FMath::FRand() < .6, Kim);
	else if (bIri) Sarsil(P), ZedeDe();
}
/// Zərbədən sağ çıxan heyət: tüstü atıb geri çəkilir
void ATexnika::Sarsil(const FVector &P) {
	Xeber(P * METR);
	if (Surucu || Nov == ETex::OSA || Artilleriya()) return;
	if (TustuAt()) GeriT = bSabit ? 0 : 3.5, HdT = 0;
}
bool ATexnika::TustuAt() {
	if (TustuSay <= 0 || bDagildi || (Nov != ETex::TANK && Nov != ETex::PDM)) return false;
	TustuSay--;
	const double Yw = Yaw + QYaw;
	for (int32 I = 0; I < 4; I++) {
		const double B = FMath::DegreesToRadians(Yw + (I - 1.5) * 24);
		const double X = P2.X + FMath::Cos(B) * 24, Y = P2.Y + FMath::Sin(B) * 24;
		if (AEffekt *F = AEffekt::Al(this)) F->Perde(FVector(X, Y, YerZ(X, Y)));
	}
	Ses::Cal(this, TEXT("qumbaraatan"), GetActorLocation(), 2, 20);
	return true;
}
FString ATexnika::XeberAd() const { return Ad.StartsWith(TEXT("T-")) || Ad.StartsWith(TEXT("PDM")) ? Ad : Ad.Left(1).ToLower() + Ad.Mid(1); }
void ATexnika::Partladi(double Kpa, const FVector &P, ACanli *Kim) {
	if (bDagildi) return;
	const double Hd0 = Agir() ? 1500 : N().bTirtil ? 750 : 160;
	if (Kpa < Hd0 * .4) return;
	YelV += Ixtiyari(-14, 14), YanV += Ixtiyari(-14, 14);
	if (Kpa > Hd0) { // top mərmisi tankı zədələyir, aviabomba isə dağıdır
		const double Gc = FMath::Clamp(Partlayis::CariTnt / (Agir() ? 20 : N().bTirtil ? 5 : 1.5), .08, 1.6);
		Can -= Ixtiyari(.5, 1.1) * FMath::Min(Kpa / Hd0, 1.5) * Gc;
		if (FMath::FRand() < FMath::Min(.6, .25 + Gc * .5)) bDayanib = true;
		if (!N().bTirtil && FMath::FRand() < .5) bSilahsiz = true;
		if (!Yerisiz() && Can > 0) Sarsil(P);
	} else if (FMath::FRand() < .35) {
		bDayanib = true;
		Can -= .15;
	}
	if (Can <= 0) Dagit(false, Kim);
	else ZedeDe();
}
/// Qəlpə: nazik dəmiri deşib radarı, lüləni, mühərriki, heyəti vurur. Qalın zirehdə yalnız optika və tırtıl zədələnir
void ATexnika::QelpeDeydi(double Nq, double R, double Iri, const FVector &P, ACanli *Kim) {
	if (bDagildi || R > 90) return;
	R = FMath::Max(R, 1.5);
	const double Gz = Nq * 2 * N().Uz * N().Hund / (4 * UE_DOUBLE_PI * R * R) * .9; // gövdəyə dəyən qəlpələrin orta sayı
	const int32 Say = FMath::Min(int32(Gz) + (FMath::FRand() < FMath::Frac(Gz) ? 1 : 0), 60);
	if (!Say) return;
	const double Ds = 9 * Iri * FMath::Exp(-R / 45), Zr = (P - GetActorLocation() / METR).GetSafeNormal().Z > .75 ? N().Dam : N().Yan;
	int32 De = 0;
	for (int32 I = 0; I < Say; I++) De += Ds * Ixtiyari(.35, 1.9) > Zr;
	if (N().bTirtil) { // zirehli: kənardan zədə
		if (!bDayanib && R < 6 && FMath::FRand() < .12 * Iri * Iri) bDayanib = true;
		if (Say > 12 && FMath::FRand() < .25) Lz = FMath::Min(Lz * 1.35, 3.0); // optika
	}
	const bool bRkt = Reaktiv() || Nov == ETex::OSA || Nov == ETex::YUK;
	for (int32 I = 0; I < De && Can > 0; I++) {
		Can -= N().bTirtil ? .05 : .03;
		const double X = FMath::FRand();
		if (X < .10) bDayanib = true;
		else if (X < (Nov == ETex::OSA || Artilleriya() ? .24 : .15)) bSilahsiz = true;
		else if (X < (bRkt ? .262 : .156)) return Dagit(true, Kim); // sursat alışdı
	}
	if (Can <= 0) Dagit(false, Kim);
	else if (De) {
		if (De > 3 && !Yerisiz()) Sarsil(P);
		ZedeDe();
	}
}
FString ATexnika::Hal() const {
	if (bDagildi) return TEXT("məhv edilib");
	FString S;
	if (bSilahsiz) S = Nov == ETex::OSA ? TEXT("radarı sıradan çıxıb, raket ata bilmir") : TEXT("atəş aça bilmir");
	if (bDayanib) S += S.IsEmpty() ? TEXT("hərəkət edə bilmir") : TEXT(", yerindən tərpənə bilmir");
	if (S.IsEmpty() && Can < .8) S = TEXT("zədələnib");
	return S;
}
/// Zərbənin nəticəsi radio ilə deyilir: yalnız yeni zədə
void ATexnika::ZedeDe() {
	if (bDagildi) return;
	const int32 H = (bSilahsiz ? 1 : 0) | (bDayanib ? 2 : 0) | (Can < .8 ? 4 : 0) | (Can < .4 ? 8 : 0);
	if (!(H & ~ZedeH)) return;
	ZedeH |= H;
	if (bSilahsiz) bAt = bPul = false, SalvoQ = 0;
	if (Teref == 1 && !bBelli && !bElan) return;
	ATaktikiOyun::Mesaj(this, FString::Printf(TEXT("%s %s: %s"), Teref == 0 ? TEXT("Bizim") : TEXT("Düşmənin"), *XeberAd(), *Hal()), Teref == 0 ? FString() : FString(TEXT("Zərbənin nəticəsi")));
	UE_LOG(LogTaktiki, Display, TEXT("TEXNİKA zədə: %s tərəf %d, can %.2f%s%s"), *Ad, Teref, Can, bSilahsiz ? TEXT(", silahsız") : TEXT(""), bDayanib ? TEXT(", hərəkətsiz") : TEXT(""));
}
void ATexnika::Tab(const TCHAR *S) {
	if (Teref != 1 || GetWorld()->GetTimeSeconds() < TabT) return;
	TabT = GetWorld()->GetTimeSeconds() + 6;
	ATaktikiOyun::Mesaj(this, FString::Printf(TEXT("Düşmənin %s: %s"), *XeberAd(), S), TEXT("Zərbənin nəticəsi"));
}
void ATexnika::Kocur(const FVector2D &P, double Yw) {
	P2 = P, Yaw = Yw;
	Z = YerZ(P.X, P.Y);
	QYaw = 0;
	Hereket(0);
}
void ATexnika::Gizlet(bool b) {
	SetActorHiddenInGame(b);
	for (UStaticMeshComponent *C : { Govde.Get(), Qulle.Get() }) C->SetCollisionEnabled(b || !C->GetStaticMesh() ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryOnly);
	Qab->SetCollisionEnabled(b ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryOnly);
}
void ATexnika::Dagit(bool bSr, ACanli *Kim) {
	if (bDagildi) return;
	bDagildi = true;
	Can = 0;
	QazI = SukI = 0;
	bAt = bPul = false;
	AOyuncu *O = Surucu;
	TArray<AEsger *> Ic(Icinde);
	if (O) Dus();
	const FVector P = GetActorLocation() / METR + FVector(0, 0, 1.4);
	for (UStaticMeshComponent *C : { Govde.Get(), Ged[0].Get(), Ged[1].Get(), Qulle.Get(), Lule.Get() }) {
		C->SetCustomPrimitiveDataFloat(0, 1);
		ACanli::IstiQoy(C, true, 1);
	}
	if (bSr && Qulle->GetStaticMesh()) { // sursat partlayıb: qüllə havaya uçur
		Qulle->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		Qulle->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		QulleU = FVector(Ixtiyari(-2.5, 2.5), Ixtiyari(-2.5, 2.5), Ixtiyari(8, 13));
		QulleD = FVector(Ixtiyari(-140, 140), Ixtiyari(-60, 60), Ixtiyari(-140, 140));
	}
	Partlayis::Partlat(GetWorld(), P, bSr ? 9 : 2.5, bSr ? 4 : 1, 300, Kim);
	if (AEffekt *F = AEffekt::Al(this)) F->Yandir(GetActorLocation() / METR + GetActorUpVector() * 1.3, 1.3, 240);
	if (O && O->Sagdir()) O->Dalga(bSr ? 400 : 95, P, Kim);
	for (AEsger *E : Ic)
		if (E && E->Sagdir()) E->Dalga(bSr ? 260 : 60, P, Kim);
	ATaktikiOyun::Mesaj(this, FString::Printf(TEXT("%s %s məhv edildi"), Teref == 0 ? TEXT("Bizim") : TEXT("Düşmənin"), *XeberAd()));
	UE_LOG(LogTaktiki, Display, TEXT("TEXNİKA məhv oldu: %s tərəf %d %s"), *Ad, Teref, bSr ? TEXT("(sursat)") : TEXT(""));
	SesM->Stop();
	SesT->Stop();
}

// ---------- kadr ----------
void ATexnika::GorunusYenile(double Dt) {
	const FVector Gz = Ses::Dinleyici(GetWorld());
	const double M = FVector::Dist(Gz, GetActorLocation()) / METR, Hz = FMath::Abs(V) / FMath::Max(N().Suret, 1.0);
	for (int32 I = 0; I < 2; I++)
		if (M < 900 && FMath::Abs(V) + FMath::Abs(SukI) > .02) Ged[I]->SetCustomPrimitiveDataFloat(1, float(FMath::Fmod(Faz[I], 5000.0)));
	if (bDagildi) {
		if (!QulleU.IsZero()) { // uçan qüllə
			QulleU.Z -= 9.8 * Dt;
			FVector P = Qulle->GetComponentLocation() + QulleU * Dt * METR;
			Qulle->AddWorldRotation(FRotator(QulleD.X, QulleD.Y, QulleD.Z) * Dt);
			if (const double Yz = (YerZ(P.X / METR, P.Y / METR) + .35) * METR; P.Z < Yz && QulleU.Z < 0) {
				P.Z = Yz;
				QulleU = FVector::ZeroVector;
				Ses::Cal(this, TEXT("metal"), P, 12, 14, .35);
			}
			Qulle->SetWorldLocation(P);
		}
		return;
	}
	if (Yerisiz() || (bBatareya && FMath::Abs(V) < .05)) {
		if (SesM->IsPlaying()) SesM->Stop(), SesT->Stop();
		return;
	}
	auto Ss = [&](UAudioComponent *C, double G, double T) {
		if (M < 700 && G > .002) {
			if (!C->IsPlaying() && C->Sound) C->Play(FMath::FRand() * 3);
			C->SetVolumeMultiplier(float(G * Ses::Ana * (1 - .85 * Ses::Kar)));
			C->SetPitchMultiplier(float(T));
		} else if (C->IsPlaying()) {
			C->Stop();
		}
	};
	const double Uz = FMath::Min(1.0, 15 / FMath::Max(M, 1.0)) * (Surucu ? .6 : 1);
	SesN = FMath::FInterpTo(SesN, FMath::Max(Hz, FMath::Abs(QazI) * .55 + FMath::Abs(SukI) * .3), Dt, 2.5);
	Ss(SesM, Uz * (.55 + .45 * SesN), .82 + .62 * SesN);
	Ss(SesT, Uz * FMath::Min(Hz * 1.6, .9), .6 + .75 * Hz);
	AEffekt *F = AEffekt::Al(this);
	if (!F || M > 1400 || (TozT -= Dt) > 0) return;
	TozT = M < 300 ? .13 : .3;
	const AMuhit *Mh = AMuhit::Al(GetWorld());
	if (Can < .6) F->Tustu(GetActorLocation() / METR + GetActorUpVector() * N().Hund, 1.0 * (1.4 - Can), 3.4, .5, FVector(0, 0, 1.2)); // zədəli maşın tüstüləyir
	if (FMath::Abs(V) > 2.2 && Mh && Mh->Gun != EGun::Yagis)
		for (int32 I = -1; I <= 1; I += 2) F->Tustu((GetActorLocation() + (GetActorForwardVector() * -FMath::Sign(V) * N().Uz * .9 + GetActorRightVector() * I * N().En * .8) * METR) / METR + FVector(0, 0, .4), 1.3 + 1.6 * Hz, 1.8 + 2.4 * Hz, .12 + .22 * Hz, FVector(0, 0, .6) - GetActorForwardVector() * V * .15);
	if (Govde->DoesSocketExist(TEXT("n_egzoz"))) F->Tustu(Govde->GetSocketLocation(TEXT("n_egzoz")) / METR, .35 + .5 * SesN, .9 + .8 * SesN, .08 + .20 * SesN, GetActorRightVector() * (Nov == ETex::TANK ? -1.6 : 1.2) + FVector(0, 0, .8));
}
void ATexnika::Tick(float Dtf) {
	const FUzunIs Uz_(TEXT("texnika"));
	Super::Tick(Dtf);
	const double Dt = FMath::Min(double(Dtf), .05);
	if (bDagildi) {
		if (!QulleU.IsZero()) GorunusYenile(Dt);
		if (FMath::Abs(V) > .05) Hereket(Dt);
		return;
	}
	if (Surucu) Idare(Dt);
	else Suni(Dt);
	if (!Yerisiz() && (FMath::Abs(QazI) + FMath::Abs(SukI) + FMath::Abs(V) + FMath::Abs(Yel) + FMath::Abs(YanY) + FMath::Abs(YelV) > .01 || (KecT += Dt) < 1)) Hereket(Dt);
	if (Surucu) Kamera(Dt);
	Silah(Dt);
	GorunusYenile(Dt);
	if ((RpgT -= Dt) <= 0) { // qumbaraatanlı düşmən əsgərləri bizi görür; mühərrikin səsini hamı eşidir
		RpgT = 1.2;
		for (ACanli *K : ACanli::Hami(GetWorld())) {
			AEsger *E = Cast<AEsger>(K);
			if (!E || E->Teref == Teref || !E->Doyuscu()) continue;
			const double M = FVector::Dist(E->GetActorLocation(), GetActorLocation()) / METR;
			if (E->Silah.Mermi == EMermi::Raket && M < 320 && Gorunur(GetWorld(), E->Goz(), Merkez(), E, this)) E->TexnikaGor(this);
			else if (M < 130 && FMath::Abs(V) > 1) E->SesEsitdi(GetActorLocation(), 130);
		}
	}
}
