// Kənd: iki küçənin kəsişməsi, 25 ev, məktəb, daş hasarlar, bağlar. Kəndin düz sahəsi y = 0-dadır, ətrafı təpəlikdir.
#include "XeriteQur.h"

namespace Hazirliq::Xr {
namespace {
double KKenar(double X, double Z) { return FMath::Sqrt(FMath::Square(FMath::Max3(-88.0 - X, X - 82.0, 0.0)) + FMath::Square(FMath::Max3(-70.0 - Z, Z - 70.0, 0.0))); }
double KYer(double X, double Z) {
	const double D = KKenar(X, Z);
	if (D <= 0) return 0;
	const double K = Hamar(0, 55, D);
	double H = K * (2.0 + Kuy(X, Z, 90, 3, 31) * 9 + Kuy(X, Z, 24, 2, 47) * 1.4 + Kuy(X, Z, 7, 2, 83) * .2);
	double E = 2;
	const double Y = Rl.Yol(X, Z, &E);
	H = FMath::Lerp(H, K * (1.2 + Kuy(X, Z, 160, 1, 5) * 3), 1 - Hamar(E + .6, E + 11, Y)); // yol hamar qalxır
	return H + Hamar(85, 260, D) * (26 + 16 * Kuy(X, Z, 120, 2, 23)) * (Z < -60 ? 1.25 : 1);
}
bool Bagda(double X, double Z) { return X < -91 && X > -130 && Z > -12 && Z < 74; }
bool Heyet(double X, double Z) { return X > 2 && X < 28 && Z > -24 && Z < -6.5; }

FVector4f KReng(double X, double Z) {
	double E = 2;
	const double Y = Rl.Yol(X, Z, &E), B = Rl.Bina(X, Z);
	float R = float(1 - Hamar(.6, 4.2, B)) * .85f;
	if (Heyet(X, Z)) R = .9f;
	R = FMath::Max(R, float(1 - Hamar(E + .2, E + 2.6, Y)) * .8f);
	return FVector4f(R, float(1 - Hamar(E - .9, E + .8, Y)), float(FMath::Clamp(Y / 8, 0.0, 1.0)), 1);
}
double KEhtimal(double X, double Z, int32 Nov) {
	const double D = KKenar(X, Z), B = Rl.Bina(X, Z);
	double E = 2;
	const double Y = Rl.Yol(X, Z, &E) - E;
	if (B < .35) return 0;
	switch (Nov) {
		case 0: return D < 16 || Y < 5 || Bagda(X, Z) || (FMath::Abs(X + 6) < 14 && FMath::Abs(Z - 92) < 12) ? 0 : Mese(X, Z) * FMath::GetMappedRangeValueClamped(FVector2D(50, 200), FVector2D(.9, .45), D);
		case 1:
			if (Y < 1 || B < .8 || Heyet(X, Z)) return 0;
			return D > 0 ? FMath::Clamp((Kuy(X, Z, 46, 2, 200) + .45) / .70, 0.0, 1.0) * (Bagda(X, Z) ? .25 : 1) : (B < 3 ? .30 : .12);
		case 2:
			if (Y < .5 || Heyet(X, Z)) return 0;
			return D > 0 ? FMath::Clamp((Kuy(X, Z, 19, 2, 300) + .5) / .8, 0.0, 1.0) : (B < 1.3 ? .7 : .35 * FMath::Clamp((Kuy(X, Z, 12, 2, 300) + .4) / .7, 0.0, 1.0));
		case 3: {
			if (Y < -.25) return 0;
			if (Heyet(X, Z)) return .05;
			const double K = FMath::Clamp((Kuy(X, Z, 11, 2, 300) + .55) / .83, 0.0, 1.0) * (Y < .6 ? .4 : 1);
			return D > 0 ? K * FMath::GetMappedRangeValueClamped(FVector2D(15, 70), FVector2D(1, .35), D) : K * (B < 1 ? .8 : (B < 3.5 ? .35 : .85));
		}
		default: return D < 10 || Y < 2 ? 0 : 1;
	}
}

/// Evin növü: 1 kərpic, 2 suvaq, 3 taxta, 4 iki mərtəbəli daş, 5 anbar
struct FEvYer { int32 Nov; double X, Z; int32 Don; };
const FEvYer Evler[] = {
	{ 2, -70, -5, 0 }, { 5, -56, -8, 0 }, { 1, -38, -7, 0 }, { 4, -20, -11, 0 }, { 3, -12, -27, 1 }, { 2, -30, -28, 0 }, { 1, -14, -54, 1 }, { 2, 12, -56, 0 }, { 3, 32, -54, 0 }, { 1, 37, -31, 1 }, { 5, 45, -12, 0 }, { 2, 64, -28, 3 }, { 3, 68, -14, 0 },
	{ 1, -70, 18, 2 }, { 3, -36, 13, 2 }, { 2, -16, 12.5, 2 }, { 2, -36, 36, 2 }, { 4, -16, 39, 2 }, { 1, -12, 58, 1 }, { 1, 14, 14, 2 }, { 3, 13, 36, 3 }, { 2, 14, 58, 3 }, { 2, 34, 12, 2 }, { 4, 54, 12, 2 }, { 5, 72, 10, 2 }, { 5, 30, 32, 3 },
};
FVector2D EvOlcu(int32 N) {
	static const FVector2D O[6] = { { 0, 0 }, { 11, 8 }, { 10, 8 }, { 9, 7 }, { 12, 9 }, { 6, 4.5 } };
	return O[N];
}

struct FKend : FQur {
	struct FEv { TArray<FHisse> H; FVector2D O; };
	TMap<int32, FEv> Nov;

	void Mebelle(double X, double Z, UStaticMesh *Mm, double Yaw) { Qoy(Mm, GV(X, .03 + BinaY, Z), Yaw); }
	void EvNumuneleri() {
		for (int32 N = 1; N <= 5; N++) {
			FEv &E = Nov.Add(N);
			E.O = EvOlcu(N);
			Qeyd = &E.H;
			const double En = E.O.X, Der = E.O.Y;
			switch (N) {
				case 1:
					CatiMt = TEXT("dam");
					Bina(TEXT("ev1"), 0, 0, En, Der, 2.9, .25, TEXT("kerpic"), { { { 2, 1.2, .9, 2.1, true }, { 7.6, 1.2, .9, 2.1, true } }, { { 1.4, 1.3, .9, 2.1, true }, { 4.1, 1.1, 0, 2.15 }, { 8, 1.4, .9, 2.1, true } }, { { 3.2, 1.2, .9, 2.1, true } }, { { 3.4, 1.2, .9, 2.1, true } } }, TEXT("agac"), .05, true);
					Divar(TEXT("ev1_ara"), FVector::ZeroVector, FVector(6.2, 0, 0), Der, 2.9, .12, false, TEXT("suvaq"), { { 4.6, 1.1, 0, 2.1 } }, -.125);
					Mebelle(8.6, 1.2, Crm, UE_DOUBLE_HALF_PI), Mebelle(2.2, 1.0, Msm, 0), Mebelle(.55, 5.9, Rfm, 0);
					break;
				case 2:
					CatiMt = TEXT("dam_q");
					Bina(TEXT("ev2"), 0, 0, En, Der, 2.8, .30, TEXT("suvaq"), { { { 1.6, 1.2, .9, 2.0, true }, { 6.6, 1.2, .9, 2.0, true } }, { { 1.2, 1.2, .9, 2.0, true }, { 4.3, 1.1, 0, 2.1 }, { 7.3, 1.2, .9, 2.0, true } }, { { 3, 1.2, .9, 2.0, true } }, { { 4.9, 1.1, 0, 2.1 } } }, TEXT("agac"), .05, true);
					Divar(TEXT("ev2_ara"), FVector::ZeroVector, FVector(0, 0, 3.6), En, 2.8, .12, true, TEXT("suvaq2"), { { 6.2, 1.1, 0, 2.1 } }, -.15);
					Mebelle(1.3, 1.6, Crm, 0), Mebelle(8, 1.0, Msm, 0), Mebelle(9.2, 7.0, Rfm, 0);
					break;
				case 3:
					CatiMt = TEXT("dam");
					Bina(TEXT("ev3"), 0, 0, En, Der, 2.6, .05, TEXT("agac"), { { { 3.6, 1.2, .9, 1.9, true } }, { { 1.3, 1.1, .9, 1.9, true }, { 3.9, 1.1, 0, 2.05 }, { 6.4, 1.1, .9, 1.9, true } }, { { 2.6, 1.2, .9, 1.9, true } }, {} }, TEXT("agac"), .04, true);
					Mebelle(7.9, 1.5, Crm, 0), Mebelle(2.0, 1.2, Msm, .2);
					break;
				case 4: IkiMertebe(En, Der); break;
				default:
					CatiMt = TEXT("dam");
					Bina(TEXT("ev5"), 0, 0, En, Der, 2.3, .04, TEXT("agac"), { {}, { { 1.8, 2.4, 0, 2.1 } }, {}, { { 1.6, .9, 1.2, 1.8 } } }, TEXT("agac"), 0, true);
					Mebelle(.5, 2.2, Rfm, 0);
			}
			Qeyd = nullptr;
		}
		CatiMt = TEXT("dam");
	}
	/// Daş ev: cənub tərəfdə açıq qalereya və bayır pilləkəni
	void IkiMertebe(double En, double Der) {
		const double H1 = 2.8, Dq = .22, Y1 = H1 + Dq;
		Bina(TEXT("ev4a"), 0, 0, En, Der, H1, .40, TEXT("das"), { { { 2, 1.1, 1.0, 2.0, true }, { 8.6, 1.1, 1.0, 2.0, true } }, { { 7.2, 1.3, 0, 2.1 }, { 9.6, 1.1, 1.0, 2.0, true } }, { { 3.5, 1.1, 1.0, 2.0, true } }, { { 3.5, 1.1, 1.0, 2.0, true } } }, TEXT("beton2"), Dq, false);
		Mebelle(1.0, 2.0, Rfm, 0), Mebelle(5, 1.1, Msm, 0);
		BinaY = Y1;
		CatiMt = TEXT("dam_q");
		Bina(TEXT("ev4b"), 0, 0, En, Der, 2.6, .25, TEXT("suvaq"), { { { 2, 1.2, .9, 2.0, true }, { 8.6, 1.2, .9, 2.0, true } }, { { 1.6, 1.3, .9, 2.0, true }, { 5.2, 1.1, 0, 2.1 }, { 8.8, 1.3, .9, 2.0, true } }, { { 3.6, 1.2, .9, 2.0, true } }, { { 3.6, 1.2, .9, 2.0, true } } }, TEXT("agac"), .05, true);
		Divar(TEXT("ev4_ara"), GV(0, BinaY, 0), FVector(7.4, 0, 0), Der, 2.6, .12, false, TEXT("suvaq2"), { { 5.4, 1.1, 0, 2.1 } }, -.125);
		Mebelle(9.8, 1.3, Crm, UE_DOUBLE_HALF_PI), Mebelle(3, 1.0, Msm, 0), Mebelle(1, 6.8, Crm, 0);
		BinaY = 0;
		FMeshQur Q;
		const double Z0 = Der + .3, Z1 = Der + 1.9, Z2 = Der + 2.95;
		Q3(Q, En * .5, H1 + Dq * .5, (Z0 + Z1) * .5, En + .6, Dq, Z1 - Z0, TEXT("beton2"));
		Q3(Q, 5.5, H1 + Dq * .5, (Z1 + Z2) * .5, 1.3, Dq, Z2 - Z1, TEXT("beton2"));
		const int32 N = 15;
		for (int32 I = 0; I < N; I++) { // bütöv daş pillələr
			const double Y = Y1 * (I + 1) / (N + 1), X = .75 + I * .28;
			Q3(Q, X, Y * .5, (Z1 + Z2) * .5, .285, Y, Z2 - Z1, TEXT("das"), .5);
		}
		for (double X : { .05, 4.0, 8.0, En - .05 }) {
			Q3(Q, X, H1 * .5, Z1 - .15, .22, H1, .22, TEXT("das"));
			Q3(Q, X, Y1 + 1.35, Z1 - .15, .10, 2.7, .10, TEXT("agac"));
		}
		auto Mehecer = [&](double Xa, double Za, double Xb, double Zb) {
			const double L = FVector2D(Xb - Xa, Zb - Za).Size();
			const int32 K = FMath::Max(2, FMath::RoundToInt32(L / .28));
			T3(Q, FVector(Xa, Y1 + 1.0, Za), FVector(Xb, Y1 + 1.0, Zb), .07, TEXT("agac"));
			for (int32 I = 0; I <= K; I++) T3(Q, FVector(FMath::Lerp(Xa, Xb, double(I) / K), Y1, FMath::Lerp(Za, Zb, double(I) / K)), FVector(FMath::Lerp(Xa, Xb, double(I) / K), Y1 + 1.0, FMath::Lerp(Za, Zb, double(I) / K)), .04, TEXT("agac"));
		};
		Mehecer(-.25, Z1 - .08, 4.8, Z1 - .08);
		Mehecer(6.2, Z1 - .08, En + .25, Z1 - .08);
		Mehecer(-.25, Z0, -.25, Z1 - .08);
		Mehecer(En + .25, Z0, En + .25, Z1 - .08);
		Mehecer(6.12, Z1, 6.12, Z2 - .05);
		Mehecer(4.9, Z2 - .05, 6.12, Z2 - .05);
		Q.Qutu(GV(En * .5, Y1 + 2.62, (Z0 + Z1) * .5 + .05), FVector((En + .8) * METR, (Z1 - Z0 + .7) * METR, .12), TEXT("dam_q"), 0, FQuat(FVector(1, 0, 0), -.16)); // qalereyanın damı
		Qoy(M(TEXT("ev4_qalereya"), Q), FVector::ZeroVector);
	}
	void EvQoy(const FEvYer &Y) {
		const FEv &E = Nov[Y.Nov];
		const FVector C = GV(E.O.X * .5, 0, E.O.Y * .5);
		const FRotator R(0, -90.0 * Y.Don, 0);
		for (const FHisse &H : E.H) Qoy(H.M, GV(Y.X, 0, Y.Z) + R.RotateVector(H.P - C), H.Yaw + Y.Don * UE_DOUBLE_HALF_PI, TEXT("Evler"));
	}

	void Mekteb() {
		const double X = 4, Z = -40, En = 22, Der = 16, H = 3.4, Q = .35;
		const TCHAR *S = TEXT("suvaq"), *I = TEXT("suvaq2");
		Bina(TEXT("mekteb"), X, Z, En, Der, H, Q, S,
				{ { { 2.4, 1.7, .95, 2.4, true }, { 9.9, 1.7, .95, 2.4, true }, { 17.5, 1.7, .95, 2.4, true } },
						{ { 1.1, 1.7, .95, 2.4, true }, { 4.6, 1.7, .95, 2.4, true }, { 9.9, 2.2, 0, 2.45 }, { 15.2, 1.7, .95, 2.4, true }, { 18.8, 1.7, .95, 2.4, true } },
						{ { 2.4, 1.7, .95, 2.4, true }, { 7.3, 1.4, 0, 2.2 }, { 11.8, 1.7, .95, 2.4, true } }, { { 2.4, 1.7, .95, 2.4, true }, { 7.3, 1.4, .95, 2.4, true }, { 11.8, 1.7, .95, 2.4, true } } },
				TEXT("beton3"), .25, false);
		const FVector K = GV(X, 0, Z);
		Divar(TEXT("mekteb_d1"), K, FVector(0, 0, 6.5), En, H, .15, true, I, { { 3, 1.2, 0, 2.15 }, { 10.4, 1.2, 0, 2.15 }, { 17.4, 1.2, 0, 2.15 } }, -.175);
		Divar(TEXT("mekteb_d2"), K, FVector(0, 0, 9.5), En, H, .15, true, I, { { 4.8, 1.2, 0, 2.15 }, { 9.2, 3.6, 0, 2.7 }, { 16, 1.2, 0, 2.15 } }, -.175);
		for (int32 J = 0; J < 2; J++) {
			Divar(FString::Printf(TEXT("mekteb_d%d"), 3 + J), K, FVector(J ? 15 : 7, 0, 0), 6.5, H, .15, false, I, {}, -.175 * .5);
			Divar(FString::Printf(TEXT("mekteb_d%d"), 5 + J), K, FVector(J ? 14 : 8, 0, 9.5), 6.5, H, .15, false, I, {}, -.175 * .5);
		}
		for (int32 A = 0; A < 3; A++)
			for (int32 B = 0; B < 2; B++) { // sinif otaqları
				Mebelle(X + 1.7 + A * 2.3, Z + 11.4 + B * 2.2, Msm, .04 * (A - B));
				Mebelle(X + 15.6 + A * 2.3, Z + 11.4 + B * 2.2, Msm, -.05 * (A + B));
				if (A < 2) Mebelle(X + 9 + A * 3.4, Z + 1.8 + B * 2.2, Msm, .03);
			}
		for (double Xx : { 1.2, 3.2, 5.2 }) Mebelle(X + Xx, Z + 1.4, Crm, 0);
		Mebelle(X + 21.0, Z + 1.5, Crm, 0);
		Mebelle(X + 16.2, Z + 1.3, Msm, UE_DOUBLE_HALF_PI);
		for (double Xx : { .6, 21.4 }) Mebelle(X + Xx, Z + 5.0, Rfm, 0);
		FMeshQur T; // yazı taxtaları, giriş pilləsi
		Q3(T, 1.0 + 3, 1.55, 9.5 + .10, 2.6, 1.2, .04, TEXT("boya"));
		Q3(T, 18, 1.55, 9.5 + .10, 1.8, 1.2, .04, TEXT("boya"));
		Q3(T, 11, .07, Der + 1.0, 3.6, .14, 1.6, TEXT("beton3"));
		Q3(T, 11, 2.75, Der + .95, 3.8, .12, 1.7, TEXT("beton3"));
		for (int32 J = -1; J <= 1; J += 2) Q3(T, 11 + J * 1.7, 1.37, Der + 1.55, .22, 2.64, .22, S);
		Qoy(M(TEXT("mekteb_xirda"), T), K, 0, TEXT("Binalar"));
	}

	/// Çay daşından alçaq hasar: A-dan B-yə
	void DasHasar(double X0, double Z0, double X1, double Z1, double H = 1.25) {
		const FVector2D A(X0, Z0), V = FVector2D(X1, Z1) - A;
		const int32 N = FMath::Max(1, FMath::RoundToInt32(V.Size() / 3.2));
		const double L = V.Size() / N;
		const FString An = FString::Printf(TEXT("das_hasar_%d_%d"), FMath::RoundToInt32(L * 100), FMath::RoundToInt32(H * 100));
		UStaticMesh **X = Anbar.Find(An);
		if (!X) {
			FMeshQur Q;
			Q3(Q, L * .5, H * .5 - .15, 0, L, H + .3, .42, TEXT("das"), 1.5);
			FRandomStream R(FMath::RoundToInt32(L * 1000));
			for (double a = .18; a < L - .1;) { // üst sıranın ayrı daşları
				const double E = FMath::Min(double(R.FRandRange(.28f, .55f)), L - a);
				Q3(Q, a + E * .5 - .18, H + .05, R.FRandRange(-.03f, .03f), E - .02, R.FRandRange(.12f, .24f), R.FRandRange(.38f, .47f), TEXT("das"), 2.5);
				a += E;
			}
			X = &Anbar.Add(An, M(An, Q));
		}
		for (int32 I = 0; I < N; I++) {
			const FVector2D P = A + V * I / N;
			Qoy(*X, GV(P.X, KKenar(P.X, P.Y) > 0 ? Yer(P.X, P.Y) : 0, P.Y), -FMath::Atan2(V.Y, V.X), TEXT("Hasar"));
		}
	}
	/// Taxta çəpər
	void Ceper(double X0, double Z0, double X1, double Z1) {
		const FVector2D A(X0, Z0), V = FVector2D(X1, Z1) - A;
		const int32 N = FMath::Max(1, FMath::RoundToInt32(V.Size() / 2.6));
		const double L = V.Size() / N;
		const FString An = FString::Printf(TEXT("ceper_%d"), FMath::RoundToInt32(L * 100));
		UStaticMesh **X = Anbar.Find(An);
		if (!X) {
			FMeshQur Q;
			FRandomStream R(FMath::RoundToInt32(L * 991));
			Q3(Q, 0, .6, 0, .10, 1.6, .10, TEXT("agac"));
			for (double Y : { .35, 1.0 }) Q3(Q, L * .5, Y, .05, L, .08, .035, TEXT("agac"));
			for (double a = .14; a < L - .05; a += .155) Q3(Q, a, .68 + R.FRandRange(-.05f, .05f), .08, .125, 1.3, .02, TEXT("agac"), .3);
			X = &Anbar.Add(An, M(An, Q));
		}
		for (int32 I = 0; I < N; I++) {
			const FVector2D P = A + V * I / N;
			Qoy(*X, GV(P.X, KKenar(P.X, P.Y) > 0 ? Yer(P.X, P.Y) : 0, P.Y), -FMath::Atan2(V.Y, V.X), TEXT("Hasar"));
		}
	}
	void Heyetler() {
		// məktəbin həyəti
		DasHasar(2.5, -6.5, 12, -6.5, 1.1), DasHasar(18, -6.5, 27.5, -6.5, 1.1), DasHasar(2.5, -22.5, 2.5, -6.5, 1.1), DasHasar(27.5, -22.5, 27.5, -6.5, 1.1);
		// evlərin həyətləri
		DasHasar(-78, -14, -62, -14), DasHasar(-78, -14, -78, 1), DasHasar(-62, -14, -62, -4);
		DasHasar(-46, -18, -30, -18), DasHasar(-46, -18, -46, -1.5);
		Ceper(-28, -2.4, -28, -20), Ceper(-39, -37, -24, -37), Ceper(-39, -37, -39, -20);
		DasHasar(-61, 11, -61, 26), DasHasar(-80, 26, -61, 26), DasHasar(-80, 12, -80, 26);
		Ceper(-46, 8.5, -46, 20), Ceper(-25, 7, -25, 21), DasHasar(-10, 21.5, -24, 21.5, 1.1);
		DasHasar(-46, 46, -28, 46), Ceper(-46, 29, -46, 46), Ceper(-26, 30, -26, 46);
		DasHasar(5.5, 22, 24, 22), DasHasar(24, 4, 24, 22), DasHasar(24, 20, 44, 20, 1.1);
		Ceper(6, 27, 22, 27), Ceper(22, 27, 22, 46), DasHasar(6, 46, 22, 46), DasHasar(8, 66, 24, 66), Ceper(24, 50, 24, 66);
		DasHasar(63, 3, 63, 20), DasHasar(46, 22, 63, 22), Ceper(72, -36, 72, -20), DasHasar(56, -38, 72, -38), DasHasar(56, -38, 56, -34);
		Ceper(6, -64, 42, -64), Ceper(23, -62, 23, -50), DasHasar(-22, -64, -4.5, -64), DasHasar(-22, -64, -22, -46);
		DasHasar(44, -37, 44, -24, 1.1);
		// qərb bağının hasarı: kəndə iki keçid
		DasHasar(-90, -14, -90, 4), DasHasar(-90, 13, -90, 30), DasHasar(-90, 38, -90, 74);
	}
	/// Elektrik dirəkləri arasında sallanan naqil
	void Naqil(const FVector &A, const FVector &B) {
		FMeshQur Q;
		const FVector V = B - A;
		const int32 N = 12;
		auto P = [&](int32 I) { const double T = double(I) / N; return V * T - FVector(0, 4 * T * (1 - T) * V.Size() * .028, 0); };
		for (int32 I = 0; I < N; I++)
			for (double Yn : { -.28, .28 }) {
				const FVector Y = FVector(-V.Z, 0, V.X).GetSafeNormal() * Yn;
				T3(Q, P(I) + Y, P(I + 1) + Y, .014, TEXT("qara"));
			}
		FMeshQur::FSecim S;
		S.bToqqusma = false;
		S.bNanite = false;
		Qoy(Q.Yaz(FString::Printf(TEXT("/Game/Xerite/Mesh/naqil_%d"), Say), Ozu, S), GV(A.X, A.Y, A.Z), 0, TEXT("Naqil"));
	}
	void Direkler() {
		FMeshQur Q;
		Q.Silindr(FVector(0, 0, -60), FVector(0, 0, 750), 13, 9, 12, TEXT("agac"));
		Q3(Q, 0, 7.1, 0, .12, .12, .9, TEXT("agac"));
		for (double Z : { -.28, .28 }) Q3(Q, 0, 7.24, Z, .07, .14, .07, TEXT("suvaq"));
		UStaticMesh *D = M(TEXT("elektrik"), Q);
		auto Sira = [&](const TArray<FVector2D> &L) {
			for (int32 I = 0; I < L.Num(); I++) {
				const FVector2D V = (L[FMath::Min(I + 1, L.Num() - 1)] - L[FMath::Max(I - 1, 0)]).GetSafeNormal();
				Qoy(D, GV(L[I].X, Yer(L[I].X, L[I].Y), L[I].Y), -FMath::Atan2(V.Y, V.X), TEXT("Naqil"));
				if (I) Naqil(FVector(L[I - 1].X, Yer(L[I - 1].X, L[I - 1].Y) + 7.3, L[I - 1].Y), FVector(L[I].X, Yer(L[I].X, L[I].Y) + 7.3, L[I].Y));
			}
		};
		Sira({ { -118, 18.5 }, { -84.5, 12.5 }, { -56, 7.3 }, { -27, 5.6 }, { 4.2, 4.0 }, { 30, 2.6 }, { 61, 2.2 }, { 92, 0 } });
		Sira({ { 4.2, 4.0 }, { 4.6, 28.5 }, { 6.4, 49 }, { 7.6, 75 }, { 9, 104 } });
		Sira({ { 4.2, 4.0 }, { 1.7, -24 }, { .9, -47 }, { 3.6, -76 } });
	}
	void Xirdalar() {
		FRandomStream R(77);
		// döyüş mövqeləri: məktəbin qabağı
		QumKisesi(9, -11, 4, true, R), QumKisesi(21, -11, 4, true, R), QumKisesi(4.6, -15, 3, false, R), QumKisesi(25.6, -14, 3, false, R), QumKisesi(-7, -2.2, 3, false, R), QumKisesi(31, -6, 3, false, R);
		Masin(-58, 9.2, true), Masin(43, 2.4, true), Masin(-6, 74, false);
		for (const FVector &A : { FVector(-54, -4.5, .2), FVector(-41, -15, .9), FVector(-66, 24, .4), FVector(-20, 27.9, .1), FVector(17, -62, .5), FVector(66, -35, 1.0), FVector(47, -16, .3), FVector(36, 18, .7), FVector(10, 25, .2), FVector(-38, 44, .6) }) {
			Esya(TEXT("qutu_taxta"), A.X, A.Y, A.Z);
			if (R.FRand() < .6) Esya(TEXT("qutu_taxta"), A.X + .05, A.Y + .03, A.Z + .3, .465);
		}
		for (const FVector2D &A : { FVector2D(-52, -10.8), FVector2D(-51.4, -10.4), FVector2D(24.5, -49), FVector2D(70, 14), FVector2D(70.6, 14.2), FVector2D(-23, -17), FVector2D(28, 36.5), FVector2D(19.5, 9.2) }) Esya(TEXT("celek"), A.X, A.Y, A.X * 2.1);
		for (const FVector2D &A : { FVector2D(-45, -5), FVector2D(41, -14), FVector2D(-10, 64) }) Esya(TEXT("kanistr"), A.X, A.Y, A.X);
		{ // ot tayaları
			FMeshQur Q;
			Q.Silindr(FVector(0, 0, -10), FVector(0, 0, 120), 165, 185, 18, TEXT("kules"), 1.2);
			Q.Silindr(FVector(0, 0, 120), FVector(0, 0, 290), 185, 14, 18, TEXT("kules"), 1.2);
			Q.Silindr(FVector(0, 0, 280), FVector(0, 0, 340), 5, 4, 6, TEXT("agac"));
			UStaticMesh *T = M(TEXT("taya"), Q);
			for (const FVector2D &A : { FVector2D(-52, -18), FVector2D(-64, 31), FVector2D(28, 41), FVector2D(74, 17), FVector2D(-31, 50), FVector2D(36, -62) }) Qoy(T, GV(A.X, KKenar(A.X, A.Y) > 0 ? Yer(A.X, A.Y) : 0, A.Y), A.X, TEXT("Esya"), R.FRandRange(.85f, 1.1f));
			FMeshQur S; // su quyusu
			for (int32 I = 0; I < 12; I++) {
				const double A = I * PI2 / 12;
				S.Qutu(GV(FMath::Cos(A) * .75, .42, FMath::Sin(A) * .75), FVector(28, 42, 92), TEXT("das"), 2.5, FQuat(FVector::UpVector, A));
			}
			for (int32 K = -1; K <= 1; K += 2) Q3(S, K * .9, 1.1, 0, .12, 2.2, .12, TEXT("agac"));
			T3(S, FVector(-1.0, 1.9, 0), FVector(1.0, 1.9, 0), .13, TEXT("agac"));
			for (int32 K = -1; K <= 1; K += 2) S.Qutu(GV(0, 2.38, K * .42), FVector(230, 105, 2), TEXT("dam"), 0, FQuat(FVector(1, 0, 0), -K * .5));
			UStaticMesh *Sq = M(TEXT("quyu"), S);
			for (const FVector2D &A : { FVector2D(-48, -14), FVector2D(27, 24.5) }) Qoy(Sq, GV(A.X, 0, A.Y), .4, TEXT("Esya"));
		}
		// bağlar
		for (double X = -126; X < -94; X += 6.4)
			for (double Z = -8; Z < 72; Z += 6.6) {
				const double Xx = X + R.FRandRange(-.8f, .8f), Zz = Z + R.FRandRange(-.8f, .8f);
				if (Rl.Yol(Xx, Zz) < 5.5 || FVector2D(Xx + 92, Zz - 34).Size() < 5 || R.FRand() < .12) continue;
				MeyveQoy(Xx, Zz, R);
			}
		for (const FVector2D &A : { FVector2D(-74, -11.5), FVector2D(-65, -12), FVector2D(-43, -14.5), FVector2D(-33, -14), FVector2D(-36, -33.5), FVector2D(-21, -35), FVector2D(-76, 24), FVector2D(-66, 12.5), FVector2D(-43, 17.5), FVector2D(-28, 18.5), FVector2D(-43, 42), FVector2D(-30, 42.5), FVector2D(-24, 45), FVector2D(-9, 47), FVector2D(-19, 64),
					 FVector2D(21.5, 19), FVector2D(8, 42.5), FVector2D(19, 44), FVector2D(21, 63), FVector2D(40, 17.5), FVector2D(29, 24.5), FVector2D(60, 19), FVector2D(59, -36), FVector2D(70, -33), FVector2D(8, -62), FVector2D(40, -60), FVector2D(-19, -61), FVector2D(-7, -41), FVector2D(41, -20), FVector2D(6, -9), FVector2D(24.5, -8.5), FVector2D(-52, 29), FVector2D(-58, 34), FVector2D(52, -12) })
			if (Rl.Bina(A.X, A.Y) > 1.6) MeyveQoy(A.X, A.Y, R, .75, 1.15);
	}
	void Isiqlar() {
		auto Kuce = [&](double X, double Z, double Dx, double Dz) { L(X, 5.3, Z, FVector(Dx, -1, Dz), 18, 68, Isti, true, 230); };
		Kuce(-56, 6.3, 0, -.4), Kuce(-27, 4.6, 0, -.4), Kuce(3.3, 3.2, -.35, -.35), Kuce(30, 1.6, 0, -.4), Kuce(61, 1.2, 0, -.4), Kuce(3.6, 28.5, -.4, 0), Kuce(.2, -46, -.4, .1);
		// məktəb: giriş, dəhliz, otaqlar
		L(15, 2.66, -22.9, FVector(0, -1, .35), 11, 66, Isti, false, 75);
		for (const FVector2D &P : { FVector2D(8, -27), FVector2D(22, -27), FVector2D(15, -27.3), FVector2D(9, -32), FVector2D(21, -32), FVector2D(15, -36.8), FVector2D(22.5, -36.8) }) L(P.X, 3.3, P.Y, FVector(0, -1, 0), 9, 76, Otaq, false, 62);
		// yaşayan evlər
		L(-34.5, 2.85, -7, FVector(0, -1, 0), 8, 76, Otaq, false, 55);
		L(-16, 2.75, 14.5, FVector(0, -1, 0), 8, 76, Otaq, false, 55);
		L(37, 2.85, -28, FVector(0, -1, 0), 8, 76, Otaq, false, 55);
	}
};
} // namespace

void KendQur(FQur &Q) {
	Rl = FRelyef();
	Rl.Yollar = {
		{ { { -330, 40 }, { -230, 22 }, { -130, 14 }, { -84, 8 }, { -50, 3 }, { -25, 1.5 }, { 0, 0 }, { 30, -2 }, { 58, -2 }, { 86, -4 }, { 130, -8 }, { 220, 4 }, { 330, 20 } }, 2.7 },
		{ { { 20, 300 }, { 8, 190 }, { 6, 140 }, { 4, 88 }, { 2, 46 }, { 0, 26 }, { 0, 0 }, { -2, -44 }, { 0, -70 }, { 2, -92 }, { 6, -140 }, { 14, -240 }, { 10, -370 } }, 2.4 },
		{ { { -50, 3 }, { -50, 24 }, { -25, 26 }, { 0, 26 } }, 1.7 },
		{ { { 58, -2 }, { 52, -24 }, { 50, -44 }, { 24, -45 }, { -2, -44 } }, 1.7 },
	};
	for (const FEvYer &E : Evler) {
		FVector2D O = EvOlcu(E.Nov) * .5;
		if (E.Don & 1) Swap(O.X, O.Y);
		FBox2D B(FVector2D(E.X, E.Z) - O, FVector2D(E.X, E.Z) + O);
		if (E.Nov == 4) (E.Don == 2 ? B.Min.Y : B.Max.Y) += E.Don == 2 ? -3 : 3;
		Rl.Binalar.Add(B);
	}
	Rl.Binalar.Add(FBox2D(FVector2D(4, -40), FVector2D(26, -22.3)));
	Rl.Yer = KYer;
	Rl.Kenar = KKenar;
	Rl.Reng = KReng;
	Rl.Ehtimal = KEhtimal;
	Rl.Qisa = [](double X, double Z) { return KKenar(X, Z) <= 0 && Kuy(X, Z, 14, 2, 640) > -.1; };
	FKend K;
	K.W = Q.W;
	K.XrAd = Q.XrAd;
	K.Yerler();
	K.MebelQur();
	K.EvNumuneleri();
	for (const FEvYer &E : Evler) K.EvQoy(E);
	K.Mekteb();
	K.Heyetler();
	K.Direkler();
	K.Xirdalar();
	K.Isiqlar();
	FQur::FBitki B;
	B.Agac = 1900;
	B.Kol = 1500;
	B.Ot = 9500;
	B.Cemen = 250000;
	B.AgacS = { { -255, -255 }, { 255, 255 } };
	B.KolS = { { -165, -150 }, { 150, 150 } };
	B.OtS = { { -135, -105 }, { 115, 112 } };
	B.CemenS = { { -138, -108 }, { 118, 114 } };
	K.Bitki(B);
	Q.Say = K.Say;
	Q.Anbar = MoveTemp(K.Anbar);
}
} // namespace Hazirliq::Xr
