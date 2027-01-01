// AR, AK və HK ailələri. Ölçülər mm, real silahların ümumi ölçülərinə uyğundur.
#include "SilahOrtaq.h"
using namespace Sq;
namespace {
// ------------------------------------------------------------------ AR
struct FAr { const TCHAR *Fayl; double Lule, Sep; int32 Qundaq, On, Nisan; }; // Qundaq 0 sabit A2, 1 sürüşən; On 0 dairəvi, 1 dörd reyli; Nisan 0 mexaniki, 1 holo
void Ar(const FAr &O) {
	FSilahModel S(O.Fayl);
	Hs &G = S.G;
	// üst və alt qəbuledici
	const int32 U = G.Prof({ { -134, -14 }, { -134, 11 }, { -127, 20 }, { -118, 23.5 }, { 62, 23.5 }, { 62, -14 } }, 34, ALUM, 2.2, 0, 3);
	G.Kes(U, { 17, -8, 6.5 }, { 16, 66, 17 });
	G.Prof({ { -137, -14.4 }, { -137, -26 }, { -126, -35 }, { -98, -38 }, { -90, -43 }, { -36, -43 }, { -33, -74 }, { 35, -81 }, { 38, -70 }, { 38, -20 }, { 58, -20 }, { 60, -14.4 } }, 30, ALUM, 2, 0, 3);
	G.Prof({ { -34, -44 }, { -32, -79 }, { 37, -86 }, { 37, -60 }, { 36, -44 } }, 35, ALUM, 2.2, 0, 3);
	G.Torna({ { -139, 18.5 }, { -137, 19.5 }, { -124, 19.5 }, { -122, 18 } }, ALUM, 0, -1, 40);
	for (const P2 &P : L2{ { -122, -20 }, { 48, -19 }, { -66, -28 }, { -88, -26 } }) Pin(G, 31, P.X, P.Y);
	Qoruyucu(G, -93, -34, -42, -70, 11, ALUM);
	for (int32 K = -1; K <= 1; K += 2) {
		G.Torna({ { K * 15, 5.2 }, { K * 18.2, 5.2 } }, METAL, -88, -26, 20, Hs::X);
		G.Kub({ K * 18.2, -80, -26 }, { 2.4, 20, 5 }, METAL, .7);
	}
	G.Kub({ 17, -40, -31 }, { 4, 9, 9 }, METAL, 1.2);
	G.Prof({ { -28, -24 }, { -14, -22 }, { -14, -33 }, { -24, -36 } }, 4, METAL, .8, -16.5);
	const int32 Fa = G.Torna({ { 0, 6 }, { 15, 6 }, { 15.1, 7.2 }, { 21, 7.2 } }, METAL, 0, 0, 24);
	G.Don(Fa, Hs::Z, 152, P3::ZeroVector), G.Kocur(Fa, { 17, -98, 7 });
	G.Prof({ { -56, 1 }, { -44, 1 }, { -44, 16 }, { -54, 16 } }, 7, ALUM, 1.4, 18.5);
	G.Prof({ { -40, -3.5 }, { 26, -3.5 }, { 26, -5.5 }, { -40, -5.5 } }, 13, METAL, .4, 23);
	Tutacaq(G, -92, -38, POL, 27, 94, 24, O.Qundaq == 1);
	Pika(G, 24.8, -126, 62);
	// qundaq
	G.Torna({ { -300, 14.5 }, { -137, 14.5 } }, ALUM, 0, -1, 32);
	if (O.Qundaq == 0) {
		const int32 St = G.Prof({ { -140, 15 }, { -152, 18 }, { -380, 18 }, { -388, 12 }, { -392, -112 }, { -384, -120 }, { -356, -120 }, { -262, -58 }, { -196, -38 }, { -150, -28 }, { -140, -22 } }, 38, POL, 7, 0, 4);
		G.Kes(St, G.Prof({ { -330, -96 }, { -310, -100 }, { -372, -134 }, { -380, -126 } }, 60, POL, 0)), G.Prof({ { -388, 14 }, { -396, 12 }, { -400, -114 }, { -392, -118 } }, 35, REZ, 2, 0, 3);
	} else {
		const int32 St = G.Prof({ { -196, 17 }, { -206, 20 }, { -322, 20 }, { -331, 14 }, { -333, -104 }, { -326, -112 }, { -306, -112 }, { -296, -100 }, { -262, -46 }, { -232, -30 }, { -196, -24 } }, 40, POL, 6, 0, 4);
		G.Kes(St, G.Prof({ { -312, -34 }, { -268, -24 }, { -268, -32 }, { -300, -84 }, { -312, -90 } }, 60, POL, 0));
		G.Prof({ { -331, 16 }, { -338, 14 }, { -340, -106 }, { -333, -110 } }, 36, REZ, 2.5, 0, 3);
	}
	// lülə və ön hissə
	const double Y0 = 62;
	Lule(G, { { Y0, 12.5 }, { Y0 + 30, 12 }, { Y0 + 34, 9.4 }, { O.Sep + 10, 9.4 }, { O.Sep + 11, 8.6 }, { O.Lule - 2, 8.6 }, { O.Lule, 8 } }, 2.9);
	double Nz = 62;
	if (O.On == 0) { // A2: qabırğalı dairəvi sinə, üçbucaq ön nişan
		G.Torna({ { Y0, 27 }, { Y0 + 3, 30 }, { Y0 + 9, 30 }, { Y0 + 11, 27 } }, ALUM, 0, -1, 40);
		TArray<P2> R = { { Y0 + 11, 25 } };
		for (double Y = Y0 + 14; Y < O.Sep - 12; Y += 11) R.Append({ { Y, 27.6 }, { Y + 6.5, 27.4 }, { Y + 8, 25.6 }, { Y + 9.5, 25.6 } });
		R.Add({ O.Sep - 3, 24 });
		G.Torna(R, POL, 0, -1, 36);
		const double F = O.Sep + 22;
		G.Torna({ { O.Sep - 3, 24 }, { O.Sep + 1, 24 }, { O.Sep + 2, 12 } }, ALUM, 0, -1, 32);
		const int32 Fs = G.Prof({ { F - 20, -12 }, { F + 20, -12 }, { F + 20, 10 }, { F + 8, 52 }, { F + 7, 60 }, { F - 7, 60 }, { F - 9, 52 }, { F - 20, 12 } }, 15, METAL, 1.6);
		G.Kes(Fs, G.Prof({ { F - 9, 14 }, { F + 10, 14 }, { F + 2, 42 }, { F - 4, 42 } }, 30, METAL, 0));
		G.Sil(F - 12, F + 12, 11.5, METAL);
		OnNisan(G, F, 58, Nz, 13);
		G.Yay({ 0, F, -22 }, 11, 1.8, 180, 360, METAL);
		G.Sil(Y0 + 30, F, 2.4, METAL, 0, 19, 12);
		// A2 arxa nişan: çıxarılan tutacaqlı
		const int32 Tt = G.Prof({ { -122, 26 }, { 30, 26 }, { 36, 32 }, { 26, 36 }, { -6, 52 }, { -14, 55 }, { -60, 55 }, { -66, 53 }, { -98, 53 }, { -104, 48 }, { -124, 34 } }, 15, ALUM, 2);
		G.Kes(Tt, G.Prof({ { -88, 33 }, { 6, 33 }, { -12, 45 }, { -80, 45 } }, 40, ALUM, 1.5));
		for (int32 K = -1; K <= 1; K += 2) G.Prof({ { -100, 48 }, { -70, 48 }, { -76, 68 }, { -94, 69 } }, 2.6, ALUM, .8, K * 9);
		const int32 Dy = G.Boru(-86, -83.4, 5.6, 2.4, METAL, 0, Nz, 32);
		(void)Dy;
		G.Kub({ 0, -84.6, 55 }, { 7, 2.6, 7 }, METAL, .3);
		G.Sil(9, 15, 7, METAL, -84, 64, 24, Hs::X);
	} else {
		const int32 Hg = G.Torna({ { Y0, 22 }, { Y0 + 3, 23.6 }, { O.Sep - 3, 23.6 }, { O.Sep, 22 } }, ALUM, 0, -1, 8);
		G.Don(Hg, Hs::Y, 22.5, { 0, 0, -1 });
		Pika(G, 24.8, Y0 + 1, O.Sep - 2);
		for (double B : { 90.0, 180.0, 270.0 }) PikaYan(G, B, 23.6, Y0 + 14, O.Sep - 6, ALUM, -1);
		G.Kub({ 0, O.Sep + 16, 6 }, { 20, 30, 34 }, METAL, 2.4);
		G.Sil(O.Sep + 2, O.Sep + 46, 6, METAL, 0, 19, 20);
		// şaquli tutacaq
		G.Torna({ { -112, 13 }, { -109, 15.5 }, { -92, 15.5 }, { -84, 14 }, { -50, 15 }, { -40, 17 }, { -38, 15 } }, POL, 0, O.Sep - 70, 28, Hs::Z);
		G.Kub({ 0, O.Sep - 70, -34 }, { 30, 44, 12 }, POL, 2);
	}
	Alovsonduren(G, O.Lule);
	if (O.Nisan == 1) {
		Nz = 66;
		Holo(G, -10, Nz, 28);
		OnNisan(G, O.Sep - 18, 32, 50, 16, ALUM);
		ArxaNisan(G, -112, 30, 48, 18, ALUM);
	}
	S.N.Add("agiz", { 0, O.Lule + 46, 0 }), S.N.Add("sag_el", { 0, -96, -72 }), S.N.Add("sol_el", { 0, O.On ? O.Sep - 86 : 170, O.On ? -58 : -28 }), S.N.Add("gilz", { 22, -10, 7 });
	Daraq(S, 2, -52, 60, 136, 22.6, 4, 24, O.On ? POL : ALUM, 2, POL);
	S.H.Last()->Kocur(0, { 0, 0, 0 });
	for (int32 J = 0; J < 2; J++) Patron(*S.H.Last(), { J ? -5.0 : 5.0, -27, -30.5 - J * 5.5 }, 57, 9.5, 5.9);
	Hs &B = S.Hisse(TEXT("surgu"), P3::ZeroVector);
	B.Torna({ { -100, 11.6 }, { 26, 11.6 } }, PARLAQ, 0, 2, 32), B.Kub({ 9, -20, 8 }, { 5, 24, 3 }, METAL, .6);
	Hs &C = S.Hisse(TEXT("cekme"), P3::ZeroVector);
	C.Kub({ 0, -139, 17 }, { 44, 9, 8 }, ALUM, 1.8, 3), C.Kub({ 0, -110, 20 }, { 12, 60, 4 }, ALUM, .5), C.Kub({ -18, -140, 17 }, { 12, 13, 9 }, METAL, 1.5);
	Tetik(S, -62, -42);
	S.Yaz();
}

// ------------------------------------------------------------------ AK
struct FAk {
	const TCHAR *Fayl;
	double Lule;          ///< lülənin ağzı
	int32 Qundaq = 0;     ///< 0 qatlanan polimer, 1 çərçivə (AKS), 2 sürüşən (AK-12), 3 dayaqlı geniş (RPK)
	int32 Nov = 0;        ///< 0 tam, 1 qısa (AKS-74U), 2 müasir (AK-12), 3 pulemyot, 4 ov (Saiqa), 5 Vityaz, 6 Bizon
	const TCHAR *Pm = POL;
};
void Ak(const FAk &O) {
	FSilahModel S(O.Fayl);
	Hs &G = S.G;
	const bool bQisa = O.Nov == 1, bYeni = O.Nov == 2, bPist = O.Nov >= 5;
	double Nz = 47.5;
	G.Prof({ { -178, -46 }, { -178, 2 }, { 72, 2 }, { 72, -30 }, { 66, -44 }, { 44, -48 }, { -36, -48 }, { -60, -46 } }, 33, METAL, 1.6, 0, 3);
	const int32 Cp = G.Torna({ { -172, 17.5 }, { -168, 18.6 }, { 26, 18.6 }, { 30, 17 } }, METAL, 0, 3.5, 40);
	if (!bYeni)
		for (double Y : { -150., -128., -106., -84., -62., -40. }) G.Torna({ { Y - 3, 18.4 }, { Y - 1.5, 19.8 }, { Y + 1.5, 19.8 }, { Y + 3, 18.4 } }, METAL, 0, 3.5, 40);
	G.Kes(Cp, { 16, -22, 8 }, { 12, 86, 13 });
	G.Torna({ { -176, 5 }, { -170, 5 } }, METAL, 0, 14, 20);
	G.Prof({ { -96, -6 }, { -90, 2 }, { -80, 2 }, { 20, -3 }, { 20, -9 }, { -84, -14 }, { -94, -12 } }, 2.2, METAL, .6, 18);
	G.Torna({ { 16, 7 }, { 19.6, 7 } }, METAL, -88, -6, 24, Hs::X);
	G.Kub({ 20.5, 14, -8 }, { 5, 8, 9 }, METAL, 1.2);
	for (const P2 &P : L2{ { -60, -22 }, { -34, -20 }, { -88, -24 }, { 58, -14 }, { 58, -34 }, { -160, -16 }, { -160, -34 }, { 30, -14 } }) Pin(G, 33.6, P.X, P.Y);
	G.Torna({ { -17.4, 8 }, { -16.4, 8 } }, METAL, 20, -26, 24, Hs::X);
	// yan rey (AK-74M, Saiqa...)
	if (!bQisa) G.Prof({ { -96, -14 }, { -20, -14 }, { -20, -2 }, { -96, -2 } }, 7, METAL, 1.2, -19);
	G.Prof({ { -40, -48 }, { -36, -72 }, { -31, -74 }, { -29, -48 } }, 9, METAL, 1);
	Qoruyucu(G, -97, -40, -47, -76, 12);
	Tutacaq(G, -92, -45, O.Pm, 29, bYeni ? 98 : 94, 20, bYeni);
	// qundaq
	double Dib = -421;
	if (O.Qundaq == 0) {
		const int32 I = G.Prof({ { -176, 0 }, { -190, 3 }, { -404, -14 }, { -414, -20 }, { -418, -138 }, { -410, -144 }, { -392, -140 }, { -300, -84 }, { -236, -56 }, { -200, -46 }, { -176, -43 } }, 34, O.Pm, 7, 0, 4);
		G.Kes(I, G.Prof({ { -300, -30 }, { -240, -24 }, { -240, -34 }, { -300, -52 } }, 31, O.Pm, 0, 34));
		G.Prof({ { -412, -16 }, { -420, -18 }, { -424, -142 }, { -414, -146 } }, 33, REZ, 2);
		G.Kub({ 0, -180, -22 }, { 30, 12, 40 }, METAL, 1.5);
		Dib = -422;
	} else if (O.Qundaq == 1) { // üçbucaq çərçivə
		G.Kub({ 0, -182, -22 }, { 28, 14, 38 }, METAL, 2);
		G.Mil({ { 0, -186, -10 }, { 0, -396, -14 }, { 0, -408, -22 }, { 0, -412, -116 }, { 0, -404, -124 }, { 0, -390, -120 }, { 0, -210, -38 }, { 0, -188, -36 } }, 5.5, METAL, 14);
		G.Prof({ { -402, -14 }, { -412, -16 }, { -418, -122 }, { -408, -126 } }, 27, METAL, 2);
		Dib = -417;
	} else if (O.Qundaq == 2) {
		G.Sil(-330, -176, 14.5, ALUM, 0, -16, 32);
		const int32 I = G.Prof({ { -226, 4 }, { -236, 8 }, { -356, 8 }, { -364, 2 }, { -368, -122 }, { -360, -128 }, { -342, -126 }, { -330, -112 }, { -284, -56 }, { -252, -42 }, { -226, -38 } }, 38, O.Pm, 6, 0, 4);
		G.Kes(I, G.Prof({ { -346, -44 }, { -292, -44 }, { -334, -98 }, { -346, -104 } }, 60, O.Pm, 0));
		G.Prof({ { -364, 4 }, { -374, 2 }, { -378, -122 }, { -367, -126 } }, 36, REZ, 3);
		Dib = -376;
	} else {
		G.Prof({ { -176, 0 }, { -200, 2 }, { -236, -4 }, { -300, 0 }, { -420, -6 }, { -428, -12 }, { -432, -136 }, { -424, -144 }, { -396, -140 }, { -330, -116 }, { -280, -60 }, { -230, -46 }, { -176, -43 } }, 38, O.Pm, 8, 0, 4);
		G.Prof({ { -426, -8 }, { -434, -10 }, { -438, -140 }, { -428, -146 } }, 35, METAL, 2);
		Dib = -436;
	}
	// qaz bloku, lülə, sinə
	const double Qz = bQisa ? 176 : (bPist ? 190 : 280), On = bQisa ? 176 : (O.Nov == 4 || bPist ? O.Lule - 26 : (bYeni ? O.Lule - 22 : O.Lule - 31));
	const double Rl = O.Nov == 4 ? 12 : (O.Nov == 3 ? 9.2 : 7.6);
	Lule(G, { { 60, 14 }, { 72, 14 }, { 74, Rl + 3 }, { 120, Rl + 2.6 }, { FMath::Min(Qz, O.Lule - 30), Rl + .6 }, { O.Lule - 2, Rl }, { O.Lule, Rl - .7 } }, O.Nov == 4 ? 9.2 : (bPist ? 4.6 : 3.2));
	if (!bPist) G.Torna({ { 116, 8.5 }, { Qz + 4, 8.5 } }, METAL, 0, 24, 28);
	if (bQisa) {
		G.Prof({ { 70, -10 }, { 70, 20 }, { 120, 20 }, { 120, -10 } }, 25, METAL, 2);
	} else if (!bYeni) {
		G.Prof({ { 70, -10 }, { 70, 20 }, { 76, 34 }, { 112, 34 }, { 120, 18 }, { 120, -10 } }, 25, METAL, 2, 0, 3);
		G.Prof({ { 74, 34 }, { 74, 40 }, { 108, 45 }, { 146, 39 }, { 146, 35 }, { 112, 35 } }, 15, METAL, .8);
		ArxaNisan(G, 78, 39, Nz, 15);
	} else G.Prof({ { 70, -10 }, { 70, 22 }, { 120, 22 }, { 120, -10 } }, 26, METAL, 2);
	// sinə
	const TCHAR *Sm = bYeni ? ALUM : O.Pm;
	if (O.Nov != 6) {
		const double Y1 = bQisa ? 168 : (bPist ? 186 : (bYeni ? 262 : 218));
		if (bYeni) {
			G.ProfY({ { -22, 14 }, { -22, -22 }, { -14, -31 }, { 14, -31 }, { 22, -22 }, { 22, 14 }, { 14, 30 }, { -14, 30 } }, 80, Y1, Sm, 2);
			Pika(G, 33, -160, Y1 - 2);
			G.ProfY({ { -17, 8 }, { 17, 8 }, { 12, 30.5 }, { -12, 30.5 } }, -168, 78, METAL, 2);
			PikaYan(G, 180, 31, 96, Y1 - 8);
			for (int32 K = -1; K <= 1; K += 2)
				for (double Y = 100; Y < Y1 - 30; Y += 38) G.Kub({ K * 22.0, Y + 12, -2 }, { 3, 26, 9 }, REZ, 1.2);
		} else {
			G.Prof({ { 80, -6 }, { 80, -26 }, { 92, -33 }, { (80 + Y1) * .5, -35 }, { Y1 - 6, -29 }, { Y1, -22 }, { Y1, -6 } }, 46, Sm, 8, 0, 4);
			G.Prof({ { 78, 3 }, { 78, -30 }, { 84, -30 }, { 84, 3 } }, 40, METAL, 1.5);
			G.Prof({ { Y1 - 2, 8 }, { Y1 - 2, -27 }, { Y1 + 6, -27 }, { Y1 + 6, 8 } }, 36, METAL, 1.5);
			G.Torna({ { 122, 17.5 }, { 128, 19.5 }, { Y1 - 14, 19 }, { Y1 - 6, 16.5 } }, Sm, 0, bPist ? 14 : 21, 28);
			for (double Y = 138; Y < Y1 - 24; Y += 20)
				for (int32 K = -1; K <= 1; K += 2) G.Kub({ K * 18.4, Y, 24 }, { 8, 9, 4 }, REZ, 1.6);
			for (int32 J = 0; J < 4; J++) G.Prof({ { 100, -12 - J * 5.5 }, { Y1 - 12, -12 - J * 5.5 }, { Y1 - 12, -9.6 - J * 5.5 }, { 100, -9.6 - J * 5.5 } }, 47.4, Sm, .6); // üfüqi qabırğalar
		}
	}
	if (!bPist && !bQisa) G.Prof({ { Qz - 16, -9 }, { Qz - 16, 8 }, { Qz, 34 }, { Qz + 16, 34 }, { Qz + 24, 10 }, { Qz + 24, -9 } }, 20, METAL, 2.2, 0, 3);
	// ön nişan
	if (bYeni) {
		Nz = 56;
		G.Prof({ { On - 16, -10 }, { On - 16, 14 }, { On - 6, 36 }, { On + 8, 36 }, { On + 14, 12 }, { On + 14, -10 } }, 20, METAL, 2);
		G.Torna({ { Qz - 20, 12 }, { Qz + 4, 12 } }, METAL, 0, 21, 28);
		OnNisan(G, On, 34, Nz, 17);
		G.Kub({ 0, -148, 44 }, { 24, 22, 12 }, ALUM, 2);
		G.Boru(-151, -147, 6.6, 2.8, METAL, 0, Nz, 32);
		G.Kub({ 0, -149, 49 }, { 8, 4, 5 }, METAL, .5);
	} else if (bQisa) {
		Nz = 42;
		G.Prof({ { On - 14, -10 }, { On - 14, 30 }, { On - 6, 36 }, { On + 8, 36 }, { On + 16, 12 }, { On + 16, -10 } }, 21, METAL, 2);
		OnNisan(G, On, 32, Nz, 17);
		G.Kub({ 0, -18, 24 }, { 20, 20, 8 }, METAL, 1.5);
		ArxaNisan(G, -18, 26, Nz, 16);
		G.Torna({ { O.Lule - 8, 11 }, { O.Lule, 14.5 }, { O.Lule + 30, 14.5 }, { O.Lule + 34, 13.5 }, { O.Lule + 62, 17 }, { O.Lule + 64, 16.4 } }, METAL, 0, 0, 36);
		const int32 Kn = G.Son();
		G.Kes(Kn, G.Torna({ { O.Lule + 30, 5 }, { O.Lule + 70, 15.4 } }, METAL, 0, 0, 28));
	} else {
		G.Prof({ { On - 19, -10 }, { On - 19, 12 }, { On - 7, 30 }, { On + 9, 30 }, { On + 15, 12 }, { On + 15, -10 } }, 19, METAL, 2, 0, 3);
		OnNisan(G, On, 29, Nz, 17);
		if (O.Nov == 0) G.Torna({ { 222, 2.6 }, { On - 6, 2.6 }, { On - 2, 3.6 }, { On + 4, 3.6 } }, METAL, 0, -15, 12);
	}
	double Ag = O.Lule + 4;
	if (O.Nov == 0 || bYeni) { // iki kameralı kompensator
		const int32 K = G.Torna({ { O.Lule - 4, 10 }, { O.Lule - 2, 12 }, { O.Lule + 30, 12 }, { O.Lule + 32, 13 }, { O.Lule + 76, 13 }, { O.Lule + 78, 12 } }, METAL, 0, 0, 36);
		G.Kes(K, G.Torna({ { O.Lule + 20, 5 }, { O.Lule + 90, 5 } }, METAL, 0, 0, 20));
		G.Kes(K, { 0, O.Lule + 42, 0 }, { 40, 12, 14 });
		G.Kes(K, { 0, O.Lule + 62, 0 }, { 40, 12, 14 });
		Ag = O.Lule + 78;
	} else if (O.Nov == 3) {
		Alovsonduren(G, O.Lule, 10.5, 50, 4);
		Ikiayaq(G, On - 56, -14, 250, true);
		Ag = O.Lule + 50;
	} else if (bQisa) Ag = O.Lule + 64;
	else if (bPist) {
		const int32 K = G.Torna({ { O.Lule - 4, 9.4 }, { O.Lule, 11 }, { O.Lule + 40, 11 }, { O.Lule + 42, 10 } }, METAL, 0, 0, 30);
		G.Kes(K, G.Torna({ { O.Lule + 10, 5.6 }, { O.Lule + 60, 5.6 } }, METAL, 0, 0, 20));
		for (double Y : { 14., 26. }) G.Kes(K, { 0, O.Lule + Y, 0 }, { 40, 7, 9 });
		Ag = O.Lule + 42;
	}
	S.N.Add("agiz", { 0, Ag, 0 }), S.N.Add("sag_el", { 0, -101, -82 }), S.N.Add("sol_el", { 0, bQisa ? 126 : 150, O.Nov == 6 ? -66 : -36 }), S.N.Add("gilz", { 20, -10, 8 });
	// daraq
	if (O.Nov == 6) { // Bizon: 64 patronluq şnek daraq
		Hs &D = S.Hisse(TEXT("daraq"), { 0, 60, -48 });
		D.Torna({ { 6, 27 }, { 9, 30 }, { 40, 30 }, { 42, 28.6 }, { 226, 28.6 }, { 228, 30 }, { 246, 30 }, { 250, 26 } }, POL, 0, -48, 40);
		for (double Y = 52; Y < 220; Y += 14) D.Torna({ { Y, 28.4 }, { Y + 1, 29.6 }, { Y + 6, 29.6 }, { Y + 7, 28.4 } }, POL, 0, -48, 40);
		D.Prof({ { -8, -36 }, { 30, -36 }, { 30, -60 }, { 10, -66 } }, 24, METAL, 2);
		S.N.Add("daraq_yeri", { 0, 130, -60 });
	} else if (O.Nov == 5) Daraq(S, 6, -48, 34, 150, 21, 5, 4, POL, 1);
	else if (O.Nov == 4) Daraq(S, 8, -46, 72, 138, 29, 6, 6, POL, 2);
	else if (O.Nov == 3) Daraq(S, 6, -46, 62, 226, 24, 8, 62, O.Pm, 3);
	else Daraq(S, 6, -46, 62, 170, 24, 8, bYeni ? 24 : 32, O.Pm, 3);
	if (O.Nov == 4) {
		const int32 I = S.H.Last()->Torna({ { -24, 10.5 }, { 30, 10.2 } }, QIRMIZI, 0, -32, 24);
		(void)I;
	} else if (O.Nov < 4)
		for (int32 J = 0; J < 2; J++) Patron(*S.H.Last(), { J ? -5.2 : 5.2, -24, -30.0 - J * 6 }, 57, 10, 5.6, UCLUQ, 2);
	Hs &B = S.Hisse(TEXT("surgu"), P3::ZeroVector);
	B.Torna({ { -66, 14.5 }, { 22, 14.5 } }, PARLAQ, 0, 5, 32), B.Torna({ { 14, 4.2 }, { 38, 4.6 }, { 41, 6 }, { 46, 6 }, { 47, 4 } }, METAL, 8, 8, 20, Hs::X), B.Kub({ 15, 6, 8 }, { 10, 18, 9 }, METAL, 1.5);
	Tetik(S, -64, -47);
	S.Yaz();
	UE_LOG(LogTaktiki, Display, TEXT("%s: nişan %.1f, dib %.0f"), O.Fayl, Nz, Dib);
}

// ------------------------------------------------------------------ HK (MP5, G3)
void Hk(const TCHAR *Fayl, bool bG3) {
	FSilahModel S(Fayl);
	Hs &G = S.G;
	const double K = bG3 ? 1.18 : 1, Ar = bG3 ? -190 : -150, Nz = bG3 ? 54 : 50, Lu = bG3 ? 470 : 232, On = bG3 ? 400 : 196;
	// ştamplanmış qəbuledici: üst boru + qutu
	const int32 Ust = G.ProfY({ { -15, -18 }, { 15, -18 }, { 17, -4 }, { 15, 12 }, { 9, 20 }, { -9, 20 }, { -15, 12 }, { -17, -4 } }, Ar, 96, METAL, 2.4);
	G.Kes(Ust, { 16, -4, 4 }, { 14, bG3 ? 74.0 : 56.0, 15 });
	for (int32 X = -1; X <= 1; X += 2) { // basma qabırğalar
		G.Kub({ X * 16.6, (Ar + 30) * .5, -7 }, { 3, FMath::Abs(Ar) - 70, 5 }, METAL, 1.2);
		G.Kub({ X * 16.4, 66, 3 }, { 3, 50, 7 }, METAL, 1.4);
	}
	G.Torna({ { 30, 12 }, { On + 8, 12 }, { On + 10, 10.5 } }, METAL, 0, 25, 32); // qoşma borusu
	G.ProfY({ { -13, 16 }, { 13, 16 }, { 9, 30 }, { -9, 30 } }, 24, 92, METAL, 2);
	// tətik qrupu: polimer
	G.Prof({ { Ar + 20, -18 }, { Ar + 20, -34 }, { -86, -44 }, { -30, -44 }, { -22, -40 }, { -22, -18 } }, 32, POL, 2.4, 0, 3);
	Qoruyucu(G, -84, -28, -42, -74, 13, POL);
	Tutacaq(G, -84, -40, POL, 30, 96, 20);
	for (int32 X = -1; X <= 1; X += 2) {
		G.Sil(X * 16, X * 20, 6, METAL, -72, -30, 20, Hs::X);
		G.Kub({ X * 19.4, -62, -30 }, { 2.6, 20, 5 }, METAL, .8);
	}
	Pin(G, 33, -40, -28, 3.4), Pin(G, 33, Ar + 28, -24, 3.4);
	// daraq yuvası
	G.Prof({ { -18, -16 }, { -18, -56 }, { bG3 ? 66. : 30., -60 }, { bG3 ? 70. : 34., -16 } }, bG3 ? 31 : 27, METAL, 2);
	G.Prof({ { -26, -44 }, { -19, -44 }, { -19, -62 }, { -24, -62 } }, 12, METAL, 1);
	// lülə və sinə
	Lule(G, { { 80, 13 }, { 100, 12 }, { 110, 9.5 }, { Lu - 3, bG3 ? 9. : 8. }, { Lu, bG3 ? 8. : 7. } }, bG3 ? 4 : 4.7);
	const double Sn = On - (bG3 ? 12 : 18);
	G.ProfY({ { -19, 8 }, { -23, -8 }, { -21, -26 }, { -12, -34 }, { 12, -34 }, { 21, -26 }, { 23, -8 }, { 19, 8 }, { 13, 16 }, { -13, 16 } }, 84, Sn, POL, 4);
	for (int32 X = -1; X <= 1; X += 2)
		for (double Y = 100; Y < Sn - 16; Y += 13) G.Kub({ X * 21.8, Y, -10 }, { 4, 6, 26 }, POL, 1.4);
	// ön nişan: halqa içində
	G.Prof({ { On - 8, -12 }, { On + 12, -12 }, { On + 10, 34 }, { On - 6, 34 } }, 17, METAL, 2);
	G.Boru(On - 9, On + 9, 13, 10.6, METAL, 0, Nz - 1);
	G.Torna({ { 34, 1.9 }, { Nz - .2, 1.3 }, { Nz, 1.1 } }, METAL, 0, On, 12, Hs::Z);
	// arxa nişan: baraban
	const double Rn = Ar + 34;
	G.Kub({ 0, Rn, 24 }, { 22, 30, 12 }, METAL, 2);
	G.Torna({ { 28, 10 }, { Nz - 9, 10 }, { Nz - 7, 9 } }, METAL, 0, Rn, 32, Hs::Z);
	G.Boru(Rn - 3, Rn + 3, 7.6, 3, METAL, 0, Nz, 32);
	for (int32 X = -1; X <= 1; X += 2) G.Prof({ { Rn - 12, 29 }, { Rn + 12, 29 }, { Rn + 7, Nz - 2 }, { Rn - 7, Nz - 2 } }, 2.6, METAL, .8, X * 12);
	// qundaq
	const double D = bG3 ? -440 : -400;
	G.Prof({ { Ar + 2, 20 }, { Ar - 12, 20 }, { D + 30, 10 }, { D + 8, 8 }, { D, 2 }, { D - 4, -116 }, { D + 4, -124 }, { D + 24, -122 }, { Ar - 70, -60 }, { Ar - 20, -40 }, { Ar + 2, -38 } }, 36, POL, 8, 0, 4);
	G.Prof({ { D + 3, 8 }, { D - 8, 5 }, { D - 13, -118 }, { D, -126 } }, 34, REZ, 3);
	G.Kub({ 0, Ar - 2, -8 }, { 37, 10, 56 }, METAL, 2);
	if (bG3) Alovsonduren(G, Lu, 11, 46, 6);
	else
		for (int32 X = 0; X < 3; X++) { // ağızdakı üç çıxıntı
			const int32 I = G.Kub({ 9, Lu - 18, 0 }, { 5, 6, 5 }, METAL, .8);
			G.Don(I, Hs::Y, 90 + X * 120, P3::ZeroVector);
		}
	S.N.Add("agiz", { 0, Lu + (bG3 ? 46 : 2), 0 }), S.N.Add("sag_el", { 0, -94, -76 }), S.N.Add("sol_el", { 0, bG3 ? 190. : 142., -34 }), S.N.Add("gilz", { 20, -6, 6 });
	if (bG3) Daraq(S, 24, -50, 80, 112, 26, 1, 0, METAL, 2);
	else Daraq(S, 8, -50, 34, 182, 20, 3, 34, METAL, 1);
	for (int32 J = 0; J < 2; J++) Patron(*S.H.Last(), { J ? -4.5 : 4.5, bG3 ? -12. : -6., (bG3 ? -34. : -36.) - J * 7 }, bG3 ? 71 : 29.7, bG3 ? 11.9 : 9.9, bG3 ? 7.8 : 9);
	Hs &B = S.Hisse(TEXT("surgu"), P3::ZeroVector);
	B.Torna({ { -70, 12.6 }, { 38, 12.6 } }, PARLAQ, 0, 3, 32);
	Hs &C = S.Hisse(TEXT("cekme"), P3::ZeroVector); // qoşma dəstəyi: solda, qabaqda
	const double Cy = On - 34;
	C.Torna({ { -48, 7.5 }, { -46, 8.5 }, { -22, 7 }, { -12, 5 }, { -9, 5 } }, POL, Cy, 25, 22, Hs::X);
	C.Sil(Cy - 10, Cy + 10, 9, METAL, 0, 25, 24);
	Tetik(S, -58, -42);
	S.Yaz();
	(void)K;
}
} // namespace

void SilahlarAr() {
	Ar({ TEXT("m16"), 540, 372, 0, 0, 0 });
	Ar({ TEXT("hk416"), 400, 322, 1, 1, 1 });
}
void SilahlarAk() {
	Ak({ TEXT("ak74"), 414, 0, 0 });
	Ak({ TEXT("aks74u"), 206, 1, 1, LAM });
	Ak({ TEXT("ak12"), 414, 2, 2 });
	Ak({ TEXT("rpk"), 590, 3, 3 });
	Ak({ TEXT("saiqa"), 430, 0, 4 });
	Ak({ TEXT("vityaz"), 250, 1, 5 });
	Ak({ TEXT("bizon"), 250, 1, 6 });
}
void SilahlarHk() {
	Hk(TEXT("mp5"), false);
	Hk(TEXT("g3"), true);
}

namespace Hazirliq {
void Silahlar() {
	FString Yln; // -Silah=Ar,Ak: yalnız seçilən qruplar
	FParse::Value(FCommandLine::Get(), TEXT("-Silah="), Yln, false);
	TArray<FString> L;
	Yln.ParseIntoArray(L, TEXT(","));
	auto Et = [&](const TCHAR *Ad, void (*F)()) {
		if (!L.Num() || L.Contains(Ad)) F();
	};
	Et(TEXT("Ar"), SilahlarAr);
	Et(TEXT("Ak"), SilahlarAk);
	Et(TEXT("Hk"), SilahlarHk);
	Et(TEXT("Tufeng"), SilahlarTufeng);
	Et(TEXT("Pp"), SilahlarPp);
	Et(TEXT("Pulemyot"), SilahlarPulemyot);
	Et(TEXT("Snayper"), SilahlarSnayper);
	Et(TEXT("Ov"), SilahlarOv);
	Et(TEXT("Tapanca"), SilahlarTapanca);
	Et(TEXT("Agir"), SilahlarAgir);
}
} // namespace Hazirliq
