#pragma once
// Xəritə qurucusunun ortaq hissəsi: relyef, divarlar, binalar, əşyalar, bitki. Hər xəritə FQur-dan törəyir.
#include "Hazirliq.h"
#include "MeshQur.h"

#include "ActorFactories/ActorFactory.h"
#include "AssetCompilingManager.h"
#include "Builders/CubeBuilder.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "FileHelpers.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/WorldSettings.h"
#include "Gulle.h"
#include "Muhit.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "NavigationSystem.h"
#include "PhysicsEngine/BodySetup.h"
#include "Ssenari.h"


namespace Hazirliq::Xr {
inline constexpr double PI2 = 2 * UE_DOUBLE_PI;
inline UMaterialInterface *Ozu(FName N) { return Mat(N.ToString()); }

/// Godot ölçüləri (metr) ilə qutu
inline void Q3(FMeshQur &Q, double X, double Y, double Z, double Sx, double Sy, double Sz, const TCHAR *M, double Faska = -1) { Q.Qutu(GV(X, Y, Z), GV(Sx, Sy, Sz), M, Faska); }
/// Godot ölçüləri ilə tir
inline void T3(FMeshQur &Q, const FVector &A, const FVector &B, double K, const TCHAR *M) { Q.Tir(GV(A.X, A.Y, A.Z), GV(B.X, B.Y, B.Z), K * METR, M); }

// ---------- relyef ----------
inline double Kuy(double X, double Z, double Olcu, int32 Oktava, double Yan = 0) {
	double S = 0, A = 1, T = 0, F = 1 / Olcu;
	for (int32 I = 0; I < Oktava; I++, A *= .5, F *= 2.03) {
		S += A * FMath::PerlinNoise2D(FVector2D(X * F + 17.3 + Yan + I * 5.1, Z * F - 9.7 + I * 3.7));
		T += A;
	}
	return S / T;
}
/// Yol: mərkəz xəttinin nöqtələri (x, z) və yarım eni (m)
struct FYolX { TArray<FVector2D> N; double En; };
/// Cari xəritənin relyefi və bitki qaydaları. Xəritə qurulmazdan əvvəl doldurulur
struct FRelyef {
	TFunction<double(double, double)> Yer, Kenar;                 ///< hündürlük (m); düz sahədən kənara məsafə (m)
	TFunction<FVector4f(double, double)> Reng;                    ///< yerin maskası: r çılpaq torpaq, g çınqıl yol, b yolun oxuna məsafə / 8 m
	TFunction<double(double, double, int32)> Ehtimal;             ///< bitkinin ehtimalı 0..1. Növ: 0 ağac, 1 kol, 2 iri ot, 3 çəmən, 4 daş
	TFunction<bool(double, double)> Qisa;                         ///< burada çəmən qısadır
	TArray<FYolX> Yollar;
	TArray<FBox2D> Binalar;
	const TCHAR *Zemin = TEXT("zemin2");
	/// Yolun oxuna məsafə; E: həmin yolun yarım eni
	double Yol(double X, double Z, double *E = nullptr) const {
		double M = 1e9, K = 1e9;
		for (const FYolX &Y : Yollar)
			for (int32 I = 1; I < Y.N.Num(); I++) {
				const double D = FVector2D::Distance(FMath::ClosestPointOnSegment2D(FVector2D(X, Z), Y.N[I - 1], Y.N[I]), FVector2D(X, Z));
				if (D - Y.En < K) {
					K = D - Y.En;
					M = D;
					if (E) *E = Y.En;
				}
			}
		return M;
	}
	/// Ən yaxın binanın divarına məsafə (içəridə 0)
	double Bina(double X, double Z) const {
		double M = 1e9;
		for (const FBox2D &B : Binalar) M = FMath::Min(M, FMath::Sqrt(B.ComputeSquaredDistanceToPoint(FVector2D(X, Z))));
		return M;
	}
};
inline FRelyef Rl;
inline double Yer(double X, double Z) { return Rl.Yer(X, Z); }
inline double Kenar(double X, double Z) { return Rl.Kenar(X, Z); }
/// Meşə topaları: 0..1
inline double Mese(double X, double Z) { return FMath::Clamp((Kuy(X, Z, 46, 2, 200) + .45) / .57, 0.0, 1.0); }
inline FVector YerN(double X, double Z) {
	const double E = .6;
	return FVector(Yer(X - E, Z) - Yer(X + E, Z), Yer(X, Z - E) - Yer(X, Z + E), 2 * E).GetSafeNormal();
}

struct FQur {
	UWorld *W;
	FString XrAd; ///< xəritənin adı
	TMap<FString, UStaticMesh *> Anbar;
	int32 Say = 0;
	struct FHisse { UStaticMesh *M; FVector P; double Yaw; };
	TArray<FHisse> *Qeyd = nullptr;
	double BinaY = 0;                       ///< mərtəbənin hündürlüyü (m)
	const TCHAR *CatiMt = TEXT("dam");      ///< çatının dəmiri
	double SuY = -1e6;                      ///< çayın səthi (m)
	TArray<FTransform> Qaya;                ///< əllə qoyulan iri daşlar

	UStaticMesh *M(const FString &Ad, FMeshQur &Q, bool bToqqusma = true, bool bNanite = true) {
		FMeshQur::FSecim S;
		S.bNanite = bNanite;
		S.bToqqusma = bToqqusma;
		UStaticMesh *X = Q.Yaz(TEXT("/Game/Xerite/Mesh/") + Ad, Ozu, S);
		Anbar.Add(Ad, X);
		return X;
	}
	/// Yaw: Godot bucağı (radian)
	AStaticMeshActor *Qoy(UStaticMesh *X, const FVector &P, double Yaw = 0, const TCHAR *Qovluq = TEXT("Baza"), double B = 1) {
		if (!X) return nullptr;
		if (Qeyd) { // bina nümunəsi yığılır: yerləşdirmə sonradır
			Qeyd->Add({ X, P, Yaw });
			return nullptr;
		}
		FActorSpawnParameters Sp;
		Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AStaticMeshActor *A = W->SpawnActor<AStaticMeshActor>(P, FRotator(0, -FMath::RadiansToDegrees(Yaw), 0), Sp);
		A->SetMobility(EComponentMobility::Static);
		A->GetStaticMeshComponent()->SetStaticMesh(X);
		A->SetActorScale3D(FVector(B));
		A->SetActorLabel(FString::Printf(TEXT("%s_%d"), *X->GetName(), Say++));
		A->SetFolderPath(FName(Qovluq));
		return A;
	}
	/// Gözə görünməyən, yalnız fizika üçün
	AStaticMeshActor *Gizli(UStaticMesh *X, const FVector &P, double Yaw = 0) {
		AStaticMeshActor *A = Qoy(X, P, Yaw, TEXT("Gizli"));
		A->GetStaticMeshComponent()->SetCastShadow(false);
		A->GetStaticMeshComponent()->SetVisibility(false);
		A->SetActorHiddenInGame(true);
		return A;
	}
	static void YalnizBaxis(UPrimitiveComponent *C) {
		C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		C->SetCollisionResponseToAllChannels(ECR_Ignore);
		C->SetCollisionResponseToChannel(KANAL_BAXIS, ECR_Block);
		C->SetCanEverAffectNavigation(false);
		C->SetCastShadow(false);
		C->SetVisibility(false);
		C->SetHiddenInGame(true);
	}

	// ---------- divarlar ----------
	struct FBosluq { double Bas, En, Alt, Ust; bool bSuse = false; };
	using FBosluqlar = TArray<FBosluq>;
	/// Boşluqlu divar bir mesh-dir. P: binanın küncünə görə başlanğıc (m). Uc: künclərin üst-üstə düşməməsi üçün uclara əlavə
	void Divar(const FString &Ad, const FVector &Kunc, const FVector &P, double Uz, double Hun, double Qal, bool bX, const TCHAR *Mt, const FBosluqlar &B, double Uc) {
		FMeshQur Q, Sz;
		const FString Mn = Mt;
		const bool bAgac = Mn == TEXT("agac"), bKerpic = Mn == TEXT("kerpic"), bPolad = Mn == TEXT("anbar");
		auto Qt = [&](FMeshQur &Qq, double A, double Yy, double Bb, double Sa, double Sy, double Sb, const TCHAR *Mm, double F) {
			if (bX) Q3(Qq, P.X + A, P.Y + Yy, P.Z + Bb, Sa, Sy, Sb, Mm, F);
			else Q3(Qq, P.X + Bb, P.Y + Yy, P.Z + A, Sb, Sy, Sa, Mm, F);
		};
		auto Hisse = [&](double A, double Bb, double Alt, double Ust) {
			if (Bb - A < .02 || Ust - Alt < .02) return;
			Qt(Q, (A + Bb) * .5, (Alt + Ust) * .5, 0, Bb - A, Ust - Alt, Qal, Mt, 0);
			if (Alt == 0 && bKerpic) Qt(Q, (A + Bb) * .5, .17, 0, Bb - A, .34, Qal + .07, TEXT("beton3"), 1.2); // özül
		};
		double X = -Uc;
		for (const FBosluq &O : B) {
			Hisse(X, O.Bas, 0, Hun);
			Hisse(O.Bas, O.Bas + O.En, 0, O.Alt);
			Hisse(O.Bas, O.Bas + O.En, O.Ust, Hun);
			const double Or = O.Bas + O.En * .5, Hh = O.Ust - O.Alt, Dr = FMath::Min(Qal + .02, .09);
			const TCHAR *Cm = bAgac ? TEXT("agac") : TEXT("cerceve");
			if (O.Alt > 0 && O.bSuse) { // pəncərə çərçivəsi və altlığı
				for (int32 K = -1; K <= 1; K += 2) Qt(Q, Or + K * (O.En * .5 - .025), O.Alt + Hh * .5, 0, .05, Hh, Dr, Cm, .4);
				for (double K : { .025, Hh - .025 }) Qt(Q, Or, O.Alt + K, 0, O.En - .1, .05, Dr, Cm, .4);
				Qt(Q, Or, O.Alt + Hh * .5, 0, .035, Hh - .1, .05, Cm, .3);
				Qt(Q, Or, O.Alt - .02, 0, O.En + .14, .05, Qal + .12, bAgac ? TEXT("agac") : TEXT("beton3"), .8);
				for (int32 K = -1; K <= 1; K += 2) Qt(Sz, Or + K * (O.En * .25 - .008), O.Alt + Hh * .5, 0, O.En * .5 - .065, Hh - .1, .005, TEXT("suse"), 0);
			} else if (O.Alt == 0 && !bPolad) { // qapı çərçivəsi
				for (int32 K = -1; K <= 1; K += 2) Qt(Q, Or + K * (O.En * .5 - .03), Hh * .5, 0, .06, Hh, Qal + .05, bAgac ? TEXT("agac") : TEXT("cerceve"), .5);
				Qt(Q, Or, Hh - .03, 0, O.En - .12, .06, Qal + .05, bAgac ? TEXT("agac") : TEXT("cerceve"), .5);
			}
			X = O.Bas + O.En;
		}
		Hisse(X, Uz + Uc, 0, Hun);
		if (bPolad) // dəmir anbar: içəridən dirəklər və tirlər
			for (double A = 0; A <= Uz + .01; A += Uz / FMath::RoundToDouble(Uz / 3.0)) {
				bool bBos = true;
				for (const FBosluq &O : B) bBos &= A < O.Bas - .05 || A > O.Bas + O.En + .05;
				if (bBos) Qt(Q, A, Hun * .5, 0, .08, Hun, .10, TEXT("cerceve"), .3);
			}
		Qoy(M(Ad, Q), Kunc, 0, TEXT("Binalar"));
		if (!Sz.Bos()) Qoy(M(Ad + TEXT("_suse"), Sz, true, false), Kunc, 0, TEXT("Binalar"));
	}
	struct FTerefler { FBosluqlar N, S, W, E; };
	void Bina(const FString &Ad, double X, double Z, double En, double Der, double Hun, double Qal, const TCHAR *Mt, const FTerefler &B, const TCHAR *DamMt, double DamQal, bool bCati) {
		const FVector K = GV(X, BinaY, Z);
		const double H = Qal * .5;
		Divar(Ad + TEXT("_n"), K, FVector(0, 0, 0), En, Hun, Qal, true, Mt, B.N, H);
		Divar(Ad + TEXT("_s"), K, FVector(0, 0, Der), En, Hun, Qal, true, Mt, B.S, H);
		Divar(Ad + TEXT("_w"), K, FVector(0, 0, 0), Der, Hun, Qal, false, Mt, B.W, -H);
		Divar(Ad + TEXT("_e"), K, FVector(En, 0, 0), Der, Hun, Qal, false, Mt, B.E, -H);
		const bool bAgac = FString(Mt) == TEXT("agac");
		{
			FMeshQur Q;
			Q3(Q, En * .5, .0, Der * .5, En - Qal, .06, Der - Qal, bAgac ? TEXT("agac") : TEXT("doseme"), 0);
			if (bAgac)
				for (int32 I = 0; I < 2; I++)
					for (int32 J = 0; J < 2; J++) Q3(Q, En * I, Hun * .5, Der * J, .14, Hun, .14, TEXT("agac"));
			Qoy(M(Ad + TEXT("_doseme"), Q), K, 0, TEXT("Binalar"));
		}
		FMeshQur Q;
		if (Qal > .1) Q3(Q, En * .5, Hun - .012, Der * .5, En - Qal, .02, Der - Qal, TEXT("tavan"), 0); // ağardılmış tavan
		if (!bCati) {
			Q3(Q, En * .5, Hun + DamQal * .5, Der * .5, En + .6, DamQal, Der + .6, DamMt, 1.5);
			if (FString(DamMt) == TEXT("beton3")) // damın kənar divarcığı
				for (int32 I = -1; I <= 1; I += 2) {
					Q3(Q, En * .5, Hun + DamQal + .14, Der * .5 + I * (Der * .5 + .22), En + .6, .28, .16, TEXT("beton3"));
					Q3(Q, En * .5 + I * (En * .5 + .22), Hun + DamQal + .14, Der * .5, .16, .28, Der + .28, TEXT("beton3"));
				}
		} else { // iki yamaclı dəmir çatı, altında tavan
			if (DamQal > 0) Q3(Q, En * .5, Hun + DamQal * .5, Der * .5, En, DamQal, Der, DamMt, 0);
			const double Yk = Der * .5 * .30, Cx = .45, Al = FMath::Atan2(Yk, Der * .5), Uz = (Der * .5 + Cx) / FMath::Cos(Al), Y0 = Hun + DamQal;
			for (int32 I = -1; I <= 1; I += 2) {
				const FQuat Qr(FVector(1, 0, 0), -I * Al);
				const double Oz = Der * .5 + I * (Der * .5 + Cx) * .5, Oy = Y0 + Yk - (Der * .5 + Cx) * .5 * FMath::Tan(Al) + .02;
				Q.Qutu(GV(En * .5, Oy, Oz), FVector((En + .8) * METR, Uz * METR, .12), CatiMt, 0, Qr);
				Q3(Q, En * .5, Y0 + .02, Der * .5 + I * (Der * .5 + .02), En, .12, .05, TEXT("agac"));
				const double Xk = I < 0 ? 0 : En; // alın üçbucağı
				for (int32 S = -1; S <= 1; S += 2) {
					const FVector N(S, 0, 0), T[3] = { GV(Xk + S * .012, Y0, 0), GV(Xk + S * .012, Y0, Der), GV(Xk + S * .012, Y0 + Yk, Der * .5) };
					Q.Ucbucaq(T, { N, N, N }, { { 0, 0 }, { Der, 0 }, { Der * .5, Yk } }, bAgac ? TEXT("agac") : (Qal < .01 ? TEXT("anbar") : Mt));
				}
			}
			for (double A = 0; A <= En + .01; A += En / FMath::RoundToDouble(En / 2.5)) // fermalar
				for (int32 I = -1; I <= 1; I += 2) T3(Q, FVector(A, Y0 + .03, Der * .5 + I * Der * .5), FVector(A, Y0 + Yk - .05, Der * .5), .06, bAgac ? TEXT("agac") : TEXT("cerceve"));
			if (DamQal <= 0)
				for (double A = En / 5; A < En - .1; A += En / 5) Q3(Q, A, Hun - .05, Der * .5, .10, .12, Der, TEXT("cerceve"));
		}
		Qoy(M(Ad + TEXT("_dam"), Q), K, 0, TEXT("Binalar"));
	}

	/// Beton hasarın bir bölməsi: dirək, üst daş, tikanlı məftil
	UStaticMesh *HasarBolmesi(double L) {
		const FString Ad = FString::Printf(TEXT("hasar_%d"), FMath::RoundToInt32(L * 1000));
		if (UStaticMesh **X = Anbar.Find(Ad)) return *X;
		FMeshQur Q;
		Q3(Q, L * .5, 1.2, 0, L, 2.4, .15, TEXT("beton"), 0);
		Q3(Q, L * .5, 2.43, 0, L, .08, .24, TEXT("beton3"));
		Q3(Q, L - .11, 1.21, 0, .22, 2.42, .27, TEXT("beton3"));
		Q3(Q, L * .5, .15, 0, L, .32, .21, TEXT("beton3"));
		Q3(Q, L * .5, 1.35, .078, L - .5, 1.5, .02, TEXT("beton"), .8); // panelin çıxıntısı
		Q3(Q, L * .5, 1.35, -.078, L - .5, 1.5, .02, TEXT("beton"), .8);
		UStaticMesh *X = M(Ad, Q);
		FMeshQur T; // məftil gülləni saxlamır
		Q3(T, L - .11, 2.68, 0, .03, .46, .03, TEXT("qara"), 0);
		for (int32 K = 0; K < 3; K++) {
			Q3(T, L * .5, 2.60 + K * .13, 0, L, .006, .006, TEXT("qara"), 0);
			for (double A = .1; A < L; A += .16) T3(T, FVector(A, 2.575 + K * .13, -.02), FVector(A + .02, 2.625 + K * .13, .02), .005, TEXT("qara"));
		}
		M(Ad + TEXT("_meftil"), T, false);
		return X;
	}
	void Hasar(double X, double Z, double Uz, bool bX, TArray<FVector2D> Bosluq) {
		double A = 0;
		Bosluq.Add(FVector2D(Uz, 0));
		for (const FVector2D &B : Bosluq) {
			const int32 N = FMath::Max(1, FMath::RoundToInt32((B.X - A) / 3.5));
			const double L = (B.X - A) / N;
			for (int32 I = 0; I < N; I++) {
				UStaticMesh *H = HasarBolmesi(L);
				const FVector P = bX ? GV(X + A + L * I, 0, Z) : GV(X, 0, Z + A + L * I);
				const double Yaw = bX ? 0 : -UE_DOUBLE_HALF_PI; // Godot +x -> +z
				Qoy(H, P, Yaw, TEXT("Hasar"));
				Qoy(Anbar[H->GetName() + TEXT("_meftil")], P, Yaw, TEXT("Hasar"));
			}
			A = B.X + B.Y;
		}
	}

	/// Dalğalı dəmir lövhə: A-dan B-yə (Godot x,z), Y0..Y1 hündürlükdə
	static void Dalgali(FMeshQur &Q, const FVector2D &A, const FVector2D &B, double Y0, double Y1, double Dalga, double Derin, double Qal, const TCHAR *Mt) {
		const FVector2D D = (B - A).GetSafeNormal(), Y(-D.Y, D.X);
		const double L = (B - A).Size();
		const int32 N = FMath::RoundToInt32(L / Dalga);
		TArray<FVector2D> P;
		for (int32 I = 0; I < N; I++)
			for (const FVector2D &K : { FVector2D(0, 0), FVector2D(.34, 0), FVector2D(.5, 1), FVector2D(.84, 1) }) P.Add(A + D * (I + K.X) * L / N + Y * K.Y * Derin);
		P.Add(B);
		for (int32 I = 0; I + 1 < P.Num(); I++) {
			const FVector2D O = (P[I] + P[I + 1]) * .5, V = P[I + 1] - P[I];
			Q.Qutu(GV(O.X, (Y0 + Y1) * .5, O.Y), FVector(V.Size() * METR + .05, Qal * METR, (Y1 - Y0) * METR), Mt, 0, FQuat(FVector::UpVector, FMath::Atan2(V.Y, V.X)));
		}
	}
	void Konteyner(double X, double Z, bool bX, const TCHAR *Mt) {
		const FString Ad = FString(TEXT("yuk_")) + Mt;
		UStaticMesh **V = Anbar.Find(Ad);
		if (!V) {
			const double L = 6.06, Wd = 2.44, H = 2.59, T = .002;
			FMeshQur Q;
			for (int32 K = -1; K <= 1; K += 2) Dalgali(Q, FVector2D(-L * .5 + .1, K * (Wd * .5 - .05)), FVector2D(L * .5 - .1, K * (Wd * .5 - .05)), .14, H - .06, .278, .036, T, Mt);
			Dalgali(Q, FVector2D(-L * .5 + .05, -Wd * .5 + .1), FVector2D(-L * .5 + .05, Wd * .5 - .1), .14, H - .06, .278, .036, T, Mt);
			for (int32 K = -1; K <= 1; K += 2) { // qapılar və bağlama milləri
				Q3(Q, L * .5 - .04, H * .5 + .03, K * .56, T, H - .24, 1.09, Mt, 0);
				for (double Zz : { .28, .84 }) {
					Q3(Q, L * .5 + .02, H * .5, K * Zz, .035, H - .16, .035, TEXT("cerceve"));
					for (double Yy : { .5, 1.3, 2.1 }) Q3(Q, L * .5, Yy, K * Zz, .05, .06, .11, TEXT("cerceve"));
				}
				Q3(Q, L * .5 + .03, 1.05, K * .56, .03, .04, .60, TEXT("cerceve"));
				for (double Yy : { .35, .95, 1.55, 2.2 }) Q3(Q, L * .5 - .03, Yy, K * .56, .015, .05, 1.05, Mt);
			}
			Q3(Q, 0, H - .03, 0, L - .1, T, Wd - .1, Mt, 0);
			Q3(Q, 0, .14, 0, L - .1, .03, Wd - .1, TEXT("agac"), 0);
			for (int32 K = -1; K <= 1; K += 2) {
				for (int32 J = -1; J <= 1; J += 2) Q3(Q, K * (L * .5 - .06), H * .5, J * (Wd * .5 - .06), .13, H, .13, Mt);
				Q3(Q, 0, H - .05, K * (Wd * .5 - .04), L - .2, .08, .07, Mt);
				Q3(Q, 0, .08, K * (Wd * .5 - .04), L - .2, .16, .06, Mt);
				Q3(Q, K * (L * .5 - .05), H - .05, 0, .08, .10, Wd - .2, Mt);
				Q3(Q, K * (L * .5 - .05), .08, 0, .08, .16, Wd - .2, Mt);
			}
			V = &Anbar.Add(Ad, M(Ad, Q));
		}
		Qoy(*V, GV(X, 0, Z), bX ? 0 : -UE_DOUBLE_HALF_PI);
	}

	// ---------- əşyalar ----------
	void Esya(const TCHAR *Ad, double X, double Z, double Yaw, double Ust = 0, double B = 1) { Qoy(Model(Ad), GV(X, Kenar(X, Z) > 0 ? Yer(X, Z) + Ust : Ust, Z), Yaw, TEXT("Esya"), B); }
	TArray<FTransform> Kiseler;
	void QumKisesi(double X, double Z, double Uz, bool bX, FRandomStream &R, int32 Sira = 5) {
		const double Hund = Sira * .19 + .01;
		const FString Ad = FString::Printf(TEXT("qum_qab_%d"), FMath::RoundToInt32(Uz * 10));
		UStaticMesh **V = Anbar.Find(Ad);
		if (!V) {
			FMeshQur Q;
			Q3(Q, 0, Hund * .5, 0, Uz - .06, Hund, .42, TEXT("qum"), 0);
			V = &Anbar.Add(Ad, M(Ad, Q));
		}
		Gizli(*V, GV(X, 0, Z), bX ? 0 : -UE_DOUBLE_HALF_PI);
		const int32 Nk = FMath::RoundToInt32(Uz / .60);
		for (int32 J = 0; J < Sira; J++)
			for (int32 I = 0; I < Nk + 1 - J % 2; I++) {
				const double A = (I - Nk * .5 + (J % 2) * .5) * Uz / (Nk + .3);
				for (int32 K = -1; K <= 1; K += 2)
					Kiseler.Add(FTransform(FQuat(FVector::UpVector, (bX ? 0 : UE_DOUBLE_HALF_PI) + R.FRandRange(-.07f, .07f)), bX ? GV(X + A, .105 + J * .19, Z + K * .11) : GV(X + K * .11, .105 + J * .19, Z + A), FVector(1, 1, R.FRandRange(.95f, 1.1f))));
			}
	}
	void Masin(double X, double Z, bool bX) {
		const double Yaw = bX ? UE_DOUBLE_HALF_PI : 0;
		Qoy(Model(TEXT("masin")), GV(X, 0, Z), Yaw, TEXT("Esya"));
		UStaticMesh **V = Anbar.Find(TEXT("masin_qab"));
		if (!V) {
			// kabina və bort nazik polad, mühərrik və şassi qalındır (arxasında gizlənmək olar)
			FMeshQur Q, B;
			const double T = .0012;
			auto S = [&](double A, double Y, double Bb, double Sa, double Sy, double Sb, const TCHAR *Mt) { Q3(Q, Bb, Y, A, Sb, Sy, Sa, Mt, 0); };
			S(-2.5, 1.0, 0, 1.0, .60, .85, TEXT("polad"));
			S(.2, .83, 0, 6.6, .20, .95, TEXT("polad"));
			for (int32 K = -1; K <= 1; K += 2) {
				S(-2.25, 1.55, K * 1.2, 2.4, 1.7, T, TEXT("polad"));
				S(1.45, 1.5, K * 1.21, 4.7, .62, T, TEXT("polad"));
				for (double Wd : { -2.52, 1.65, 3.05 }) S(Wd, .61, K * 1.01, 1.05, 1.1, .02, TEXT("polad"));
			}
			for (double Wd : { -3.42, -1.05 }) S(Wd, 1.5, 0, T, 1.6, 2.4, TEXT("polad"));
			S(-2.2, 2.79, 0, 1.8, T, 2.4, TEXT("polad"));
			S(1.45, 1.18, 0, 4.7, .05, 2.4, TEXT("agac"));
			for (double Wd : { -.9, 3.8 }) S(Wd, 1.5, 0, T, .62, 2.4, TEXT("polad"));
			V = &Anbar.Add(TEXT("masin_qab"), M(TEXT("masin_qab"), Q));
			Q3(B, 0, 2.35, 1.45, 2.3, 1.1, 4.6, TEXT("brezent"), 0);
			M(TEXT("masin_brezent"), B);
		}
		Gizli(*V, GV(X, 0, Z), Yaw);
		YalnizBaxis(Gizli(Anbar[TEXT("masin_brezent")], GV(X, 0, Z), Yaw)->GetStaticMeshComponent()); // brezent yalnız görüşü bağlayır
	}
	void Qulle(double X, double Z) {
		UStaticMesh **V = Anbar.Find(TEXT("qulle"));
		if (!V) {
			FMeshQur Q;
			const TCHAR *A = TEXT("agac");
			for (int32 I = -1; I <= 1; I += 2)
				for (int32 J = -1; J <= 1; J += 2) {
					Q3(Q, I * 1.1, 2.25, J * 1.1, .16, 4.5, .16, A);
					Q3(Q, I * 1.25, 6.0, J * 1.25, .08, 1.4, .08, A);
				}
			for (int32 I = 0; I < 13; I++) Q3(Q, -1.248 + I * .208, 4.5, 0, .200, .08, 2.7, A, .4);
			Q3(Q, 0, 5.05, -1.3, 2.7, 1.0, .04, A);
			Q3(Q, 0, 5.05, 1.3, 2.7, 1.0, .04, A);
			Q3(Q, -1.3, 5.05, 0, .04, 1.0, 2.56, A);
			Q3(Q, 1.3, 5.05, 0, .04, 1.0, 2.56, A);
			Q3(Q, 0, 6.75, 0, 3.2, .003, 3.2, TEXT("dam"), 0);
			for (int32 K = 0; K < 4; K++) {
				const double C = FMath::Cos(K * UE_DOUBLE_HALF_PI), S = FMath::Sin(K * UE_DOUBLE_HALF_PI);
				auto Tr = [&](double X0, double Y0, double Z0, double X1, double Y1, double Kq) { T3(Q, FVector(X0 * C + Z0 * S, Y0, -X0 * S + Z0 * C), FVector(X1 * C + Z0 * S, Y1, -X1 * S + Z0 * C), Kq, A); };
				for (double Y0 : { .15, 2.25 })
					for (int32 Sg = -1; Sg <= 1; Sg += 2) Tr(-1.1 * Sg, Y0, 1.15 + Sg * .035, 1.1 * Sg, Y0 + 2.05, .06);
				Tr(-1.2, 2.25, 1.12, 1.2, 2.25, .10);
				Tr(-1.45, 4.38, 1.12, 1.45, 4.38, .13);
				Tr(-1.38, 5.58, 1.32, 1.38, 5.58, .09);
				for (int32 I = 0; I < 9; I++) Tr(-1.2 + I * .30, 4.5, 1.335, -1.2 + I * .30, 5.56, .035);
				Tr(-1.6, 6.70, 1.45, 1.6, 6.70, .08);
			}
			for (double S : { -.24, .24 }) T3(Q, FVector(1.95, 0, S), FVector(1.42, 5.5, S), .06, A); // nərdivan
			for (int32 I = 0; I < 15; I++) {
				const double Y0 = .3 + I * .34, Xx = 1.95 - .53 * Y0 / 5.5;
				T3(Q, FVector(Xx, Y0, -.24), FVector(Xx, Y0, .24), .04, A);
			}
			V = &Anbar.Add(TEXT("qulle"), M(TEXT("qulle"), Q));
		}
		Qoy(*V, GV(X, 0, Z));
	}

	UStaticMesh *Msm = nullptr, *Crm = nullptr, *Rfm = nullptr; ///< masa, çarpayı, rəf
	void MebelQur() {
		FMeshQur Ms, Cr, Rf;
		Q3(Ms, 0, .74, 0, 1.6, .04, .8, TEXT("agac"), .5);
		for (int32 I = -1; I <= 1; I += 2) {
			for (int32 J = -1; J <= 1; J += 2) Q3(Ms, I * .74, .36, J * .34, .06, .72, .06, TEXT("agac"));
			Q3(Ms, I * .74, .66, 0, .03, .10, .62, TEXT("agac"));
			Q3(Ms, 0, .66, I * .35, 1.42, .10, .025, TEXT("agac"));
		}
		for (int32 J = -1; J <= 1; J += 2) { // ikimərtəbəli çarpayı
			for (int32 I = -1; I <= 1; I += 2) Q3(Cr, I * .42, .82, J * .97, .045, 1.64, .045, TEXT("cerceve"));
			for (double Y : { .30, .55, 1.22, 1.50 }) Q3(Cr, 0, Y, J * .97, .82, .03, .03, TEXT("cerceve"));
		}
		for (double Y : { .40, 1.32 }) {
			for (int32 I = -1; I <= 1; I += 2) Q3(Cr, I * .42, Y, 0, .035, .05, 1.92, TEXT("cerceve"));
			Q3(Cr, 0, Y + .06, 0, .80, .10, 1.88, TEXT("brezent"), 3);
			Q3(Cr, 0, Y + .15, -.74, .56, .09, .34, TEXT("qum"), 3);
		}
		for (int32 I = -1; I <= 1; I += 2)
			for (int32 J = -1; J <= 1; J += 2) Q3(Rf, I * .24, 1.0, J * .97, .04, 2.0, .04, TEXT("cerceve"));
		for (double Y : { .15, .75, 1.35, 1.95 }) Q3(Rf, 0, Y, 0, .52, .03, 1.98, TEXT("agac"), .3);
		Msm = M(TEXT("masa"), Ms);
		Crm = M(TEXT("carpayi"), Cr);
		Rfm = M(TEXT("ref"), Rf);
	}

	const FLinearColor Isti{ 1, .70f, .38f }, Soyuq{ .80f, .90f, 1 }, Otaq{ 1, .78f, .50f };
	/// Lampa. bDirek: dirəklə birlikdə
	void L(double X, double Y, double Z, const FVector &Yon, double Uz, double B, const FLinearColor &C, bool bDirek, float Guc) {
		const FVector D = GY(Yon.X, Yon.Y, Yon.Z).GetSafeNormal();
		ALampa *A = W->SpawnActor<ALampa>(GV(X, Y, Z), FRotationMatrix::MakeFromZX(-D, FMath::Abs(D.X) > .02 || FMath::Abs(D.Y) > .02 ? FVector(D.X, D.Y, 0) : FVector::ForwardVector).Rotator());
		A->Mesh->SetStaticMesh(Model(TEXT("lampa")));
		A->Isiq->SetRelativeRotation(FRotator(-90, 0, 0));
		A->Isiq->SetAttenuationRadius(float(Uz * METR));
		A->Isiq->SetOuterConeAngle(float(B));
		A->Isiq->SetInnerConeAngle(float(B * .45));
		A->Isiq->SetLightColor(C);
		A->Guc = Guc;
		A->DolguGuc = Yon.X == 0 && Yon.Z == 0 ? Guc * .11f : 0; // otaq: divarlardan qayıdan yumşaq işıq
		A->SetActorLabel(FString::Printf(TEXT("Lampa_%d"), Say++));
		A->SetFolderPath(TEXT("Lampalar"));
		if (!bDirek) return;
		const FVector2D Yn = FVector2D(Yon.X, Yon.Z).GetSafeNormal();
		const double Px = X - Yn.X * .85, Pz = Z - Yn.Y * .85, H = Y - Yer(Px, Pz) + .12;
		const FString Ad = FString::Printf(TEXT("direk_%d"), FMath::RoundToInt32(H * 20));
		UStaticMesh **V = Anbar.Find(Ad);
		if (!V) {
			FMeshQur Q;
			Q.Silindr(FVector(0, 0, -40), FVector(0, 0, H * METR), 6, 4, 14, TEXT("cerceve"));
			Q3(Q, 0, .10, 0, .34, .20, .34, TEXT("beton3"));
			T3(Q, FVector(0, H - .02, 0), FVector(.85, H - .02, 0), .05, TEXT("cerceve"));
			T3(Q, FVector(0, H - .5, 0), FVector(.45, H - .04, 0), .03, TEXT("cerceve"));
			V = &Anbar.Add(Ad, M(Ad, Q));
		}
		Qoy(*V, GV(Px, Yer(Px, Pz), Pz), -FMath::Atan2(Yn.Y, Yn.X), TEXT("Lampalar"));
	}

	// ---------- yer və bitki ----------
	void Yerler() {
		TArray<double> Xt; // mərkəzdən məsafə: yaxında sıx, uzaqda seyrək şəbəkə
		for (double D = 0; D < 330; D += FMath::GetMappedRangeValueClamped(FVector2D(95, 320), FVector2D(1.25, 6), D)) Xt.Add(D);
		TArray<double> Ox;
		for (int32 I = Xt.Num() - 1; I > 0; I--) Ox.Add(-Xt[I]);
		Ox.Append(Xt);
		const int32 N = Ox.Num() - 1, Bol = FMath::DivideAndRoundUp(N, 8);
		int32 Uc = 0;
		for (int32 A = 0; A < N; A += Bol)
			for (int32 B = 0; B < N; B += Bol) {
				FMeshQur Q;
				const int32 A1 = FMath::Min(A + Bol, N), B1 = FMath::Min(B + Bol, N);
				const FVector Mk = GV((Ox[A] + Ox[A1]) * .5, 0, (Ox[B] + Ox[B1]) * .5 - 40);
				TArray<FVector> P, Nr;
				TArray<FVector4f> Rg;
				const int32 En = B1 - B + 1;
				for (int32 I = A; I <= A1; I++)
					for (int32 J = B; J <= B1; J++) {
						P.Add(GV(Ox[I], Yer(Ox[I], Ox[J] - 40), Ox[J] - 40) - Mk);
						Nr.Add(YerN(Ox[I], Ox[J] - 40));
						Rg.Add(Rl.Reng ? Rl.Reng(Ox[I], Ox[J] - 40) : FVector4f(0, 0, 0, 1));
					}
				for (int32 I = 0; I < A1 - A; I++)
					for (int32 J = 0; J < B1 - B; J++) {
						const int32 V[4] = { I * En + J, (I + 1) * En + J, (I + 1) * En + J + 1, I * En + J + 1 };
						auto U = [&](int32 K) { return FVector2D(P[K].X, P[K].Y) / METR; };
						const bool b = (I + J) & 1; // diaqonal növbələşir
						const int32 T[2][3] = { { V[0], V[1], b ? V[3] : V[2] }, { b ? V[1] : V[0], V[2], V[3] } };
						for (const auto &K : T) Q.UcbucaqR({ P[K[0]], P[K[1]], P[K[2]] }, { Nr[K[0]], Nr[K[1]], Nr[K[2]] }, { U(K[0]), U(K[1]), U(K[2]) }, FName(Rl.Zemin), { Rg[K[0]], Rg[K[1]], Rg[K[2]] });
					}
				Uc += Q.Say();
				Qoy(M(FString::Printf(TEXT("yer_%s_%d_%d"), *XrAd, A / Bol, B / Bol), Q), Mk, 0, TEXT("Yer"));
			}
		UE_LOG(LogTaktiki, Display, TEXT("yer: %d xətt, %d üçbucaq"), N, Uc);
	}
	AYigim *Yigim(const TCHAR *Ad) {
		AYigim *Y = W->SpawnActor<AYigim>();
		Y->SetActorLabel(Ad);
		return Y;
	}
	struct FBitki { int32 Agac = 2300, Kol = 1400, Ot = 9000, Cemen = 330000, Das = 75; FBox2D AgacS{ { -255, -295 }, { 255, 215 } }, KolS{ { -170, -210 }, { 170, 140 } }, OtS{ { -135, -165 }, { 135, 95 } }, CemenS{ { -150, -180 }, { 150, 125 } }; };
	TArray<FTransform> Meyve[2]; ///< yarpaqlı ağaclar: xəritə özü yerləşdirir
	void MeyveQoy(double X, double Z, FRandomStream &R, double B0 = .85, double B1 = 1.25) {
		const double B = R.FRandRange(float(B0), float(B1));
		Meyve[R.RandRange(0, 1)].Add(FTransform(FQuat(FVector::UpVector, R.FRand() * PI2), GV(X, Yer(X, Z) - .05, Z), FVector(B)));
	}
	void Bitki(const FBitki &Q) {
		FRandomStream R(4107);
		auto Rr = [&](double A, double B) { return A + (B - A) * R.FRand(); };
		auto Nq = [&](const FBox2D &B) { return FVector2D(Rr(B.Min.X, B.Max.X), Rr(B.Min.Y, B.Max.Y)); };
		TArray<FTransform> Ag[3], Kl[3], Qj[2], Ot[5], Cm[3], Ds, Kt, Ort;
		TMap<FIntPoint, TArray<FVector2D>> Tor;
		auto Yaxin = [&](double X, double Z, double M) {
			const FIntPoint C(FMath::FloorToInt(X / 4), FMath::FloorToInt(Z / 4));
			for (int32 I = -1; I <= 1; I++)
				for (int32 J = -1; J <= 1; J++)
					if (const auto *L = Tor.Find(C + FIntPoint(I, J)))
						for (const FVector2D &V : *L)
							if (FVector2D::DistSquared(V, FVector2D(X, Z)) < M * M) return true;
			return false;
		};
		auto Tr = [&](double X, double Z, double B, double Bz, double Bat) { return FTransform(FQuat(FVector::UpVector, R.FRand() * PI2), GV(X, Yer(X, Z) - Bat, Z), FVector(B, B, Bz)); };
		int32 Sy = 0;
		for (int32 C = 0; C < 40000 && Sy < Q.Agac; C++) {
			const FVector2D P = Nq(Q.AgacS);
			const double X = P.X, Z = P.Y;
			if (R.FRand() > Rl.Ehtimal(X, Z, 0) || Yaxin(X, Z, 2.4)) continue;
			Tor.FindOrAdd(FIntPoint(FMath::FloorToInt(X / 4), FMath::FloorToInt(Z / 4))).Add(P);
			const double B = Rr(.75, 1.5);
			Ag[Sy++ % 3].Add(Tr(X, Z, B, B * Rr(.92, 1.2), .12));
			Ort.Add(FTransform(FQuat::Identity, GV(X, Yer(X, Z), Z), FVector(B)));
			if (R.FRand() < .55 && Kenar(X, Z) < 130) {
				const double A = R.FRand() * PI2, M = Rr(1.2, 4.0);
				Qj[R.RandRange(0, 1)].Add(Tr(X + FMath::Cos(A) * M, Z + FMath::Sin(A) * M, Rr(1.0, 1.9), Rr(1.0, 1.9), .02));
			}
		}
		for (int32 I = 0; I < Q.Kol; I++) {
			const FVector2D P = Nq(Q.KolS);
			if (R.FRand() > Rl.Ehtimal(P.X, P.Y, 1)) continue;
			const double B = Rr(.7, 1.35);
			Kl[I % 3].Add(Tr(P.X, P.Y, B, B, .05));
		}
		for (int32 I = 0; I < Q.Ot; I++) {
			const FVector2D P = Nq(Q.OtS);
			if (R.FRand() > Rl.Ehtimal(P.X, P.Y, 2)) continue;
			const double B = Rr(.7, 1.45);
			Ot[R.RandRange(0, 4)].Add(Tr(P.X, P.Y, B, B * Rr(.8, 1.25), .01));
		}
		for (int32 I = 0; I < Q.Cemen; I++) {
			const FVector2D P = Nq(Q.CemenS);
			if (R.FRand() > Rl.Ehtimal(P.X, P.Y, 3)) continue;
			const double B = Rr(.7, 1.35);
			Cm[Rl.Qisa(P.X, P.Y) ? 2 : (Kuy(P.X, P.Y, 15, 1, 700) > .1 ? 1 : (R.FRand() < .5 ? 0 : 2))].Add(Tr(P.X, P.Y, B, B * Rr(.75, 1.25), .01));
		}
		for (int32 I = 0, S = 0; I < Q.Das * 12 && S < Q.Das; I++) {
			const FVector2D P = Nq(Q.KolS);
			const double X = P.X, Z = P.Y;
			if (R.FRand() > Rl.Ehtimal(X, Z, 4) || Yaxin(X, Z, 1.2)) continue;
			const double B = Rr(.6, 1.9);
			S++;
			(S % 6 ? Ds : Kt).Add(FTransform(FRotator(Rr(-10, 10), Rr(0, 360), Rr(-10, 10)), GV(X, Yer(X, Z) - (S % 6 ? .22 * B : .03), Z), FVector(S % 6 ? B : Rr(.8, 1.2))));
		}
		Ds.Append(Qaya);
		AYigim *Ms = Yigim(TEXT("Mese")), *Al = Yigim(TEXT("Ot")), *Dg = Yigim(TEXT("Dash"));
		for (int32 I = 0; I < 3; I++) Ms->Elave(Model(FString::Printf(TEXT("kuknar%d"), I)), Ag[I], true, 0, true);
		for (int32 I = 0; I < 3; I++) Al->Elave(Model(FString::Printf(TEXT("kol%d"), I)), Kl[I], false, 130, true);
		for (int32 I = 0; I < 2; I++) Al->Elave(Model(FString::Printf(TEXT("qiji%d"), I)), Qj[I], false, 70, false);
		for (int32 I = 0; I < 5; I++) Al->Elave(Model(FString::Printf(TEXT("ot%d"), I)), Ot[I], false, 48, false);
		for (int32 I = 0; I < 3; I++) Al->Elave(Model(FString::Printf(TEXT("cemen%d"), I)), Cm[I], false, 62, false);
		Dg->Elave(Model(TEXT("das0")), Ds, true, 0, true);
		Dg->Elave(Model(TEXT("kotuk")), Kt, true, 0, true);
		Dg->Elave(Model(TEXT("kise")), Kiseler, false, 0, true);
		{ // yarpaq örtüyü görüşü bağlayır, gülləni yox
			FMeshQur Ortuk;
			Ortuk.Silindr(FVector(0, 0, 160), FVector(0, 0, 750), 145, 60, 8, TEXT("qabiq"));
			FMeshQur::FSecim S;
			S.bNanite = false;
			S.Forma = [](UBodySetup *B) {
				FKSphylElem E(140.f, 330.f);
				E.Center = FVector(0, 0, 450);
				B->AggGeom.SphylElems.Add(E);
			};
			AYigim *G = Yigim(TEXT("Gorus_ortuyu"));
			G->Elave(Ortuk.Yaz(TEXT("/Game/Xerite/Mesh/ortuk"), Ozu, S), Ort, true, 0, false);
			YalnizBaxis(G->Hisse.Last());
		}
		if (Meyve[0].Num() + Meyve[1].Num()) {
			for (int32 I = 0; I < 2; I++) Ms->Elave(Model(FString::Printf(TEXT("agac%d"), I)), Meyve[I], true, 0, true);
			FMeshQur M;
			M.Silindr(FVector(0, 0, 150), FVector(0, 0, 430), 150, 110, 8, TEXT("qabiq"));
			FMeshQur::FSecim S;
			S.bNanite = false;
			S.Forma = [](UBodySetup *B) {
				FKSphereElem E(165.f);
				E.Center = FVector(0, 0, 300);
				B->AggGeom.SphereElems.Add(E);
			};
			TArray<FTransform> T = Meyve[0];
			T.Append(Meyve[1]);
			AYigim *G = Yigim(TEXT("Gorus_ortuyu_bag"));
			G->Elave(M.Yaz(TEXT("/Game/Xerite/Mesh/ortuk_bag"), Ozu, S), T, true, 0, false);
			YalnizBaxis(G->Hisse.Last());
		}
		int32 O = 0;
		for (const auto &X : Ot) O += X.Num();
		UE_LOG(LogTaktiki, Display, TEXT("bitki: ağac %d, kol %d, qıjı %d, ot %d, çəmən %d, daş %d, kisə %d"), Sy, Kl[0].Num() + Kl[1].Num() + Kl[2].Num(), Qj[0].Num() + Qj[1].Num(), O, Cm[0].Num() + Cm[1].Num() + Cm[2].Num(), Ds.Num(), Kiseler.Num());
	}
};

// xəritələr (Xerite<Ad>.cpp)
void BazaQur(FQur &Q);
void KendQur(FQur &Q);
void KorpuQur(FQur &Q);
} // namespace Hazirliq::Xr
