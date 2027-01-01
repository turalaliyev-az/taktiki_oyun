#include "Manken.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Esger.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Misc/App.h"
#include "Oyuncu.h"
#include "Sinaq.h"
#include "TaktikiOyun.h"

void AManken::Qur(const TCHAR *Model, const TCHAR *SilahAd) {
	GetCharacterMovement()->SetComponentTickEnabled(false);
	Teref = 0;
	Silah = Silahlar::S(SilahAd);
	SilahNo = Silahlar::No(Silah.Ad);
	bGorunus = true;
	ModelQur(Model);
	YerAyagi();
	SilahQur(GetCapsuleComponent(), false);
}
void AManken::Ver(const FHal &H, double Vaxt, double Dt) {
	AddActorWorldRotation(FRotator(0, H.DonS * Dt, 0));
	const bool bDur = H.Dayan >= 0 && Vaxt > H.Dayan;
	const FVector Ist = bDur ? FVector::ZeroVector : GetActorRotation().RotateVector(FVector(H.Ireli, H.Yan, 0));
	Sur = FMath::VInterpConstantTo(Sur, Ist, Dt, H.Tes);
	GetCharacterMovement()->Velocity = Sur * METR;
	AddActorWorldOffset(Sur * METR * Dt);
	Durus = H.Durus;
	Govde.durus = gd::move_toward(Govde.durus, Durus, Dt * 2.4);
	Govde.hazir = H.bHazir;
	Beden.Ayaq = H.Ayaq;
	if (H.Zerbe >= 0 && Vaxt >= H.Zerbe && Vaxt - Dt < H.Zerbe) Govde.vurulma(gd::GdY(-GetActorForwardVector()), .9, 2);
	if (H.Olum >= 0 && Vaxt >= H.Olum && !bReqdoll) {
		GetCharacterMovement()->Velocity = Sur * METR;
		Beden.bOlu = true;
		Yixil(-GetActorForwardVector() * 4, 2, Merkez() / METR);
	}
	if (bReqdoll) return;
	GetCharacterMovement()->MovementMode = H.bHavada ? MOVE_Falling : MOVE_Walking;
	Poza(Sur.Size2D(), 0, H.bNisan, GetActorRotation().Yaw, Dt);
}
void AManken::Olc(double Dt) {
	const double Yer = Ayaq().Z;
	for (int32 K = 0; K < 2; K++) {
		const FVector P = GetMesh()->GetBoneLocation(GetMesh()->GetBoneName(Govde.s.ix[gd::yanda(gd::S_BARMAQ, K)]));
		if (Ol.bVar) {
			Ol.Z[K].Add(P.Z - Yer);
			Ol.S[K].Add(FVector::Dist2D(P, Ol.Ev[K]) / Dt);
		}
		Ol.Ev[K] = P;
	}
	Ol.Canaq.Add(GetMesh()->GetBoneLocation(GetMesh()->GetBoneName(0)).Z - Yer);
	Ol.bVar = true;
}
FString AManken::Netice() const {
	TArray<double> S;
	double Az = 1e9, Cx = -1e9, Ca = 1e9;
	for (int32 K = 0; K < 2; K++) {
		TArray<double> Z = Ol.Z[K];
		if (!Z.Num()) return TEXT("-");
		Z.Sort();
		const double Z0 = Z[Z.Num() / 20];
		Az = FMath::Min(Az, Z[0]);
		for (int32 I = 0; I < Ol.Z[K].Num(); I++)
			if (Ol.Z[K][I] < Z0 + 1.2) S.Add(Ol.S[K][I]);
	}
	for (double C : Ol.Canaq) Cx = FMath::Max(Cx, C), Ca = FMath::Min(Ca, C);
	S.Sort();
	double Or = 0;
	for (double X : S) Or += X;
	return FString::Printf(TEXT("ayaq sürüşməsi orta %5.1f sm/s, 90%% %5.1f; yerdə %2.0f%%; çanaq %.0f-%.0f sm, ən alçaq barmaq %.1f"), Or / S.Num(), S[int32(S.Num() * .9)], 100.0 * S.Num() / (Ol.Z[0].Num() * 2), Ca, Cx, Az);
}

/// Hər hərəkətin yandan seriya şəkli və ayaq sürüşməsi. -Yer=yan|on|arxa: kameranın tərəfi, -Hal=<ad+ad>: yalnız bunlar, -Model=m03, -SilahAd=AK-74M
void ASinaq::Yerisler(float) {
	using FH = AManken::FHal;
	static const TArray<FH> L = {
		{ .Ad = TEXT("dur") },
		{ .Ad = TEXT("dur_nisan"), .bNisan = true },
		{ .Ad = TEXT("yeri"), .Ireli = 1.4 },
		{ .Ad = TEXT("yeri_hazir"), .Ireli = 1.9, .bHazir = true },
		{ .Ad = TEXT("qac_nisan"), .Ireli = 3.2, .bNisan = true, .Addim = .09 },
		{ .Ad = TEXT("qac_hazir"), .Ireli = 4.5, .bHazir = true, .Addim = .08 },
		{ .Ad = TEXT("qac_tez"), .Ireli = 6.2, .Addim = .07 },
		{ .Ad = TEXT("yan_sag"), .Yan = 1.8, .bNisan = true },
		{ .Ad = TEXT("yan_sol"), .Yan = -3.2, .bHazir = true, .Addim = .09 },
		{ .Ad = TEXT("geri"), .Ireli = -1.8, .bNisan = true },
		{ .Ad = TEXT("geri_cep"), .Ireli = -1.9, .Yan = -1.9, .bNisan = true, .Addim = .1 },
		{ .Ad = TEXT("ireli_cep"), .Ireli = 2.3, .Yan = 2.3, .bHazir = true, .Addim = .09 },
		{ .Ad = TEXT("comel"), .Ireli = 1.6, .bNisan = true, .Durus = 1 },
		{ .Ad = TEXT("comel_yan"), .Yan = 1.4, .bNisan = true, .Durus = 1 },
		{ .Ad = TEXT("basla"), .Ireli = 4, .bHazir = true, .Addim = .11 },
		{ .Ad = TEXT("dayan"), .Ireli = 4, .bHazir = true, .Dayan = 1.9, .Addim = .11 },
		{ .Ad = TEXT("don"), .bHazir = true, .DonS = 130, .Addim = .14 },
		{ .Ad = TEXT("don_qac"), .Ireli = 4, .bHazir = true, .DonS = 90, .Addim = .1 },
		{ .Ad = TEXT("axsa"), .Ireli = 1.4, .bHazir = true, .Ayaq = .45 },
		{ .Ad = TEXT("zerbe"), .bNisan = true, .Addim = .07, .Zerbe = 1.72 },
		{ .Ad = TEXT("havada"), .Ireli = 3, .bHazir = true, .bHavada = true },
		{ .Ad = TEXT("olum"), .bNisan = true, .Addim = .16, .Olum = 1.75 },
		{ .Ad = TEXT("olum_qac"), .Ireli = 4.5, .bHazir = true, .Addim = .16, .Olum = 1.75 },
		{ .Ad = TEXT("surun"), .Ireli = .8, .bNisan = true, .Durus = 2, .Addim = .2 },
	};
	static AManken *M = nullptr;
	static ACameraActor *K = nullptr;
	static double T0 = 0, SekT = 0; // öz saatı: hərəkət kadr-kadr 1/60 s gedir
	static int32 Sk = 0;
	static FVector Yer;
	static FString Tr = TEXT("yan"), Hal;
	auto Kec = [&] { // -Hal=yan_sag+don: yalnız bunlar
		while (!Hal.IsEmpty() && No < L.Num() && !(TEXT("+") + Hal + TEXT("+")).Contains(FString(TEXT("+")) + L[No].Ad + TEXT("+"))) No++;
	};
	auto Yarat = [&] {
		if (M) M->Destroy();
		FString Md = TEXT("m01"), Sl = TEXT("HK416");
		FParse::Value(FCommandLine::Get(), TEXT("Model="), Md);
		FParse::Value(FCommandLine::Get(), TEXT("SilahAd="), Sl);
		M = GetWorld()->SpawnActor<AManken>(AManken::StaticClass(), Yer + FVector(0, 0, 87), FRotator::ZeroRotator);
		M->Qur(*Md, *Sl);
		T0 = 0, SekT = -1, Sk = 0;
	};
	if (!K) {
		FApp::SetUseFixedTimeStep(true); // şəkil çəkmək vaxtı oyunun sürətini dəyişməsin
		FApp::SetFixedDeltaTime(1 / 60.0);
		FParse::Value(FCommandLine::Get(), TEXT("Yer="), Tr);
		FParse::Value(FCommandLine::Get(), TEXT("Hal="), Hal);
		Yer = G->Oyuncu()->GetActorLocation() + FVector(0, 0, 5000);
		auto *Q = GetWorld()->SpawnActor<AStaticMeshActor>(Yer - FVector(0, 0, 50), FRotator::ZeroRotator);
		Q->SetMobility(EComponentMobility::Movable);
		Q->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		Q->GetStaticMeshComponent()->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Material/beton.beton")));
		Q->GetStaticMeshComponent()->SetCollisionObjectType(ECC_WorldStatic); // yıxılan bədən üstündə qalsın
		Q->SetActorScale3D(FVector(120, 120, 1));
		K = GetWorld()->SpawnActor<ACameraActor>();
		K->GetCameraComponent()->bConstrainAspectRatio = false;
		K->GetCameraComponent()->SetFieldOfView(30);
		APlayerController *Pc = GetWorld()->GetFirstPlayerController();
		Pc->SetViewTarget(K);
		if (Pc->GetHUD()) Pc->GetHUD()->bShowHUD = false;
		No = 0;
		Kec();
		if (No >= L.Num()) return Bitir();
		Yarat();
	}
	const FH &H = L[No];
	const double Dt = 1 / 60.0, V = T0;
	T0 += Dt;
	M->Ver(H, V, Dt);
	const bool bIlk = FCString::Strcmp(H.Ad, TEXT("basla")) == 0;
	const double Bas = bIlk ? .05 : 1.7;
	if (V > Bas) M->Olc(Dt);
	const double Yw = Tr == TEXT("on") ? 0 : Tr == TEXT("arxa") ? 180 : 90;
	static double KamYaw = 0;
	KamYaw = Yw + (H.DonS ? 0 : M->GetActorRotation().Yaw);
	const FVector P = M->Cn() + FRotator(0, KamYaw + (Yw == 90 ? 15 : 0), 0).RotateVector(FVector(700, 0, 110));
	K->SetActorLocationAndRotation(P, (M->Cn() + FVector(0, 0, 88) - P).Rotation());
	if (V > Bas && Sk < 8 && V >= SekT) {
		SekT = (Sk ? SekT : V) + H.Addim;
		Sekil(FString::Printf(TEXT("yeris/%s_%02d_%s_%d"), *Tr, No, H.Ad, Sk++));
	}
	if (V < FMath::Max(Bas + H.Addim * 9, 3.6)) return;
	UE_LOG(LogTaktiki, Display, TEXT("YERİŞ %-11s %s"), H.Ad, *M->Netice());
	No++;
	Kec();
	if (No >= L.Num()) return Bitir();
	Yarat();
}

/// Öz gözündən: hər hal üçün 8 şəkil. Şəkillər Saved/Sinaq/ozum/<nömrə>_<ad>_<kadr>.png
void ASinaq::Ozum(float) {
	struct FHal { const TCHAR *Ad; double Bax; FVector2D Get; bool bQac; bool bNisan; int32 Durus; double Gozle, Addim, Don; };
	static const TArray<FHal> L = {
		{ TEXT("asagi_dik"), -1.45, { 0, 0 }, false, false, 0, 1.2, .05, 0 },
		{ TEXT("asagi_dur"), -1.15, { 0, 0 }, false, false, 0, 1.2, .05, 0 },
		{ TEXT("asagi_yeri"), -1.0, { 0, 1 }, false, false, 0, 1.0, .08, 0 },
		{ TEXT("asagi_yan"), -1.0, { 1, 0 }, false, false, 0, 1.0, .08, 0 },
		{ TEXT("asagi_qac"), -.85, { 0, 1 }, true, false, 0, 1.2, .07, 0 },
		{ TEXT("asagi_comel"), -1.05, { 0, 0 }, false, false, 1, 1.2, .05, 0 },
		{ TEXT("basla"), -.05, { 0, 1 }, false, false, 0, 0, .07, 0 },
		{ TEXT("qac"), -.05, { 0, 1 }, true, false, 0, 1.4, .07, 0 },
		{ TEXT("dayan"), -.05, { 0, 0 }, false, false, 0, 0, .06, 0 },
		{ TEXT("don"), -.05, { 0, 0 }, false, false, 0, .3, .07, 200 },
		{ TEXT("nisan_yeri"), -.05, { 0, 1 }, false, true, 0, 1.2, .08, 0 },
	};
	static double T0 = -1, SekT = 0;
	static int32 Sk = 0;
	static FVector Yer;
	AOyuncu *O = G->Oyuncu();
	if (T0 < 0) {
		Yer = O->GetActorLocation() + FVector(0, 0, 5000);
		auto *Q = GetWorld()->SpawnActor<AStaticMeshActor>(Yer - FVector(0, 0, 50), FRotator::ZeroRotator);
		Q->SetMobility(EComponentMobility::Movable);
		Q->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		Q->GetStaticMeshComponent()->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Material/beton.beton")));
		Q->SetActorScale3D(FVector(200, 200, 1));
		O->SetActorLocation(Yer + FVector(-3000, 0, 90), false, nullptr, ETeleportType::TeleportPhysics);
		O->Beden.bOlmez = true;
		T0 = T, No = 0, Sk = 0;
	}
	const FHal &H = L[No];
	const double V = T - T0;
	O->Sn.bVar = true;
	O->Sn.Get = H.Get, O->Sn.bQac = H.bQac, O->Sn.bNisan = H.bNisan, O->Sn.Durus = H.Durus;
	O->Bax(O->GetActorRotation().Yaw + H.Don * GetWorld()->GetDeltaSeconds(), H.Bax);
	if (V >= H.Gozle && Sk < 8 && V >= SekT) {
		SekT = V + H.Addim;
		Sekil(FString::Printf(TEXT("ozum/%02d_%s_%d"), No, H.Ad, Sk++));
	}
	if (Sk < 8 || V < SekT + .1) return;
	UE_LOG(LogTaktiki, Display, TEXT("ÖZÜM %-12s sürət %.2f m/s, addım %.2f m, faza %.2f"), H.Ad, O->GetVelocity().Size2D() / METR, O->AddimM(), O->Her.Faza);
	T0 = T, Sk = 0, SekT = 0;
	if (++No >= L.Num()) Bitir();
}
