#include "Dunya.h"

#include "Algo/AnyOf.h"
#include "Canli.h"
#include "Effekt.h"
#include "Async/Async.h"
#include "CompGeom/PolygonTriangulation.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialParameterCollection.h"
#include "NavigationSystem.h"
#include "NavMesh/RecastNavMesh.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Ses.h"
#include "YerMesh.h"

using namespace Qarabag;

namespace {
constexpr int32 SON = 11;                 ///< ən dəqiq dərəcə: 90 m-lik parça, 1.5 m-lik addım
constexpr int32 QN = 60;                  ///< parçanın tərəfindəki xana sayı
constexpr double KOK = 2 * YARIM;
constexpr double HB = 90;                 ///< bitki xanası (m)
constexpr double HE = 360;                ///< bina xanası (m)
constexpr double HO = 15;                 ///< ot xanası (m)
constexpr double YOXOL = 5e-5;              ///< gizlədilən nüsxənin ölçüsü: bu qədər kiçikdə mühərrik fiziki gövdəni də silir
double Tr(int32 L) { return KOK / (1 << L); }
uint64 Acar(int32 L, int32 I, int32 J) { return uint64(L) << 48 | uint64(I) << 24 | uint64(J); }
double Kuy(double X, double Z, double Olcu, double Yan) { return FMath::PerlinNoise2D(FVector2D(X / Olcu + 31.7 + Yan, Z / Olcu - 11.3 + Yan * .7)); }
uint8 B8(double V) { return uint8(FMath::Clamp(V, 0.0, 1.0) * 255 + .5); }

struct FQ { FVector2D M0; double H0; }; ///< sıfır nöqtəsi
FVector3f Yerli(const FVector &P, const FVector &Mk) { return FVector3f(P - Mk); }

/// Yol və ya çay boyunca lent. Duyun: en kəsiyi yazan funksiya
struct FLent {
	FYerVeri &V;
	const FTorpaq &T;
	/// I-ci düyündəki istiqamət (qonşu parçaların ortası)
	FVector2D Yon(int32 Bas, int32 Say, int32 I) const {
		const int32 A = FMath::Max(I - 1, Bas), B = FMath::Min(I + 1, Bas + Say - 1);
		return FVector2D(T.Nq[B].X - T.Nq[A].X, T.Nq[B].Y - T.Nq[A].Y).GetSafeNormal();
	}
	template <class F> void Parca(int32 Bas, int32 Say, int32 I, double En, int32 K, double Addim, F Yaz) {
		const FVector3f &A = T.Nq[I], &B = T.Nq[I + 1];
		const FVector2D Ya = Yon(Bas, Say, I), Yb = Yon(Bas, Say, I + 1);
		const double L = FVector2f::Distance(FVector2f(A.X, A.Y), FVector2f(B.X, B.Y));
		const int32 N = FMath::Max(1, FMath::CeilToInt32(L / Addim));
		const uint32 V0 = V.V.Num();
		for (int32 S = 0; S <= N; S++) {
			const double U = double(S) / N;
			const FVector2D Y = FMath::Lerp(Ya, Yb, U).GetSafeNormal(), Yn(-Y.Y, Y.X), M(FMath::Lerp(A.X, B.X, U), FMath::Lerp(A.Y, B.Y, U));
			for (int32 C = 0; C < K; C++) {
				const double W = double(C) / (K - 1) * 2 - 1;
				Yaz(M + Yn * W * En, W, FMath::Lerp(double(A.Z), double(B.Z), U), U * L);
			}
		}
		for (int32 S = 0; S < N; S++)
			for (int32 C = 0; C + 1 < K; C++) {
				const uint32 P = V0 + S * K + C;
				V.Dord(P, P + 1, P + K + 1, P + K);
			}
	}
};

/// Torpağın bir parçası, üstündəki asfalt və su. İş axınında
ADunya::FNetice Parca(int32 L, int32 I0, int32 J0, FQ Q, bool bPlan) {
	const FTorpaq &T = FTorpaq::Al();
	const double S = Tr(L), D = S / QN, X0 = -YARIM + I0 * S, Z0 = -YARIM + J0 * S;
	ADunya::FNetice R;
	const double Ym = T.Xam(X0 + S / 2, Z0 + S / 2) - Q.H0;
	R.Mk = GV(X0 + S / 2 - Q.M0.X, Ym, Z0 + S / 2 - Q.M0.Y);
	auto V = MakeShared<FYerVeri>();
	constexpr int32 G = QN + 3;
	TArray<double> H;
	TArray<FNoqte> Nq;
	H.SetNumUninitialized(G * G);
	const bool bInce = D < 13;
	if (bInce) Nq.SetNum(G * G);
	for (int32 J = 0; J < G; J++)
		for (int32 I = 0; I < G; I++) {
			const double X = X0 + (I - 1) * D, Z = Z0 + (J - 1) * D;
			double &Y = H[J * G + I];
			FNoqte *N = bInce ? &Nq[J * G + I] : nullptr;
			Y = T.Yer(X, Z, D, N);
			if (D > 5 && D < 200) { // uzaq meşə: ağacların təpəsindən keçən səth
				const double Ms = T.Mese(X, Z);
				if (Ms > .2) {
					double K = Hamar(.28, .62, Ms + .25 * Kuy(X, Z, 23, 1)) * (7 + (D < 30 ? 4.5 * Kuy(X, Z, 15, 2) + 2.5 * Kuy(X, Z, 6.3, 5) : 0));
					if (N) K *= Hamar(1, 6, FMath::Min(N->Yol, N->Su));
					Y += K;
				}
			}
		}
	V->V.Reserve((QN + 1) * (QN + 1) + 4 * (QN + 1));
	V->I.Reserve(QN * QN * 6 + 4 * QN * 6);
	for (int32 J = 0; J <= QN; J++)
		for (int32 I = 0; I <= QN; I++) {
			const int32 C = (J + 1) * G + I + 1;
			const double X = X0 + I * D, Z = Z0 + J * D, Y = H[C];
			FYerVeri::FTepe &P = V->V.AddDefaulted_GetRef();
			P.P = Yerli(GV(X - Q.M0.X, Y - Q.H0, Z - Q.M0.Y), R.Mk);
			P.N = FVector3f(float(H[C - 1] - H[C + 1]), float(H[C - G] - H[C + G]), float(2 * D)).GetSafeNormal();
			P.U0 = FVector2f(float((X + YARIM) / KOK), float((Z + YARIM) / KOK));
			double Cl = T.Pay(EOrtuk::Cilpaq, X, Z) * .9 + T.Pay(EOrtuk::Seher, X, Z) * .45, Cn = 0, Ox = 1, Ys = T.Pay(EOrtuk::Su, X, Z);
			if (bInce) {
				const FNoqte &N = Nq[C];
				if (N.YolNov == 2) Cn = 1 - Hamar(-.5, .9, N.Yol), Cl = FMath::Max(Cl, .8 * (1 - Hamar(.2, 2.4, N.Yol)));
				else if (N.YolNov == 3) Cl = FMath::Max(Cl, .95 * (1 - Hamar(-.5, .7, N.Yol)));
				else if (N.YolNov < 2) Cn = 1 - Hamar(.5, 2.0, N.Yol), Cl = FMath::Max(Cl, .7 * (1 - Hamar(1.0, 4.0, N.Yol)));
				else if (N.YolNov == 4) Cl = FMath::Max(Cl, .8 * (1 - Hamar(-.2, .8, N.Yol)));
				if (N.YolNov == 2 || N.YolNov == 3) Ox = N.Ox / 8;
				if (N.Su < 9) Cn = FMath::Max(Cn, .8 * (1 - Hamar(1.5, 9, N.Su + 3 * Kuy(X, Z, 7, 8)))), Ys = FMath::Max(Ys, 1 - Hamar(-.2, 1.6, N.Su));
			}
			P.U1 = FVector2f(float(T.Pay(EOrtuk::Ekin, X, Z)), float(Ys));
			P.C = FColor(B8(Cl), B8(Cn), B8(Ox), B8(T.Mese(X, Z)));
		}
	for (int32 J = 0; J < QN; J++)
		for (int32 I = 0; I < QN; I++) {
			const uint32 A = J * (QN + 1) + I, B = A + QN + 1;
			if ((I + J) & 1) V->Dord(A, B, B + 1, A + 1);
			else V->Dord(A + 1, A, B, B + 1);
		}
	// ətək: fərqli dəqiqlikli parçaların arasında dəlik görünməsin
	const float Et = float(METR * (1.2 + D * .55));
	auto Etek = [&](TFunctionRef<uint32(int32)> No, const FVector3f &Xr) {
		const uint32 B0 = V->V.Num();
		for (int32 K = 0; K <= QN; K++) {
			FYerVeri::FTepe P = V->V[No(K)];
			P.P.Z -= Et;
			V->V.Add(P);
		}
		for (int32 K = 0; K < QN; K++) {
			const uint32 A = No(K), B = No(K + 1), C = B0 + K + 1, E = B0 + K;
			const FVector3f Nr = FVector3f::CrossProduct(V->V[C].P - V->V[A].P, V->V[B].P - V->V[A].P);
			if (FVector3f::DotProduct(Nr, Xr) > 0) V->Dord(A, B, C, E);
			else V->Dord(A, E, C, B);
		}
	};
	Etek([](int32 K) { return uint32(K); }, FVector3f(0, -1, 0));
	Etek([](int32 K) { return uint32(QN * (QN + 1) + K); }, FVector3f(0, 1, 0));
	Etek([](int32 K) { return uint32(K * (QN + 1)); }, FVector3f(-1, 0, 0));
	Etek([](int32 K) { return uint32(K * (QN + 1) + QN); }, FVector3f(1, 0, 0));
	V->Bitir();
	R.Yer = V;
	if (D > 13 || bPlan) return R;

	const FBox2D Qt(FVector2D(X0, Z0), FVector2D(X0 + S, Z0 + S));
	auto Ortada = [&](int32 I) { return Qt.IsInside(FVector2D((T.Nq[I].X + T.Nq[I + 1].X) * .5, (T.Nq[I].Y + T.Nq[I + 1].Y) * .5)); };
	auto Lent = [&](const TSharedPtr<FYerVeri> &O, const FVector2D &P, double Y, double U, double W, double K0, double K1) {
		FYerVeri::FTepe &Tp = O->V.AddDefaulted_GetRef();
		Tp.P = Yerli(GV(P.X - Q.M0.X, Y - Q.H0, P.Y - Q.M0.Y), R.Mk);
		Tp.N = FVector3f(0, 0, 1);
		Tp.U0 = FVector2f(float(U), float(W));
		Tp.U1 = FVector2f(float(K0), float(K1));
		Tp.C = FColor::White;
	};
	auto Yl = MakeShared<FYerVeri>(), Sv = MakeShared<FYerVeri>();
	FLent Ly{ *Yl, T }, Ls{ *Sv, T };
	T.Yollar_(Qt, [&](int32 Y, int32 I) {
		const FYol &Yo = T.Yol[Y];
		if (Yo.Nov > 1 || (D > 7 && Yo.Nov > 0 && Yo.En < 3.3) || !Ortada(I)) return;
		const double Ust = D < 2 ? .045 : .05 + D * .035;
		const int32 B0 = Yl->V.Num();
		Ly.Parca(Yo.Bas, Yo.Say, I, Yo.En, D < 2 ? 5 : 3, FMath::Max(4.0, D * 2.5), [&](const FVector2D &P, double W, double Yx, double U) {
			const double Yy = Yo.bKorpu ? Yx + .05 : T.Yer(P.X, P.Y, 1.5) + Ust;
			Lent(Yl, P, Yy, W, U + I * 7.0, Yo.Nov, Yo.En);
		});
		if (Yo.bKorpu) { // körpünün yan divarları və altı
			const int32 K = D < 2 ? 5 : 3, Sr = (Yl->V.Num() - B0) / K;
			for (int32 Yn = 0; Yn < 2; Yn++)
				for (int32 C = 0; C + 1 < Sr; C++) {
					const int32 A = B0 + C * K + (Yn ? K - 1 : 0), B = A + K;
					FYerVeri::FTepe P[4] = { Yl->V[A], Yl->V[B], Yl->V[B], Yl->V[A] };
					P[2].P.Z -= 90, P[3].P.Z -= 90;
					const uint32 V0 = Yl->V.Num();
					for (auto &X : P) X.U1.X = 5, Yl->V.Add(X);
					Yl->Dord(V0, V0 + 1, V0 + 2, V0 + 3);
					Yl->Dord(V0 + 3, V0 + 2, V0 + 1, V0);
				}
		}
	});
	for (int32 K = 0; K + 2 < Yl->I.Num(); K += 3) { // lentin normalı
		const FVector3f N = FVector3f::CrossProduct(Yl->V[Yl->I[K + 2]].P - Yl->V[Yl->I[K]].P, Yl->V[Yl->I[K + 1]].P - Yl->V[Yl->I[K]].P).GetSafeNormal();
		if (N.Z > .2f)
			for (int32 C = 0; C < 3; C++) Yl->V[Yl->I[K + C]].N += N;
	}
	for (auto &P : Yl->V) P.N = P.N.GetSafeNormal();
	T.Sular_(Qt, [&](int32 Y, int32 I) {
		const FSu &Yo = T.Su[Y];
		if ((Yo.Nov > 0 && D > 4) || !Ortada(I)) return;
		Ls.Parca(Yo.Bas, Yo.Say, I, Yo.En + (Yo.Nov ? .9 : 3.5), 2, 30, [&](const FVector2D &P, double W, double Yx, double U) { Lent(Sv, P, Yx - .35, W, U, Yo.Nov, Yo.En); });
	});
	// enli çay: torpağın öz şəbəkəsi ilə, səthi relyefin axarınca enir
	for (int32 J = 0; J < QN; J++)
		for (int32 I = 0; I < QN; I++) {
			const int32 C[4] = { (J + 1) * G + I + 1, (J + 2) * G + I + 1, (J + 2) * G + I + 2, (J + 1) * G + I + 2 };
			if (!Algo::AnyOf(C, [&](int32 K) { return Nq[K].bEnli; })) continue;
			double Yo = 0;
			int32 Sy = 0;
			for (const int32 K : C)
				if (Nq[K].bEnli) Yo += Nq[K].SuY, Sy++;
			const uint32 V0 = Sv->V.Num();
			for (const int32 K : C) Lent(Sv, FVector2D(X0 + (K % G - 1) * D, Z0 + (K / G - 1) * D), Nq[K].bEnli ? Nq[K].SuY : Yo / Sy, 0, 0, 0, 4);
			Sv->Dord(V0, V0 + 1, V0 + 2, V0 + 3);
		}
	if (Yl->I.Num()) Yl->Bitir(), R.Yol = Yl;
	if (Sv->I.Num()) Sv->Bitir(), R.Su = Sv;
	return R;
}

/// Toqquşma üçün eyni şəbəkə (ətəksiz), körpülərlə
TSharedPtr<FYerVeri> TqParca(int32 I0, int32 J0, FQ Q, FVector Mk) {
	const FTorpaq &T = FTorpaq::Al();
	const double S = Tr(SON), D = S / QN, X0 = -YARIM + I0 * S, Z0 = -YARIM + J0 * S;
	auto V = MakeShared<FYerVeri>();
	V->V.SetNum((QN + 1) * (QN + 1));
	for (int32 J = 0; J <= QN; J++)
		for (int32 I = 0; I <= QN; I++) {
			const double X = X0 + I * D, Z = Z0 + J * D;
			V->V[J * (QN + 1) + I].P = Yerli(GV(X - Q.M0.X, T.Yer(X, Z, D) - Q.H0, Z - Q.M0.Y), Mk);
		}
	for (int32 J = 0; J < QN; J++)
		for (int32 I = 0; I < QN; I++) {
			const uint32 A = J * (QN + 1) + I, B = A + QN + 1;
			if ((I + J) & 1) V->Dord(A, B, B + 1, A + 1);
			else V->Dord(A + 1, A, B, B + 1);
		}
	FLent L{ *V, T };
	const FBox2D Qt(FVector2D(X0, Z0), FVector2D(X0 + S, Z0 + S));
	T.Yollar_(Qt, [&](int32 Y, int32 I) {
		const FYol &Yo = T.Yol[Y];
		if (!Yo.bKorpu || Yo.Nov > 3 || !Qt.IsInside(FVector2D((T.Nq[I].X + T.Nq[I + 1].X) * .5, (T.Nq[I].Y + T.Nq[I + 1].Y) * .5))) return;
		L.Parca(Yo.Bas, Yo.Say, I, Yo.En, 2, 30, [&](const FVector2D &P, double, double Yx, double) { V->V.AddDefaulted_GetRef().P = Yerli(GV(P.X - Q.M0.X, Yx + .05 - Q.H0, P.Y - Q.M0.Y), Mk); });
	});
	V->Bitir();
	return V;
}

/// Binanın tutduğu yerə məsafə (içəridə mənfi)
double Binadan(const FBinaX &B, double X, double Z) {
	const double C = FMath::Cos(B.Yaw), S = FMath::Sin(B.Yaw), Dx = X - B.P.X, Dz = Z - B.P.Y;
	return FMath::Max(FMath::Abs(Dx * C + Dz * S) - B.Uz * .5, FMath::Abs(-Dx * S + Dz * C) - B.En * .5);
}

ADunya::FBitkiN BitkiXana(int32 I0, int32 J0, int32 Sev, FQ Q) {
	const FTorpaq &T = FTorpaq::Al();
	ADunya::FBitkiN R;
	R.T.SetNum(ADunya::BITKI_SAY);
	const double X0 = -YARIM + I0 * HB, Z0 = -YARIM + J0 * HB;
	FRandomStream Rs(I0 * 7919 + J0 * 104729);
	auto Rr = [&](double A, double B) { return A + (B - A) * Rs.FRand(); };
	TArray<FBinaX> Bn;
	T.Binalar_(FBox2D(FVector2D(X0 - 40, Z0 - 40), FVector2D(X0 + HB + 40, Z0 + HB + 40)), [&](const FBinaX &B) { Bn.Add(B); });
	auto Bos = [&](double X, double Z, double M) {
		for (const FBinaX &B : Bn)
			if (Binadan(B, X, Z) < M) return false;
		return true;
	};
	bool bBag = false;
	for (const FSaheX &S : T.Sahe)
		if (S.Nov == ESahe::Bag && S.B.IsInside(FVector2f(float(X0 + HB / 2), float(Z0 + HB / 2))) && FTorpaq::Icinde(S.N, X0 + HB / 2, Z0 + HB / 2)) bBag = true;
	auto Qoy = [&](int32 Nov, double X, double Y, double Z, double B, double Bz) { R.T[Nov].Add(FTransform(FQuat(FVector::UpVector, Rs.FRand() * 2 * UE_DOUBLE_PI), GV(X - Q.M0.X, Y - Q.H0, Z - Q.M0.Y), FVector(B, B, B * Bz))); };
	const double A = bBag ? 6 : 5;
	const int32 N = int32(HB / A);
	for (int32 J = 0; J < N; J++)
		for (int32 I = 0; I < N; I++) {
			const double Ca = bBag ? .5 : .95, X = X0 + (I + .5) * A + Rr(-Ca, Ca) * A * .5, Z = Z0 + (J + .5) * A + Rr(-Ca, Ca) * A * .5, Sn = Rs.FRand(), Nv = Rs.FRand(), Bb = Rs.FRand(), Bz = Rr(.9, 1.15);
			const double Ms = T.Mese(X, Z);
			const EOrtuk O = T.Ortuk(X, Z);
			double P = Hamar(.10, .75, Ms + .2 * Kuy(X, Z, 20, 3)) * .92 * Hamar(-.2, .2, Ms - .05);
			double Kl = O == EOrtuk::Kol ? .16 : O == EOrtuk::Ot ? .012 + .05 * FMath::Max(Kuy(X, Z, 55, 6), 0.0) : O == EOrtuk::Mese ? .06 : O == EOrtuk::Seher ? .05 : .003;
			if (Bn.Num() || O == EOrtuk::Seher) P = FMath::Max(P, .11); // həyət ağacları
			if (O == EOrtuk::Ekin) P *= .25;
			if (bBag) P = .9;
			const bool bAg = Sn < P;
			if (!bAg && Sn > P + Kl && Sn < .996) continue;
			if (Sev && ((bAg && (I + J) & 1 && !bBag) || !bAg)) continue; // uzaqda seyrək, əvəzində iri
			FNoqte Nq;
			const double Y = T.Yer(X, Z, 1.5, &Nq);
			if (Nq.Yol < (bAg ? 2.2 : .8) || Nq.Su < 1 || !Bos(X, Z, bAg ? 2.2 : .8)) continue;
			if (bAg) {
				if (Nq.Meyl > 1.25) continue;
				double B = bBag ? .42 + .15 * Bb : .62 + .62 * Bb;
				if (Y > 1700) B *= .8;
				if (Sev) B *= 1.22;
				const int32 Nov = Y > 1500 && Nv < .12 ? ADunya::KUKNAR : bBag ? ADunya::AGAC2 : Nv < .40 ? ADunya::AGAC0 : Nv < .70 ? ADunya::AGAC1 : Nv < .96 ? ADunya::AGAC2 : ADunya::AGAC3;
				Qoy(Nov, X, Y - .12, Z, B, Bz);
			} else if (Sn < P + Kl) {
				const int32 K = Rs.RandRange(0, 4);
				Qoy(ADunya::KOL0 + K, X, Y - .06, Z, (.7 + .65 * Bb) * (K > 2 ? 1.5 : 1.05), 1);
			} else {
				const double Cl = O == EOrtuk::Cilpaq ? .9 : Nq.Meyl > .6 ? .6 : .12;
				if (Nv < Cl) Qoy(ADunya::DAS0 + Rs.RandRange(0, 4), X, Y - .25, Z, .6 + 1.9 * Bb * Bb * (Nq.Meyl > .6 ? 1.6 : 1), 1);
			}
		}
	return R;
}

ADunya::FBitkiN OtXana(int32 I0, int32 J0, FQ Q) {
	const FTorpaq &T = FTorpaq::Al();
	ADunya::FBitkiN R;
	R.T.SetNum(3);
	const double X0 = -YARIM + I0 * HO, Z0 = -YARIM + J0 * HO;
	FRandomStream Rs(I0 * 6151 + J0 * 51131);
	TArray<FBinaX> Bn;
	T.Binalar_(FBox2D(FVector2D(X0 - 40, Z0 - 40), FVector2D(X0 + HO + 40, Z0 + HO + 40)), [&](const FBinaX &B) { Bn.Add(B); });
	constexpr int32 N = 27;
	constexpr double A = HO / N;
	double H[9][9]; // hündürlük 1.9 m-lik şəbəkədən
	FNoqte Nq[9][9];
	for (int32 J = 0; J < 9; J++)
		for (int32 I = 0; I < 9; I++) H[J][I] = T.Yer(X0 + I * HO / 8, Z0 + J * HO / 8, 1.5, &Nq[J][I]);
	for (int32 J = 0; J < N; J++)
		for (int32 I = 0; I < N; I++) {
			const double X = X0 + (I + Rs.FRand()) * A, Z = Z0 + (J + Rs.FRand()) * A, Sn = Rs.FRand(), Nv = Rs.FRand(), B = .7 + .65 * Rs.FRand(), Bz = .75 + .5 * Rs.FRand(), Yw = Rs.FRand() * 2 * UE_DOUBLE_PI;
			const double U = (X - X0) / HO * 8, W = (Z - Z0) / HO * 8;
			const int32 Ui = FMath::Min(int32(U), 7), Wi = FMath::Min(int32(W), 7);
			const FNoqte &K = Nq[FMath::RoundToInt32(W)][FMath::RoundToInt32(U)];
			if (K.Yol < .3 || K.Su < .6 || K.Meyl > 1.1) continue;
			const EOrtuk O = T.Ortuk(X, Z);
			double P = O == EOrtuk::Ot ? .80 : O == EOrtuk::Kol ? .70 : O == EOrtuk::Mese ? .34 : O == EOrtuk::Ekin ? .62 : O == EOrtuk::Cilpaq ? .14 : O == EOrtuk::Bataqliq ? .95 : .34;
			P *= FMath::Clamp(.72 + .9 * Kuy(X, Z, 9, 4), .1, 1.0);
			if (K.YolNov == 3 && K.Yol < 1.2) P *= .4;
			if (Sn > P) continue;
			bool b = true;
			for (const FBinaX &X1 : Bn) b &= Binadan(X1, X, Z) > .25;
			if (!b) continue;
			const double Y = FMath::BiLerp(H[Wi][Ui], H[Wi][Ui + 1], H[Wi + 1][Ui], H[Wi + 1][Ui + 1], U - Ui, W - Wi);
			R.T[Kuy(X, Z, 15, 7) > .1 ? 1 : Nv < .5 ? 0 : 2].Add(FTransform(FQuat(FVector::UpVector, Yw), GV(X - Q.M0.X, Y - .02 - Q.H0, Z - Q.M0.Y), FVector(B, B, B * Bz)));
		}
	return R;
}

/// Bina modelləri: TaktikiAlet/XeriteQarabag.cpp qurur. Uz, En: modelin ölçüsü (m), mərkəzi sıfırdadır. Nov: FBinaX::Nov
struct FEvM { const TCHAR *Ad; double Uz, En; uint8 Nov; };
const FEvM EVLER[ADunya::EV_SAY] = {
	{ TEXT("q_ev0"), 11, 8, 0 }, { TEXT("q_ev1"), 10, 8, 0 }, { TEXT("q_ev2"), 12, 9, 0 }, { TEXT("q_ev3"), 12, 9, 0 }, { TEXT("q_ev4"), 11, 7.5, 0 }, { TEXT("q_ev5"), 16, 10, 0 },
	{ TEXT("q_xaraba0"), 11, 8, 1 }, { TEXT("q_xaraba1"), 9, 7, 1 }, { TEXT("q_xaraba2"), 14, 9, 1 },
	{ TEXT("q_anbar"), 24, 11, 2 }, { TEXT("q_dam"), 8, 5, 2 },
	{ TEXT("q_kat5"), 42, 12, 3 }, { TEXT("q_kat2"), 30, 13, 3 }, { TEXT("q_kat3"), 20, 13, 3 } };

ADunya::FBitkiN EvXana(int32 I0, int32 J0, FQ Q) {
	const FTorpaq &T = FTorpaq::Al();
	ADunya::FBitkiN R;
	R.T.SetNum(ADunya::EV_SAY);
	const double X0 = -YARIM + I0 * HE, Z0 = -YARIM + J0 * HE;
	const FBox2D Qt(FVector2D(X0, Z0), FVector2D(X0 + HE - .01, Z0 + HE - .01));
	FRandomStream Rs(I0 * 31337 + J0 * 7727);
	auto Qoy = [&](const FBinaX &B, int32 Nov) {
		int32 En = -1;
		double M = 1e9;
		for (int32 K = 0; K < ADunya::EV_SAY; K++) {
			if (EVLER[K].Nov != Nov) continue;
			const double D = FMath::Abs(FMath::Loge(B.Uz / EVLER[K].Uz)) + FMath::Abs(FMath::Loge(B.En / EVLER[K].En)) + Rs.FRand() * .5;
			if (D < M) M = D, En = K;
		}
		if (En < 0) return;
		const double Sx = FMath::Clamp(B.Uz / EVLER[En].Uz, .6, 1.9), Sy = FMath::Clamp(B.En / EVLER[En].En, .6, 1.9), Sz = FMath::Clamp(FMath::Sqrt(Sx * Sy), .9, 1.15);
		double Yu = -1e9, Ya = 1e9;
		const double C = FMath::Cos(B.Yaw), S = FMath::Sin(B.Yaw);
		for (int32 K = 0; K < 4; K++) {
			const double U = (K & 1 ? .5 : -.5) * B.Uz, W = (K & 2 ? .5 : -.5) * B.En, Y = T.Yer(B.P.X + U * C - W * S, B.P.Y + U * S + W * C, 1.5);
			Yu = FMath::Max(Yu, Y), Ya = FMath::Min(Ya, Y);
		}
		FNoqte Sn;
		T.Yer(B.P.X, B.P.Y, 1.5, &Sn);
		if (Sn.Su < 1 || Sn.bEnli) return; // çayın yatağında bina olmaz
		const double Y = FMath::Min(Yu + .04, Ya + 1.6); // döşəmə ən hündür küncdən yuxarı: torpaq içəri çıxmır
		R.T[En].Add(FTransform(FRotator(0, FMath::RadiansToDegrees(B.Yaw) + (Rs.FRand() < .5 ? 180 : 0), 0), GV(B.P.X - Q.M0.X, Y - Q.H0, B.P.Y - Q.M0.Y), FVector(Sx, Sy, Sz)));
	};
	T.Binalar_(Qt, [&](const FBinaX &B) {
		int32 Nov = B.Nov;
		if (Nov == 4) Nov = 0;
		const double S = B.Uz * B.En;
		if (Nov == 0 && (B.Kat > 2 || S > 330)) Nov = B.En > 18 || (B.Kat < 2 && S > 500) ? 2 : 3;
		if (Nov == 0 && S < 34) Nov = 2;
		Qoy(B, Nov);
	});
	// xəritədə binası olmayan kəndlər: yol kənarında dağılmış evlər
	for (const FYerAdi &A : T.Ad) {
		if (A.Nov > EYer::Oba || !Qt.ExpandBy(520).IsInside(A.P)) continue;
		int32 Sy = 0;
		T.Binalar_(FBox2D(A.P - FVector2D(450, 450), A.P + FVector2D(450, 450)), [&](const FBinaX &) { Sy++; });
		if (Sy > 14) continue;
		const double Rd = A.Nov == EYer::Oba ? 200 : A.Nov == EYer::Kend ? 340 : 700;
		TArray<FVector2D> Qn;
		T.Yollar_(Qt, [&](int32 Y, int32 I) {
			const FYol &Yo = T.Yol[Y];
			if (Yo.Nov < 1 || Yo.Nov > 3) return;
			const FVector3f &P0 = T.Nq[I], &P1 = T.Nq[I + 1];
			const FVector2D P((P0.X + P1.X) * .5, (P0.Y + P1.Y) * .5), D = FVector2D(P1.X - P0.X, P1.Y - P0.Y).GetSafeNormal();
			if (!Qt.IsInside(P) || FVector2D::Distance(P, A.P) > Rd) return;
			FRandomStream R1(I);
			for (int32 K = -1; K <= 1; K += 2) {
				if (R1.FRand() > .55) continue;
				const FVector2D V = P + FVector2D(-D.Y, D.X) * K * (Yo.En + R1.FRandRange(8, 15));
				if (T.Ortuk(V.X, V.Y) == EOrtuk::Ekin || T.Ortuk(V.X, V.Y) == EOrtuk::Su) continue;
				bool b = true;
				for (const FVector2D &O : Qn) b &= FVector2D::DistSquared(O, V) > 300;
				FNoqte N;
				T.Yer(V.X, V.Y, 1.5, &N);
				if (!b || N.Yol < 5 || N.Su < 8 || N.Meyl > .45) continue;
				Qn.Add(V);
				FBinaX B;
				B.P = FVector2f(V), B.Uz = R1.FRandRange(9, 14), B.En = R1.FRandRange(7, 9), B.Yaw = float(FMath::Atan2(D.Y, D.X));
				Qoy(B, R1.FRand() < .78 ? 1 : 0);
			}
		});
	}
	return R;
}
FIntPoint BinaAcar(const FTransform &T) { return FIntPoint(FMath::RoundToInt32(T.GetLocation().X / 50), FMath::RoundToInt32(T.GetLocation().Y / 50)); }
template <class F> auto Isle(F &&G) { return Async(EAsyncExecution::ThreadPool, MoveTemp(G)); }
} // namespace

ADunya::ADunya() {
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Kok"));
	RootComponent->SetMobility(EComponentMobility::Static);
}
ADunya *ADunya::Al(const UObject *W) {
	static TWeakObjectPtr<ADunya> D;
	const UWorld *U = W ? W->GetWorld() : nullptr;
	return D.IsValid() && D->GetWorld() == U ? D.Get() : U && U->GetMapName().EndsWith(TEXT("Qarabag")) ? [&] { for (TActorIterator<ADunya> I(U); I; ++I) D = *I; return D.Get(); }() : nullptr;
}
FVector ADunya::Dn(const FVector2D &Q, double Ust) const { return GV(Q.X - M0.X, FTorpaq::Al().Yer(Q.X, Q.Y, 1.5) - H0 + Ust, Q.Y - M0.Y); }
bool ADunya::YereSua(const FVector &A, const FVector &Yn, double M, FVector &C) const {
	FVector X;
	if (!FTorpaq::Al().Sua(FVector(A.X / METR + M0.X, A.Y / METR + M0.Y, A.Z / METR + H0), Yn, M, X)) return false;
	C = FVector(X.X - M0.X, X.Y - M0.Y, X.Z - H0) * METR;
	return true;
}
double ADunya::Hund(double X, double Z) const { return FTorpaq::Al().Yer(X + M0.X, Z + M0.Y, 1.5) - H0; }
static double DasOlcu(UInstancedStaticMeshComponent *C, int32 I) {
	FTransform T;
	return C->GetInstanceTransform(I, T, false) ? T.GetScale3D().Z : 1;
}
void ADunya::Evler_(const FBox2D &B, TFunctionRef<void(const FBinaX &)> F) {
	static FCriticalSection Kl;
	static TMap<FIntPoint, TArray<FBinaX>> Yad;
	for (int32 J = FMath::FloorToInt32((B.Min.Y + YARIM) / HE); J <= FMath::FloorToInt32((B.Max.Y + YARIM) / HE); J++)
		for (int32 I = FMath::FloorToInt32((B.Min.X + YARIM) / HE); I <= FMath::FloorToInt32((B.Max.X + YARIM) / HE); I++) {
			TArray<FBinaX> L;
			bool b;
			{
				FScopeLock Q(&Kl);
				const TArray<FBinaX> *X = Yad.Find(FIntPoint(I, J));
				if ((b = X != nullptr)) L = *X;
			}
			if (!b) {
				const FBitkiN N = EvXana(I, J, FQ{ FVector2D::ZeroVector, 0 });
				for (int32 K = 0; K < EV_SAY; K++)
					for (const FTransform &T : N.T[K]) {
						FBinaX X;
						X.Nov = EVLER[K].Nov, X.Kat = 1;
						X.P = FVector2f(float(T.GetLocation().X / METR), float(T.GetLocation().Y / METR));
						X.Uz = float(EVLER[K].Uz * T.GetScale3D().X), X.En = float(EVLER[K].En * T.GetScale3D().Y);
						X.Yaw = float(FMath::DegreesToRadians(T.Rotator().Yaw));
						X.Dolu = 0;
						L.Add(X);
					}
				FScopeLock Q(&Kl);
				Yad.Add(FIntPoint(I, J), L);
			}
			for (const FBinaX &X : L)
				if (B.ExpandBy(FMath::Max(X.Uz, X.En) * .5).IsInside(FVector2D(X.P))) F(X);
		}
}
bool ADunya::AgacYix(UPrimitiveComponent *Pc, int32 I, const FVector &V) {
	auto *C = Cast<UInstancedStaticMeshComponent>(Pc);
	if (!C || !C->GetStaticMesh()) return false;
	const FString A = C->GetStaticMesh()->GetName();
	if (C->GetStaticMesh() == Ortuk) return true;
	if (A.StartsWith(TEXT("dasb"))) return C->Bounds.BoxExtent.Z > 0 && C->GetStaticMesh()->GetBounds().BoxExtent.Z * DasOlcu(C, I) < 45; // alçaq daşın üstündən keçir
	if (!A.StartsWith(TEXT("palid")) && !A.StartsWith(TEXT("kuknar")) && !A.StartsWith(TEXT("kolb"))) return false;
	FTransform T;
	if (!C->GetInstanceTransform(I, T, true)) return true;
	FTransform Y = T;
	Y.SetScale3D(FVector(YOXOL));
	C->UpdateInstanceTransform(I, Y, true, true, true);
	Yixilmis.Add(FVector2D(T.GetLocation()));
	// yarpaq örtüyünün həmin ağacı
		for (auto &H : Bitki)
			for (UInstancedStaticMeshComponent *G : H.Value->L)
				if (G && G->GetStaticMesh() == Ortuk)
					for (const int32 K : G->GetInstancesOverlappingSphere(T.GetLocation() + FVector(0, 0, 300), 60, true)) {
						FTransform Tk;
						if (G->GetInstanceTransform(K, Tk, true) && FVector2D::Distance(FVector2D(Tk.GetLocation()), FVector2D(T.GetLocation())) < 20) Tk.SetScale3D(FVector(YOXOL)), G->UpdateInstanceTransform(K, Tk, true, true, true);
					}
	auto *M = NewObject<UStaticMeshComponent>(this);
	M->SetStaticMesh(C->GetStaticMesh());
	M->SetMobility(EComponentMobility::Movable);
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	M->SetCanEverAffectNavigation(false);
	if (YarpaqMt)
		if (const int32 S = M->GetMaterialIndex(TEXT("yarpaq_y")); S >= 0) M->SetMaterial(S, YarpaqMt);
	M->RegisterComponent();
	M->SetWorldTransform(T);
	const FVector Yn = (V.IsNearlyZero() ? GetActorForwardVector() : V).GetSafeNormal2D();
	Yixilan.Add({ M, T, FVector::CrossProduct(FVector::UpVector, Yn).GetSafeNormal(), 0 });
	Ses::Cal(this, TEXT("agac"), T.GetLocation(), 10, 14, .55);
	return true;
}
bool ADunya::Suda(const FVector &P) const {
	FNoqte N;
	FTorpaq::Al().Yer(P.X / METR + M0.X, P.Y / METR + M0.Y, 1.5, &N);
	return N.Su < 0 && P.Z / METR + H0 < N.SuY - .15;
}

void ADunya::Qur(const FVector2D &M, bool bPl) {
	const FTorpaq &T = FTorpaq::Al();
	M0 = M;
	H0 = T.Yer(M.X, M.Y, 1.5);
	bPlan = bPl;
	bQuruldu = true;
	BasT = FPlatformTime::Seconds();
	auto Mt = [](const TCHAR *A) { return LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Material/%s.%s"), A, A)); };
	YerMt = Mt(TEXT("qarabag_yer")), YolMt = Mt(TEXT("qarabag_yol")), SuMt = Mt(TEXT("su"));
	TorpaqFm = YerMt ? YerMt->GetPhysicalMaterial() : nullptr;
	auto Ms = [](const FString &A) {
		auto *X = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/%s.%s"), *A, *FPaths::GetBaseFilename(A)));
		if (!X) UE_LOG(LogTaktiki, Error, TEXT("Qarabağ: model yoxdur: %s"), *A);
		return X;
	};
	if (!bPlan) {
		static const TCHAR *Ad[BITKI_SAY] = { TEXT("palid0"), TEXT("palid1"), TEXT("palid2"), TEXT("palid3"), TEXT("kuknar0"), TEXT("kolb0"), TEXT("kolb1"), TEXT("kolb2"), TEXT("kolb3"), TEXT("kolb4"), TEXT("dasb0"), TEXT("dasb1"), TEXT("dasb2"), TEXT("dasb3"), TEXT("dasb4") };
		YarpaqMt = Mt(TEXT("yarpaq_q"));
		for (const TCHAR *A : Ad) BitkiM.Add(Ms(FString(TEXT("Model/")) + A));
		for (int32 I = 0; I < 3; I++) OtM.Add(Ms(FString::Printf(TEXT("Model/cemen%d"), I)));
		for (const FEvM &E : EVLER) {
			EvM.Add(Ms(FString(TEXT("Xerite/Mesh/")) + E.Ad));
			for (const TCHAR *Z : { TEXT("_a"), TEXT("_b"), TEXT("_c") }) EvZ.Add(E.Nov == 1 && Z[1] != 'c' ? nullptr : Ms(FString(TEXT("Xerite/Mesh/")) + E.Ad + Z)); // xarabanın yalnız uçmuş halı var
		}
		Ortuk = Ms(TEXT("Xerite/Mesh/ortuk_bag"));
	}
	if (auto *Nv = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()); Nv && !bPlan) Nv->AddNavigationBuildLock(uint8(ENavigationBuildLock::Custom));
	// göllər
	for (const FGol &G : T.Gol) {
		if (G.bCay || G.B.ComputeSquaredDistanceToPoint(FVector2f(M)) > FMath::Square(bPlan ? 1e6 : 14000.0) || G.N.Num() < 3) continue;
		auto V = MakeShared<FYerVeri>();
		TArray<FVector2f> N = G.N;
		const FVector Mk = GV(G.B.GetCenter().X - M0.X, G.Y - .12 - H0, G.B.GetCenter().Y - M0.Y);
		TArray<UE::Geometry::FIndex3i> U;
		PolygonTriangulation::TriangulateSimplePolygon<float>(N, U);
		for (const FVector2f &P : N) {
			FYerVeri::FTepe &Tp = V->V.AddDefaulted_GetRef();
			Tp.P = Yerli(GV(P.X - M0.X, G.Y - .12 - H0, P.Y - M0.Y), Mk);
			Tp.N = FVector3f(0, 0, 1), Tp.U0 = Tp.U1 = FVector2f::ZeroVector, Tp.C = FColor::White;
		}
		for (const auto &X : U) {
			const FVector3f Nr = FVector3f::CrossProduct(V->V[X.C].P - V->V[X.A].P, V->V[X.B].P - V->V[X.A].P);
			if (Nr.Z > 0) V->I.Append({ uint32(X.A), uint32(X.B), uint32(X.C) });
			else V->I.Append({ uint32(X.A), uint32(X.C), uint32(X.B) });
		}
		V->Bitir();
		Yarat(V, SuMt, Mk, false);
	}
	if (AMuhit *Mh = AMuhit::Al(GetWorld())) Mh->Kure->SetRelativeScale3D(FVector(700000));
	if (auto *C = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/Material/MPC_Hava.MPC_Hava"))) UKismetMaterialLibrary::SetScalarParameterValue(this, C, TEXT("Dunya"), 1);
	UE_LOG(LogTaktiki, Display, TEXT("Dünya: mərkəz %.0f, %.0f, hündürlük %.0f m"), M0.X, M0.Y, H0);
}
UYerMesh *ADunya::Yarat(const TSharedPtr<FYerVeri> &V, UMaterialInterface *M, const FVector &Mk, bool bKolge) {
	auto *C = NewObject<UYerMesh>(this);
	C->Qur(V, M);
	C->SetCastShadow(bKolge);
	C->SetupAttachment(RootComponent);
	C->SetRelativeLocation(Mk);
	C->RegisterComponent();
	return C;
}
FVector ADunya::Kam() const {
	FVector K = FVector::ZeroVector;
	FRotator R;
	if (const APlayerController *Pc = GetWorld()->GetFirstPlayerController()) Pc->GetPlayerViewPoint(K, R);
	return K;
}
double ADunya::Pay() const {
	if (bHazir) return 1;
	if (!bQuruldu) return 0;
	int32 H = 0;
	for (const auto &X : Tq) H += X.Value->C && X.Value->C->bHazir;
	return .75 * H / FMath::Max(Tq.Num(), 1) + (NavT >= 0 ? .2 : 0);
}

bool ADunya::Sakit() const {
	for (const auto &X : Yerler)
		if (X.Value->bLazim != X.Value->bGorunur) return false;
	for (const auto *M : { &Bitki, &Ot, &Evler })
		for (const auto &X : *M)
			if (!X.Value->bHazir) return false;
	return bHazir;
}

void ADunya::YerYenile(const FVector2D &K, double Kh) {
	const FTorpaq &T = FTorpaq::Al();
	for (auto &X : Yerler) X.Value->bLazim = false;
	TArray<TPair<double, uint64>> Yeni;
	const double Kk = bPlan ? 2.4 : 1.5;
	TFunction<void(int32, int32, int32)> Gez = [&](int32 L, int32 I, int32 J) {
		const double S = Tr(L), X0 = -YARIM + I * S, Z0 = -YARIM + J * S;
		const FBox2D B(FVector2D(X0, Z0), FVector2D(X0 + S, Z0 + S));
		const double Dy = Kh - FMath::Clamp(Kh, -50.0, bPlan || L < 6 ? 3600.0 : T.Xam(X0 + S / 2, Z0 + S / 2) + S * .3), D = FMath::Sqrt(B.ComputeSquaredDistanceToPoint(K) + Dy * Dy);
		if (L < (bPlan ? 10 : SON) && D < S * Kk) {
			for (int32 C = 0; C < 4; C++) Gez(L + 1, I * 2 + (C & 1), J * 2 + (C >> 1));
			return;
		}
		const uint64 A = Acar(L, I, J);
		if (auto *V = Yerler.Find(A)) (*V)->bLazim = true;
		else Yeni.Emplace(D / S, A);
	};
	Gez(0, 0, 0);
	int32 Gozleyen = 0;
	for (auto &X : Yerler) Gozleyen += !X.Value->bHazir;
	Yeni.Sort([](const auto &A, const auto &B) { return A.Key < B.Key; });
	for (const auto &Y : Yeni) {
		if (Gozleyen++ > (bHazir ? 40 : 200)) break;
		const uint64 A = Y.Value;
		auto D = MakeUnique<FDuyun>();
		D->bLazim = true;
		D->F = Isle([A, Q = FQ{ M0, H0 }, bP = bPlan] { return Parca(int32(A >> 48), int32(A >> 24 & 0xffffff), int32(A & 0xffffff), Q, bP); });
		Yerler.Add(A, MoveTemp(D));
	}
	int32 Is = 0;
	for (auto &X : Yerler) {
		FDuyun &D = *X.Value;
		if (!D.bHazir && D.F.IsReady()) D.N = D.F.Consume(), D.bHazir = true;
	}
	// köhnə parça yalnız yerini tutan yenilər hazır olanda gedir
	auto Ortur = [](uint64 A, uint64 B) {
		const int32 La = int32(A >> 48), Lb = int32(B >> 48), Ia = A >> 24 & 0xffffff, Ja = A & 0xffffff, Ib = B >> 24 & 0xffffff, Jb = B & 0xffffff;
		return La <= Lb ? (Ib >> (Lb - La)) == Ia && (Jb >> (Lb - La)) == Ja : (Ia >> (La - Lb)) == Ib && (Ja >> (La - Lb)) == Jb;
	};
	TArray<uint64> Kohne, Lz, Qalan;
	for (auto &X : Yerler) (X.Value->bLazim ? Lz : Kohne).Add(X.Key);
	if (Yeni.Num() && Gozleyen > (bHazir ? 40 : 200)) // növbəyə düşməyənlər də "hazır deyil" sayılır
		for (const auto &Y : Yeni)
			if (!Yerler.Contains(Y.Value)) Lz.Add(Y.Value);
	TSet<uint64> Basl; // bu kadrda açılan iri parçalar: altındakı xırdaların hamısı birdən silinir, arada deşik qalmır
	for (const uint64 A : Kohne) {
		FDuyun &D = *Yerler[A];
		if (!D.bHazir) continue; // iş axını bitənə qədər toxunulmur
		bool b = true;
		if (D.bGorunur) {
			uint64 Iri = 0;
			for (const uint64 B : Lz)
				if (Ortur(A, B)) {
					if ((B >> 48) < (A >> 48)) Iri = B;
					const auto *V = Yerler.Find(B);
					if (!V || !(*V)->bHazir) {
						b = false;
						break;
					}
				}
			if (b && !(Iri && Basl.Contains(Iri)) && Is > (bHazir ? 5 : 400)) b = false;
			if (b && Iri) Basl.Add(Iri);
		}
		if (!b) {
			Qalan.Add(A);
			continue;
		}
		Is += D.bGorunur;
		for (UYerMesh *C : { D.C, D.Yol, D.Su })
			if (C) C->DestroyComponent();
		Yerler.Remove(A);
	}
	for (const uint64 A : Lz) {
		auto *V = Yerler.Find(A);
		if (!V || !(*V)->bHazir || (*V)->bGorunur) continue;
		bool b = true;
		for (const uint64 B : Qalan)
			if (Ortur(A, B)) {
				b = false;
				break;
			}
		if (!b) continue;
		FDuyun &D = **V;
		const int32 L = int32(A >> 48);
		D.C = Yarat(D.N.Yer, YerMt, D.N.Mk, L >= 4 && !bPlan);
		if (D.N.Yol) D.Yol = Yarat(D.N.Yol, YolMt, D.N.Mk, false);
		if (D.N.Su) D.Su = Yarat(D.N.Su, SuMt, D.N.Mk, false);
		D.bGorunur = true;
		D.N = FNetice();
	}
}

int32 ADunya::BinaSay(int32 Hal) const {
	int32 N = 0;
	for (const auto &X : BinaYad) N += X.Value.Hal == Hal;
	return N;
}
int32 ADunya::BinaZerbe(const FVector &P, double Tnt, ACanli *Sahib) {
	if (!bHazir || bPlan || Tnt < .8) return 0;
	const FVector2D Q = Qb(P * METR);
	const double Uz = 1.1 * FMath::Pow(Tnt, 1.0 / 3.0), Tsr = Uz * 6;
	int32 Nt = 0;
	for (auto &X : Evler) {
		const FVector2D A = FVector2D(X.Key.X, X.Key.Y) * HE - YARIM;
		if (!X.Value->bHazir || FBox2D(A, A + FVector2D(HE, HE)).ExpandBy(Tsr + 45).IsInside(Q) == false) continue;
		const TArray<UInstancedStaticMeshComponent *> L = X.Value->L; // nüsxə: siyahıya zədəli evlər əlavə olunur
		for (UInstancedStaticMeshComponent *C : L) {
			if (!C) continue;
			int32 No = EvM.IndexOfByKey(C->GetStaticMesh()), Hal = 0;
			if (No < 0) {
				const int32 Z = EvZ.IndexOfByKey(C->GetStaticMesh());
				if (Z < 0 || Z % 3 == 2) continue; // uçmuş bina bir də uçmur
				No = Z / 3, Hal = 1;
			}
			const FBox Bx = EvM[No]->GetBoundingBox();
			const double Hm = Bx.Max.Z / METR, Yu = EVLER[No].Uz, Yd = EVLER[No].En;
			for (int32 I = 0; I < C->GetInstanceCount(); I++) {
				FTransform T;
				if (!C->GetInstanceTransform(I, T, true) || T.GetScale3D().X < .01) continue;
				const FVector Lk = T.InverseTransformPosition(P * METR) / METR, Oc = T.GetScale3D();
				const double R = (FVector(FMath::Max(FMath::Abs(Lk.X) - Yu * .5 - .2, 0.0), FMath::Max(FMath::Abs(Lk.Y) - Yd * .5 - .2, 0.0), FMath::Max(Lk.Z - Hm, 0.0)) * Oc).Size();
				if (R > Tsr) continue;
				const bool bIc = R < .05 && FMath::Abs(Lk.X) < Yu * .5 - .4 && FMath::Abs(Lk.Y) < Yd * .5 - .4 && Lk.Z < Hm - .4;
				const double Gc = FMath::Pow(Tnt, .85) * (bIc ? 1.5 : 1) / (1 + FMath::Square(FMath::Max(R - .6, 0.0) / Uz));
				// davamlılıq: həcm və material. Birmərtəbəli kənd evi 152 mm-lik üç mərmiyə dözür
				const double Can = 11.0 * FMath::Pow(Yu * Yd * Hm * Oc.X * Oc.Y * Oc.Z / 396.0, .8) * (EVLER[No].Nov == 3 ? 1.25 : No == 10 ? .35 : EVLER[No].Nov == 1 ? .8 : 1.0);
				if (Gc / Can < .012) continue;
				FBinaHal &Y = BinaYad.FindOrAdd(BinaAcar(T));
				Y.Zd += float(Gc / Can);
				const int32 Yh = Y.Zd >= 1 ? 2 : Y.Zd >= .36 && EVLER[No].Nov != 1 ? 1 : Hal;
				if (Yh <= Hal) continue;
				if (Yh == 1) Y.Ter = Lk.X < 0;
				Y.Hal = uint8(Yh);
				UStaticMesh *Ys = EvZ[No * 3 + (Yh == 2 ? 2 : Y.Ter)];
				if (!Ys) continue;
				FTransform G = T;
				G.SetScale3D(FVector(YOXOL));
				C->UpdateInstanceTransform(I, G, true, true, true);
				Elave(*X.Value, No, Ys, { T }, C->GetCollisionEnabled() != ECollisionEnabled::NoCollision, true, 0);
				Nt = FMath::Max(Nt, Yh);
				const double Yk = Hm * Oc.Z;
				UE_LOG(LogTaktiki, Display, TEXT("Bina %s: %s (zərər %.2f, %.1f m-dən %.1f kq)"), EVLER[No].Ad, Yh == 2 ? TEXT("uçdu") : TEXT("zədələndi"), Y.Zd, R, Tnt);
				if (Yh == 2) Cokdur(C->GetStaticMesh(), T, Sahib);
				else if (AEffekt *F = AEffekt::Al(this)) F->Ucqun(T.TransformPosition(FVector((Y.Ter ? -.3 : .3) * Yu, 0, 0) * METR) / METR, Yu * Oc.X * .35, Yk * .6);
				Ses::Cal(this, TEXT("tx_ucqun"), T.GetLocation() + FVector(0, 0, 200), Yh == 2 ? 26 : 19, 60, Yh == 2 ? .8 : 1.1);
				// içəridəkilər
				for (ACanli *K : TArray<ACanli *>(ACanli::Hami(GetWorld()))) {
					const FVector Ck = T.InverseTransformPosition(K->Merkez()) / METR;
					if (FMath::Abs(Ck.X) > Yu * .5 + .5 || FMath::Abs(Ck.Y) > Yd * .5 + .5 || Ck.Z < -.5 || Ck.Z > Hm + 1.5 || !K->Sagdir()) continue;
					if (Yh == 1 && (Ck.X > 0) != (Y.Ter == 0)) continue;
					K->Dalga(Yh == 2 ? 420 : Ixtiyari(60, 190), K->Merkez() / METR + FVector(0, 0, 2), Sahib);
					if (!K->Sagdir()) K->Beden.Sebeb = TEXT("bina uçqunu");
				}
			}
		}
	}
	return Nt;
}
void ADunya::Cokdur(UStaticMesh *M, const FTransform &T, ACanli *) {
	auto *C = NewObject<UStaticMeshComponent>(this);
	C->SetStaticMesh(M);
	C->SetMobility(EComponentMobility::Movable);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCanEverAffectNavigation(false);
	C->RegisterComponent();
	C->SetWorldTransform(T);
	const double H = M->GetBoundingBox().Max.Z * T.GetScale3D().Z;
	Coken.Add({ C, T, FVector(Ixtiyari(-1, 1), Ixtiyari(-1, 1), 0).GetSafeNormal(), 0, H });
	if (AEffekt *F = AEffekt::Al(this)) {
		const FBox B = M->GetBoundingBox();
		const int32 N = FMath::Clamp(FMath::RoundToInt32(B.GetSize().X * T.GetScale3D().X / 1200), 1, 4);
		for (int32 I = 0; I < N; I++) F->Ucqun(T.TransformPosition(FVector((double(I) + .5) / N * B.GetSize().X + B.Min.X, 0, 0)) / METR, FMath::Max(B.GetSize().X * T.GetScale3D().X / N, B.GetSize().Y) / METR * .7, H / METR);
	}
}

void ADunya::Elave(FHucre &H, int32, UStaticMesh *M, const TArray<FTransform> &T, bool bTq, bool bKolge, double Uzaq) {
	if (!M || !T.Num()) return;
	auto *C = NewObject<UInstancedStaticMeshComponent>(this);
	C->SetStaticMesh(M);
	C->SetMobility(EComponentMobility::Static);
	C->SetupAttachment(RootComponent);
	C->SetCollisionProfileName(bTq ? TEXT("BlockAll") : TEXT("NoCollision"));
	C->SetCastShadow(bKolge);
	static const bool bAgsiz = FParse::Param(FCommandLine::Get(), TEXT("NavAgacsiz"));
	C->SetCanEverAffectNavigation(bTq && !(bAgsiz && !M->GetName().StartsWith(TEXT("q_"))));
	if (M == Ortuk) { // yarpaq örtüyü: düşmənin görüşünü bağlayır, gülləyə və insana mane olmur. Qeydiyyatdan sonra verilən ayar nüsxələrə çatmır
		C->SetVisibility(false);
		C->SetCanEverAffectNavigation(false);
		C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		C->SetCollisionResponseToAllChannels(ECR_Ignore);
		C->SetCollisionResponseToChannel(KANAL_BAXIS, ECR_Block);
	}
	C->WorldPositionOffsetDisableDistance = Uzaq > 0 ? 2500 : 6000;
	C->ShadowCacheInvalidationBehavior = EShadowCacheInvalidationBehavior::Rigid;
	if (Uzaq > 0) C->SetCullDistances(int32(Uzaq * METR * .8), int32(Uzaq * METR));
	if (YarpaqMt)
		if (const int32 I = C->GetMaterialIndex(TEXT("yarpaq_y")); I >= 0) C->SetMaterial(I, YarpaqMt);
	if (Yixilmis.Num() + Aciq.Num() && !M->GetName().StartsWith(TEXT("q_"))) {
		TArray<FTransform> Tq2(T);
		Tq2.RemoveAll([this](const FTransform &X) {
			for (const FVector2D &Y : Yixilmis)
				if (FVector2D::DistSquared(Y, FVector2D(X.GetLocation())) < 400) return true;
			for (const FVector &Y : Aciq)
				if (FVector2D::Distance(FVector2D(Y), FVector2D(X.GetLocation())) < Y.Z) return true;
			return false;
		});
		C->AddInstances(Tq2, false, true);
	} else {
		C->AddInstances(T, false, true);
	}
	C->RegisterComponent();
	H.L.Add(C);
}
void ADunya::Sil(FHucre &H) {
	for (UInstancedStaticMeshComponent *C : H.L)
		if (C) C->DestroyComponent();
	H.L.Reset();
}

namespace {
/// Kamera ətrafındakı xanaları yaradan və silən ümumi dövr
template <class TM, class TIs, class TQoy, class TSil> void Xanalar(TM &H, const FVector2D &K, double Olcu, double R, int32 Gozleme, int32 Kadr, TFunctionRef<int32(double)> Sev, TIs Is_, TQoy Qoy, TSil Sil) {
	for (auto &X : H) X.Value->bLazim = false;
	const int32 Cx = FMath::FloorToInt32((K.X + YARIM) / Olcu), Cz = FMath::FloorToInt32((K.Y + YARIM) / Olcu), N = FMath::CeilToInt32(R / Olcu), Son = int32(KOK / Olcu);
	int32 Gz = 0;
	for (auto &X : H) Gz += !X.Value->bHazir;
	TArray<TPair<double, FIntVector>> Y;
	for (int32 J = -N; J <= N; J++)
		for (int32 I = -N; I <= N; I++) {
			const int32 A = Cx + I, B = Cz + J;
			if (A < 0 || B < 0 || A >= Son || B >= Son) continue;
			const double D = FMath::Sqrt(FBox2D(FVector2D(A, B) * Olcu - YARIM, FVector2D(A + 1, B + 1) * Olcu - YARIM).ComputeSquaredDistanceToPoint(K));
			if (D > R) continue;
			const FIntVector Kl(A, B, Sev(D));
			if (auto *V = H.Find(Kl)) (*V)->bLazim = true;
			else Y.Emplace(D, Kl);
		}
	Y.Sort([](const auto &A, const auto &B) { return A.Key < B.Key; });
	for (const auto &X : Y) {
		if (Gz++ >= Gozleme) break;
		Is_(X.Value);
	}
	TSet<FIntPoint> Hz; // hazır yeni xanalar
	int32 Sy = 0;
	for (auto &X : H) {
		auto &V = *X.Value;
		if (!V.bHazir && V.F.IsReady() && Sy < Kadr) {
			auto N1 = V.F.Consume();
			V.bHazir = true;
			if (V.bLazim) Qoy(X.Key, V, N1), Sy++;
		}
		if (V.bHazir && V.bLazim) Hz.Add(FIntPoint(X.Key.X, X.Key.Y));
	}
	for (auto I = H.CreateIterator(); I; ++I) {
		auto &V = *I.Value();
		if (V.bLazim || !V.bHazir) continue;
		const FIntPoint P(I.Key().X, I.Key().Y);
		const double D = FMath::Sqrt(FBox2D(FVector2D(P.X, P.Y) * Olcu - YARIM, FVector2D(P.X + 1, P.Y + 1) * Olcu - YARIM).ComputeSquaredDistanceToPoint(K));
		if (D < R && !Hz.Contains(P)) continue; // əvəzi hazır deyil
		Sil(V);
		I.RemoveCurrent();
	}
}
} // namespace

void ADunya::BitkiYenile(const FVector2D &K) {
	const FQ Q{ M0, H0 };
	Xanalar(Bitki, K, HB, 560, bHazir ? 16 : 200, bHazir ? 1 : 30, [&](double D) { return D > 250 ? 1 : 0; },
			[&](const FIntVector &A) { auto H = MakeUnique<FHucre>(); H->bLazim = true; H->F = Isle([A, Q] { return BitkiXana(A.X, A.Y, A.Z, Q); }); Bitki.Add(A, MoveTemp(H)); },
			[&](const FIntVector &A, FHucre &H, const FBitkiN &N) {
				const FVector2D C = (FVector2D(A.X, A.Y) + .5) * HB - YARIM - M0;
				const bool bTq = !A.Z && (FMath::Max(FMath::Abs(C.X), FMath::Abs(C.Y)) < Doyus + 50 || FVector2D::Distance(C + M0, K) < 300);
				TArray<FTransform> Ag;
				for (int32 I = 0; I < BITKI_SAY; I++) {
					Elave(H, I, BitkiM[I], N.T[I], bTq && (I < KOL0 || I >= DAS0), true, I >= KOL0 && I < DAS0 ? 190 : 0);
					if (I <= KUKNAR) { // örtük çətirin öz yerində və ölçüsündədir: oyunçu yarpaqdan nə görürsə, düşmən də onu görür. (mərkəzin hündürlüyü, radius) sm
						static const FVector2D Ct[KUKNAR + 1] = { { 770, 380 }, { 665, 310 }, { 455, 210 }, { 430, 165 }, { 300, 165 } };
						const double Ms = Ct[I].Y / 165; // ortuk_bag: 3 m hündürlükdə 1.65 m radiuslu kürə
						for (const FTransform &X : N.T[I]) Ag.Add(FTransform(FQuat::Identity, FVector(0, 0, Ct[I].X - 300 * Ms), FVector(Ms)) * X);
					}
				}
				if (bTq && Ag.Num() && Ortuk) Elave(H, 0, Ortuk, Ag, true, false, 0);
			},
			[&](FHucre &H) { Sil(H); });
}
void ADunya::OtYenile(const FVector2D &K) {
	const FQ Q{ M0, H0 };
	Xanalar(Ot, K, HO, 60, bHazir ? 24 : 120, bHazir ? 4 : 40, [](double) { return 0; },
			[&](const FIntVector &A) { auto H = MakeUnique<FHucre>(); H->bLazim = true; H->F = Isle([A, Q] { return OtXana(A.X, A.Y, Q); }); Ot.Add(A, MoveTemp(H)); },
			[&](const FIntVector &, FHucre &H, const FBitkiN &N) { for (int32 I = 0; I < 3; I++) Elave(H, I, OtM[I], N.T[I], false, false, 62); },
			[&](FHucre &H) { Sil(H); });
}
void ADunya::EvYenile(const FVector2D &K) {
	const FQ Q{ M0, H0 };
	Xanalar(Evler, K, HE, 3200, bHazir ? 8 : 400, bHazir ? 1 : 60, [](double) { return 0; },
			[&](const FIntVector &A) { auto H = MakeUnique<FHucre>(); H->bLazim = true; H->F = Isle([A, Q] { return EvXana(A.X, A.Y, Q); }); Evler.Add(A, MoveTemp(H)); },
			[&](const FIntVector &A, FHucre &H, const FBitkiN &N) {
				const FVector2D C = (FVector2D(A.X, A.Y) + .5) * HE - YARIM - M0;
				const bool bTq = FMath::Max(FMath::Abs(C.X), FMath::Abs(C.Y)) < Doyus + HE * .6 || FVector2D::Distance(C + M0, K) < 500;
				for (int32 I = 0; I < EV_SAY; I++) {
					if (!BinaYad.Num()) {
						Elave(H, I, EvM[I], N.T[I], bTq, true, 0);
						continue;
					}
					TArray<FTransform> B, Z[3];
					for (const FTransform &T : N.T[I]) {
						const FBinaHal *Y = BinaYad.Find(BinaAcar(T));
						(Y && Y->Hal ? Z[Y->Hal == 2 ? 2 : Y->Ter] : B).Add(T);
					}
					Elave(H, I, EvM[I], B, bTq, true, 0);
					for (int32 K2 = 0; K2 < 3; K2++) Elave(H, I, EvZ[I * 3 + K2], Z[K2], bTq, true, 0);
				}
			},
			[&](FHucre &H) { Sil(H); });
}

void ADunya::TqYenile() {
	const double S = Tr(SON);
	TSet<FIntPoint> Lz;
	auto Et = [&](const FVector2D &P, double R) {
		const int32 A0 = FMath::FloorToInt32((P.X - R + YARIM) / S), A1 = FMath::FloorToInt32((P.X + R + YARIM) / S), B0 = FMath::FloorToInt32((P.Y - R + YARIM) / S), B1 = FMath::FloorToInt32((P.Y + R + YARIM) / S);
		for (int32 B = B0; B <= B1; B++)
			for (int32 A = A0; A <= A1; A++)
				if (A >= 0 && B >= 0 && A < (1 << SON) && B < (1 << SON)) Lz.Add(FIntPoint(A, B));
	};
	Et(M0, Doyus);
	if (bHazir)
		for (TActorIterator<APawn> I(GetWorld()); I; ++I) Et(Qb(I->GetActorLocation()), 60);
	for (const FIntPoint &A : Lz) {
		if (Tq.Contains(A)) continue;
		auto X = MakeUnique<FTq>();
		const double Xm = -YARIM + (A.X + .5) * S, Zm = -YARIM + (A.Y + .5) * S;
		X->Mk = GV(Xm - M0.X, FTorpaq::Al().Xam(Xm, Zm) - H0, Zm - M0.Y);
		X->F = Isle([A, Q = FQ{ M0, H0 }, Mk = X->Mk] { return TqParca(A.X, A.Y, Q, Mk); });
		Tq.Add(A, MoveTemp(X));
	}
	int32 Sy = 0;
	for (auto I = Tq.CreateIterator(); I; ++I) {
		FTq &X = *I.Value();
		if (!X.C && X.F.IsReady() && Sy < (bHazir ? 2 : 40)) {
			Sy++;
			auto *C = NewObject<UYerMesh>(this);
			C->Qur(X.F.Consume(), nullptr);
			C->SetupAttachment(RootComponent);
			C->SetRelativeLocation(X.Mk);
			C->SetCollisionProfileName(TEXT("BlockAll"));
			C->SetCanEverAffectNavigation(FMath::Max(FMath::Abs(X.Mk.X), FMath::Abs(X.Mk.Y)) < (Doyus + 90) * METR);
			C->RegisterComponent();
			C->Toqqusma(TorpaqFm);
			X.C = C;
		} else if (X.C && X.C->bHazir && Tq.Num() > 500 && !Lz.Contains(I.Key())) {
			X.C->DestroyComponent();
			I.RemoveCurrent();
		}
	}
}

void ADunya::Tick(float Dt) {
	Super::Tick(Dt);
	if (!bQuruldu) return;
	for (int32 I = Yixilan.Num() - 1; I >= 0; I--) { // yıxılan ağaclar
		FYixilan &Y = Yixilan[I];
		if (Y.T < 3) {
			Y.T += Dt;
			const double U = FMath::Min(Y.T / 1.5, 1.0), B = 84 * U * U + (Y.T > 1.5 ? 5 * FMath::Exp(-(Y.T - 1.5) * 4) * FMath::Sin((Y.T - 1.5) * 14) : 0);
			Y.C->SetWorldRotation(FQuat(Y.Ox, FMath::DegreesToRadians(B)) * Y.T0.GetRotation());
		} else if (Yixilan.Num() > 60) {
			Y.C->DestroyComponent();
			Yixilan.RemoveAt(I);
		}
	}
	for (int32 I = Coken.Num() - 1; I >= 0; I--) { // uçan binalar: toz buludunun içində yerə oturur
		FCoken &Y = Coken[I];
		Y.T += Dt;
		const double Sn = .9 + .035 * Y.H / METR, U = FMath::Min(Y.T / Sn, 1.0);
		if (U >= 1) {
			Y.C->DestroyComponent();
			Coken.RemoveAt(I);
			continue;
		}
		const FVector T = Y.T0.GetLocation() + FVector(FMath::Sin(Y.T * 31) * 3, FMath::Cos(Y.T * 27) * 3, -(Y.H + 30) * U * U);
		Y.C->SetWorldLocationAndRotation(T, FQuat(Y.Ox, FMath::DegreesToRadians(5.0 * U)) * Y.T0.GetRotation());
	}
	const FVector Kp = Kam();
	const FVector2D K = Qb(Kp);
	const double Kh = Kp.Z / METR + H0;
	if (AMuhit *M = AMuhit::Al(GetWorld())) M->Kure->SetWorldLocation(Kp);
	if (!bHazir || (YenT -= Dt) <= 0) {
		YenT = .08;
		const FUzunIs Uz_(TEXT("torpaq"));
		YerYenile(K, Kh);
	}
	if (!bPlan) {
		const double Ust = Kh - FTorpaq::Al().Xam(K.X, K.Y);
		const FUzunIs Uz_(TEXT("bitki və bina"));
		TqYenile();
		EvYenile(K);
		if (Ust < 900) BitkiYenile(K);
		if (Ust < 60) OtYenile(K);
	}
	if (bHazir) return;
	// hazırlıq: toqquşma, binalar, yaxın torpaq, sonra yol toru
	bool b = true;
	for (const auto &X : Yerler) b &= X.Value->bGorunur || !X.Value->bLazim;
	if (!bPlan) {
		for (const auto &X : Tq) b &= X.Value->C && X.Value->C->bHazir;
		for (const auto &X : Evler) b &= X.Value->bHazir;
		for (const auto &X : Bitki) b &= X.Value->bHazir;
	}
	if (!b) return;
	auto *Nv = bPlan ? nullptr : FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (NavT < 0) {
		NavT = 0;
		UE_LOG(LogTaktiki, Display, TEXT("Dünya: torpaq %.1f s, %d parça, %d toqquşma, %d bitki xanası"), FPlatformTime::Seconds() - BasT, Yerler.Num(), Tq.Num(), Bitki.Num());
		if (const auto *Rc = Nv ? Cast<ARecastNavMesh>(Nv->GetDefaultNavDataInstance(FNavigationSystem::DontCreate)) : nullptr) UE_LOG(LogTaktiki, Display, TEXT("Dünya: yol toru xanası %.0f sm, parça %.0f sm, radius %.0f"), Rc->GetCellSize(ENavigationDataResolution::Default), Rc->TileSizeUU, Rc->AgentRadius);
		if (auto *Rc = Nv ? Cast<ARecastNavMesh>(Nv->GetDefaultNavDataInstance(FNavigationSystem::DontCreate)) : nullptr) Rc->bDoFullyAsyncNavDataGathering = false; // yükləmədə bütün nüvələr işləsin
		if (Nv) Nv->RemoveNavigationBuildLock(uint8(ENavigationBuildLock::Custom), UNavigationSystemV1::ELockRemovalRebuildAction::RebuildIfNotInEditor);
		return;
	}
	NavT += Dt;
	if (static double Lt = 0; Nv && FPlatformTime::Seconds() - Lt > 2) {
		Lt = FPlatformTime::Seconds();
		UE_LOG(LogTaktiki, Display, TEXT("yol toru: qalan %d, işləyən %d, kadr %.0f ms"), Nv->GetNumRemainingBuildTasks(), Nv->GetNumRunningBuildTasks(), Dt * 1000);
	}
	if (Nv && (NavT < .5 || Nv->IsNavigationBuildInProgress()) && NavT < 40) return;
	bHazir = true;
	if (auto *Rc = Nv ? Cast<ARecastNavMesh>(Nv->GetDefaultNavDataInstance(FNavigationSystem::DontCreate)) : nullptr) Rc->bDoFullyAsyncNavDataGathering = true;
	UE_LOG(LogTaktiki, Display, TEXT("Dünya hazırdır: %.1f s (yol toru %.1f s)"), FPlatformTime::Seconds() - BasT, NavT);
}
void ADunya::EndPlay(const EEndPlayReason::Type R) { // iş axınları yaddaşdakı ümumi məlumatdan başqa heç nəyə toxunmur: gözləməyə ehtiyac yoxdur
	Super::EndPlay(R);
}
