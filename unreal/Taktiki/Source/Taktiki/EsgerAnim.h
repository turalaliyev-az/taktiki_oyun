#pragma once
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "EsgerAnim.generated.h"

USTRUCT()
struct FEsgerAnimProxy : public FAnimInstanceProxy {
	GENERATED_BODY()
	FEsgerAnimProxy() = default;
	explicit FEsgerAnimProxy(UAnimInstance *I) : FAnimInstanceProxy(I) {}
	virtual void PreUpdate(UAnimInstance *I, float Dt) override;
	virtual bool Evaluate(FPoseContext &O) override;
	TArray<FTransform> Poza;
};

/// Pozanı oyun kodu (gd::Govde, gd::Skelet) hesablayır, animasiya sistemi yalnız onu skeletə verir.
UCLASS(Transient)
class TAKTIKI_API UEsgerAnim : public UAnimInstance {
	GENERATED_BODY()
public:
	TArray<FTransform> Poza; ///< sümük nömrəsi üzrə yerli vəziyyət
protected:
	virtual FAnimInstanceProxy *CreateAnimInstanceProxy() override { return new FEsgerAnimProxy(this); }
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy *P) override { delete static_cast<FEsgerAnimProxy *>(P); }
};
