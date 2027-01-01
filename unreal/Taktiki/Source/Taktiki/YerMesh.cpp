#include "YerMesh.h"

#include "Engine/Engine.h"
#include "LocalVertexFactory.h"
#include "MaterialDomain.h"
#include "Materials/Material.h"
#include "Materials/MaterialRenderProxy.h"
#include "PhysicsEngine/BodySetup.h"
#include "PrimitiveSceneProxy.h"
#include "RawIndexBuffer.h"
#include "NavigationSystem.h"
#include "RenderUtils.h"
#include "SceneInterface.h"
#include "SceneView.h"
#include "StaticMeshResources.h"

namespace {
class FYerProxy final : public FPrimitiveSceneProxy {
	FStaticMeshVertexBuffers Vb;
	FRawStaticIndexBuffer Ib{ false };
	FLocalVertexFactory Vf;
	UMaterialInterface *Mt;
	FMaterialRelevance Rl;
	int32 Uc = 0, Tp = 0;

public:
	explicit FYerProxy(UYerMesh *C) : FPrimitiveSceneProxy(C), Vf(GetScene().GetFeatureLevel(), "FYerProxy"), Mt(C->Mt ? C->Mt.Get() : UMaterial::GetDefaultMaterial(MD_Surface)), Rl(Mt->GetRelevance_Concurrent(GetScene().GetShaderPlatform())) {
		const FYerVeri &V = *C->Veri;
		Tp = V.V.Num();
		Uc = V.I.Num() / 3;
		Vb.PositionVertexBuffer.Init(Tp);
		Vb.StaticMeshVertexBuffer.SetUseFullPrecisionUVs(true);
		Vb.StaticMeshVertexBuffer.Init(Tp, 2);
		Vb.ColorVertexBuffer.Init(Tp);
		for (int32 I = 0; I < Tp; I++) {
			const FYerVeri::FTepe &T = V.V[I];
			Vb.PositionVertexBuffer.VertexPosition(I) = T.P;
			const FVector3f X = FVector3f(T.N.Z, 0, -T.N.X).GetSafeNormal(), Y = FVector3f::CrossProduct(T.N, X);
			Vb.StaticMeshVertexBuffer.SetVertexTangents(I, X, Y, T.N);
			Vb.StaticMeshVertexBuffer.SetVertexUV(I, 0, T.U0);
			Vb.StaticMeshVertexBuffer.SetVertexUV(I, 1, T.U1);
			Vb.ColorVertexBuffer.VertexColor(I) = T.C;
		}
		Ib.SetIndices(V.I, EIndexBufferStride::AutoDetect);
		ENQUEUE_RENDER_COMMAND(YerQur)([this](FRHICommandListImmediate &R) {
			Vb.PositionVertexBuffer.InitResource(R);
			Vb.StaticMeshVertexBuffer.InitResource(R);
			Vb.ColorVertexBuffer.InitResource(R);
			Ib.InitResource(R);
			FLocalVertexFactory::FDataType D;
			Vb.PositionVertexBuffer.BindPositionVertexBuffer(&Vf, D);
			Vb.StaticMeshVertexBuffer.BindTangentVertexBuffer(&Vf, D);
			Vb.StaticMeshVertexBuffer.BindPackedTexCoordVertexBuffer(&Vf, D);
			Vb.StaticMeshVertexBuffer.BindLightMapVertexBuffer(&Vf, D, 1);
			Vb.ColorVertexBuffer.BindColorVertexBuffer(&Vf, D);
			Vf.SetData(R, D);
			Vf.InitResource(R);
		});
		bVFRequiresPrimitiveUniformBuffer = !UseGPUScene(GMaxRHIShaderPlatform, GetScene().GetFeatureLevel());
	}
	virtual ~FYerProxy() override {
		Vb.PositionVertexBuffer.ReleaseResource();
		Vb.StaticMeshVertexBuffer.ReleaseResource();
		Vb.ColorVertexBuffer.ReleaseResource();
		Ib.ReleaseResource();
		Vf.ReleaseResource();
	}
	virtual SIZE_T GetTypeHash() const override {
		static size_t U;
		return reinterpret_cast<size_t>(&U);
	}
	virtual uint32 GetMemoryFootprint() const override { return sizeof(*this) + GetAllocatedSize(); }
	virtual bool CanBeOccluded() const override { return !Rl.bDisableDepthTest; }
	virtual void DrawStaticElements(FStaticPrimitiveDrawInterface *Pdi) override {
		FMeshBatch M;
		FMeshBatchElement &E = M.Elements[0];
		M.VertexFactory = &Vf;
		M.MaterialRenderProxy = Mt->GetRenderProxy();
		M.ReverseCulling = IsLocalToWorldDeterminantNegative();
		M.Type = PT_TriangleList;
		M.DepthPriorityGroup = SDPG_World;
		M.LODIndex = 0;
		M.SegmentIndex = 0;
		M.MeshIdInPrimitive = 0;
		M.CastShadow = true;
		E.IndexBuffer = &Ib;
		E.FirstIndex = 0;
		E.NumPrimitives = Uc;
		E.MinVertexIndex = 0;
		E.MaxVertexIndex = Tp - 1;
		if (bVFRequiresPrimitiveUniformBuffer) E.PrimitiveUniformBuffer = GetUniformBuffer();
		Pdi->DrawMesh(M, FLT_MAX);
	}
	virtual FPrimitiveViewRelevance GetViewRelevance(const FSceneView *View) const override {
		FPrimitiveViewRelevance R;
		R.bDrawRelevance = IsShown(View);
		R.bShadowRelevance = IsShadowCast(View);
		R.bStaticRelevance = true;
		R.bDynamicRelevance = false;
		R.bRenderInMainPass = ShouldRenderInMainPass();
		R.bUsesLightingChannels = GetLightingChannelMask() != GetDefaultLightingChannelMask();
		R.bRenderCustomDepth = ShouldRenderCustomDepth();
		Rl.SetPrimitiveViewRelevance(R);
		R.bVelocityRelevance = false;
		return R;
	}
};
} // namespace

UYerMesh::UYerMesh() {
	PrimaryComponentTick.bCanEverTick = false;
	SetMobility(EComponentMobility::Static);
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetCanEverAffectNavigation(false);
	CastShadow = true;
	bAffectDistanceFieldLighting = false;
}
FPrimitiveSceneProxy *UYerMesh::CreateSceneProxy() { return Veri.IsValid() && Veri->I.Num() > 2 && Mt ? new FYerProxy(this) : nullptr; }
FBoxSphereBounds UYerMesh::CalcBounds(const FTransform &T) const { return Veri.IsValid() && Veri->Qutu.IsValid ? FBoxSphereBounds(Veri->Qutu).TransformBy(T) : FBoxSphereBounds(T.GetLocation(), FVector(10), 10); }
bool UYerMesh::GetPhysicsTriMeshData(FTriMeshCollisionData *C, bool) {
	if (!Veri.IsValid()) return false;
	C->Vertices.Reserve(Veri->V.Num());
	for (const auto &T : Veri->V) C->Vertices.Add(T.P);
	C->Indices.Reserve(Veri->I.Num() / 3);
	for (int32 K = 0; K + 2 < Veri->I.Num(); K += 3) {
		FTriIndices T;
		T.v0 = Veri->I[K], T.v1 = Veri->I[K + 1], T.v2 = Veri->I[K + 2];
		C->Indices.Add(T);
	}
	C->bFlipNormals = true;
	C->bDeformableMesh = true;
	C->bFastCook = true;
	return C->Indices.Num() > 0;
}
void UYerMesh::Toqqusma(UPhysicalMaterial *Fm) {
	Govde = NewObject<UBodySetup>(this);
	Govde->BodySetupGuid = FGuid::NewGuid();
	Govde->bGenerateMirroredCollision = false;
	Govde->bDoubleSidedGeometry = true;
	Govde->CollisionTraceFlag = CTF_UseComplexAsSimple;
	Govde->PhysMaterial = Fm;
	Govde->bHasCookedCollisionData = true;
	TWeakObjectPtr<UYerMesh> Oz(this);
	Govde->CreatePhysicsMeshesAsync(FOnAsyncPhysicsCookFinished::CreateLambda([Oz](bool b) {
		UYerMesh *C = Oz.Get();
		if (!C) return;
		if (!b) UE_LOG(LogTaktiki, Error, TEXT("Yerin fizika forması alınmadı"));
		C->RecreatePhysicsState();
		C->bHazir = true;
		if (C->CanEverAffectNavigation()) FNavigationSystem::UpdateComponentData(*C);
	}));
}
