// Evin dağılması: bütöv evin qutuları dağıntı səthi boyunca xırdalanır, kəsilən hissə uçqun topasına çevrilir
#include "Dagilma.h"

namespace Hazirliq::Xr {
namespace {
/// Hamar küy, təxminən -1..1
double Ky(const FVector &P, double Olcu, double Yan) { return 1.5 * FMath::PerlinNoise3D(FVector(P.X / Olcu + Yan, P.Y / Olcu - Yan * .7, P.Z / Olcu + Yan * .3)); }
}

void Dagit(const FMeshQur &X, FMeshQur &Q, int32 Nov, int32 Toxum) {
	FRandomStream R(Toxum);
	FBox Qb(ForceInit);
	for (const FMeshQur::FKub &K : X.Kublar) { // özül və eyvan ölçünü pozmasın: yalnız divarlar
		if (K.C.Z < 60) continue;
		const FVector H = K.Don.RotateVector(K.O * .5).GetAbs();
		Qb += K.C - H, Qb += K.C + H;
	}
	const double En = Qb.GetSize().X / METR, Der = Qb.GetSize().Y / METR, Hun = Qb.Max.Z / METR, Yn = Toxum * .137;
	const bool bHund = Hun > 7.5;
	const double S = Nov == 1 ? -1 : 1;

	// dağıntı səthi: f > 0 qalır (m, təxmini məsafə)
	struct FDelik { FVector P, R; };
	TArray<FDelik> Dl;
	const FVector Mr = bHund ? FVector(S * En * .36, Der * .08, Hun * .92) : FVector(S * En * .30, Der * .14, Hun * .86);
	const FVector Rd = bHund ? FVector(En * .19, Der * .62, Hun * .86) : FVector(En * .31, Der * .45, Hun * .66);
	if (Nov < 2) {
		Dl.Add({ Mr, Rd });
		for (int32 I = 0; I < (bHund ? 7 : 3); I++) { // ayrı mərmi dəlikləri
			const double T = R.FRandRange(.5f, 1.05f);
			const bool bX = R.FRand() < .7;
			Dl.Add({ FVector((bX ? R.FRandRange(-.42f, .42f) : (R.FRand() < .5 ? -.5 : .5)) * En, (bX ? (R.FRand() < .5 ? -.5 : .5) : R.FRandRange(-.4f, .4f)) * Der, R.FRandRange(1.2f, float(Hun) * .8f)), FVector(T, T, T) });
		}
	}
	auto F = [&](const FVector &Sm) {
		const FVector P = Sm / METR;
		if (P.Z < .14) return 50.0; // özül və döşəmə yerində qalır
		if (Nov == 2) {
			const FVector2D Kc(En * .5 - FMath::Abs(P.X), Der * .5 - FMath::Abs(P.Y));
			double H = .55 + .9 * (Ky(FVector(P.X, P.Y, 0), 2.1, Yn) + .35) + 1.5 * FMath::Exp(-Kc.Size() / 1.3) * (Ky(FVector(P.X, P.Y, 0), 9, Yn + 5) + .8);
			if (bHund) H += Hun * .30 * FMath::SmoothStep(.10, .42, -P.X / En + .12 * Ky(P, 4, Yn + 2)) * (1 + .4 * Ky(P, 3, Yn + 9)); // bir ucda bir neçə mərtəbə dik qalır
			return (H - P.Z) / 1.7 + .12 * Ky(P, .7, Yn + 3);
		}
		double M = 1e9;
		for (const FDelik &D : Dl) M = FMath::Min(M, (((P - D.P) / D.R).Size() - 1) * D.R.GetMin());
		return M + (bHund ? .8 : .45) * Ky(P, bHund ? 2.6 : 1.5, Yn) * FMath::Min(1.0, .35 + P.Z * .2) + .10 * Ky(P, .5, Yn + 7);
	};
	TMap<FName, double> Hc; ///< uçan hissənin həcmi (m³), materiala görə
	auto Bol = [&](auto &&Oz, const FMeshQur::FKub &K, const FVector &C, const FVector &O, bool bBut) -> void {
		const double Rr = O.Size() * .5 / METR, f = F(C);
		const double Zy = C.Z / METR - Rr; // döşəmə kimi yastı qutu tam qalsın
		if (f >= Rr * 1.05 || Zy + 2 * Rr < .14) {
			Q.Qutu(C, O, K.Mat, bBut ? K.F : 0, K.Don);
			return;
		}
		auto Ucdu = [&] { Hc.FindOrAdd(K.Mat) += O.X * O.Y * O.Z / 1e6; };
		if (f <= -Rr * 1.05) return Ucdu();
		const int32 A = O.X >= O.Y && O.X >= O.Z ? 0 : O.Y >= O.Z ? 1 : 2;
		if (O[A] > (bHund ? 62 : 40)) {
			const double U = R.FRandRange(.38f, .62f);
			FVector O1 = O, O2 = O, D1 = FVector::ZeroVector, D2 = FVector::ZeroVector;
			O1[A] = O[A] * U, O2[A] = O[A] * (1 - U);
			D1[A] = -(O[A] - O1[A]) * .5, D2[A] = (O[A] - O2[A]) * .5;
			Oz(Oz, K, C + K.Don.RotateVector(D1), O1, false);
			Oz(Oz, K, C + K.Don.RotateVector(D2), O2, false);
			return;
		}
		if (f < 0) return Ucdu();
		// kənardakı parça yerindən bir az oynayıb
		const FQuat T(FRotator(R.FRandRange(-2.4f, 2.4f), R.FRandRange(-2.4f, 2.4f), R.FRandRange(-2.4f, 2.4f)));
		Q.Qutu(C + FVector(R.FRandRange(-1.2f, 1.2f), R.FRandRange(-1.2f, 1.2f), R.FRandRange(-1.f, .4f)), O, K.Mat, 0, T * K.Don);
	};
	for (const FMeshQur::FKub &K : X.Kublar) Bol(Bol, K, K.C, K.O, true);
	// kirəmit, alın divarı, at beli: üçbucaqlar
	auto Ub = [&](auto &&Oz, const FMeshQur::FUc &U, int32 D) -> void {
		const FVector M = (U.P[0] + U.P[1] + U.P[2]) / 3;
		const double Rr = FMath::Max3(FVector::Dist(M, U.P[0]), FVector::Dist(M, U.P[1]), FVector::Dist(M, U.P[2])) / METR, f = F(M);
		if (f >= Rr || (Rr < .3 && f > 0) || D > 14) {
			if (f > 0) Q.UcbucaqR(U.P, U.N, U.U, U.Mat, U.R);
			return;
		}
		if (f <= -Rr || Rr < .3) return;
		int32 E = 0; // ən uzun tərəf yarıya bölünür
		for (int32 I = 1; I < 3; I++)
			if (FVector::DistSquared(U.P[I], U.P[(I + 1) % 3]) > FVector::DistSquared(U.P[E], U.P[(E + 1) % 3])) E = I;
		const int32 G = (E + 1) % 3;
		FMeshQur::FUc A = U, B = U;
		A.P[G] = B.P[E] = (U.P[E] + U.P[G]) * .5;
		A.N[G] = B.N[E] = (U.N[E] + U.N[G]) * .5;
		A.U[G] = B.U[E] = (U.U[E] + U.U[G]) * .5;
		A.R[G] = B.R[E] = (U.R[E] + U.R[G]) * .5f;
		Oz(Oz, A, D + 1), Oz(Oz, B, D + 1);
	};
	for (const FMeshQur::FUc &U : X.Ucler) Ub(Ub, U, 0);

	// uçqun: topa və üstündə parçalar
	double Hm = 0;
	for (const auto &V : Hc) Hm += V.Value;
	if (Hm < .5) return;
	static const TSet<FName> Yungul = { TEXT("dam"), TEXT("dam_q"), TEXT("kiremit"), TEXT("agac"), TEXT("cerceve"), TEXT("anbar"), TEXT("tavan"), TEXT("doseme") };
	TArray<FName> Ag, Yg;
	TArray<double> Agp, Ygp;
	double As = 0, Ys = 0;
	for (const auto &V : Hc) {
		const bool b = Yungul.Contains(V.Key);
		(b ? Yg : Ag).Add(V.Key);
		(b ? Ygp : Agp).Add(V.Value);
		(b ? Ys : As) += V.Value;
	}
	auto Sec = [&](const TArray<FName> &L, const TArray<double> &P, double T) {
		double U = R.FRand() * T;
		for (int32 I = 0; I < L.Num(); I++)
			if ((U -= P[I]) <= 0) return L[I];
		return L.Num() ? L.Last() : FName(TEXT("das"));
	};
	const FVector2D Tm = Nov == 2 ? FVector2D(0, 0) : FVector2D(Mr.X, Mr.Y), Tr = Nov == 2 ? FVector2D(En * .5 + 1.1, Der * .5 + 1.1) : FVector2D(Rd.X * 1.05 + .8, Rd.Y * 1.05 + .9);
	const double Sh = (Nov == 2 ? 4.0 : UE_DOUBLE_PI) * Tr.X * Tr.Y, Oh = FMath::Clamp(As * 1.7 / Sh, .12, Nov == 2 ? 3.4 : 1.9);
	auto Tp = [&](double Px, double Py) { // topanın hündürlüyü (m)
		const double U = (Px - Tm.X) / Tr.X, V = (Py - Tm.Y) / Tr.Y;
		const double D = Nov == 2 ? FMath::Max(FMath::Abs(U), FMath::Abs(V)) : FMath::Sqrt(U * U + V * V);
		const double K = 1 - FMath::SmoothStep(.45, 1.0, D);
		return -.12 + K * Oh * (1.35 + .8 * Ky(FVector(Px, Py, 0), 2.4, Yn + 11) + .3 * Ky(FVector(Px, Py, 0), .8, Yn + 13));
	};
	const FName Am = Sec(Ag, Agp, As) == TEXT("agac") ? FName(TEXT("das")) : TEXT("das");
	{
		const double Ad = bHund ? .7 : .45;
		const int32 Nx = FMath::CeilToInt32(2 * Tr.X / Ad), Ny = FMath::CeilToInt32(2 * Tr.Y / Ad);
		auto N3 = [&](int32 I, int32 J) {
			const double Px = Tm.X - Tr.X + I * Ad, Py = Tm.Y - Tr.Y + J * Ad;
			return FVector(Px, Py, Tp(Px, Py)) * METR;
		};
		for (int32 J = 0; J < Ny; J++)
			for (int32 I = 0; I < Nx; I++) {
				const FVector P[4] = { N3(I, J), N3(I + 1, J), N3(I + 1, J + 1), N3(I, J + 1) };
				if (P[0].Z < -8 && P[1].Z < -8 && P[2].Z < -8 && P[3].Z < -8) continue;
				for (int32 T = 0; T < 2; T++) {
					const FVector A = P[0], B = T ? P[2] : P[1], C = T ? P[3] : P[2], Nr = FVector::CrossProduct(B - A, C - A).GetSafeNormal();
					Q.Ucbucaq({ A, B, C }, { Nr, Nr, Nr }, { FVector2D(A) / METR, FVector2D(B) / METR, FVector2D(C) / METR }, Am);
				}
			}
	}
	auto Yr = [&](double Pay) {
		for (int32 I = 0; I < 20; I++) {
			const double Px = Tm.X + R.FRandRange(-1.f, 1.f) * Tr.X * Pay, Py = Tm.Y + R.FRandRange(-1.f, 1.f) * Tr.Y * Pay;
			if (Tp(Px, Py) > .02 || I > 16) return FVector(Px, Py, FMath::Max(Tp(Px, Py), 0.0));
		}
		return FVector(Tm.X, Tm.Y, 0);
	};
	const int32 N = FMath::Min(int32(Sh * (bHund ? 2.6 : 3.4)), 1500);
	if (Ag.Num())
		for (int32 I = 0; I < N; I++) { // daş və beton parçaları
			const FVector P = Yr(1.08);
			const double B = FMath::Pow(R.FRand(), 2.2) * (bHund ? 1.0 : .55) + .14;
			Q.Qutu((P + FVector(0, 0, B * .12)) * METR, FVector(B, B * R.FRandRange(.5f, .95f), B * R.FRandRange(.3f, .7f)) * METR, Sec(Ag, Agp, As), FMath::Min(3.0, B * 6), FQuat(FRotator(R.FRandRange(-35, 35), R.FRandRange(0, 360), R.FRandRange(-35, 35))));
		}
	if (bHund)
		for (int32 I = 0; I < int32(Sh * .11); I++) { // sınıq tavan plitələri və ucundan çıxan armatur
			const FVector P = Yr(.95);
			const double L = R.FRandRange(1.2f, 3.4f), W = R.FRandRange(.9f, 1.9f);
			const FQuat D(FRotator(R.FRandRange(-38, 38), R.FRandRange(0, 360), R.FRandRange(-24, 24)));
			const FVector C = (P + FVector(0, 0, .3)) * METR;
			Q.Qutu(C, FVector(L, W, .18) * METR, TEXT("beton2"), 1, D);
			for (double A = -W * .4; A < W * .45; A += .3) {
				const FVector B0 = C + D.RotateVector(FVector(L * .5 - .05, A, 0) * METR);
				Q.Tir(B0, B0 + D.RotateVector(FVector(R.FRandRange(.2f, .8f), R.FRandRange(-.15f, .15f), R.FRandRange(-.3f, .2f)) * METR), 1.6, TEXT("polad"));
			}
		}
	if (Ys > 0)
		for (int32 I = 0; I < int32(FMath::Clamp(Sh * .30, 4.0, 60.0)); I++) { // çatı vərəqləri, kirəmit, taxta
			const FVector P = Yr(1.05);
			const FName M = Sec(Yg, Ygp, Ys);
			const FQuat D(FRotator(R.FRandRange(-40, 40), R.FRandRange(0, 360), R.FRandRange(-30, 30)));
			if (M == TEXT("agac") || M == TEXT("cerceve")) Q.Qutu((P + FVector(0, 0, .25)) * METR, FVector(R.FRandRange(.9f, 3.2f), .11, .09) * METR, M, .5, D);
			else if (M == TEXT("kiremit")) Q.Qutu((P + FVector(0, 0, .08)) * METR, FVector(R.FRandRange(.2f, .9f), R.FRandRange(.2f, .7f), .04) * METR, M, 0, D);
			else Q.Qutu((P + FVector(0, 0, .22)) * METR, FVector(R.FRandRange(.8f, 2.4f), R.FRandRange(.6f, 1.2f), M == TEXT("dam") || M == TEXT("dam_q") ? .01 : .05) * METR, M, 0, D);
		}
}
} // namespace Hazirliq::Xr
