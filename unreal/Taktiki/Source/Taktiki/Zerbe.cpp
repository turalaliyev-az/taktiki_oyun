#include "Zerbe.h"

#include "Dunya.h"
#include "Engine/World.h"
#include "Esger.h"
#include "Oyuncu.h"
#include "Ses.h"
#include "TaktikiOyun.h"

UZerbeSistemi *UZerbeSistemi::Al(const UObject *W) { return W && W->GetWorld() ? W->GetWorld()->GetSubsystem<UZerbeSistemi>() : nullptr; }

void UZerbeSistemi::HalqaQur(FZerbe &Z) const {
	const ATaktikiOyun *G = ATaktikiOyun::Al(this);
	const ADunya *D = ADunya::Al(this);
	constexpr int32 N = 56;
	Z.Halqa.SetNum(N);
	for (int32 I = 0; I < N; I++) {
		const double B = I * UE_DOUBLE_TWO_PI / N, X = Z.P.X + FMath::Cos(B) * Z.R, Y = Z.P.Y + FMath::Sin(B) * Z.R;
		Z.Halqa[I] = (D ? FVector(X, Y, D->Hund(X, Y)) * METR : G ? G->YerTap(X, Y) : FVector(X, Y, Z.P.Z) * METR) + FVector(0, 0, 45);
	}
}
int32 UZerbeSistemi::Elan(const FString &Ad, int32 Teref, const FVector &P, double R, double T, double Son) {
	FZerbe &Z = L.AddDefaulted_GetRef();
	Z.No = ++Say, Z.Ad = Ad, Z.Teref = Teref, Z.P = P, Z.R = R, Z.T = T, Z.Son = Son;
	HalqaQur(Z);
	return Z.No;
}
void UZerbeSistemi::Tezele(const AActor *Kim, const FString &Ad, int32 Teref, const FVector &P, double R, double T, double Son) {
	for (FZerbe &Z : L) {
		if (Z.Kim != Kim) continue;
		const bool bYer = FVector::Dist2D(Z.P, P) > 6 || FMath::Abs(Z.R - R) > 1;
		Z.Ad = Ad, Z.R = R, Z.T = T, Z.Son = Son, Z.TezeT = 0;
		if (bYer) Z.P = P, HalqaQur(Z);
		return;
	}
	Elan(Ad, Teref, P, R, T, Son);
	L.Last().Kim = Kim;
}
void UZerbeSistemi::Qurtar(const AActor *Kim) {
	L.RemoveAll([Kim](const FZerbe &Z) { return Z.Kim == Kim; });
}
const FZerbe *UZerbeSistemi::Tehluke(const FVector &P, double Ara, int32 Yt) const {
	const FZerbe *En = nullptr;
	double Ex = 1e9;
	for (const FZerbe &Z : L) {
		if (!Z.Bilinir() || (Yt >= 0 && Z.Teref != Yt)) continue;
		const double Kn = FVector::Dist2D(Z.P, P) - Z.R; // mənfi: içəridə
		if (Kn > Ara) continue;
		if (const double X = FMath::Max(Kn, 0.0) * 1000 + Z.T; X < Ex) Ex = X, En = &Z;
	}
	return En;
}
FVector UZerbeSistemi::CixisYeri(const FZerbe &Z, const FVector &P) {
	FVector V = (P - Z.P) * FVector(1, 1, 0);
	if (V.Size() < 1) V = FVector(1, 0, 0);
	return Z.P + V.GetSafeNormal() * (Z.R + 8);
}
ACanli *UZerbeSistemi::YaxinDost(const UWorld *W, int32 Teref, const FVector &P, double Ara, double *M) {
	ACanli *En = nullptr;
	double Ex = Ara;
	for (ACanli *K : ACanli::Hami(W)) {
		const AEsger *E = Cast<AEsger>(K);
		if (!K->Sagdir() || K->bIcerde || (K->Teref != Teref && !(E && E->bGirov))) continue;
		if (const double D = FVector::Dist2D(K->GetActorLocation() / METR, P); D < Ex) Ex = D, En = K;
	}
	if (M) *M = Ex;
	return En;
}
/// Radio xəbəri: bir dəfə, zərbə elan olunanda
void UZerbeSistemi::Xeber(FZerbe &Z) {
	Z.bXeber = true;
	const ATaktikiOyun *G = ATaktikiOyun::Al(this);
	const AOyuncu *O = G ? G->Oyuncu() : nullptr;
	if (!O || Z.Teref != O->Teref || O->bIcerde) return;
	static const TCHAR *Tr[8] = { TEXT("şərqdə"), TEXT("cənub-şərqdə"), TEXT("cənubda"), TEXT("cənub-qərbdə"), TEXT("qərbdə"), TEXT("şimal-qərbdə"), TEXT("şimalda"), TEXT("şimal-şərqdə") };
	const FVector V = Z.P - O->GetActorLocation() / METR;
	const double M = V.Size2D();
	if (M > Z.R + 700) return;
	const TCHAR *Yn = Tr[int32(FMath::Fmod(V.Rotation().Yaw + 720 + 22.5, 360.0) / 45) % 8];
	ATaktikiOyun::MesajY(this, M < Z.R ? FString::Printf(TEXT("Diqqət, sən zərbə zonasındasan! %.0f saniyəyə çıx"), Z.T) : FString::Printf(TEXT("Zərbə %s, %.0f m. %.0f m-dən yaxın getmə"), Yn, FMath::RoundToDouble(M / 10) * 10, Z.R), Z.Ad);
}
void UZerbeSistemi::Tick(float Dtf) {
	Super::Tick(Dtf);
	const double Dt = Dtf;
	for (int32 I = L.Num() - 1; I >= 0; I--) {
		FZerbe &Z = L[I];
		Z.T -= Dt, Z.TezeT += Dt;
		if (Z.T < -Z.Son || Z.Kim.IsStale(true) || (!Z.Kim.IsExplicitlyNull() && Z.TezeT > 4)) { // hücum bitəndən sonra bombalar hələ düşür
			L.RemoveAt(I);
			continue;
		}
		if (!Z.bXeber && Z.T < 45) Xeber(Z);
	}
	if (!L.Num()) return;
	const ATaktikiOyun *G = ATaktikiOyun::Al(this);
	const AOyuncu *O = G ? G->Oyuncu() : nullptr;
	// siqnal: zonanın içində tez-tez, yaxınlaşdıqca sürətlənir
	if (O && O->Sagdir() && !O->bIcerde && (BipT -= Dt) <= 0) {
		BipT = .25;
		if (const FZerbe *Z = Tehluke(O->GetActorLocation() / METR); Z && Z->T < 30 && Z->T > -Z->Son) {
			Ses::Ui(this, TEXT("tx_siren"), Z->T < 6 ? -5 : -11, Z->T < 6 ? 1.2 : 1);
			BipT = Z->T < 6 ? .55 : 1.3;
		}
	}
	// öz adamlarımız zonadan özləri çıxır
	if ((QacT -= Dt) > 0 || GetWorld()->GetNetMode() == NM_Client) return;
	QacT = .7;
	for (ACanli *K : ACanli::Hami(GetWorld())) {
		AEsger *E = Cast<AEsger>(K);
		if (!E || E->Teref != 0 || !E->Doyuscu() || E->bIcerde || E->Ds.Hal) continue;
		const FVector P = E->GetActorLocation() / METR;
		const FZerbe *Z = Tehluke(P);
		if (!Z || Z->T > 18 || Z->T < -Z->Son + 1) continue;
		const double M = FVector::Dist2D(Z->P, P);
		if (Z->T < 2.2 || Z->T < 0) E->Yat(2.5); // qaça bilmir: yerə uzanır
		else if (M < Z->R * .85) E->ZonadanQac(CixisYeri(*Z, P) * METR, FMath::Min(Z->T, 3.0));
	}
}
