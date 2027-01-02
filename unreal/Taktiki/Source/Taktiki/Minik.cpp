// Texnikaya minmə, helikopterdən düşmə və paraşütlə desant: oyunçu və əsgərlər üçün ümumi
#include "Minik.h"

#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dunya.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Esger.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Hava.h"
#include "Bolme.h"
#include "Oyuncu.h"
#include "Ses.h"
#include "TaktikiOyun.h"
#include "Texnika.h"

AParasut::AParasut() {
	PrimaryActorTick.bCanEverTick = true;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCanEverAffectNavigation(false);
}
AParasut *AParasut::Ac(AActor *Kim) {
	AParasut *P = Kim->GetWorld()->SpawnActor<AParasut>(AParasut::StaticClass(), Kim->GetActorLocation() + FVector(0, 0, 45), FRotator(0, FMath::FRand() * 360, 0));
	if (!P) return nullptr;
	P->Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Texnika/parasut.parasut"), nullptr, LOAD_NoWarn | LOAD_Quiet));
	P->AttachToActor(Kim, FAttachmentTransformRules::KeepWorldTransform);
	P->SetActorScale3D(FVector(.06, .06, .5));
	Ses::Cal(Kim, TEXT("tx_gunbez"), Kim->GetActorLocation(), 4, 8);
	return P;
}
void AParasut::Burax() {
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	YerT = 0;
	SetLifeSpan(45);
}
void AParasut::Tick(float Dt) {
	Super::Tick(Dt);
	T += Dt;
	if (YerT < 0) {
		const double U = FMath::Min(T / 1.1, 1.0), K = U * U * (3 - 2 * U) + .10 * FMath::Sin(U * UE_DOUBLE_PI) * (T < 1.5), R = FMath::Max(.06, K) * (1 + .012 * FMath::Sin(T * 5));
		SetActorScale3D(FVector(R, R, FMath::Lerp(.5, 1.0, U)));
		M0 = FMath::FInterpTo(M0, -Yel.X * 1.6 + 4 * FMath::Sin(T * 1.3), Dt, 1.5), M1 = FMath::FInterpTo(M1, -Yel.Y * 1.6 + 4 * FMath::Cos(T * 1.07), Dt, 1.5);
		SetActorRotation(FQuat(FVector(0, 1, 0), FMath::DegreesToRadians(-M0)) * FQuat(FVector(1, 0, 0), FMath::DegreesToRadians(M1)) * FQuat(FVector::UpVector, 1.1));
		return;
	}
	YerT += Dt; // yerdə: günbəz küləklə yana yıxılıb yastılaşır
	const double U = FMath::Clamp(YerT / 3.5, 0.0, 1.0);
	SetActorScale3D(FVector(FMath::Lerp(1.0, .8, U), FMath::Lerp(1.0, .55, U), FMath::Lerp(1.0, .035, U * (2 - U))));
	AddActorWorldOffset(FVector(Balistika::Kulek.X + 1, Balistika::Kulek.Y + .5, 0) * (1 - U) * Dt * 90);
	if (U >= 1) SetActorTickEnabled(false);
}

// ---------- hamı üçün ----------
void ACanli::IceriGir(AActor *M) {
	MinikA = M;
	bIcerde = true;
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
}
void ACanli::ColeCix(const FVector &Ay, double Yw) {
	MinikA = nullptr;
	bIcerde = false;
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
	SetActorLocationAndRotation(Ay + FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 4), FRotator(0, Yw, 0), false, nullptr, ETeleportType::TeleportPhysics);
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
}
void ACanli::DesantBasla(const FVector &P, const FVector &V) {
	ColeCix(P, V.Rotation().Yaw);
	GetCharacterMovement()->DisableMovement();
	Ds = FDesant();
	Ds.Hal = 1;
	Ds.V = V * .6;
	Ds.P0 = P;
}
/// Havada hərəkət: əvvəl sərbəst düşmə, sonra günbəz. Yerə çatanda 0 olur
void ACanli::DesantIsi(double Dt) {
	if (!Ds.Hal) return;
	Ds.T += Dt;
	const ADunya *D = ADunya::Al(this);
	const FVector Ay = Ayaq() / METR;
	const double Yz = D ? D->Hund(Ay.X, Ay.Y) : 0, H = Ay.Z - Yz;
	if (Ds.Hal == 1) {
		Ds.V.Z = FMath::Max(Ds.V.Z - 9.8 * Dt, -50.0);
		Ds.V.X *= 1 - .25 * Dt, Ds.V.Y *= 1 - .25 * Dt;
		if (Ds.T > 1.7 || H < 90) {
			Ds.Hal = 2;
			Ds.T = 0;
			Ds.Pr = AParasut::Ac(this);
		}
	} else {
		const double Vz = H > 70 ? -8.5 : H > 12 ? -6.2 : -4.6;
		Ds.V.Z = FMath::FInterpTo(Ds.V.Z, Vz, Dt, Ds.T < 1 ? 2.4 : 1.2);
		const FVector Yn = FRotator(0, GetActorRotation().Yaw, 0).RotateVector(FVector(Ds.Idare.Y, Ds.Idare.X, 0));
		const FVector Ih = Yn * 5.5 + FVector(Balistika::Kulek.X, Balistika::Kulek.Y, 0) * .6;
		Ds.V.X = FMath::FInterpTo(Ds.V.X, Ih.X, Dt, .9), Ds.V.Y = FMath::FInterpTo(Ds.V.Y, Ih.Y, Dt, .9);
		if (AParasut *P = Ds.Pr.Get()) P->Yel = Ds.V;
	}
	FHitResult Hr;
	SetActorLocation(GetActorLocation() + Ds.V * Dt * METR, true, &Hr);
	if (Hr.bBlockingHit && Hr.ImpactNormal.Z < .5) SetActorLocation(GetActorLocation() + FVector::VectorPlaneProject(Ds.V, Hr.ImpactNormal) * Dt * METR, true);
	const bool bYer = (Hr.bBlockingHit && Hr.ImpactNormal.Z >= .5) || H < .05;
	if (!bYer) return;
	if (H < 0) SetActorLocation(GetActorLocation() + FVector(0, 0, -H + .03) * METR, false, nullptr, ETeleportType::TeleportPhysics);
	if (AParasut *P = Ds.Pr.Get()) P->Burax();
	Ds.Hal = 0;
	Ds.YerT = GetWorld()->GetTimeSeconds();
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	GetCharacterMovement()->Velocity = FVector(Ds.V.X, Ds.V.Y, 0) * 40;
	Ses::Cal(this, TEXT("torpaq"), Ayaq(), 2, 5, .6);
	YereEndi();
}

double ACanli::YerdenHund() const {
	const FVector P = Ayaq() / METR;
	const ADunya *D = ADunya::Al(this);
	return D ? FMath::Max(P.Z - D->Hund(P.X, P.Y), 0.0) : 0;
}

// ---------- əsgər ----------
void AEsger::Icerde(AActor *M) { IceriGir(M); }
void AEsger::Cole(const FVector &P, double Yw) {
	ColeCix(P, Yw);
	Baxis = EvYaw = Yw;
	Ev = P;
	YolHedef = FVector(1e9);
	TixYer = P;
	if (bDeste) Hl = IZLE, SonHal = NOVBE;
}
void AEsger::Parasut(const FVector &P, const FVector &V) { DesantBasla(P, V); }
void AEsger::YereEndi() {
	Ev = Ayaq();
	YolHedef = FVector(1e9);
	TixYer = Ev;
	if (bDeste) Hl = IZLE, SonHal = NOVBE;
	else if (bHucum) HucumaKec(HucumYer);
}

// ---------- oyunçu ----------
void AOyuncu::Min(AActor *M) {
	if (!M) return;
	DronaKec(false);
	bXerite = false;
	IceriGir(M);
	Minik = M;
	if (auto *Pc = Cast<APlayerController>(GetController())) {
		Pc->SetViewTarget(M);
		if (Pc->PlayerCameraManager) Pc->PlayerCameraManager->SetGameCameraCutThisFrame();
	}
	GorunusYenile();
}
void AOyuncu::Dus(const FVector &P, double Yw) {
	Minik = nullptr;
	Durus = 0;
	ColeCix(P, Yw);
	meyl = 0;
	if (auto *Pc = Cast<APlayerController>(GetController())) {
		Pc->SetViewTarget(this);
		if (Pc->PlayerCameraManager) Pc->PlayerCameraManager->SetGameCameraCutThisFrame();
	}
	GorunusYenile();
}
void AOyuncu::ParasutleAtil(const FVector &P, const FVector &V, double Yw) {
	Dus(P, Yw);
	DesantBasla(P, V);
	meyl = -.5;
	KulekT = 0;
	Ses::Ui(this, TEXT("tx_kulek"), 0);
	ATaktikiOyun::MesajY(this, TEXT("W A S D: paraşütü idarə et"), TEXT("Desant"));
}
void AOyuncu::YereEndi() { Her.HundV -= 1.6; }
/// İçəridə: siçan texnikanın kamerasını döndərir. Qaytarır: bu kadrda bədən idarə olunmur
bool AOyuncu::MinikIsi(double Dt) {
	if (!Minik) return false;
	if (!IsValid(Minik)) {
		const FVector P = GetActorLocation();
		Dus(P, GetActorRotation().Yaw);
		return true;
	}
	const auto *Pc = Cast<APlayerController>(GetController());
	if (Pc && !Sn.bVar && bIdare) {
		float X = 0, Y = 0;
		Pc->GetInputMouseDelta(X, Y);
		const double h = .0021 * 14 * Hessas;
		if (bXerite) XrK = FVector2D(FMath::Clamp(XrK.X + X * .016, 0.0, 1.0), FMath::Clamp(XrK.Y - Y * .016, 0.0, 1.0));
		else if (ATexnika *T = Cast<ATexnika>(Minik)) T->Dondur(X * h, Y * h);
		else if (AHava *H = Cast<AHava>(Minik)) H->Dondur(X * h, Y * h);
		else if (ABolme *B = Cast<ABolme>(Minik)) B->Dondur(X * h, Y * h);
	}
	if (Cast<ABolme>(Minik)) { // başqa bölmədə: rəqəmlər və N həmin bölmənin özünündür
		XeriteIsi();
		if (Bas(EKeys::J, true)) IstilikQoy(!Istilik());
		return true;
	}
	TopcuT = FMath::Max(TopcuT - Dt, 0.0);
	XeriteIsi();
	DestekIsi();
	if (Bas(EKeys::N, true)) TopcuDuyme();
	if (Bas(EKeys::J, true)) IstilikQoy(!Istilik());
	if (Cast<ATexnika>(Minik)) SetActorLocation(Minik->GetActorLocation() + FVector(0, 0, 130), false, nullptr, ETeleportType::TeleportPhysics);
	return true;
}
