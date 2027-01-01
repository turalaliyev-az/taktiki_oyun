#pragma once
// Xəritə qurucusunun ortaq hissəsi: relyef, divarlar, binalar, əşyalar, bitki. Hər xəritə FQur-dan törəyir.
#include "Async/ParallelFor.h"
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
	TArray<FTransform> Cinar;               ///< əllə qoyulan iri ağaclar

	/// Verilibsə, hissələr ayrıca fayl olmur, bir modeldə yığılır (açıq dünyanın evləri)
	FMeshQur *Top = nullptr;
	const FMeshQur *SonQ = nullptr;
	UStaticMesh *M(const FString &Ad, FMeshQur &Q, bool bToqqusma = true, bool bNanite = true) {
		if (Top) {
			SonQ = Ad.EndsWith(TEXT("_suse")) ? nullptr : &Q;
			return nullptr;
		}
		FMeshQur::FSecim S;
		S.bNanite = bNanite;
		S.bToqqusma = bToqqusma;
		UStaticMesh *X = Q.Yaz(TEXT("/Game/Xerite/Mesh/") + Ad, Ozu, S);
		Anbar.Add(Ad, X);
		return X;
	}
	/// Yaw: Godot bucağı (radian)
	AStaticMeshActor *Qoy(UStaticMesh *X, const FVector &P, double Yaw = 0, const TCHAR *Qovluq = TEXT("Baza"), double B = 1) {
		if (Top && !X && SonQ) Top->Elave(*SonQ, FTransform(FRotator(0, -FMath::RadiansToDegrees(Yaw), 0), P)), SonQ = nullptr;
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
	/// Maili dam lövhəsi (sm). Kirəmitin sıraları yamac boyu düzülür, ona görə üst səthin öz uv-si var
	void DamLovhe(FMeshQur &Q, const FVector &Mk, double En, double Uz, const FQuat &D) {
		if (FString(CatiMt) != TEXT("kiremit")) {
			Q.Qutu(Mk, FVector(En, Uz, .12), CatiMt, 0, D);
			return;
		}
		Q.Qutu(Mk - D.RotateVector(FVector(0, 0, 3)), FVector(En, Uz, 5), TEXT("agac"), 0, D);
		const double S = D.RotateVector(FVector(0, 1, 0)).Z > 0 ? 1 : -1; // yuxarı tərəf
		auto N = [&](double A, double B) { return Mk + D.RotateVector(FVector(A * En * .5, B * Uz * .5, 2.5)); };
		const FVector Nr = D.RotateVector(FVector::UpVector), P[4] = { N(-1, -S), N(1, -S), N(1, S), N(-1, S) };
		const double U = En / 190, V = Uz / 190;
		Q.Ucbucaq({ P[0], P[1], P[2] }, { Nr, Nr, Nr }, { { 0, V }, { U, V }, { U, 0 } }, TEXT("kiremit"));
		Q.Ucbucaq({ P[0], P[2], P[3] }, { Nr, Nr, Nr }, { { 0, V }, { U, 0 }, { 0, 0 } }, TEXT("kiremit"));
		for (double X = -.5; X <= .5; X += .5) { // kənar taxtaları
			if (X == 0) continue;
			Q.Qutu(Mk + D.RotateVector(FVector(X * En, 0, -2)), FVector(4, Uz, 14), TEXT("agac"), .4, D);
		}
		Q.Qutu(Mk + D.RotateVector(FVector(0, -S * Uz * .5, -2)), FVector(En, 4, 12), TEXT("agac"), .4, D);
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
				DamLovhe(Q, GV(En * .5, Oy, Oz), (En + .8) * METR, Uz * METR, Qr);
				Q3(Q, En * .5, Y0 + .02, Der * .5 + I * (Der * .5 + .02), En, .12, .05, TEXT("agac"));
				const double Xk = I < 0 ? 0 : En; // alın üçbucağı
				for (int32 S = -1; S <= 1; S += 2) {
					const FVector N(S, 0, 0), T[3] = { GV(Xk + S * .012, Y0, 0), GV(Xk + S * .012, Y0, Der), GV(Xk + S * .012, Y0 + Yk, Der * .5) };
					Q.Ucbucaq(T, { N, N, N }, { { 0, 0 }, { Der, 0 }, { Der * .5, Yk } }, bAgac ? TEXT("agac") : (Qal < .01 ? TEXT("anbar") : Mt));
				}
			}
			if (FString(CatiMt) == TEXT("kiremit")) Q.Silindr(GV(-.4, Y0 + Yk + .06, Der * .5), GV(En + .4, Y0 + Yk + .06, Der * .5), 11, 11, 8, TEXT("kiremit"), 1.9); // at beli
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

	// ---------- evlər ----------
	struct FEv { TArray<FHisse> H; FVector2D O; };
	TMap<int32, FEv> Nov; ///< ev nümunələri: bir dəfə qurulur, çox yerə qoyulur
	void EvQoy(int32 Tip, double X, double Z, int32 Don) {
		const FEv &E = Nov[Tip];
		const FVector C = GV(E.O.X * .5, 0, E.O.Y * .5);
		const FRotator R(0, -90.0 * Don, 0);
		for (const FHisse &H : E.H) Qoy(H.M, GV(X, 0, Z) + R.RotateVector(H.P - C), H.Yaw + Don * UE_DOUBLE_HALF_PI, TEXT("Evler"));
	}
	void Mebelle(double X, double Z, UStaticMesh *Mm, double Yaw) { Qoy(Mm, GV(X, .03 + BinaY, Z), Yaw); }
	/// Daş ev: cənub tərəfdə açıq qalereya və bayır pilləkəni
	void IkiMertebe(const FString &Ad, double En, double Der, const TCHAR *Ms = TEXT("das"), const TCHAR *Us = TEXT("suvaq"), const TCHAR *Dam = TEXT("dam_q")) {
		const double H1 = 2.8, Dq = .22, Y1 = H1 + Dq;
		Bina(Ad + TEXT("a"), 0, 0, En, Der, H1, .40, Ms, { { { 2, 1.1, 1.0, 2.0, true }, { 8.6, 1.1, 1.0, 2.0, true } }, { { 7.2, 1.3, 0, 2.1 }, { 9.6, 1.1, 1.0, 2.0, true } }, { { 3.5, 1.1, 1.0, 2.0, true } }, { { 3.5, 1.1, 1.0, 2.0, true } } }, TEXT("beton2"), Dq, false);
		Mebelle(1.0, 2.0, Rfm, 0), Mebelle(5, 1.1, Msm, 0);
		BinaY = Y1;
		CatiMt = Dam;
		Bina(Ad + TEXT("b"), 0, 0, En, Der, 2.6, .25, Us, { { { 2, 1.2, .9, 2.0, true }, { 8.6, 1.2, .9, 2.0, true } }, { { 1.6, 1.3, .9, 2.0, true }, { 5.2, 1.1, 0, 2.1 }, { 8.8, 1.3, .9, 2.0, true } }, { { 3.6, 1.2, .9, 2.0, true } }, { { 3.6, 1.2, .9, 2.0, true } } }, TEXT("agac"), .05, true);
		Divar(Ad + TEXT("_ara"), GV(0, BinaY, 0), FVector(7.4, 0, 0), Der, 2.6, .12, false, TEXT("suvaq2"), { { 5.4, 1.1, 0, 2.1 } }, -.125);
		Mebelle(9.8, 1.3, Crm, UE_DOUBLE_HALF_PI), Mebelle(3, 1.0, Msm, 0), Mebelle(1, 6.8, Crm, 0);
		BinaY = 0;
		FMeshQur Q;
		const double Z0 = Der + .3, Z1 = Der + 1.9, Z2 = Der + 2.95;
		Q3(Q, En * .5, H1 + Dq * .5, (Z0 + Z1) * .5, En + .6, Dq, Z1 - Z0, TEXT("beton2"));
		Q3(Q, 5.5, H1 + Dq * .5, (Z1 + Z2) * .5, 1.3, Dq, Z2 - Z1, TEXT("beton2"));
		const int32 N = 15;
		for (int32 I = 0; I < N; I++) { // bütöv daş pillələr
			const double Y = Y1 * (I + 1) / (N + 1), X = .75 + I * .28;
			Q3(Q, X, Y * .5, (Z1 + Z2) * .5, .285, Y, Z2 - Z1, Ms, .5);
		}
		for (double X : { .05, 4.0, 8.0, En - .05 }) {
			Q3(Q, X, H1 * .5, Z1 - .15, .22, H1, .22, Ms);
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
		DamLovhe(Q, GV(En * .5, Y1 + 2.62, (Z0 + Z1) * .5 + .05), (En + .8) * METR, (Z1 - Z0 + .7) * METR, FQuat(FVector(1, 0, 0), -.16)); // qalereyanın damı
		Qoy(M(Ad + TEXT("_qalereya"), Q), FVector::ZeroVector);
	}
	/// Dağılmış daş ev: divarların qalığı
	void Xaraba(double X, double Z, double En, double Der, int32 Tx, double Yaw, const TCHAR *Mt = TEXT("das")) {
		FRandomStream R(Tx);
		FMeshQur Q;
		auto Dv = [&](FVector2D A, FVector2D B) {
			const double U = (B - A).Size();
			double H = R.FRandRange(1.2f, 2.6f);
			const bool bX = FMath::Abs(B.X - A.X) > FMath::Abs(B.Y - A.Y);
			TArray<double> Hd; // divarın sınıq üst xətti
			for (double a = 0; a <= U + .5; a += .5) Hd.Add(H = FMath::Clamp(H + R.FRandRange(-.5f, .46f), .3, 2.7));
			for (double Y = -.4; Y < 2.7;) { // daş cərgələri
				const double Sh = R.FRandRange(.20f, .32f);
				for (double a = R.FRandRange(-.3f, 0.f); a < U;) {
					const double Sw = R.FRandRange(.32f, .68f), A0 = FMath::Max(a, 0.0), A1 = FMath::Min(a + Sw, U), Or = (A0 + A1) * .5;
					a += Sw;
					if (A1 - A0 < .08 || Y + Sh * .4 > FMath::Lerp(Hd[int32(Or / .5)], Hd[int32(Or / .5) + 1], FMath::Frac(Or / .5))) continue;
					const FVector2D P = A + (B - A) * (Or / U);
					const double Ql = .46 + R.FRandRange(-.035f, .035f), Lx = A1 - A0 + .012;
					Q3(Q, P.X, Y + Sh * .5, P.Y, bX ? Lx : Ql, Sh + .012, bX ? Ql : Lx, Mt, 2.2);
				}
				Y += Sh;
			}
		};
		Dv({ 0, 0 }, { En, 0 }), Dv({ 0, 0 }, { 0, Der }), Dv({ En, 0 }, { En, Der * .7 }), Dv({ 0, Der }, { En * .35, Der }), Dv({ En * .62, Der }, { En, Der }), Dv({ En * .55, 0 }, { En * .55, Der * .5 });
		for (int32 I = 0; I < 26; I++) { // uçqun
			const double S = R.FRandRange(.18f, .5f);
			Q.Qutu(GV(R.FRandRange(-.8f, float(En) + .8f), S * .2, R.FRandRange(-.8f, float(Der) + .8f)), GV(S, S * .7, S * .8), Mt, 3, FQuat(FRotator(R.FRandRange(-25, 25), R.FRandRange(0, 360), R.FRandRange(-25, 25))));
		}
		for (int32 I = 0; I < 4; I++) Q.Tir(GV(R.FRandRange(0, float(En)), .2, R.FRandRange(0, float(Der))), GV(R.FRandRange(0, float(En)), R.FRandRange(.5f, 2.2f), R.FRandRange(0, float(Der))), 14, TEXT("agac"));
		Qoy(M(FString::Printf(TEXT("xaraba_%d"), Tx), Q), GV(X, Yer(X + En * .5, Z + Der * .5) - .05, Z), Yaw, TEXT("Xaraba"));
	}
	void Das(double X, double Z, double B, FRandomStream &R, double Bat = .25) {
		Qaya.Add(FTransform(FRotator(R.FRandRange(-16, 16), R.FRandRange(0, 360), R.FRandRange(-16, 16)), GV(X, Yer(X, Z) - Bat * B, Z), FVector(B * R.FRandRange(.85f, 1.2f), B * R.FRandRange(.85f, 1.2f), B * R.FRandRange(.8f, 1.15f))));
	}

	/// Çay daşından alçaq hasar: A-dan B-yə
	void DasHasar(double X0, double Z0, double X1, double Z1, double H = 1.25, const TCHAR *Mt = TEXT("das")) {
		const FVector2D A(X0, Z0), V = FVector2D(X1, Z1) - A;
		const int32 N = FMath::Max(1, FMath::RoundToInt32(V.Size() / 3.2));
		const double L = V.Size() / N;
		const FString An = FString::Printf(TEXT("%s_hasar_%d_%d"), Mt, FMath::RoundToInt32(L * 100), FMath::RoundToInt32(H * 100));
		UStaticMesh **X = Anbar.Find(An);
		if (!X) {
			FMeshQur Q;
			Q3(Q, L * .5, H * .5 - .15, 0, L, H + .3, .42, Mt, 1.5);
			FRandomStream R(FMath::RoundToInt32(L * 1000));
			for (double a = .18; a < L - .1;) { // üst sıranın ayrı daşları
				const double E = FMath::Min(double(R.FRandRange(.28f, .55f)), L - a);
				Q3(Q, a + E * .5 - .18, H + .05, R.FRandRange(-.03f, .03f), E - .02, R.FRandRange(.12f, .24f), R.FRandRange(.38f, .47f), Mt, 2.5);
				a += E;
			}
			X = &Anbar.Add(An, M(An, Q));
		}
		for (int32 I = 0; I < N; I++) {
			const FVector2D P = A + V * I / N;
			Qoy(*X, GV(P.X, Kenar(P.X, P.Y) > 0 ? Yer(P.X, P.Y) : 0, P.Y), -FMath::Atan2(V.Y, V.X), TEXT("Hasar"));
		}
	}
	// ---------- əşyalar ----------
	void Esya(const TCHAR *Ad, double X, double Z, double Yaw, double Ust = 0, double B = 1) { Qoy(Model(Ad), GV(X, Kenar(X, Z) > 0 ? Yer(X, Z) + Ust : Ust, Z), Yaw, TEXT("Esya"), B); }
	TArray<FTransform> Kiseler;
	void QumKisesi(double X, double Z, double Uz, bool bX, FRandomStream &R, int32 Sira = 5) {
		const double Hund = Sira * .19 + .01, Y0 = Kenar(X, Z) > 0 ? Yer(X, Z) - .03 : 0;
		const FString Ad = FString::Printf(TEXT("qum_qab_%d"), FMath::RoundToInt32(Uz * 10));
		UStaticMesh **V = Anbar.Find(Ad);
		if (!V) {
			FMeshQur Q;
			Q3(Q, 0, Hund * .5, 0, Uz - .06, Hund, .42, TEXT("qum"), 0);
			V = &Anbar.Add(Ad, M(Ad, Q));
		}
		Gizli(*V, GV(X, Y0, Z), bX ? 0 : -UE_DOUBLE_HALF_PI);
		const int32 Nk = FMath::RoundToInt32(Uz / .60);
		for (int32 J = 0; J < Sira; J++)
			for (int32 I = 0; I < Nk + 1 - J % 2; I++) {
				const double A = (I - Nk * .5 + (J % 2) * .5) * Uz / (Nk + .3);
				for (int32 K = -1; K <= 1; K += 2)
					Kiseler.Add(FTransform(FQuat(FVector::UpVector, (bX ? 0 : UE_DOUBLE_HALF_PI) + R.FRandRange(-.07f, .07f)), bX ? GV(X + A, Y0 + .105 + J * .19, Z + K * .11) : GV(X + K * .11, Y0 + .105 + J * .19, Z + A), FVector(1, 1, R.FRandRange(.95f, 1.1f))));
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
	/// Xəritənin ətrafında uzaq dağlar: relyefin kənarından 5 km-ə qədər. Hmax: zirvələr (m), Tox: naxışın toxumu
	/// Uzaq dağların hündürlük toru: suayrıcılar, üstündən axan su damcıları dərələri yarır, sonra dik yerlər uçub yatır
	static constexpr int32 DT = 900; ///< torun tərəfi
	static constexpr double DX = 12; ///< xananın ölçüsü (m)
	TArray<float> DagToru(double Hmax, double Tox) {
		TArray<float> H;
		H.SetNumZeroed(DT * DT);
		ParallelFor(DT, [&](int32 J) {
			for (int32 I = 0; I < DT; I++) {
				const double X = (I - DT / 2) * DX, Z = (J - DT / 2) * DX, R = FVector2D(X, Z).Size(), Zr = Hamar(560, 3900, R);
				const double Ex = Kuy(X, Z, 1300, 2, Tox + 60) * 520, Ez = Kuy(X, Z, 1300, 2, Tox + 75) * 520;
				double Sl = 0, Cm = 0, Am = 1;
				for (int32 K = 0; K < 3; K++) { // suayrıcılar: yuvarlaq belli
					const double Q = Kuy(X + Ex, Z + Ez, 2700 / FMath::Pow(2.15, K), 1, Tox + K * 13);
					Sl += Am * FMath::Max(1 - FMath::Sqrt(Q * Q * 5.2 + .012), 0.0), Cm += Am, Am *= .46;
				}
				Sl = Sl / Cm * .78 + (Kuy(X, Z, 520, 5, Tox + 90) + .5) * .30;
				H[J * DT + I] = float((.05 + .95 * Zr) * FMath::Max(Sl, 0.0));
			}
		});
		// su aşınması
		constexpr int32 RD = 3;
		TArray<TPair<FIntPoint, float>> Fr;
		float Ck = 0;
		for (int32 Y = -RD; Y <= RD; Y++)
			for (int32 X = -RD; X <= RD; X++)
				if (const float Cq = RD - FMath::Sqrt(float(X * X + Y * Y)); Cq > 0) Fr.Add({ FIntPoint(X, Y), Cq }), Ck += Cq;
		for (auto &F : Fr) F.Value /= Ck;
		FRandomStream R(int32(Tox) * 7 + 3);
		for (int32 D = 0; D < 850000; D++) {
			FVector2f P(R.FRandRange(4.f, DT - 6.f), R.FRandRange(4.f, DT - 6.f)), Y(0, 0);
			float V = 1, Su = 1, Yk = 0;
			for (int32 K = 0; K < 46; K++) {
				const int32 X0 = int32(P.X), Y0 = int32(P.Y), Ix = Y0 * DT + X0;
				const float u = P.X - X0, v = P.Y - Y0, a = H[Ix], b = H[Ix + 1], c = H[Ix + DT], d = H[Ix + DT + 1], h0 = a * (1 - u) * (1 - v) + b * u * (1 - v) + c * (1 - u) * v + d * u * v;
				const FVector2f Gr((b - a) * (1 - v) + (d - c) * v, (c - a) * (1 - u) + (d - b) * u);
				Y = Y * .06f - Gr * .94f;
				if (!Y.Normalize(1e-12f)) break;
				P += Y;
				if (P.X < 4 || P.Y < 4 || P.X > DT - 6 || P.Y > DT - 6) break;
				const int32 X1 = int32(P.X), Y1 = int32(P.Y), Jx = Y1 * DT + X1;
				const float s = P.X - X1, t = P.Y - Y1, Dh = H[Jx] * (1 - s) * (1 - t) + H[Jx + 1] * s * (1 - t) + H[Jx + DT] * (1 - s) * t + H[Jx + DT + 1] * s * t - h0;
				const float Tt = FMath::Max(-Dh * V * Su * 4.f, .0008f);
				if (Yk > Tt || Dh > 0) { // çökür
					const float Q = Dh > 0 ? FMath::Min(Dh, Yk) : (Yk - Tt) * .3f;
					Yk -= Q;
					H[Ix] += Q * (1 - u) * (1 - v), H[Ix + 1] += Q * u * (1 - v), H[Ix + DT] += Q * (1 - u) * v, H[Ix + DT + 1] += Q * u * v;
				} else { // yuyur
					const float Q = FMath::Min((Tt - Yk) * .3f, -Dh);
					for (const auto &F : Fr) H[(Y0 + F.Key.Y) * DT + X0 + F.Key.X] -= Q * F.Value;
					Yk += Q;
				}
				V = FMath::Sqrt(FMath::Max(V * V - Dh * 4, .01f));
				Su *= .985f;
			}
		}
		// uçqun: 41 dərəcədən dik yamac qalmır
		const float Hd = float(.87 * DX / Hmax);
		for (int32 K = 0; K < 40; K++)
			for (int32 J = 1; J + 1 < DT; J++)
				for (int32 I = 1; I + 1 < DT; I++) {
					const int32 C = J * DT + I;
					int32 En = C;
					for (const int32 Q : { C - 1, C + 1, C - DT, C + DT })
						if (H[Q] < H[En]) En = Q;
					if (const float F = H[C] - H[En] - Hd; F > 0) H[C] -= F * .3f, H[En] += F * .3f;
				}
		for (float &X : H) X *= float(Hmax);
		return H;
	}
	void Daglar(double Hmax, double Tox, const TCHAR *Mt = TEXT("dag")) {
		const TArray<float> Tr = DagToru(Hmax, Tox);
		TArray<double> Hl = { 322, 332, 348 };
		for (double A = 364, Ad = 14; A < 5250; A += Ad, Ad *= 1.018) Hl.Add(A);
		const int32 N = 1080;
		auto Nq = [&](double S, int32 I) { // kvadrat halqadan dairəyə keçir
			const double A = PI2 * (I % N) / N, C = FMath::Cos(A), D = FMath::Sin(A), Kv = S / FMath::Max(FMath::Abs(C), FMath::Abs(D)), R = FMath::Lerp(Kv, S, Hamar(400, 900, S));
			return FVector2D(C * R, D * R - 40);
		};
		auto Hnd = [&](const FVector2D &P) {
			const double K = Hamar(360, 1000, FVector2D(P.X, P.Y + 40).Size()), X = FMath::Clamp(P.X / DX + DT / 2, 1.0, DT - 3.0), Z = FMath::Clamp((P.Y + 40) / DX + DT / 2, 1.0, DT - 3.0);
			const int32 I = int32(X), J = int32(Z), C = J * DT + I;
			const double Dg = FMath::BiLerp(double(Tr[C]), double(Tr[C + 1]), double(Tr[C + DT]), double(Tr[C + DT + 1]), X - I, Z - J);
			return (K < 1 ? FMath::Lerp(Yer(P.X, P.Y), Dg, K) : Dg) - 1.2 * (1 - Hamar(324, 346, FMath::Max(FMath::Abs(P.X), FMath::Abs(P.Y + 40))));
		};
		TArray<FVector> P, Nr;
		for (double S : Hl)
			for (int32 I = 0; I < N; I++) {
				const FVector2D V = Nq(S, I);
				P.Add(GV(V.X, Hnd(V), V.Y));
			}
		const int32 L = Hl.Num();
		for (int32 J = 0; J < L; J++)
			for (int32 I = 0; I < N; I++) {
				const FVector A = P[J * N + (I + 1) % N] - P[J * N + (I + N - 1) % N], B = P[FMath::Min(J + 1, L - 1) * N + I] - P[FMath::Max(J - 1, 0) * N + I];
				FVector X = FVector::CrossProduct(A, B).GetSafeNormal();
				Nr.Add(X.Z < 0 ? -X : X);
			}
		FMeshQur Q;
		for (int32 J = 0; J + 1 < L; J++)
			for (int32 I = 0; I < N; I++) {
				const int32 V[4] = { J * N + I, J * N + (I + 1) % N, (J + 1) * N + (I + 1) % N, (J + 1) * N + I };
				const FVector2D U(0, 0);
				Q.Ucbucaq({ P[V[0]], P[V[1]], P[V[2]] }, { Nr[V[0]], Nr[V[1]], Nr[V[2]] }, { U, U, U }, Mt);
				Q.Ucbucaq({ P[V[0]], P[V[2]], P[V[3]] }, { Nr[V[0]], Nr[V[2]], Nr[V[3]] }, { U, U, U }, Mt);
			}
		AStaticMeshActor *A = Qoy(M(TEXT("dag_") + XrAd, Q, false), FVector::ZeroVector, 0, TEXT("Dag"));
		UStaticMeshComponent *C = A->GetStaticMeshComponent();
		C->SetCastShadow(false);
		C->bAffectDistanceFieldLighting = C->bAffectDynamicIndirectLighting = false;
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCanEverAffectNavigation(false);
	}
	AYigim *Yigim(const TCHAR *Ad) {
		AYigim *Y = W->SpawnActor<AYigim>();
		Y->SetActorLabel(Ad);
		return Y;
	}
	struct FBitki { int32 Agac = 2300, Kol = 1400, Ot = 9000, Cemen = 330000, Das = 75; FBox2D AgacS{ { -255, -295 }, { 255, 215 } }, KolS{ { -170, -210 }, { 170, 140 } }, OtS{ { -135, -165 }, { 135, 95 } }, CemenS{ { -150, -180 }, { 150, 125 } };
		double Yarpaqli = .62; ///< meşədə yarpaqlı ağacların payı
		bool bPayiz = false;
	};
	TArray<FTransform> Meyve[2]; ///< yarpaqlı ağaclar: xəritə özü yerləşdirir
	void MeyveQoy(double X, double Z, FRandomStream &R, double B0 = .85, double B1 = 1.25) {
		const double B = R.FRandRange(float(B0), float(B1));
		Meyve[R.RandRange(0, 1)].Add(FTransform(FQuat(FVector::UpVector, R.FRand() * PI2), GV(X, Yer(X, Z) - .05, Z), FVector(B)));
	}
	void Bitki(const FBitki &Q) {
		FRandomStream R(4107);
		auto Rr = [&](double A, double B) { return A + (B - A) * R.FRand(); };
		auto Nq = [&](const FBox2D &B) { return FVector2D(Rr(B.Min.X, B.Max.X), Rr(B.Min.Y, B.Max.Y)); };
		TArray<FTransform> Ag[3], Yr[4], Kl[5], Qj[2], Ot[5], Cm[3], Ds[8], Kt, Kt2, Cp[3], Ort;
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
			// küknar və yarpaqlı ağac topa-topa bitir, sərhəddə qarışır
			const bool bYr = FMath::Clamp((Kuy(X, Z, 70, 2, 900) + .5) * .7 + R.FRand() * .3, 0.0, 1.0) < Q.Yarpaqli;
			if (R.FRand() > Rl.Ehtimal(X, Z, 0) || Yaxin(X, Z, bYr ? 3.9 : 2.4)) continue;
			Tor.FindOrAdd(FIntPoint(FMath::FloorToInt(X / 4), FMath::FloorToInt(Z / 4))).Add(P);
			Sy++;
			if (bYr) {
				const double B = Rr(.72, 1.25), N = R.FRand();
				Yr[N < .34 ? 0 : N < .62 ? 1 : N < .95 ? 2 : 3].Add(Tr(X, Z, B, B * Rr(.90, 1.15), .10));
			} else {
				const double B = Rr(.70, 1.35);
				Ag[Sy % 3].Add(Tr(X, Z, B, B * Rr(.92, 1.2), .12));
				Ort.Add(FTransform(FQuat::Identity, GV(X, Yer(X, Z), Z), FVector(B)));
			}
			if (R.FRand() < .30 && Kenar(X, Z) < 130) { // budaq-çırpı
				const double A = R.FRand() * PI2, M = Rr(.8, 3.5), Xx = X + FMath::Cos(A) * M, Zz = Z + FMath::Sin(A) * M;
				Cp[R.RandRange(0, 2)].Add(Tr(Xx, Zz, Rr(1.0, 1.8), 1.2, .01));
			}
			if (R.FRand() < .55 && Kenar(X, Z) < 130) {
				const double A = R.FRand() * PI2, M = Rr(1.2, 4.0);
				Qj[R.RandRange(0, 1)].Add(Tr(X + FMath::Cos(A) * M, Z + FMath::Sin(A) * M, Rr(1.0, 1.9), Rr(1.0, 1.9), .02));
			}
		}
		for (int32 I = 0; I < Q.Kol; I++) {
			const FVector2D P = Nq(Q.KolS);
			if (R.FRand() > Rl.Ehtimal(P.X, P.Y, 1)) continue;
			const double B = Rr(.7, 1.35);
			Kl[I % 5].Add(Tr(P.X, P.Y, B * (I % 5 > 2 ? 1.5 : 1.05), B * (I % 5 > 2 ? 1.5 : 1.0), .06));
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
			if (S % 9 == 4) Kt2.Add(FTransform(FRotator(Rr(-4, 4), Rr(0, 360), 0), GV(X, Yer(X, Z) - .12, Z), FVector(Rr(.8, 1.3))));
			else (S % 6 ? Ds[S % 8] : Kt).Add(FTransform(FRotator(Rr(-10, 10), Rr(0, 360), Rr(-10, 10)), GV(X, Yer(X, Z) - (S % 6 ? .20 * B : .03), Z), FVector(S % 6 ? B : Rr(.8, 1.2))));
		}
		for (int32 I = 0; I < Qaya.Num(); I++) Ds[I % 8].Add(Qaya[I]);
		AYigim *Ms = Yigim(TEXT("Mese")), *Al = Yigim(TEXT("Ot")), *Dg = Yigim(TEXT("Dash"));
		for (int32 I = 0; I < 3; I++) Ms->Elave(Model(FString::Printf(TEXT("kuknar%d"), I)), Ag[I], true, 0, true);
		Yr[0].Append(Cinar);
		for (int32 I = 0; I < 4; I++) {
			UStaticMesh *X = Model(FString::Printf(TEXT("palid%d"), I));
			if (auto *C = Ms->Elave(X, Yr[I], true, 0, true); C && Q.bPayiz) C->SetMaterial(C->GetMaterialIndex(TEXT("yarpaq_y")), Mat(TEXT("yarpaq_p")));
		}
		for (int32 I = 0; I < 5; I++)
			if (auto *C = Al->Elave(Model(FString::Printf(TEXT("kolb%d"), I)), Kl[I], false, 150, true); C && Q.bPayiz) C->SetMaterial(0, Mat(TEXT("kolb_p")));
		for (int32 I = 0; I < 2; I++) Al->Elave(Model(FString::Printf(TEXT("qiji%d"), I)), Qj[I], false, 70, false);
		for (int32 I = 0; I < 5; I++) Al->Elave(Model(FString::Printf(TEXT("ot%d"), I)), Ot[I], false, 48, false);
		for (int32 I = 0; I < 3; I++) Al->Elave(Model(FString::Printf(TEXT("cemen%d"), I)), Cm[I], false, 62, false);
		Dg->Elave(Model(TEXT("das0")), Ds[7], true, 0, true);
		for (int32 I = 0; I < 7; I++) Dg->Elave(Model(FString::Printf(TEXT("dasb%d"), I)), Ds[I], true, 0, true);
		Dg->Elave(Model(TEXT("kutuk2")), Kt2, true, 0, true);
		for (int32 I = 0; I < 3; I++) Dg->Elave(Model(FString::Printf(TEXT("cirpi%d"), I)), Cp[I], false, 40, false);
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
			for (int32 I = 0; I < 2; I++) { // cavan ağac kiçildilir: yarpağı da xırdalaşır
				TArray<FTransform> Tm = Meyve[I];
				for (FTransform &X : Tm) X.SetScale3D(X.GetScale3D() * .62);
				if (auto *C = Ms->Elave(Model(TEXT("palid2")), Tm, true, 0, true); C && I) C->SetMaterial(C->GetMaterialIndex(TEXT("yarpaq_y")), Mat(TEXT("yarpaq_p")));
			}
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
		UE_LOG(LogTaktiki, Display, TEXT("bitki: ağac %d, kol %d, qıjı %d, ot %d, çəmən %d, daş %d, kisə %d"), Sy, Kl[0].Num() * 5, Qj[0].Num() + Qj[1].Num(), O, Cm[0].Num() + Cm[1].Num() + Cm[2].Num(), Ds[0].Num() * 8, Kiseler.Num());
	}
};

// xəritələr (Xerite<Ad>.cpp)
void BazaQur(FQur &Q);
void KendQur(FQur &Q);
void KorpuQur(FQur &Q);
void SusaQur(FQur &Q);
void QarabagQur(FQur &Q);
} // namespace Hazirliq::Xr
