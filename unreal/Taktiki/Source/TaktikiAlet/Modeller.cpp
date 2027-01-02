#include "Hazirliq.h"
#include "MeshQur.h"
#include "Yazici.h"

#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "AssetImportTask.h"
#include "AssetToolsModule.h"
#include "Dom/JsonObject.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Factories/SoundFactory.h"
#include "HAL/FileManager.h"
#include "IAssetTools.h"
#include "InterchangeGenericAnimationPipeline.h"
#include "InterchangeGenericAssetsPipeline.h"
#include "InterchangeGenericAssetsPipelineSharedSettings.h"
#include "InterchangeGenericMaterialPipeline.h"
#include "InterchangeGenericMeshPipeline.h"
#include "InterchangeGenericTexturePipeline.h"
#include "InterchangeManager.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "PhysicsEngine/BodySetup.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Sound/SoundWave.h"

namespace Hazirliq {
namespace {
UMaterialInterface *Ozu(FName N) { return Mat(N.ToString()); }

/// Bir mesh-li əşya: bütün səthlər bir materialla
void Esya(const TCHAR *Ad, const TCHAR *Mt, bool bToqqusma = true, bool bUcRengi = false) {
	FGlb G;
	if (!G.Oxu(Menbe / FString::Printf(TEXT("model/esya/%s.glb"), Ad))) {
		UE_LOG(LogTaktiki, Error, TEXT("Model oxunmadı: %s"), Ad);
		return;
	}
	FMeshQur Q;
	for (const auto &N : G.Duyunler) G.Elave(Q, N, true);
	FMeshQur::FSecim S;
	S.bToqqusma = bToqqusma;
	S.bNazik = !bToqqusma;
	const FString M = Mt;
	Q.Yaz(FString(TEXT("/Game/Model/")) + Ad, [&](FName) { return Mat(M); }, S);
}

/// Yarpaqlı ağac (bağ, həyət): alçaq gövdə, haçalanan budaqlar, həndəsi yarpaqlar
void Agac(int32 No) {
	FRandomStream R(No * 977 + 51);
	auto Rr = [&](double A, double B) { return A + (B - A) * R.FRand(); };
	FMeshQur Q;
	const FName Yp = No ? TEXT("payiz") : TEXT("meyve");
	const FVector Mk(0, 0, 305), Ol(185, 185, 135); // çətir
	auto Yarpaqla = [&](const FVector &P, const FVector &Yon) { // budaq ucunda yarpaq dəstəsi
		for (int32 I = 0; I < 12; I++) {
			const FVector D = (Yon * .6 + FVector(Rr(-1, 1), Rr(-1, 1), Rr(-.5, .7))).GetSafeNormal(), K = P + FVector(Rr(-15, 15), Rr(-15, 15), Rr(-13, 13));
			const FVector Yan = FVector::CrossProduct(D, FVector(Rr(-.3, .3), Rr(-.3, .3), 1)).GetSafeNormal(), Ust = FVector::CrossProduct(Yan, D).GetSafeNormal();
			const double L = Rr(11, 17), W = L * .25;
			const FVector Uc = K + D * L - Ust * L * .22, Or = K + D * L * .52 - Ust * .6;
			const FVector N = ((P - Mk) / 190 + FVector(0, 0, .55) + Ust * .5).GetSafeNormal(); // kölgələnmə çətir kimi olsun
			const float C = float(FMath::Clamp(.35 + .65 * ((P - Mk) / Ol).Size(), .35, 1.0));
			const FVector4f Rn(C, C, C, 1);
			Q.Ucbucaq({ K, Or - Yan * W, Uc }, { N, N, N }, { { .566, .835 }, { .525, .56 }, { .563, .33 } }, Yp, Rn);
			Q.Ucbucaq({ K, Or + Yan * W, Uc }, { N, N, N }, { { .566, .835 }, { .614, .56 }, { .563, .33 } }, Yp, Rn);
		}
	};
	FVector Bas(0, 0, -25), Bg(Rr(-12, 12), Rr(-12, 12), Rr(120, 150));
	Q.Silindr(Bas, Bg * .5, 15, 11, 9, TEXT("qabiq"), .6);
	Q.Silindr(Bg * .5, Bg, 11, 9.5, 9, TEXT("qabiq"), .6);
	TFunction<void(const FVector &, const FVector &, double, double, int32)> Budaq = [&](const FVector &P, const FVector &D, double L, double Q0, int32 Sv) {
		const FVector S = P + D * L;
		Q.Silindr(P, S, Q0, Q0 * .62, Sv < 2 ? 7 : 4, TEXT("qabiq"), .6);
		if (Sv >= 2)
			for (double T : { .35, .65, 1.0 }) Yarpaqla(P + D * L * T, D);
		if (Sv >= 3) return;
		const int32 N = Sv ? 4 : 3;
		for (int32 I = 0; I < N; I++) {
			FVector Y = (D + FVector(Rr(-.95, .95), Rr(-.95, .95), Rr(-.35, .6))).GetSafeNormal();
			const FVector E = P + D * L * Rr(.55, 1.0);
			if (((E + Y * L * .7 - Mk) / Ol).Size() > 1.08) Y = (Y + (Mk - E).GetSafeNormal() * .8).GetSafeNormal();
			Budaq(E, Y, L * Rr(.62, .80), Q0 * .55, Sv + 1);
		}
	};
	for (int32 I = 0; I < 5; I++) {
		const double A = I * 2 * UE_DOUBLE_PI / 5 + Rr(-.3, .3);
		Budaq(Bg - FVector(0, 0, Rr(0, 22)), FVector(FMath::Cos(A), FMath::Sin(A), Rr(.75, 1.3)).GetSafeNormal(), Rr(85, 115), 6.5, 0);
	}
	FMeshQur::FSecim S;
	S.bNazik = true;
	S.Forma = [](UBodySetup *B) {
		FKSphylElem E(13.f, 150.f);
		E.Center = FVector(0, 0, 70);
		B->AggGeom.SphylElems.Add(E);
		B->PhysMaterial = FizMat(EMat::Agac);
	};
	UE_LOG(LogTaktiki, Display, TEXT("agac%d: %d üçbucaq"), No, Q.Say());
	Q.Yaz(FString::Printf(TEXT("/Game/Model/agac%d"), No), Ozu, S);
}

/// Toqquşma forması: əyri gövdə boyunca kapsullar. L: mərkəz və radius
void GovdeForma(UBodySetup *B, const TArray<FVector4> &L) {
	for (int32 I = 0; I + 1 < L.Num(); I++) {
		const FVector P0(L[I]), P1(L[I + 1]);
		FKSphylElem E(float((L[I].W + L[I + 1].W) * .5 * .97), float((P1 - P0).Size()));
		E.Center = (P0 + P1) * .5;
		E.Rotation = FQuat::FindBetweenNormals(FVector::UpVector, (P1 - P0).GetSafeNormal()).Rotator();
		B->AggGeom.SphylElems.Add(E);
	}
	B->PhysMaterial = FizMat(EMat::Agac);
}
/// Meşə ağacı: bütöv gövdə, üç səviyyəli budaq, 25-30 min həndəsi yarpaq. Çətir ellipsoiddir: Mk mərkəzi, Ol yarımoxları (sm)
struct FAgacT { int32 No; double H, Alt; FVector Ol; double Q0; int32 Bud, Iki, Uc, Yrp; double Yb; double Dik; };
void Boyuk(const FAgacT &T) {
	FRandomStream R(T.No * 1319 + 77);
	auto Rr = [&](double A, double B) { return A + (B - A) * R.FRand(); };
	FMeshQur Q;
	const FName Gv = TEXT("qabiq2"), Yp = TEXT("yarpaq_y");
	const FVector Mk(0, 0, (T.Alt + T.H) * 50);
	auto Oz = [&](const FVector &P) { return ((P - Mk) / T.Ol).Size(); }; // 1: çətirin səthi
	auto Yarpaqla = [&](const FVector &P, const FVector &Yon) {
		for (int32 I = 0; I < T.Yrp; I++) {
			const FVector D = (Yon * .5 + FVector(Rr(-1, 1), Rr(-1, 1), Rr(-.7, .5))).GetSafeNormal(), K = P + FVector(Rr(-26, 26), Rr(-26, 26), Rr(-20, 20));
			const FVector Yan = FVector::CrossProduct(D, FVector(Rr(-.5, .5), Rr(-.5, .5), 1)).GetSafeNormal(), Ust = FVector::CrossProduct(Yan, D).GetSafeNormal();
			const double L = T.Yb * Rr(.75, 1.25), W = L * .30;
			const FVector Uc = K + D * L - Ust * L * .20, Or = K + D * L * .5;
			const FVector N = ((P - Mk) / T.Ol * .8 + FVector(0, 0, .50) + Ust * .45).GetSafeNormal(); // kölgələnmə çətir kimi
			const float C = float(FMath::Clamp(.30 + .75 * FMath::Pow(FMath::Min(Oz(P), 1.0), 1.5) + .15 * (P.Z - Mk.Z) / T.Ol.Z, .25, 1.05) * Rr(.82, 1.12));
			const FVector4f Rn(C, C, C, 1);
			Q.Ucbucaq({ K, Or - Yan * W, Uc }, { N, N, N }, { { .566, .835 }, { .525, .56 }, { .563, .33 } }, Yp, Rn);
			Q.Ucbucaq({ K, Or + Yan * W, Uc }, { N, N, N }, { { .566, .835 }, { .614, .56 }, { .563, .33 } }, Yp, Rn);
		}
	};
	// gövdə: kök hissəsi genişdir, yuxarı nazilir və əyilir
	const int32 N = 9;
	TArray<FVector> G;
	TArray<double> Qn;
	const double Tp = T.H * 100 * .90, Fa = R.FRand() * 6.28;
	for (int32 I = 0; I <= N; I++) {
		const double U = double(I) / N;
		G.Add(FVector(FMath::Sin(U * 3.1 + Fa) * 22 * U, FMath::Cos(U * 2.3 + Fa) * 20 * U, -25 + Tp * U));
		Qn.Add(T.Q0 * (FMath::Pow(1 - U, .8) * .94 + .06) * (I ? 1 : 1.45));
	}
	for (int32 I = 0; I < N; I++) Q.Silindr(G[I], G[I + 1], Qn[I], Qn[I + 1], 12, Gv, .9);
	auto Govdede = [&](double Z, double &Q_) { const double U = FMath::Clamp((Z + 25) / Tp, 0.0, .999) * N; const int32 I = int32(U); Q_ = FMath::Lerp(Qn[I], Qn[I + 1], U - I); return FMath::Lerp(G[I], G[I + 1], U - I); };
	for (int32 B = 0; B < T.Bud; B++) {
		const double U = (B + .5) / T.Bud, Z = FMath::Lerp(T.Alt * 100 * .92, T.H * 100 * .84, U), A = B * 2.39996 + Rr(-.3, .3), Yx = FMath::Lerp(T.Dik, 1.25, U * U);
		double Qg;
		FVector P = Govdede(Z, Qg), D = FVector(FMath::Cos(A) * FMath::Cos(Yx), FMath::Sin(A) * FMath::Cos(Yx), FMath::Sin(Yx));
		double L = 0; // çətirin kənarına qədər
		while (L < 900 && Oz(P + D * L) < .86) L += 20;
		L = FMath::Max(L, 60.0) * Rr(.85, 1.02);
		double Qb = FMath::Min(Qg * .62, 3.0 + L * .018);
		TArray<FVector> Xt = { P };
		const int32 Bl = 5;
		for (int32 I = 0; I < Bl; I++) { // budaq əvvəl yana, sonra yuxarı qalxır
			D = (D + FVector(Rr(-.16, .16), Rr(-.16, .16), Rr(-.02, .16))).GetSafeNormal();
			const FVector S = P + D * L / Bl;
			Q.Silindr(P, S, Qb, Qb * .74, 7, Gv, .6);
			P = S, Qb *= .74;
			Xt.Add(P);
		}
		for (int32 I = 0; I < T.Iki; I++) {
			const double V = FMath::Lerp(.28, 1.0, (I + Rr(0, .8)) / T.Iki) * Bl;
			const int32 K = FMath::Min(int32(V), Bl - 1);
			const FVector P0 = FMath::Lerp(Xt[K], Xt[K + 1], V - K), Ox = (Xt[K + 1] - Xt[K]).GetSafeNormal();
			FVector Y = (Ox * .55 + FVector(Rr(-1, 1), Rr(-1, 1), Rr(-.35, .75))).GetSafeNormal();
			const double L2 = Rr(.28, .45) * L + 30;
			if (Oz(P0 + Y * L2) > 1.02) Y = (Y + (Mk - P0).GetSafeNormal() * .9).GetSafeNormal();
			const FVector P1 = P0 + Y * L2;
			Q.Silindr(P0, P1, 1.9, .8, 5, Gv, .5);
			Yarpaqla(P1, Y);
			for (int32 J = 0; J < T.Uc; J++) {
				const FVector P2 = FMath::Lerp(P0, P1, Rr(.35, 1.0));
				const FVector Y2 = (Y * .5 + FVector(Rr(-1, 1), Rr(-1, 1), Rr(-.5, .6))).GetSafeNormal(), P3 = P2 + Y2 * Rr(35, 75);
				Q.Silindr(P2, P3, .8, .35, 3, Gv, .5);
				Yarpaqla(FMath::Lerp(P2, P3, .55), Y2);
				Yarpaqla(P3, Y2);
			}
		}
	}
	FMeshQur::FSecim S;
	S.bNazik = true;
	TArray<FVector4> Gx; // güllə yalnız gövdəyə dəyir: forma gövdənin əyrisi üzrə gedir
	for (int32 I = 0; I <= N && (I < 2 || G[I - 1].Z < T.Alt * 100 + 120); I++) Gx.Add(FVector4(G[I], I ? Qn[I] : T.Q0 * 1.05));
	S.Forma = [Gx](UBodySetup *B) { GovdeForma(B, Gx); };
	UE_LOG(LogTaktiki, Display, TEXT("palid%d: %d üçbucaq"), T.No, Q.Say());
	Q.Yaz(FString::Printf(TEXT("/Game/Model/palid%d"), T.No), Ozu, S);
}
/// xam/ph2/glb qovluğundakı skanlar (xam/tebiet.py hazırlayır)
void Tebiet(const TCHAR *Ad, TFunctionRef<FString(const FString &)> Mt, const FMeshQur::FSecim &S) {
	FGlb G;
	if (!G.Oxu(FPaths::ProjectDir() / FString::Printf(TEXT("../xam/ph2/glb/%s.glb"), Ad))) {
		UE_LOG(LogTaktiki, Error, TEXT("Model oxunmadı: %s"), Ad);
		return;
	}
	FMeshQur Q;
	for (const auto &N : G.Duyunler) G.Elave(Q, N, false);
	UE_LOG(LogTaktiki, Display, TEXT("%s: %d üçbucaq"), Ad, Q.Say());
	FMeshQur::FSecim Sc = S;
	if (FString(Ad).StartsWith(TEXT("kuknar"))) {
		for (const auto &N : G.Duyunler) UE_LOG(LogTaktiki, Display, TEXT("%s düyün: %s"), Ad, *N.Ad);
		const TArray<FVector4> Gx = Q.Ox(100, 600, [](FName N) { return !N.ToString().EndsWith(TEXT("twigs")); });
		for (const FVector4 &X : Gx) UE_LOG(LogTaktiki, Display, TEXT("%s gövdə: %s"), Ad, *X.ToString());
		if (Gx.Num() > 2) Sc.Forma = [Gx](UBodySetup *B) { GovdeForma(B, Gx); };
	}
	Q.Yaz(FString(TEXT("/Game/Model/")) + Ad, [&](FName N) { return Mat(Mt(N.ToString())); }, Sc);
}
void TebietHamisi() {
	FMeshQur::FSecim S;
	S.bNazik = true;
	S.Forma = [](UBodySetup *B) {
		FKSphylElem E(12.f, 640.f);
		E.Center = FVector(0, 0, 320);
		B->AggGeom.SphylElems.Add(E);
		B->PhysMaterial = FizMat(EMat::Agac);
	};
	for (int32 I = 0; I < 3; I++) Tebiet(*FString::Printf(TEXT("kuknar%d"), I), [](const FString &N) { return FString(N.EndsWith(TEXT("twigs")) ? TEXT("kuknar_t") : TEXT("kuknar_g")); }, S);
	FMeshQur::FSecim K;
	K.bNazik = true;
	K.bToqqusma = false;
	for (int32 I = 0; I < 5; I++) Tebiet(*FString::Printf(TEXT("kolb%d"), I), [](const FString &) { return FString(TEXT("kolb")); }, K);
	FMeshQur::FSecim D;
	for (int32 I = 0; I < 4; I++) Tebiet(*FString::Printf(TEXT("qaya%d"), I), [I](const FString &) { return FString::Printf(TEXT("qaya%d"), I); }, D);
	for (int32 I = 0; I < 7; I++) Tebiet(*FString::Printf(TEXT("dasb%d"), I), [](const FString &) { return FString(TEXT("dasb")); }, D);
	Tebiet(TEXT("kutuk2"), [](const FString &) { return FString(TEXT("kutuk2")); }, D);
	D.bToqqusma = false;
	for (int32 I = 0; I < 3; I++) Tebiet(*FString::Printf(TEXT("cirpi%d"), I), [](const FString &) { return FString(TEXT("cirpi")); }, D);
	// palıd, vələs, cavan ağac, qovaq
	Boyuk({ 0, 12.5, 2.9, FVector(420, 420, 480), 24, 15, 7, 5, 14, 19, .25 });
	Boyuk({ 1, 11.0, 2.3, FVector(360, 340, 430), 19, 14, 7, 5, 14, 18, .45 });
	Boyuk({ 2, 7.6, 1.5, FVector(230, 230, 300), 11, 11, 6, 4, 13, 16, .55 });
	Boyuk({ 3, 16.0, 1.6, FVector(165, 165, 720), 17, 24, 6, 4, 12, 15, 1.05 });
}

/// Ot topası: hər yarpaq üç hissəli əyilmiş zolaqdır. Rəng kanalları: r hündürlük, g yarpağın qurusu, b parlaqlıq
void Cemen(int32 No, int32 Say, double R0, double H0, double H1) {
	FRandomStream R(No * 131 + 7);
	auto Rr = [&](double A, double B) { return A + (B - A) * R.FRand(); };
	FMeshQur Q;
	for (int32 I = 0; I < Say; I++) {
		const double A = R.FRand() * 2 * UE_DOUBLE_PI, D = R0 * FMath::Sqrt(R.FRand()), H = Rr(H0, H1) * (1 - .35 * D / R0), En = Rr(.45, .95), Dn = A + Rr(-1.2, 1.2), Eg = Rr(.25, .75) * H;
		const FVector K(FMath::Cos(A) * D, FMath::Sin(A) * D, -1), Yon(FMath::Cos(Dn), FMath::Sin(Dn), 0), Yan(-Yon.Y, Yon.X, 0);
		const float Qr = float(R.FRand()), Pr = float(R.FRand());
		FVector P[4], N[4];
		for (int32 J = 0; J < 4; J++) {
			const double T = J / 3.0;
			P[J] = K + FVector(0, 0, H * T * (1 - .22 * T)) + Yon * Eg * T * T;
			N[J] = (FVector(0, 0, .8) + Yon * (.45 - .5 * T)).GetSafeNormal();
		}
		auto Rn = [&](double T) { return FVector4f(float(T), Qr, Pr, 1); };
		for (int32 J = 0; J < 3; J++) {
			const double E0 = En * (1 - .30 * J), E1 = En * (1 - .30 * (J + 1));
			const FVector A0 = P[J] - Yan * E0, B0 = P[J] + Yan * E0, A1 = P[J + 1] - Yan * E1, B1 = P[J + 1] + Yan * E1;
			const FVector2D U[3] = { { 0, 0 }, { 1, 0 }, { 0, 1 } };
			const double Or = (J + .5) / 3;
			Q.Ucbucaq({ A0, B0, J < 2 ? A1 : P[3] }, { N[J], N[J], N[J + 1] }, U, TEXT("M_Cemen"), Rn(Or));
			if (J < 2) Q.Ucbucaq({ B0, B1, A1 }, { N[J], N[J + 1], N[J + 1] }, U, TEXT("M_Cemen"), Rn(Or + .15));
		}
	}
	FMeshQur::FSecim S;
	S.bToqqusma = false;
	S.bNazik = true;
	Q.Yaz(FString::Printf(TEXT("/Game/Model/cemen%d"), No), Ozu, S);
}

/// Silah: hər hərəkətli hissə ayrıca mesh (öz düyününün yerində)
void Silah(const TCHAR *Ad) {
	FGlb G;
	if (!G.Oxu(Menbe / FString::Printf(TEXT("model/silah/%s.glb"), Ad))) {
		UE_LOG(LogTaktiki, Error, TEXT("Silah oxunmadı: %s"), Ad);
		return;
	}
	FMeshQur::FSecim S;
	S.bNanite = false; // optikanın şüşəsi şəffafdır
	S.bToqqusma = false;
	for (const auto &N : G.Duyunler) {
		if (N.Mesh < 0 || N.Ad == TEXT("cekic") || N.Ad == TEXT("optika")) continue;
		FMeshQur Q;
		G.Elave(Q, N, N.Ad == TEXT("govde"));
		if (N.Ad == TEXT("govde")) // ayrıca hərəkət etməyən hissələr gövdəyə qatılır
			for (const auto &X : G.Duyunler)
				if (X.Mesh >= 0 && (X.Ad == TEXT("cekic") || X.Ad == TEXT("optika"))) G.Elave(Q, X, true);
		FString Hs = N.Ad; // gilz düyünlərinin adı faylda nömrəlidir
		if (Hs.StartsWith(TEXT("gilz"))) Hs = TEXT("gilz");
		Q.Yaz(FString::Printf(TEXT("/Game/Silah/%s_%s"), Ad, *Hs), [](FName M) { return Mat(TEXT("S_") + M.ToString()); }, S);
	}
}

/// GLB-nin hər primitivinə ad verir: əsgər modelində material yoxdur, hissələr isə ayrı qalmalıdır
FString AdliNusxe(const FString &Fayl, const TArray<FString> &Adlar) {
	TArray<uint8> F;
	if (!FFileHelper::LoadFileToArray(F, *Fayl)) return FString();
	const uint32 Jn = *reinterpret_cast<const uint32 *>(F.GetData() + 12);
	const FUTF8ToTCHAR T(reinterpret_cast<const ANSICHAR *>(F.GetData() + 20), Jn);
	TSharedPtr<FJsonObject> J;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(FString::ConstructFromPtrSize(T.Get(), T.Length())), J) || !J) return FString();
	TArray<TSharedPtr<FJsonValue>> M;
	for (const FString &A : Adlar) {
		const auto O = MakeShared<FJsonObject>();
		O->SetStringField(TEXT("name"), A);
		M.Add(MakeShared<FJsonValueObject>(O));
	}
	J->SetArrayField(TEXT("materials"), M);
	int32 I = 0;
	for (const auto &V : J->GetArrayField(TEXT("meshes")))
		for (const auto &P : V->AsObject()->GetArrayField(TEXT("primitives"))) P->AsObject()->SetNumberField(TEXT("material"), FMath::Min(I++, Adlar.Num() - 1));
	FString Y;
	FJsonSerializer::Serialize(J.ToSharedRef(), TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Y));
	FTCHARToUTF8 U(*Y);
	TArray<uint8> Js(reinterpret_cast<const uint8 *>(U.Get()), U.Length());
	while (Js.Num() % 4) Js.Add(' ');
	TArray<uint8> C;
	auto U32 = [&](uint32 X) { C.Append(reinterpret_cast<const uint8 *>(&X), 4); };
	const int32 Qalan = F.Num() - int32(20 + Jn);
	U32(0x46546C67);
	U32(2);
	U32(uint32(20 + Js.Num() + Qalan));
	U32(uint32(Js.Num()));
	U32(0x4E4F534A);
	C.Append(Js);
	C.Append(F.GetData() + 20 + Jn, Qalan);
	const FString Yol = FPaths::ConvertRelativePathToFull(FPaths::ProjectIntermediateDir() / TEXT("Glb") / FPaths::GetCleanFilename(Fayl));
	return FFileHelper::SaveArrayToFile(C, *Yol) ? Yol : FString();
}

/// Skeletli model. Sk verilibsə həmin skeletə bağlanır və animasiya alınmır
USkeletalMesh *Skeletli(const TCHAR *Ad, const TArray<FString> &Hisse, USkeleton *Sk) {
	const FString Yol = AdliNusxe(Menbe / FString::Printf(TEXT("model/esger/%s.glb"), Ad), Hisse);
	if (Yol.IsEmpty()) {
		UE_LOG(LogTaktiki, Error, TEXT("Əsgər modeli oxunmadı: %s"), Ad);
		return nullptr;
	}
	auto *P = NewObject<UInterchangeGenericAssetsPipeline>(GetTransientPackage());
	P->bUseSourceNameForAsset = true;
	P->CommonMeshesProperties->bRecomputeNormals = false;
	P->CommonMeshesProperties->bKeepSectionsSeparate = true;
	P->CommonMeshesProperties->bUseFullPrecisionUVs = true;
	P->CommonSkeletalMeshesAndAnimationsProperties->Skeleton = Sk;
	P->MeshPipeline->bCreatePhysicsAsset = false;
	P->MeshPipeline->bImportMorphTargets = false;
	P->AnimationPipeline->bImportAnimations = Sk == nullptr;
	P->MaterialPipeline->bImportMaterials = false;
	P->MaterialPipeline->TexturePipeline->bImportTextures = false;
	UInterchangeManager &M = UInterchangeManager::GetInterchangeManager();
	FImportAssetParameters Pr;
	Pr.bIsAutomated = true;
	Pr.bReplaceExisting = true;
	auto *St = NewObject<UInterchangePipelineStackOverride>(GetTransientPackage());
	St->AddPipeline(P);
	Pr.OverridePipelines = St->OverridePipelines;
	TArray<UObject *> Cix;
	const bool b = M.ImportAsset(TEXT("/Game/Esger"), UInterchangeManager::CreateSourceData(Yol), Pr, Cix);
	USkeletalMesh *Sm = nullptr;
	for (UObject *O : Cix) {
		if (!O) continue;
		UE_LOG(LogTaktiki, Display, TEXT("idxal %s: %s (%s)"), Ad, *O->GetPathName(), *O->GetClass()->GetName());
		if (auto *X = Cast<USkeletalMesh>(O)) Sm = X;
	}
	if (!b || !Sm) {
		UE_LOG(LogTaktiki, Error, TEXT("Əsgər idxal olunmadı: %s"), Ad);
		return nullptr;
	}
	TArray<FSkeletalMaterial> Mt = Sm->GetMaterials();
	for (int32 I = 0; I < Mt.Num(); I++) {
		FString N = Mt[I].ImportedMaterialSlotName.ToString();
		UE_LOG(LogTaktiki, Display, TEXT("   yuva %d: %s"), I, *N);
		Mt[I].MaterialInterface = Mat(N == TEXT("qara") ? N : (N.StartsWith(TEXT("m0")) ? N : FString::Printf(TEXT("%s_%s"), Ad, *N)));
	}
	Sm->SetMaterials(Mt);
	Sm->PostEditChange();
	for (UObject *O : Cix)
		if (O && O->IsAsset()) Yazici::Saxla(O);
	return Sm;
}
} // namespace

UStaticMesh *Model(const FString &Ad) {
	auto *M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Model/%s.%s"), *Ad, *Ad));
	if (!M) UE_LOG(LogTaktiki, Error, TEXT("Model yoxdur: %s"), *Ad);
	return M;
}

void Bayraq() { // 12 m-lik dirək və 1:2 ölçülü parça (+x tərəfə açılır, kənarı dirəkdədir)
	FMeshQur D;
	D.Silindr(FVector(0, 0, -5), FVector(0, 0, 1180), 6.5, 3.6, 20, TEXT("S_direk"));
	D.Silindr(FVector(0, 0, 0), FVector(0, 0, 14), 16, 14, 20, TEXT("S_direk"));
	for (int32 I = 0; I < 6; I++) { // başındakı kürə
		auto K = [](double A) { return FVector2D(9 * FMath::Cos(A), 1186 + 9 * FMath::Sin(A)); };
		const FVector2D A = K(-UE_DOUBLE_HALF_PI + UE_DOUBLE_PI * I / 6), B = K(-UE_DOUBLE_HALF_PI + UE_DOUBLE_PI * (I + 1) / 6);
		D.Silindr(FVector(0, 0, A.Y), FVector(0, 0, B.Y), FMath::Max(A.X, .2), FMath::Max(B.X, .2), 16, TEXT("S_mis"));
	}
	for (int32 I = 0; I < 2; I++) D.Tir(FVector(7.5 - I, 2 - I * 4, 110), FVector(5, 1 - I * 2, 1170), .8, TEXT("qum")); // kəndir
	D.Qutu(FVector(7, 0, 112), FVector(3, 12, 3), TEXT("S_mis"));
	D.Yaz(TEXT("/Game/Model/bayraq_direk"), Ozu);
	FMeshQur Q;
	const int32 E = 48, B = 20;
	const double Uz = 340, Hn = 170;
	const FVector N[3] = { FVector::RightVector, FVector::RightVector, FVector::RightVector };
	for (int32 I = 0; I < E; I++)
		for (int32 J = 0; J < B; J++) {
			auto V = [&](int32 X, int32 Z) { return FVector(Uz * X / E, 0, Hn * Z / B); };
			auto U = [&](int32 X, int32 Z) { return FVector2D(double(X) / E, 1 - double(Z) / B); };
			Q.Ucbucaq({ V(I, J), V(I + 1, J), V(I + 1, J + 1) }, N, { U(I, J), U(I + 1, J), U(I + 1, J + 1) }, TEXT("M_Bayraq"));
			Q.Ucbucaq({ V(I, J), V(I + 1, J + 1), V(I, J + 1) }, N, { U(I, J), U(I + 1, J + 1), U(I, J + 1) }, TEXT("M_Bayraq"));
		}
	FMeshQur::FSecim S;
	S.bNanite = false;
	S.bToqqusma = false;
	Q.Yaz(TEXT("/Game/Model/bayraq"), Ozu, S);
}
void Tebiet() { TebietHamisi(); }
void Modeller() {
	for (const TCHAR *A : { TEXT("qutu_taxta"), TEXT("qutu_herbi"), TEXT("kotuk"), TEXT("celek"), TEXT("kanistr"), TEXT("patron_qutusu"), TEXT("beton_mane"), TEXT("das0") }) Esya(A, A);
	for (int32 I = 0; I < 5; I++) Esya(*FString::Printf(TEXT("ot%d"), I), TEXT("ot"), false);
	for (int32 I = 0; I < 3; I++) Esya(*FString::Printf(TEXT("kol%d"), I), TEXT("kol"), false);
	for (int32 I = 0; I < 2; I++) Esya(*FString::Printf(TEXT("qiji%d"), I), TEXT("qiji"), false);
	Agac(0);
	Agac(1);
	Cemen(0, 80, 44, 14, 34);
	Cemen(1, 64, 36, 24, 58);
	Cemen(2, 90, 55, 9, 23);
	Bayraq();
	TebietHamisi();
	{ // yük maşını: güllə üçün ayrıca qutular xəritədə qoyulur
		FGlb G;
		if (G.Oxu(Menbe / TEXT("model/esya/masin.glb"))) {
			FMeshQur Q;
			for (const auto &N : G.Duyunler) G.Elave(Q, N, true);
			FMeshQur::FSecim S;
			S.bNanite = false;
			S.bToqqusma = false;
			Q.Yaz(TEXT("/Game/Model/masin"), Ozu, S);
		}
	}
	{
		FMeshQur Q;
		Q.Kise(FVector::ZeroVector, FVector(62, 30, 20.5), 0, TEXT("qum"));
		FMeshQur::FSecim S;
		S.bToqqusma = false;
		Q.Yaz(TEXT("/Game/Model/kise"), Ozu, S);
	}
	{ // hissəcik və güllə izi üçün vahid lövhə (100x100 sm, X-ə baxır)
		FMeshQur Q;
		const FVector P[4] = { { 0, -50, 50 }, { 0, 50, 50 }, { 0, 50, -50 }, { 0, -50, -50 } }, N[3] = { FVector::ForwardVector, FVector::ForwardVector, FVector::ForwardVector };
		Q.Ucbucaq({ P[0], P[1], P[2] }, N, { { 0, 0 }, { 1, 0 }, { 1, 1 } }, TEXT("izli"));
		Q.Ucbucaq({ P[0], P[2], P[3] }, N, { { 0, 0 }, { 1, 1 }, { 0, 1 } }, TEXT("izli"));
		FMeshQur::FSecim S;
		S.bNanite = false;
		S.bToqqusma = false;
		Q.Yaz(TEXT("/Game/Model/lovhe"), Ozu, S);
		FMeshQur C;
		C.Silindr(FVector(-50, 0, 0), FVector(50, 0, 0), 50, 50, 8, TEXT("izli"));
		C.Yaz(TEXT("/Game/Model/cubuq"), Ozu, S);
	}
	{ // yağış: kameranı əhatə edən 16x16x12 m qutuda damcı zolaqları. Yerləşmə təpədə, künc uv-dədir
		FMeshQur Q;
		FRandomStream R(5);
		const FVector N[3] = { FVector::UpVector, FVector::UpVector, FVector::UpVector };
		for (int32 I = 0; I < 3200; I++) {
			const FVector P(R.FRandRange(-800, 800), R.FRandRange(-800, 800), R.FRandRange(-600, 600));
			const FVector K[4] = { P, P + FVector(1, 0, 0), P + FVector(1, 1, 0), P + FVector(0, 1, 0) };
			Q.Ucbucaq({ K[0], K[1], K[2] }, N, { { 0, 0 }, { 1, 0 }, { 1, 1 } }, TEXT("M_Yagis"));
			Q.Ucbucaq({ K[0], K[2], K[3] }, N, { { 0, 0 }, { 1, 1 }, { 0, 1 } }, TEXT("M_Yagis"));
		}
		FMeshQur::FSecim S;
		S.bNanite = false;
		S.bToqqusma = false;
		Q.Yaz(TEXT("/Game/Model/yagis"), Ozu, S);
	}
	{ // göy kürəsi
		FMeshQur Q;
		const int32 E = 48, B = 24;
		auto V = [&](int32 I, int32 J) { const double A = 2 * UE_DOUBLE_PI * I / E, F = UE_DOUBLE_PI * J / B; return FVector(FMath::Sin(F) * FMath::Cos(A), FMath::Sin(F) * FMath::Sin(A), FMath::Cos(F)); };
		for (int32 J = 0; J < B; J++)
			for (int32 I = 0; I < E; I++) {
				const FVector a = V(I, J), b = V(I + 1, J), c = V(I + 1, J + 1), d = V(I, J + 1);
				const FVector2D U[3] = { { 0, 0 }, { 1, 0 }, { 0, 1 } };
				if (J > 0) Q.Ucbucaq({ a * 100, b * 100, c * 100 }, { -a, -b, -c }, U, TEXT("M_Goy"));
				if (J < B - 1) Q.Ucbucaq({ a * 100, c * 100, d * 100 }, { -a, -c, -d }, U, TEXT("M_Goy"));
			}
		FMeshQur::FSecim S;
		S.bNanite = false;
		S.bToqqusma = false;
		Q.Yaz(TEXT("/Game/Model/goy"), Ozu, S);
	}
	{ // lampa: çərçivə və işıq saçan şüşə, işıq -Z-ə
		FMeshQur Q;
		Q.Qutu(FVector(0, 0, 4), FVector(30, 30, 8), TEXT("qara"), 1);
		Q.Qutu(FVector(0, 0, -.8), FVector(24, 24, 2.4), TEXT("lampa"), .4);
		FMeshQur::FSecim S;
		S.bNanite = false;
		Q.Yaz(TEXT("/Game/Model/lampa"), Ozu, S);
	}
	for (const TCHAR *A : { TEXT("m4"), TEXT("akm"), TEXT("m110"), TEXT("awm"), TEXT("mosin"), TEXT("tapanca"), TEXT("p556"), TEXT("p762x39"), TEXT("p762x51"), TEXT("p338"), TEXT("p9") }) Silah(A);
	// qumbaralar: kürə gövdə, qapaq, qol. Tüstü qumbarası silindrdir
	for (int32 T = 0; T < 2; T++) {
		FMeshQur Q;
		const FName Gv = T ? TEXT("tustu_q") : TEXT("qumbara_q");
		if (T) {
			Q.Silindr(FVector(0, 0, -5.5), FVector(0, 0, 5.5), 2.9, 2.9, 14, Gv);
		} else {
			constexpr int32 N = 7;
			for (int32 I = 0; I < N; I++) {
				const double A0 = UE_DOUBLE_PI * I / N, A1 = UE_DOUBLE_PI * (I + 1) / N;
				Q.Silindr(FVector(0, 0, -FMath::Cos(A0) * 3.3), FVector(0, 0, -FMath::Cos(A1) * 3.3), FMath::Max(FMath::Sin(A0) * 3.2, .02), FMath::Max(FMath::Sin(A1) * 3.2, .02), 14, Gv);
			}
		}
		const double Z = T ? 5.5 : 3.1;
		Q.Silindr(FVector(0, 0, Z), FVector(0, 0, Z + 2), 1.2, .9, 10, TEXT("sasi"));
		Q.Qutu(FVector(1.5, 0, Z - .6), FVector(.5, 1.2, 5.4), TEXT("sasi"));
		FMeshQur::FSecim S;
		S.bNanite = S.bToqqusma = false;
		Q.Yaz(T ? TEXT("/Game/Model/qumbara_t") : TEXT("/Game/Model/qumbara"), Ozu, S);
	}
	{ // səsboğucu: lülənin ucuna taxılır, ox boyu -Y (Godot -z)
		FMeshQur Q;
		Q.Silindr(FVector(0, 0, 0), FVector(0, -17, 0), 1.9, 1.9, 20, TEXT("S_metal"));
		for (double Y : { -.6, -16.4 }) Q.Silindr(FVector(0, Y + .6, 0), FVector(0, Y - .6, 0), 2.05, 2.05, 20, TEXT("S_metal_k"));
		FMeshQur::FSecim S;
		S.bNanite = S.bToqqusma = false;
		Q.Yaz(TEXT("/Game/Model/susdurucu"), Ozu, S);
	}
	{ // sənəd çantası
		FMeshQur Q;
		Q.Qutu(FVector(0, 0, 15), FVector(42, 11, 30), TEXT("sened_q"));
		Q.Qutu(FVector(0, 0, 32.5), FVector(12, 2, 3), TEXT("qara"));
		for (int32 I = -1; I <= 1; I += 2) Q.Qutu(FVector(I * 11, 5.8, 21), FVector(3, .8, 6), TEXT("S_mis"));
		Q.Qutu(FVector(0, 0, 22), FVector(42.4, 11.5, .8), TEXT("qara"));
		FMeshQur::FSecim S;
		S.bNanite = false;
		Q.Yaz(TEXT("/Game/Model/sened"), Ozu, S);
	}
	{ // partlayıcı yük: iki paket, lent, qəbuledici və işıq
		FMeshQur Q;
		for (int32 I = 0; I < 2; I++) Q.Qutu(FVector(0, I ? 4.2 : -4.2, 2.6), FVector(24, 8, 5.2), TEXT("yuk_q"));
		for (int32 I = -1; I <= 1; I += 2) Q.Qutu(FVector(I * 7, 0, 2.7), FVector(2.4, 17, 5.8), TEXT("qara"));
		Q.Qutu(FVector(0, 0, 6.2), FVector(9, 6, 2), TEXT("sasi"));
		Q.Qutu(FVector(2.6, 0, 7.5), FVector(1, 1, .6), TEXT("gosterici"));
		FMeshQur::FSecim S;
		S.bNanite = S.bToqqusma = false;
		Q.Yaz(TEXT("/Game/Model/yuk"), Ozu, S);
	}
	{ // kəşfiyyat dronu: gövdə, dörd qol, mühərriklər, kamera, asqıda iki qumbara. Ön +X
		FMeshQur Q;
		Q.Qutu(FVector(0, 0, 0), FVector(21, 9.5, 6.4), TEXT("S_boz"), 1.6);
		Q.Qutu(FVector(-1, 0, 3.6), FVector(13, 7.4, 2.4), TEXT("qara"), .8);
		Q.Qutu(FVector(6.5, 0, 3.9), FVector(1.6, 1.6, .7), TEXT("gosterici"), .1);
		for (int32 I = 0; I < 4; I++) {
			const double Sx = I < 2 ? 1 : -1, Sy = I % 2 ? 1 : -1;
			const FVector U(Sx * 15.5, Sy * 17, 2.2);
			Q.Tir(FVector(Sx * 7, Sy * 3.6, 1), U, 1.5, TEXT("S_boz"));
			Q.Silindr(U - FVector(0, 0, 1.6), U + FVector(0, 0, 2.2), 1.9, 1.7, 14, TEXT("qara"));
			Q.Tir(U - FVector(0, 0, 1), U + FVector(Sx * 1.2, Sy * 1.2, -8.5), .8, TEXT("qara"));
		}
		Q.Qutu(FVector(11.5, 0, -2.4), FVector(4.4, 4.8, 4.4), TEXT("qara"), .9); // kamera
		Q.Silindr(FVector(13.5, 0, -2.4), FVector(14.6, 0, -2.4), 1.5, 1.3, 14, TEXT("fara"));
		for (int32 I = -1; I <= 1; I += 2) Q.Silindr(FVector(-1, I * 2.6, -4.6), FVector(-1, I * 2.6, -3), .7, .7, 8, TEXT("sasi"));
		FMeshQur::FSecim S;
		S.bNanite = S.bToqqusma = false;
		Q.Yaz(TEXT("/Game/Model/dron"), Ozu, S);
		FMeshQur P; // fırlanan pər: bulanıq dairə və iki qanad
		P.Silindr(FVector(0, 0, 0), FVector(0, 0, .15), 11.5, 11.5, 28, TEXT("per"));
		for (int32 I = -1; I <= 1; I += 2) P.Qutu(FVector(I * 5.6, 0, .1), FVector(10.6, 1.3, .3), TEXT("qara"), .1);
		P.Yaz(TEXT("/Game/Model/dron_per"), Ozu, S);
	}
	{ // silahın yanındakı lazer qutusu: iki linza, düymə, bərkitmə. Ön -Y (Godot -z)
		FMeshQur Q;
		Q.Qutu(FVector(0, 0, 0), FVector(2.6, 7.4, 3.2), TEXT("S_tan"), .35);
		Q.Qutu(FVector(-1.5, .6, 0), FVector(.9, 4.6, 2.2), TEXT("qara"), .15);
		for (int32 I = -1; I <= 1; I += 2) Q.Silindr(FVector(.2, -3.4, I * .78), FVector(.2, -4.0, I * .78), .58, .54, 12, TEXT("qara"));
		Q.Silindr(FVector(.2, -3.98, .78), FVector(.2, -4.03, .78), .36, .36, 10, TEXT("gosterici"));
		Q.Silindr(FVector(.2, -3.98, -.78), FVector(.2, -4.03, -.78), .40, .40, 10, TEXT("fara"));
		Q.Silindr(FVector(.3, 1.4, 1.5), FVector(.3, 1.4, 1.95), .55, .55, 10, TEXT("qara"));
		FMeshQur::FSecim S;
		S.bNanite = S.bToqqusma = false;
		Q.Yaz(TEXT("/Game/Model/lazer_qutu"), Ozu, S);
	}
	{ // paraşütlü işıq raketi: yanan şam və günbəz
		FMeshQur Q;
		Q.Silindr(FVector(0, 0, -6), FVector(0, 0, 6), 2.4, 2.4, 12, TEXT("qara"));
		Q.Silindr(FVector(0, 0, -11), FVector(0, 0, -6), 4.5, 2.6, 12, TEXT("isiq_r"));
		constexpr int32 N = 10;
		for (int32 I = 0; I < N; I++) {
			const double A = 2 * UE_DOUBLE_PI * I / N;
			Q.Tir(FVector(0, 0, 6), FVector(FMath::Cos(A) * 42, FMath::Sin(A) * 42, 105), .25, TEXT("qara"));
		}
		for (int32 I = 0; I < 4; I++) Q.Silindr(FVector(0, 0, 105 + 20 * FMath::Sin(I * .39)), FVector(0, 0, 105 + 20 * FMath::Sin((I + 1) * .39)), 42 * FMath::Cos(I * .39), FMath::Max(42 * FMath::Cos((I + 1) * .39), .5), 20, TEXT("tavan"));
		FMeshQur::FSecim S;
		S.bNanite = S.bToqqusma = false;
		Q.Yaz(TEXT("/Game/Model/isiq_raketi"), Ozu, S);
	}
}

bool Esgerler() {
	const TArray<FString> H = { TEXT("body"), TEXT("head"), TEXT("helmet"), TEXT("equipment"), TEXT("qara") };
	USkeletalMesh *M = Skeletli(TEXT("m01"), H, nullptr);
	if (!M) return false;
	USkeleton *Sk = M->GetSkeleton();
	return Skeletli(TEXT("m03"), H, Sk) && Skeletli(TEXT("m04"), H, Sk) && Skeletli(TEXT("qollar"), { TEXT("m01_body_dost") }, Sk);
}

namespace {
/// Dövrlənən fon səsi: WAV kimi yazılır. Uclar üst-üstə qatılır ki, tikiş eşidilməsin
FString Sintez(const TCHAR *Ad, double San, double Guc, TFunctionRef<double(double T, FRandomStream &R)> F, bool bDovr = true) {
	const int32 Hz = 44100, N = int32(San * Hz), Uc = bDovr ? Hz / 2 : 0;
	FRandomStream R(GetTypeHash(FString(Ad)));
	TArray<double> X;
	double En = 1e-6;
	for (int32 I = 0; I < N + Uc; I++) X.Add(F(double(I) / Hz, R));
	TArray<int16> P;
	for (int32 I = 0; I < N; I++) {
		const double K = I < Uc ? FMath::Sqrt(double(I) / Uc) : 1, Y = I < Uc ? X[I] * K + X[N + I] * FMath::Sqrt(1 - double(I) / Uc) : X[I];
		X[I] = Y;
		En = FMath::Max(En, FMath::Abs(Y));
	}
	for (int32 I = 0; I < N; I++) P.Add(int16(FMath::Clamp(X[I] / En * Guc, -1.0, 1.0) * 32000));
	TArray<uint8> W;
	auto U32 = [&](uint32 V) { W.Append(reinterpret_cast<const uint8 *>(&V), 4); };
	auto U16 = [&](uint16 V) { W.Append(reinterpret_cast<const uint8 *>(&V), 2); };
	const uint32 B = P.Num() * 2;
	U32(0x46464952), U32(36 + B), U32(0x45564157), U32(0x20746d66), U32(16), U16(1), U16(1), U32(Hz), U32(Hz * 2), U16(2), U16(16), U32(0x61746164), U32(B);
	W.Append(reinterpret_cast<const uint8 *>(P.GetData()), B);
	const FString Yol = FPaths::ConvertRelativePathToFull(FPaths::ProjectIntermediateDir() / TEXT("Ses") / Ad + TEXT(".wav"));
	return FFileHelper::SaveArrayToFile(W, *Yol) ? Yol : FString();
}
/// Bir qütblü aşağı tezlik süzgəci
struct FSuz {
	double Y = 0, K;
	explicit FSuz(double Hz) : K(1 - FMath::Exp(-2 * UE_DOUBLE_PI * Hz / 44100)) {}
	double operator()(double X) { return Y += (X - Y) * K; }
};
TArray<FString> Sintezler() {
	TArray<FString> L;
	{ // yağış: xışıltı və seyrək iri damcılar
		FSuz A(6500), B(700), C(2600);
		double Dm = 0;
		L.Add(Sintez(TEXT("yagis"), 9, .55, [&](double T, FRandomStream &R) {
			const double N = R.FRandRange(-1, 1), Y = A(N) - B(N);
			if (R.FRand() < .0022) Dm = R.FRandRange(.3f, 1.f);
			Dm *= .9965;
			return Y * (.8 + .12 * FMath::Sin(T * 1.9) + .08 * FMath::Sin(T * 5.3)) + C(R.FRandRange(-1, 1)) * Dm * .9;
		}));
	}
	{ // dağ çayı: dərin uğultu və şırıltı
		FSuz A(420), B(70), C(2100), D(500), E(2.2), G(3.7);
		L.Add(Sintez(TEXT("cay"), 11, .55, [&](double, FRandomStream &R) {
			const double N = R.FRandRange(-1, 1), M = R.FRandRange(-1, 1);
			return (A(N) - B(N)) * (1.6 + 40 * E(R.FRandRange(-1, 1))) + (C(M) - D(M)) * (.55 + 30 * G(R.FRandRange(-1, 1)));
		}));
	}
	{ // külək
		FSuz A(300), B(60), E(.35), G(.8);
		L.Add(Sintez(TEXT("kulek"), 14, .5, [&](double, FRandomStream &R) {
			const double N = R.FRandRange(-1, 1);
			return (A(N) - B(N)) * FMath::Max(.15, .5 + 70 * E(R.FRandRange(-1, 1)) + 25 * G(R.FRandRange(-1, 1)));
		}));
	}
	{ // altı silindrli dizel
		FSuz A(900), B(130), C(2400);
		double Fz = 0;
		L.Add(Sintez(TEXT("muherrik"), 6, .7, [&](double T, FRandomStream &R) {
			static const double Gc[6] = { 1, .82, .94, .76, 1.05, .88 };
			Fz += (62 + 1.3 * FMath::Sin(T * 2.1) + .8 * FMath::Sin(T * 5.7)) / 44100;
			const double U = FMath::Frac(Fz), P = FMath::Exp(-U * 7) * FMath::Sin(U * 9) * Gc[int32(Fz) % 6];
			const double N = R.FRandRange(-1, 1);
			return A(P) * 1.6 + B(P) * 2.2 + C(N) * (.05 + .10 * FMath::Exp(-U * 5)) + .10 * FMath::Sin(Fz * 2 * UE_DOUBLE_PI * .5);
		}));
	}
	for (int32 V = 0; V < 2; V++) { // 40 mm qumbaraatan: boğuq "tuk"
		FSuz A(900), B(240), C(5200);
		double Fz = 0;
		L.Add(Sintez(*FString::Printf(TEXT("qumbaraatan_y%d"), V + 1), .7, .92, [&](double T, FRandomStream &R) {
			const double N = R.FRandRange(-1, 1);
			Fz += (62 + 95 * FMath::Exp(-T * 38)) * (1 + .05 * V) / 44100;
			return FMath::Min(T / .0008, 1.0) * (1.5 * FMath::Sin(Fz * 2 * UE_DOUBLE_PI) * FMath::Exp(-T * 13) + A(N) * 2.6 * FMath::Exp(-T * 34) + B(N) * 3.0 * FMath::Exp(-T * 9) + (T > .05 ? C(N) * .10 * FMath::Exp(-(T - .05) * 60) * FMath::Sin(T * 15200) : 0));
		}, false));
	}
	for (int32 V = 0; V < 2; V++) { // raket: partlayıcı start, sonra uzaqlaşan fışıltı
		FSuz A(2400), B(160), C(5200), D(700), E(8);
		double Fz = 0;
		L.Add(Sintez(*FString::Printf(TEXT("raket_y%d"), V + 1), 2.6, .96, [&](double T, FRandomStream &R) {
			const double N = R.FRandRange(-1, 1), M = R.FRandRange(-1, 1);
			Fz += (46 + 60 * FMath::Exp(-T * 20)) / 44100;
			const double Mt = T < .09 ? 0 : FMath::Min((T - .09) / .05, 1.0) * FMath::Exp(-(T - .09) * (1.9 + .2 * V));
			return FMath::Min(T / .0006, 1.0) * (A(N) * 3.2 * FMath::Exp(-T * 16) + B(N) * 7.0 * FMath::Exp(-T * 6) + 1.3 * FMath::Sin(Fz * 2 * UE_DOUBLE_PI) * FMath::Exp(-T * 8)) + (C(M) - D(M)) * Mt * (1.1 + 9 * E(R.FRandRange(-1, 1)));
		}, false));
	}
	{ // dron: dörd mühərrikin bir-birinə yaxın tonları (döyünmə) və pərlərin xışıltısı
		FSuz A(3800), B(500);
		double F[4] = {};
		L.Add(Sintez(TEXT("dron"), 5, .55, [&](double T, FRandomStream &R) {
			static const double Hz[4] = { 186, 190.5, 195, 188.2 };
			double Y = 0;
			for (int32 I = 0; I < 4; I++) {
				F[I] += Hz[I] * (1 + .006 * FMath::Sin(T * (3.1 + I) + I)) / 44100;
				const double W = F[I] * 2 * UE_DOUBLE_PI;
				Y += FMath::Sin(W) + .7 * FMath::Sin(2 * W + .4) + .5 * FMath::Sin(3 * W + 1.1) + .34 * FMath::Sin(5 * W) + .2 * FMath::Sin(8 * W);
			}
			const double N = R.FRandRange(-1, 1);
			return Y * .25 + (A(N) - B(N)) * .7;
		}));
	}
	{ // başın üstündən gələn artilleriya mərmisi: alçalan vıyıltı
		FSuz A(2600), B(420);
		double F = 0;
		L.Add(Sintez(TEXT("vizilti_a"), 1.75, .9, [&](double T, FRandomStream &R) {
			const double U = T / 1.75, N = R.FRandRange(-1, 1);
			F += (1250 - 820 * U * U) / 44100;
			return FMath::Pow(U, 1.7) * FMath::Min((1.75 - T) / .03, 1.0) * ((A(N) - B(N)) * 2.4 + .55 * FMath::Sin(F * 2 * UE_DOUBLE_PI + 2.2 * FMath::Sin(T * 190)));
		}, false));
	}
	{ // işıq raketinin atılması: "puf" və fışıltı
		FSuz A(1600), B(200), C(5200);
		L.Add(Sintez(TEXT("raket_isiq_a"), 1.6, .8, [&](double T, FRandomStream &R) {
			const double N = R.FRandRange(-1, 1), M = R.FRandRange(-1, 1);
			return A(N) * 3 * FMath::Exp(-T * 18) + B(N) * 6 * FMath::Exp(-T * 9) + C(M) * .5 * FMath::Exp(-T * 2.4) * FMath::Min(T / .08, 1.0);
		}, false));
	}
	return L;
}
} // namespace

void Sesler() {
	TArray<FString> F;
	IFileManager::Get().FindFiles(F, *(Menbe / TEXT("ses/*.wav")), true, false);
	for (FString &X : F) X = Menbe / TEXT("ses") / X;
	F.Append(Sintezler());
	SesIdxal(F);
}
void SesIdxal(const TArray<FString> &F) {
	TArray<UAssetImportTask *> Is;
	for (const FString &X : F) {
		if (X.IsEmpty()) continue;
		const FString Ad = FPaths::GetBaseFilename(X);
		auto *T = NewObject<UAssetImportTask>();
		T->Filename = X;
		T->DestinationPath = TEXT("/Game/Ses");
		T->DestinationName = Ad.Replace(TEXT("."), TEXT("_"));
		T->bAutomated = true;
		T->bReplaceExisting = true;
		T->bSave = true;
		T->bAsync = false;
		Is.Add(T);
	}
	FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get().ImportAssetTasks(Is);
	int32 N = 0;
	for (auto *T : Is) N += T->GetObjects().Num() > 0;
	UE_LOG(LogTaktiki, Display, TEXT("səs: %d/%d"), N, Is.Num());
}
} // namespace Hazirliq
