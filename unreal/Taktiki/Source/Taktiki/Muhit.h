#pragma once
#include "Gulle.h"
#include "GameFramework/Actor.h"
#include "UObject/Interface.h"
#include "Muhit.generated.h"

class UDirectionalLightComponent;
class USkyLightComponent;
class UExponentialHeightFogComponent;
class UPostProcessComponent;
class UPointLightComponent;
class USpotLightComponent;
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMesh;

UINTERFACE()
class UHedef : public UInterface { GENERATED_BODY() };
/// Güllə dəyəndə xəbər tutan əşya: lampa, maneə stansiyası
class IHedef {
	GENERATED_BODY()
public:
	virtual void GulleDeydi(const FGulle &B, double Derinlik) = 0;
	/// Partlayış təzyiqi (kPa); Kim: partladan
	virtual void Partladi(double Kpa, const FVector &P, class ACanli *Kim) {}
};

/// Əməliyyatın vaxtı və havası
enum class EGun : uint8 { Gunduz, Seher, Qurub, Yagis, Gece };

/// Günün vaxtı: günəş/ay, göy, duman, ekspozisiya və gecə görmə cihazının görüntüsü
UCLASS()
class TAKTIKI_API AMuhit : public AActor {
	GENERATED_BODY()
public:
	AMuhit();
	static AMuhit *Al(const UWorld *W);
	void Qur(EGun G);
	EGun Gun = EGun::Gunduz;
	/// Su səthinin hündürlüyü (m); su yoxdursa çox aşağıdır
	UPROPERTY(EditAnywhere) double SuY = -1e6;
	bool Suda(const FVector &Ayaq) const { return Ayaq.Z < (SuY - .15) * METR; }
	/// Tüstünün işığı: günəşə tərəf istiqamət, günəş və göyün rəngi, alovun gücü
	FVector FxYon = FVector::UpVector;
	FLinearColor FxGunes = FLinearColor::White, FxGoy = FLinearColor::White;
	float FxAlov = 1;
	bool Gecedir() const { return bGc; }
	/// Gözün seçmə qabiliyyəti (gündüz 1)
	double Isiq() const { return bGc ? .12 : 1.0; }
	/// Nöqtənin lampa işığında görünməsi 0..1
	double Isiqlanma(const FVector &P) const;
	/// D-ni M metrdən görmə payı. bCihaz: baxanda gecə görmə cihazı var
	double Gorunme(const class ACanli *D, double M, bool bCihaz) const;
	void Cihaz(bool b);
	bool CihazVar() const { return bCihaz; }
	/// İstilik kamerası: ağ = isti. Tüstünün içindən görür, divardan yox
	void Istilik(bool b);
	bool IstilikVar() const { return bIst; }
	void Parazit(double K); ///< dronun görüntüsündəki xışıltı 0..1
	UMaterialInstanceDynamic *Ekran() const { return EkranM; }
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;

	UPROPERTY(VisibleAnywhere) TObjectPtr<UDirectionalLightComponent> Gunes;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USkyLightComponent> Goy;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UExponentialHeightFogComponent> Duman;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UPostProcessComponent> Pp;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Kure;

private:
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> EkranM;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> GoyM;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> YagisM;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Yagis;
	UPROPERTY() TObjectPtr<class UAudioComponent> YagisSes;
	UPROPERTY() TObjectPtr<class UAudioComponent> KulekSes;
	double DamT = 0, Dam = 0; ///< kameranın üstündə dam var (0..1)
	bool bGc = false, bCihaz = false, bIst = false;
	double IstT = 0;
	void IstilikYay(bool b);
	void Ekspozisiya();
};

/// Lampa: gecə yanır, güllə ilə söndürülür
UCLASS()
class TAKTIKI_API ALampa : public AActor, public IHedef {
	GENERATED_BODY()
public:
	ALampa();
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Mesh;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USpotLightComponent> Isiq;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> Dolgu; ///< otaqda əks olunan yumşaq işıq
	UPROPERTY() float Guc = 260; ///< kandela
	UPROPERTY() float DolguGuc = 0;
	bool bSag = true, bYanir = false;
	void Yandir(bool b);
	virtual void GulleDeydi(const FGulle &B, double) override;
	virtual void Partladi(double Kpa, const FVector &P, class ACanli *Kim) override;
};

/// Paraşütlü işıq raketi: düşmən həyəcanda atır, yarım dəqiqə ətrafı gündüz kimi işıqlandırır
UCLASS()
class TAKTIKI_API AIsiqRaketi : public AActor {
	GENERATED_BODY()
public:
	AIsiqRaketi();
	static AIsiqRaketi *At(UWorld *W, const FVector &Yer); ///< serverdə. Yer: yerdəki nöqtə (sm)
	virtual void Tick(float Dt) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const override;
	bool Yanir() const { return Guc > .05; }
	UPROPERTY(VisibleAnywhere) TObjectPtr<USpotLightComponent> Isiq;

private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Mesh;
	UPROPERTY(Replicated) FVector P0 = FVector::ZeroVector;
	double Yas = 0, Guc = 0, TusT = 0;
	bool bSes = false;
};

/// Maneə stansiyası (REB): əməliyyatın hədəfi
UCLASS()
class TAKTIKI_API AStansiya : public AActor, public IHedef {
	GENERATED_BODY()
public:
	AStansiya();
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Mesh;
	int32 Can = 9;
	UPROPERTY(ReplicatedUsing = OnRep_Isleyir) bool bIsleyir = true;
	UFUNCTION() void OnRep_Isleyir();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const override;
	virtual void GulleDeydi(const FGulle &B, double Derinlik) override;
	virtual void Partladi(double Kpa, const FVector &P, class ACanli *Kim) override;
	void Xarab();
};

/// Dövrlənən fon səsi (çay, generator): ən yaxın nöqtəyə görə güclənir
UCLASS()
class TAKTIKI_API ASesDovr : public AActor {
	GENERATED_BODY()
public:
	ASesDovr();
	UPROPERTY() FString Ses;
	UPROPERTY() float Vahid = 8;   ///< tam eşidildiyi məsafə (m)
	UPROPERTY() float Guc = .6f;
	UPROPERTY() TArray<FVector> Noqte; ///< boşdursa aktorun öz yeri
	virtual void Tick(float Dt) override;

private:
	UPROPERTY() TObjectPtr<class UAudioComponent> C;
};

/// Çoxlu eyni model bir aktorda (instancing)
UCLASS()
class TAKTIKI_API AYigim : public AActor {
	GENERATED_BODY()
public:
	AYigim();
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Hisse;
	UInstancedStaticMeshComponent *Elave(UStaticMesh *M, const TArray<FTransform> &T, bool bToqqusma, float UzaqM, bool bKolge);
};
