// Döyüş ekranı: kompas, vəzifə nişanları, dəstə, silah, bədən, xəbərlər
#include "AssetCompilingManager.h"
#include "CanvasItem.h"
#include "ContentStreaming.h"
#include "ShaderCompiler.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/StreamableManager.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "Esger.h"
#include "GameFramework/PlayerController.h"
#include "Gulle.h"
#include "Menyu.h"
#include "Misc/Paths.h"
#include "Muhit.h"
#include "Obyekt.h"
#include "Oyuncu.h"
#include "Sebeke.h"
#include "TaktikiOyun.h"

namespace {
const FLinearColor Ag(.86f, .90f, .86f, .92f), Boz(.60f, .66f, .62f, .85f), Qirmizi(1, .30f, .18f, .95f), Yasil(.50f, .95f, .68f, .95f), Kehreba(1, .66f, .20f, .95f), Kolge(0, 0, 0, .34f);
FLinearColor Sol(FLinearColor C, double A) { C.A *= float(A); return C; }
}

void ATaktikiHud::Yaz(const FString &S, double X, double Y, int32 Olcu, const FLinearColor &C, int32 Duz, bool bQalin) {
	if (!Srift) { // mühərrikin şriftində böyük "Ə" yoxdur, ona görə Inter layihənin öz qovluğundan oxunur
		Srift = NewObject<UFont>(this);
		Srift->FontCacheType = EFontCacheType::Runtime;
		for (const TCHAR *A : { TEXT("Regular"), TEXT("Bold") }) Srift->GetMutableInternalCompositeFont().DefaultTypeface.Fonts.Emplace(A, FPaths::ProjectContentDir() / FString::Printf(TEXT("Srift/Inter-%s.otf"), A), EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
	}
	FCanvasTextItem T(FVector2D(X * K, Y * K), FText::FromString(S), Srift, C);
	T.SlateFontInfo = FSlateFontInfo(Srift, FMath::Max(float(Olcu * K * .75), 6.f), bQalin ? TEXT("Bold") : TEXT("Regular"));
	T.EnableShadow(FLinearColor(0, 0, 0, C.A * .8f));
	T.bCentreX = Duz == 1;
	if (Duz == 2) {
		float En = 0, Hun = 0;
		FFontRenderInfo F;
		Canvas->StrLen(Srift, S, En, Hun, false); // ölçü şriftin öz ölçüsündədir, ona görə miqyas aşağıda düzəldilir
		T.Position.X -= En * (Olcu * K * .75) / FMath::Max(1, Srift->LegacyFontSize);
	}
	Canvas->DrawItem(T);
}
void ATaktikiHud::Qutu(double X, double Y, double En, double Hun, const FLinearColor &C) {
	FCanvasTileItem I(FVector2D(X, Y) * K, FVector2D(En, Hun) * K, C);
	I.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(I);
}
void ATaktikiHud::Xett(double X0, double Y0, double X1, double Y1, double En, const FLinearColor &C) {
	FCanvasLineItem L(FVector2D(X0, Y0), FVector2D(X1, Y1));
	L.SetColor(C);
	L.LineThickness = float(En);
	L.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(L);
}

/// Optik nişangahın toru: mil bölgüləri (1 mil = 1 m / 1000 m)
void ATaktikiHud::Retikul(double Cx, double Cy) {
	const double Mil = Canvas->ClipX * .5 / FMath::Tan(FMath::DegreesToRadians(PlayerOwner->PlayerCameraManager->GetFOVAngle() * .5)) * .001, R = Canvas->ClipY * .455;
	const AMuhit *Mh = AMuhit::Al(GetWorld());
	const FLinearColor C = Mh && Mh->Gecedir() ? FLinearColor(1, .12f, .06f, .9f) : FLinearColor(.01f, .01f, .01f, .95f);
	const double E = 1.4 * K, Q = 5 * K;
	Xett(Cx - R, Cy, Cx - Mil * 10.5, Cy, Q, C);
	Xett(Cx + Mil * 10.5, Cy, Cx + R, Cy, Q, C);
	Xett(Cx, Cy + Mil * 10.5, Cx, Cy + R, Q, C);
	Xett(Cx - Mil * 10.5, Cy, Cx - Mil * .25, Cy, E, C);
	Xett(Cx + Mil * .25, Cy, Cx + Mil * 10.5, Cy, E, C);
	Xett(Cx, Cy - R, Cx, Cy - Mil * .25, E, C);
	Xett(Cx, Cy + Mil * .25, Cx, Cy + Mil * 10.5, E, C);
	Xett(Cx - K, Cy, Cx + K, Cy, 2 * K, FLinearColor(1, .1f, .05f, 1));
	for (int32 I = 1; I <= 10; I++) {
		const double D = I * Mil, U = (I % 5 ? .18 : .36) * Mil;
		if (D > R) break;
		for (double S : { -1.0, 1.0 }) Xett(Cx + S * D, Cy - U, Cx + S * D, Cy + U, E, C);
		Xett(Cx - U, Cy + D, Cx + U, Cy + D, E, C);
	}
}

/// Yuxarıdakı kompas: dərəcə bölgüləri, tərəflər və vəzifənin istiqaməti
void ATaktikiHud::Kompas(const ATaktikiOyun *G) {
	const AOyuncu *O = G->Oyuncu();
	const double Ya = FRotator::ClampAxis(O->GetActorRotation().Yaw + 90), En = 560, Px = En / 130, X0 = W * .5, Y0 = 26;
	static const TCHAR *Tr[8] = { TEXT("Şm"), TEXT("ŞmŞ"), TEXT("Ş"), TEXT("CŞ"), TEXT("C"), TEXT("CQ"), TEXT("Q"), TEXT("ŞmQ") };
	for (int32 D = 0; D < 360; D += 5) {
		const double F = FMath::FindDeltaAngleDegrees(Ya, double(D));
		if (FMath::Abs(F) > 65) continue;
		const double A = FMath::Clamp((65 - FMath::Abs(F)) / 20, 0.0, 1.0), X = X0 + F * Px;
		if (D % 45 == 0) {
			Yaz(Tr[D / 45], X, Y0 + 12, D % 90 ? 14 : 18, Sol(D % 90 ? Boz : Ag, A), 1, D % 90 == 0);
			Qutu(X - 1, Y0, 2, 10, Sol(Ag, A));
		} else {
			if (D % 15 == 0) Yaz(FString::FromInt(D), X, Y0 + 14, 12, Sol(Boz, A * .8), 1);
			Qutu(X - .5, Y0, 1, D % 15 ? 4 : 8, Sol(Boz, A));
		}
	}
	Yaz(FString::Printf(TEXT("%03d°"), int32(Ya) % 360), X0, Y0 + 36, 13, Ag, 1);
	Qutu(X0 - 1, Y0 - 8, 2, 6, Kehreba);
	auto Nisan = [&](const FVector &P, const FLinearColor &C, double B) {
		const double F = FMath::Clamp(FMath::FindDeltaAngleDegrees(O->GetActorRotation().Yaw, (P - O->GetActorLocation()).Rotation().Yaw), -64.0, 64.0), X = X0 + F * Px;
		Qutu(X - B, Y0 - 9, B * 2, 5, C);
	};
	for (const ACanli *C : ACanli::Hami(GetWorld())) // dəstə, dostlar, öz komandası
		if (const AEsger *E = Cast<AEsger>(C); C != O && C->Teref == O->Teref && C->Sagdir() && (!E || !E->bGirov || E->bAzad)) Nisan(C->GetActorLocation(), Sol(Yasil, C->bOyuncu ? 1 : .7), C->bOyuncu ? 3 : 2);
	for (int32 I = 0; I < G->Hh.Num(); I++)
		if (!G->Hh[I].bBitdi && G->S->Hedefler[I].Merhele == G->Merhele && (G->S->Hedefler[I].Nov != EHedef::TEMIZLE || G->Hh.Num() == 1)) Nisan(G->HedefYeri(I), Kehreba, 4);
}

/// Solda vəzifələr siyahısı və dünyada nişanları
void ATaktikiHud::Hedefler(const ATaktikiOyun *G) {
	const AOyuncu *O = G->Oyuncu();
	const APlayerCameraManager *Km = PlayerOwner->PlayerCameraManager;
	auto Dunyada = [&](const FVector &P, const FLinearColor &C, const FString &Ad) {
		const FVector V = P - Km->GetCameraLocation();
		if (FVector::DotProduct(V.GetSafeNormal(), Km->GetCameraRotation().Vector()) < .05) return;
		const FVector E = Canvas->Project(P) / K;
		if (E.X < 30 || E.X > W - 30 || E.Y < 90 || E.Y > H - 40) return;
		const double Mr = FMath::Sqrt(FMath::Square(E.X - W * .5) + FMath::Square(E.Y - H * .5)); // nişan alanda mane olmasın
		const double A = FMath::Clamp(Mr / 160, .25, 1.0) * (O->Optikada() ? .35 : 1);
		for (int32 I = 0; I < 4; I++) {
			const double a = I * UE_DOUBLE_HALF_PI, b = a + UE_DOUBLE_HALF_PI;
			Xett((E.X + FMath::Cos(a) * 8) * K, (E.Y + FMath::Sin(a) * 8) * K, (E.X + FMath::Cos(b) * 8) * K, (E.Y + FMath::Sin(b) * 8) * K, 2 * K, Sol(C, A));
		}
		Yaz(FString::Printf(TEXT("%s%.0f m"), Ad.IsEmpty() ? TEXT("") : *(Ad + TEXT("  ")), V.Size() / METR), E.X, E.Y + 11, 13, Sol(C, A), 1);
	};
	double Y = 40;
	if (G->Rejim == ATaktikiOyun::KOMANDA) { // vəzifə yoxdur: hesab və qalan vaxt
		const int32 Tr = G->Terefim(), Ql = FMath::Max(0, ATaktikiOyun::VAXT_HEDEF - int32(G->Vaxt));
		Yaz(Boyuk(G->S->Ad), 48, Y, 13, Kehreba, 0, true);
		Yaz(FString::Printf(TEXT("%d"), G->Xal[Tr]), 48, Y + 20, 40, Yasil, 0, true);
		Yaz(FString::Printf(TEXT("%d"), G->Xal[1 - Tr]), 138, Y + 20, 40, Qirmizi, 0, true);
		Yaz(TEXT("biz"), 48, Y + 70, 14, Boz);
		Yaz(TEXT("onlar"), 138, Y + 70, 14, Boz);
		Yaz(FString::Printf(TEXT("%d:%02d"), Ql / 60, Ql % 60), 228, Y + 26, 24, Ql < 60 ? Qirmizi : Ag);
		Yaz(FString::Printf(TEXT("hədəf %d xal"), ATaktikiOyun::XalHedef()), 228, Y + 70, 14, Boz);
		return;
	}
	Yaz(Boyuk(G->S->Ad), 48, Y, 13, Kehreba, 0, true);
	Yaz(FString::Printf(TEXT("%02d:%02d"), int32(G->Vaxt) / 60, int32(G->Vaxt) % 60), 48 + 300, Y, 13, Boz, 2);
	Y += 22;
	for (int32 I = 0; I < G->Hh.Num(); I++) {
		const FHedefT &Hd = G->S->Hedefler[I];
		const auto &X = G->Hh[I];
		if (Hd.Merhele > G->Merhele) continue;
		const bool bC = !X.bBitdi && Hd.Merhele == G->Merhele;
		FString S = Hd.Metn;
		if (bC && Hd.Say > 1) S += FString::Printf(TEXT("  %d / %d"), FMath::Min(X.Say, Hd.Say), Hd.Say);
		Yaz(X.bBitdi ? TEXT("✓") : TEXT("◆"), 48, Y, 15, X.bBitdi ? Yasil : Kehreba);
		Yaz(S, 72, Y, 17, X.bBitdi ? Sol(Boz, .8) : Ag);
		Y += 26;
		if (!bC) continue;
		if (Hd.Nov == EHedef::TEMIZLE || Hd.Nov == EHedef::MUDAFIE) {
			Yaz(FString::Printf(TEXT("düşmən: %d"), G->Dusmen), 72, Y, 15, Boz);
			if (Hd.Nov == EHedef::MUDAFIE && G->Dalga < G->S->Dalgalar.Num() && (G->Dalga == 0 || G->Dusmen <= 1)) Yaz(FString::Printf(TEXT("növbəti dalğa: %.0f s"), FMath::Max(G->DalgaT, 0.0)), 190, Y, 15, Kehreba);
			Y += 24;
			if (G->Dusmen > 0 && G->Dusmen <= 2) // axırıncı düşməni saatlarla axtarmaq olmaz
				for (const ACanli *C : ACanli::Hami(GetWorld()))
					if (const AEsger *E = Cast<AEsger>(C); E && E->Teref == 1 && E->Doyuscu()) Dunyada(E->Merkez() + FVector(0, 0, 110), Qirmizi, TEXT(""));
			if (Hd.Nov == EHedef::TEMIZLE) continue;
		} else if (Hd.Nov == EHedef::KARVAN && !G->Masinlar.Num()) {
			Yaz(FString::Printf(TEXT("karvan gələnə qədər: %.0f s"), FMath::Max(G->KarvanT, 0.0)), 72, Y, 15, Kehreba);
			Y += 24;
		}
		Dunyada(G->HedefYeri(I), Kehreba, TEXT(""));
	}
	if (*G->S->ElaveMetn && !G->Hh.IsEmpty()) {
		const bool b = G->bElave && !(G->S->Elave == FSsenari::ITKISIZ && G->Itki);
		Yaz(TEXT("★"), 48, Y + 2, 14, b ? Kehreba : Sol(Boz, .5));
		Yaz(G->S->ElaveMetn, 72, Y + 2, 14, b ? Boz : Sol(Boz, .5));
	}
}

/// Dəstə: solda siyahı, dünyada başının üstündə ad
void ATaktikiHud::Dostlar(const ATaktikiOyun *G) {
	const APlayerCameraManager *Km = PlayerOwner->PlayerCameraManager;
	const AOyuncu *O = G->Oyuncu();
	TArray<const ACanli *> L;
	for (const ACanli *C : ACanli::Hami(GetWorld())) // başqa oyunçular
		if (C->bOyuncu && C != O && C->Teref == O->Teref && (C->Sagdir() || C->GetPlayerState())) L.Add(C);
	for (const AEsger *E : G->Deste)
		if (E) L.Add(E);
	if (G->Girov && G->Girov->bAzad) L.Add(G->Girov);
	if (G->Rejim == ATaktikiOyun::KOMANDA)
		for (const ACanli *C : ACanli::Hami(GetWorld()))
			if (const AEsger *E = Cast<AEsger>(C); E && E->Teref == O->Teref && E->Doyuscu()) L.Add(E);
	const ATaktikiNezaret *Nz = Cast<ATaktikiNezaret>(PlayerOwner);
	const TArray<FString> Dn = Nz ? Nz->Danisanlar() : TArray<FString>();
	double Y = H - 168 - 27 * L.Num();
	for (const ACanli *E : L) {
		const AEsger *Es = Cast<AEsger>(E);
		const int32 Hl_ = Es ? int32(Es->Hal()) : -1;
		const bool bY = Es ? Hl_ == AEsger::YERDE : E->Yixilib(), bQ = E->Beden.Axin() > .02;
		const FLinearColor C = !E->Sagdir() ? Sol(Boz, .5) : (bY ? Qirmizi : (bQ ? Kehreba : Yasil));
		const TCHAR *Hl = !E->Sagdir() ? TEXT("həlak oldu") : bY ? TEXT("yaralı, yerdədir") : !Es ? (Dn.Contains(E->Ad) ? TEXT("danışır") : TEXT("oyunçu")) : Hl_ == AEsger::DOYUS ? TEXT("döyüşür") : Hl_ == AEsger::DUR ? TEXT("mövqedədir") : Hl_ == AEsger::GET ? TEXT("irəliləyir") : G->Rejim == ATaktikiOyun::KOMANDA ? TEXT("döyüşə gedir") : TEXT("səninlədir");
		Qutu(48, Y + 2, 4, 18, C);
		Yaz(E->Ad.Left(14), 62, Y, 16, E->Sagdir() ? Ag : Sol(Boz, .6), 0, !Es);
		Yaz(Hl, 190, Y + 2, 13, C);
		Y += 27;
		if (!E->Sagdir()) continue;
		const FVector P = E->GetMesh()->GetBoneLocation(TEXT("mixamorig_Head")).IsNearlyZero() ? E->Merkez() + FVector(0, 0, 95) : E->Goz() + FVector(0, 0, 38), V = P - Km->GetCameraLocation();
		const double M = V.Size() / METR, D = FVector::DotProduct(V.GetSafeNormal(), Km->GetCameraRotation().Vector());
		if (D < .3 || M > 120) continue;
		const FVector S = Canvas->Project(P) / K;
		const double A = (D > .985 ? 1 : .55) * (G->Oyuncu()->NisanK() > .5 ? .5 : 1);
		for (int32 I = 0; I < 2; I++) Xett((S.X + (I ? 5 : -5)) * K, (S.Y - 6) * K, S.X * K, S.Y * K, 2 * K, Sol(C, A));
		if (D > .985 || bY) Yaz(bY ? E->Ad + TEXT(": yaralıdır") : E->Ad, S.X, S.Y - 26, 13, Sol(C, A), 1);
	}
}

void ATaktikiHud::Silah(const AOyuncu *O) {
	const double X = W - 48;
	Qutu(W - 292, H - 132, 250, 2, Sol(Ag, .25));
	Yaz(FString::FromInt(O->Patronda()), W - 292, H - 126, 44, O->Patronda() <= 5 ? Qirmizi : Ag, 0, true);
	Yaz(FString::Printf(TEXT("/ %d %s"), O->Ehtiyat(), O->Silah.EhtiyatAd()), W - 212, H - 104, 18, O->Ehtiyat() ? Boz : Qirmizi);
	Yaz(FString::Printf(TEXT("%s%s"), O->Silah.Ad, O->bSus && O->Silah.SusOlar() && !O->Silah.tapanca ? TEXT("  səsboğucu") : TEXT("")), W - 292, H - 70, 16, Ag);
	Yaz(O->RejimAd(), W - 42, H - 70, 15, Boz, 2);
	Yaz(FString::Printf(TEXT("qumbara %d    tüstü %d    yük %d"), O->Qumbara, O->Tustu, O->YukSay), W - 292, H - 44, 14, Boz);
	if (O->Qoyulan()) Yaz(FString::Printf(TEXT("[B]  partlat: %d yük"), O->Qoyulan()), W - 292, H - 162, 16, Kehreba, 0, true);
	if (O->NisanK() > .5) Yaz(FString::Printf(TEXT("sıfır %d m"), O->SifirM()), W * .5 + 70, H * .5 + 300, 16, Yasil);
	if (O->Mesafe() >= 0) Yaz(O->Mesafe() > 0 ? FString::Printf(TEXT("%.0f m"), O->Mesafe()) : FString(TEXT("---")), W * .5 + 70, H * .5 + 276, 18, Yasil, 0, true);
	(void)X;
}

void ATaktikiHud::Veziyyet(const AOyuncu *O) {
	static const TCHAR *DR[3] = { TEXT("ayaq üstə"), TEXT("çömbəlib"), TEXT("uzanıb") };
	const double Qan = FMath::Clamp((O->Beden.Qan - 2.5) / 2.5, 0.0, 1.0), Gc = 1 - O->Yorgun;
	Yaz(DR[O->Durus], 48, H - 60, 16, Boz);
	if (O->Cihaz()) Yaz(O->Lazer() ? TEXT("gecə görmə, lazer") : TEXT("gecə görmə"), 140, H - 60, 15, Yasil);
	Qutu(48, H - 84, 220, 6, FLinearColor(0, 0, 0, .5f));
	Qutu(48, H - 84, 220 * Qan, 6, Qan < .6 ? Qirmizi : Ag);
	Qutu(48, H - 74, 220, 3, FLinearColor(0, 0, 0, .5f));
	Qutu(48, H - 74, 220 * Gc, 3, Gc < .25 ? Kehreba : Sol(Yasil, .8));
	TMap<FString, int32> Yr; // eyni yerin yaraları bir sətirdə
	for (const FYara &Y : O->Beden.Yaralar)
		if (!Y.bSarildi) Yr.FindOrAdd(FBeden::HisseAdi(Y.Hisse))++;
	if (Yr.Num()) {
		FString S;
		for (const auto &P : Yr) S += (S.IsEmpty() ? TEXT("") : TEXT(", ")) + P.Key;
		Yaz(TEXT("Yara: ") + S, 48, H - 112, 15, Qirmizi);
		Yaz(O->SariT > 0 ? FString::Printf(TEXT("sarınır %d%%"), int32(O->SariT / 3.5 * 100)) : TEXT("[H]  sarı"), 48, H - 134, 15, Kehreba, 0, true);
	}
}

void ATaktikiHud::Merkez(const ATaktikiOyun *G, const AOyuncu *O) {
	const double Cx = Canvas->ClipX * .5, Cy = Canvas->ClipY * .5, T = GetWorld()->GetTimeSeconds();
	auto Nk = [&](double R, const FLinearColor &C) { Qutu(W * .5 - R, H * .5 - R, R * 2, R * 2, C); };
	if (!O->Doldurur()) {
		if (O->Optikada()) Retikul(Cx, Cy);
		else if (O->NisanK() > .85 && O->Silah.Optik == EOptik::Kolimator) Nk(3.4, FLinearColor(1, .05f, .03f, .25f)), Nk(1.9, FLinearColor(1, .10f, .05f, 1));
		else if (O->NisanK() < .2) Nk(1.5, FLinearColor(1, 1, 1, .6f));
	}
	if (T - O->DeyT < .22)
		for (int32 I = 0; I < 4; I++) {
			const double Sx = I & 1 ? 1 : -1, Sy = I & 2 ? 1 : -1;
			Xett(Cx + Sx * 7 * K, Cy + Sy * 7 * K, Cx + Sx * 15 * K, Cy + Sy * 15 * K, 2 * K, O->bOldurdu ? Qirmizi : Ag);
		}
	// zərbənin gəldiyi tərəf: qövs
	for (const auto &Z : O->ZerbeYon) {
		const double A = 1 - (T - Z.Key) / 1.6;
		if (A <= 0) continue;
		const double F = FMath::DegreesToRadians(FMath::FindDeltaAngleDegrees(O->GetActorRotation().Yaw, Z.Value)) - UE_DOUBLE_HALF_PI;
		for (int32 I = -7; I < 7; I++) {
			const double a = F + I * .045, b = a + .05, R = 210 * K, Q = 1 - FMath::Abs(I + .5) / 8;
			Xett(Cx + FMath::Cos(a) * R, Cy + FMath::Sin(a) * R, Cx + FMath::Cos(b) * R, Cy + FMath::Sin(b) * R, (2 + 7 * Q) * K, Sol(Qirmizi, A * Q));
		}
	}
	if (const IElCat *E = Cast<IElCat>(O->ElC())) {
		Yaz(TEXT("[F]  ") + E->ElYazi(), W * .5, H * .62, 18, Ag, 1, true);
		if (O->ElT > 0) {
			Qutu(W * .5 - 90, H * .62 + 30, 180, 5, FLinearColor(0, 0, 0, .5f));
			Qutu(W * .5 - 90, H * .62 + 30, 180 * FMath::Min(O->ElT / E->ElMuddet(), 1.0), 5, Kehreba);
		}
	}
}

/// Tab: iki komanda (birgə oyunda bir siyahı), vurulan və həlak olan sayı, gecikmə
void ATaktikiHud::Hesab(const ATaktikiOyun *G) {
	const bool bKm = G->Rejim == ATaktikiOyun::KOMANDA;
	const int32 Tr = G->Terefim();
	const double En = bKm ? 1240 : 700, X0 = W * .5 - En * .5, Y0 = 210;
	TArray<const ATaktikiHesab *> L;
	for (const APlayerState *P : G->PlayerArray)
		if (const ATaktikiHesab *X = Cast<ATaktikiHesab>(P)) L.Add(X);
	L.Sort([](const ATaktikiHesab &A, const ATaktikiHesab &B) { return A.Oldurme > B.Oldurme; });
	Qutu(X0, Y0, En, 560, FLinearColor(.01f, .014f, .013f, .80f));
	Yaz(FString::Printf(TEXT("%s.  %s"), G->S->Ad, bKm ? TEXT("Komanda döyüşü") : TEXT("Birgə əməliyyat")), X0 + 30, Y0 + 20, 24, Ag, 0, true);
	for (int32 I = 0; I < (bKm ? 2 : 1); I++) {
		const int32 T = I ? 1 - Tr : Tr;
		const double X = X0 + 30 + I * 610;
		double Y = Y0 + 80;
		Yaz(bKm ? FString::Printf(TEXT("%s   %d"), I ? TEXT("Qarşı komanda") : TEXT("Bizim komanda"), G->Xal[T]) : FString(TEXT("Oyunçular")), X, Y, 19, I ? Qirmizi : Yasil, 0, true);
		Yaz(TEXT("vurub"), X + 330, Y + 4, 14, Boz);
		Yaz(TEXT("həlak"), X + 410, Y + 4, 14, Boz);
		Yaz(TEXT("gecikmə"), X + 490, Y + 4, 14, Boz);
		Y += 38;
		for (const ATaktikiHesab *P : L) {
			if (bKm && P->Komanda != T) continue;
			const bool bOz = PlayerOwner && P == PlayerOwner->PlayerState;
			if (bOz) Qutu(X - 10, Y - 4, 580, 30, FLinearColor(1, 1, 1, .07f));
			Yaz(P->GetPlayerName(), X, Y, 18, Ag, 0, bOz);
			Yaz(FString::FromInt(P->Oldurme), X + 330, Y, 18, Ag);
			Yaz(FString::FromInt(P->Olum), X + 410, Y, 18, Ag);
			Yaz(FString::Printf(TEXT("%.0f ms"), P->GetPingInMilliseconds()), X + 490, Y, 16, Boz);
			Y += 32;
		}
		if (!bKm) continue;
		int32 Bt = 0;
		for (const ACanli *C : ACanli::Hami(GetWorld()))
			if (const AEsger *E = Cast<AEsger>(C)) Bt += E->Teref == T && E->Doyuscu();
		Yaz(FString::Printf(TEXT("+ %d kompüter döyüşçüsü"), Bt), X, Y + 6, 15, Boz);
	}
}

/// Söhbət sətirləri, danışanlar və mikrofonun səviyyəsi
void ATaktikiHud::Yazisma(const ATaktikiOyun *G) {
	const ATaktikiNezaret *C = Cast<ATaktikiNezaret>(PlayerOwner);
	const UTaktikiGi *Gi = GetGameInstance<UTaktikiGi>();
	if (!C || GetNetMode() == NM_Standalone) return;
	const double T = GetWorld()->GetTimeSeconds();
	const bool bAc = Gi && Gi->Yazir();
	double Y = H * .68;
	int32 N = 0;
	for (int32 I = G->Yazilar.Num() - 1; I >= 0 && N < (bAc ? 10 : 5); I--) {
		const auto &X = G->Yazilar[I];
		const double A = bAc ? 1 : FMath::Clamp((12 - (T - X.T)) / 1.5, 0.0, 1.0);
		if (A <= 0) break;
		const FLinearColor R = X.Teref == G->Terefim() ? Yasil : Qirmizi;
		Yaz(X.Kim + (X.bKomanda ? TEXT(" (komanda):") : TEXT(":")), W - 560, Y, 16, Sol(R, A), 0, true);
		Yaz(X.S.Left(64), W - 560 + 24 + 10.2 * (X.Kim.Len() + (X.bKomanda ? 11 : 1)), Y, 16, Sol(Ag, A));
		Y -= 25;
		N++;
	}
	double Yd = 150;
	for (const FString &Ad : C->Danisanlar()) {
		for (int32 I = 0; I < 3; I++) Qutu(W - 300 + I * 6, Yd + 10 - 3 * I, 3, 6 + 6 * I, Yasil);
		Yaz(Ad, W - 272, Yd, 17, Ag);
		Yd += 27;
	}
	if (C->Danisir()) {
		Yaz(C->MikrofonVar() ? TEXT("danışırsan") : TEXT("mikrofon tapılmadı"), W * .5, H - 92, 16, C->MikrofonVar() ? Yasil : Qirmizi, 1);
		Qutu(W * .5 - 70, H - 66, 140, 4, FLinearColor(0, 0, 0, .5f));
		Qutu(W * .5 - 70, H - 66, 140 * FMath::Min(1.0, double(C->Seviyye) * 2.2), 4, Yasil);
	}
}

/// Həlak olandan sonra: kimə baxılır və qayıtmağa neçə saniyə qalıb
void ATaktikiHud::Canlanma(const ATaktikiOyun *G) {
	const ATaktikiNezaret *C = Cast<ATaktikiNezaret>(PlayerOwner);
	if (!C || GetNetMode() == NM_Standalone) return;
	Qutu(0, H - 190, W, 96, FLinearColor(0, 0, 0, .45f));
	Yaz(FString::Printf(TEXT("Həlak oldun. %d saniyədən sonra qayıdırsan"), C->CanlanT), W * .5, H - 176, 24, Ag, 1, true);
	if (const ACanli *B = Cast<ACanli>(C->Baxilan())) Yaz(B->Ad + TEXT(" izlənir.  Sol düymə: növbəti yoldaş"), W * .5, H - 138, 16, Boz, 1);
	else if (!G->Oyuncu()->Beden.Sebeb.IsEmpty()) Yaz(G->Oyuncu()->Beden.Sebeb, W * .5, H - 138, 16, Boz, 1);
}

void ATaktikiHud::Perde(const ATaktikiOyun *G) {
	const double R = FPlatformTime::Seconds();
	const bool bTek = GetNetMode() == NM_Standalone;
	if (IlkT < 0) {
		IlkT = R;
		if (bTek) UGameplayStatics::SetGamePaused(this, true); // düşmən görünməyən ekrandan istifadə etməsin
	}
	if (HazirT < 0) {
		int32 Qalan = 0;
#if WITH_EDITOR
		Qalan = FAssetCompilingManager::Get().GetNumRemainingAssets() + (GShaderCompilingManager ? GShaderCompilingManager->GetNumRemainingJobs() : 0);
#endif
		const double G2 = R - IlkT;
		const bool bAxin = IStreamingManager::Get().GetRenderAssetStreamingManager().GetNumWantingResources() > 0;
		if (const UTaktikiGi *Gi = GetGameInstance<UTaktikiGi>(); Gi && Gi->Yuklenen && Gi->Yuklenen->IsLoadingInProgress()) Qalan++;
		if ((G2 > .8 && !Qalan && (!bAxin || G2 > 3)) || G2 > 15) {
			HazirT = R;
			if (bTek) UGameplayStatics::SetGamePaused(this, false);
			UE_LOG(LogTaktiki, Display, TEXT("HAZIR: %.1f s gözlədi, qalan %d"), G2, Qalan);
		}
	}
	const double A = HazirT < 0 ? 1 : FMath::Clamp(1.4 - (R - HazirT), 0.0, 1.0);
	if (A <= 0) return;
	Qutu(0, 0, W, H, FLinearColor(0, 0, 0, float(A)));
	Yaz(G->S->Ad, W * .5, H * .22, 52, Sol(Ag, A), 1, true);
	Yaz(FString::Printf(TEXT("%s.  %s"), G->S->AltAd, G->S->Vaxt), W * .5, H * .22 + 64, 20, Sol(Kehreba, A), 1);
	if (HazirT < 0) Yaz(TEXT("Hazırlanır"), W * .5, H * .86, 18, Boz, 1);
}

void ATaktikiHud::DrawHUD() {
	Super::DrawHUD();
	const ATaktikiOyun *G = ATaktikiOyun::Al(this);
	if (!G || !G->S || !G->Oyuncu() || !Canvas || Canvas->ClipY < 10) return;
	const UTaktikiGi *Gi = GetGameInstance<UTaktikiGi>();
	if (Gi && Gi->Sehife() != EMenyu::YOX) return; // menyu açıqdır
	const AOyuncu *O = G->Oyuncu();
	K = Canvas->ClipY / H;
	W = Canvas->ClipX / K;
	const double T = GetWorld()->GetTimeSeconds();
	Fps = FMath::Lerp(Fps, 1.0 / FMath::Max(double(FApp::GetDeltaTime()), .0001), .05);
	if (G->Hal == ATaktikiOyun::GEDIR) {
		if (O->Sagdir()) Merkez(G, O);
		Kompas(G);
		Hedefler(G);
		Dostlar(G);
		if (O->Sagdir() || GetNetMode() == NM_Standalone) {
			Silah(O);
			Veziyyet(O);
		} else {
			Canlanma(G);
		}
		// əməliyyatın adı ilk saniyələrdə
		if (G->Vaxt < 7) {
			const double A = FMath::Clamp(G->Vaxt / .8, 0.0, 1.0) * FMath::Clamp((7 - G->Vaxt) / 1.5, 0.0, 1.0);
			Yaz(G->S->Ad, W * .5, H * .22, 52, Sol(Ag, A), 1, true);
			Yaz(FString::Printf(TEXT("%s.  %s"), G->S->AltAd, G->S->Vaxt), W * .5, H * .22 + 64, 20, Sol(Kehreba, A), 1);
		}
	}
	int32 Xs = 0;
	for (int32 I = G->Xeberler.Num() - 1; I >= 0; I--) {
		const auto &X = G->Xeberler[I];
		const double A = FMath::Clamp((8 - (T - X.T)) / 1.5, 0.0, 1.0);
		if (A <= 0) break;
		Yaz(X.Kim.IsEmpty() ? X.S : X.Kim + TEXT(":  ") + X.S, 48, H * .56 - 24 * Xs++, 16, Sol(X.Kim.IsEmpty() ? Kehreba : Ag, A));
	}
	Yazisma(G);
	if (GetNetMode() != NM_Standalone && PlayerOwner->IsInputKeyDown(EKeys::Tab)) Hesab(G);
	if (G->bFps) Yaz(FString::Printf(TEXT("%.0f FPS    güllə %d"), Fps, GetWorld()->GetSubsystem<UGulleSistemi>()->Say()), W - 230, 40, 15, Ag);
	if (G->bKomek) {
		static const TCHAR *Km[][2] = {
			{ TEXT("W A S D"), TEXT("hərəkət") }, { TEXT("Shift"), TEXT("qaçış, nişanda nəfəs tutma") }, { TEXT("C   Z"), TEXT("çömbəlmə, uzanma") }, { TEXT("Q   E"), TEXT("əyilmə") }, { TEXT("Boşluq"), TEXT("tullanma") },
			{ TEXT("Sol / sağ düymə"), TEXT("atəş, nişan") }, { TEXT("R   X"), TEXT("daraq, atəş rejimi") }, { TEXT("1   2"), TEXT("silahlar") }, { TEXT("G   3"), TEXT("qumbara, tüstü") }, { TEXT("4   B"), TEXT("yük qoy, partlat") }, { TEXT("V   təkər"), TEXT("məsafəölçən, nişanda sıfırlama") },
			{ TEXT("K   U"), TEXT("gecə görmə, lazer") }, { TEXT("H   F"), TEXT("yara sarı, istifadə et") }, { TEXT("F5   F6"), TEXT("dəstə: arxamca, mövqe tut") }, { TEXT("F7   F8"), TEXT("dəstə: ora get, ora basdır") }, { TEXT("F9"), TEXT("dəstə: atəş icazəsi") }, { TEXT("F1   F3   Esc"), TEXT("kömək, FPS, fasilə") },
			{ TEXT("T"), TEXT("onlayn: mikrofonla danış") }, { TEXT("Enter   Y"), TEXT("onlayn: hamıya, komandaya yaz") }, { TEXT("Tab"), TEXT("onlayn: oyunçular və hesab") }
		};
		const int32 N = UE_ARRAY_COUNT(Km) - (GetNetMode() == NM_Standalone ? 3 : 0);
		const double X0 = W - 430, Y0 = 92;
		Qutu(X0 - 20, Y0 - 14, 410, N * 25 + 26, Kolge);
		for (int32 I = 0; I < N; I++) {
			Yaz(Km[I][0], X0, Y0 + I * 25, 14, Kehreba);
			Yaz(Km[I][1], X0 + 140, Y0 + I * 25, 14, Ag);
		}
	}
	Perde(G);
	if (G->Hal != ATaktikiOyun::GEDIR) {
		const bool bKm = G->Rejim == ATaktikiOyun::KOMANDA;
		const int32 Tr = G->Terefim(), Fr = G->Xal[Tr] - G->Xal[1 - Tr];
		const bool b = bKm ? Fr >= 0 : G->Hal == ATaktikiOyun::QELEBE;
		const double A = FMath::Clamp(G->HalT / .7, 0.0, 1.0);
		Qutu(0, H * .36 - 30, W, 150, FLinearColor(0, 0, 0, .45f * A));
		Yaz(bKm ? (Fr > 0 ? TEXT("QƏLƏBƏ") : Fr < 0 ? TEXT("MƏĞLUBİYYƏT") : TEXT("HEÇ-HEÇƏ")) : b ? TEXT("ƏMƏLİYYAT TAMAMLANDI") : TEXT("ƏMƏLİYYAT UĞURSUZ"), W * .5, H * .36, 46, Sol(b ? Yasil : Qirmizi, A), 1, true);
		Yaz(G->Sebeb, W * .5, H * .36 + 70, 20, Sol(Ag, A), 1);
	}
}
