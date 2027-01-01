#pragma once
#include "GameFramework/Actor.h"
#include "Silah.h"
#include "Vitrin.generated.h"

class USceneCaptureComponent2D;
class USpotLightComponent;
class UStaticMeshComponent;
class UTextureRenderTarget2D;

/// Silahxana səhifəsi üçün canlı 3D görüntü: silah göydə ayrıca işıqlandırılır və teksturaya çəkilir
UCLASS()
class TAKTIKI_API AVitrin : public AActor {
	GENERATED_BODY()
public:
	AVitrin();
	static AVitrin *Al(UWorld *W);
	void Goster(const FSilah &S);
	UTextureRenderTarget2D *Sekil() const { return Rt; }
	virtual void Tick(float Dt) override;
	static constexpr int32 EN = 1180, HUN = 430;

private:
	UPROPERTY() TObjectPtr<USceneCaptureComponent2D> Kam;
	UPROPERTY() TObjectPtr<USceneComponent> Donen;
	UPROPERTY() TArray<TObjectPtr<USpotLightComponent>> Isiq;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Hisse;
	UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Rt;
	double T = 0;
};
