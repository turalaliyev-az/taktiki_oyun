// Kəşfiyyat əməliyyatının ekranı: həyəcanın mərhələsi, kimin gördüyü, qurğuların siyahısı; səkkizqat durbin
#include "Camera/PlayerCameraManager.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"
#include "Hava.h"
#include "Muhit.h"
#include "Oyuncu.h"
#include "Sizma.h"
#include "TaktikiOyun.h"
#include "Texnika.h"

namespace {
const FLinearColor AgS(.93f, .95f, .93f), BozS(.62f, .66f, .64f), KehS(1, .68f, .22f), QirS(1, .24f, .18f), YasS(.42f, .88f, .46f);
FLinearColor Sl(const FLinearColor &C, double A) { return FLinearColor(C.R, C.G, C.B, float(A)); }
} // namespace

double ATaktikiHud::QurguSiyahisi(const ATaktikiOyun *G, double Y) {
	const ASizma *S = G->Sizma;
	if (!S) return Y;
	const AOyuncu *O = G->Oyuncu();
	for (const auto &X : S->Nis) {
		const double M = X.T.IsValid() ? FVector::Dist2D(X.T->GetActorLocation(), O->GetActorLocation()) / METR : 0;
		if (X.bVur) Yaz(FString::Printf(TEXT("✓  %s"), *X.Ad), 72, Y, 15, Sl(YasS, .8));
		else if (X.bNis) Yaz(FString::Printf(TEXT("◆  %s, %.0f m"), *X.Ad, M), 72, Y, 15, KehS);
		else Yaz(TEXT("?  tapılmayan qurğu"), 72, Y, 15, BozS);
		if (!X.bNis && !X.bVur && X.K > 0) Qutu(252, Y + 9, 90, 4, Sl(BozS, .35)), Qutu(252, Y + 9, 90 * X.K, 4, KehS);
		Y += 21;
	}
	return Y + 4;
}

void ATaktikiHud::SizmaEkrani(const ATaktikiOyun *G, const AOyuncu *O) {
	const ASizma *S = G->Sizma;
	if (!S) return;
	const double T = GetWorld()->GetTimeSeconds(), Xo = W * .5;
	// mərhələ: kompasın altında
	struct FM { const TCHAR *Ad; FLinearColor C; };
	static const FM Ms[] = { { TEXT("GÖRÜNMÜRSƏN"), YasS }, { TEXT("ŞÜBHƏLƏNİRLƏR"), KehS }, { TEXT("RADİO İLƏ XƏBƏR VERİR"), QirS }, { TEXT("HƏYƏCAN"), QirS }, { TEXT("SƏNİ AXTARIRLAR"), KehS } };
	const FM &M = Ms[S->Sev];
	const double Ya = 88;
	const bool bYan = (S->Sev == ASizma::RADIO || S->Sev == ASizma::HEYECAN) && FMath::Fmod(T, .8) < .4;
	Yaz(M.Ad, Xo, Ya, 15, bYan ? AgS : M.C, 1, true);
	if (S->Sev == ASizma::RADIO) { // xəbərin getməsinə qalan vaxt
		Qutu(Xo - 110, Ya + 24, 220, 7, FLinearColor(0, 0, 0, .55f));
		Qutu(Xo - 110, Ya + 24, 220 * FMath::Clamp(S->RadT / S->RadM, 0.0, 1.0), 7, QirS);
		Yaz(FString::Printf(TEXT("%.0f saniyəyə sustur"), FMath::Max(FMath::CeilToDouble(S->RadT), 0.0)), Xo, Ya + 35, 16, AgS, 1);
	}
	// diqqətini çəkdiyin düşmən: istiqaməti ekranın ortası ətrafında
	if (S->Gor > .06 && O->Sagdir() && !O->Dronda()) {
		const FVector V = S->GorP - O->GetActorLocation();
		const double a = FMath::DegreesToRadians(FMath::FindDeltaAngleDegrees(double(PlayerOwner->PlayerCameraManager->GetCameraRotation().Yaw), V.Rotation().Yaw) - 90);
		const double R = 215, G0 = FMath::Clamp(S->Gor, 0.0, 1.0);
		const FLinearColor C = G0 > .7 ? QirS : KehS;
		const int32 N = 11;
		for (int32 I = 0; I < N; I++) { // qövs dolduqca düşmən səni seçir
			const double U = (I - N / 2) / double(N / 2), b = a + U * .24;
			const bool bD = FMath::Abs(U) <= G0;
			const double X = Xo + FMath::Cos(b) * R, Y = H * .5 + FMath::Sin(b) * R, Q = bD ? 8 : 4;
			Qutu(X - Q * .5, Y - Q * .5, Q, Q, Sl(C, bD ? .95 : .35));
		}
		Yaz(FString::Printf(TEXT("%.0f m"), V.Size2D() / METR), Xo + FMath::Cos(a) * (R + 30), H * .5 + FMath::Sin(a) * (R + 30) - 9, 14, Sl(C, .9), 1);
	}
	// dəstə hazırdır: kimin hədəfi nişandadır
	if (S->Nisanda && !S->Heyecan() && O->Sagdir()) Yaz(FString::Printf(TEXT("Dəstə hazırdır: %d hədəf nişanda, sən atanda atırlar"), S->Nisanda), Xo, H * .69, 17, YasS, 1);
	if (const AHava *Hl = S->Helikopter(); Hl && Hl->Sagdir()) Dunyada(Hl->GetActorLocation() + FVector(0, 0, 500), YasS, Hl->bYerde ? TEXT("helikopter yerdədir") : TEXT("helikopter"), 7);
}

/// Durbinin görüş sahəsi: iki dairə, bucaq bölgüləri, məsafə və istiqamət
void ATaktikiHud::DurbinEkrani(const AOyuncu *O) {
	const double A = FMath::Clamp((O->DurbinK - .3) / .6, 0.0, 1.0);
	if (A <= 0) return;
	const double R = H * .47, D = R * .62, Cx = W * .5, Cy = H * .5, An = 3;
	const FLinearColor Q(0, 0, 0, float(A));
	for (double Y = 0; Y < H; Y += An) { // dairələrdən kənar qaradır
		const double Dy = FMath::Abs(Y + An * .5 - Cy);
		if (Dy >= R) {
			Qutu(0, Y, W, An + .6, Q);
			continue;
		}
		const double X = FMath::Sqrt(R * R - Dy * Dy);
		Qutu(0, Y, Cx - D - X, An + .6, Q);
		Qutu(Cx + D + X, Y, W - (Cx + D + X), An + .6, Q);
		if (X < D) Qutu(Cx - D + X, Y, (D - X) * 2, An + .6, Q);
	}
	const AMuhit *Mh = AMuhit::Al(GetWorld());
	const FLinearColor C = Mh && Mh->Gecedir() ? FLinearColor(1, .22f, .12f, float(A * .8)) : FLinearColor(.02f, .03f, .02f, float(A * .85));
	const double Mil = W * .5 / FMath::Tan(FMath::DegreesToRadians(PlayerOwner->PlayerCameraManager->GetFOVAngle() * .5)) * .001;
	for (int32 I = -50; I <= 50; I += 5) { // mində bir bölgülər: 1 m hündürlük 1 km-dən bir bölgüdür
		const double X = Cx + I * Mil, L = I % 10 ? 7 : 14;
		if (I) Qutu(X - .8, Cy - L * .5, 1.6, L, C);
		if (I && I % 20 == 0) Yaz(FString::FromInt(FMath::Abs(I)), X, Cy + 11, 13, C, 1);
	}
	for (int32 I = -20; I <= 20; I += 5)
		if (I) Qutu(Cx - (I % 10 ? 4 : 8), Cy - I * Mil - .8, I % 10 ? 8 : 16, 1.6, C);
	Qutu(Cx - 9, Cy - .8, 18, 1.6, C), Qutu(Cx - .8, Cy - 9, 1.6, 18, C);
	const double Ya = FRotator::ClampAxis(PlayerOwner->PlayerCameraManager->GetCameraRotation().Yaw + 90);
	Yaz(O->DurbinM > 0 ? FString::Printf(TEXT("%.0f m"), O->DurbinM) : FString(TEXT("--- m")), Cx - 40, Cy + R * .72, 24, FLinearColor(1, .45f, .2f, float(A)), 2, true);
	Yaz(FString::Printf(TEXT("%03d°"), int32(Ya) % 360), Cx + 40, Cy + R * .72, 24, FLinearColor(1, .45f, .2f, float(A)), 0, true);
}
