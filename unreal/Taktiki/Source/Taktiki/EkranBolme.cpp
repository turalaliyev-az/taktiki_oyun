// Oyunçu başqa bölmədə döyüşəndə ekran: artilleriya, helikopter, hücum təyyarəsi, PUA. Tab: bölmə seçimi
#include "Bolme.h"
#include "Camera/CameraComponent.h"
#include "EkranReng.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "Esger.h"
#include "GameFramework/PlayerController.h"
#include "Hava.h"
#include "Oyuncu.h"
#include "Qosun.h"
#include "TaktikiOyun.h"
#include "Texnika.h"
#include "Zerbe.h"

using namespace EkranReng;

namespace {
FVector2D D2(const FVector &V) { return FVector2D(V.X, V.Y); }
}

/// Öz adamlarımız və tanınan texnika: uzaqdan kimin kim olduğu bilinsin
void ATaktikiHud::BolmeNisanlari(const AOyuncu *O) {
	const ATaktikiOyun *G = ATaktikiOyun::Al(this);
	FVector2D S;
	FVector2D Cm(0, 0);
	int32 N = 0;
	for (const ACanli *C : ACanli::Hami(GetWorld())) {
		const AEsger *E = Cast<AEsger>(C);
		if (C == O || C->Teref != O->Teref || !C->Sagdir() || C->bIcerde || (E && E->bGirov) || !Ek(C->Merkez() + FVector(0, 0, 130), S)) continue;
		const bool bD = E && G->Deste.Contains(E);
		for (int32 I = 0; I < 2; I++) Xett((S.X + (I ? 6 : -6)) * K, (S.Y - 9) * K, S.X * K, S.Y * K, 2.5 * K, bD ? Yasil : Sol(Yasil, .7));
		if (bD) Cm += S, N++;
	}
	for (const auto &X : G->Kesf) // görünən düşmən: yalnız nişan, uzaqdan yazılar üst-üstə düşür
		if (const ACanli *C = X.Key.Get(); C && C->Sagdir())
			if (const double A = 1 - (GetWorld()->GetTimeSeconds() - X.Value.T) / ATaktikiOyun::KESF_T; A > 0 && Ek(X.Value.P, S)) {
				Dolu({ S + FVector2D(0, -6), S + FVector2D(6, 0), S + FVector2D(0, 6), S + FVector2D(-6, 0) }, FLinearColor(0, 0, 0, float(.6 * A)));
				Dolu({ S + FVector2D(0, -4.5), S + FVector2D(4.5, 0), S + FVector2D(0, 4.5), S + FVector2D(-4.5, 0) }, Sol(Qirmizi, .35 + .65 * A));
			}
	if (N) Yaz(TEXT("dəstən"), Cm.X / N, Cm.Y / N - 34, 15, Yasil, 1, true);
	for (const ATexnika *T : ATexnika::Hami(GetWorld())) {
		if (!T->Sagdir() || T->bBatareya || (T->Teref && !T->bBelli) || !Ek(T->Merkez() + FVector(0, 0, 260), S)) continue;
		const FLinearColor C = T->Teref ? Qirmizi : Yasil;
		for (int32 I = 0; I < 4; I++) {
			const double Sx = I & 1 ? 1 : -1, Sy = I & 2 ? 1 : -1;
			Xett((S.X + Sx * 13) * K, (S.Y + Sy * 9) * K, (S.X + Sx * 13) * K, (S.Y + Sy * 4) * K, 2 * K, C);
			Xett((S.X + Sx * 13) * K, (S.Y + Sy * 9) * K, (S.X + Sx * 7) * K, (S.Y + Sy * 9) * K, 2 * K, C);
		}
		Yaz(T->Ad, S.X, S.Y - 30, 13, C, 1);
	}
}

/// Silahların sırası: seçilən, qalan say, doldurma zolağı
void ATaktikiHud::BolmeSilahlari(const ABolme *B, const FString &Hal, const FLinearColor &C, double Dolu01) {
	const int32 N = B->Sursat.Num();
	if (!N) return;
	const double En = FMath::Max(N * 220.0, 420.0), X0 = W * .5 - En * .5, Y0 = H - 168, Xn = En / N;
	Qutu(X0, Y0, En, 104, FLinearColor(0, 0, 0, .50f));
	for (int32 I = 0; I < N; I++) {
		const auto &M = B->Sursat[I];
		const bool b = I == B->Sc, bR = B->Rol == ERol::RSZO;
		const double X = X0 + I * Xn;
		if (b) Qutu(X + 5, Y0 + 6, Xn - 10, 56, FLinearColor(1, .56f, .13f, .20f));
		Yaz(N > 1 ? FString::Printf(TEXT("[%d] %s"), I + 1, M.Ad) : FString(M.Ad), X + 16, Y0 + 11, 17, M.Say ? (b ? Kehreba : Ag) : Sol(Boz, .55), 0, b);
		Yaz(bR ? FString::Printf(TEXT("qalıb %d"), M.Say) : FString::FromInt(M.Say), X + 16, Y0 + 35, bR ? 15 : 18, M.Say ? Ag : Qirmizi, 0, b);
	}
	Yaz(Hal, W * .5, Y0 + 68, 17, C, 1, true);
	Qutu(X0, Y0 + 98, En, 6, FLinearColor(0, 0, 0, .6f));
	Qutu(X0, Y0 + 98, En * FMath::Clamp(Dolu01, 0.0, 1.0), 6, Dolu01 >= 1 ? Yasil : Kehreba);
}

void ATaktikiHud::BolmeEkrani(const AOyuncu *O, const ABolme *B) {
	const double T = GetWorld()->GetTimeSeconds(), Cx = W * .5, Cy = H * .5;
	const AHava *Hv = B->Gemi();
	const bool bYan = FMath::Fmod(T, .5) < .32;
	BolmeNisanlari(O);
	auto Kunc = [&](const FLinearColor &C) { // müşahidə kamerasının çərçivəsi
		for (int32 I = 0; I < 4; I++) {
			const double Sx = I & 1 ? 1 : -1, Sy = I & 2 ? 1 : -1, X = Cx + Sx * W * .33, Y = Cy + Sy * H * .30;
			Xett(X * K, Y * K, (X - Sx * 40) * K, Y * K, 2 * K, C);
			Xett(X * K, Y * K, X * K, (Y - Sy * 40) * K, 2 * K, C);
		}
	};
	auto Carpaz = [&](const FLinearColor &C, double A, double Z) {
		for (int32 I = 0; I < 4; I++) {
			const FVector2D D(I < 2 ? (I ? 1 : -1) : 0, I < 2 ? 0 : (I == 3 ? 1 : -1));
			Xett((Cx + D.X * A) * K, (Cy + D.Y * A) * K, (Cx + D.X * Z) * K, (Cy + D.Y * Z) * K, 2 * K, C);
		}
		Qutu(Cx - 1.5, Cy - 1.5, 3, 3, C);
	};
	auto Dost = [&](double Teh, double Min) { // nişandan ən yaxın öz adamımız
		if (B->DostM > 390) return;
		Yaz(FString::Printf(TEXT("bizimkilər %.0f m"), B->DostM), Cx + 46, Cy + 62, 17, B->DostM < Min ? Qirmizi : B->DostM < Teh ? Kehreba : Yasil, 0, true);
	};

	if (B->Artilleriya()) {
		const bool bR = B->Rol == ERol::RSZO, bQz = B->TestiqT > 0;
		const double Teh = bR ? 190 : 95;
		const bool bFq = bR || B->Sc == 0;
		if (!B->bMovqe) {
			Kunc(Sol(Ag, .7));
			Carpaz(bFq && B->DostM < B->Yaxin() ? Qirmizi : Ag, 9, 34);
			if (B->bNisanVar) {
				const FVector2D P = D2(B->NisanP) / METR;
				YerCevre(CevreQur(P, B->Yay * 1.8, 36), 2, Sol(Ag, .75)); // mərmilərin çoxu bura düşür
				if (bFq) YerCevre(CevreQur(P, Teh, 56), 2, Sol(B->DostM < Teh ? Qirmizi : Kehreba, B->DostM < Teh && !bYan ? .35 : .8));
				Yaz(FString::Printf(TEXT("%.0f m      səpələnmə ±%.0f m"), B->NisanM, B->Yay * 1.8), Cx + 46, Cy + 14, 16, Ag);
				if (const AQosun *Q = AQosun::Al(this)) Yaz(FString::Printf(TEXT("mərminin uçuşu %.0f s"), Q->UcusT(P, bR)), Cx + 46, Cy + 38, 16, Ag);
				if (bFq) Dost(Teh, B->Yaxin());
			}
			Yaz(FString::Printf(TEXT("MÜŞAHİDƏ DRONU   ×%.1f%s"), B->Boyutme, O->Istilik() ? TEXT("   istilik") : TEXT("")), Cx - W * .33 + 12, Cy - H * .30 + 10, 16, Ag, 0, true);
		} else {
			Yaz(bR ? TEXT("REAKTİV BÖLMƏNİN MÖVQEYİ") : TEXT("BATAREYANIN MÖVQEYİ"), Cx, H - 212, 17, Ag, 1, true);
		}
		const bool bTs = B->Tuslanib();
		const bool bHz = B->DolT <= 0 && bTs;
		BolmeSilahlari(B, B->SurT > 0 && !B->Sursat[B->Sc].Say ? FString::Printf(TEXT("sursat maşını yoldadır, %.0f s"), FMath::CeilToDouble(B->SurT)) : B->DolT > 0 ? FString::Printf(TEXT("doldurulur, %.0f s"), FMath::CeilToDouble(B->DolT)) : !bTs ? FString(TEXT("lülələr hədəfə dönür")) : FString(TEXT("HAZIR: sol düymə atəş")), bHz ? Yasil : Kehreba, 1 - B->DolT / FMath::Max(B->DolM, .01));
		if (bQz) {
			Qutu(Cx - 360, Cy - 150, 720, 84, FLinearColor(bYan ? .60f : .32f, .02f, .01f, .78f));
			Yaz(FString::Printf(TEXT("BİZİMKİLƏR HƏDƏFDƏN %.0f m-DƏDİR"), B->DostM), Cx, Cy - 142, 28, FLinearColor::White, 1, true);
			Yaz(TEXT("Yenə də atəş açmaq üçün sol düyməni bir də bas"), Cx, Cy - 102, 18, Ag, 1);
		}
		double Y = Cy - H * .30 + 10;
		for (const ABolme::FUcan &U : B->Ucan) {
			Yaz(U.T > 0 ? FString::Printf(TEXT("yaylım havada: %.0f s"), FMath::CeilToDouble(U.T)) : FString(TEXT("yaylım düşür")), Cx + W * .33 - 12, Y, 17, U.T < 4 ? Kehreba : Ag, 2, true);
			Y += 25;
		}
		Yaz(FString(TEXT("siçan: nişan     WASD, Shift: dronu gəzdir     Boşluq / Ctrl: hündürlük     təkər: yaxınlaşdır     V: ")) + (B->bMovqe ? TEXT("dron") : TEXT("silahlara bax")) + TEXT("     J: istilik     Tab: bölmələr"), Cx, H - 46, 15, Boz, 1);
		return;
	}
	if (!Hv) return;
	if (!Hv->Sagdir()) {
		Yaz(B->Rol == ERol::PUA ? TEXT("PUA VURULDU") : B->Rol == ERol::MI24 ? TEXT("HELİKOPTER VURULDU") : TEXT("TƏYYARƏ VURULDU, PİLOT KATAPULT ETDİ"), Cx, Cy - 60, 34, Qirmizi, 1, true);
		return;
	}
	if (B->Rol == ERol::PUA) {
		Kunc(Sol(Ag, .8));
		Carpaz(B->DostM < B->Yaxin() ? Qirmizi : Ag, 12, 46);
		if (B->bNisanVar) {
			YerCevre(CevreQur(D2(B->NisanP) / METR, 35, 40), 2, Sol(B->DostM < 35 ? Qirmizi : Kehreba, .8));
			Yaz(FString::Printf(TEXT("%.0f m"), B->NisanM), Cx + 46, Cy + 14, 17, Ag, 0, true);
			Dost(40, B->Yaxin());
		}
		Yaz(FString::Printf(TEXT("PUA   ×%.1f%s"), B->Boyutme, O->Istilik() ? TEXT("   istilik") : TEXT("")), Cx - W * .33 + 12, Cy - H * .30 + 10, 17, Ag, 0, true);
		Yaz(FString::Printf(TEXT("hündürlük %.0f m   sürət %.0f km/saat"), Hv->YerdenHund(), Hv->V.Size() * 3.6), Cx - W * .33 + 12, Cy - H * .30 + 36, 15, Boz);
		BolmeSilahlari(B, B->Sursat.Num() && B->Sursat[0].Say ? TEXT("sol düymə: bomba") : TEXT("bomba qalmayıb, kəşfiyyat davam edir"), B->Sursat.Num() && B->Sursat[0].Say ? Yasil : Kehreba, 1);
		Yaz(TEXT("siçan: kamera     WASD: dövrənin yerini dəyiş     təkər: yaxınlaşdır     J: istilik     Tab: bölmələr"), Cx, H - 46, 15, Boz, 1);
		return;
	}
	// ---------- helikopter və təyyarə ----------
	const bool bH = B->Rol == ERol::MI24;
	const int32 Say = B->Sursat.IsValidIndex(B->Sc) ? B->Sursat[B->Sc].Say : 0;
	FVector2D S;
	// burnun baxdığı yer: top (Su-25) və raketlər ora gedir
	if (Ek(Hv->GetActorLocation() + Hv->LuleYonu() * 150000, S)) {
		const FLinearColor C = Sol(Yasil, .9);
		Cevre(S.X * K, S.Y * K, 9 * K, 2 * K, C, 20);
		Xett((S.X - 24) * K, S.Y * K, (S.X - 9) * K, S.Y * K, 2 * K, C), Xett((S.X + 9) * K, S.Y * K, (S.X + 24) * K, S.Y * K, 2 * K, C), Xett(S.X * K, (S.Y - 18) * K, S.X * K, (S.Y - 9) * K, 2 * K, C);
	}
	const bool bDy = B->DostM < (B->Sc == 2 && !bH ? 130 : B->Sc == 1 ? 55 : 22);
	if (B->bOptika && bH) {
		Cevre(Cx * K, Cy * K, 210 * K, 2 * K, Sol(Ag, .55), 72);
		Carpaz(bDy ? Qirmizi : Ag, 14, 120);
		Yaz(FString::Printf(TEXT("×%.1f"), B->Boyutme), Cx + 150, Cy + 156, 18, Yasil);
	} else {
		Carpaz(bDy ? Qirmizi : Ag, 8, 20);
	}
	Yaz(B->bNisanVar ? FString::Printf(TEXT("%.0f m"), B->NisanM) : FString(TEXT("---")), Cx + 46, Cy + 14, 17, Ag, 0, true);
	Dost(B->Sc == 2 && !bH ? 200 : 80, B->Sc == 2 && !bH ? 130 : 22);
	if (!bH && B->Sc == 2 && Say) { // bomba bu an atılsa hara düşər
		FVector Q;
		double Sn;
		if (Hv->BombaYeri(Q, Sn)) {
			double Ms = 1e9;
			UZerbeSistemi::YaxinDost(GetWorld(), 0, Q / METR, 400, &Ms);
			const FLinearColor C = Ms < 130 ? Qirmizi : Yasil;
			YerCevre(CevreQur(D2(Q) / METR, 60, 40), 2.5, C);
			if (Ek(Q, S)) {
				Cevre(S.X * K, S.Y * K, 13 * K, 2.5 * K, C, 24);
				Qutu(S.X - 2, S.Y - 2, 4, 4, C);
				if (FVector2D A; Ek(Hv->GetActorLocation(), A)) Xett(A.X * K, A.Y * K, S.X * K, S.Y * K, 1 * K, Sol(C, .5));
				Yaz(Ms < 130 ? TEXT("BİZİMKİLƏR!") : TEXT("bomba bura düşür"), S.X, S.Y + 18, 15, C, 1, true);
			}
		}
	}
	// uçuş göstəriciləri
	const double Hn = Hv->YerdenHund(), Sr = Hv->V.Size() * 3.6;
	Qutu(48, H - 212, 300, 148, FLinearColor(0, 0, 0, .42f));
	Yaz(FString::Printf(TEXT("%.0f"), Sr), 64, H - 206, 36, Ag, 0, true);
	Yaz(TEXT("km/saat"), 64 + (Sr >= 99.5 ? 76 : Sr >= 9.5 ? 54 : 32), H - 188, 15, Boz);
	Yaz(FString::Printf(TEXT("%.0f"), Hn), 210, H - 206, 36, Hv->bYuxari ? Qirmizi : Ag, 0, true);
	Yaz(TEXT("m"), 210 + (Hn >= 999.5 ? 98 : Hn >= 99.5 ? 76 : Hn >= 9.5 ? 54 : 32), H - 188, 15, Boz);
	Yaz(FString::Printf(TEXT("gövdə %d%%"), FMath::CeilToInt32(Hv->Can * 100)), 64, H - 150, 16, Hv->Can > .6 ? Yasil : Hv->Can > .3 ? Kehreba : Qirmizi);
	Yaz(FString::Printf(TEXT("[G] istilik tələsi: %d"), B->Tele), 64, H - 124, 16, B->Tele ? Ag : Qirmizi);
	Yaz(O->Istilik() ? TEXT("istilik kamerası") : TEXT("[J] istilik kamerası"), 64, H - 98, 15, O->Istilik() ? Yasil : Boz);
	// xəbərdarlıqlar
	double Y = H * .27;
	auto Xb = [&](const FString &X, const FLinearColor &C, bool bQ) {
		if (bQ) Qutu(Cx - 300, Y - 5, 600, 46, FLinearColor(bYan ? .62f : .30f, .02f, .01f, .74f));
		Yaz(X, Cx, Y, bQ ? 28 : 20, C, 1, true);
		Y += bQ ? 54 : 32;
	};
	if (Hv->RaketT > 0) Xb(FString::Printf(TEXT("RAKET GƏLİR, %.0f m!   [G] TƏLƏ"), Hv->RaketM), FLinearColor::White, true);
	else if (Hv->KilidT > 0) Xb(TEXT("Zenit radarı səni tutub: alçal, dağın arxasına keç"), Kehreba, false);
	if (Hv->bYuxari) Xb(TEXT("YERƏ YAXINSAN, YUXARI!"), FLinearColor::White, true);
	if (Hv->bUzaq) Xb(TEXT("Döyüş sahəsindən çıxırsan, geri dön"), Kehreba, false);
	// sursat
	const bool bDl = B->BazaT >= 0;
	FString Hl = TEXT("sol düymə: atəş");
	if (bDl) Hl = FString::Printf(TEXT("arxada sursat doldurulur, %.0f s"), FMath::Max(9 - B->BazaT, 0.0));
	else if (!Say) Hl = FString::Printf(TEXT("qurtarıb: doldurmaq üçün arxaya %.0f m"), FMath::Max(B->BazaMes(), 0.0));
	else if (bH && B->Sc == 2) Hl = TEXT("sol düymə: raket. Dəyənə qədər nişanı hədəfdə saxla");
	else if (!bH && B->Sc == 2) Hl = TEXT("yaşıl halqa hədəfin üstünə gələndə sol düymə");
	else if (B->Sc == 1 || !bH) Hl = TEXT("yaşıl nişan burnun baxdığı yerdir: ora atılır");
	BolmeSilahlari(B, Hl, bDl || !Say ? Kehreba : Yasil, bDl ? B->BazaT / 9 : 1);
	Yaz(bH ? TEXT("siçan: istiqamət     W S: irəli, geri     A D: yana     Boşluq / Ctrl: yuxarı, aşağı     sağ düymə: nişangah     Tab: bölmələr") : TEXT("siçan: uçuş istiqaməti     W S: sürət     sağ düymə: yaxınlaşdır     Tab: bölmələr"), Cx, H - 46, 15, Boz, 1);
}

/// Tab: döyüşmək istədiyin bölmə
void ATaktikiHud::BolmeSecimi(const ABolme *B) {
	const int32 N = int32(ERol::SAY);
	const double En = 860, Hn = 74 + N * 62 + 40, X0 = W * .5 - En * .5, Y0 = H * .5 - Hn * .5;
	Qutu(X0, Y0, En, Hn, FLinearColor(.010f, .014f, .013f, .93f));
	Qutu(X0, Y0, En, 3, Kehreba);
	Yaz(TEXT("Hansı bölmədə döyüşürsən?"), X0 + 28, Y0 + 20, 26, Ag, 0, true);
	for (int32 I = 0; I < N; I++) {
		const ERol R = ERol(I);
		const double Y = Y0 + 70 + I * 62;
		const bool bC = B->Rol == R;
		FString Ny;
		const bool b = bC || B->Olar(R, &Ny);
		if (bC) Qutu(X0 + 16, Y - 4, En - 32, 56, FLinearColor(1, .56f, .13f, .16f));
		Yaz(FString::Printf(TEXT("[%d]"), I + 1), X0 + 32, Y + 8, 22, b ? Kehreba : Sol(Boz, .5), 0, true);
		Yaz(RolT(R).Ad, X0 + 86, Y, 21, b ? Ag : Sol(Boz, .6), 0, true);
		Yaz(RolT(R).Izah, X0 + 86, Y + 27, 15, Sol(Boz, b ? 1 : .6));
		Yaz(bC ? FString(TEXT("buradasan")) : b ? B->Hal(R) : Ny, X0 + En - 32, Y + 12, 16, bC ? Kehreba : b ? Yasil : Qirmizi, 2);
	}
	Yaz(TEXT("rəqəmi bas: keç      Tab: bağla"), X0 + 28, Y0 + Hn - 34, 15, Boz);
}
