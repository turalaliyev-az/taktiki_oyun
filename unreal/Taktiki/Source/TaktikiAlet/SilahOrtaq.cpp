#include "SilahOrtaq.h"

namespace Sq {
L2 Miq(L2 P, double K) {
	for (P2 &X : P) X *= K;
	return P;
}
void Pika(Hs &H, double Z, double Y0, double Y1, const TCHAR *M, double X) {
	H.Prof({ { Y0, Z - 3 }, { Y1, Z - 3 }, { Y1, Z + 3.2 }, { Y0, Z + 3.2 } }, 15.6, M, .3, X, 1);
	const L2 D = { { -10.6, 2.6 }, { -10.6, 4.4 }, { -8.2, 7.6 }, { 8.2, 7.6 }, { 10.6, 4.4 }, { 10.6, 2.6 } };
	L2 P;
	for (const P2 &A : D) P.Add({ A.X + X, A.Y + Z });
	for (double Y = Y0 + .4; Y + 5 < Y1; Y += 10) H.ProfY(P, Y, Y + 5.1, M, .45);
}
void PikaYan(Hs &H, double Bucaq, double R, double Y0, double Y1, const TCHAR *M, double Oz) {
	const int32 I0 = H.Son();
	Pika(H, R, Y0, Y1, M);
	for (int32 I = I0 + 1; I <= H.Son(); I++) {
		H.Don(I, Hs::Y, Bucaq, P3::ZeroVector);
		H.Kocur(I, { 0, 0, Oz });
	}
}
void Pin(Hs &H, double En, double Y, double Z, double R, const TCHAR *M) { H.Torna({ { -En / 2 - .6, R * .7 }, { -En / 2 - .2, R }, { En / 2 + .2, R }, { En / 2 + .6, R * .7 } }, M, Y, Z, 18, Hs::X); }
void Patron(Hs &H, const P3 &P, double L, double D, double B, const TCHAR *M, double Egim) {
	const double G = L * .66, X = P.X, Y = P.Y, Z = P.Z;
	const int32 A = H.Torna({ { Y, D * .5 }, { Y + 1.2, D * .5 }, { Y + 1.4, D * .43 }, { Y + 2.2, D * .43 }, { Y + 2.6, D * .5 }, { Y + G * .78, D * .47 }, { Y + G * .88, B * .5 + .3 }, { Y + G, B * .5 + .3 } }, MIS, X, Z, 18);
	const int32 C = H.Torna({ { Y + G - .5, B * .5 }, { Y + G + (L - G) * .35, B * .49 }, { Y + G + (L - G) * .7, B * .33 }, { Y + L, B * .06 } }, M, X, Z, 18);
	if (Egim != 0) H.Don(A, Hs::X, Egim, P), H.Don(C, Hs::X, Egim, P);
}
void Durbin(Hs &H, double Y, double Z, double L, double R, double Ro, double Re, const TCHAR *M) {
	H.Torna({ { Y - L * .5, Re * .82 }, { Y - L * .5 + 4, Re }, { Y - L * .5 + 42, Re }, { Y - L * .5 + 58, R }, { Y + L * .5 - 85, R }, { Y + L * .5 - 60, Ro }, { Y + L * .5 - 3, Ro }, { Y + L * .5, Ro * .96 } }, M, 0, Z, 48);
	for (double K = Y - L * .5 + 8; K < Y - L * .5 + 36; K += 4) H.Boru(K, K + 2, Re + .8, Re - 1, M, 0, Z, 40);
	H.Torna({ { Y + L * .5 + .3, 0 }, { Y + L * .5 + .35, Ro * .88 } }, SUSE, 0, Z, 40);
	H.Torna({ { Y - L * .5 - .35, Re * .74 }, { Y - L * .5 - .3, 0 } }, SUSE, 0, Z, 40);
	const double C = Y - 6;
	H.Torna({ { C - 19, R + 2.5 }, { C - 17, R + 4 }, { C + 17, R + 4 }, { C + 19, R + 2.5 } }, M, 0, Z, 40);
	H.Torna({ { Z + R, 11 }, { Z + R + 9, 11 }, { Z + R + 9, 12.5 }, { Z + R + 20, 12.5 }, { Z + R + 21, 11.5 } }, M, 0, C, 36, Hs::Z);
	H.Torna({ { R, 11 }, { R + 8, 11 }, { R + 8, 12.5 }, { R + 18, 12.5 }, { R + 19, 11.5 } }, M, C, Z, 36, Hs::X);
	H.Torna({ { -R - 15, 11 }, { -R - 14, 12 }, { -R, 12 } }, M, C, Z, 36, Hs::X);
}
void Halqa(Hs &H, double Y, double Z, double R, double Zr, const TCHAR *M) {
	H.Boru(Y - 9, Y + 9, R + 4, R - .5, M, 0, Z);
	H.Kub({ 0, Y, (Z - R + Zr) / 2 + 3 }, { 18, 18, Z - R - Zr + 6 }, M, 1.2);
	H.Kub({ 0, Y, Zr + 4 }, { 30, 20, 9 }, M, 1);
	for (int32 K = -1; K <= 1; K += 2) H.Torna({ { K * (R + 1) - 4, 2.6 }, { K * (R + 1) + 4, 2.6 } }, METAL, Y, Z, 12, Hs::X);
}
void Kolimator(Hs &H, double Y, double Z, double Zr) {
	H.Boru(Y - 24, Y + 24, 20.2, 18, ALUM, 0, Z);
	H.Boru(Y - 26, Y - 20, 21.2, 18.4, ALUM, 0, Z);
	H.Boru(Y + 19, Y + 27, 21.4, 18.4, ALUM, 0, Z);
	H.Prof({ { Y - 20, Zr - 1 }, { Y + 20, Zr - 1 }, { Y + 16, Z - 18.5 }, { Y - 16, Z - 18.5 } }, 17, ALUM, 1.2);
	H.Kub({ 0, Y, Zr + 3.5 }, { 31, 42, 10 }, ALUM, 1.2);
	H.Torna({ { 14, 4.2 }, { 21, 4.2 } }, METAL, Y, Zr + 3.5, 20, Hs::X);
	H.Torna({ { Z + 18.5, 7.5 }, { Z + 26, 7.5 }, { Z + 27, 6.5 } }, ALUM, 0, Y - 8, 28, Hs::Z);
	H.Torna({ { 18.5, 7.5 }, { 27, 7.5 }, { 28, 6.5 } }, ALUM, Y - 8, Z, 28, Hs::X);
	H.Torna({ { Y + 16, 0 }, { Y + 16.4, 17.9 } }, SUSE, 0, Z, 40);
}
void Holo(Hs &H, double Y, double Z, double Zr) {
	H.Kub({ 0, Y, Zr + 6 }, { 30, 92, 13 }, ALUM, 1.4);
	H.Kub({ 0, Y - 30, Zr + 15 }, { 30, 30, 12 }, ALUM, 2);
	const int32 I = H.Prof({ { Y - 4, Zr + 10 }, { Y + 44, Zr + 10 }, { Y + 40, Z + 20 }, { Y + 2, Z + 20 } }, 38, ALUM, 2.2);
	H.Kes(I, { 0, Y + 20, Z }, { 31, 90, 31 });
	H.Kub({ 0, Y + 34, Z }, { 31.4, 1, 31.4 }, SUSE, 0);
	H.Torna({ { 15, 4 }, { 19, 4 } }, METAL, Y - 24, Zr + 8, 20, Hs::X);
}
void Lule(Hs &H, const L2 &Pr, double Ic, const TCHAR *M, double Z, int32 Seg) {
	const int32 I = H.Torna(Pr, M, 0, Z, Seg);
	const double Y = Pr.Last().X;
	H.Kes(I, H.Torna({ { Y - 30, Ic }, { Y + 5, Ic } }, M, 0, Z, 20));
}
void Alovsonduren(Hs &H, double Y, double R, double L, int32 Yariq) {
	const int32 I = H.Torna({ { Y - 4, R - 2 }, { Y - 2, R }, { Y + 8, R }, { Y + 10, R - .5 }, { Y + L - 2, R - .5 }, { Y + L, R - 1.3 } }, METAL, 0, 0, 32);
	H.Kes(I, H.Torna({ { Y + 10, R * .45 }, { Y + L + 8, R * .45 } }, METAL, 0, 0, 20));
	for (int32 K = 0; K < Yariq; K++) {
		const int32 C = H.Kub({ R - 2, Y + L * .58, 0 }, { 12, L * .58, 2.8 }, METAL, 0);
		H.Don(C, Hs::Y, -90 + (K - (Yariq - 1) * .5) * (Yariq > 4 ? 46 : 62), P3::ZeroVector);
		H.Kes(I, C);
	}
}
void Tutacaq(Hs &H, double Y, double Z, const TCHAR *M, double En, double Hd, double Egim, bool bBarmaq) {
	const double T = FMath::Tan(FMath::DegreesToRadians(Egim));
	auto P = [&](double A, double B) { return P2(Y + A - B * T, Z - B); };
	L2 L = { P(18, 0), P(17, 10), P(20, 20) };
	if (bBarmaq) L.Append({ P(24, 30), P(19, 38), P(23, 48), P(18, 57), P(22, 68) });
	else L.Append({ P(20, 36), P(19, 60) });
	L.Append({ P(20, Hd - 4), P(16, Hd), P(-17, Hd - 3), P(-19, Hd - 10), P(-16, Hd * .55), P(-15, 24), P(-22, 8), P(-20, 0) });
	H.Prof(L, En, M, 7, 0, 4);
	for (int32 I = 0; I < 6; I++) { // tutuş naxışı
		const double B = 26 + I * (Hd - 40) / 6;
		H.Prof({ P(12, B), P(-9, B), P(-9, B + 3.2), P(12, B + 3.2) }, En + .9, M, .5, 0, 1);
	}
}
void Qoruyucu(Hs &H, double Y0, double Y1, double Z0, double Z1, double En, const TCHAR *M) {
	const double D = 3.2;
	H.Prof({ { Y0, Z0 }, { Y0 + 1, Z1 + 8 }, { Y0 + 7, Z1 }, { Y1 - 9, Z1 }, { Y1, Z1 + 9 }, { Y1, Z0 }, { Y1 - D, Z0 }, { Y1 - D, Z1 + 10.5 }, { Y1 - 10, Z1 + D }, { Y0 + 8, Z1 + D }, { Y0 + D + 1, Z1 + 9 }, { Y0 + D, Z0 } }, En, M, .5);
}
void Tetik(FSilahModel &S, double Y, double Z, const TCHAR *M) {
	S.Hisse(TEXT("tetik"), { 0, Y, Z }).Prof({ { Y - 4, Z + 3 }, { Y + 4, Z + 3 }, { Y + 3.4, Z - 8 }, { Y + 6, Z - 17 }, { Y + 8.5, Z - 21 }, { Y + 6, Z - 22.5 }, { Y + 1.5, Z - 17 }, { Y - 2, Z - 8 } }, 7, M, 1.2);
}
void Ikiayaq(Hs &H, double Y, double Z, double L, bool bQatli, const TCHAR *M) {
	H.Kub({ 0, Y, Z }, { 34, 18, 14 }, M, 2);
	for (int32 K = -1; K <= 1; K += 2) {
		const int32 I0 = H.Son();
		if (bQatli) {
			H.Torna({ { Y - L, 7 }, { Y - L + 2, 8.5 }, { Y - L + 26, 8.5 }, { Y - L + 28, 5 }, { Y - L * .45, 5 }, { Y - L * .45 + 1, 6.4 }, { Y, 6.4 } }, M, K * 18, Z, 18);
		} else {
			H.Torna({ { Z - L, 8 }, { Z - L + 3, 9.5 }, { Z - L + 20, 8 }, { Z - L + 22, 5 }, { Z - L * .5, 5 }, { Z - L * .5 + 1, 6.6 }, { Z, 6.6 } }, M, K * 12, Y, 18, Hs::Z);
			for (int32 I = I0 + 1; I <= H.Son(); I++) H.Don(I, Hs::Y, -K * 24, { K * 12.0, Y, Z });
		}
	}
}
void Daraq(FSilahModel &S, double Y, double Z, double W, double Hd, double En, double Egim, double Ayri, const TCHAR *M, int32 Qabirga, const TCHAR *Dib) {
	Hs &D = S.Hisse(TEXT("daraq"), { 0, Y, Z });
	S.N.Add("daraq_yeri", { 0, Y, Z - Hd * .35 });
	const int32 N = Ayri != 0 ? 14 : 1;
	TArray<P2> A, B; // arxa və ön kənar
	for (int32 I = 0; I <= N; I++) {
		const double T = double(I) / N, E = FMath::Tan(FMath::DegreesToRadians(Egim)) * Hd * T + Ayri * T * T, U = FMath::DegreesToRadians(Egim) + FMath::Atan(2 * Ayri * T / Hd) * .8;
		const P2 O(Y + E, Z + 8 - (Hd + 8) * T), Yn(FMath::Cos(U), FMath::Sin(U));
		A.Add(O - Yn * W * .5);
		B.Add(O + Yn * W * .5);
	}
	L2 L = A;
	for (int32 I = N; I >= 0; I--) L.Add(B[I]);
	D.Prof(L, En, M, 1.8, 0, 3);
	for (int32 Q = 1; Q <= Qabirga; Q++) {
		const double T = double(Q) / (Qabirga + 1);
		L2 R, R2;
		for (int32 I = FMath::Max(1, N / 4); I <= N; I++) {
			const double K = N == 1 ? .96 : 1;
			R.Add(A[I] * (1 - T) + B[I] * T - P2(2.4, -2) * K);
			R2.Add(A[I] * (1 - T) + B[I] * T + P2(2.4, 2) * K);
		}
		if (N == 1) R.Insert(A[0] * (1 - T) + B[0] * T + P2(-2.4, -Hd * .22), 0), R2.Insert(A[0] * (1 - T) + B[0] * T + P2(2.4, -Hd * .22), 0);
		for (int32 I = R2.Num() - 1; I >= 0; I--) R.Add(R2[I]);
		D.Prof(R, En + 1.5, M, .6);
	}
	const P2 E0 = A[N], E1 = B[N], Yn = (E1 - E0).GetSafeNormal(), As(Yn.Y, -Yn.X);
	D.Prof({ E0 - Yn * 2.5 - As, E0 - Yn * 2.5 + As * 5.5, E1 + Yn * 3 + As * 5.5, E1 + Yn * 3 - As }, En + 3, Dib ? Dib : M, 1.4);
}
void ArxaNisan(Hs &H, double Y, double Z0, double Zn, double En, const TCHAR *M, double Yarq) {
	const int32 I = H.Prof({ { Y - 4, Z0 }, { Y + 4, Z0 }, { Y + 3, Zn + 2.2 }, { Y - 1.5, Zn + 2.2 } }, En, M, .5);
	H.Kes(I, { 0, Y, Zn + 2 }, { Yarq, 20, 7 });
}
void OnNisan(Hs &H, double Y, double Z0, double Zn, double Qn, const TCHAR *M) {
	H.Torna({ { Z0, 1.6 }, { Zn - .2, 1.3 }, { Zn, 1.1 } }, M, 0, Y, 12, Hs::Z);
	for (int32 K = -1; K <= 1; K += 2) {
		const int32 I = H.Prof({ { Y - 7, Z0 }, { Y + 7, Z0 }, { Y + 4, Zn + 3 }, { Y, Zn + 5 }, { Y - 4, Zn + 3 } }, 2.6, M, .6, K * Qn * .5);
		H.Don(I, Hs::Y, K * 7, { K * Qn * .5, Y, Z0 });
	}
}
} // namespace Sq
