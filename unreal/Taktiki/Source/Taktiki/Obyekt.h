#pragma once
#include "Muhit.h"
#include "Obyekt.generated.h"

class AOyuncu;
class UBoxComponent;
class UAudioComponent;

UINTERFACE()
class UElCat : public UInterface { GENERATED_BODY() };
/// F düyməsi ilə işlənən şey: girov, sənəd, sursat qutusu
class IElCat {
	GENERATED_BODY()
public:
	virtual FString ElYazi() const = 0;
	virtual void Et(AOyuncu *O) = 0;
	virtual bool Hazirdir() const { return true; }
	virtual double ElUzaq() const { return 260; }      ///< əl çatan məsafə (sm)
	virtual double ElMuddet() const { return .6; } ///< düyməni saxlamaq lazım olan saniyə
};

/// Sursat yığını və ya yanacaq çəni: yanır, sonra partlayır
UCLASS()
class TAKTIKI_API AAnbar : public AActor, public IHedef {
	GENERATED_BODY()
public:
	AAnbar();
	void Qur(bool bCen);
	UPROPERTY(ReplicatedUsing = OnRep_Hal) bool bDagildi = false;
	UPROPERTY(ReplicatedUsing = OnRep_Hal) bool bYanir = false;
	UPROPERTY(Replicated) bool bCen = false;
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const override;
	virtual void GulleDeydi(const FGulle &B, double Derinlik) override;
	virtual void Partladi(double Kpa, const FVector &P, class ACanli *Kim) override;
	virtual void Tick(float Dt) override;

private:
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Hisse;
	double Can = 1, YanT = -1;
	int32 Qalan = 0;
	TWeakObjectPtr<class ACanli> Vuran;
	void Alis();
	void Yig();
	bool bOd = false;
	UFUNCTION() void OnRep_Hal();
};

/// Karvanın yük maşını: yolla gedir, hücumda dayanır, içindəkilər düşür
UCLASS()
class TAKTIKI_API AMasin : public AActor, public IHedef {
	GENERATED_BODY()
public:
	AMasin();
	void Qur(const TArray<FVector> &Yol, double Geri, double Suret, int32 Sira);
	UPROPERTY(ReplicatedUsing = OnRep_Hal) bool bDagildi = false;
	UPROPERTY(ReplicatedUsing = OnRep_Hal) bool bMuherrik = false;
	UPROPERTY(Replicated) bool bDayandi = false;
	bool bCatdi = false; ///< xəritədən çıxıb
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const override;
	bool Zererli() const { return bDagildi || bMuherrik; }
	virtual void GulleDeydi(const FGulle &B, double Derinlik) override;
	virtual void Partladi(double Kpa, const FVector &P, class ACanli *Kim) override;
	virtual void Tick(float Dt) override;
	void Dayan();
	int32 Sira = 0;
	TFunction<void(AMasin *)> Dusdu; ///< dayananda əsgərləri düşür

private:
	UPROPERTY() TObjectPtr<USceneComponent> Kok;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Mesh;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Qab;
	UPROPERTY() TObjectPtr<UAudioComponent> Ses_;
	UPROPERTY() TArray<TObjectPtr<USpotLightComponent>> Fara;
	TArray<FVector> Yol;
	double S = 0, V = 0, Vm = 8, Uz = 0;
	int32 Zerbe = 0;
	bool bOd = false, bYandi = false;
	UFUNCTION() void OnRep_Hal();
	void SesYenile();
	double DusT = -1;
	FVector Nokte(double S) const;
};

/// Bayraq dirəyi: F saxlanır, bayraq qalxır. Qalxandan sonra küləkdə dalğalanır
UCLASS()
class TAKTIKI_API ABayraq : public AActor, public IElCat {
	GENERATED_BODY()
public:
	ABayraq();
	UPROPERTY(ReplicatedUsing = OnRep_Qalx) bool bQalxir = false;
	UFUNCTION() void OnRep_Qalx();
	bool Qalxdi() const { return Y >= HUND; }
	void Hazir(); ///< artıq qaldırılmış bayraq (menyu)
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const override;
	virtual FString ElYazi() const override { return TEXT("bayrağı qaldır"); }
	virtual void Et(AOyuncu *O) override;
	virtual bool Hazirdir() const override { return !bQalxir; }
	virtual double ElMuddet() const override { return 2.5; }

private:
	static constexpr double ALT = 150, HUND = 985; ///< bayrağın alt kənarı (sm)
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Direk;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Parca;
	double Y = ALT, SesT = 0;
};

/// Sənəd çantası və sursat qutusu
UCLASS()
class TAKTIKI_API AEsyaEl : public AActor, public IElCat {
	GENERATED_BODY()
public:
	AEsyaEl();
	void Qur(bool bSened);
	UPROPERTY(Replicated) bool bSened = false;
	UPROPERTY(ReplicatedUsing = OnRep_Gotur) bool bGoturuldu = false;
	UFUNCTION() void OnRep_Gotur() { SetActorHiddenInGame(bGoturuldu); }
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const override;
	virtual FString ElYazi() const override;
	virtual void Et(AOyuncu *O) override;
	virtual bool Hazirdir() const override { return !bGoturuldu; }
	virtual double ElMuddet() const override { return bSened ? 1.2 : 1.0; }

private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Mesh;
	UPROPERTY() TObjectPtr<UPointLightComponent> Isiq;
	double SonT = -99;
};
