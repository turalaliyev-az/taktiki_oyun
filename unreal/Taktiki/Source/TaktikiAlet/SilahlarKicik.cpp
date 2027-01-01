// Tapançalar, revolver, qumbaraatan, RPG-7. Tapançada y = 0 əlin üstündədir, tətik y ≈ 46.
#include "SilahOrtaq.h"
using namespace Sq;
namespace {
void Nq(FSilahModel &S, const P3 &Agiz, const P3 &Sag, const P3 &Sol, const P3 &Gilz) { S.N.Add("agiz", Agiz), S.N.Add("sag_el", Sag), S.N.Add("sol_el", Sol), S.N.Add("gilz", Gilz); }
/// Tutacaq: Y üst ortası, Hd hündürlük, W dərinlik
L2 Sap(double Y, double Z, double W, double Hd, double Egim, double Qabar = 3) {
	const double T = FMath::Tan(FMath::DegreesToRadians(Egim));
	auto P = [&](double A, double B) { return P2(Y + A - B * T, Z - B); };
	return { P(W * .5 - 1, 0), P(W * .5, 14), P(W * .5 - 1.5, Hd * .5), P(W * .5 + 1, Hd - 6), P(W * .5 - 2, Hd), P(-W * .5 - 1, Hd), P(-W * .5 - 3, Hd - 6), P(-W * .5 - Qabar, Hd * .6), P(-W * .5 + 2, 24), P(-W * .5 - 3, 10), P(-W * .5 - 8, 2), P(-W * .5 - 6, 0) };
}
void TapDaraq(FSilahModel &S, double Y, double Z, double W, double Hd, double En, double Egim, double Pd, double Pl, const TCHAR *M, const TCHAR *Dib) {
	Hs &D = S.Hisse(TEXT("daraq"), { 0, Y, Z });
	const double T = FMath::Tan(FMath::DegreesToRadians(Egim));
	auto P = [&](double A, double B) { return P2(Y + A - B * T, Z + 12 - B); };
	D.Prof({ P(W * .5, 0), P(W * .5, Hd + 12), P(-W * .5, Hd + 12), P(-W * .5, 0) }, En, M, 1.6);
	D.Prof({ P(W * .5 + 3, Hd + 10), P(W * .5 + 3.6, Hd + 17), P(-W * .5 - 4, Hd + 17), P(-W * .5 - 4, Hd + 10) }, En + 5, Dib, 2);
	for (int32 I = 0; I < 2; I++) {
		const int32 N0 = D.Son();
		D.Torna({ { -Pl * .5, Pd * .5 }, { -Pl * .5 + 1.2, Pd * .5 }, { -Pl * .5 + 1.4, Pd * .43 }, { -Pl * .5 + 2.2, Pd * .43 }, { -Pl * .5 + 2.6, Pd * .5 }, { Pl * .12, Pd * .48 } }, MIS, 0, 0, 20);
		D.Torna({ { Pl * .12, Pd * .46 }, { Pl * .3, Pd * .42 }, { Pl * .46, Pd * .24 }, { Pl * .5, 0 } }, UCLUQ, 0, 0, 20);
		for (int32 J = N0 + 1; J <= D.Son(); J++) D.Kocur(J, { I ? -1.6 : 1.6, Y + 1, Z + 14 - I * Pd * .8 });
	}
	S.N.Add("daraq_yeri", { 0, Y - T * Hd * .8, Z - Hd * .85 });
}
struct FTap {
	const TCHAR *Fayl;
	double On, Arxa;          ///< sürgünün ön və arxa ucu
	double Ust, Alt, En;      ///< sürgünün üstü, altı, eni
	double Sz;                ///< tutacağın hündürlüyü
	double W, Egim;           ///< tutacağın dərinliyi, mailliyi
	const TCHAR *Sm, *Gm, *Ym; ///< sürgü, gövdə, yanaq materialı
	int32 Nov;                ///< 0 müasir, 1 açıq üst (M9), 2 1911, 3 Deagle, 4 PM
	double Pd, Pl, Pe;        ///< patronun diametri, uzunluğu, daraqın eni
	double Ic;                ///< lülənin daxili radiusu
};
void Tap(const FTap &O) {
	FSilahModel S(O.Fayl);
	Hs &G = S.G;
	const double Gy = 2, Gz = O.Alt - 6; // tutacağın üstü
	// gövdə
	const bool bMetal = O.Gm != POL;
	const double Gen = O.En - (bMetal ? 2 : -1);
	G.Prof({ { O.Arxa + 6, O.Alt + 1 }, { O.Arxa + 4, O.Alt - 10 }, { Gy - 18, O.Alt - 16 }, { Gy + 22, O.Alt - 22 }, { 64, O.Alt - 20 }, { O.Nov == 4 ? 84. : O.On - 24, O.Alt - 15 }, { O.Nov == 4 ? 88. : O.On - 20, O.Alt - 10 }, { O.Nov == 4 ? 88. : O.On - 18, O.Alt + 1 } }, Gen, O.Gm, 2, 0, 3);
	G.Prof(Sap(Gy, Gz, O.W, O.Sz, O.Egim), O.En + (O.Nov == 3 ? 3 : 2), O.Gm, 6, 0, 4);
	if (O.Ym) { // yanaqlar
		const double T = FMath::Tan(FMath::DegreesToRadians(O.Egim));
		auto P = [&](double A, double B) { return P2(Gy + A - B * T, Gz - B); };
		G.Prof({ P(O.W * .5 - 6, 8), P(O.W * .5 - 7, O.Sz - 8), P(-O.W * .5 + 2, O.Sz - 8), P(-O.W * .5 + 5, 30), P(-O.W * .5 + 4, 10) }, O.En + 6, O.Ym, 2.8, 0, 3);
		for (double B : { 16., O.Sz - 16 }) Pin(G, O.En + 6, P(0, B).X, P(0, B).Y, 2.6);
	} else
		for (int32 I = 0; I < 7; I++) G.Kub({ 0, Gy - (22 + I * 8) * FMath::Tan(FMath::DegreesToRadians(O.Egim)), Gz - 22 - I * 8 }, { O.En + 3, O.W * .6, 2.6 }, O.Gm, .6);
	Qoruyucu(G, 18, 72, O.Alt - 16, O.Alt - 46, O.Nov == 0 ? 15 : 10, O.Gm);
	if (O.Nov == 0) Pika(G, O.Alt - 23, O.On - 62, O.On - 26, O.Gm), G.Kub({ -O.En * .5 - 1, 26, O.Alt - 6 }, { 2.4, 24, 5 }, METAL, .8);
	else {
		G.Kub({ -O.En * .5 - .6, 34, O.Alt - 4 }, { 2.6, 34, 5 }, METAL, 1);
		if (O.Nov != 1) G.Kub({ -O.En * .5 - .6, O.Arxa + 22, O.Alt - 4 }, { 3, 18, 7 }, METAL, 1);
		// açıq çəkic
		const double H = O.Arxa - 2;
		G.Prof({ { H + 8, O.Alt + 2 }, { H - 2, O.Alt + 14 }, { H - 12, O.Alt + 18 }, { H - 14, O.Alt + 12 }, { H - 4, O.Alt + 2 }, { H, O.Alt - 8 }, { H + 8, O.Alt - 8 } }, 8, METAL, 1.4);
	}
	// lülə
	Lule(G, { { 20, 8 }, { O.On + 2, O.Nov == 3 ? 11. : 7.6 }, { O.On + 4, O.Nov == 3 ? 10.4 : 7 } }, O.Ic);
	// sürgü
	Hs &B = S.Hisse(TEXT("surgu"), P3::ZeroVector);
	const double Yc = O.En * .5;
	int32 I;
	if (O.Nov == 0) I = B.ProfY({ { -Yc, O.Alt }, { Yc, O.Alt }, { Yc, O.Ust - 5 }, { Yc - 4, O.Ust }, { -Yc + 4, O.Ust }, { -Yc, O.Ust - 5 } }, O.Arxa, O.On, O.Sm, 1.2);
	else if (O.Nov == 3) I = B.ProfY({ { -Yc, O.Alt }, { Yc, O.Alt }, { Yc, O.Ust - 14 }, { Yc - 8, O.Ust }, { -Yc + 8, O.Ust }, { -Yc, O.Ust - 14 } }, O.Arxa, 62, O.Sm, 1.4);
	else I = B.ProfY({ { -Yc, O.Alt }, { Yc, O.Alt }, { Yc, 4 }, { Yc * .78, O.Ust - 4 }, { Yc * .4, O.Ust }, { -Yc * .4, O.Ust }, { -Yc * .78, O.Ust - 4 }, { -Yc, 4 } }, O.Arxa, O.On, O.Sm, 1);
	B.Kes(I, B.Torna({ { 40, 9 }, { 260, 9 } }, O.Sm, 0, 0, 24));
	if (O.Nov == 1) B.Kes(I, { 0, 72, O.Ust }, { 40, O.On - 62, 26 }); // Beretta: üstü açıq
	else if (O.Nov != 3) B.Kes(I, { 10, 32, O.Ust - 4 }, { 20, 36, 15 });
	for (int32 K = 0; K < 7; K++) // tutmaq üçün dişlər
		for (int32 X = -1; X <= 1; X += 2) B.Kub({ X * Yc, O.Arxa + 9 + K * 4.6, (O.Ust + O.Alt) * .5 - 1 }, { 1.4, 2.2, O.Ust - O.Alt - 9 }, O.Sm, .4);
	if (O.Nov == 3) { // Deagle: üçbucaq kəsikli sabit lülə
		G.ProfY({ { -14, O.Alt + 1 }, { 14, O.Alt + 1 }, { 14, 2 }, { 7, O.Ust + 1 }, { -7, O.Ust + 1 }, { -14, 2 } }, 63, O.On, O.Sm, 1.4);
		G.Kes(G.Son(), G.Torna({ { O.On - 30, O.Ic }, { O.On + 5, O.Ic } }, O.Sm, 0, 0, 24));
		Pika(G, O.Ust + 3, 74, O.On - 30, O.Sm);
		G.Kub({ 0, O.On - 10, O.Ust + 5 }, { 4, 10, 9 }, O.Sm, .8);
		B.Kub({ 0, O.Arxa + 8, O.Ust + 4 }, { 16, 9, 9 }, METAL, 1);
		B.Kes(B.Son(), { 0, O.Arxa + 8, O.Ust + 8 }, { 3.4, 20, 6 });
	} else {
		B.Kub({ 0, O.Arxa + 9, O.Ust + 2.4 }, { 17, 9, 7 }, METAL, .9);
		B.Kes(B.Son(), { 0, O.Arxa + 9, O.Ust + 5 }, { 3.6, 20, 5 });
		B.Kub({ 0, O.On - 10, O.Ust + 2.2 }, { 3.6, 7, 6.6 }, METAL, .6);
	}
	// tutacağın içində daraq
	TapDaraq(S, Gy - FMath::Tan(FMath::DegreesToRadians(O.Egim)) * 30, Gz - 30, O.W - 12, O.Sz - 36, O.Pe, O.Egim, O.Pd, O.Pl, METAL, O.Nov == 0 ? POL : METAL);
	Nq(S, { 0, O.On + 4, 0 }, { 0, Gy - 16, Gz - 46 }, { 0, Gy - 6, Gz - 60 }, { 12, 32, 10 });
	Tetik(S, 46, O.Alt - 17, O.Gm == POL ? POL : METAL);
	S.Yaz();
}
void Revolver() {
	FSilahModel S(TEXT("r357"));
	Hs &G = S.G;
	// baraban lülə oxundan aşağıda fırlanır
	G.Prof({ { -34, 14 }, { -30, 20 }, { 64, 20 }, { 70, 12 }, { 70, -36 }, { 56, -46 }, { -4, -44 }, { -26, -34 }, { -34, -10 } }, 17, NIKEL, 2.4, 0, 3);
	const int32 I0 = G.Son();
	G.Kes(I0, { 0, 34, -14 }, { 40, 46, 42 });
	G.Kub({ 0, 34, 16.6 }, { 15, 50, 7 }, NIKEL, 1.4);
	Lule(G, { { 56, 10 }, { 200, 9.4 }, { 204, 8.6 } }, 4.6, NIKEL);
	G.Prof({ { 60, 8 }, { 60, 17 }, { 200, 15 }, { 204, 8 } }, 9, NIKEL, 1.4);
	G.Prof({ { 62, -4 }, { 62, -20 }, { 196, -20 }, { 204, -10 }, { 204, -4 } }, 14, NIKEL, 4);
	G.Prof({ { 180, 14 }, { 196, 14 }, { 192, 25 }, { 186, 25 } }, 3.6, METAL, .6);
	G.Kub({ 0, -22, 21 }, { 16, 14, 9 }, METAL, 1), G.Kes(G.Son(), { 0, -22, 26 }, { 3.4, 20, 6 });
	G.Prof({ { -30, 4 }, { -36, 18 }, { -48, 26 }, { -50, 20 }, { -42, 8 }, { -38, -10 }, { -30, -10 } }, 8, METAL, 1.4);
	G.Prof({ { -4, -34 }, { 4, -42 }, { -4, -62 }, { -18, -110 }, { -28, -126 }, { -58, -126 }, { -64, -116 }, { -50, -74 }, { -42, -40 }, { -36, -14 }, { -24, -10 }, { -8, -18 } }, 32, LAM, 8, 0, 4);
	Qoruyucu(G, 4, 54, -36, -72, 10, NIKEL);
	G.Kub({ -10, -12, -4 }, { 6, 14, 9 }, METAL, 1.4);
	Nq(S, { 0, 206, 0 }, { 0, -18, -64 }, { 0, -8, -78 }, { 14, 20, -10 });
	Hs &D = S.Hisse(TEXT("daraq"), { 0, 34, -16 });
	const int32 Br = D.Torna({ { 12, 20 }, { 14, 21.5 }, { 54, 21.5 }, { 56, 20 } }, NIKEL, 0, -16, 48);
	for (int32 K = 0; K < 6; K++) {
		const double A = K * UE_DOUBLE_PI / 3 + UE_DOUBLE_PI / 2;
		const int32 Yv = D.Torna({ { 24, 5.5 }, { 70, 5.5 } }, NIKEL, FMath::Cos(A + .52) * 24, -16 + FMath::Sin(A + .52) * 24, 20);
		D.Kes(Br, Yv);
		D.Torna({ { 9.6, 5.4 }, { 11.4, 5.4 }, { 12.6, 4.8 } }, MIS, FMath::Cos(A) * 14, -16 + FMath::Sin(A) * 14, 18);
	}
	S.N.Add("daraq_yeri", { 0, 30, -44 });
	Tetik(S, 30, -38, METAL);
	S.Yaz();
}
void M32() {
	FSilahModel S(TEXT("m32"));
	Hs &G = S.G;
	G.Prof({ { -64, -84 }, { -64, 10 }, { -54, 24 }, { -34, 26 }, { -34, -96 }, { -54, -96 } }, 92, METAL, 8, 0, 4); // arxa lövhə
	G.Prof({ { 92, -84 }, { 92, 14 }, { 104, 26 }, { 118, 26 }, { 118, -90 }, { 100, -92 } }, 88, METAL, 8, 0, 4);
	G.Kub({ 0, 30, 30 }, { 24, 170, 12 }, ALUM, 2), Pika(G, 38, -52, 114);
	for (int32 K = -1; K <= 1; K += 2) G.Kub({ K * 44.0, 30, -84 }, { 7, 150, 12 }, METAL, 2);
	Lule(G, { { 112, 27 }, { 130, 26 }, { 134, 23.6 }, { 320, 23.6 }, { 326, 26 }, { 344, 26 }, { 346, 25 } }, 20.4, METAL, 0, 48);
	G.Kes(G.Son(), G.Torna({ { 130, 20.4 }, { 360, 20.4 } }, METAL, 0, 0, 36));
	G.Torna({ { 104, 9 }, { 180, 9 }, { 184, 7 } }, METAL, 0, -40, 24);
	PikaYan(G, 180, 24, 150, 300);
	G.Torna({ { -128, 13 }, { -124, 16 }, { -52, 15 }, { -40, 18 }, { -36, 16 } }, POL, 0, 226, 28, Hs::Z);
	Qoruyucu(G, -106, -62, -62, -102, 13, METAL);
	Tutacaq(G, -112, -60, POL, 31, 94, 18);
	G.Kub({ 0, -92, -52 }, { 32, 66, 20 }, METAL, 3);
	G.Sil(-330, -64, 14, METAL, 0, -22, 32);
	G.Prof({ { -250, 2 }, { -262, 6 }, { -372, 4 }, { -382, -2 }, { -386, -132 }, { -376, -140 }, { -354, -138 }, { -310, -66 }, { -270, -50 }, { -250, -46 } }, 42, POL, 7, 0, 4);
	G.Prof({ { -380, 0 }, { -396, -4 }, { -400, -132 }, { -382, -140 } }, 40, REZ, 4);
	Kolimator(G, -6, 82, 42);
	Nq(S, { 0, 348, 0 }, { 0, -118, -96 }, { 0, 226, -86 }, { 0, -30, -40 });
	Hs &D = S.Hisse(TEXT("daraq"), { 0, 30, -40 });
	const int32 Br = D.Torna({ { -32, 60 }, { -28, 63 }, { 86, 63 }, { 90, 60 } }, METAL, 0, -40, 60);
	for (int32 K = 0; K < 6; K++) {
		const double A = K * UE_DOUBLE_PI / 3 + UE_DOUBLE_PI / 2, X = FMath::Cos(A) * 40, Z = -40 + FMath::Sin(A) * 40, B = A + UE_DOUBLE_PI / 6;
		D.Kes(Br, D.Torna({ { -60, 9 }, { 120, 9 } }, METAL, FMath::Cos(B) * 64, -40 + FMath::Sin(B) * 64, 24));
		D.Torna({ { -35, 20.6 }, { -32, 20.6 } }, MIS, X, Z, 28), D.Torna({ { 88, 19 }, { 92, 18 }, { 104, 10 }, { 107, 0 } }, YASIL, X, Z, 28);
	}
	S.N.Add("daraq_yeri", { 0, 30, -96 });
	Tetik(S, -84, -62);
	S.Yaz();
}
/// PG-7V mərmisi: quyruq mili borunun içindədir. Y: borunun ağzı
void Pg7(Hs &D, double Y, double Z) {
	D.Torna({ { Y - 160, 16 }, { Y - 158, 18 }, { Y + 6, 18 }, { Y + 10, 20 }, { Y + 60, 20.4 }, { Y + 96, 30 }, { Y + 150, 42 }, { Y + 162, 42.5 }, { Y + 172, 42.5 }, { Y + 186, 40 }, { Y + 300, 15 }, { Y + 306, 12 } }, YASIL, 0, Z, 44);
	D.Torna({ { Y + 160, 42.9 }, { Y + 161, 43.3 }, { Y + 170, 43.3 }, { Y + 171, 42.9 } }, METAL, 0, Z, 44);
	D.Torna({ { Y + 304, 12 }, { Y + 318, 12 }, { Y + 322, 8 }, { Y + 342, 7 }, { Y + 344, 0 } }, METAL, 0, Z, 28);
}
void Rpg7() {
	FSilahModel S(TEXT("rpg7"));
	Hs &G = S.G;
	const int32 T = G.Torna({ { -610, 46 }, { -606, 47.5 }, { -596, 46 }, { -520, 30 }, { -480, 23 }, { -120, 23 }, { -110, 24 }, { 268, 24 }, { 272, 25.5 }, { 288, 25.5 }, { 290, 24.5 } }, METAL, 0, 0, 48);
	G.Kes(T, G.Torna({ { -640, 42 }, { -520, 20.5 }, { 320, 20.5 } }, METAL, 0, 0, 40));
	G.Torna({ { -440, 27 }, { -434, 31 }, { -300, 32.5 }, { -170, 31 }, { -164, 27 } }, LAM, 0, 0, 44); // istilik örtüyü
	for (double Y : { -446., -302., -166. }) G.Boru(Y, Y + 8, 33.4, 23, METAL, 0, 0, 44);
	// tətik qrupu və iki tutacaq
	G.Prof({ { -66, -20 }, { -60, -46 }, { 24, -46 }, { 34, -20 } }, 24, METAL, 2);
	Qoruyucu(G, -44, 12, -44, -78, 12);
	G.Prof(Sap(-58, -40, 36, 96, 14), 30, LAM, 7, 0, 4);
	G.Prof({ { -132, -22 }, { -106, -22 }, { -104, -40 }, { -110, -116 }, { -138, -116 }, { -140, -40 } }, 27, LAM, 7, 0, 4);
	// mexaniki nişan və PGO-7 solda
	G.Prof({ { 196, 22 }, { 214, 22 }, { 208, 88 }, { 202, 88 } }, 5, METAL, 1), OnNisan(G, 205, 80, 92, 12);
	G.Prof({ { -30, 22 }, { -12, 22 }, { -16, 86 }, { -26, 86 } }, 9, METAL, 1), ArxaNisan(G, -21, 82, 92, 20, METAL, 5.4);
	G.Kub({ -30, -20, 30 }, { 18, 50, 14 }, METAL, 2);
	G.Prof({ { -66, 30 }, { -62, 62 }, { 30, 66 }, { 36, 34 } }, 28, METAL, 3, -48);
	G.Torna({ { -126, 21 }, { -120, 23 }, { -84, 22 }, { -80, 15 }, { -60, 15 } }, REZ, -48, 48, 32);
	G.Torna({ { 30, 16 }, { 58, 17.5 }, { 60, 16.5 } }, METAL, -48, 50, 32), G.Torna({ { 60.2, 15 }, { 60.6, 0 } }, SUSE, -48, 50, 32);
	Nq(S, { 0, 292, 0 }, { 0, -74, -86 }, { 0, -124, -82 }, { 0, -610, 0 });
	Pg7(S.Hisse(TEXT("daraq"), { 0, 290, 0 }), 290, 0);
	S.N.Add("daraq_yeri", { 0, 330, -24 });
	Tetik(S, -18, -46);
	S.Yaz();
}
/// Uçan mərmilər, yeni patron gilizləri
void Mermiler() {
	FSilahModel R(TEXT("mermi_rpg"));
	Pg7(R.G, -190, 0);
	R.G.Torna({ { -500, 8 }, { -498, 12 }, { -350, 12 }, { -348, 17 } }, METAL, 0, 0, 24);
	for (int32 I = 0; I < 4; I++) {
		const int32 K = R.G.Prof({ { -500, 10 }, { -500, 96 }, { -470, 90 }, { -440, 12 } }, 1.4, METAL, .2);
		R.G.Don(K, Hs::Y, I * 90 + 45, P3::ZeroVector);
	}
	R.Yaz();
	FSilahModel Q(TEXT("mermi_40"));
	Q.G.Torna({ { -38, 19 }, { -34, 20 }, { 8, 20 }, { 12, 19 }, { 30, 14 }, { 38, 6 }, { 39, 0 } }, YASIL, 0, 0, 32);
	Q.G.Torna({ { -26, 20.4 }, { -25, 20.8 }, { -18, 20.8 }, { -17, 20.4 } }, MIS, 0, 0, 32);
	Q.Yaz();
	struct FG { const TCHAR *Ad; double L, D, B; }; // gilizlər: L gilizin uzunluğu, D dib, B boyun
	for (const FG &X : { FG{ TEXT("p545"), 39.8, 10, 6.3 }, { TEXT("p762x54"), 53.7, 14.4, 8.6 }, { TEXT("p939"), 38.8, 11.3, 9.9 }, { TEXT("p45"), 22.8, 12.1, 12 }, { TEXT("p50ae"), 32.6, 13.9, 13.8 }, { TEXT("p57"), 28.8, 7.9, 6.4 }, { TEXT("p46"), 30.5, 8, 5.3 }, { TEXT("p127"), 99, 20.4, 14.2 } }) {
		FSilahModel P(X.Ad);
		P.G.Ad = TEXT("gilz");
		const double H = X.L * .5;
		P.G.Torna({ { -H, X.D * .5 }, { -H + 1.2, X.D * .5 }, { -H + 1.4, X.D * .43 }, { -H + 2.2, X.D * .43 }, { -H + 2.6, X.D * .5 }, { H * .5, X.D * .47 }, { H * .72, X.B * .5 + .3 }, { H, X.B * .5 + .3 }, { H, X.B * .5 - .2 }, { H * .7, X.B * .4 } }, MIS, 0, 0, 20);
		P.Yaz();
	}
	FSilahModel P(TEXT("p12"));
	P.G.Ad = TEXT("gilz");
	P.G.Torna({ { -35, 11.2 }, { -33.6, 11.2 }, { -33.4, 10.2 }, { -17, 10.2 } }, MIS, 0, 0, 24);
	P.G.Torna({ { -17, 10.1 }, { 33, 10.1 }, { 35, 9.4 }, { 35, 8.6 }, { 30, 8.2 } }, QIRMIZI, 0, 0, 24);
	P.Yaz();
}
} // namespace

void SilahlarTapanca() {
	Tap({ TEXT("glock"), 150, -34, 15, -13, 25.5, 96, 44, 21, METAL, POL, nullptr, 0, 9.9, 29.7, 20, 4.6 });
	Tap({ TEXT("m9"), 176, -34, 15, -13, 27, 98, 44, 16, METAL, METAL, POL, 1, 9.9, 29.7, 20, 4.6 });
	Tap({ TEXT("m1911"), 172, -36, 16, -13, 23.4, 100, 46, 17, METAL, METAL, LAM, 2, 12.1, 32.4, 15, 5.8 });
	Tap({ TEXT("deagle"), 222, -40, 22, -18, 32, 104, 52, 15, NIKEL, NIKEL, POL, 3, 13.9, 40.6, 19, 6.5 });
	Tap({ TEXT("pm"), 118, -30, 14, -12, 23, 84, 42, 16, METAL, METAL, LAM, 4, 9.95, 25, 14, 4.7 });
	Revolver();
}
void SilahlarAgir() { M32(), Rpg7(), Mermiler(); }
