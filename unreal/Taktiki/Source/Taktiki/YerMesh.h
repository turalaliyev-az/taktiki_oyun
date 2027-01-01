#pragma once
#include "Components/PrimitiveComponent.h"
#include "Interfaces/Interface_CollisionDataProvider.h"
#include "Umumi.h"
#include "YerMesh.generated.h"

/// Hesablanmış səth: təpələr aktorun yerinə görə, sm
struct FYerVeri {
	struct FTepe { FVector3f P, N; FVector2f U0, U1; FColor C; };
	TArray<FTepe> V;
	TArray<uint32> I;
	FBox Qutu{ ForceInit };
	/// Dörd təpədən iki üçbucaq (yuxarıdan saat əqrəbinin əksinə yox, Unreal istiqamətində)
	void Dord(uint32 A, uint32 B, uint32 C, uint32 D) { I.Append({ A, B, C, A, C, D }); }
	void Bitir() {
		for (const FTepe &T : V) Qutu += FVector(T.P);
	}
};

/// İşləyən oyunda qurulan yer, yol və su səthi
UCLASS()
class TAKTIKI_API UYerMesh : public UPrimitiveComponent, public IInterface_CollisionDataProvider {
	GENERATED_BODY()
public:
	UYerMesh();
	TSharedPtr<const FYerVeri> Veri;
	UPROPERTY() TObjectPtr<UMaterialInterface> Mt;
	UPROPERTY() TObjectPtr<UBodySetup> Govde;
	bool bHazir = false; ///< toqquşma forması hazırdır
	void Qur(const TSharedPtr<const FYerVeri> &V, UMaterialInterface *M) { Veri = V, Mt = M; }
	/// Arxa planda fizika forması. F: hazır olanda
	void Toqqusma(UPhysicalMaterial *Fm);

	virtual FPrimitiveSceneProxy *CreateSceneProxy() override;
	virtual FBoxSphereBounds CalcBounds(const FTransform &T) const override;
	virtual int32 GetNumMaterials() const override { return 1; }
	virtual UMaterialInterface *GetMaterial(int32) const override { return Mt; }
	virtual void GetUsedMaterials(TArray<UMaterialInterface *> &O, bool) const override { if (Mt) O.Add(Mt); }
	virtual UBodySetup *GetBodySetup() override { return Govde; }
	virtual bool GetPhysicsTriMeshData(FTriMeshCollisionData *C, bool) override;
	virtual bool ContainsPhysicsTriMeshData(bool) const override { return Veri.IsValid() && Veri->I.Num() > 2; }
	virtual bool WantsNegXTriMesh() override { return false; }
};
