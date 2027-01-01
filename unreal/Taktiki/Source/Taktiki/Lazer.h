#pragma once
#include "GameFramework/Actor.h"
#include "Lazer.generated.h"

class UInstancedStaticMeshComponent;

/// Bütün lazer nişangahları: hər kompüter şüaları özü çəkir. Görünən (qırmızı) lazeri hamı, infraqırmızını yalnız gecə görmə cihazı görür.
UCLASS()
class TAKTIKI_API ALazer : public AActor {
	GENERATED_BODY()
public:
	ALazer();
	static void Qur(UWorld *W); ///< yoxdursa yaradır
	virtual void Tick(float Dt) override;

private:
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Sua[2]; ///< görünən, infraqırmızı
	struct FHisse { FTransform T; float Guc; };
	void Yaz(int32 I, const TArray<FHisse> &L);
};
