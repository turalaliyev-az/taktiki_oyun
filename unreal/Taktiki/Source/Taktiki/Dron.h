#pragma once
#include "Muhit.h"
#include "Dron.generated.h"

class AOyuncu;
class ACanli;
class UBoxComponent;
class UCameraComponent;
class UAudioComponent;

/// Dronun uçuş halı: pilotdan başqa hamıya
USTRUCT()
struct FDronNet {
	GENERATED_BODY()
	UPROPERTY() FVector_NetQuantize10 P = FVector::ZeroVector;
	UPROPERTY() FVector_NetQuantize10 V = FVector::ZeroVector; ///< sm/s
	UPROPERTY() float Yaw = 0;
};

/// Kəşfiyyat dronu: kamera (gündüz və istilik), düşmən işarələmə, asqıda iki zərbə qumbarası.
/// Uçuşu pilotun kompüteri hesablayır, zədə serverdədir. Rabitə məsafədən, maneədən (REB) və binalardan asılıdır.
UCLASS()
class TAKTIKI_API ADron : public AActor, public IHedef {
	GENERATED_BODY()
public:
	ADron();
	static ADron *Burax(AOyuncu *Pilot, const FVector &P, double Yaw); ///< serverdə
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const override;
	virtual void GulleDeydi(const FGulle &B, double Derinlik) override;
	virtual void Partladi(double Kpa, const FVector &P, ACanli *Kim) override;

	static constexpr double BATAREYA = 480; ///< saniyə
	UPROPERTY(Replicated) TObjectPtr<AOyuncu> Pilot;
	UPROPERTY(ReplicatedUsing = OnRep_Dusdu) bool bDusdu = false; ///< vurulub, düşür
	UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> Kam;
	FVector V = FVector::ZeroVector; ///< m/s
	double Batareya = BATAREYA, Keyf = 1, NisanM = -1;
	int32 Qumbara = 2, Gorunen = 0; ///< Gorunen: kadrda seçilən düşmənlərin sayı
	bool bEvde = false;
	double Hund() const;             ///< yerdən hündürlük (m)
	double Boyutme() const;
	void Dondur(double X, double Y); ///< siçan (rad)
	void Yaxinlas(int32 N);
	void Qayit(const TCHAR *Niye = nullptr);
	void At();
	bool DusmeYeri(FVector &P) const; ///< indi buraxılan qumbaranın düşəcəyi yer (sm)
	bool NisanYeri(FHitResult &H) const;

	UFUNCTION(Server, Unreliable) void ServerYer(const FDronNet &X);
	UFUNCTION(Server, Reliable) void ServerAt(FVector_NetQuantize100 P, FVector_NetQuantize100 Vs);
	UFUNCTION(Server, Reliable) void ServerBitdi();

private:
	UPROPERTY() TObjectPtr<UBoxComponent> Qab;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Mesh;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Per;
	UPROPERTY() TObjectPtr<UAudioComponent> Ses_;
	UPROPERTY(Replicated) FDronNet Nt;
	UFUNCTION() void OnRep_Dusdu();
	int32 Can = 3;
	double Meyl = -.35, ItkiT = 0, TaraT = 0, EsitT = 0, NetT = 0, QayT = 0, PerA = 0, YerdeT = -1;
	bool bGorus = true, bBitdi = false;
	void Uc(double Dt);
	void Tara();
	void Dus(double Dt);
	void Vuruldu_();
	double Rabite() const;
};
