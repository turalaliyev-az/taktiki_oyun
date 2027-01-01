// Şuşa: cənubda dərə və sıldırım qaya, ortada Cıdır düzü, şimalda köhnə şəhər (meydan, məscid, bulaq, qala divarı).
// Şəhər y = 0-dadır. Dərədən düzə iki yol var: qayada kəsilmiş cığır və əllə dırmanılan pillələr.
#include "XeriteQur.h"

namespace Hazirliq::Xr {
namespace {
/// Şəhərin düz sahəsindən kənara məsafə
double SKenar(double X, double Z) { return FMath::Sqrt(FMath::Square(FMath::Max(FMath::Abs(X) - 82.0, 0.0)) + FMath::Square(FMath::Max3(-120.0 - Z, Z + 16.0, 0.0))); }
TArray<FVector> Cigir, Cuxur; ///< cığır (x, y, z); mərmi çuxurları (x, z, radius)
const TArray<FVector2D> Senger[2] = { { { -36, 21 }, { -22, 18 }, { -8, 22 }, { 6, 18 } }, { { 28, 25 }, { 43, 21 }, { 58, 25 } } };
constexpr double DIRMAN_X = 37; ///< dırmanma pillələrinin yeri

double Xettden(const TArray<FVector2D> &N, double X, double Z) {
	double M = 1e9;
	for (int32 I = 1; I < N.Num(); I++) M = FMath::Min(M, FVector2D::Distance(FMath::ClosestPointOnSegment2D(FVector2D(X, Z), N[I - 1], N[I]), FVector2D(X, Z)));
	return M;
}
/// Cığıra məsafə və oradakı hündürlük
double Cigirdan(double X, double Z, double &Y) {
	double M = 1e9;
	for (int32 I = 1; I < Cigir.Num(); I++) {
		const FVector2D A(Cigir[I - 1].X, Cigir[I - 1].Z), B(Cigir[I].X, Cigir[I].Z), P(X, Z), C = FMath::ClosestPointOnSegment2D(P, A, B);
		const double D = FVector2D::Distance(C, P);
		if (D < M) M = D, Y = FMath::Lerp(Cigir[I - 1].Y, Cigir[I].Y, FVector2D::Distance(A, C) / FMath::Max(FVector2D::Distance(A, B), 1e-6));
	}
	return M;
}
/// Plato: düz, şəhər, ətraf təpələr
double Plato(double X, double Z) {
	double H = Hamar(0, 20, SKenar(X, Z)) * (1.1 * Kuy(X, Z, 38, 2, 12) + .25 * Kuy(X, Z, 9, 2, 13));
	const double Yl = 1 - Hamar(4, 16, Rl.Yol(X, Z));
	H += Hamar(92, 215, FMath::Abs(X)) * (17 + 10 * Kuy(X, Z, 90, 2, 31)) * (1 - Yl * .8);
	H += Hamar(6, 150, -124 - Z) * (9 + 12 * Kuy(X, Z, 100, 2, 41)) * (1 - Yl * .7);
	for (const FVector &C : Cuxur) {
		const double R = FVector2D(X - C.X, Z - C.Y).Size() / C.Z;
		if (R < 2) H += C.Z * (-.42 * FMath::Square(FMath::Max(1 - R * R, 0.0)) + .10 * FMath::Exp(-FMath::Square((R - 1.1) / .28)));
	}
	for (const auto &S : Senger) {
		const double D = Xettden(S, X, Z);
		if (D < 4) H += -.98 * (1 - Hamar(.9, 2.1, D)) + .28 * FMath::Exp(-FMath::Square((D - 2.7) / .6));
	}
	return H;
}
double Dere(double X, double Z) { // qayanın kənarından məsafə, qırışıqlarla
	const double D = Z - Ssenariler::SusaQirag(X);
	return D + (Kuy(X, Z, 14, 2, 51) * 3.4 + Kuy(X, Z, 5, 2, 52) * .9) * Hamar(-2, 5, D);
}
double Xam(double X, double Z) {
	const double D = Dere(X, Z);
	double H = D < 12 ? Plato(X, Z) * (1 - Hamar(0, 10, D)) : 0;
	if (D > 0) H += D < 13 ? -25 * D / 13 : D < 60 ? -25 - 17 * FMath::Pow((D - 13) / 47, .85) : -42 - 9.5 * Hamar(60, 94, D) + Hamar(112, 275, D) * (72 + 30 * Kuy(X, Z, 120, 2, 23));
	H += Hamar(15, 30, D) * (Kuy(X, Z, 22, 2, 71) * 1.3 + Kuy(X, Z, 6, 2, 83) * .25) * (1 - Hamar(84, 92, D) * (1 - Hamar(98, 112, D)));
	return H;
}
double SYer(double X, double Z) {
	double H = Xam(X, Z), Y = 0;
	if (Z > 30 && Z < 118) {
		const double R = Cigirdan(X, Z, Y);
		if (R < 4.6) H = FMath::Lerp(H, Y, 1 - Hamar(1.5, 4.4, R));
	}
	return H;
}
FVector4f SReng(double X, double Z) {
	double E = 2, Cy;
	const double Y = Rl.Yol(X, Z, &E), B = Rl.Bina(X, Z), D = Dere(X, Z), C = Cigirdan(X, Z, Cy);
	double R = FMath::Max(1 - Hamar(.6, 4.5, B), (1 - Hamar(E + .2, E + 2.6, Y)) * .8), G = FMath::Max(1 - Hamar(E - .9, E + .7, Y), 1 - Hamar(.9, 1.9, C));
	R = FMath::Max(R, (1 - Hamar(1.2, 3.2, C)) * .8);
	if (SKenar(X, Z) <= 0) R = FMath::Max(R, .42 + .3 * Kuy(X, Z, 16, 2, 91)); // tapdanmış həyətlər
	for (const FVector &K : Cuxur) R = FMath::Max(R, 1 - Hamar(1.0, 1.9, FVector2D(X - K.X, Z - K.Y).Size() / K.Z));
	for (const auto &S : Senger) R = FMath::Max(R, 1 - Hamar(2.0, 3.8, Xettden(S, X, Z)));
	if (D > 80 && D < 108) G = FMath::Max(G, 1 - Hamar(4, 10, FMath::Abs(D - 94))), R = FMath::Max(R, G * .8); // çay daşı
	return FVector4f(float(R), float(G), float(FMath::Clamp(FMath::Min(Y, C + 1) / 8, 0.0, 1.0)), 1);
}
double SEhtimal(double X, double Z, int32 Nov) {
	double E = 2, Cy;
	const double Y = Rl.Yol(X, Z, &E) - E, B = Rl.Bina(X, Z), D = Dere(X, Z), C = Cigirdan(X, Z, Cy), K = SKenar(X, Z);
	if (B < .4) return 0;
	const bool bYamac = D > -1.5 && D < 15, bDere = D >= 15, bDuz = !bDere && Z > -18 && FMath::Abs(X) < 96;
	const double Gt = FMath::Abs(X - DIRMAN_X);
	switch (Nov) {
		case 0:
			if (C < 4.5 || Y < 4 || bYamac || K < 9 || FMath::Abs(D - 94) < 8 || (bDere && Gt < 6 && D < 30)) return 0;
			if (bDuz) return 0;
			return Mese(X, Z) * (bDere ? .95 : .8) * (D > 15 && D < 24 ? .4 : 1);
		case 1:
			if (C < 2 || Y < 1.2 || B < .9 || (Gt < 3.5 && D > -3 && D < 24)) return 0;
			if (bYamac) return D > 0 && D < 13 ? .10 : .30;
			if (K <= 0) return B < 2.4 ? .22 : .05;
			return bDuz ? .07 : FMath::Clamp((Kuy(X, Z, 46, 2, 200) + .5) / .70, 0.0, 1.0);
		case 2:
			if (C < 1.3 || Y < .4 || (D > 1 && D < 13)) return 0;
			if (K <= 0) return B < 1.3 ? .6 : .14;
			return FMath::Clamp((Kuy(X, Z, 19, 2, 300) + .5) / .8, 0.0, 1.0) * (bDuz ? .8 : 1);
		case 3:
			if (C < 1.2 || Y < -.1 || (D > .5 && D < 13)) return 0;
			if (K <= 0) return B < 1 ? .6 : .30 * FMath::Clamp((Kuy(X, Z, 9, 2, 300) + .4) / .7, 0.0, 1.0);
			return FMath::Clamp((Kuy(X, Z, 11, 2, 300) + .62) / .80, 0.0, 1.0);
		default: return C < 2.5 || Y < 2 || K < 2 ? 0 : bDere ? 1 : bYamac ? 0 : .22;
	}
}

/// Evlər: 11 iki mərtəbəli daş, 12 iki mərtəbəli suvaqlı, 13 alçaq daş, 14 kiçik köhnə
struct FEvYer { int32 Nov; double X, Z; int32 Don; };
const FEvYer Evler[] = {
	{ 13, -70, -25, 2 }, { 11, -54, -24.5, 2 }, { 12, -17, -24.5, 2 }, { 13, 16, -25, 2 }, { 11, 52, -24.5, 2 }, { 14, 69, -25, 2 },                                  // düzə baxan sıra
	{ 12, -69, -45.5, 0 }, { 13, -33, -45, 0 }, { 11, -14, -45.5, 0 }, { 12, 17, -45.5, 0 }, { 13, 33, -45, 0 }, { 11, 68, -45.5, 0 },                              // cənub küçəsi
	{ 11, -62, -62, 1 }, { 13, -61, -80, 1 }, { 13, 35, -61, 1 }, { 14, 34.5, -75, 1 }, { 12, 58.5, -59, 3 }, { 13, 57.5, -78, 3 },                                  // yan küçələr
	{ 13, -33, -86, 2 }, { 12, -13.5, -84.5, 2 }, { 11, 16, -84.5, 2 }, { 14, 34, -87, 2 },                                                                          // şimal küçəsi, cənub tərəf
	{ 13, -66, -104.5, 0 }, { 11, -31, -105, 0 }, { 14, -13, -104, 0 }, { 13, 16, -104.5, 0 }, { 12, 36, -105, 0 }, { 11, 68, -105, 0 },                            // şimal tərəf
};
FVector2D EvOlcu(int32 N) { return N == 13 ? FVector2D(11, 7.5) : N == 14 ? FVector2D(9, 7) : FVector2D(12, 9); }

struct FSusa : FQur {
	// ---------- tağ ----------
	static double TagY(double A, double Ya, double Hs) { // iki mərkəzli uclu tağ: A oxdan məsafə, Ya yarım en
		const double C = Ya * .42, R = Ya + C;
		return Hs + FMath::Sqrt(FMath::Max(R * R - FMath::Square(FMath::Abs(A) + C), 0.0));
	}
	/// Tağlı açırımı olan divar parçası. Mk: açırımın dibinin ortası; W açırımın eni, Hs tağın başlandığı hündürlük, H divarın hündürlüyü, Sl/Sg yan divarlar
	static void Tag(FMeshQur &Q, const FVector &Mk, double W, double Hs, double H, double Sl, double Sg, double Qal, const TCHAR *Mt, bool bX, const TCHAR *Haseye = nullptr) {
		auto P = [&](double A, double Y, double B) { return bX ? GV(Mk.X + A, Mk.Y + Y, Mk.Z + B) : GV(Mk.X + B, Mk.Y + Y, Mk.Z + A); };
		auto Qt = [&](double A, double Y, double B, double Sa, double Sy, double Sb, const TCHAR *M, double F) { Q.Qutu(P(A, Y, B), bX ? GV(Sa, Sy, Sb) : GV(Sb, Sy, Sa), M, F); };
		if (Sl > .01) Qt(-W * .5 - Sl * .5, H * .5, 0, Sl, H, Qal, Mt, 0);
		if (Sg > .01) Qt(W * .5 + Sg * .5, H * .5, 0, Sg, H, Qal, Mt, 0);
		const int32 N = 20;
		for (int32 I = 0; I < N; I++) {
			const double A0 = W * (double(I) / N - .5), A1 = W * (double(I + 1) / N - .5), Y0 = TagY(A0, W * .5, Hs), Y1 = TagY(A1, W * .5, Hs);
			for (int32 S = -1; S <= 1; S += 2) {
				const double B = S * Qal * .5;
				const FVector Nr = P(0, 0, S) - P(0, 0, 0), V[4] = { P(A0, Y0, B), P(A1, Y1, B), P(A1, H, B), P(A0, H, B) };
				Q.Dord(V, Nr.GetSafeNormal(), Mt);
				if (Haseye && S > 0) { // tağın haşiyəsi
					const double E = .16;
					const FVector Hv[4] = { P(A0, Y0, B + .03), P(A1, Y1, B + .03), P(A1 * (1 + E / W * 2), Y1 + E, B + .03), P(A0 * (1 + E / W * 2), Y0 + E, B + .03) };
					Q.Dord(Hv, Nr.GetSafeNormal(), Haseye);
				}
			}
			const FVector T[4] = { P(A0, Y0, -Qal * .5), P(A1, Y1, -Qal * .5), P(A1, Y1, Qal * .5), P(A0, Y0, Qal * .5) };
			const FVector Od = P((A0 + A1) * .5, (Y0 + Y1) * .5, 0);
			Q.Dord(T, (P(0, Hs * .6, 0) - Od).GetSafeNormal(), Mt);
		}
		const FVector U[4] = { P(-W * .5, H, -Qal * .5), P(W * .5, H, -Qal * .5), P(W * .5, H, Qal * .5), P(-W * .5, H, Qal * .5) };
		Q.Dord(U, FVector::UpVector, Mt);
		if (Haseye)
			for (int32 S = -1; S <= 1; S += 2) Qt(S * (W * .5 + .08), (Hs + .16) * .5, Qal * .5 + .015, .16, Hs + .16, .03, Haseye, 0);
	}
	static void Gunbez(FMeshQur &Q, const FVector &Mk, double R, double H, const TCHAR *Mt) { // ucu bir az iti günbəz
		const int32 N = 14;
		for (int32 I = 0; I < N; I++) {
			auto V = [&](double T) { const double A = T * UE_DOUBLE_HALF_PI; return FVector2D(R * FMath::Cos(A), H * FMath::Pow(FMath::Sin(A), .92) + .10 * H * FMath::Pow(T, 6)); };
			const FVector2D A = V(double(I) / N), B = V(double(I + 1) / N);
			Q.Silindr(GV(Mk.X, Mk.Y + A.Y, Mk.Z), GV(Mk.X, Mk.Y + B.Y, Mk.Z), A.X * METR, FMath::Max(B.X * METR, 1.0), 36, Mt, 2);
		}
	}
	static void Aypara(FMeshQur &Q, const FVector &P) { // günbəzin başı
		Q.Silindr(GV(P.X, P.Y, P.Z), GV(P.X, P.Y + .9, P.Z), 5, 3, 8, TEXT("firuze"));
		for (double Y : { .25, .55 }) Q.Silindr(GV(P.X, P.Y + Y, P.Z), GV(P.X, P.Y + Y + .14, P.Z), 11, 11, 10, TEXT("firuze"));
		for (int32 I = 0; I < 12; I++) {
			auto V = [&](int32 K) { const double A = FMath::DegreesToRadians(-240.0 + K * 25); return FVector(P.X + FMath::Cos(A) * .26, P.Y + 1.2 + FMath::Sin(A) * .26, P.Z); };
			T3(Q, V(I), V(I + 1), .035 + .03 * FMath::Sin(I / 11.0 * UE_DOUBLE_PI), TEXT("firuze"));
		}
	}

	// ---------- evlər ----------
	void Karniz(FMeshQur &Q, double En, double Der, double H, const TCHAR *Mt) {
		for (int32 I = -1; I <= 1; I += 2) {
			Q3(Q, En * .5, H, Der * .5 + I * (Der * .5 + .22), En + .7, .22, .16, Mt);
			Q3(Q, En * .5 + I * (En * .5 + .22), H, Der * .5, .16, .22, Der + .5, Mt);
		}
	}
	void Baca(FMeshQur &Q, double X, double Y, double Z) {
		Q3(Q, X, Y, Z, .62, 1.9, .62, TEXT("kerpic"));
		Q3(Q, X, Y + 1.0, Z, .78, .14, .78, TEXT("beton3"));
	}
	void EvNumuneleri() {
		auto Basla = [&](int32 N) -> FEv & {
			FEv &E = Nov.Add(N);
			E.O = EvOlcu(N);
			Qeyd = &E.H;
			return E;
		};
		{
			Basla(11);
			IkiMertebe(TEXT("su1"), 12, 9, TEXT("ev_das"), TEXT("ev_das2"), TEXT("kiremit"));
			FMeshQur Q;
			Karniz(Q, 12, 9, 5.62, TEXT("hamar_das"));
			Baca(Q, 9.5, 7.2, 3.0);
			Qoy(M(TEXT("su1_xirda"), Q), FVector::ZeroVector);
		}
		{
			Basla(12);
			IkiMertebe(TEXT("su2"), 12, 9, TEXT("ev_das3"), TEXT("suvaq3"), TEXT("dam"));
			FMeshQur Q;
			Karniz(Q, 12, 9, 5.62, TEXT("agac"));
			Baca(Q, 2.6, 7.2, 3.0);
			Qoy(M(TEXT("su2_xirda"), Q), FVector::ZeroVector);
		}
		{
			Basla(13);
			CatiMt = TEXT("kiremit");
			Bina(TEXT("su3"), 0, 0, 11, 7.5, 3.1, .45, TEXT("ev_das2"), { { { 2, 1.1, .95, 2.25, true }, { 7.8, 1.1, .95, 2.25, true } }, { { 1.5, 1.1, .95, 2.25, true }, { 4.9, 1.2, 0, 2.3 }, { 8.3, 1.1, .95, 2.25, true } }, { { 3.0, 1.1, .95, 2.25, true } }, { { 2.8, 1.2, 0, 2.3 } } }, TEXT("agac"), .05, true);
			Divar(TEXT("su3_ara"), FVector::ZeroVector, FVector(6.6, 0, 0), 7.5, 3.1, .15, false, TEXT("suvaq"), { { 4.6, 1.1, 0, 2.1 } }, -.225);
			Mebelle(9.2, 1.2, Crm, UE_DOUBLE_HALF_PI), Mebelle(2.4, 1.2, Msm, 0), Mebelle(.8, 5.6, Rfm, 0);
			FMeshQur Q;
			Karniz(Q, 11, 7.5, 3.0, TEXT("hamar_das"));
			Baca(Q, 2.2, 4.5, 2.6);
			for (double X : { 2.05, 5.5, 8.85 }) { // pəncərə və qapının üst daşı
				Q3(Q, X, 2.44, 7.5 + .25, 1.55, .30, .12, TEXT("hamar_das"));
				if (X != 5.5) Q3(Q, X, .84, 7.5 + .28, 1.4, .14, .20, TEXT("hamar_das"));
			}
			Q3(Q, 5.5, .07, 8.15, 2.0, .14, 1.0, TEXT("hamar_das"));
			Qoy(M(TEXT("su3_xirda"), Q), FVector::ZeroVector);
		}
		{
			Basla(14);
			CatiMt = TEXT("dam");
			Bina(TEXT("su4"), 0, 0, 9, 7, 2.8, .50, TEXT("qala_das"), { { { 3.9, 1.0, .95, 2.0, true } }, { { 1.3, 1.0, .95, 2.0, true }, { 4.0, 1.1, 0, 2.15 }, { 6.6, 1.0, .95, 2.0, true } }, {}, { { 2.9, 1.0, .95, 2.0, true } } }, TEXT("agac"), .05, true);
			Mebelle(7.6, 1.6, Crm, 0), Mebelle(1.9, 1.3, Msm, .2);
			FMeshQur Q;
			Baca(Q, 7.0, 4.1, 2.4);
			for (double X : { 1.8, 4.55, 7.1 }) Q3(Q, X, 2.2, 7.27, 1.5, .18, .10, TEXT("agac"));
			Qoy(M(TEXT("su4_xirda"), Q), FVector::ZeroVector);
		}
		Qeyd = nullptr;
		CatiMt = TEXT("dam");
	}

	// ---------- küçələr ----------
	/// Daş döşəmə: zolaq və kənar daşları
	void Kuce(const FString &Ad, const TArray<FVector2D> &N, double En) {
		FMeshQur Q;
		TArray<FVector2D> L, R;
		for (int32 I = 0; I < N.Num(); I++) {
			const FVector2D D = (N[FMath::Min(I + 1, N.Num() - 1)] - N[FMath::Max(I - 1, 0)]).GetSafeNormal(), Y(-D.Y, D.X);
			L.Add(N[I] + Y * En), R.Add(N[I] - Y * En);
		}
		for (int32 I = 0; I + 1 < N.Num(); I++) {
			const double Y = .035;
			const FVector V[4] = { GV(L[I].X, Y, L[I].Y), GV(L[I + 1].X, Y, L[I + 1].Y), GV(R[I + 1].X, Y, R[I + 1].Y), GV(R[I].X, Y, R[I].Y) };
			Q.Dord(V, FVector::UpVector, TEXT("das_yol"));
			for (const auto *K : { &L, &R }) T3(Q, FVector((*K)[I].X, .02, (*K)[I].Y), FVector((*K)[I + 1].X, .02, (*K)[I + 1].Y), .14, TEXT("qala_das"));
		}
		Qoy(M(Ad, Q), FVector::ZeroVector, 0, TEXT("Kuceler"));
	}
	void Kuceler() {
		for (int32 I = 0; I < Rl.Yollar.Num() && I < 6; I++) Kuce(FString::Printf(TEXT("kuce_%d"), I), Rl.Yollar[I].N, Rl.Yollar[I].En);
		FMeshQur Q; // meydan
		const FVector V[4] = { GV(-22, .045, -78), GV(22, .045, -78), GV(22, .045, -52), GV(-22, .045, -52) };
		Q.Dord(V, FVector::UpVector, TEXT("das_yol"));
		for (int32 I = -1; I <= 1; I += 2) {
			Q3(Q, 0, .03, -65 + I * 13, 44.3, .14, .30, TEXT("hamar_das"));
			Q3(Q, I * 22, .03, -65, .30, .14, 26, TEXT("hamar_das"));
		}
		for (const FVector &A : { FVector(-12, 0, -56.5), FVector(13.5, 0, -73.5) }) // çinarların daş halqası
			for (int32 I = 0; I < 14; I++) {
				const double a = PI2 * I / 14;
				Q.Qutu(GV(A.X + FMath::Cos(a) * 1.5, .25, A.Z + FMath::Sin(a) * 1.5), FVector(36, 66, 50), TEXT("hamar_das"), 2, FQuat(FVector::UpVector, a));
			}
		// bayraq dirəyinin postamenti
		for (int32 I = 0; I < 3; I++) Q3(Q, 6, .10 + I * .20, -65, 3.0 - I * .7, .20, 3.0 - I * .7, TEXT("hamar_das"));
		Qoy(M(TEXT("meydan"), Q), FVector::ZeroVector, 0, TEXT("Kuceler"));
		for (const FVector2D &A : { FVector2D(-12, -56.5), FVector2D(13.5, -73.5) }) Cinar.Add(FTransform(FQuat(FVector::UpVector, A.X), GV(A.X, 0, A.Y), FVector(.92)));
	}

	// ---------- məscid: bağlı abidədir, içinə girilmir ----------
	void Minare(double X, double Z) {
		UStaticMesh **V = Anbar.Find(TEXT("minare"));
		if (!V) {
			FMeshQur Q;
			const TCHAR *K = TEXT("minare"), *F = TEXT("firuze"), *D = TEXT("hamar_das");
			auto S = [&](double Y0, double Y1, double R0, double R1, const TCHAR *Mt) { Q.Silindr(GV(0, Y0, 0), GV(0, Y1, 0), R0 * METR, R1 * METR, 28, Mt, 1.3); };
			Q3(Q, 0, 1.2, 0, 3.3, 2.4, 3.3, D);
			Q3(Q, 0, 2.5, 0, 3.6, .25, 3.6, D);
			auto Rd = [](double Y) { return FMath::Lerp(1.42, 1.16, (Y - 2.6) / 14.4); };
			for (double Y = 2.6; Y < 16.9; Y += 2.4) { // kərpic gövdə, naxışlı qurşaqlar
				S(Y, Y + 1.9, Rd(Y), Rd(Y + 1.9), K);
				S(Y + 1.9, Y + 2.02, Rd(Y) + .06, Rd(Y) + .06, D);
				S(Y + 2.02, Y + 2.28, Rd(Y) + .02, Rd(Y) + .02, F);
				S(Y + 2.28, Y + 2.4, Rd(Y) + .06, Rd(Y) + .06, D);
				for (int32 I = 0; I < 14; I++) { // romb düzümü
					const double a = PI2 * I / 14, R = Rd(Y + 1) + .01;
					Q.Qutu(GV(FMath::Cos(a) * R, Y + .95, FMath::Sin(a) * R), FVector(5, 24, 24), I & 1 ? F : D, .5, FQuat(FVector::UpVector, a) * FQuat(FVector(1, 0, 0), UE_DOUBLE_PI / 4));
				}
			}
			S(17.0, 17.5, 1.2, 1.85, D), S(17.5, 17.7, 1.95, 1.95, D); // şərəfə
			for (int32 I = 0; I < 20; I++) {
				const double a = PI2 * I / 20;
				Q.Qutu(GV(FMath::Cos(a) * 1.85, 18.1, FMath::Sin(a) * 1.85), FVector(7, 20, 80), D, 1, FQuat(FVector::UpVector, a));
			}
			for (int32 I = 0; I < 20; I++) {
				const double a = PI2 * I / 20, b = PI2 * (I + 1) / 20;
				T3(Q, FVector(FMath::Cos(a) * 1.85, 18.52, FMath::Sin(a) * 1.85), FVector(FMath::Cos(b) * 1.85, 18.52, FMath::Sin(b) * 1.85), .12, D);
			}
			S(17.7, 18.3, .95, .95, K);
			for (int32 I = 0; I < 8; I++) {
				const double a = PI2 * I / 8;
				Q.Silindr(GV(FMath::Cos(a) * .85, 18.3, FMath::Sin(a) * .85), GV(FMath::Cos(a) * .85, 20.5, FMath::Sin(a) * .85), 9, 9, 8, D);
			}
			S(20.5, 20.75, 1.25, 1.25, F);
			Gunbez(Q, FVector(0, 20.75, 0), 1.2, 1.7, TEXT("dam"));
			Aypara(Q, FVector(0, 22.5, 0));
			V = &Anbar.Add(TEXT("minare"), M(TEXT("minare"), Q));
		}
		Qoy(*V, GV(X, 0, Z), 0, TEXT("Mescid"));
	}
	void Mescid() {
		const double X0 = -43, X1 = -25, Z0 = -75, Z1 = -55, H = 7.4, Zm = (Z0 + Z1) * .5, Xm = (X0 + X1) * .5;
		const TCHAR *D = TEXT("ev_das2"), *Hd = TEXT("hamar_das"), *F = TEXT("firuze");
		FMeshQur Q;
		Q3(Q, Xm, H * .5, Zm, X1 - X0, H, Z1 - Z0, D, 0);
		Q3(Q, Xm, .35, Zm, X1 - X0 + .3, .7, Z1 - Z0 + .3, TEXT("qala_das"), 4);
		for (double Y : { 4.1, H - .15 }) Q3(Q, Xm, Y, Zm, X1 - X0 + .25, .18, Z1 - Z0 + .25, Hd, 3);
		Q3(Q, Xm, H + .14, Zm, X1 - X0 + .6, .28, Z1 - Z0 + .6, Hd, 4);
		// yan və arxa divarlarda iki sıra kor tağ
		for (int32 S = -1; S <= 1; S += 2)
			for (double X : { -40.0, -36.0, -32.0, -28.0 })
				for (double Y : { .75, 4.3 }) {
					const double Zz = S < 0 ? Z0 - .10 : Z1 + .10;
					Tag(Q, FVector(X, Y, Zz), 1.7, 1.25, 2.6, .25, .25, .22, Hd, true);
					Q3(Q, X, Y + 1.1, Zz - S * .07, 1.7, 2.2, .06, TEXT("qara"), 0);
					for (double A : { -.42, 0., .42 }) Q3(Q, X + A, Y + 1.0, Zz - S * .03, .05, 2.0, .04, TEXT("agac"), 0); // şəbəkə
					for (double B : { .5, 1.0, 1.5 }) Q3(Q, X, Y + B, Zz - S * .03, 1.7, .05, .04, TEXT("agac"), 0);
				}
		// şərq fasadı: ortada hündür eyvan, yanlarda iki sıra tağ
		const double Xf = X1 + .75;
		Tag(Q, FVector(Xf, 0, Zm), 4.6, 4.3, 9.2, 1.1, 1.1, 1.5, Hd, false, F);
		Q3(Q, X1 + .05, 3.4, Zm, .10, 6.8, 4.6, D, 0);
		Q3(Q, X1 + .14, 1.6, Zm, .10, 3.2, 2.0, TEXT("agac"), 1);                                        // bağlı taxta qapı
		for (double A : { -.5, .5 }) Q3(Q, X1 + .21, 1.6, Zm + A, .05, 2.9, .86, TEXT("agac"), 2);
		Q3(Q, X1 + .20, 3.32, Zm, .12, .24, 2.5, F, 1);
		Q3(Q, Xf, 9.35, Zm, 1.9, .30, 7.2, Hd, 4);
		Q3(Q, X1 + 1.56, 8.3, Zm, .06, 1.0, 5.6, F, 1);                                                // kitabə
		for (int32 S = -1; S <= 1; S += 2)
			for (double B : { 5.3, 8.1 })
				for (double Y : { 0.0, 3.95 }) {
					Tag(Q, FVector(X1 + .45, Y, Zm + S * B), 2.0, 1.9, 3.75, .4, .4, .9, Hd, false);
					Q3(Q, X1 + .07, Y + 1.5, Zm + S * B, .08, 2.9, 2.0, TEXT("qara"), 0);
					for (double A : { -.5, 0., .5 }) Q3(Q, X1 + .13, Y + 1.4, Zm + S * B + A, .05, 2.7, .05, TEXT("agac"), 0);
					for (double C : { .5, 1.1, 1.7, 2.3 }) Q3(Q, X1 + .13, Y + C, Zm + S * B, .05, .05, 2.0, TEXT("agac"), 0);
				}
		Q3(Q, X1 + 1.5, .10, Zm, 3.6, .20, Z1 - Z0 + .6, Hd, 4); // giriş səkisi
		Q3(Q, X1 + 3.5, .05, Zm, .8, .10, Z1 - Z0 + .6, Hd, 3);
		// günbəz
		Q.Silindr(GV(Xm, H + .2, Zm), GV(Xm, H + 1.9, Zm), 430, 425, 36, D);
		Q.Silindr(GV(Xm, H + 1.5, Zm), GV(Xm, H + 1.8, Zm), 438, 438, 36, F);
		Q.Silindr(GV(Xm, H + 1.9, Zm), GV(Xm, H + 2.1, Zm), 455, 455, 36, Hd);
		Gunbez(Q, FVector(Xm, H + 2.1, Zm), 4.25, 3.6, TEXT("dam"));
		Aypara(Q, FVector(Xm, H + 6.0, Zm));
		Qoy(M(TEXT("mescid"), Q), FVector::ZeroVector, 0, TEXT("Mescid"));
		Minare(X1 - .2, Z0 - 2.2), Minare(X1 - .2, Z1 + 2.2);
	}
	/// Meydandakı daş bulaq
	void Bulaq() {
		const double X = 24.5, Zm = -65;
		const TCHAR *Hd = TEXT("hamar_das");
		FMeshQur Q;
		Q3(Q, X + .9, 2.1, Zm, .9, 4.2, 11, TEXT("ev_das2"), 2);
		for (int32 I = -2; I <= 2; I++) {
			const double W = I ? 1.5 : 2.0;
			Tag(Q, FVector(X, 0, Zm + I * 2.15), W, I ? 1.7 : 2.0, 4.2, (2.15 - W) * .5, (2.15 - W) * .5, .9, Hd, false);
			Q3(Q, X - .1, .55, Zm + I * 2.15, .16, .18, .18, TEXT("qara"), 1); // lülə
			T3(Q, FVector(X + .4, .95, Zm + I * 2.15), FVector(X + .05, .90, Zm + I * 2.15), .06, TEXT("S_mis"));
		}
		Q3(Q, X + .2, 4.35, Zm, 2.0, .30, 11.6, Hd, 4);
		Q3(Q, X + .2, 4.75, Zm, 1.4, .55, 4.2, Hd, 4);
		for (int32 S = -1; S <= 1; S += 2) Q3(Q, X, 2.1, Zm + S * 5.65, 1.3, 4.2, .6, Hd, 3);
		Q3(Q, X - 1.2, .22, Zm, .22, .44, 10.6, Hd, 3); // təknə
		for (int32 S = -1; S <= 1; S += 2) Q3(Q, X - .75, .22, Zm + S * 5.2, .9, .44, .2, Hd, 3);
		Q3(Q, X - .75, .06, Zm, .9, .10, 10.4, TEXT("qala_das"), 0);
		Qoy(M(TEXT("bulaq"), Q), FVector::ZeroVector, 0, TEXT("Mescid"));
		ASesDovr *Cs = W->SpawnActor<ASesDovr>(GV(X - .7, .5, Zm), FRotator::ZeroRotator);
		Cs->Ses = TEXT("cay");
		Cs->Vahid = 2.2;
		Cs->Guc = .22f;
	}

	// ---------- qala divarı ----------
	void Bar(double X) {
		UStaticMesh **V = Anbar.Find(TEXT("burc"));
		if (!V) {
			FMeshQur Q;
			Q.Silindr(GV(0, -1, 0), GV(0, 7.2, 0), 340, 305, 26, TEXT("qala_das"));
			Q.Silindr(GV(0, 7.2, 0), GV(0, 7.45, 0), 325, 325, 26, TEXT("hamar_das"));
			for (int32 I = 0; I < 11; I++) {
				const double a = PI2 * I / 11;
				Q.Qutu(GV(FMath::Cos(a) * 2.9, 7.95, FMath::Sin(a) * 2.9), FVector(55, 95, 100), TEXT("qala_das"), 3, FQuat(FVector::UpVector, a));
			}
			V = &Anbar.Add(TEXT("burc"), M(TEXT("burc"), Q));
		}
		Qoy(*V, GV(X, 0, -121.5), X, TEXT("Qala"));
	}
	void Qala() {
		const double Z = -121, L = 9.0;
		FMeshQur S;
		Q3(S, L * .5, 2.5, 0, L, 6.0, 1.5, TEXT("qala_das"), 0);
		Q3(S, L * .5, 5.56, 0, L, .14, 1.7, TEXT("hamar_das"), 2);
		for (double A = .55; A < L; A += 1.8) Q3(S, A, 6.1, -.45, 1.05, 1.0, .5, TEXT("qala_das"), 3);
		UStaticMesh *D = M(TEXT("qala_divar"), S);
		for (double X = -82; X < 82 - L + .1; X += L) {
			if ((X > -20 && X < 7) || (X > -47 && X < -35)) continue; // qapı; uçmuş yer
			Qoy(D, GV(X, 0, Z), 0, TEXT("Qala"));
		}
		for (double X : { -82., -55.5, -28.5, 29.5, 56., 82. }) Bar(X);
		FMeshQur Q; // qapı
		const TCHAR *T = TEXT("qala_das"), *H = TEXT("hamar_das");
		Tag(Q, FVector(0, 0, Z), 4.6, 3.2, 8.4, 4.2, 4.2, 3.4, T, true, H);
		Q3(Q, 0, 8.55, Z, 13.4, .30, 3.8, H, 4);
		for (double X = -6.0; X <= 6.1; X += 2.0) Q3(Q, X, 9.25, Z - 1.3, 1.1, 1.1, .6, T, 3);
		for (int32 K = -1; K <= 1; K += 2) {
			Q3(Q, K * 12.2, 2.5, Z, 11.6, 6.0, 1.5, T, 0); // qapıdan birinci bürcə qədər
			Q3(Q, K * 12.2, 5.56, Z, 11.6, .14, 1.7, H, 2);
			Q.Silindr(GV(K * 7.4, -1, Z - .3), GV(K * 7.4, 9.0, Z - .3), 235, 210, 22, T);
			Q.Silindr(GV(K * 7.4, 9.0, Z - .3), GV(K * 7.4, 9.3, Z - .3), 230, 230, 22, H);
			Q3(Q, K * 3.0, 2.1, Z + 1.9, 2.2, 4.2, .14, TEXT("agac"), 2); // açıq qapı tayları
			for (double Y : { .8, 2.1, 3.4 }) Q3(Q, K * 3.0, Y, Z + 2.0, 2.1, .10, .05, TEXT("qara"), 0);
		}
		Qoy(M(TEXT("qala_qapi"), Q), FVector::ZeroVector, 0, TEXT("Qala"));
		FRandomStream R(61); // uçuq: daş qalağı, ordan keçmək olur
		FMeshQur U;
		auto Das = [&](double X, double Y, double Zz, double B) { U.Qutu(GV(X, Y, Zz), GV(B, B * .7, B * .8), T, 4, FQuat(FRotator(R.FRandRange(-22, 22), R.FRandRange(0, 360), R.FRandRange(-22, 22)))); };
		for (int32 I = 0; I < 150; I++) { // divarın qırıq uclarında hündür qalaq, ortada üç metrlik keçid: yalnız xırda daş
			const double X = R.FRandRange(-47.f, -36.5f), Dz = R.FRandRange(-3.2f, 3.2f), Kn = FMath::Min(X + 47.0, -36.5 - X);
			if (FMath::Abs(X + 41.75) < 1.7) {
				const double B = R.FRandRange(.10f, .24f);
				Das(X, B * .05, Z + Dz, B);
				continue;
			}
			const double B = R.FRandRange(.30f, .80f), Ust = FMath::Max(1.1 - Kn * .45, 0.0) * (1 - FMath::Abs(Dz) / 3.6) * R.FRand();
			for (double Y = B * .2; ; Y += B * .55) { // hər daşın altında daş var
				Das(X, FMath::Min(Y, B * .2 + Ust), Z + Dz, B);
				if (Y >= B * .2 + Ust) break;
			}
		}
		Qoy(M(TEXT("qala_ucuq"), U), FVector::ZeroVector, 0, TEXT("Qala"));
	}

	// ---------- qaya ----------
	void Qayalar() {
		FRandomStream R(88);
		auto Ql = [&](int32 N, double X, double Y, double Z, double Yaw, double B, double Mey = 0) { // Yaw: Godot bucağı; skanın üzü +z-ə baxır
			AStaticMeshActor *A = Qoy(Model(FString::Printf(TEXT("qaya%d"), N)), GV(X, Y, Z), Yaw, TEXT("Qaya"), B);
			if (A && Mey) A->AddActorLocalRotation(FRotator(0, 0, Mey));
		};
		// sıldırım: iki cərgə iri lövhə. Cığırın üstünə düşməsin
		auto Yn = [](double X) { return -FMath::Atan2(Ssenariler::SusaQirag(X + 4) - Ssenariler::SusaQirag(X - 4), 8.0); };
		for (double X : { -148., -112., -80., 74., 106., 144. })
			for (int32 K = 0; K < (X == -80 ? 1 : 2); K++) { // -66-dakı cığırın başlanğıcını tutur
				const double Xx = X + (K ? 14 : 0);
				Ql(0, Xx, K ? -24.5 : -12.6, Ssenariler::SusaQirag(Xx) + (K ? 9.0 : 2.6), Yn(Xx) + R.FRandRange(-.08f, .08f), 1.18);
			}
		for (const FVector &A : { FVector(54, -12.5, 2.4), FVector(56, -24, 8.6), FVector(24, -11.5, 2.6), FVector(22, -23, 8.4) }) Ql(1, A.X, A.Y, Ssenariler::SusaQirag(A.X) + A.Z, Yn(A.X) + R.FRandRange(-.1f, .1f), 1.5);
		// cığırın üstü və altı: kiçik qaya parçaları
		for (int32 I = 0; I < 90; I++) {
			const double X = R.FRandRange(-60.f, 30.f), D = R.FRandRange(1.f, 14.f), Z = Ssenariler::SusaQirag(X) + D, B = R.FRandRange(.5f, 1.15f);
			double Cy;
			const double C = Cigirdan(X, Z, Cy);
			if (C < 2.6 + B * 2.2 || C > 14) continue;
			Ql(3, X, Yer(X, Z) - 2.1 * B, Z, Yn(X) + R.FRandRange(-.5f, .5f), B, R.FRandRange(-8, 8));
		}
		for (int32 I = 0; I < 70; I++) { // qayanın ətəyindəki uçqun
			const double X = R.FRandRange(-90.f, 90.f), Z = Ssenariler::SusaQirag(X) + R.FRandRange(14.f, 34.f);
			double Cy;
			if (Cigirdan(X, Z, Cy) > 3.2 && FMath::Abs(X - DIRMAN_X) > 3) Das(X, Z, R.FRandRange(.8f, 2.3f), R, .28);
		}
		for (int32 I = 0; I < 46; I++) { // kənar boyu alçaq daşlar
			const double X = R.FRandRange(-92.f, 92.f), Z = Ssenariler::SusaQirag(X) - R.FRandRange(.6f, 2.6f);
			double Cy;
			if (Cigirdan(X, Z, Cy) > 3 && FMath::Abs(X - DIRMAN_X) > 2.4) Das(X, Z, R.FRandRange(.5f, 1.2f), R, .3);
		}
		for (const FVector &A : { FVector(-58, 74, 1.9), FVector(-63, 88, 1.5), FVector(-79, 101, 1.7), FVector(-70, 112, 1.3), FVector(-49, 60, 1.6), FVector(18, 33, 1.0), FVector(-2, 31, 1.2), FVector(-30, 8, 1.4), FVector(46, 6, 1.3), FVector(66, 14, 1.6), FVector(-60, 12, 1.7), FVector(-72, -4, 1.2) }) Das(A.X, A.Y, A.Z, R);
		{ // dırmanma pillələri: hər biri əl çatan hündürlükdə
			FMeshQur Q;
			const double X = DIRMAN_X, K = Ssenariler::SusaQirag(X);
			const int32 N = 15;
			for (int32 I = 0; I < N; I++) {
				const double Y = -25.2 + 1.70 * (I + 1), D = 13.1 - .885 * (I + .5), Ax = X + R.FRandRange(-.35f, .35f), De = 3.4;
				if (Y > -.1) break;
				Q.Qutu(GV(Ax, Y - 1.6, K + D + .55 - De * .5), FVector(R.FRandRange(300, 380), De * METR, 320), TEXT("qaya_d"), 9, FQuat(FVector::UpVector, R.FRandRange(-.10f, .10f)));
			}
			T3(Q, FVector(X + 1.9, .9, K - 1.6), FVector(X + 1.9, -.6, K - 1.6), .09, TEXT("agac")); // dirəyə bağlanmış kəndir
			FVector P(X + 1.9, .5, K - 1.6);
			for (int32 I = 0; I < 14; I++) {
				const double D = .2 + I * 1.02;
				const FVector S(X + 1.75 + .12 * FMath::Sin(I * 1.3), FMath::Max(Yer(X + 1.9, K + D), -25.2 + 1.70 * (15 - D / .885)) + .12, K + D + .55);
				T3(Q, P, S, .03, TEXT("qum"));
				P = S;
			}
			Qoy(M(TEXT("dirmanma"), Q), FVector::ZeroVector, 0, TEXT("Qaya"));
		}
	}
	void Cay() { // dərənin dibində çay
		FMeshQur Q;
		const FVector N[3] = { FVector::UpVector, FVector::UpVector, FVector::UpVector };
		auto O = [](double X) { return Ssenariler::SusaQirag(X) + 94 - Kuy(X, Ssenariler::SusaQirag(X) + 94, 14, 2, 51) * 3.4; };
		ASesDovr *Cs = W->SpawnActor<ASesDovr>(GV(0, SU, O(0)), FRotator::ZeroRotator);
		Cs->Ses = TEXT("cay");
		Cs->Vahid = 9;
		Cs->Guc = .42f;
		for (double X = -300; X < 300; X += 8) {
			for (int32 I = 0; I < 3; I++) {
				const double A = -6 + I * 4, B = A + 4;
				const FVector P[4] = { GV(X, 0, O(X) + A), GV(X + 8, 0, O(X + 8) + A), GV(X + 8, 0, O(X + 8) + B), GV(X, 0, O(X) + B) };
				Q.Ucbucaq({ P[0], P[1], P[2] }, N, { { 0, 0 }, { 0, 1 }, { 1, 1 } }, TEXT("M_Su"));
				Q.Ucbucaq({ P[0], P[2], P[3] }, N, { { 0, 0 }, { 1, 1 }, { 1, 0 } }, TEXT("M_Su"));
			}
			Cs->Noqte.Add(GV(X, SU, O(X)));
		}
		FMeshQur::FSecim S;
		S.bNanite = false;
		UStaticMeshComponent *C = Qoy(Q.Yaz(TEXT("/Game/Xerite/Mesh/su_susa"), Ozu, S), GV(0, SU, 0), 0, TEXT("Su"))->GetStaticMeshComponent();
		C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		C->SetCollisionResponseToAllChannels(ECR_Ignore);
		C->SetCollisionResponseToChannel(KANAL_GULLE, ECR_Block);
		C->SetCanEverAffectNavigation(false);
		C->SetCastShadow(false);
	}
	static constexpr double SU = -50.7;

	// ---------- döyüş mövqeləri ----------
	/// Torpaq-tir atəş nöqtəsi: mazğalı cənuba (dərəyə) baxır
	void Dzot(double X, double Z) {
		UStaticMesh **V = Anbar.Find(TEXT("dzot"));
		if (!V) {
			FMeshQur Q;
			FRandomStream R(5);
			const TCHAR *A = TEXT("agac");
			auto Tr = [&](const FVector &P, const FVector &S, double Rr) { Q.Silindr(GV(P.X, P.Y, P.Z), GV(S.X, S.Y, S.Z), Rr * METR, Rr * METR * .94, 9, A, .8); };
			for (int32 I = 0; I < 9; I++) {
				const double Y = -.25 + I * .23;
				if (I < 5 || I > 6) Tr(FVector(-2.1, Y, 1.5), FVector(2.1, Y, 1.5), .12); // ön divar: 0.9-1.3 m arası mazğal
				for (int32 K = -1; K <= 1; K += 2) Tr(FVector(K * 1.95, Y, -1.5), FVector(K * 1.95, Y, 1.6), .12);
			}
			for (double Xx : { -1.9, 0., 1.9 }) Tr(FVector(Xx, -.3, 1.45), FVector(Xx, 1.8, 1.45), .11);
			for (double Zz = -1.6; Zz < 1.9; Zz += .25) Tr(FVector(-2.3, 1.84, Zz), FVector(2.3, 1.84, Zz), .125);
			for (int32 I = 0; I < 44; I++) Q.Kise(GV(R.FRandRange(-2.1f, 2.1f), 2.02 + R.FRandRange(0.f, .16f), R.FRandRange(-1.5f, 1.8f)), FVector(62, 32, 20), R.FRandRange(-.4f, .4f), TEXT("qum"));
			for (int32 J = 0; J < 4; J++)
				for (int32 I = 0; I < 8; I++) Q.Kise(GV(-2.2 + I * .6 + (J & 1) * .3, .02 + J * .19, 1.95), FVector(62, 34, 20), R.FRandRange(-.08f, .08f), TEXT("qum"));
			V = &Anbar.Add(TEXT("dzot"), M(TEXT("dzot"), Q));
		}
		Qoy(*V, GV(X, Yer(X, Z) + .05, Z), 0, TEXT("Movqe"));
	}
	void Movqeler() {
		FRandomStream R(29);
		for (double X : { -20., 53. }) Dzot(X, Ssenariler::SusaQirag(X) - 4.2);
		// səngərin sipəri
		for (const auto &S : Senger)
			for (int32 I = 0; I + 1 < S.Num(); I++) QumKisesi((S[I].X + S[I + 1].X) * .5, FMath::Max(S[I].Y, S[I + 1].Y) + 2.3, 4, true, R, 3);
		// şəhərin girişi və meydan
		QumKisesi(-5, -14.5, 4, true, R), QumKisesi(10.5, -14, 4, true, R), QumKisesi(-8.5, -52.6, 3, true, R), QumKisesi(8.5, -52.6, 3, true, R), QumKisesi(-6, -78.5, 4, true, R), QumKisesi(8.5, -78.5, 3, true, R), QumKisesi(-20.5, -70, 3, false, R), QumKisesi(21.5, -57, 3, false, R), QumKisesi(-8, -116.5, 4, true, R), QumKisesi(7, -116.5, 4, true, R), QumKisesi(44, -39.5, 3, true, R), QumKisesi(-48, -39, 3, true, R);
		for (const FVector &A : { FVector(1, -18, 1.45), FVector(6, -20.5, 1.8), FVector(-3.2, -92, .1), FVector(3.2, -89.5, .4), FVector(-47, -66, .9), FVector(48, -70, .7) }) Esya(TEXT("beton_mane"), A.X, A.Y, A.Z);
		Masin(-37, -33.6, true), Masin(4.4, -108, false), Masin(63, -35, true);
		for (const FVector &A : { FVector(-44, -20.5, .2), FVector(-43, -20.9, 1.1), FVector(-30, -28.5, .5), FVector(28.5, -20.3, .8), FVector(40, -29, .3), FVector(-17.5, 16.2, .1), FVector(40, 19.4, .4), FVector(20, -69.5, .6), FVector(-15, -76, .9), FVector(-58, -36.5, .3), FVector(50, -96.5, .2) }) {
			Esya(TEXT("qutu_herbi"), A.X, A.Y, A.Z);
			if (R.FRand() < .6) Esya(TEXT("patron_qutusu"), A.X + .1, A.Y, A.Z + .4, .30);
		}
		for (const FVector2D &A : { FVector2D(27.5, -27), FVector2D(28.2, -27.4), FVector2D(41, -21), FVector2D(-28.5, -20), FVector2D(-66, -94), FVector2D(52, -92.4), FVector2D(24, -50) }) Esya(TEXT("celek"), A.X, A.Y, A.X * 2.3);
		for (const FVector2D &A : { FVector2D(-26, -36.5), FVector2D(-9, -51), FVector2D(40, -66), FVector2D(-54, -98), FVector2D(28, -98.5) }) Esya(TEXT("qutu_taxta"), A.X, A.Y, A.X);
	}
	/// Girişdəki daş lövhə: şəhərin adı
	void Ad() {
		FMeshQur Q;
		const double X0 = -14.5, Z = -11.5;
		Q3(Q, X0, .55, Z, 7.6, 1.9, 1.0, TEXT("ev_das"), 5);
		Q3(Q, X0, 1.56, Z, 8.0, .16, 1.25, TEXT("hamar_das"), 4);
		auto Cz = [&](double A, const TArray<FVector2D> &N) {
			for (int32 I = 0; I + 1 < N.Num(); I++) T3(Q, FVector(A + N[I].X * 1.35, 1.95 + N[I].Y * 1.5, Z + .1), FVector(A + N[I + 1].X * 1.35, 1.95 + N[I + 1].Y * 1.5, Z + .1), .20, TEXT("tavan"));
		};
		const TArray<FVector2D> S = { { .66, .86 }, { .5, 1 }, { .2, 1 }, { .05, .85 }, { .05, .65 }, { .2, .53 }, { .5, .47 }, { .65, .35 }, { .65, .15 }, { .5, 0 }, { .2, 0 }, { .04, .14 } }, Sd = { { .36, 0 }, { .38, -.10 }, { .28, -.18 } };
		const double B = X0 - 2.95;
		for (double A : { 0., 3.0 }) Cz(B + A, S), Cz(B + A, Sd);
		Cz(B + 1.5, { { .05, 1 }, { .05, .2 }, { .2, 0 }, { .5, 0 }, { .65, .2 }, { .65, 1 } });
		Cz(B + 4.5, { { 0, 0 }, { .35, 1 }, { .70, 0 } }), Cz(B + 4.5, { { .13, .36 }, { .57, .36 } });
		Qoy(M(TEXT("susa_ad"), Q), FVector::ZeroVector, 0, TEXT("Esya"));
	}
	void Heyetler() {
		const TCHAR *Q = TEXT("qala_das");
		// sursat həyəti (cənub-qərb) və yanacaq həyəti (cənub-şərq)
		DasHasar(-46, -17.5, -27, -17.5, 1.7, Q), DasHasar(-46.5, -17.5, -46.5, -31.5, 1.7, Q), DasHasar(-26, -17.5, -26, -24, 1.7, Q), DasHasar(-46.5, -31.8, -40, -31.8, 1.7, Q), DasHasar(-35, -31.8, -26, -31.8, 1.7, Q);
		DasHasar(25, -17.5, 44, -17.5, 1.7, Q), DasHasar(44.5, -17.5, 44.5, -31.5, 1.7, Q), DasHasar(25, -18, 25, -31, 1.7, Q), DasHasar(25, -31.8, 32, -31.8, 1.7, Q), DasHasar(37, -31.8, 44, -31.8, 1.7, Q);
		// evlərin arası
		DasHasar(-41.5, -50, -41.5, -39.5, 1.5, Q), DasHasar(-24.5, -51, -24.5, -44, 1.5, Q), DasHasar(25, -50.5, 25, -44, 1.5, Q), DasHasar(40.5, -50, 40.5, -41, 1.5, Q);
		DasHasar(-56, -71, -68, -71, 1.5, Q), DasHasar(-70, -52, -70, -90, 1.5, Q), DasHasar(52, -68.5, 66, -68.5, 1.5, Q), DasHasar(66, -51, 66, -88, 1.5, Q);
		DasHasar(-24, -90, -24, -80, 1.5, Q), DasHasar(25.5, -91, 25.5, -81, 1.5, Q), DasHasar(-23, -112, -23, -99, 1.5, Q), DasHasar(26.5, -112, 26.5, -99, 1.5, Q), DasHasar(-56, -112, -56, -99, 1.5, Q);
		// düzün köhnə hasarları
		DasHasar(-58, -2, -42, 1, .9, Q), DasHasar(-38, 2, -26, 3, .9, Q), DasHasar(22, 4, 34, 2, .9, Q), DasHasar(56, 2, 72, -3, .9, Q);
		Xaraba(50, -111, 8, 7, 5, .08, TEXT("ev_das")), Xaraba(-52, -111, 7, 6, 9, -.06, TEXT("ev_das3")), Xaraba(74, -66, 7, 8, 12, .1, TEXT("qala_das"));
		FRandomStream R(44);
		for (const FVector2D &A : { FVector2D(-43, -23), FVector2D(-28, -30), FVector2D(-43, -42), FVector2D(-24, -48.5), FVector2D(42.5, -44), FVector2D(25, -42), FVector2D(-68, -72), FVector2D(-66, -89), FVector2D(64, -66), FVector2D(64, -72), FVector2D(-23.5, -84), FVector2D(25.6, -84), FVector2D(-24, -108), FVector2D(-46, -108), FVector2D(27, -108), FVector2D(48, -101), FVector2D(-76, -56), FVector2D(76, -56), FVector2D(-76, -38.5), FVector2D(6, -26) })
			if (Rl.Bina(A.X, A.Y) > 1.2) MeyveQoy(A.X, A.Y, R, .9, 1.5);
		for (const FVector &A : { FVector(-52, 24, .8), FVector(68, 4, .95), FVector(-66, 30, .7), FVector(74, 26, .75), FVector(8, -4, .6), FVector(-80, 8, .9), FVector(-44, 34, .55) }) Cinar.Add(FTransform(FQuat(FVector::UpVector, A.X), GV(A.X, Yer(A.X, A.Y) - .1, A.Y), FVector(A.Z)));
	}
	void Isiqlar() {
		for (const FVector4 &A : { FVector4(5.6, -28, -.4, 0), FVector4(-5, -48, .4, 0), FVector4(-28, -38.2, 0, .4), FVector4(30, -39, 0, .4), FVector4(20.5, -53.5, -.3, -.3), FVector4(-20.5, -77, .3, .3), FVector4(3, -99, -.4, 0), FVector4(-48, -91.5, 0, -.4), FVector4(42, -91, 0, -.4) }) L(A.X, 5.0, A.Y, FVector(A.Z, -1, A.W), 17, 68, Isti, true, 220);
	}
};
} // namespace

void SusaQur(FQur &Q) {
	Rl = FRelyef();
	Cuxur = { { -46, 10, 1.9 }, { -14, 6, 2.4 }, { 12, 12, 1.7 }, { 20, 34, 2.0 }, { 50, 12, 2.3 }, { -60, 26, 1.8 }, { 34, 36, 1.5 }, { -2, -4, 1.6 }, { 64, 30, 2.1 }, { -32, 30, 1.6 }, { -58, 72, 1.6 }, { 30, -6, 1.5 } };
	Rl.Yollar = {
		{ { { 3, -12 }, { 2.5, -22 }, { 2, -33 }, { -1, -44 }, { -1.5, -52 } }, 2.5 },                            // düzdən meydana
		{ { { 1.5, -78 }, { 1, -95 }, { 0, -110 }, { 0, -127 } }, 2.3 },                                          // meydandan qapıya
		{ { { -80, -35 }, { -50, -35 }, { -20, -35.5 }, { 2, -34 }, { 24, -35.5 }, { 46, -35.5 }, { 80, -35 } }, 1.9 }, // cənub küçəsi
		{ { { -80, -94.5 }, { -50, -94.5 }, { -20, -94.5 }, { 1, -95 }, { 24, -94.5 }, { 46, -94 }, { 80, -95 } }, 1.9 }, // şimal küçəsi
		{ { { -50, -35 }, { -50.3, -60 }, { -50, -94.5 } }, 1.6 },
		{ { { 46, -35.5 }, { 46.3, -60 }, { 46, -94 } }, 1.6 },
		{ { { 0, -127 }, { 4, -150 }, { -8, -190 }, { 6, -250 }, { -4, -330 }, { 0, -420 } }, 2.4 }, // şəhərdən şimala
		{ { { 3, -12 }, { 6, 0 }, { 14, 20 }, { 15, 36 } }, 1.2 },                                 // düzdə cığır
	};
	for (const FEvYer &E : Evler) {
		FVector2D O = EvOlcu(E.Nov) * .5;
		if (E.Don & 1) Swap(O.X, O.Y);
		FBox2D B(FVector2D(E.X, E.Z) - O, FVector2D(E.X, E.Z) + O);
		if (E.Nov < 13) { // qalereya ön tərəfdədir: 0 cənub, 1 şərq, 2 şimal, 3 qərb
			if (E.Don == 0) B.Max.Y += 3;
			if (E.Don == 1) B.Max.X += 3;
			if (E.Don == 2) B.Min.Y -= 3;
			if (E.Don == 3) B.Min.X -= 3;
		}
		Rl.Binalar.Add(B);
	}
	Rl.Binalar.Append({ FBox2D({ -43.5, -79 }, { -21, -51 }), FBox2D({ 23, -71 }, { 26, -59 }), FBox2D({ -19.5, -12.5 }, { -9.5, -7.5 }), FBox2D({ -82, -122.5 }, { 82, -119.5 }), FBox2D({ -22, -78 }, { 22, -52 }) });
	Rl.Yer = SYer;
	Rl.Kenar = SKenar;
	Rl.Reng = SReng;
	Rl.Ehtimal = SEhtimal;
	Rl.Qisa = [](double X, double Z) { return SKenar(X, Z) <= 0 || Kuy(X, Z, 17, 2, 640) > .12; };
	Rl.Zemin = TEXT("zemin3");
	// cığır: dərədən qayanın ətəyinə, sonra sıldırım boyu yuxarı
	Cigir.Reset();
	for (const FVector2D &A : { FVector2D(-78, 116), FVector2D(-72, 104), FVector2D(-65, 92), FVector2D(-67, 78), FVector2D(-60, 66) }) Cigir.Add(FVector(A.X, Xam(A.X, A.Y), A.Y));
	for (int32 I = 0; I <= 12; I++) {
		const double T = I / 12.0, X = FMath::Lerp(-52.0, 14.0, T);
		Cigir.Add(FVector(X, -25 * (1 - T), Ssenariler::SusaQirag(X) + 13 * (1 - T)));
	}
	Cigir.Add(FVector(15.5, Plato(15.5, 40), 40));
	Cigir.Add(FVector(15, Plato(15, 34), 34));
	FSusa K;
	K.W = Q.W;
	K.XrAd = Q.XrAd;
	K.Yerler();
	K.Daglar(800, 37, TEXT("dag_p"));
	K.Cay();
	Q.SuY = FSusa::SU;
	K.MebelQur();
	K.EvNumuneleri();
	for (const FEvYer &E : Evler) K.EvQoy(E.Nov, E.X, E.Z, E.Don);
	K.Kuceler();
	K.Mescid();
	K.Bulaq();
	K.Qala();
	K.Qayalar();
	K.Movqeler();
	K.Ad();
	K.Heyetler();
	K.Isiqlar();
	FQur::FBitki B;
	B.bPayiz = true;
	B.Yarpaqli = .86;
	B.Agac = 2100;
	B.Kol = 2300;
	B.Ot = 10500;
	B.Cemen = 300000;
	B.Das = 190;
	B.AgacS = { { -270, -290 }, { 270, 270 } };
	B.KolS = { { -150, -160 }, { 150, 150 } };
	B.OtS = { { -115, -140 }, { 115, 130 } };
	B.CemenS = { { -112, -138 }, { 112, 128 } };
	K.Bitki(B);
	Q.Say = K.Say;
	Q.Anbar = MoveTemp(K.Anbar);
}
} // namespace Hazirliq::Xr
