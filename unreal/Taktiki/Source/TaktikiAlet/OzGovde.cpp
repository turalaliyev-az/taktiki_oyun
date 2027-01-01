// Oyunçunun aşağı baxanda gördüyü öz gövdəsi: əsgər modelindən baş, boyun və qollar çıxarılır.
#include "Hazirliq.h"
#include "Yazici.h"

#include "Engine/SkeletalMesh.h"
#include "MeshDescription.h"
#include "SkeletalMeshAttributes.h"
#include "StaticMeshAttributes.h"

namespace Hazirliq {
static constexpr double KES = 122; // gövdə bu hündürlükdə kəsilir (sm)
/// Kəsiyin üstünü örtür ki, yuxarıdan baxanda içi boş görünməsin
static int32 Ort(FMeshDescription &D) {
	FSkeletalMeshAttributes A(D);
	auto Yr = A.GetVertexPositions();
	auto Nr = A.GetVertexInstanceNormals();
	auto Uv = A.GetVertexInstanceUVs();
	auto Ck = A.GetVertexSkinWeights();
	struct FKn { FVertexID A, B; FVertexInstanceID Ia; FPolygonGroupID Q; };
	TMap<FPolygonGroupID, TArray<FKn>> L;
	for (const FEdgeID E : D.Edges().GetElementIDs()) {
		if (D.GetNumEdgeConnectedTriangles(E) != 1) continue;
		const FVertexID Va = D.GetEdgeVertex(E, 0), Vb = D.GetEdgeVertex(E, 1);
		if (FMath::Min(Yr[Va].Z, Yr[Vb].Z) < KES - 9) continue;
		const FTriangleID T = D.GetEdgeConnectedTriangleIDs(E)[0];
		FVertexInstanceID Ia = D.GetTriangleVertexInstance(T, 0);
		for (int32 I = 0; I < 3; I++)
			if (D.GetVertexInstanceVertex(D.GetTriangleVertexInstance(T, I)) == Va) Ia = D.GetTriangleVertexInstance(T, I);
		const FPolygonGroupID Q = D.GetTrianglePolygonGroup(T);
		L.FindOrAdd(Q).Add({ Va, Vb, Ia, Q });
	}
	int32 N = 0;
	for (const auto &G : L) {
		if (G.Value.Num() < 6) continue;
		FVector3f C = FVector3f::ZeroVector;
		for (const FKn &K : G.Value) C += (Yr[K.A] + Yr[K.B]) * .5f;
		C /= float(G.Value.Num());
		const FVertexID Vc = D.CreateVertex();
		Yr[Vc] = C - FVector3f(0, 0, 1);
		TArray<UE::AnimationCore::FBoneWeight> W;
		for (const UE::AnimationCore::FBoneWeight X : Ck.Get(G.Value[0].A)) W.Add(X);
		Ck.Set(Vc, UE::AnimationCore::FBoneWeights::Create(W));
		for (const FKn &K : G.Value)
			for (int32 T = 0; T < 2; T++) { // iki üzlü
				FVertexInstanceID I[3];
				const FVertexID V[3] = { T ? K.B : K.A, T ? K.A : K.B, Vc };
				for (int32 J = 0; J < 3; J++) {
					I[J] = D.CreateVertexInstance(V[J]);
					Nr[I[J]] = FVector3f::UpVector;
					Uv.Set(I[J], 0, Uv.Get(K.Ia, 0) + FVector2f(J == 2 ? .02f : 0.f, J == 1 ? .01f : 0.f));
				}
				D.CreateTriangle(K.Q, MakeArrayView(I, 3));
				N++;
			}
	}
	return N;
}
bool OzGovdeler() {
	for (const TCHAR *Ad : { TEXT("m01"), TEXT("m03") }) {
		const USkeletalMesh *M = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("/Game/Esger/%s.%s"), Ad, Ad));
		if (!M) return false;
		const FString Cx = FString::Printf(TEXT("%s_oz"), Ad), Pk = TEXT("/Game/Esger/") + Cx;
		if (UObject *Ev = StaticLoadObject(USkeletalMesh::StaticClass(), nullptr, *(Pk + TEXT(".") + Cx), nullptr, LOAD_NoWarn | LOAD_Quiet)) Ev->Rename(nullptr, GetTransientPackage(), REN_DontCreateRedirectors | REN_NonTransactional);
		UPackage *P = CreatePackage(*Pk);
		P->FullyLoad();
		USkeletalMesh *Y = DuplicateObject<USkeletalMesh>(M, P, *Cx);
		Y->SetFlags(RF_Public | RF_Standalone);
		FMeshDescription *D = Y->GetMeshDescription(0);
		if (!D) return false;
		FSkeletalMeshAttributes A(*D);
		const auto Ck = A.GetVertexSkinWeights();
		const auto Yr = A.GetVertexPositions();
		const FReferenceSkeleton &R = Y->GetRefSkeleton();
		TArray<uint8> Gr; // sümük gizlədilir
		for (int32 I = 0; I < R.GetNum(); I++) {
			const FString N = R.GetBoneName(I).ToString();
			bool b = false;
			for (const TCHAR *X : { TEXT("Pelvis"), TEXT("Spine"), TEXT("Thigh"), TEXT("Calf"), TEXT("Foot"), TEXT("Toe") }) b |= N.Contains(X);
			Gr.Add(!b);
		}
		FBox Q(ForceInit);
		TSet<FVertexID> Sil;
		for (const FVertexID V : D->Vertices().GetElementIDs()) {
			float G = 0;
			for (const UE::AnimationCore::FBoneWeight W : Ck.Get(V))
				if (Gr.IsValidIndex(W.GetBoneIndex()) && Gr[W.GetBoneIndex()]) G += W.GetWeight();
			if (G > .30f || Yr[V].Z > KES) Sil.Add(V); // yaxalıq və çiyin qayışları kameraya çox yaxındır
			else Q += FVector(Yr[V]);
		}
		TArray<FTriangleID> U;
		for (const FTriangleID T : D->Triangles().GetElementIDs())
			for (const FVertexID V : D->GetTriangleVertices(T))
				if (Sil.Contains(V)) {
					U.Add(T);
					break;
				}
		const int32 Ev = D->Triangles().Num();
		D->DeleteTriangles(U);
		const int32 Or = Ort(*D);
		FElementIDRemappings Rm;
		D->Compact(Rm);
		if (!Y->CommitMeshDescription(0)) return false;
		Y->PostEditChange();
		UE_LOG(LogTaktiki, Display, TEXT("öz gövdəsi %s: %d üçbucaqdan %d qaldı, örtük %d, hündürlük %.0f-%.0f sm"), *Cx, Ev, Ev - U.Num(), Or, Q.Min.Z, Q.Max.Z);
		Yazici::Saxla(Y);
	}
	return true;
}
} // namespace Hazirliq
