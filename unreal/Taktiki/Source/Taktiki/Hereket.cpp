// Oyunçunun hərəkəti: yerimə, qaçış, sürüşmə, maneədən aşma, duruşlar və kameranın bədənlə birgə hərəkəti.
// Hərəkəti oyunçunun öz kompüteri hesablayır, server qəbul edir (bax: ACanli qurucusu).
#include "Components/CapsuleComponent.h"
#include "Camera/CameraComponent.h"
#include "Effekt.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Gd.h"
#include "Gulle.h"
#include "Muhit.h"
#include "Oyuncu.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Ses.h"

using namespace gd;

namespace {
FCollisionObjectQueryParams Cisimler() {
	FCollisionObjectQueryParams O(ECC_WorldStatic);
	O.AddObjectTypesToQuery(ECC_WorldDynamic);
	O.AddObjectTypesToQuery(ECC_Vehicle);
	return O;
}
/// 0..1 arasında yumşaq keçid
double Yum(double A, double B, double X) {
	const double K = FMath::Clamp((X - A) / (B - A), 0.0, 1.0);
	return K * K * (3 - 2 * K);
}
} // namespace

double AOyuncu::HundHedef() const {
	if (Her.Hal == EHer::Surus) return Durus == 2 ? .42 : .84;
	if (Her.Hal == EHer::Asma) return 1.12;
	return Durus == 0 ? 1.66 : (Durus == 1 ? 1.10 : .38);
}

/// Kapsulun hündürlüyü duruşa uyğun dəyişir, ayaqlar yerində qalır. Başın üstündə yer yoxdursa, adam qalxmır
void AOyuncu::Kapsul(double Dt) {
	const double Eh = hund, Hd = HundHedef();
	UCapsuleComponent *C = GetCapsuleComponent();
	if (bYerli && Hd > hund + .03 && Her.Hal != EHer::Asma) {
		const float Yh = float(clampf((FMath::Min(Hd, hund + .25) + .1) * 50, 25, 87)), R = C->GetUnscaledCapsuleRadius() - 3;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(Qalxma), false, this);
		if (GetWorld()->OverlapAnyTestByObjectType(Ayaq() + FVector(0, 0, Yh * 2 - R - 1), FQuat::Identity, Cisimler(), FCollisionShape::MakeSphere(R), Q)) {
			if (Durus == 0 && hund > .9) Durus = 1;
			Her.HundV = 0;
			if (HundHedef() > hund + .03) return;
		}
	}
	// böhran sönməli yay: diz bükülür və açılır, xətti "lift" kimi getmir
	const double w = Hd < .6 || hund < .6 ? 7.5 : (Hd < hund ? 15 : 11.5);
	for (int32 I = 0; I < 3; I++) {
		const double h = Dt / 3;
		Her.HundV += ((Hd - hund) * w * w - Her.HundV * 2 * w) * h;
		hund += Her.HundV * h;
	}
	if (FMath::Abs(Hd - hund) < .002 && FMath::Abs(Her.HundV) < .02) hund = Hd, Her.HundV = 0;
	if (Eh == hund) return;
	const float Yh = float(clampf((hund + .1) * 50, 25, 87)), Kh = C->GetUnscaledCapsuleHalfHeight();
	C->SetCapsuleHalfHeight(Yh);
	if (bYerli) AddActorWorldOffset(FVector(0, 0, Yh - Kh)); // başqasının yeri artıq hazır gəlir
}

/// Ayağın altındakı səthin səsi
void AOyuncu::AddimCal(double Db, double Ton) {
	FHitResult Y;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(Addim), true, this);
	Q.bReturnPhysicalMaterial = true;
	GetWorld()->LineTraceSingleByChannel(Y, GetActorLocation(), Ayaq() - FVector(0, 0, 50), KANAL_GULLE, Q);
	const int32 S = Y.PhysMaterial.IsValid() ? int32(Y.PhysMaterial->SurfaceType) - 1 : int32(EMat::Torpaq);
	Ses::Ui(this, S == int32(EMat::Agac) ? TEXT("addimt") : (S == int32(EMat::Torpaq) || S == int32(EMat::Qum) ? TEXT("addim") : TEXT("addimb")), float(Db), float(Ton * randf_range(.92, 1.08)));
}

// ---------- maneədən aşma ----------
/// Qarşıda 0.45-2.1 m hündürlükdə maneə varsa, yolu hesablayıb aşmağa başlayır
bool AOyuncu::AsmaTap() {
	if (Beden.Ayaq < .5 || Beden.Qol < .4 || DolU >= 0 || Yorgun > .97) return false;
	const UWorld *Dn = GetWorld();
	const FVector F = Ayaq(), On = GetActorRotation().RotateVector(FVector(FMath::Max(Her.Get.Y, .35), Her.Get.X * .6, 0)).GetSafeNormal2D();
	const FCollisionObjectQueryParams Cs = Cisimler();
	FCollisionQueryParams Q(SCENE_QUERY_STAT(Asma), false, this);
	const double Uz = 62 + FMath::Clamp(Her.Hiz * 9, 0.0, 50.0);
	// qarşıdakı üz: bir neçə hündürlükdə
	FHitResult D;
	bool bVar = false;
	for (const double Z : { 42., 75., 115., 160., 195. }) {
		FHitResult X;
		if (!Dn->SweepSingleByObjectType(X, F + FVector(0, 0, Z) - On * 10, F + FVector(0, 0, Z) + On * Uz, FQuat::Identity, Cs, FCollisionShape::MakeSphere(9), Q)) continue;
		if (X.bStartPenetrating || FMath::Abs(X.ImpactNormal.Z) > .6 || FVector::DotProduct(-X.ImpactNormal.GetSafeNormal2D(), On) < .45) continue;
		if (!bVar || X.Distance < D.Distance - 4) D = X;
		bVar = true;
	}
	if (!bVar) return false;
	const FVector Ic = -D.ImpactNormal.GetSafeNormal2D(), Uzu(D.ImpactPoint.X, D.ImpactPoint.Y, F.Z);
	// üstü
	FHitResult U;
	const FVector Yx = Uzu + Ic * 20;
	if (!Dn->SweepSingleByObjectType(U, Yx + FVector(0, 0, 240), Yx + FVector(0, 0, 34), FQuat::Identity, Cs, FCollisionShape::MakeSphere(8), Q) || U.bStartPenetrating || U.ImpactNormal.Z < .68) return false;
	const double Hn = (U.ImpactPoint.Z - F.Z) / METR;
	if (Hn < .42 || Hn > 2.1 || (GetCharacterMovement()->IsFalling() && U.ImpactPoint.Z - Her.YerZ > 215)) return false; // sıçrayış hündürlük qazandırmır
	const float R = GetCapsuleComponent()->GetUnscaledCapsuleRadius() - 4;
	auto Bos = [&](const FVector &Yer, float Hh) { return !Dn->OverlapAnyTestByObjectType(Yer + FVector(0, 0, Hh + 4), FQuat::Identity, Cs, FCollisionShape::MakeCapsule(R, Hh), Q); };
	// öz başımızın üstü açıq olmalıdır
	if (!Bos(FVector(F.X, F.Y, U.ImpactPoint.Z - 20), 58)) return false;
	Her.bUst = true;
	FVector Son = FVector(Uzu.X, Uzu.Y, U.ImpactPoint.Z) + Ic * 42;
	// nazik maneə: o biri tərəfə keçmək
	if (Hn < 1.38) {
		for (double M = 40; M <= 150; M += 11) {
			FHitResult Y;
			const FVector P = Uzu + Ic * M;
			const bool b = Dn->SweepSingleByObjectType(Y, P + FVector(0, 0, Hn * METR + 30), P - FVector(0, 0, 190), FQuat::Identity, Cs, FCollisionShape::MakeSphere(8), Q);
			if (b && (Y.bStartPenetrating || Y.ImpactPoint.Z > U.ImpactPoint.Z - 32)) continue;
			if (!b) break; // o tərəf uçurumdur: üstündə dayan
			const FVector Dus = FVector(P.X, P.Y, Y.ImpactPoint.Z) + Ic * 30;
			if (!Bos(Dus, 70)) break;
			Her.bUst = false;
			Son = Dus;
			break;
		}
	}
	if (Her.bUst && !Bos(Son, 52)) return false;
	Her.Hal = EHer::Asma;
	Her.AsU = 0;
	Her.AsH = Hn;
	Her.AsM = Her.bUst ? .46 + .36 * Hn : .36 + .20 * Hn;
	Her.AsM *= FMath::Lerp(1.25, 1.0, FMath::Clamp(Her.Hiz / 4, 0.0, 1.0)) * (1 + .3 * Yorgun) / FMath::Lerp(.7, 1.0, Beden.Gucu());
	Her.A0 = F;
	Her.A1 = Son;
	Her.AsZ = U.ImpactPoint.Z + 3;
	Her.Kn = FVector(Uzu.X, Uzu.Y, U.ImpactPoint.Z + 2) + Ic * 7 - FVector::CrossProduct(FVector::UpVector, Ic) * 17;
	Her.AsV = FMath::Max(Her.Hiz, 2.2);
	Durus = Her.bUst && !Bos(Son, 84) ? 1 : 0;
	Yorgun = FMath::Min(Yorgun + .03 + .05 * Hn, 1.0);
	bSurQ = false;
	UCharacterMovementComponent *H = GetCharacterMovement();
	H->SetMovementMode(MOVE_Flying);
	H->Velocity = FVector::ZeroVector;
	Ses::Ui(this, TEXT("toxunma"), -9, .8f);
	AddimCal(-13, .8);
	AddimSesi(2.5);
	if (GetNetMode() != NM_Standalone && Hn > .9) ServerHereket(uint8(K_SARIMA)); // başqaları əllərin işlədiyini görür
	return true;
}
void AOyuncu::AsmaIsi(double Dt) {
	UCharacterMovementComponent *H = GetCharacterMovement();
	Her.AsU = FMath::Min(Her.AsU + Dt / Her.AsM, 1.0);
	const double u = Her.AsU, Qx = Her.bUst ? .52 : .46;
	// əvvəl əllərlə çəkilib qalxır, sonra ağırlıq irəli keçir
	const double Xy = Yum(Her.AsH > 1.3 ? .34 : .12, 1, u);
	double Z;
	if (u < Qx) Z = FMath::Lerp(Her.A0.Z, Her.AsZ, FMath::Pow(Yum(-.25, 1, u / Qx), .9));
	else Z = FMath::Lerp(Her.AsZ, Her.A1.Z + 2, Her.bUst ? Yum(0, 1, (u - Qx) / (1 - Qx)) : FMath::Square((u - Qx) / (1 - Qx)));
	const FVector P(FMath::Lerp(Her.A0.X, Her.A1.X, Xy), FMath::Lerp(Her.A0.Y, Her.A1.Y, Xy), Z + GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	H->Velocity = FVector::ZeroVector;
	SetActorLocation(P, false, nullptr, ETeleportType::None);
	if (u < 1) return;
	Her.Hal = EHer::Yer;
	H->SetMovementMode(MOVE_Falling);
	const FVector Yn = (Her.A1 - Her.A0).GetSafeNormal2D();
	H->Velocity = Yn * (Her.Get.Y > .2 ? FMath::Min(Her.AsV, 4.6) : .8) * METR - FVector(0, 0, 60);
	Her.KamV -= Her.bUst ? .5 : .9;
	AddimCal(-11, .85);
	AddimSesi(3);
}

// ---------- sürüşmə ----------
void AOyuncu::SurusBasla(bool bUzan) {
	UCharacterMovementComponent *H = GetCharacterMovement();
	const FVector Yn = H->Velocity.GetSafeNormal2D();
	Her.Hal = EHer::Surus;
	Her.SurT = 0;
	Durus = bUzan ? 2 : 1;
	H->Velocity = Yn * FMath::Clamp(Her.Hiz * (bUzan ? .95 : 1.12), 5.0, 7.2) * METR + FVector(0, 0, bUzan ? 90 : 0);
	Yorgun = FMath::Min(Yorgun + .07, 1.0);
	Her.KamV -= bUzan ? .8 : .35;
	Ses::Ui(this, TEXT("toxunma"), -8, .65f);
	AddimCal(-8, .7);
	AddimSesi(4);
}
void AOyuncu::SurusIsi(double Dt) {
	UCharacterMovementComponent *H = GetCharacterMovement();
	Her.SurT += Dt;
	// torpaq sürtünməsi və yamac
	if (H->CurrentFloor.IsWalkableFloor()) {
		const FVector N = H->CurrentFloor.HitResult.ImpactNormal;
		H->Velocity += FVector(N.X, N.Y, 0) * 980 * Dt;
	}
	if ((Her.SurSes -= Dt) <= 0) {
		Her.SurSes = .11;
		if (AEffekt *E = AEffekt::Al(this); E && H->IsMovingOnGround()) E->Toz(Ayaq() / METR, FVector::UpVector, EMat::Torpaq, .35);
		AddimCal(-22, .6);
	}
	if (Her.Hiz > 2.1 && Her.SurT < 1.35) return;
	Her.Hal = EHer::Yer;
}

// ---------- yerə enmə ----------
void AOyuncu::Landed(const FHitResult &Hit) {
	Super::Landed(Hit);
	if (!bYerli) return;
	const double V = FMath::Max(0.0, -GetCharacterMovement()->Velocity.Z / METR);
	Her.YerT = t;
	Her.KamV -= FMath::Clamp(V * .30, .1, 2.6); // dizlər yayı udur
	yer_v += V2(0, -FMath::Min(V * .07, .45));
	sars = maxf(sars, FMath::Clamp((V - 4) * .22, 0.0, 1.0));
	AddimCal(FMath::Clamp(-20 + V * 2.4, -20.0, -4.0), .82);
	if (V > 2) Ses::Ui(this, TEXT("toxunma"), float(FMath::Clamp(-20 + V * 2, -20.0, -6.0)), .8f);
	AddimSesi(FMath::Clamp(V, 1.0, 6.0));
	if (V > 4.5) GetCharacterMovement()->Velocity *= .55;
	if (V > 7.6) ServerDus(float(V)); // 3 m-dən hündür
}
/// Hündürdən düşmə: 3-5 m baldırı zədələyir, 9 m-dən yuxarı ölümcüldür
void AOyuncu::ServerDus_Implementation(float V) {
	if (!Sagdir() || Beden.bOlmez || V < 7.6f) return;
	if (V > 13.4f) {
		Beden.Oldur(TEXT("hündürdən düşmə"));
		return;
	}
	const double K = (V - 7.6) / 5.8;
	Beden.Agri = FMath::Min(Beden.Agri + .25 + .6 * K, 1.5);
	Beden.Ayaq = FMath::Min(Beden.Ayaq, FMath::Lerp(.85, FBeden::AYAQ_MIN, K));
	if (K > .25) Beden.Yaralar.Add({ EHisse::Baldir, { TEXT("baldır sümüyü") }, .04 + .12 * K, false });
	BedenYay(1);
}

// ---------- hər kadr ----------
void AOyuncu::HereketIsi(double Dt) {
	UCharacterMovementComponent *H = GetCharacterMovement();
	Her.Get = Beden.bHussuz ? FVector2D::ZeroVector : Sn.bVar ? Sn.Get : FVector2D(double(Basili(EKeys::D)) - Basili(EKeys::A), double(Basili(EKeys::W)) - Basili(EKeys::S));
	if (Her.Get.Size() > 1) Her.Get.Normalize();
	const Vector2 g = V2(Her.Get.X, Her.Get.Y);
	Her.Hiz = H->Velocity.Size2D() / METR;
	const bool bYerde = H->IsMovingOnGround(), bSu = [&] { const AMuhit *M = AMuhit::Al(GetWorld()); return M && M->Suda(Ayaq()); }();
	if (bYerde) Her.YerT = t, Her.YerZ = Ayaq().Z;
	const bool bSh = Sn.bVar ? Sn.bQac : Basili(EKeys::LeftShift);
	Her.bSakit = !Sn.bVar && Basili(EKeys::LeftAlt);

	// duruş düymələri. Qaçanda C sürüşür, Z atılıb uzanır
	const bool bSuretli = Her.Hal == EHer::Yer && bYerde && Her.bQac && Her.Hiz > 4.6 && Beden.Ayaq > .8 && !bSu;
	if (Indi(EKeys::C)) {
		if (bSuretli) SurusBasla(false);
		else if (Her.Hal == EHer::Surus) Her.SurT = 9;
		else Durus = Durus == 1 ? 0 : 1;
	}
	if (Indi(EKeys::Z)) {
		if (bSuretli) SurusBasla(true);
		else Durus = Durus == 2 ? 0 : 2;
	}
	if (!Sn.bVar) { // Ctrl basılı qaldıqca çömbəlir
		const bool bCt = Basili(EKeys::LeftControl);
		if (bCt && !bCtrl && Durus != 1) bSuretli ? SurusBasla(false) : void(Durus = 1);
		if (!bCt && bCtrl && Durus == 1) Durus = 0;
		bCtrl = bCt;
	}
	if (Sn.bVar && Sn.Durus >= 0) Durus = Sn.Durus;
	// Shift çömbələn və ya uzanan adamı ayağa qaldırır
	if (!Sn.bVar && Indi(EKeys::LeftShift) && g.y > .3 && Durus > 0 && !bNisan && !bCtrl) Durus = 0;

	Her.bQac = bSh && g.y > .35 && Durus == 0 && !bNisan && Yorgun < (Her.bQac ? .97 : .80) && Beden.Ayaq > .5 && Her.Hal == EHer::Yer && hund > 1.35 && !Her.bSakit && SariT <= 0;

	// sürət: silah ağırdırsa yavaş, geriyə və yana yavaş
	const double Yk = FMath::Clamp(1.055 - Silah.kutle * .0145, .86, 1.04), Yn = g.y < 0 ? 1 - .30 * -g.y : 1 - .15 * FMath::Abs(g.x);
	double Mk = Her.bQac ? 6.3 * (1 - .14 * FMath::Max(0.0, Yorgun - .5) * 2) : S3(3.6, 2.0, .85) * Yn * (bNisan ? S3(.56, .62, .6) : 1.0) * (Her.bSakit ? .45 : 1.0);
	Mk *= Yk * Beden.Ayaq * lerpf(.6, 1, Beden.Gucu());
	Mk = FMath::Max(Mk, S3(1.45, 1.0, .5) * (bNisan ? .8 : 1.0)); // yaralı axsayır, amma yerində donub qalmır
	if (SariT > 0) Mk *= .4;
	if (bSu) Mk *= .55;
	if (DolU >= 0) Mk *= .88;

	// ətalət: silah ağır olduqca sürət yığmaq, istiqamət dəyişmək və dayanmaq çox vaxt aparır
	const double Ag = FMath::GetMappedRangeValueClamped(FVector2D(1.0, 9.0), FVector2D(1.0, .62), Silah.kutle);
	const double Surtunme = Her.Hal == EHer::Surus ? .25 : (Her.bQac || Her.Hiz > 4.4 ? 3.6 : 6.5) * Ag;
	H->GroundFriction = float(Surtunme);
	H->BrakingFrictionFactor = Her.Hal == EHer::Surus ? 0.f : .55f;
	H->BrakingDecelerationWalking = Her.Hal == EHer::Surus ? (Durus == 2 ? 760.f : 470.f) : float(660 * Ag);
	H->AirControl = .22f;
	H->JumpZVelocity = 365;
	H->MaxStepHeight = Durus == 2 ? 24.f : 42.f;
	// yerindən tərpənəndə təkan güclüdür, tam qaçışa keçid ağırdır
	H->MaxAcceleration = float(Her.Hal == EHer::Surus ? 250 : (Her.bQac ? (Her.Hiz < 3.4 ? 1400 : 620) : 1500) * Ag * S3(1, .8, .45));
	H->MaxWalkSpeed = float(Her.Hal == EHer::Surus ? 900 : maxf(Mk, .05) * METR);

	switch (Her.Hal) {
	case EHer::Asma: AsmaIsi(Dt); break;
	case EHer::Surus: SurusIsi(Dt); break;
	default:
		if (g.length() > .05) AddMovementInput(GetActorRotation().RotateVector(FVector(g.y, g.x, 0)).GetSafeNormal(), float(FMath::Min(1.0, g.length())));
	}

	// Boşluq: maneə varsa aşır, yoxsa tullanır. Tez basılan və kənardan çıxandan dərhal sonra basılan da sayılır
	if (Indi(EKeys::SpaceBar)) Her.TulT = Her.BosT = t;
	if (Her.Hal != EHer::Asma && t - Her.TulT < .16) {
		if (Her.Hal == EHer::Surus) Her.Hal = EHer::Yer, Durus = 0;
		if ((g.y > -.1 || Her.Hiz < .5) && AsmaTap()) {
			Her.TulT = -9;
		} else if (Durus > 0) {
			Durus = Durus == 2 ? 1 : 0; // çömbələndə Boşluq qaldırır
			Her.TulT = -9;
		} else if (t - Her.YerT < .12 && Yorgun < .92 && Beden.Ayaq > .7 && hund > 1.4) {
			Her.TulT = Her.YerT = -9;
			H->SetMovementMode(MOVE_Falling);
			H->Velocity.Z = H->JumpZVelocity;
			Yorgun += .05;
			Her.KamV += .25;
			yer_v += V2(0, .10);
			AddimCal(-15, 1.05);
			AddimSesi(2.5);
		}
	} else if (Her.Hal == EHer::Yer && H->IsFalling() && (Basili(EKeys::SpaceBar) || t - Her.BosT < .45) && g.y > .5 && H->Velocity.Z < 270 && t - Her.AsTap > .05) { // havada kənardan tutmaq: divara çatmamış basılanda da aşır
		Her.AsTap = t;
		AsmaTap();
	}
	Yorgun = clampf(Yorgun + (Her.bQac && Her.Hiz > 2 ? Dt * .042 * (Silah.kutle > 5 ? 1.25 : 1.0) : -Dt * (Her.Hiz < .5 ? .075 : .045) * Beden.Nefes), 0, 1);

	// addımlar: faza tam ədədə çatanda ayaq yerə dəyir, kamera da həmin fazadan asılıdır
	const double Adim = Durus == 2 ? .55 : clampf(Govde.addim_m, .34, 1.7); // görünən ayaqlarla eyni addım
	if (Her.Hal == EHer::Yer && bYerde && Her.Hiz > .25) {
		const double Ev = Her.Faza;
		Her.Faza += Her.Hiz * Dt / Adim;
		if (FMath::Floor(Ev) != FMath::Floor(Her.Faza)) {
			AddimCal(Her.bQac ? -10.5 : Her.bSakit ? -33 : (Durus == 0 ? (bNisan ? -25 : -18) : -29), Her.bQac ? .95 : 1);
			if (Her.bQac) Her.KamV -= .16, yer_v += V2(.028 * (int64(Her.Faza) % 2 ? 1 : -1), -.07);
			if (Beden.Ayaq < .7 && int64(Her.Faza) % 2) Her.KamV -= .30, yer_v += V2(.05, -.10); // axsama
			AddimSesi(Her.bQac ? 5.0 : Her.bSakit ? .4 : 2.0);
		}
	}
	Kapsul(Dt);

	// əyilmə: divar varsa o qədər
	double Eg = Sn.bVar || Her.Hal != EHer::Yer || Her.bQac ? 0 : double(Basili(EKeys::E)) - Basili(EKeys::Q);
	if (Eg != 0) {
		const FVector G0 = Ayaq() + FVector(0, 0, hund * METR), Yan = GetActorRightVector() * Eg;
		FHitResult X;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(Eyilme), false, this);
		if (GetWorld()->SweepSingleByObjectType(X, G0, G0 + Yan * 40, FQuat::Identity, Cisimler(), FCollisionShape::MakeSphere(11), Q)) Eg *= FMath::Clamp(X.Distance / 40, 0.0, 1.0);
	}
	egil = FMath::FInterpTo(egil, Eg, Dt, 10);
	if (FMath::Abs(egil - Eg) < .002) egil = Eg;
	KameraIsi(Dt);
}

/// Pilləkən: kapsul bir anda qalxır, göz isə yumşaq. Yerdəyişmə hesablanan kimi, ekrana çıxmazdan əvvəl düzəldilir
void AOyuncu::HereketBitdi(float Dt, FVector EvYer, FVector) {
	if (!bYerli || bReqdoll || Her.Hal != EHer::Yer || !GetCharacterMovement()->IsMovingOnGround()) return;
	const double D = (GetActorLocation().Z - EvYer.Z) / METR, Gz = Her.Hiz * Dt * .9 + .003;
	if (FMath::Abs(D) < Gz || FMath::Abs(D) > .6) return;
	const double Ev = Her.Pille;
	Her.Pille = FMath::Clamp(Her.Pille - D, -.5, .5);
	Kam->AddRelativeLocation(FVector(0, 0, (Her.Pille - Ev) * METR));
}

/// Kameranın bədən hərəkətindən gələn hissəsi: yaylar, pilləkən yumşaltması, yana əyilmə
void AOyuncu::KameraIsi(double Dt) {
	const UCharacterMovementComponent *H = GetCharacterMovement();
	// dizlərin yayı
	for (int32 I = 0; I < 3; I++) {
		const double h = Dt / 3;
		Her.KamV += (-Her.KamY * 190 - Her.KamV * 19) * h;
		Her.KamY = FMath::Clamp(Her.KamY + Her.KamV * h, -.34, .12);
		Her.PilleV += (-Her.Pille * 200 - Her.PilleV * 26) * h;
		Her.Pille += Her.PilleV * h;
	}
	const FVector Yv = GetActorRotation().UnrotateVector(H->Velocity) / METR;
	// gövdənin ətaləti: tərpənəndə baş geri qalır, dayananda irəli gedir
	const FVector2D Iv = H->IsMovingOnGround() && Her.Hal == EHer::Yer ? FVector2D((Yv - Her.YvEv) / FMath::Max(Dt, .004)).GetClampedToMaxSize(18) : FVector2D::ZeroVector;
	Her.YvEv = Yv;
	for (int32 I = 0; I < 3; I++) {
		const double h = Dt / 3;
		Her.IvV += (Iv * -.34 - Her.IvM * 130 - Her.IvV * 17) * h;
		Her.IvM += Her.IvV * h;
	}
	// silahın sabitliyi: hərəkətdən və dönmədən sonra əl bir az vaxta sakitləşir, ağır silahda daha gec
	const double Dn = FMath::Abs(FMath::FindDeltaAngleDegrees(Her.YawEv, GetActorRotation().Yaw)) / FMath::Max(Dt, .004) / 260, Cl = FMath::Min(Her.Hiz / 3.6 + FMath::Min(Dn, .8), 1.4);
	Her.YawEv = GetActorRotation().Yaw;
	Her.Cald = FMath::FInterpConstantTo(Her.Cald, Cl, Dt, Cl > Her.Cald ? 5.0 : FMath::Clamp(1.9 - Silah.kutle * .13, .7, 1.8));
	const double Ab = Her.Hal == EHer::Yer && H->IsMovingOnGround() ? FMath::Clamp(Her.Hiz / 3.6, 0.0, 1.75) * (Durus == 2 ? 1.5 : 1.0) : 0;
	Her.Yel = FMath::FInterpTo(Her.Yel, Ab, Dt, 8);
	Her.YanM = FMath::FInterpTo(Her.YanM, FMath::Clamp(-Yv.Y * .0048, -.02, .02), Dt, 7);
	Her.SurM = FMath::FInterpTo(Her.SurM, Her.Hal == EHer::Surus ? 1.0 : 0.0, Dt, 9);
	Her.AsM_ = FMath::FInterpTo(Her.AsM_, Her.Hal == EHer::Asma ? FMath::Sin(UE_DOUBLE_PI * FMath::Min(Her.AsU * 1.05, 1.0)) : 0.0, Dt, 16);
	Her.HavaV = FMath::FInterpTo(Her.HavaV, H->IsFalling() ? FMath::Clamp(H->Velocity.Z / METR, -7.0, 4.0) : 0.0, Dt, 9);
	// silah divara dirənəndə geri çəkilir
	double Dv = 0;
	if (Kam && Her.Hal == EHer::Yer) {
		FHitResult X;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(SilahDivar), false, this);
		const FVector A = Kam->GetComponentLocation();
		const double Uz = Silah.tapanca ? 55 : 82;
		if (GetWorld()->SweepSingleByObjectType(X, A, A + Kam->GetForwardVector() * Uz, FQuat::Identity, Cisimler(), FCollisionShape::MakeSphere(5), Q)) Dv = 1 - X.Distance / Uz;
	}
	Her.Divar = FMath::FInterpTo(Her.Divar, Dv, Dt, 12);
}
