#pragma once
#include "Fizika.h"
#include "Subsystems/WorldSubsystem.h"
#include "Gulle.generated.h"

class ACanli;
class UPrimitiveComponent;

/// Müştərinin öz gülləsi adama dəyib: server yaranı bu məlumatla hesablayır
USTRUCT()
struct FDeymeNet {
	GENERATED_BODY()
	UPROPERTY() TObjectPtr<ACanli> Kim;
	UPROPERTY() uint8 Zona = 0;
	UPROPERTY() uint8 Patron = 0;  ///< silahın nömrəsi
	UPROPERTY() float BC = 0;
	UPROPERTY() float Yas = 0;
	UPROPERTY() FVector_NetQuantize100 P = FVector::ZeroVector;
	UPROPERTY() FVector_NetQuantize10 V = FVector::ZeroVector;
	UPROPERTY() FVector_NetQuantize10 Bas = FVector::ZeroVector;
	UPROPERTY() FVector Lp = FVector::ZeroVector; ///< zonanın öz fəzasında
	UPROPERTY() FVector Ly = FVector::ZeroVector;
};

/// Uçan güllə. Bütün kəmiyyətlər SI vahidlərindədir (z yuxarı).
struct FGulle {
	FVector P, V, Bas;
	FGulleFiz D;
	double BC = 0, Yas = 0;
	EEyri Eyri = EEyri::G7;
	bool bIzli = false, bQelpe = false;
	bool bUzaq = false; ///< başqa kompüterin gülləsinin görünən nüsxəsi: adama zərər vermir
	FName Ad;           ///< patronun adı (qəlpədə boş)
	TWeakObjectPtr<ACanli> Sahib;
	TWeakObjectPtr<UPrimitiveComponent> Xaric; ///< içindən çıxdığı cisim
	TWeakObjectPtr<AActor> Atan; ///< atəş açan texnika: öz gülləsi ona dəymir
	int32 Teref = -1;
	double Tnt = 0, Polad = 0, Desme = 0; ///< partlayan mərmi (kq, kq), zirehdeşmə (mm)
	int32 Say = 0;
	double MotorT0 = 0, MotorT1 = 0, MotorA = 0, IzM = 0;
	bool bMermi = false;
	FVector Nis = FVector::ZeroVector; ///< atanın nişan aldığı nöqtə (m): güllənin ona nə qədər yaxın keçdiyi ölçülür
	double NisK = -1;                  ///< ən yaxın məsafə (m), <0: ölçülmür
	FString Dey;                       ///< ilk dəydiyi cisim
};
/// Bir atışın nəticəsi: nişan nöqtəsi ilə güllənin yolu arasındakı fərq
struct FAtisQeyd {
	FName Ad;
	double M = 0, Ferq = 0, T = 0; ///< nişan nöqtəsinə məsafə (m), fərq (m), uçuş vaxtı (s)
	FString Dey;
	bool bHedef = false;           ///< nişan alınan canlıya dəydi
};

/// Bütün güllələrin uçuşu, rikoşet, deşmə və bədənə dəymə
UCLASS()
class TAKTIKI_API UGulleSistemi : public UTickableWorldSubsystem {
	GENERATED_BODY()
public:
	/// P: m, V: m/s
	/// Nis: nişan nöqtəsi (m), güllə bitəndə nəticə `Qeyd`ə yazılır
	void At(const FVector &P, const FVector &V, FName Patron, ACanli *Sahib, bool bIzli, bool bUzaq = false, const FVector *Nis = nullptr);
	/// Texnikanın mərmisi və ya gülləsi. Sahib: atəşi açan oyunçu (süni intellektdə boş)
	void AtMermi(const FVector &P, const FVector &V, FName Patron, ACanli *Sahib, int32 Teref, AActor *Atan, bool bIzli, const FVector *Nis = nullptr);
	void Yaz(const FAtisQeyd &X);
	TArray<FAtisQeyd> Qeyd;          ///< axırıncı atışlar
	int32 QeydN = 0;                 ///< cəmi neçə atış yazılıb
	static inline bool bSinaq = false; ///< nişan yoxlaması: güllə bədəndə dayanır, yara açmır
	void Deydi(const FDeymeNet &D, ACanli *Sahib); ///< serverdə: müştərinin dəydiyi güllə
	void Qelpe(const FVector &P, const FVector &V, double Kutle, ACanli *Sahib);
	int32 Say() const { return G.Num(); }
	struct FStat { int32 Atis = 0, Deyen = 0, Rikoset = 0, Desme = 0; double Uzaq = 0; } Stat;

	virtual void Tick(float Dt) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UGulleSistemi, STATGROUP_Tickables); }
	virtual bool DoesSupportWorldType(const EWorldType::Type T) const override { return T == EWorldType::Game || T == EWorldType::PIE; }

private:
	TArray<FGulle> G;
	bool Ucur(FGulle &B, const FVector &P1, const FVector &V1);
	void Bitdi(const FGulle &B);
	void Partla(const FGulle &B, const FVector &P);
	bool Bedene(FGulle &B, ACanli *K, const FHitResult &H, int32 Zona, FVector &Yon);
	bool Yara(FGulle &B, ACanli *K, int32 Zona, const FVector &P, const FVector &Lp, const FVector &Ly, FVector &Yon);
};

inline constexpr ECollisionChannel KANAL_GULLE = ECC_GameTraceChannel1, KANAL_BAXIS = ECC_GameTraceChannel2;
