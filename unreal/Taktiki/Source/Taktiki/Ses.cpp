#include "Ses.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Gulle.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"
#include "TimerManager.h"
#include "UObject/StrongObjectPtr.h"

namespace Ses {
double Kar = 0, Ana = 1;
TWeakObjectPtr<const AActor> Qulaq;
namespace {
TMap<FString, TArray<TStrongObjectPtr<USoundWave>>> &Bank() {
	static TMap<FString, TArray<TStrongObjectPtr<USoundWave>>> *B = nullptr;
	if (B) return *B;
	B = new TMap<FString, TArray<TStrongObjectPtr<USoundWave>>>();
	TArray<FAssetData> L;
	IAssetRegistry &R = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
	R.ScanPathsSynchronous({ TEXT("/Game/Ses") }); // oyun başlayanda arxa plan axtarışı hələ bitməmiş ola bilər
	R.GetAssetsByPath(TEXT("/Game/Ses"), L);
	for (const FAssetData &D : L)
		if (USoundWave *W = Cast<USoundWave>(D.GetAsset())) {
			FString A = D.AssetName.ToString();
			while (A.Len() > 1 && FChar::IsDigit(A[A.Len() - 1])) A.LeftChopInline(1);
			B->FindOrAdd(A).Emplace(W);
		}
	UE_LOG(LogTaktiki, Display, TEXT("səs bankı: %d ad"), B->Num());
	return *B;
}
USoundWave *Sec(const FString &A) {
	const auto *S = Bank().Find(A);
	return S && S->Num() ? (*S)[FMath::RandHelper(S->Num())].Get() : nullptr;
}
/// Gücü özümüz hesablayırıq; burada yalnız istiqamət və yüksək tezliklərin kəsilməsi var
USoundAttenuation *Zeif(int32 No) {
	static TStrongObjectPtr<USoundAttenuation> A[3];
	if (!A[No].IsValid()) {
		A[No].Reset(NewObject<USoundAttenuation>());
		FSoundAttenuationSettings &S = A[No]->Attenuation;
		S.bAttenuate = false;
		S.bSpatialize = true;
		S.bAttenuateWithLPF = No > 0;
		S.LPFRadiusMin = 0;
		S.LPFRadiusMax = 1;
		S.LPFFrequencyAtMin = S.LPFFrequencyAtMax = No == 1 ? 5200.f : 1100.f; // 1: uzaq, 2: divar arxası
		S.FalloffDistance = 200000;
	}
	return A[No].Get();
}
} // namespace

FVector Dinleyici(const UWorld *W) {
	const APlayerController *P = W ? W->GetFirstPlayerController() : nullptr;
	if (!P) return FVector::ZeroVector;
	if (Qulaq.IsValid() && Qulaq->GetWorld() == W) return Qulaq->GetActorLocation() + FVector(0, 0, 60);
	FVector L;
	FRotator R;
	P->GetPlayerViewPoint(L, R);
	return L;
}

void Cal(const UObject *Kim, const TCHAR *Ad, const FVector &P, double Db, double Vahid, double Tz) {
	UWorld *W = Kim ? Kim->GetWorld() : nullptr;
	if (!W || W->IsNetMode(NM_DedicatedServer)) return;
	const FVector D = Dinleyici(W);
	const double M = FVector::Dist(D, P) / METR, G = FMath::Pow(10.0, Db / 20.0) * FMath::Min(1.0, Vahid / FMath::Max(M, .1)) * (1 - .85 * Kar) * Ana;
	if (G < .004) return;
	USoundWave *S = Sec(Ad);
	if (!S) return;
	FHitResult H;
	const bool bBagli = M > 1.5 && W->LineTraceSingleByChannel(H, D, P + (D - P).GetSafeNormal() * 15, KANAL_BAXIS);
	USoundAttenuation *A = Zeif(bBagli ? 2 : (M > 90 ? 1 : 0));
	const float V = float(FMath::Min(G * (bBagli ? .55 : 1.0), 3.0)), T = float(Tz * Ixtiyari(.96, 1.04));
	const double Gec = M / 340.0;
	if (Gec < .02) {
		UGameplayStatics::PlaySoundAtLocation(W, S, P, V, T, 0, A);
		return;
	}
	FTimerHandle Th;
	TWeakObjectPtr<UWorld> Ww = W;
	TWeakObjectPtr<USoundWave> Sw = S;
	W->GetTimerManager().SetTimer(Th, FTimerDelegate::CreateLambda([=] {
		if (Ww.IsValid() && Sw.IsValid()) UGameplayStatics::PlaySoundAtLocation(Ww.Get(), Sw.Get(), P, V, T, 0, A);
	}), float(Gec), false);
}

void Ui(const UObject *Kim, const TCHAR *Ad, double Db, double Tz) {
	if (USoundWave *S = Sec(Ad)) UGameplayStatics::PlaySound2D(Kim, S, float(FMath::Pow(10.0, Db / 20.0) * (1 - .85 * Kar) * Ana), float(Tz));
}

void Ates(const UObject *Kim, const FVector &P, bool bOz, const TCHAR *Sl, double Tz, double Guc) {
	const FString A = Sl;
	auto Ad = [&](const TCHAR *Q) { const FString X = A + Q; return Bank().Contains(X) ? X : A + TEXT("_y"); };
	if (bOz) {
		Ui(Kim, *Ad(TEXT("_y")), -5 + Guc, Tz * Ixtiyari(.975, 1.025));
		return;
	}
	const double D = FVector::Dist(Dinleyici(Kim->GetWorld()), P) / METR;
	const double Y = 1 - Hamar(18, 60, D), U = Hamar(110, 330, D), O = (1 - Y) * (1 - U);
	auto Db = [](double X) { return 20 * FMath::LogX(10.0, X); };
	if (Y > .05) Cal(Kim, *Ad(TEXT("_y")), P, 3 + Guc + Db(Y), 17, Tz);
	if (O > .05) Cal(Kim, *Ad(TEXT("_o")), P, 3 + Guc + Db(O), 26, Tz);
	if (U > .05) Cal(Kim, *Ad(TEXT("_u")), P, 5 + Guc + Db(U), 60, Tz);
}
void Partlayis(const UObject *Kim, const FVector &P, double Dg) {
	const double U = Hamar(120, 500, FVector::Dist(Dinleyici(Kim->GetWorld()), P) / METR);
	auto Db = [](double X) { return 20 * FMath::LogX(10.0, X); };
	if (U < .95) Cal(Kim, TEXT("partlayis"), P, 4 + Dg + Db(1 - U), 40);
	if (U > .05) Cal(Kim, TEXT("partlayis_u"), P, 7 + Dg + Db(U), 130);
}
} // namespace Ses
