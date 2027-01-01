#pragma once
#include "Umumi.h"
#include "GameFramework/Actor.h"
#include "Minik.generated.h"

/// Desant paraşütü: açılır, yellənir, yerə çatanda yığılıb qalır
UCLASS()
class TAKTIKI_API AParasut : public AActor {
	GENERATED_BODY()
public:
	AParasut();
	static AParasut *Ac(AActor *Kim);
	void Burax();
	virtual void Tick(float Dt) override;
	FVector Yel = FVector::ZeroVector; ///< üfüqi sürət: günbəz əksinə meyl edir

private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Mesh;
	double T = 0, YerT = -1, M0 = 0, M1 = 0;
};
