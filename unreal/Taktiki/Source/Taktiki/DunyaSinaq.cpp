// Açıq dünyanın sınağı: -Sinaq=dunya -Yerler=ad:dx:dz:hündürlük:yaw:pitch;... (yaw: 0 şimal, 90 şərq)
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Dunya.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Muhit.h"
#include "Sinaq.h"
#include "TaktikiOyun.h"

void ASinaq::Dunya(float Dt) {
	struct FYr { FString Ad; FVector2D P; double H, Yaw, Pitch; };
	static TArray<FYr> L;
	static ACameraActor *K = nullptr;
	static double Ks = 0;
	static int32 Kd = 0;
	ADunya *D = ADunya::Al(this);
	const Qarabag::FTorpaq &Tp = Qarabag::FTorpaq::Al();
	if (No < 0) {
		FString S = TEXT("Şuşa:0:900:2:0:0;Şuşa:0:0:900:160:-25;Füzuli:0:0:2:0:0;Xudafərin:0:0:60:200:-8;Kəlbəcər:0:0:250:330:-12;Murovdağ:0:0:3:180:-5;Xankəndi:0:0:400:30:-20;Ağdam:0:0:120:90:-12");
		FParse::Value(FCommandLine::Get(), TEXT("Yerler="), S, false);
		TArray<FString> A;
		S.ParseIntoArray(A, TEXT(";"));
		for (const FString &X : A) {
			TArray<FString> B;
			X.ParseIntoArray(B, TEXT(":"));
			if (B.Num() < 6) continue;
			FYr Y;
			Y.Ad = B[0];
			if (const auto *R = Tp.Tap(B[0])) Y.P = R->P;
			else UE_LOG(LogTaktiki, Error, TEXT("Yer tapılmadı: %s"), *B[0]);
			Y.P += FVector2D(FCString::Atod(*B[1]), FCString::Atod(*B[2]));
			Y.H = FCString::Atod(*B[3]), Y.Yaw = FCString::Atod(*B[4]), Y.Pitch = FCString::Atod(*B[5]);
			L.Add(Y);
		}
		if (!L.Num()) return Bitir();
		FString Gs;
		FParse::Value(FCommandLine::Get(), TEXT("Gun="), Gs);
		AMuhit::Al(GetWorld())->Qur(EGun(FMath::Clamp(FCString::Atoi(*Gs), 0, 4)));
		D->Qur(L[0].P, FParse::Param(FCommandLine::Get(), TEXT("Planlama")));
		K = GetWorld()->SpawnActor<ACameraActor>();
		K->GetCameraComponent()->SetFieldOfView(85);
		K->GetCameraComponent()->bConstrainAspectRatio = false;
		GetWorld()->GetFirstPlayerController()->SetViewTarget(K);
		if (AHUD *H = GetWorld()->GetFirstPlayerController()->GetHUD()) H->bShowHUD = false;
		No = 0;
		T = 0;
	}
	if (No >= L.Num()) return Bitir();
	const FYr &Y = L[No];
	K->SetActorLocationAndRotation(D->Dn(Y.P, Y.H), FRotator(Y.Pitch, Y.Yaw - 90, 0));
	T += Dt;
	if (T > .3 && T < 1e5 && D->Sakit()) T = 1e6, Ks = 0, Kd = 0;
	if (T > 60 && T < 1e5) {
		UE_LOG(LogTaktiki, Error, TEXT("Dünya sakitləşmədi"));
		T = 1e6, Ks = 0, Kd = 0;
	}
	if (T < 1e5) return;
	if (T > 1e6 + 2) Ks += Dt, Kd++;
	if (T > 1e6 + 4 && !bSekil) {
		bSekil = true;
		UE_LOG(LogTaktiki, Display, TEXT("DÜNYA %d %s: %.1f kadr/s"), No, *Y.Ad, Kd / FMath::Max(Ks, .01));
		Sekil(FString::Printf(TEXT("dunya_%d"), No));
	}
	if (T > 1e6 + 4.4) No++, T = 0, bSekil = false;
}
