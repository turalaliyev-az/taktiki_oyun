#include "Hava.h"

#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dunya.h"
#include "Effekt.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Esger.h"
#include "Gulle.h"
#include "Oyuncu.h"
#include "Partlayis.h"
#include "Ses.h"
#include "Sound/SoundWave.h"
#include "TaktikiOyun.h"
#include "Texnika.h"
#include "Zerbe.h"
#include "Bolme.h"

const FHavNov &HavNov(EHava N) {
	static const FHavNov L[] = {
		{ TEXT("Mi-17"), TEXT("mi17"), 58, 45, 4.2, 4, 9 },
		{ TEXT("Mi-24"), TEXT("mi24"), 66, 60, 5.0, 12, 8 },
		{ TEXT("Su-25"), TEXT("su25"), 185, 420, 25, 16, 8 },
		{ TEXT("Zərbə PUA-sı"), TEXT("pua"), 42, 1100, 4, 2, 5 },
	};
	return L[int32(N)];
}
namespace {
TMap<TWeakObjectPtr<const UWorld>, TArray<AHava *>> Siyahi;
double Ferq(double A, double B) { return FMath::FindDeltaAngleDegrees(A, B); }
double Yaxin(double X, double H, double Ad) { return X + FMath::Clamp(H - X, -Ad, Ad); }
FVector2D D2(const FVector &V) { return FVector2D(V.X, V.Y); }
double Bucaq(const FVector2D &V) { return FMath::RadiansToDegrees(FMath::Atan2(V.Y, V.X)); }
} // namespace
const TArray<AHava *> &AHava::Hami(const UWorld *W) { return Siyahi.FindOrAdd(W); }

AHava::AHava() {
	PrimaryActorTick.bCanEverTick = true;
	Kok = CreateDefaultSubobject<USceneComponent>(TEXT("Kok"));
	RootComponent = Kok;
	Kok->SetMobility(EComponentMobility::Movable);
	auto M = [this](const TCHAR *Ad_, USceneComponent *Kime) {
		auto *C = CreateDefaultSubobject<UStaticMeshComponent>(Ad_);
		C->SetupAttachment(Kime);
		C->SetMobility(EComponentMobility::Movable);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCanEverAffectNavigation(false);
		C->SetGenerateOverlapEvents(false);
		return C;
	};
	Govde = M(TEXT("Govde"), Kok);
	Perv = M(TEXT("Perv"), Govde);
	Quyruq = M(TEXT("Quyruq"), Govde);
	Sassi = M(TEXT("Sassi"), Govde);
	Kam = CreateDefaultSubobject<UCameraComponent>(TEXT("Kam"));
	Kam->SetupAttachment(Kok);
	Kam->SetUsingAbsoluteLocation(true);
	Kam->SetUsingAbsoluteRotation(true);
	Kam->bConstrainAspectRatio = false;
	Ses1 = CreateDefaultSubobject<UAudioComponent>(TEXT("Ses"));
	Ses1->SetupAttachment(Kok);
	Ses1->bAutoActivate = false;
	Ses1->bOverrideAttenuation = true;
	Ses1->AttenuationOverrides.bAttenuate = false;
	Ses1->AttenuationOverrides.bSpatialize = true;
}
void AHava::BeginPlay() {
	Super::BeginPlay();
	Siyahi.FindOrAdd(GetWorld()).Add(this);
}
void AHava::EndPlay(const EEndPlayReason::Type R) {
	if (auto *L = Siyahi.Find(GetWorld())) L->Remove(this);
	if (R != EEndPlayReason::Destroyed) Siyahi.Remove(GetWorld());
	Super::EndPlay(R);
}
AHava *AHava::Yarat(UWorld *W, EHava Nv, int32 T, const FVector2D &Q, double Hnd, double Yw) {
	FActorSpawnParameters Sp;
	Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AHava *X = W->SpawnActor<AHava>(AHava::StaticClass(), FVector(Q.X, Q.Y, 0) * METR, FRotator(0, Yw, 0), Sp);
	if (!X) return nullptr;
	X->P = FVector(Q.X, Q.Y, X->YerZ(Q.X, Q.Y) + Hnd);
	X->Yaw = Yw;
	X->V = FRotator(0, Yw, 0).Vector() * HavNov(Nv).Suret * (Hnd < 3 ? 0 : 1);
	X->Qur(Nv, T);
	return X;
}
void AHava::Qur(EHava Nv, int32 T) {
	Nov = Nv;
	Teref = T;
	Ad = N().Ad;
	auto Yk = [&](const TCHAR *H) { const FString X = FString::Printf(TEXT("%s_%s"), N().Model, H); return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Texnika/%s.%s"), *X, *X), nullptr, LOAD_NoWarn | LOAD_Quiet); };
	Govde->SetStaticMesh(Yk(TEXT("govde")));
	if (!Govde->GetStaticMesh()) {
		UE_LOG(LogTaktiki, Error, TEXT("hava modeli yoxdur: %s"), N().Model);
		return;
	}
	auto Nq = [&](const TCHAR *X) { return Govde->DoesSocketExist(X) ? Govde->GetSocketTransform(X, RTS_Component).GetLocation() : FVector::ZeroVector; };
	Perv->SetStaticMesh(Yk(TEXT("perv")));
	Quyruq->SetStaticMesh(Yk(TEXT("quyruq")));
	if (Nov != EHava::SU25 && Nov != EHava::MI24) Sassi->SetStaticMesh(Yk(TEXT("sassi"))); // uçuşda təkərlər yığılıb
	Perv->SetRelativeLocation(Nq(TEXT("p_perv")));
	Quyruq->SetRelativeLocation(Nq(TEXT("p_quyruq")));
	Sassi->SetRelativeLocation(Nq(TEXT("p_sassi")));
	Govde->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Govde->SetCollisionObjectType(ECC_Vehicle);
	Govde->SetCollisionResponseToAllChannels(ECR_Ignore);
	Govde->SetCollisionResponseToChannel(KANAL_GULLE, ECR_Block);
	Govde->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	for (UStaticMeshComponent *C : { Govde.Get(), Perv.Get(), Quyruq.Get(), Sassi.Get() }) {
		C->SetCustomPrimitiveDataFloat(0, 0);
		C->SetCustomPrimitiveDataFloat(1, 0);
		C->SetCustomPrimitiveDataFloat(2, Teref == 0 ? 0.f : 1.f);
		ACanli::IstiQoy(C, true, C == Govde ? .6 : .4);
	}
	const TCHAR *Sa = Heli() ? TEXT("tx_heli") : Nov == EHava::PUA ? TEXT("tx_pua") : TEXT("tx_reaktiv");
	if (auto *W = LoadObject<USoundWave>(nullptr, *FString::Printf(TEXT("/Game/Ses/%s.%s"), Sa, Sa), nullptr, LOAD_NoWarn | LOAD_Quiet)) W->bLooping = true, Ses1->SetSound(W);
	BaxYaw = Yaw;
	Gorunus(0);
}
double AHava::YerZ(double X, double Y) const {
	const ADunya *D = ADunya::Al(this);
	return D ? D->Hund(X, Y) : 0;
}
double AHava::YerdenHund() const { return P.Z - YerZ(P.X, P.Y); }
double AHava::AraHund(const FVector2D &Yn, double Uz) const {
	double H = -1e9;
	for (double M = 0; M <= Uz; M += FMath::Max(25.0, Uz / 10)) H = FMath::Max(H, YerZ(P.X + Yn.X * M, P.Y + Yn.Y * M));
	return H;
}

// ---------- tapşırıqlar ----------
void AHava::Enis(const TArray<FVector2D> &Y) { Yol = Y, Yi = 0, Is = ENIS, Faza = 0, IsT = 0; }
void AHava::Atil(const TArray<FVector2D> &Y) { Yol = Y, Yi = 0, Is = ATIL, Faza = 0, IsT = 0; }
void AHava::Hucum(const FVector2D &H, int32 G) { Hd = H, Gedis = G, Is = HUCUM, Faza = 0, IsT = 0; }
void AHava::Dovre(const FVector2D &H, double R, double San) { Hd = H, DvR = R, DvT = San, Is = DOVRE, IsT = 0; }
void AHava::Get(double Yw) { YawGet = Yw, Is = GET, IsT = 0, Faza = 0; }
void AHava::Mindir(AOyuncu *O, const TArray<AEsger *> &L) {
	Oy = O;
	Icinde.Reset();
	for (AEsger *E : L)
		if (E) E->Icerde(this), Icinde.Add(E);
	if (O) O->Min(this), BaxYaw = Yaw + 35, BaxPit = -12;
}
double AHava::CatmaT() const {
	if ((Is != ENIS && Is != ATIL) || !Yol.Num() || bYerde) return 0;
	double M = FVector2D::Distance(D2(P), Yol[FMath::Min(Yi, Yol.Num() - 1)]);
	for (int32 I = Yi; I + 1 < Yol.Num(); I++) M += FVector2D::Distance(Yol[I], Yol[I + 1]);
	return M / N().Suret + (Is == ENIS ? 14 : 0);
}
void AHava::Dondur(double X, double Y) {
	BaxYaw = FMath::UnwindDegrees(BaxYaw + FMath::RadiansToDegrees(X));
	BaxPit = FMath::Clamp(BaxPit + FMath::RadiansToDegrees(Y), -75.0, 35.0);
}
AActor *AHava::HedefTap(const FVector2D &M, double R, bool bZ) const {
	AActor *En = nullptr;
	double Ex = 0;
	auto Bax = [&](AActor *X, const FVector &Q, double Cm) {
		const double D = FVector2D::Distance(D2(Q / METR), M);
		if (D > R) return;
		const double S = Cm * (1.2 - D / R) * (.7 + .6 * FMath::FRand());
		if (S > Ex) Ex = S, En = X;
	};
	for (ATexnika *T : ATexnika::Hami(GetWorld()))
		if (T->Teref != Teref && T->Sagdir()) Bax(T, T->GetActorLocation(), T->Nov == ETex::OSA ? 5 : T->Nov == ETex::TANK ? 4 : 3);
	if (!bZ)
		for (ACanli *K : ACanli::Hami(GetWorld()))
			if (K->Teref != Teref && K->Sagdir() && !K->bIcerde)
				if (const AEsger *E = Cast<AEsger>(K); !E || E->Doyuscu()) Bax(K, K->GetActorLocation(), K->bOyuncu ? .8 : 1);
	return En;
}

// ---------- uçuş ----------
void AHava::Get_(const FVector &Vh, double YawH, double Dt) {
	FVector Dv = (Vh - V) * 1.1;
	Dv = Dv.GetClampedToMaxSize(N().Tecil);
	A = FMath::VInterpTo(A, Dv, Dt, 2.2);
	V += A * Dt;
	P += V * Dt;
	const double Fb = Ferq(Yaw, YawH), Dn = FMath::Clamp(Fb * 1.2, -38.0, 38.0);
	Yaw = FMath::UnwindDegrees(Yaw + Dn * Dt);
	// təcil pərin meyli ilə yaranır: irəli getmək üçün burun aşağı
	const FVector Ay = A.RotateAngleAxis(-Yaw, FVector::UpVector), Vy = V.RotateAngleAxis(-Yaw, FVector::UpVector);
	Tg = FMath::FInterpTo(Tg, FMath::Clamp(-FMath::RadiansToDegrees(Ay.X / 9.8) * .9 - Vy.X * .085, -22.0, 18.0), Dt, 2.4);
	Kren = FMath::FInterpTo(Kren, FMath::Clamp(FMath::RadiansToDegrees(Ay.Y / 9.8) * .9 + Dn * .35 * FMath::Min(Vy.X / 40, 1.0), -28.0, 28.0), Dt, 2.4);
	if (const double Yz = YerZ(P.X, P.Y); P.Z < Yz) P.Z = Yz, V.Z = FMath::Max(V.Z, 0.0);
}
void AHava::HeliUc(double Dt) {
	const double T = GetWorld()->GetTimeSeconds();
	FVector2D Ht = Hd;
	double Hs = N().Hund, Vs = N().Suret, YawH = Yaw;
	if (Is == ENIS || Is == ATIL) {
		while (Yi < Yol.Num() - 1 && FVector2D::Distance(D2(P), Yol[Yi]) < 130) Yi++;
		Ht = Yol[Yi];
		if (Is == ATIL) Hs = 340;
	}
	const FVector2D Dl = Ht - D2(P);
	const double M = Dl.Size();
	const FVector2D Yn = M > .5 ? Dl / M : FVector2D(FMath::Cos(FMath::DegreesToRadians(Yaw)), FMath::Sin(FMath::DegreesToRadians(Yaw)));
	if (bYerde) { // yerdədir
		V = A = FVector::ZeroVector;
		P.Z = YerZ(P.X, P.Y);
		Tg = FMath::FInterpTo(Tg, 0, Dt, 3), Kren = FMath::FInterpTo(Kren, 0, Dt, 3);
		Bosalt(Dt);
		return;
	}
	if (Is == GOZLE) {
		Get_(FVector(FMath::Sin(T * .3) * .6, FMath::Cos(T * .23) * .6, 0), Yaw, Dt);
		return;
	}
	if (Is == GET) {
		const FVector2D Y(FMath::Cos(FMath::DegreesToRadians(YawGet)), FMath::Sin(FMath::DegreesToRadians(YawGet)));
		const double Hh = AraHund(Y, 500) + N().Hund, Vz = FMath::Clamp((Hh - P.Z) * .35, -6.0, 9.0), K = FMath::Clamp((YerdenHund() - 4) / 25, .08, 1.0);
		Get_(FVector(Y.X * Vs * K, Y.Y * Vs * K, Vz), YawGet, Dt);
		IsT += Dt;
		if (IsT > 75 && !Oy && D2(P).Size() > 2600) Destroy();
		return;
	}
	if (Is == HUCUM) {
		IsT += Dt;
		const double Hz = AraHund(Yn, FMath::Min(M, 500.0)) + Hs;
		if (Faza == 0) { // yaxınlaş və atəş aç
			YawH = Bucaq(Yn);
			Vs = M < 1500 ? 38 : N().Suret;
			Get_(FVector(Yn.X * Vs, Yn.Y * Vs, FMath::Clamp((Hz - P.Z) * .3, -7.0, 8.0)), YawH, Dt);
			if (M < 2300 && (AtT -= Dt) <= 0) {
				if (!HdA.IsValid()) HdA = HedefTap(Hd, 420, false);
				AActor *X = HdA.Get();
				const ATexnika *Tx = Cast<ATexnika>(X);
				const ACanli *Kc = Cast<ACanli>(X);
				if ((Tx && !Tx->Sagdir()) || (Kc && !Kc->Sagdir())) HdA = nullptr, X = nullptr;
				const FVector Hp = X ? X->GetActorLocation() : FVector(Hd.X, Hd.Y, YerZ(Hd.X, Hd.Y) + 1) * METR;
				const FVector Gz = Govde->GetComponentTransform().TransformPosition(FVector(560, 0, 60));
				const double Mh = FVector::Dist(Hp, Gz) / METR;
				if (Tx && Mh > 700 && Sira == 0 && ATexnika::Gorunur(GetWorld(), Gz, Hp + FVector(0, 0, 150), this, X)) { // zirehə idarə olunan raket
					const FVector Rk = Govde->GetSocketLocation(TEXT("n_raket"));
					ARaket::At(GetWorld(), ARaket::TEQR, Teref, Rk, (Hp - Rk).GetSafeNormal(), X, Hp, nullptr, this, V);
					Ses::Ates(this, Rk, false, TEXT("tx_raket"));
					AtT = 3.5, Sira = 1;
				} else if (Teref == 0 && UZerbeSistemi::YaxinDost(GetWorld(), 0, Hp / METR, 55)) { // hədəfin yanında özümüzünkü var
					AtT = .5;
				} else if (Mh < 1250 && Mh > 260) {
					Raket((Hp + FVector(Qauss(0, 1100), Qauss(0, 1100), 0) * (Mh / 1250) - Govde->GetSocketLocation(TEXT("n_raket"))).GetSafeNormal());
					AtT = ++KobS % 8 ? .11 : 1.6;
				} else if (Mh <= 700) {
					AtT = .2;
				} else {
					AtT = .4;
				}
				if (Mh < 900 && Nov == EHava::MI24 && !(Teref == 0 && UZerbeSistemi::YaxinDost(GetWorld(), 0, Hp / METR, 22))) TopAt(Hp, nullptr); // burun topu
			}
			if (M < 230 || IsT > 90) Faza = 1, IsT = 0, Sira = 0, HdA = nullptr, YawGet = Yaw + (FMath::FRand() < .5 ? -1 : 1) * Ixtiyari(95, 140), Tele();
		} else { // yana çıx, sonra qayıt
			const FVector2D Y(FMath::Cos(FMath::DegreesToRadians(YawGet)), FMath::Sin(FMath::DegreesToRadians(YawGet)));
			const double Hg = AraHund(Y, 500) + Hs;
			Get_(FVector(Y.X * N().Suret, Y.Y * N().Suret, FMath::Clamp((Hg - P.Z) * .35, -6.0, 9.0)), YawGet, Dt);
			if (IsT > 24 || M > 1900) {
				Faza = 0, IsT = 0;
				if (--Gedis <= 0) Get(YawGet);
			}
		}
		return;
	}
	// eniş və desant yolu
	const bool bSon = Yi == Yol.Num() - 1;
	double Hh = AraHund(Yn, FMath::Min(M, 500.0)) + Hs, Vz;
	if (Is == ENIS && bSon) {
		Vs = FMath::Min(Vs, FMath::Sqrt(2 * 2.6 * FMath::Max(M - 2, 0.0)) + .25);
		if (M < 420) Hh = YerZ(Ht.X, Ht.Y) + FMath::Max(FMath::Min(M * .16 + 8, Hs), 0.0);
		if (M < 9) Hh = YerZ(P.X, P.Y) - 1;
		if (M < 2.5) Vs = FMath::Min(Vs, .6);
	}
	const double Yh = YerdenHund();
	Vz = FMath::Clamp((Hh - P.Z) * .4, M < 9 && Is == ENIS && bSon ? -FMath::Clamp(Yh * .35, .7, 5.0) : -8.0, 9.0);
	YawH = M > 25 ? Bucaq(Yn) : Yaw;
	Get_(FVector(Yn.X * Vs, Yn.Y * Vs, Vz), YawH, Dt);
	if (Is == ENIS && bSon && M < 9 && Yh < .15) {
		bYerde = true;
		BosT = 0;
		Ses::Cal(this, TEXT("metal"), P * METR, 2, 10, .4);
		if (Teref == 0) ATaktikiOyun::Mesaj(this, bGozle ? TEXT("Yerdəyəm, minin! Çox gözləyə bilmərəm") : TEXT("Yerdəyik. Düşün, düşün!"), TEXT("Pilot"));
	}
	if (Is == ATIL && bSon) {
		const bool bY = M < 520 || Faza == 1;
		if (bY && !bYasil) {
			bYasil = true;
			if (Oy) ATaktikiOyun::MesajY(this, TEXT("Yaşıl işıq! F düyməsi ilə atıl"), TEXT("Pilot")), Ses::Ui(this, TEXT("klik"), 0, .7);
		}
		if (M < 380) Faza = 1;
		if (Faza == 1) {
			BosT += Dt;
			if (Oy && BosT > 5) OyuncuCix(); // gecikən özü atılır
			if (!Oy && Icinde.Num() && BosT > .8) {
				BosT = 0;
				AEsger *E = Icinde.Pop();
				if (E && E->Sagdir()) E->Parasut(P * METR + FRotator(0, Yaw, 0).RotateVector(FVector(-150, 190, -60)), V);
			}
			if (!Oy && !Icinde.Num() && M > 60) Get(Yaw);
		}
	}
}
void AHava::Bosalt(double Dt) {
	BosT += Dt;
	if (Oy || bGozle) return; // oyunçu özü düşür; çıxışda dəstəni gözləyir
	if (Icinde.Num()) {
		if (BosT > .7) {
			BosT = 0;
			AEsger *E = Icinde.Pop();
			const int32 I = Icinde.Num();
			FVector Q = P + FRotator(0, Yaw, 0).RotateVector(FVector(1.5 - I * .5, (I % 2 ? 1 : -1) * 3.4, 0));
			Q.Z = YerZ(Q.X, Q.Y);
			if (E && E->Sagdir()) E->Cole(Q * METR, Yaw + (I % 2 ? 90 : -90));
		}
		return;
	}
	if (BosT > 4) bYerde = false, Get(Yaw + 40);
}
void AHava::OyuncuCix() {
	AOyuncu *O = Oy;
	if (!O) return;
	if (bYerde) {
		FVector Q = P + FRotator(0, Yaw, 0).RotateVector(FVector(2.2, -3.2, 0));
		Q.Z = YerZ(Q.X, Q.Y);
		Oy = nullptr;
		O->Dus(Q * METR, Yaw - 90);
		BosT = 0;
	} else if (Is == ATIL && YerdenHund() > 90) {
		Oy = nullptr;
		O->ParasutleAtil(P * METR + FRotator(0, Yaw, 0).RotateVector(FVector(0, -230, -120)), V, Yaw);
		BosT = 0;
		Faza = 1;
	} else {
		ATaktikiOyun::MesajY(this, TEXT("Hələ düşmək olmaz"), TEXT("Pilot"));
	}
}
void AHava::TopAt(const FVector &Hp, ACanli *S) {
	const FVector Tp = Govde->GetSocketLocation(TEXT("n_top"));
	const double Mh = FVector::Dist(Tp, Hp) / METR;
	const FUcusM U = MermiUcusu("30x165", Mh);
	const double Yy = S ? .16 : .55;
	FVector Y = (Hp + FVector(0, 0, U.Dusme * METR) + FVector(Qauss(0, 1), Qauss(0, 1), Qauss(0, 1)) * Mh * Yy - V * U.T * METR - Tp).GetSafeNormal();
	if (FVector Yt; S && Balistika::Tusla("30x165", Tp / METR, Hp / METR, V, FVector::ZeroVector, Yt)) Y = (Yt + FVector(Qauss(0, 1), Qauss(0, 1), Qauss(0, 1)) * Yy * .01).GetSafeNormal();
	if (S) { // dönmə bucağı məhduddur: Su-25-in topu yalnız burnun baxdığı yerə atır
		const FVector On = GetActorForwardVector();
		const double Mx = Nov == EHava::SU25 ? 2.5 : 70, B = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Y, On), -1.0, 1.0)));
		if (B > Mx) Y = FVector(FQuat::Slerp(On.ToOrientationQuat(), Y.ToOrientationQuat(), Mx / B).GetForwardVector());
	}
	const FVector Nis = Hp / METR;
	GetWorld()->GetSubsystem<UGulleSistemi>()->AtMermi(Tp / METR, Y * 960 + V, "30x165", S, Teref, this, true, S ? &Nis : nullptr);
	if (AEffekt *F = AEffekt::Al(this)) F->AgizAlovu(Tp / METR, Y, false);
	Ses::Ates(this, Tp, false, TEXT("tx_otuz"));
}
void AHava::RaketAt(const FVector &Yon, ACanli *S) {
	KobS++;
	Atici = S;
	Raket(Yon);
	Atici = nullptr;
}
void AHava::IdareliAt(AOyuncu *O, const FVector &Hp) {
	const FVector Rk = Govde->GetSocketLocation(TEXT("n_raket")) + (KobS++ % 2 ? FVector::ZeroVector : GetActorRightVector() * (-2.0 * Govde->GetSocketTransform(TEXT("n_raket"), RTS_Component).GetLocation().Y));
	const FVector Y = (Hp - Rk).GetSafeNormal(), On = GetActorForwardVector();
	ARaket::At(GetWorld(), ARaket::TEQR, Teref, Rk, FMath::VInterpNormalRotationTo(On, Y, 1, 30), nullptr, Hp, O, this, V);
	if (AEffekt *F = AEffekt::Al(this)) F->Tustu(Rk / METR - On * 1.5, 1.1, 1.8, .5, -On * 12);
	Ses::Ates(this, Rk, false, TEXT("tx_raket"));
}
bool AHava::BombaYeri(FVector &Q, double &San) const {
	// bomba ilə eyni hava müqaviməti, kobud addımla
	const ADunya *D = ADunya::Al(this);
	FVector X = P, U = V - FVector(0, 0, 2);
	constexpr double Ad_ = .08;
	for (double T = 0; T < 45; T += Ad_) {
		const Balistika::FAddim R = Balistika::Addim(X, U, 3.4 * Balistika::BC_SI, EEyri::G7, Ad_);
		U = R.V, X += U * Ad_;
		if (const double Yz = D ? D->Hund(X.X, X.Y) : 0; X.Z <= Yz) {
			Q = FVector(X.X, X.Y, Yz) * METR, San = T;
			return true;
		}
	}
	return false;
}
void AHava::BombaAt(ACanli *S) {
	const FVector Yr = Govde->GetSocketTransform(TEXT("n_bomba"), RTS_Component).GetLocation() * FVector(1, KobS++ % 2 ? -1 : 1, 1);
	FVector Q;
	double T;
	if (BombaYeri(Q, T))
		if (UZerbeSistemi *Zs = UZerbeSistemi::Al(this)) Zs->Elan(TEXT("Su-25 bombası"), Teref, Q / METR, 130, T, 2);
	ARaket::At(GetWorld(), ARaket::BOMBA, Teref, Govde->GetComponentTransform().TransformPosition(Yr), V.GetSafeNormal(), nullptr, Q, Cast<AOyuncu>(S), this, V);
	Ses::Cal(this, TEXT("metal"), P * METR, 2, 10, .5);
}
void AHava::Raket(const FVector &Y) {
	const FVector Q = Govde->GetSocketLocation(TEXT("n_raket")) + GetActorRightVector() * (KobS % 2 ? 0.0 : -2.0 * Govde->GetSocketTransform(TEXT("n_raket"), RTS_Component).GetLocation().Y);
	const FVector Yx = (Y + FVector(0, 0, Atici.IsValid() ? 0 : .006) + FVector(Qauss(0, .006), Qauss(0, .006), Qauss(0, .006))).GetSafeNormal();
	GetWorld()->GetSubsystem<UGulleSistemi>()->AtMermi(Q / METR, Yx * 45 + V, "S-8", Atici.Get(), Teref, this, true);
	if (AEffekt *F = AEffekt::Al(this)) F->Tustu(Q / METR - Yx * 1.5, .9, 1.6, .5, -Yx * 12);
	Ses::Ates(this, Q, false, TEXT("tx_raket"), 1.25, -4);
}
/// Hücum təyyarəsi: sabit sürət, dönmə krenlə; dalışda bomba və ya raket, sonra yuxarı
void AHava::TeyyareUc(double Dt) {
	IsT += Dt;
	const FVector2D Dl = Hd - D2(P);
	const double M = Dl.Size();
	double YawH = Yaw, Zh = AraHund(D2(V.GetSafeNormal()), 1500) + N().Hund, Vs = N().Suret, DnM = 22;
	if (Is == HUCUM) {
		if (Faza == 0) {
			YawH = Bucaq(Dl);
			const double Yz = YerZ(Hd.X, Hd.Y);
			if (!HdA.IsValid() && M < 4500) HdA = HedefTap(Hd, 380, false);
			if (const AActor *X = HdA.Get()) Hd = FMath::Lerp(Hd, D2(X->GetActorLocation() / METR), FMath::Min(Dt * .6, 1.0));
			if (M < 2600) Zh = Yz + FMath::Max(M * .17, 105.0); // dalış
			Zh = FMath::Max(Zh, AraHund(D2(V.GetSafeNormal()), 500) + 95);
			if (FMath::Abs(Ferq(Yaw, YawH)) < 5) {
				AtT -= Dt;
				if (M < 1500 && M > 750 && AtT <= 0 && !(Teref == 0 && UZerbeSistemi::YaxinDost(GetWorld(), 0, FVector(Hd.X, Hd.Y, 0), 95))) { // raketlər
					const FVector Hp(Hd.X + Qauss(0, 14), Hd.Y + Qauss(0, 14), Yz);
					Raket((Hp - P).GetSafeNormal());
					KobS++;
					AtT = .07;
				}
				// bombanın düşmə nöqtəsi
				double Td = 0;
				{
					const double H = P.Z - Yz, Vz = V.Z;
					Td = (Vz + FMath::Sqrt(FMath::Max(Vz * Vz + 2 * 9.81 * H, 0.0))) / 9.81;
				}
				if (Teref == 0 && M < 2200 && UZerbeSistemi::YaxinDost(GetWorld(), 0, FVector(Hd.X, Hd.Y, 0), 95)) { // özümüzünkülər zonadadır: bombasız keçir, sonra qayıdır
					if (Faza == 0) ATaktikiOyun::Mesaj(this, TEXT("Hədəfin yanında bizimkilər var, atmıram"), Ad);
					Faza = 1, IsT = 0, Sira = 0, HdA = nullptr;
				} else if (Sira < 2 && M < D2(V).Size() * Td * .97 + Sira * 0 && M > 120 && AtT2 <= 0) {
					const FVector Q = Govde->GetComponentTransform().TransformPosition(Govde->GetSocketTransform(TEXT("n_bomba"), RTS_Component).GetLocation() * FVector(1, Sira ? -1 : 1, 1));
					ARaket::At(GetWorld(), ARaket::BOMBA, Teref, Q, V.GetSafeNormal(), nullptr, FVector(Hd.X, Hd.Y, Yz) * METR, nullptr, this, V);
					Sira++;
					AtT2 = .16;
				}
				AtT2 -= Dt;
			}
			if (M < 260 || (M < 900 && FMath::Abs(Ferq(Yaw, YawH)) > 60)) Faza = 1, IsT = 0, Sira = 0, HdA = nullptr, Tele();
		} else if (IsT > 13) { // uzaqlaşıb qayıdır
			YawH = Bucaq(Dl);
			if (--Gedis <= 0) Get(Yaw);
			else if (FMath::Abs(Ferq(Yaw, YawH)) < 20) Faza = 0, IsT = 0;
			else Gedis++;
		}
		if (Faza == 1) Zh += 120;
	} else if (Is == GET) {
		YawH = YawGet;
		if (IsT > 30 && D2(P).Size() > 4000) {
			Destroy();
			return;
		}
	}
	const double Fb = Ferq(Yaw, YawH), Dn = FMath::Clamp(Fb * .8, -DnM, DnM);
	Yaw = FMath::UnwindDegrees(Yaw + Dn * Dt);
	Kren = FMath::FInterpTo(Kren, FMath::Clamp(Dn * 3.1, -68.0, 68.0), Dt, 2.5);
	const double Vz = FMath::Clamp((Zh - P.Z) * .55, -62.0, 55.0);
	V = FVector(FMath::Cos(FMath::DegreesToRadians(Yaw)) * Vs, FMath::Sin(FMath::DegreesToRadians(Yaw)) * Vs, FMath::FInterpTo(V.Z, Vz, Dt, 1.5));
	Tg = FMath::FInterpTo(Tg, FMath::RadiansToDegrees(FMath::Atan2(V.Z, Vs)) + 2, Dt, 4);
	P += V * Dt;
	if (const double Yz = YerZ(P.X, P.Y) + 30; P.Z < Yz) P.Z = Yz, V.Z = FMath::Max(V.Z, 20.0);
}
/// Öz zərbəmizin yeri və vaxtı hamıya bildirilir ki, heç kim zonada qalmasın
void AHava::ZerbeElan() {
	UZerbeSistemi *Zs = UZerbeSistemi::Al(this);
	if (!Zs || bPilot || Is != HUCUM || Faza != 0 || !Sagdir()) return;
	const AActor *X = HdA.Get();
	const FVector2D H = X ? D2(X->GetActorLocation() / METR) : Hd;
	const double M = FVector2D::Distance(D2(P), H), Ms = Nov == EHava::SU25 ? 1500 : 1250, T = FMath::Max(M - Ms, 0.0) / FMath::Max(D2(V).Size(), 30.0) + (Nov == EHava::SU25 ? 2 : 2.5);
	Zs->Tezele(this, Nov == EHava::SU25 ? TEXT("Su-25 zərbəsi") : TEXT("Mi-24 zərbəsi"), Teref, FVector(H.X, H.Y, YerZ(H.X, H.Y)), Nov == EHava::SU25 ? 130 : 70, T, Nov == EHava::SU25 ? 12 : 25);
}

// ---------- oyunçu pilot ----------
void AHava::PilotOl() {
	bPilot = true;
	PilH = FMath::Clamp(YerdenHund(), 25.0, 900.0);
	PilS = FMath::Max(D2(V).Size(), 130.0);
	Pl = FPilot();
	Pl.Nisan = FRotator(0, Yaw, 0).Vector();
	if (Nov != EHava::PUA) Is = PILOT;
	if (UZerbeSistemi *Zs = UZerbeSistemi::Al(this)) Zs->Qurtar(this);
}
void AHava::PilotCix() {
	bPilot = false;
	bYuxari = bUzaq = false;
	if (Nov != EHava::PUA && Sagdir()) Get(Bucaq(D2(P)));
}
void AHava::PilotUc(double Dt) {
	IsT += Dt;
	const double Kn = D2(P).Size();
	bUzaq = Kn > (Heli() ? 4500 : 8500);
	const FRotator Hr = (Kn > (Heli() ? 5200 : 10000) ? FVector(-P.X, -P.Y, 0).GetSafeNormal() : Pl.Nisan).Rotation(); // çox uzaqda avtomatik geri dönür
	if (Heli()) {
		const FVector On = FRotator(0, Yaw, 0).Vector(), Yn(-On.Y, On.X, 0);
		FVector Vh = On * (Pl.Irel > 0 ? 80 : 22) * Pl.Irel + Yn * Pl.Yan * 24;
		const double Sv = D2(V).Size();
		const double Qb = Sv > 6 ? AraHund(D2(V) / Sv, FMath::Max(Sv * 4, 40.0)) : YerZ(P.X, P.Y); // qarşıdakı ən hündür yer
		if (FMath::Abs(Pl.Qalx) > .05) {
			Vh.Z = Pl.Qalx * (Pl.Qalx > 0 ? 12 : 9);
			PilH = FMath::Clamp(P.Z - Qb, 5.0, 1200.0);
		}
		// düymə buraxılanda relyefin üstündə eyni hündürlüyü saxlayır
		const double Lz = FMath::Clamp((Qb + PilH - P.Z) * .6, -9.0, 15.0);
		if (FMath::Abs(Pl.Qalx) <= .05 || (Pl.Qalx < 0 && P.Z - Qb < 9)) Vh.Z = FMath::Max(Lz, Pl.Qalx < 0 ? -2.0 : -9.0);
		bYuxari = P.Z - Qb < 4 && Sv > 15;
		Get_(Vh, Hr.Yaw, Dt);
		return;
	}
	// təyyarə: burun siçanın göstərdiyi yerə gedir, dönmə krenlə
	PilS += ((Pl.Irel > .1 ? 245 : Pl.Irel < -.1 ? 125 : 185) - PilS) * Dt * .4;
	const double Yz3 = AraHund(D2(V.GetSafeNormal()), PilS * 3.2);
	const double Hz = P.Z + FMath::Min(V.Z, 0.0) * 2.6 - Yz3;
	bYuxari = Hz < 70;
	double Fy = Ferq(Yaw, Hr.Yaw) + Pl.Yan * 40, Fp = FMath::Clamp(Hr.Pitch, -50.0, 40.0) - Tg;
	if (P.Z - YerZ(P.X, P.Y) > 3500) Fp = FMath::Min(Fp, -Tg);
	if (bYuxari) Fp = FMath::Max(Fp, 26 - Tg);
	const double Ty = FMath::Clamp(Fy * 1.3, -27.0, 27.0), Tp = FMath::Clamp(Fp * 1.6, -15.0, bYuxari ? 30.0 : 19.0);
	DnV = FMath::FInterpTo(DnV, Ty, Dt, 3), DnP = FMath::FInterpTo(DnP, Tp, Dt, bYuxari ? 6 : 3.5);
	Yaw = FMath::UnwindDegrees(Yaw + DnV * Dt / FMath::Max(FMath::Cos(FMath::DegreesToRadians(Tg)), .5));
	Tg = FMath::Clamp(Tg + DnP * Dt, -55.0, 45.0);
	Kren = FMath::FInterpTo(Kren, FMath::Clamp(DnV * 2.9, -74.0, 74.0), Dt, 3);
	PilS = FMath::Clamp(PilS - FMath::Sin(FMath::DegreesToRadians(Tg)) * 9.8 * Dt * .8, 110.0, 275.0);
	V = FRotator(Tg, Yaw, 0).Vector() * PilS;
	P += V * Dt;
	if (const double Yz = YerZ(P.X, P.Y); P.Z < Yz + 2) Vur(9, P, nullptr); // yerə dəydi
}
void AHava::PuaUc(double Dt) {
	IsT += Dt;
	if (Is == DOVRE && IsT > DvT) Get(Yaw);
	if (Is == GET && IsT > 90) {
		Destroy();
		return;
	}
	double YawH = YawGet;
	if (Is == DOVRE) { // saat əqrəbi istiqamətində dövrə
		const FVector2D Dl = D2(P) - Hd;
		const double M = FMath::Max(Dl.Size(), 1.0);
		const FVector2D T(-Dl.Y / M, Dl.X / M);
		YawH = Bucaq(T + Dl / M * FMath::Clamp((DvR - M) / 350, -3.0, 1.5));
		// hədəf axtarışı: gördüyünü xəbər verir
		if ((KobT -= Dt) <= 0) {
			KobT = 2.5;
			TArray<ACanli *> L;
			for (ACanli *K : ACanli::Hami(GetWorld()))
				if (K->Teref != Teref && K->Sagdir() && !K->bIcerde && FVector2D::Distance(D2(K->GetActorLocation() / METR), Hd) < 700 && FMath::FRand() < .55 && ATexnika::Gorunur(GetWorld(), P * METR, K->Goz(), this, K)) L.Add(K);
			if (ATaktikiOyun *G = ATaktikiOyun::Al(this); G && L.Num() && Teref == 0) G->KesfM(0, L);
			if (Teref == 1 && Bomba > 0 && (AtT -= 2.5) <= 0) // düşmənin PUA-sı özü hədəf seçir
				if (AActor *X = HedefTap(Hd, 600, true)) Vur_(X->GetActorLocation()), AtT = 45;
		}
	}
	const double Dn = FMath::Clamp(Ferq(Yaw, YawH) * .6, -7.0, 7.0), Vs = N().Suret;
	Yaw = FMath::UnwindDegrees(Yaw + Dn * Dt);
	Kren = FMath::FInterpTo(Kren, Dn * 3.2, Dt, 1.5);
	Tg = FMath::FInterpTo(Tg, 2.0, Dt, 1);
	const double Zh = FMath::Max(YerZ(Hd.X, Hd.Y), YerZ(P.X, P.Y)) + N().Hund;
	V = FVector(FMath::Cos(FMath::DegreesToRadians(Yaw)) * Vs, FMath::Sin(FMath::DegreesToRadians(Yaw)) * Vs, FMath::Clamp((Zh - P.Z) * .1, -3.0, 4.0));
	P += V * Dt;
}
void AHava::Vur_(const FVector &Q) {
	if (Bomba <= 0) return;
	Bomba--;
	if (UZerbeSistemi *Zs = UZerbeSistemi::Al(this)) Zs->Elan(TEXT("PUA bombası"), Teref, Q / METR, 35, FMath::Clamp((P.Z - Q.Z / METR) / 95 + 1.5, 4.0, 16.0), 1);
	AActor *En = nullptr;
	double M = 60 * METR;
	for (ATexnika *T : ATexnika::Hami(GetWorld()))
		if (T->Teref != Teref && T->Sagdir())
			if (const double D = FVector::Dist2D(T->GetActorLocation(), Q); D < M) M = D, En = T;
	const FVector A0 = Govde->GetSocketLocation(TEXT("n_bomba")) - FVector(0, 0, 30);
	ARaket::At(GetWorld(), ARaket::MAM, Teref, A0, V.GetSafeNormal(), bPilot ? nullptr : En, Q, bPilot && ATaktikiOyun::Al(this) ? ATaktikiOyun::Al(this)->Oyuncu() : nullptr, this, V);
}

// ---------- zədə ----------
bool AHava::Tele() {
	if (AEffekt *F = AEffekt::Al(this))
		for (int32 I = 0; I < 10; I++) {
			const FVector Y = -GetActorForwardVector() * 14 + GetActorRightVector() * ((I % 2 ? 1 : -1) * Ixtiyari(6, 16)) + FVector(0, 0, Ixtiyari(-10, 2));
			F->IstiTele(P + Y * .12, V * .7 + Y);
		}
	Ses::Cal(this, TEXT("fit"), P * METR, 8, 40, .6);
	TeleT = 5;
	return FMath::FRand() < (Heli() ? .62 : .72);
}
void AHava::GulleDeydi(const FGulle &B, double Dr) {
	if (B.bQelpe || Dr * 1000 < N().Zireh) return;
	if (B.bMermi) MermiV = GetWorld()->GetTimeSeconds();
	Vur(B.bMermi ? (bPilot ? .13 : .35) : .016, B.P, B.Sahib.Get()); // oyunçunun gəmisi on iki avtomat top mərmisinə dözür
}
void AHava::Partladi(double Kpa, const FVector &Q, ACanli *Kim) {
	if (bPilot && GetWorld()->GetTimeSeconds() - MermiV < .03) return; // dəyən 30 mm mərminin partlayışı artıq hesablanıb
	if (Kpa > 60) Vur(FMath::Min(Kpa / 260, 1.5), Q, Kim);
}
void AHava::Vur(double Ag, const FVector &Q, ACanli *) {
	if (bDagildi) return;
	const double Ev = Can;
	Can -= bPilot ? FMath::Min(Ag * .4, .4) : Ag; // oyunçunun gəmisi iki raketdən sonra da uça bilir
	if (bPilot && Ag > .05) UE_LOG(LogTaktiki, Display, TEXT("PİLOT zərbə aldı: qalır %.2f"), Can);
	if (Ev > .5 && Can <= .5 && Teref == 0 && !bPilot) ATaktikiOyun::Mesaj(this, TEXT("Vurulmuşam, tüstüləyirəm!"), TEXT("Pilot"));
	if (Can > 0) return;
	bDagildi = true;
	DusT = 0;
	ATaktikiOyun::Mesaj(this, FString::Printf(TEXT("%s %s vuruldu"), Teref == 0 ? TEXT("Bizim") : TEXT("Düşmənin"), *Ad));
	UE_LOG(LogTaktiki, Display, TEXT("HAVA vuruldu: %s tərəf %d, hündürlük %.0f m"), *Ad, Teref, YerdenHund());
	if (AEffekt *F = AEffekt::Al(this)) F->Partlayis(P, 2);
	Ses::Partlayis(this, P * METR, 4);
	if (bYerde) DusT = 99;
}
void AHava::Dus(double Dt) {
	if (DusT < 0) return; // yerdə yanır
	DusT += Dt;
	V.Z -= (Heli() ? 4.6 : 8.5) * Dt;
	V.X *= 1 - .15 * Dt, V.Y *= 1 - .15 * Dt;
	P += V * Dt;
	Yaw += (Heli() ? FMath::Min(DusT * 90, 260.0) : 15) * Dt;
	Kren = FMath::FInterpTo(Kren, Heli() ? 18 : 160, Dt, .5);
	Tg = FMath::FInterpTo(Tg, Heli() ? -12 : -40, Dt, .8);
	if (AEffekt *F = AEffekt::Al(this); F && (KobT -= Dt) <= 0) KobT = .07, F->Tustu(P, 2.6, 5, .55, FVector(0, 0, 1)), F->Tustu(P - V * .03, 1.4, 1.1, .7);
	const double Yz = YerZ(P.X, P.Y);
	if (P.Z > Yz + .5) return;
	P.Z = Yz;
	DusT = -1;
	V = FVector::ZeroVector;
	Ses1->Stop();
	for (UStaticMeshComponent *C : { Govde.Get(), Perv.Get(), Quyruq.Get(), Sassi.Get() }) C->SetCustomPrimitiveDataFloat(0, 1);
	AOyuncu *O = Oy;
	if (O) {
		Oy = nullptr;
		O->Dus((FVector(P.X, P.Y, Yz) + FRotator(0, Yaw, 0).RotateVector(FVector(0, -4.5, 0))) * METR, Yaw);
		O->Dalga(900, P, nullptr);
	}
	for (AEsger *E : Icinde)
		if (E) E->Cole(P * METR + FVector(FMath::FRandRange(-500.f, 500.f), FMath::FRandRange(-500.f, 500.f), 0), 0), E->Dalga(900, P, nullptr);
	Icinde.Reset();
	Partlayis::Partlat(GetWorld(), P + FVector(0, 0, 1), 14, 3, 500, nullptr);
	if (AEffekt *F = AEffekt::Al(this)) F->Yandir(P + FVector(0, 0, .8), 2.2, 300);
	SetActorLocationAndRotation(P * METR, FRotator(-4, Yaw, FMath::Clamp(Kren, -25.0, 25.0)));
}

// ---------- kadr ----------
void AHava::Kamera(double Dt) {
	AOyuncu *O = Oy;
	if (!O) return;
	const FRotator R(BaxPit, BaxYaw, 0);
	const FVector Mk = P * METR + FVector(0, 0, 220);
	FVector Q = Mk - R.Vector() * 1900;
	Q.Z = FMath::Max(Q.Z, (YerZ(Q.X / METR, Q.Y / METR) + .8) * METR);
	Kam->SetWorldLocationAndRotation(Q, R);
	Kam->SetFieldOfView(float(O->BazaFov));
	O->SetActorLocation(P * METR + FVector(0, 0, 150), false, nullptr, ETeleportType::TeleportPhysics);
	if (O->DuymeIndi(EKeys::F)) OyuncuCix();
}
void AHava::Gorunus(double Dt) {
	SetActorLocationAndRotation(P * METR, FRotator(Tg, Yaw, Kren));
	const FVector Gz = Ses::Dinleyici(GetWorld());
	const double M = FVector::Dist(Gz, P * METR) / METR;
	if (!bDagildi || DusT >= 0) {
		PerA = FMath::Fmod(PerA + Dt * (Nov == EHava::PUA ? 2300 : 1160), 360.0);
		if (Heli()) {
			Perv->SetRelativeRotation(FRotator(0, PerA, 0));
			Quyruq->SetRelativeRotation(FRotator(-FMath::Fmod(PerA * 5, 360.0), 0, 0));
		} else if (Nov == EHava::PUA) {
			Perv->SetRelativeRotation(FRotator(0, 0, PerA));
		}
	}
	const double Uz = Nov == EHava::SU25 ? 130 : Nov == EHava::PUA ? 45 : 60, Mx = Nov == EHava::SU25 ? 6000 : Nov == EHava::PUA ? 1500 : 3500;
	const double G = M < Mx && DusT >= 0 ? FMath::Min(1.0, Uz / FMath::Max(M, 1.0)) * (1 - FMath::Square(M / Mx)) * (Oy ? .45 : 1) : 0;
	SesG = Dt > 0 ? FMath::FInterpTo(SesG, G, Dt, 4) : 0;
	if (SesG > .004) {
		if (!Ses1->IsPlaying() && Ses1->Sound) Ses1->Play(FMath::FRand() * 2);
		const double Vr = FVector::DotProduct(V, (Gz - P * METR).GetSafeNormal()); // Dopler
		Ses1->SetVolumeMultiplier(float(SesG * Ses::Ana * (1 - .85 * Ses::Kar)));
		Ses1->SetPitchMultiplier(float(FMath::Clamp(340 / FMath::Max(340 - Vr, 120.0), .6, 1.7)));
	} else if (Ses1->IsPlaying()) {
		Ses1->Stop();
	}
	AEffekt *F = AEffekt::Al(this);
	if (!F || M > 1500) return;
	if (Can < .5 && !bDagildi && (KobT2 -= Dt) <= 0) KobT2 = .09, F->Tustu(P + GetActorUpVector() * 2.6 - GetActorForwardVector() * 2, 1.1 * (1.3 - Can), 3, .4, FVector(0, 0, .5));
	if (Heli() && !bDagildi && YerdenHund() < 16 && (TozT -= Dt) <= 0) { // pərlərin küləyi
		TozT = .05;
		const double B = FMath::FRand() * UE_DOUBLE_TWO_PI, K = 1 - YerdenHund() / 16;
		const FVector Y(FMath::Cos(B), FMath::Sin(B), 0);
		FVector Q = P + Y * Ixtiyari(4, 10);
		Q.Z = YerZ(Q.X, Q.Y) + .3;
		F->Tustu(Q, 1.8 + K * 1.6, 2.1, .16 + .26 * K, Y * (9 * K + 3) + FVector(0, 0, .8));
	}
	if (Nov == EHava::SU25 && !bDagildi && (KobT2 -= Dt) <= 0 && Can >= .5) KobT2 = .05, F->Tustu(P - GetActorForwardVector() * 7, .8, 1.1, .05);
}
void AHava::Tick(float Dtf) {
	const FUzunIs Uz_(TEXT("hava"));
	Super::Tick(Dtf);
	const double Dt = FMath::Min(double(Dtf), .05);
	TeleT -= Dt, KilidT -= Dt, RaketT -= Dt;
	if (Is == HUCUM) ZerbeElan();
	if (bDagildi) Dus(Dt);
	else if (Is == PILOT) PilotUc(Dt);
	else if (Heli()) HeliUc(Dt);
	else if (Nov == EHava::SU25) TeyyareUc(Dt);
	else PuaUc(Dt);
	if (IsActorBeingDestroyed() || (bDagildi && DusT < 0)) return;
	Gorunus(Dt);
	Kamera(Dt);
}

// ---------- idarə olunan raket ----------
ARaket::ARaket() {
	PrimaryActorTick.bCanEverTick = true;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCanEverAffectNavigation(false);
	Isiq = CreateDefaultSubobject<UPointLightComponent>(TEXT("Isiq"));
	Isiq->SetupAttachment(Mesh);
	Isiq->SetRelativeLocation(FVector(-160, 0, 0));
	Isiq->SetIntensityUnits(ELightUnits::Candelas);
	Isiq->SetIntensity(2500);
	Isiq->SetAttenuationRadius(4000);
	Isiq->SetLightColor(FLinearColor(1, .66f, .34f));
	Isiq->SetCastShadows(false);
}
ARaket *ARaket::At(UWorld *W, ENov Nv, int32 T, const FVector &Q, const FVector &Yn, AActor *H, const FVector &Yr, AOyuncu *O, AActor *At_, const FVector &V0) {
	FActorSpawnParameters Sp;
	Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ARaket *R = W->SpawnActor<ARaket>(ARaket::StaticClass(), Q, Yn.Rotation(), Sp);
	if (!R) return nullptr;
	R->Nov = Nv;
	R->Teref = T;
	R->P = Q / METR;
	R->Hd = H;
	R->Yer = Yr / METR;
	R->Oy = O;
	R->Atan = At_;
	const bool bB = Nv == MAM || Nv == BOMBA;
	R->V = bB ? V0 - FVector(0, 0, 2) : Yn * (Nv == ZENIT ? 60 : Nv == GRAD ? 50 : 80) + V0;
	R->Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, bB ? TEXT("/Game/Texnika/bomba_govde.bomba_govde") : TEXT("/Game/Texnika/raket_govde.raket_govde"), nullptr, LOAD_NoWarn | LOAD_Quiet));
	R->SetActorScale3D(FVector(Nv == ZENIT ? 1.0 : Nv == GRAD ? .85 : Nv == TEQR ? .42 : Nv == MAM ? .5 : 1.0));
	R->Isiq->SetVisibility(!bB);
	return R;
}
void ARaket::Partla(const FVector &Q, AActor *Kime, const FVector &Yn) {
	ACanli *K = Oy.Get();
	UWorld *W = GetWorld();
	const ENov Nv = Nov;
	const int32 T = Teref;
	Destroy();
	if (Nv == ZENIT) {
		if (AHava *H = Cast<AHava>(Kime)) H->Vur(Ixtiyari(.55, 1.2), Q, K);
		if (AEffekt *F = AEffekt::Al(W)) F->Partlayis(Q, 6);
		Ses::Partlayis(W, Q * METR, 8);
		return;
	}
	if (ATexnika *X = Cast<ATexnika>(Kime)) X->Vur(Nv == BOMBA ? 400 : Nv == MAM ? 700 : 620, Q, Nv == MAM ? FVector(0, 0, -1) : Yn, K, T);
	if (AHava *H = Cast<AHava>(Kime)) H->Vur(1.5, Q, K);
	if (Nv == BOMBA) Partlayis::Partlat(W, Q, 99, 90, 0, K);
	else if (Nv == MAM) Partlayis::Partlat(W, Q, 3.4, 7, 1400, K);
	else Partlayis::Partlat(W, Q, 3.0, 1.5, 500, K);
}
void ARaket::Tick(float Dtf) {
	Super::Tick(Dtf);
	AEffekt *F = AEffekt::Al(this);
	const ADunya *Dn = ADunya::Al(this);
	const int32 Sy = FMath::Clamp(FMath::CeilToInt(Dtf * 90), 1, 8);
	const double Dt = double(Dtf) / Sy;
	const bool bB = Nov == MAM || Nov == BOMBA;
	if (Nov == GRAD) { // mühərrik bir saniyə yarım işləyir, sonra raket gözdən itir
		if (Yas <= 0) EnYaxin = 1; // növbəti tüstü topasının yeri (m)
		Yas += Dtf;
		if (Yas > 7) {
			Destroy();
			return;
		}
		if (Yas < 1.7) V += V.GetSafeNormal() * 300 * double(Dtf);
		V.Z -= 9.8 * Dtf;
		const double S = V.Size() * Dtf;
		auto Ara = [](double M) { return M < 50 ? 2.5 : M < 220 ? 8.0 : 26.0; }; // uzaqlaşdıqca izin topaları seyrək və iri olur
		for (; F && Yas < 1.9 && EnYaxin < IzM + S; EnYaxin += Ara(EnYaxin)) F->Tustu(P + V.GetSafeNormal() * (EnYaxin - IzM), EnYaxin < 50 ? 2.2 : EnYaxin < 220 ? 5.5 : 11, EnYaxin < 50 ? 2.6 : 3.4, .5);
		IzM += S;
		P += V * double(Dtf);
		Isiq->SetVisibility(Yas < 1.7);
		SetActorLocationAndRotation(P * METR, V.Rotation());
		return;
	}
	for (int32 I = 0; I < Sy; I++) {
		Yas += Dt;
		AHava *H = Cast<AHava>(Hd.Get());
		ATexnika *Tx = Cast<ATexnika>(Hd.Get());
		FVector Ht = Yer;
		if (H) Ht = H->GetActorLocation() / METR + FVector(0, 0, 1);
		else if (Tx) Ht = Tx->Merkez() / METR;
		else if (const AActor *X = Hd.Get()) Ht = X->GetActorLocation() / METR;
		if (const AOyuncu *O = Oy.Get()) { // tuşlanan raket: nişangahın baxdığı yerə gedir
			if (const ATexnika *M = Cast<ATexnika>(O->Minik); M && M->bNisangah) Yer = M->NisanP / METR;
			else if (const ABolme *B = Cast<ABolme>(O->Minik); B && B->bNisanVar && Nov != BOMBA) Yer = B->NisanP / METR;
			Ht = Yer;
		}
		const double M = FVector::Dist(Ht, P);
		if (Nov == ZENIT) {
			if (H && !bAldandi) H->RaketT = .25, H->RaketM = M;
			if (H && H->bPilot) { // tələni oyunçu özü buraxır
				if (!bYoxlandi && M < 1100 && M > 60 && H->TeleVar()) bYoxlandi = true, bAldandi = FMath::FRand() < .85;
			} else if (H && !bYoxlandi && M < 900) { // tələlər
				bYoxlandi = true;
				if (H->Tele()) bAldandi = true;
			}
			if (bAldandi) Ht = P + V + FVector(0, 0, -V.Size() * .35);
			else if (H) Ht += H->V * (M / FMath::Max(V.Size(), 200.0)) * .9;
			if (H && !bAldandi && M < 9 && M > EnYaxin - .01) return Partla(P, H, V.GetSafeNormal());
			EnYaxin = M;
			if (Yas > 19) return Partla(P, nullptr, V.GetSafeNormal());
		}
		// sürət və dönmə
		if (bB) {
			const Balistika::FAddim R = Balistika::Addim(P, V, (Nov == BOMBA ? 3.4 : 1.6) * Balistika::BC_SI, EEyri::G7, Dt);
			V = R.V;
			if (Nov == MAM) { // süzülərək hədəfə: lazım olan istiqamətə fırlanır
				const double S = FMath::Clamp(V.Size(), 60.0, 260.0);
				V = FMath::VInterpNormalRotationTo(V.GetSafeNormal(), (Ht - P).GetSafeNormal(), Dt, 26) * S;
			}
		} else {
			const double Vm = Nov == ZENIT ? 520 : 290;
			const double S = Yaxin(V.Size(), Vm, (Nov == ZENIT ? 260 : 170) * Dt);
			const FVector Yx = Nov == TEQR && M > 120 ? Ht + FVector(0, 0, FMath::Min(M * .008, 5.0)) : Ht;
			V = FMath::VInterpNormalRotationTo(V.GetSafeNormal(), (Yx - P).GetSafeNormal(), Dt, Nov == ZENIT ? (Yas < .5 ? 6 : 34) : 30) * S;
			if (F && (IzM += S * Dt) > (Nov == ZENIT ? 7 : 4)) IzM = 0, F->Tustu(P - V.GetSafeNormal() * 1.4, Nov == ZENIT ? 1.1 : .5, Nov == ZENIT ? 5 : 2.4, .34);
		}
		const FVector Pn = P + V * Dt;
		FHitResult X;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(Raket), true, this);
		if (Atan.IsValid() && Yas < 2) Q.AddIgnoredActor(Atan.Get());
		if (GetWorld()->LineTraceSingleByChannel(X, P * METR, Pn * METR, KANAL_GULLE, Q)) return Partla(X.ImpactPoint / METR - V.GetSafeNormal() * .15, X.GetActor(), V.GetSafeNormal());
		if (Tx && !Dn) Dn = ADunya::Al(this);
		if (Dn && !Dn->Toqqusur(Pn) && Pn.Z < Dn->Hund(Pn.X, Pn.Y)) return Partla(FVector(Pn.X, Pn.Y, Dn->Hund(Pn.X, Pn.Y) + .2), FVector::Dist(Pn, Ht) < 4 ? Hd.Get() : nullptr, V.GetSafeNormal());
		P = Pn;
		if (Yas > 40 || P.Z < -2600) return Partla(P, nullptr, V.GetSafeNormal());
	}
	SetActorLocationAndRotation(P * METR, V.Rotation());
}
