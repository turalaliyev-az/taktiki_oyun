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
#include "Dron.h"
#include "Engine/Texture2D.h"
#include "Texnika.h"
#include "Qosun.h"
#include "Hava.h"
#include "Dunya.h"
#include "Bolme.h"
#include "EkranReng.h"
#include "Zerbe.h"
#include "Engine/TextureRenderTarget2D.h"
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

using namespace EkranReng;

void ATaktikiHud::Yaz(const FString &S, double X, double Y, int32 Olcu, const FLinearColor &C, int32 Duz, bool bQalin) {
	if (!Srift) { // mühərrikin şriftində böyük "Ə" yoxdur, ona görə Inter layihənin öz qovluğundan oxunur
		Srift = NewObject<UFont>(this);
		Srift->FontCacheType = EFontCacheType::Runtime;
		for (const TCHAR *A : { TEXT("Regular"), TEXT("Bold") }) Srift->GetMutableInternalCompositeFont().DefaultTypeface.Fonts.Emplace(A, FPaths::ProjectContentDir() / FString::Printf(TEXT("Srift/Inter-%s.otf"), A), EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
	}
	FCanvasTextItem T(FVector2D(X * K, Y * K), FText::FromString(S), Srift, C);
	T.SlateFontInfo = FSlateFontInfo(Srift, FMath::Max(float(Olcu * K * .75), 6.f), bQalin ? TEXT("Bold") : TEXT("Regular"));
	T.SlateFontInfo->OutlineSettings = FFontOutlineSettings(FMath::Max(1, FMath::RoundToInt32(K * (Olcu > 30 ? 1.6 : 1))), FLinearColor(0, 0, 0, C.A * .55f)); // açıq torpaqda və səmada da oxunsun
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
	const FRotator Br = PlayerOwner->PlayerCameraManager->GetCameraRotation();
	const FVector By = PlayerOwner->PlayerCameraManager->GetCameraLocation(); // dronda onun istiqaməti göstərilir
	const double Ya = FRotator::ClampAxis(Br.Yaw + 90), En = 560, Px = En / 130, X0 = W * .5, Y0 = 26;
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
		const double F = FMath::Clamp(FMath::FindDeltaAngleDegrees(Br.Yaw, (P - By).Rotation().Yaw), -64.0, 64.0), X = X0 + F * Px;
		Qutu(X - B, Y0 - 9, B * 2, 5, C);
	};
	for (const ACanli *C : ACanli::Hami(GetWorld())) // dəstə, dostlar, öz komandası
		if (const AEsger *E = Cast<AEsger>(C); C != O && C->Teref == O->Teref && C->Sagdir() && (!E || !E->bGirov || E->bAzad)) Nisan(C->GetActorLocation(), Sol(Yasil, C->bOyuncu ? 1 : .7), C->bOyuncu ? 3 : 2);
	for (const auto &X : G->Kesf) // dronun gördükləri
		if (const ACanli *C = X.Key.Get(); C && C->Sagdir())
			if (const double A = 1 - (GetWorld()->GetTimeSeconds() - X.Value.T) / ATaktikiOyun::KESF_T; A > 0) Nisan(X.Value.P, Sol(Qirmizi, .35 + .65 * A), 2);
	if (O->bIsare) Nisan(O->Isare, Mavi, 3);
	for (int32 I = 0; I < G->Hh.Num(); I++)
		if (!G->Hh[I].bBitdi && G->S->Hedefler[I].Merhele == G->Merhele && (G->S->Hedefler[I].Nov != EHedef::TEMIZLE || G->Hh.Num() == 1)) Nisan(G->HedefYeri(I), Kehreba, 4);
}

void ATaktikiHud::Dunyada(const FVector &P, const FLinearColor &C, const FString &Ad, double B) {
	const AOyuncu *O = ATaktikiOyun::Al(this)->Oyuncu();
	const APlayerCameraManager *Km = PlayerOwner->PlayerCameraManager;
	const FVector V = P - Km->GetCameraLocation();
	if (FVector::DotProduct(V.GetSafeNormal(), Km->GetCameraRotation().Vector()) < .05) return;
	const FVector E = Canvas->Project(P) / K;
	if (E.X < 30 || E.X > W - 30 || E.Y < 90 || E.Y > H - 40) return;
	const double Mr = FMath::Sqrt(FMath::Square(E.X - W * .5) + FMath::Square(E.Y - H * .5)); // nişan alanda mane olmasın
	const double A = O->Dronda() ? 1 : FMath::Clamp(Mr / 160, .25, 1.0) * (O->Optikada() ? .35 : 1);
	for (int32 I = 0; I < 4; I++) {
		const double a = I * UE_DOUBLE_HALF_PI, b = a + UE_DOUBLE_HALF_PI;
		Xett((E.X + FMath::Cos(a) * B) * K, (E.Y + FMath::Sin(a) * B) * K, (E.X + FMath::Cos(b) * B) * K, (E.Y + FMath::Sin(b) * B) * K, 2 * K, Sol(C, A));
	}
	Yaz(FString::Printf(TEXT("%s%.0f m"), Ad.IsEmpty() ? TEXT("") : *(Ad + TEXT("  ")), V.Size() / METR), E.X, E.Y + B + 3, 13, Sol(C, A), 1);
}

/// Solda vəzifələr siyahısı və dünyada nişanları
void ATaktikiHud::Hedefler(const ATaktikiOyun *G) {
	const AOyuncu *O = G->Oyuncu();
	const double Vx = GetWorld()->GetTimeSeconds();
	for (const auto &X : G->Kesf)
		if (const ACanli *C = X.Key.Get(); C && C->Sagdir() && !Cast<ABolme>(O->Minik))
			if (const double A = 1 - (Vx - X.Value.T) / ATaktikiOyun::KESF_T; A > 0) Dunyada(X.Value.P, Sol(Qirmizi, .3 + .7 * A), TEXT(""), 6);
	if (O->bIsare) Dunyada(O->Isare, Mavi, TEXT(""));
	if (O->TopcuT > 0) Dunyada(O->TopcuP, Kehreba, AQosun::Al(this) ? AQosun::DestekAd(AQosun::Al(this)->Secilen) : TEXT("topçu"), 14);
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
		} else if (Hd.Nov == EHedef::TUT && G->TutQ > 3) { // yer niyə hələ bizim deyil
			Yaz(FString::Printf(TEXT("ətrafda qalan düşmən: %d"), X.Say), 72, Y, 15, Kehreba);
			Y += 24;
			if (G->TutQ > ATaktikiOyun::TUT_XEBER)
				for (const ATexnika *T : ATexnika::Hami(GetWorld()))
					if (T->Teref == 1 && T->Sagdir() && FVector::Dist2D(T->GetActorLocation(), G->HedefYeri(I)) < (Hd.R + 40) * METR) Dunyada(T->GetActorLocation() + FVector(0, 0, 320), Qirmizi, T->Ad);
		} else if (Hd.Nov == EHedef::NISANLA || Hd.Nov == EHedef::TEXNIKA) {
			Y = QurguSiyahisi(G, Y);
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
		if (E && (E->Sagdir() || G->Deste.Num() < 6)) L.Add(E); // ehtiyat dəstə gələndən sonra həlak olanlar siyahını uzatmır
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
	Qutu(W - 292, H - 150, 250, 2, Sol(Ag, .25));
	Yaz(FString::FromInt(O->Patronda()), W - 292, H - 144, 44, O->Patronda() <= 5 ? Qirmizi : Ag, 0, true);
	Yaz(FString::Printf(TEXT("/ %d %s"), O->Ehtiyat(), O->Silah.EhtiyatAd()), W - (O->Patronda() > 99 ? 190 : 212), H - 122, 18, O->Ehtiyat() ? Boz : Qirmizi);
	Yaz(FString::Printf(TEXT("%s%s"), O->Silah.Ad, O->bSus && O->Silah.SusOlar() && !O->Silah.tapanca ? TEXT("  səsboğucu") : TEXT("")), W - 292, H - 88, 16, Ag);
	Yaz(O->RejimAd(), W - 42, H - 88, 15, Boz, 2);
	Yaz(FString::Printf(TEXT("qumbara %d    tüstü %d    yük %d"), O->Qumbara, O->Tustu, O->YukSay), W - 292, H - 62, 14, Boz);
	const ATaktikiOyun *G = ATaktikiOyun::Al(this);
	const bool bHv = IsValid(O->Dron) && !O->Dron->bDusdu;
	FString Ch = bHv ? FString::Printf(TEXT("[V] dron havada, %d%%"), int32(O->Dron->Batareya / ADron::BATAREYA * 100)) : FString::Printf(TEXT("[V] dron %d"), O->DronSay);
	if (const AQosun *Q = AQosun::Al(this)) {
		FString Ds;
		for (int32 I = 0; I < AQosun::D_SAY; I++)
			if (Q->Say(I)) Ds += FString::Printf(TEXT("%s%s %d"), Ds.IsEmpty() ? TEXT("") : TEXT(", "), AQosun::DestekAd(I), Q->Say(I));
		Yaz(TEXT("[N] dəstək: ") + (Ds.IsEmpty() ? FString(TEXT("yoxdur")) : Ds), W - 42, H - 174, 14, Boz, 2);
	} else if (G->S->Topcu) Ch += FString::Printf(TEXT("    [N] topçu %d"), G->TopcuSay);
	Yaz(Ch, W - 292, H - 42, 14, bHv ? Yasil : Boz);
	if (O->Qoyulan()) Yaz(FString::Printf(TEXT("[B]  partlat: %d yük"), O->Qoyulan()), W - 292, H - (AQosun::Al(this) ? 202 : 180), 16, Kehreba, 0, true);
	// nişan hesablayıcısı: məsafə özü ölçülür, güllə xaçın göstərdiyi yerə düşür
	const double Ms = O->Mesafe() >= 0 ? O->Mesafe() : O->Optikada() && O->NisRejim != AOyuncu::N_EL ? FMath::Max(O->Nq.M, 0.0) : -1;
	if (Ms >= 0) Yaz(Ms > 0 ? FString::Printf(TEXT("%.0f m"), Ms) : FString(TEXT("---")), W * .5 + 70, H * .5 + 274, 20, Yasil, 0, true);
	if (O->NisanK() > .5 && O->NisRejim == AOyuncu::N_EL) {
		const FVector Kl = O->GetActorRotation().UnrotateVector(Balistika::Kulek);
		Yaz(FString::Printf(TEXT("sıfır %d m"), O->SifirM()), W * .5 + 70, H * .5 + 300, 16, Yasil);
		Yaz(FString::Printf(TEXT("külək %s %.1f m/s"), Kl.Y > 0 ? TEXT("soldan") : TEXT("sağdan"), FMath::Abs(Kl.Y)), W * .5 + 70, H * .5 + 322, 15, Yasil);
	}
	if (FVector P; O->QabaqYeri(P)) { // gedən hədəfin qabağı
		const FVector E = Canvas->Project(P);
		Cevre(E.X, E.Y, 7 * K, 2 * K, Kehreba, 16);
	}
	(void)X;
}

void ATaktikiHud::Veziyyet(const AOyuncu *O) {
	static const TCHAR *DR[3] = { TEXT("ayaq üstə"), TEXT("çömbəlib"), TEXT("uzanıb") };
	const double Qan = FMath::Clamp((O->Beden.Qan - 2.5) / 2.5, 0.0, 1.0), Gc = 1 - O->Yorgun;
	Yaz(DR[O->Durus], 48, H - 60, 16, Boz);
	FString Ch = O->Istilik() ? TEXT("istilik kamerası") : (O->Cihaz() ? TEXT("gecə görmə") : TEXT(""));
	if (O->Lazer()) Ch += (Ch.IsEmpty() ? TEXT("") : TEXT(", ")) + FString(O->LzNov == 2 ? TEXT("infraqırmızı lazer") : TEXT("lazer"));
	Yaz(Ch, 140, H - 60, 15, Yasil);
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

void ATaktikiHud::YaraYaz(const AOyuncu *O) {
	const FBeden &B = O->Beden;
	if (B.bHussuz) {
		const double Y = H * .40, N = FMath::Max(B.AyilT, 0.0);
		Yaz(TEXT("Huşunu itirdin"), W * .5, Y, 44, Ag, 1, true);
		const TCHAR *S = B.Qan > 3.1 ? TEXT("Başına zərbə dəyib, özünə gəlirsən") : B.bKomek ? TEXT("Yoldaşın yaranı sarıyır") : TEXT("Çox qan itirmisən, yaxında kömək edən yoxdur");
		Yaz(S, W * .5, Y + 62, 20, B.Qan > 3.1 || B.bKomek ? Yasil : Qirmizi, 1);
		Qutu(W * .5 - 130, Y + 102, 260, 5, FLinearColor(1, 1, 1, .15f));
		Qutu(W * .5 - 130, Y + 102, 260 * FMath::Clamp(1 - N / FBeden::HUS_T, 0.0, 1.0), 5, Ag);
		return;
	}
	const double Y = H * .735;
	FString Yr;
	double Ax = 0;
	TArray<EHisse> Gorulen;
	for (const FYara &X : B.Yaralar)
		if (!X.bSarildi) {
			Ax += X.Axin;
			if (!Gorulen.Contains(X.Hisse)) Gorulen.Add(X.Hisse), Yr += (Yr.IsEmpty() ? TEXT("") : TEXT(", ")) + FString(FBeden::HisseAdi(X.Hisse));
		}
	const bool bAyaq = B.Ayaq < .7;
	if (!Yr.IsEmpty()) {
		Yaz(O->SariT > 0 ? TEXT("Yaranı sarıyırsan, buraxma") : TEXT("[H]  basılı saxla: yaranı sar"), W * .5, Y, 22, Ag, 1, true);
		if (O->SariT > 0) {
			Qutu(W * .5 - 110, Y + 36, 220, 5, FLinearColor(0, 0, 0, .5f));
			Qutu(W * .5 - 110, Y + 36, 220 * FMath::Min(O->SariT / 3.5, 1.0), 5, Kehreba);
		} else {
			Yaz(Ax > .6 || B.Qan < 3.6 ? FString::Printf(TEXT("Yaralısan (%s), qan itirirsən"), *Yr) : bAyaq ? FString::Printf(TEXT("Yaralısan (%s), sarımasan qaça bilməyəcəksən"), *Yr) : FString::Printf(TEXT("Yaralısan (%s)"), *Yr), W * .5, Y + 32, 18, Ax > .6 || B.Qan < 3.6 ? Qirmizi : Kehreba, 1);
		}
	} else if (bAyaq) {
		Yaz(TEXT("Ayağın sağalır, bir azdan qaça biləcəksən"), W * .5, Y + 32, 18, Kehreba, 1);
	}
}

void ATaktikiHud::Merkez(const ATaktikiOyun *G, const AOyuncu *O) {
	const double Cx = Canvas->ClipX * .5, Cy = Canvas->ClipY * .5, T = GetWorld()->GetTimeSeconds();
	// nöqtə silahın həqiqi istiqamətindədir: güllə ora gedir
	const FVector Ny = PlayerOwner->PlayerCameraManager->GetCameraLocation() + O->NisanXetti() * 10000, Ne = O->Minik ? FVector(Cx, Cy, 0) : Canvas->Project(Ny);
	auto Nk = [&](double R, const FLinearColor &C) { Qutu(Ne.X / K - R, Ne.Y / K - R, R * 2, R * 2, C); };
	if (!O->Doldurur()) {
		if (O->Optikada()) Retikul(Cx, Cy);
		else if (O->NisanK() > .85 && O->Silah.Optik == EOptik::Kolimator) Nk(3.4, FLinearColor(1, .05f, .03f, .25f)), Nk(1.9, FLinearColor(1, .10f, .05f, 1));
		else if (O->NisanK() < .2 && !O->Minik) Nk(1.5, FLinearColor(1, 1, 1, .6f));
	}
	if (T - O->DeyT < .22)
		for (int32 I = 0; I < 4; I++) {
			const double Sx = I & 1 ? 1 : -1, Sy = I & 2 ? 1 : -1;
			Xett(Cx + Sx * 7 * K, Cy + Sy * 7 * K, Cx + Sx * 15 * K, Cy + Sy * 15 * K, 2 * K, O->bOldurdu ? Qirmizi : O->bZirehe ? Kehreba : Ag);
		}
	if (T - O->DeyT < .9 && O->bZirehe) Yaz(TEXT("zireh"), W * .5 + 22, H * .5 - 34, 15, Sol(Kehreba, FMath::Min(1.0, (.9 - T + O->DeyT) * 3)), 0, true);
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

/// Dronun görüntüsünün üstündəki məlumat
void ATaktikiHud::DronEkrani(const AOyuncu *O) {
	const ADron *D = O->Dron;
	const double Cx = Canvas->ClipX * .5, Cy = Canvas->ClipY * .5, T = GetWorld()->GetTimeSeconds();
	const FLinearColor C = Sol(Ag, .85);
	// künclər və mərkəz
	for (int32 I = 0; I < 4; I++) {
		const double Sx = I & 1 ? 1 : -1, Sy = I & 2 ? 1 : -1, X = Cx + Sx * Canvas->ClipX * .40, Y = Cy + Sy * Canvas->ClipY * (I & 2 ? .36 : .30), U = 42 * K; // yuxarıda tapşırıq siyahısına yer qalır
		Xett(X, Y, X - Sx * U, Y, 2 * K, C);
		Xett(X, Y, X, Y - Sy * U, 2 * K, C);
		Xett(Cx + (I < 2 ? (I ? 1 : -1) * 8 : 0) * K, Cy + (I < 2 ? 0 : (I == 3 ? 1 : -1) * 8) * K, Cx + (I < 2 ? (I ? 1 : -1) * 26 : 0) * K, Cy + (I < 2 ? 0 : (I == 3 ? 1 : -1) * 26) * K, 2 * K, C);
	}
	// atılan qumbaranın düşəcəyi yer
	if (FVector P; D->Qumbara > 0 && D->DusmeYeri(P)) {
		const FVector E = Canvas->Project(P);
		const APlayerCameraManager *Km = PlayerOwner->PlayerCameraManager;
		if (FVector::DotProduct((P - Km->GetCameraLocation()).GetSafeNormal(), Km->GetCameraRotation().Vector()) > .1) {
			const double M = FVector::Dist(P, Km->GetCameraLocation()) / METR, R = FMath::Max(10 * K, 5 / M * Canvas->ClipX * .5 / FMath::Tan(FMath::DegreesToRadians(Km->GetFOVAngle() * .5))); // 5 m: öldürücü sahə
			for (int32 I = 0; I < 32; I++) {
				const double a = I * UE_DOUBLE_TWO_PI / 32, b = (I + 1) * UE_DOUBLE_TWO_PI / 32;
				Xett(E.X + FMath::Cos(a) * R, E.Y + FMath::Sin(a) * R, E.X + FMath::Cos(b) * R, E.Y + FMath::Sin(b) * R, 2 * K, Kehreba);
			}
			Xett(E.X - 4 * K, E.Y, E.X + 4 * K, E.Y, 2 * K, Kehreba);
			Xett(E.X, E.Y - 4 * K, E.X, E.Y + 4 * K, 2 * K, Kehreba);
		}
	}
	const double X0 = W * .10 + 14, X1 = W * .90 - 14, Y0 = H * .20 + 16, Y1 = H * .86 - 16;
	if (FMath::Fmod(T, 1.2) < .7) Qutu(X0, Y0 + 6, 10, 10, Qirmizi);
	Yaz(FString::Printf(TEXT("DRON   %s   ×%.1f"), O->Istilik() ? TEXT("istilik") : TEXT("gündüz kamerası"), D->Boyutme()), X0 + 18, Y0, 17, Ag, 0, true);
	Yaz(D->NisanM > 0 ? FString::Printf(TEXT("%.0f m"), D->NisanM) : FString(TEXT("---")), W * .5 + 34, H * .5 + 12, 16, Ag);
	// sağda batareya və rabitə
	const int32 Bt = FMath::Max(0, int32(D->Batareya));
	Yaz(FString::Printf(TEXT("batareya  %d:%02d"), Bt / 60, Bt % 60), X1, Y0, 16, Bt < 90 ? Qirmizi : Ag, 2);
	Yaz(TEXT("rabitə"), X1 - 56, Y0 + 26, 16, D->Keyf < .3 ? Qirmizi : Ag, 2);
	for (int32 I = 0; I < 5; I++) Qutu(X1 - 44 + I * 9, Y0 + 42 - 3 * I, 6, 5 + 3 * I, D->Keyf * 5 > I + .1 ? (D->Keyf < .3 ? Qirmizi : Yasil) : Sol(Boz, .3));
	// solda uçuş
	Yaz(FString::Printf(TEXT("hündürlük  %.0f m"), D->Hund()), X0, Y1 - 74, 16, Ag);
	Yaz(FString::Printf(TEXT("sürət  %.0f km/saat"), D->V.Size() * 3.6), X0, Y1 - 50, 16, Ag);
	Yaz(FString::Printf(TEXT("səndən  %.0f m"), FVector::Dist(D->GetActorLocation(), O->GetActorLocation()) / METR), X0, Y1 - 26, 16, Ag);
	Yaz(FString::Printf(TEXT("qumbara  %d"), D->Qumbara), X1, Y1 - 50, 18, D->Qumbara ? Kehreba : Boz, 2, true);
	Yaz(D->Gorunen ? FString::Printf(TEXT("seçilən düşmən: %d"), D->Gorunen) : FString(), X1, Y1 - 26, 16, Qirmizi, 2);
	if (D->bEvde) Yaz(TEXT("QAYIDIR"), W * .5, Y0 + 4, 22, Kehreba, 1, true);
	else if (D->Keyf < .3) Yaz(TEXT("RABİTƏ ZƏİFDİR, GERİ ÇƏKİL"), W * .5, Y0 + 4, 20, Qirmizi, 1, true);
	Yaz(FString(TEXT("WASD uçuş   Boşluq / Ctrl hündürlük   təkər yaxınlaşdır   sol düymə qumbara   J istilik   ")) + (ATaktikiOyun::Al(this)->S->Topcu ? TEXT("N topçu   ") : TEXT("")) + TEXT("V özünə qayıt   G dronu qaytar"), W * .5, H - 40, 15, Boz, 1);
}

void ATaktikiHud::Cevre(double X, double Y, double R, double En, const FLinearColor &C, int32 N) {
	for (int32 I = 0; I < N; I++) {
		const double a = I * UE_DOUBLE_TWO_PI / N, b = (I + 1) * UE_DOUBLE_TWO_PI / N;
		Xett(X + FMath::Cos(a) * R, Y + FMath::Sin(a) * R, X + FMath::Cos(b) * R, Y + FMath::Sin(b) * R, En, C);
	}
}

void ATaktikiHud::TexnikaEkrani(const AOyuncu *O, const ATexnika *T) {
	const double Cx = Canvas->ClipX * .5, Cy = Canvas->ClipY * .5;
	const APlayerCameraManager *Km = PlayerOwner->PlayerCameraManager;
	const double Mil = Cx / FMath::Tan(FMath::DegreesToRadians(Km->GetFOVAngle() * .5)) * .001;
	const bool bHz = T->LuleXeta() < .003;
	const FLinearColor Rn = T->bNisangah ? FLinearColor(1, .24f, .10f, .95f) : Ag;
	if (T->bNisangah) {
		const double R = Canvas->ClipY * .46;
		FLinearColor Qr(0, 0, 0, .93f);
		// optikanın dairəsindən kənar qaralır
		const int32 N = 180;
		for (int32 I = 0; I < N; I++) {
			const double Y0 = Canvas->ClipY * I / N, Y1 = Canvas->ClipY * (I + 1) / N, Dy = FMath::Abs((Y0 + Y1) * .5 - Cy), X = Dy < R ? FMath::Sqrt(R * R - Dy * Dy) : 0;
			Qutu(0, Y0 / K, (Cx - X) / K, (Y1 - Y0) / K + .6, Qr);
			Qutu((Cx + X) / K, Y0 / K, (Canvas->ClipX - Cx - X) / K, (Y1 - Y0) / K + .6, Qr);
		}
		Cevre(Cx, Cy, R, 5 * K, FLinearColor(0, 0, 0, 1), 72);
		for (int32 S = -1; S <= 1; S += 2) { // yan tutma bölgüləri
			Xett(Cx + S * 26 * K, Cy, Cx + S * 150 * K, Cy, 2 * K, Rn);
			for (int32 I = 1; I <= 4; I++)
				if (const double X = I * 4 * Mil; X > 30 * K && X < R * .8) Xett(Cx + S * X, Cy - 7 * K, Cx + S * X, Cy + 7 * K, 2 * K, Rn);
		}
		for (int32 I = 0; I < 2; I++) Xett(Cx, Cy, Cx + (I ? 14 : -14) * K, Cy + 20 * K, 2.5 * K, Rn);
		Xett(Cx, Cy + 34 * K, Cx, Cy + 110 * K, 2 * K, Rn);
		Yaz(FString::Printf(TEXT("×%.1f"), T->Boyutme), W * .5 + 150, H * .5 + 190, 18, Yasil);
	} else {
		Cevre(Cx, Cy, 11 * K, 2 * K, Rn, 24);
		Qutu(W * .5 - 1.5, H * .5 - 1.5, 3, 3, Rn);
	}
	// lülənin həqiqi istiqaməti: qüllə fırlananda nişandan geri qalır
	const FVector Lu = T->LuleUcu() + T->LuleYonu() * FMath::Max(T->NisanM, 30.0) * METR;
	if (FVector::DotProduct((Lu - Km->GetCameraLocation()).GetSafeNormal(), Km->GetCameraRotation().Vector()) > .2 && !T->bSilahsiz) {
		const FVector E = Canvas->Project(Lu);
		const FLinearColor C = bHz ? Yasil : Kehreba;
		for (int32 I = 0; I < 4; I++) {
			const double Sx = I & 1 ? 1 : -1, Sy = I & 2 ? 1 : -1;
			Xett(E.X + Sx * 20 * K, E.Y + Sy * 12 * K, E.X + Sx * 20 * K, E.Y + Sy * 20 * K, 2 * K, C);
			Xett(E.X + Sx * 20 * K, E.Y + Sy * 20 * K, E.X + Sx * 12 * K, E.Y + Sy * 20 * K, 2 * K, C);
		}
	}
	Yaz(T->NisanM < 3900 ? FString::Printf(TEXT("%.0f m"), T->NisanM) : FString(TEXT("---")), W * .5 + 150, H * .5 + 160, 20, Yasil, 0, true);
	// sursat
	double Y = H - 92 - 30 * T->Srs.Num();
	Qutu(W - 346, Y - 52, 310, 30 * T->Srs.Num() + 122, FLinearColor(0, 0, 0, .40f));
	Yaz(T->Ad, W - 330, Y - 42, 19, Ag, 0, true);
	for (int32 I = 0; I < T->Srs.Num(); I++, Y += 30) {
		const bool b = I == T->Sc;
		if (b) Qutu(W - 340, Y - 2, 298, 28, FLinearColor(1, 1, 1, .09f));
		Yaz(FString::Printf(TEXT("[%d]"), I + 1), W - 330, Y + 2, 15, b ? Kehreba : Boz);
		Yaz(T->Srs[I].Ad, W - 296, Y + 1, 16, b ? Ag : Boz, 0, b);
		Yaz(FString::FromInt(T->Srs[I].Say), W - 52, Y + 1, 17, T->Srs[I].Say ? (b ? Ag : Boz) : Qirmizi, 2, b);
	}
	if (T->Srs.Num()) {
		const double Ms = FMath::Max(T->Srs[T->Sc].Doldur * .9, .01), A = FMath::Clamp(1 - T->DolT / Ms, 0.0, 1.0);
		Qutu(W - 330, Y + 4, 278, 5, FLinearColor(0, 0, 0, .6f));
		Qutu(W - 330, Y + 4, 278 * A, 5, A >= 1 ? Yasil : Kehreba);
		Yaz(T->bSilahsiz ? TEXT("silah sıradan çıxıb") : T->Srs[T->Sc].Say <= 0 ? TEXT("sursat qurtarıb") : A >= 1 ? TEXT("hazırdır") : TEXT("doldurulur"), W - 330, Y + 14, 15, T->bSilahsiz || T->Srs[T->Sc].Say <= 0 ? Qirmizi : A >= 1 ? Yasil : Kehreba);
		Yaz(FString::Printf(TEXT("[E] pulemyot   [G] tüstü %d"), T->TustuSay), W - 52, Y + 14, 14, Boz, 2);
	}
	// gövdə və qüllənin istiqaməti
	const double Qx = 118, Qy = H - 118, Yn = FMath::DegreesToRadians(T->GetActorRotation().Yaw - Km->GetCameraRotation().Yaw - 90), Qn = Yn + FMath::DegreesToRadians(T->QulleYaw());
	auto Dn = [&](double X, double Yy, double B) { return FVector2D(Qx + X * FMath::Cos(B) - Yy * FMath::Sin(B), Qy + X * FMath::Sin(B) + Yy * FMath::Cos(B)) * K; };
	const FLinearColor Zd = T->Can > .7 ? Yasil : T->Can > .35 ? Kehreba : Qirmizi;
	auto X2 = [&](const FVector2D &a, const FVector2D &b, double E, const FLinearColor &C) { Xett(a.X, a.Y, b.X, b.Y, E * K, C); };
	Qutu(38, H - 200, 380, 164, FLinearColor(0, 0, 0, .40f));
	const double U = 46, Ee = 24;
	X2(Dn(U, -Ee, Yn), Dn(U, Ee, Yn), 4, Zd), X2(Dn(-U, -Ee, Yn), Dn(-U, Ee, Yn), 2, Zd);
	const FLinearColor Tr = T->bDayanib ? Qirmizi : Zd;
	X2(Dn(-U, -Ee, Yn), Dn(U, -Ee, Yn), 5, Tr), X2(Dn(-U, Ee, Yn), Dn(U, Ee, Yn), 5, Tr);
	Cevre(Qx * K, Qy * K, 15 * K, 3 * K, T->bSilahsiz ? Qirmizi : Ag, 20);
	X2(Dn(15, 0, Qn), Dn(62, 0, Qn), 4, T->bSilahsiz ? Qirmizi : Ag);
	Yaz(FString::Printf(TEXT("%.0f"), FMath::Abs(T->V) * 3.6), 206, H - 190, 40, Ag, 0, true);
	Yaz(TEXT("km/saat"), 206 + (FMath::Abs(T->V) * 3.6 >= 9.5 ? 56 : 32), H - 168, 15, Boz);
	Yaz(FString::Printf(TEXT("gövdə %d%%"), int32(FMath::CeilToInt(T->Can * 100))), 206, H - 134, 16, Zd);
	Yaz(T->bDayanib ? TEXT("hərəkət hissəsi vurulub") : TEXT("hərəkət hissəsi sazdır"), 206, H - 110, 15, T->bDayanib ? Qirmizi : Boz);
	Yaz(FString(TEXT("[F] düş")) + (T->IcindeSay() ? FString::Printf(TEXT("   dəstə içəridə: %d"), T->IcindeSay()) : FString()), 206, H - 84, 15, Boz);
	Yaz(O->Istilik() ? TEXT("istilik kamerası") : TEXT("[J] istilik kamerası"), 206, H - 62, 14, O->Istilik() ? Yasil : Boz);
}

void ATaktikiHud::HavaEkrani(const AOyuncu *O, const AHava *M) {
	const double Sn = M->CatmaT(), T = GetWorld()->GetTimeSeconds();
	Qutu(W * .5 - 300, H - 236, 600, 128, FLinearColor(0, 0, 0, .42f));
	const bool bAt = M->Is == AHava::ATIL;
	if (M->bYerde) Yaz(TEXT("YERDƏSƏN.  [F]  düş"), W * .5, H - 222, 30, Yasil, 1, true);
	else if (bAt && M->bYasil) Yaz(TEXT("YAŞIL İŞIQ!  [F]  atıl"), W * .5, H - 222, 30, FMath::Fmod(T, .6) < .4 ? Yasil : Ag, 1, true);
	else Yaz(FString::Printf(TEXT("%s: %.0f s"), bAt ? TEXT("Atılmaya qalıb") : TEXT("Enişə qalıb"), FMath::Max(Sn, 0.0)), W * .5, H - 220, 26, Sn < 10 ? Kehreba : Ag, 1, true);
	Yaz(FString::Printf(TEXT("hündürlük %.0f m      sürət %.0f km/saat      içəridə %d nəfər"), M->YerdenHund(), M->V.Size() * 3.6, M->Icinde.Num() + 1), W * .5, H - 174, 17, Boz, 1);
	Yaz(FString::Printf(TEXT("helikopter %d%%      siçan: ətrafa bax      M: xəritə      N: dəstək"), int32(FMath::CeilToInt(M->Can * 100))), W * .5, H - 144, 15, M->Can < .5 ? Qirmizi : Boz, 1);
	(void)O;
}

void ATaktikiHud::DestekEkrani(const ATaktikiOyun *G, const AOyuncu *O) {
	const AQosun *Q = AQosun::Al(this);
	if (!Q || O->TopcuT <= 0) return;
	constexpr int32 N = AQosun::D_SAY;
	const double En = 1240, X0 = W * .5 - En * .5, Y0 = H * .68, Xn = (En - 24) / N;
	static const TCHAR *Iz[N] = { TEXT("sınaq, 6 mərmi"), TEXT("2 bomba, 30 s"), TEXT("dəqiq bomba"), TEXT("cütlük, raket"), TEXT("20 raket, sahə"), TEXT("sınaq, 9 mina"), TEXT("12 alov raketi") };
	// zərbənin sahəsi yerdə, öz adamlarımıza qədər məsafə
	const double R = AQosun::DestekR(Q->Secilen), Mn = AQosun::DestekMin(Q->Secilen);
	double M = 1e9;
	UZerbeSistemi::YaxinDost(GetWorld(), 0, O->TopcuP / METR, 600, &M);
	const bool bOlmaz = M < Mn, bTeh = M < R, bYan = FMath::Fmod(GetWorld()->GetTimeSeconds(), .5) < .32;
	YerCevre(CevreQur(FVector2D(O->TopcuP.X, O->TopcuP.Y) / METR, R, 48), 2.5, bTeh ? Sol(Qirmizi, bYan ? .95 : .4) : Kehreba);
	Qutu(X0, Y0, En, 146, FLinearColor(0, 0, 0, .58f));
	for (int32 I = 0; I < N; I++) {
		const double X = X0 + 12 + I * Xn;
		const bool b = I == Q->Secilen;
		const int32 Sy = Q->Say(I);
		if (b) Qutu(X, Y0 + 10, Xn - 8, 64, FLinearColor(1, .56f, .13f, .20f));
		Yaz(FString::Printf(TEXT("[%d] %s"), I + 1, AQosun::DestekAd(I)), X + 10, Y0 + 16, 18, Sy ? (b ? Kehreba : Ag) : Sol(Boz, .5), 0, b);
		Yaz(Sy ? FString::Printf(TEXT("%s   ×%d"), Iz[I], Sy) : FString(TEXT("yoxdur")), X + 10, Y0 + 44, 14, Sy ? Boz : Sol(Boz, .5));
	}
	const double Uz = FVector2D::Distance(FVector2D(O->TopcuP.X, O->TopcuP.Y), FVector2D(O->Minik ? O->Minik->GetActorLocation() : O->GetActorLocation())) / METR;
	Yaz(FString::Printf(TEXT("Hədəfə %.0f m.   [N] təsdiq   (%.0f s)"), Uz, O->TopcuT), W * .5, Y0 + 84, 17, Ag, 1, true);
	if (bOlmaz) Yaz(FString::Printf(TEXT("Bu hədəfə olmaz: bizimkilər %.0f m-dədir, ən azı %.0f m lazımdır"), M, Mn), W * .5, Y0 + 113, 17, Qirmizi, 1, true);
	else if (O->bYaxinT) Yaz(FString::Printf(TEXT("TƏHLÜKƏLİ YAXIN: bizimkilər %.0f m-dədir. Yenə də atəş üçün [N]"), M), W * .5, Y0 + 113, 18, bYan ? Qirmizi : Ag, 1, true);
	else if (bTeh) Yaz(FString::Printf(TEXT("Bizimkilər %.0f m-dədir: zərbə dalğası çatacaq"), M), W * .5, Y0 + 113, 17, Kehreba, 1, true);
	else Yaz(M < 590 ? FString::Printf(TEXT("Ən yaxın adamımız %.0f m-dədir, təhlükəsizdir"), M) : FString(TEXT("Yaxında öz adamımız yoxdur")), W * .5, Y0 + 113, 15, Yasil, 1);
	(void)G;
}

/// M: hava şəkli, öz qüvvələrimiz, vəzifə, dronun tapdığı düşmənlər
void ATaktikiHud::Xerite(const ATaktikiOyun *G, const AOyuncu *O) {
	const double B = 860, X0 = W * .5 - B * .5, Y0 = H * .5 - B * .5 + 18, T = GetWorld()->GetTimeSeconds();
	Qutu(0, 0, W, H, FLinearColor(0, 0, 0, .45f));
	Qutu(X0 - 14, Y0 - 48, B + 28, B + 92, FLinearColor(.012f, .016f, .015f, .94f));
	Yaz(FString::Printf(TEXT("%s.  Taktiki xəritə"), G->S->Ad), X0, Y0 - 38, 20, Ag, 0, true);
	static TWeakObjectPtr<UTexture2D> Tx;
	static FString TxAd;
	const FString A = FString::Printf(TEXT("plan_%s"), G->S->Xerite);
	if (!G->PlanRt && (!Tx.IsValid() || TxAd != A)) Tx = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/Tekstur/%s.%s"), *A, *A)), TxAd = A;
	if (G->PlanRt && G->PlanRt->GetResource()) { // Qarabağda şəkil döyüşün əvvəlində yuxarıdan çəkilir
		FCanvasTileItem I(FVector2D(X0 * K, Y0 * K), G->PlanRt->GetResource(), FVector2D(B * K, B * K), FLinearColor(.95f, .97f, .95f));
		I.BlendMode = SE_BLEND_Opaque;
		Canvas->DrawItem(I);
	} else if (Tx.IsValid() && Tx->GetResource()) {
		Tx->SetForceMipLevelsToBeResident(4);
		FCanvasTileItem I(FVector2D(X0 * K, Y0 * K), Tx->GetResource(), FVector2D(B * K, B * K), FLinearColor(.82f, .84f, .82f));
		I.BlendMode = SE_BLEND_Opaque;
		Canvas->DrawItem(I);
	}
	const double M = Ssenariler::PlanYeri(G->S->Xerite).Z;
	const double Tr = M > 700 ? 100 : 50;
	for (double Q = Tr; Q < M; Q += Tr) { // 50 və ya 100 m-lik tor
		Qutu(X0 + Q / M * B, Y0, 1, B, FLinearColor(0, 0, 0, .28f));
		Qutu(X0, Y0 + Q / M * B, B, 1, FLinearColor(0, 0, 0, .28f));
	}
	auto N = [&](const FVector &P) { const FVector2D U = G->XeriteNoqtesi(P); return FVector2D(X0 + FMath::Clamp(U.X, 0.0, 1.0) * B, Y0 + FMath::Clamp(U.Y, 0.0, 1.0) * B); };
	auto X = [&](const FVector2D &a, const FVector2D &b, double E, const FLinearColor &C) { Xett(a.X * K, a.Y * K, b.X * K, b.Y * K, E * K, C); };
	auto Ox = [&](const FVector &P, double Yaw, double R, const FLinearColor &C) { // istiqaməti göstərən ox
		const FVector2D c = N(P), f = FVector2D(FMath::Cos(FMath::DegreesToRadians(Yaw)), FMath::Sin(FMath::DegreesToRadians(Yaw))), y(-f.Y, f.X);
		const FVector2D U = c + f * R, L = c - f * R * .7 + y * R * .6, S = c - f * R * .7 - y * R * .6;
		X(U, L, 3, C), X(L, c - f * R * .3, 3, C), X(c - f * R * .3, S, 3, C), X(S, U, 3, C);
	};
	auto Romb = [&](const FVector2D &c, double R, const FLinearColor &C) {
		const FVector2D a(c.X, c.Y - R), b(c.X + R, c.Y), d(c.X, c.Y + R), e(c.X - R, c.Y);
		X(a, b, 3, C), X(b, d, 3, C), X(d, e, 3, C), X(e, a, 3, C);
	};
	auto Halqa = [&](const FVector2D &c, double R, const FLinearColor &C) {
		for (int32 I = 0; I < 28; I++) {
			const double a = I * UE_DOUBLE_TWO_PI / 28, b = (I + 1) * UE_DOUBLE_TWO_PI / 28;
			X(c + FVector2D(FMath::Cos(a), FMath::Sin(a)) * R, c + FVector2D(FMath::Cos(b), FMath::Sin(b)) * R, 2, C);
		}
	};
	for (int32 I = 0; I < G->Hh.Num(); I++) {
		if (G->Hh[I].bBitdi || G->S->Hedefler[I].Merhele != G->Merhele || (G->S->Hedefler[I].Nov == EHedef::TEMIZLE && G->Hh.Num() > 1)) continue;
		const FVector2D c = N(G->HedefYeri(I));
		Romb(c, 10, Kehreba);
		Yaz(G->S->Hedefler[I].Metn, c.X + 15, c.Y - 9, 14, Kehreba);
	}
	if (const AQosun *Qs = AQosun::Al(this)) { // plan və texnika
		const FEmr &Em = Qs->Emr();
		auto Yr = [&](const FVector2D &P) { const FVector2D L = Qs->Yerli(P); return N(FVector(L.X, L.Y, 0) * METR); };
		for (const FQuvve &Q : Em.Biz)
			for (int32 I = 1; I < Q.Yol.Num(); I++)
				if (I % 2) X(Yr(Q.Yol[I - 1]), Yr(Q.Yol[I]), 2, Sol(Mavi, .7));
		for (const FDusmenQ &Q : Em.Dus) // kəşfiyyatın döyüşdən əvvəlki məlumatı
			if (Q.bBelli && Q.Nov < EDusmen::TANK) Romb(Yr(Q.P), 5, Sol(Qirmizi, .45));
		for (const ATexnika *Q : ATexnika::Hami(GetWorld())) {
			if ((Q->Teref && !Q->bBelli) || Q->bBatareya) continue;
			const FVector2D c = N(Q->GetActorLocation());
			const FLinearColor C = Q->bDagildi ? Sol(Boz, .6) : Q->Teref ? Qirmizi : Yasil;
			X(c + FVector2D(-10, -6), c + FVector2D(10, -6), 3, C), X(c + FVector2D(10, -6), c + FVector2D(10, 6), 3, C), X(c + FVector2D(10, 6), c + FVector2D(-10, 6), 3, C), X(c + FVector2D(-10, 6), c + FVector2D(-10, -6), 3, C);
			if (Q->bDagildi) X(c + FVector2D(-10, -6), c + FVector2D(10, 6), 2, C), X(c + FVector2D(-10, 6), c + FVector2D(10, -6), 2, C);
			else Yaz(Q->Ad.Left(18), c.X + 14, c.Y - 8, 12, C);
		}
		for (const AHava *Q : AHava::Hami(GetWorld())) {
			if (!Q->Sagdir()) continue;
			const FVector2D c = N(Q->GetActorLocation());
			Halqa(c, 9, Q->Teref ? Qirmizi : Mavi);
			Ox(Q->GetActorLocation(), Q->GetActorRotation().Yaw, 7, Q->Teref ? Qirmizi : Mavi);
			Yaz(Q->Ad, c.X + 13, c.Y - 8, 12, Q->Teref ? Qirmizi : Mavi);
		}
	}
	for (const auto &Q : G->Kesf)
		if (const ACanli *C = Q.Key.Get(); C && C->Sagdir()) {
			const double Ys = T - Q.Value.T;
			if (Ys > 180) continue; // xəritədə köhnə məlumat da solğun qalır
			const FVector2D c = N(Q.Value.P);
			const FLinearColor R = Sol(Qirmizi, FMath::Clamp(1 - Ys / 180, .3, 1.0));
			Qutu(c.X - 5, c.Y - 5, 10, 10, R);
			Romb(c, 9, R);
		}
	for (const ACanli *C : ACanli::Hami(GetWorld())) {
		const AEsger *E = Cast<AEsger>(C);
		if (C == O || C->Teref != O->Teref || !C->Sagdir() || (E && E->bGirov && !E->bAzad)) continue;
		Ox(C->GetActorLocation(), C->GetActorRotation().Yaw, 9, Yasil);
		const FVector2D c = N(C->GetActorLocation());
		Yaz(C->Ad.Left(10), c.X + 11, c.Y - 8, 12, Yasil);
	}
	if (IsValid(O->Dron) && !O->Dron->bDusdu) {
		const FVector2D c = N(O->Dron->GetActorLocation());
		Halqa(c, 8, Mavi);
		Ox(O->Dron->GetActorLocation(), O->Dron->GetActorRotation().Yaw, 6, Mavi);
		Yaz(TEXT("dron"), c.X + 12, c.Y - 8, 12, Mavi);
	}
	if (const UZerbeSistemi *Zs = UZerbeSistemi::Al(this)) // gözlənilən zərbələr
		for (const FZerbe &Z : Zs->Hami()) {
			if (!Z.Bilinir()) continue;
			const FVector2D c = N(Z.P * METR);
			const FLinearColor C = Z.T < 10 ? Qirmizi : Kehreba;
			Halqa(c, Z.R / M * B, C);
			Yaz(FString::Printf(TEXT("%s %.0f s"), *Z.Ad, FMath::Max(Z.T, 0.0)), c.X, c.Y - 8, 13, C, 1, true);
		}
	if (O->bIsare) Romb(N(O->Isare), 8, Mavi), Yaz(TEXT("nişan"), N(O->Isare).X + 12, N(O->Isare).Y - 8, 12, Mavi);
	if (O->TopcuT > 0) Halqa(N(O->TopcuP), (AQosun::Al(this) ? AQosun::DestekR(AQosun::Al(this)->Secilen) : 95) / M * B, Kehreba), Halqa(N(O->TopcuP), 6, Kehreba);
	for (const auto &Q : G->Ucanlar) Halqa(N(Q.P), 4, Qirmizi);
	Ox(O->GetActorLocation(), O->GetActorRotation().Yaw, 13, Ag);
	// göstərici
	const FVector2D c(X0 + O->XrK.X * B, Y0 + O->XrK.Y * B);
	for (int32 I = 0; I < 2; I++) {
		X(c - (I ? FVector2D(18, 0) : FVector2D(0, 18)), c - (I ? FVector2D(5, 0) : FVector2D(0, 5)), 2, FLinearColor::White);
		X(c + (I ? FVector2D(5, 0) : FVector2D(0, 5)), c + (I ? FVector2D(18, 0) : FVector2D(0, 18)), 2, FLinearColor::White);
	}
	const double Uz = FVector2D::Distance(O->XrK, G->XeriteNoqtesi(O->GetActorLocation())) * M;
	Yaz(FString::Printf(TEXT("%.0f m"), Uz), c.X + 14, c.Y + 10, 14, Ag);
	Yaz(TEXT("Şm ▲"), X0 + B - 8, Y0 + 8, 15, Ag, 2, true);
	FString Kq = G->Deste.Num() ? TEXT("sol düymə: dəstə ora getsin     ") : TEXT("");
	Kq += TEXT("sağ düymə: öz nişanın     ");
	if (AQosun::Al(this)) Kq += TEXT("N: dəstək çağır     ");
	else if (G->S->Topcu) Kq += FString::Printf(TEXT("N: topçu atəşi (%d)     "), G->TopcuSay);
	Yaz(Kq + TEXT("M: bağla"), X0, Y0 + B + 14, 15, Boz);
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
		const bool bDr = O->Dronda();
		const ATexnika *Tx = Cast<ATexnika>(O->Minik);
		const AHava *Hv = Cast<AHava>(O->Minik);
		const ABolme *Bl = Cast<ABolme>(O->Minik), *Bs = ABolme::Al(this);
		if (O->DurbinK > .3 && !bDr && !O->Minik) DurbinEkrani(O);
		if (O->Sagdir() && !bDr && !O->Minik && O->DurbinK < .3) Merkez(G, O);
		Kompas(G);
		Hedefler(G);
		if (G->Sizma && !Bl) SizmaEkrani(G, O);
		if (!bDr && !O->Minik) Dostlar(G);
		if (Bl) {
			BolmeEkrani(O, Bl);
		} else if (Tx) {
			TexnikaEkrani(O, Tx);
		} else if (Hv) {
			HavaEkrani(O, Hv);
		} else if (bDr) {
			DronEkrani(O);
		} else if (O->Sagdir() || GetNetMode() == NM_Standalone) {
			Silah(O);
			Veziyyet(O);
			if (O->Sagdir()) YaraYaz(O);
		} else {
			Canlanma(G);
		}
		if (!bDr && !Bl) DestekEkrani(G, O);
		MiniXerite(G, O);
		ZerbeEkrani(G, O);
		if (Bs && Bs->bPanel) BolmeSecimi(Bs);
		if (O->Ds.Hal) { // paraşütlə enir
			const double Hn = O->YerdenHund();
			Yaz(FString::Printf(TEXT("%.0f m"), Hn), W * .5, H * .78, 34, Hn < 25 ? Kehreba : Ag, 1, true);
			Yaz(O->Ds.Hal == 1 ? TEXT("sərbəst düşmə") : TEXT("W A S D: günbəzi idarə et"), W * .5, H * .78 + 46, 16, Boz, 1);
		}
		// əməliyyatın adı ilk saniyələrdə
		if (G->Vaxt < 7 && !Bl) {
			const double A = FMath::Clamp(G->Vaxt / .8, 0.0, 1.0) * FMath::Clamp((7 - G->Vaxt) / 1.5, 0.0, 1.0);
			Yaz(G->S->Ad, W * .5, H * .22, 52, Sol(Ag, A), 1, true);
			Yaz(FString::Printf(TEXT("%s.  %s"), G->S->AltAd, G->S->Vaxt), W * .5, H * .22 + 64, 20, Sol(Kehreba, A), 1);
		}
	}
	if (G->Hal == ATaktikiOyun::GEDIR && O->bXerite) Xerite(G, O);
	int32 Xs = 0;
	for (int32 I = G->Xeberler.Num() - 1; I >= 0; I--) {
		const auto &X = G->Xeberler[I];
		const double A = FMath::Clamp((8 - (T - X.T)) / 1.5, 0.0, 1.0);
		if (A <= 0) break;
		Yaz(X.Kim.IsEmpty() ? X.S : X.Kim + TEXT(":  ") + X.S, 48, H * .56 - 24 * Xs++, 16, Sol(X.Kim.IsEmpty() ? Kehreba : Ag, A));
	}
	Yazisma(G);
	if (GetNetMode() != NM_Standalone && PlayerOwner->IsInputKeyDown(EKeys::Tab)) Hesab(G);
	if (G->bFps) Yaz(FString::Printf(TEXT("%.0f FPS    güllə %d"), Fps, GetWorld()->GetSubsystem<UGulleSistemi>()->Say()), 48, 14, 15, Ag);
	if (G->bKomek && !Cast<ABolme>(O->Minik)) { // bölmələrdə düymələr aşağıda yazılır
		static const TCHAR *Km[][2] = {
			{ TEXT("W A S D"), TEXT("hərəkət") }, { TEXT("Shift"), TEXT("qaçış, nişanda nəfəs tutma") }, { TEXT("Alt   Ctrl"), TEXT("saxla: səssiz addım, çömbəlmə") }, { TEXT("C   Z"), TEXT("çömbəlmə, uzanma") }, { TEXT("qaçarkən C   Z"), TEXT("sürüşmə, yerə atılma") }, { TEXT("Boşluq"), TEXT("tullanma, aşma, dırmanma") }, { TEXT("Q   E"), TEXT("əyilmə") },
			{ TEXT("Sol / sağ düymə"), TEXT("atəş, nişan") }, { TEXT("R   X"), TEXT("daraq, atəş rejimi") }, { TEXT("1   2"), TEXT("silahlar") }, { TEXT("G   3"), TEXT("qumbara, tüstü") }, { TEXT("4   B"), TEXT("yük qoy, partlat") }, { TEXT("5"), TEXT("durbin: məsafə, hədəfi nişanla") }, { TEXT("L   təkər"), TEXT("məsafəölçən, nişanda sıfırlama") },
			{ TEXT("J   K"), TEXT("istilik kamerası, gecə görmə") }, { TEXT("U"), TEXT("lazer: görünən, infraqırmızı") }, { TEXT("V"), TEXT("dron: burax, bax, qayıt") }, { TEXT("M   N"), TEXT("taktiki xəritə, topçu və hava dəstəyi") }, { TEXT("O   I"), TEXT("xəritənin miqyası, silah seçimi") }, { TEXT("H   F"), TEXT("yara sarı, istifadə et") }, { TEXT("F5   F6"), TEXT("dəstə: arxamca, mövqe tut") }, { TEXT("F7   F8"), TEXT("dəstə: ora get, ora basdır") }, { TEXT("F9"), TEXT("dəstə: atəş icazəsi") }, { TEXT("F1   F3   Esc"), TEXT("kömək, FPS, fasilə") },
			{ TEXT("T"), TEXT("onlayn: mikrofonla danış") }, { TEXT("Enter   Y"), TEXT("onlayn: hamıya, komandaya yaz") }, { TEXT("Tab"), TEXT("onlayn: oyunçular və hesab") }
		};
		static const TCHAR *Kt[][2] = { // tankın və ya piyada döyüş maşınının içində
			{ TEXT("W A S D"), TEXT("sür, dön") }, { TEXT("Boşluq"), TEXT("əyləc") }, { TEXT("Siçan"), TEXT("qülləni çevir") }, { TEXT("Sağ düymə"), TEXT("nişangah") }, { TEXT("təkər"), TEXT("nişangahın böyütməsi") }, { TEXT("1   2   3"), TEXT("mərminin növü") },
			{ TEXT("Sol düymə"), TEXT("topdan atəş") }, { TEXT("E"), TEXT("pulemyot") }, { TEXT("G"), TEXT("tüstü pərdəsi") }, { TEXT("M   N"), TEXT("taktiki xəritə, dəstək çağır") }, { TEXT("F"), TEXT("maşından düş") }, { TEXT("F1   F3   Esc"), TEXT("kömək, FPS, fasilə") }
		};
		static const TCHAR *Kh[][2] = { { TEXT("Siçan"), TEXT("ətrafa bax") }, { TEXT("M   N"), TEXT("taktiki xəritə, dəstək çağır") }, { TEXT("F"), TEXT("enəndə düş, yaşıl işıqda atıl") }, { TEXT("F1   F3   Esc"), TEXT("kömək, FPS, fasilə") } };
		const TCHAR *(*Sy)[2] = Km;
		int32 N = UE_ARRAY_COUNT(Km) - (GetNetMode() == NM_Standalone ? 3 : 0);
		if (const AOyuncu *Oy = G->Oyuncu(); Oy && Oy->Minik) {
			const bool bTx = Oy->Minik->IsA<ATexnika>();
			Sy = bTx ? Kt : Kh, N = bTx ? UE_ARRAY_COUNT(Kt) : UE_ARRAY_COUNT(Kh);
		}
		const double X0 = W - 430, Y0 = 356; // dairəvi xəritənin altında
		const bool bBl = ABolme::Al(this) && !Cast<AHava>(O->Minik);
		const double Ar = FMath::Min(25.0, (H - 196 - Y0) / (N + bBl)); // sursat göstəricisinin üstünə düşməsin
		Qutu(X0 - 20, Y0 - 14, 410, (N + bBl) * Ar + 26, FLinearColor(0, 0, 0, .60f));
		if (bBl) Yaz(TEXT("Tab"), X0, Y0 + N * Ar, 14, Kehreba), Yaz(TEXT("artilleriya, aviasiya: bölməni dəyiş"), X0 + 140, Y0 + N * Ar, 14, Ag);
		for (int32 I = 0; I < N; I++) {
			Yaz(Sy[I][0], X0, Y0 + I * Ar, 14, Kehreba);
			Yaz(Sy[I][1], X0 + 140, Y0 + I * Ar, 14, Ag);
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
