#pragma once
#include "GameFramework/Actor.h"
#include "Silah.h"
#include "Partlayis.generated.h"

class ACanli;
class USphereComponent;
class UStaticMeshComponent;
class UPointLightComponent;

namespace Partlayis {
extern double CariTnt; ///< hazırda hesablanan partlayışın gücü (kq): zirehli texnika təzyiqdən başqa onu da nəzərə alır
extern const TCHAR *CariAd; ///< partlayışın mənbəyi: ölənin səbəbinə yazılır ("düşmən artilleriyası")
/// Sadovski düsturu: zərbə dalğasının artıq təzyiqi (kPa). W: TNT ekvivalenti (kq), yerüstü partlayışda ×2.
inline double Tezyiq(double W, double R) {
	const double Z = FMath::Pow(W * 2.0, 1.0 / 3.0) / FMath::Max(R, .3);
	return 1000.0 * (.084 * Z + .27 * Z * Z + .7 * Z * Z * Z);
}
/// Partlayış: dalğa, qəlpə, effekt, səs. P: m. Polad: qəlpə kütləsi (kq), Sayi: 0 = iri mərmi qəlpəsi, yoxsa xırda qəlpənin sayı
TAKTIKI_API void Partlat(UWorld *W, const FVector &P, double Tnt, double Polad, int32 Sayi, ACanli *Sahib);
/// Yalnız görünən tərəfi: müştəri kompüterləri
TAKTIKI_API void Goster(UWorld *W, const FVector &P, double Tnt, double Polad, bool bTop);
}

/// Hücum qumbarası (0.24 kq TNT, ~1500 xırda qəlpə, 4 s) və tüstü qumbarası
UCLASS()
class TAKTIKI_API AQumbara : public AActor {
	GENERATED_BODY()
public:
	AQumbara();
	static AQumbara *At(ACanli *Sahib, const FVector &P, const FVector &V, bool bTustu, bool bZerbe = false); ///< P: sm, V: m/s. bZerbe: dəyəndə partlayır (drondan atılan)
	virtual void Tick(float Dt) override;
	UPROPERTY(Replicated) float T = 4;
	UPROPERTY(Replicated) bool bTustu = false;
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const override;
	FVector Suret() const;
	static const TArray<TWeakObjectPtr<AQumbara>> &Hami();

private:
	UPROPERTY() TObjectPtr<USphereComponent> Kure;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Mesh;
	TWeakObjectPtr<ACanli> Sahib;
	bool bBitdi = false;
	bool bZerbe = false;
	double SesT = 0;
	UFUNCTION() void Deydi(UPrimitiveComponent *C, AActor *A, UPrimitiveComponent *B, FVector Imp, const FHitResult &H);
};

/// Lülədən atılan partlayan mərmi: 40 mm qumbara və ya raket. Uçuşu güllə kimi hesablanır, raketin mühərriki sürəti artırır.
UCLASS()
class TAKTIKI_API AMermi : public AActor {
	GENERATED_BODY()
public:
	AMermi();
	/// P: m, Yon: vahid vektor
	static AMermi *At(ACanli *Sahib, const FVector &P, const FVector &Yon, const FSilah &S);
	/// Raketin arxa qazı: boru arxasında tüstü, yaxındakılara zərbə
	static void ArxaQaz(ACanli *Sahib, const FVector &P, const FVector &Yon);
	virtual void Tick(float Dt) override;
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const override;

	FVector Nis = FVector::ZeroVector; ///< nişan nöqtəsi (m)
	double NisK = -1;

private:
	void Yaz(const FVector &Pp, const AActor *Kim) const;
	UPROPERTY(Replicated) FVector P0 = FVector::ZeroVector; ///< başlanğıc: uçuş hər kompüterdə eyni hesablanır
	UPROPERTY(Replicated) FVector V0 = FVector::ZeroVector;
	UPROPERTY(Replicated) uint8 SilahNo = 0;
	void Qur();
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Mesh;
	UPROPERTY() TObjectPtr<UPointLightComponent> Isiq;
	TWeakObjectPtr<ACanli> Sahib;
	FVector P = FVector::ZeroVector, V = FVector::ZeroVector;
	FName Patron;
	double Yas = 0, Yol = 0, IzM = 0;
	bool bRaket = false, bKor = false;
	void Yerles();
};

/// Partlayıcı yük: səthə yapışdırılır, vaxtla və ya uzaqdan partladılır
UCLASS()
class TAKTIKI_API AYuk : public AActor {
	GENERATED_BODY()
public:
	AYuk();
	static AYuk *Qoy(ACanli *Sahib, const FVector &P, const FVector &N, AActor *Hara); ///< P: sm
	virtual void Tick(float Dt) override;
	void Partla();
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const override;
	ACanli *Sahibi() const { return Sahib; }
	double T = -1; ///< <0: uzaqdan partladılır
	static constexpr double TNT = 2.4;

private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Mesh;
	UPROPERTY() TObjectPtr<UPointLightComponent> Isiq;
	UPROPERTY(Replicated) TObjectPtr<ACanli> Sahib;
	double Yas = 0, SesT = 0;
};
