// Döyüş texnikası və hava gəmiləri: xam/texnika/glb -> /Game/Texnika/<ad>_<hissə>. Hissələrin dayaq nöqtələri gövdənin soketlərindədir.
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshSocket.h"
#include "Hazirliq.h"
#include "HAL/FileManager.h"
#include "MeshQur.h"
#include "Misc/Paths.h"
#include "Yazici.h"

namespace Hazirliq {
namespace {
UMaterialInterface *TxMat(FName N) {
	FString A = N.ToString();
	A.RemoveFromStart(TEXT("tx_"));
	return Mat(TEXT("tx_") + A);
}
/// Blenderdə qabaq +Y idi, oyunda +X olur
const FTransform Cevir(FRotator(0, 90, 0));

void Model1(const TCHAR *Ad) {
	FGlb G;
	if (!G.Oxu(FPaths::ProjectDir() / FString::Printf(TEXT("../xam/texnika/glb/%s.glb"), Ad))) {
		UE_LOG(LogTaktiki, Error, TEXT("%s.glb oxunmadı"), Ad);
		return;
	}
	TArray<TPair<FString, FVector>> Nq;
	UStaticMesh *Gv = nullptr;
	int32 Cem = 0;
	for (const auto &N : G.Duyunler) {
		Nq.Add({ N.Mesh < 0 ? N.Ad : TEXT("p_") + N.Ad, Cevir.TransformPosition(N.Yer) });
		if (N.Mesh < 0) continue;
		FMeshQur X, Q;
		G.Elave(X, N, false);
		Q.Elave(X, Cevir);
		Cem += Q.Say();
		FMeshQur::FSecim S;
		S.bNanite = false;
		S.bToqqusma = N.Ad == TEXT("govde") || N.Ad == TEXT("qulle");
		UStaticMesh *M = Q.Yaz(FString::Printf(TEXT("/Game/Texnika/%s_%s"), Ad, *N.Ad), TxMat, S);
		if (N.Ad == TEXT("govde")) Gv = M;
	}
	if (!Gv) return;
	for (const auto &X : Nq) {
		UStaticMeshSocket *Sk = NewObject<UStaticMeshSocket>(Gv);
		Sk->SocketName = FName(*X.Key);
		Sk->RelativeLocation = X.Value;
		Gv->AddSocket(Sk);
	}
	Yazici::Saxla(Gv);
	UE_LOG(LogTaktiki, Display, TEXT("texnika %s: %d üçbucaq, %d nöqtə"), Ad, Cem, Nq.Num());
}
/// Dəyirmi desant paraşütü: 28 dilim, hər dilim bir az şişmiş; iplər. Dayaq nöqtəsi asqı yeridir
void Parasut() {
	FMeshQur Q;
	constexpr int32 N = 28, M = 9;
	const double R = 390, H0 = 560;
	auto P = [&](int32 I, int32 J, double K) {
		const double A = UE_DOUBLE_TWO_PI * (I + K) / N, F = UE_DOUBLE_HALF_PI * (.06 + .99 * J / M), Sh = 1 + .045 * FMath::Sin(UE_DOUBLE_PI * K) * FMath::Sin(F);
		return FVector(FMath::Cos(A) * R * FMath::Sin(F) * Sh, FMath::Sin(A) * R * FMath::Sin(F) * Sh, H0 + 215 * FMath::Cos(F) * Sh);
	};
	for (int32 I = 0; I < N; I++) {
		for (int32 J = 0; J < M; J++)
			for (int32 K = 0; K < 4; K++) {
				const FVector A = P(I, J, K / 4.0), B = P(I, J, (K + 1) / 4.0), C = P(I, J + 1, (K + 1) / 4.0), D = P(I, J + 1, K / 4.0);
				const FVector Mk(0, 0, H0 - 60);
				const FVector Na = (A - Mk).GetSafeNormal(), Nb = (B - Mk).GetSafeNormal(), Nc = (C - Mk).GetSafeNormal(), Nd = (D - Mk).GetSafeNormal();
				Q.Ucbucaq({ A, B, C }, { Na, Nb, Nc }, { { 0, 0 }, { 1, 0 }, { 1, 1 } }, TEXT("parca"));
				Q.Ucbucaq({ A, C, D }, { Na, Nc, Nd }, { { 0, 0 }, { 1, 1 }, { 0, 1 } }, TEXT("parca"));
			}
		const FVector U = P(I, M, 0);
		Q.Tir(U, FVector(0, I < N / 4 || I >= N * 3 / 4 ? 16 : -16, 0) + FVector(0, 0, 40), .7, TEXT("ip"));
	}
	FMeshQur::FSecim S;
	S.bNanite = false;
	S.bToqqusma = false;
	Q.Yaz(TEXT("/Game/Texnika/parasut"), TxMat, S);
}
} // namespace

void Texnika() {
	for (const TCHAR *A : { TEXT("tank"), TEXT("pdm"), TEXT("osa"), TEXT("top"), TEXT("rszo"), TEXT("mi17"), TEXT("mi24"), TEXT("su25"), TEXT("pua"), TEXT("raket"), TEXT("bomba"), TEXT("s1"), TEXT("s3"), TEXT("mina"), TEXT("yuk"), TEXT("tos"), TEXT("smerc"), TEXT("mermi"), TEXT("minam") }) Model1(A);
	Parasut();
	TArray<FString> F;
	const FString Ql = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("../xam/texnika/ses"));
	IFileManager::Get().FindFiles(F, *(Ql / TEXT("*.wav")), true, false);
	for (FString &X : F) X = Ql / X;
	SesIdxal(F);
}
} // namespace Hazirliq
