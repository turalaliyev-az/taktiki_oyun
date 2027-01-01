#pragma once
#include "Commandlets/Commandlet.h"
#include "HazirlaCommandlet.generated.h"

/// `-run=Hazirla -Menbe=<oyun qovluğu> -Is=tekstur,material,model,esger,ses,xerite`
UCLASS()
class UHazirlaCommandlet : public UCommandlet {
	GENERATED_BODY()
public:
	UHazirlaCommandlet();
	virtual int32 Main(const FString &Params) override;
};
