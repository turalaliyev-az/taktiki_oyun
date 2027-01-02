#pragma once
#include "Engine/GameInstance.h"
#include "Emeliyyat.h"
#include "GameFramework/SaveGame.h"
#include "Umumi.h"
#include "Menyu.generated.h"

enum class EMenyu : uint8 { YOX, ANA, SECIM, SILAHXANA, AYAR, FASILE, NETICE, YUKLE, ONLAYN, PLAN };

/// Azərbaycan əlifbası ilə böyük hərflər (i -> İ, ı -> I, ə -> Ə)
TAKTIKI_API FString Boyuk(const FString &S);

/// Diskdə saxlanan gediş və oyun ayarları (ekran ayarları mühərrikin öz faylındadır)
UCLASS()
class TAKTIKI_API UTaktikiSaxla : public USaveGame {
	GENERATED_BODY()
public:
	UPROPERTY() TMap<FString, int32> Ulduz;
	UPROPERTY() TMap<FString, float> Vaxt;
	UPROPERTY() float Hessas = 1;
	UPROPERTY() float Fov = 88;
	UPROPERTY() float Ses = .9f;
	UPROPERTY() int32 Cetinlik = 1; ///< 0 asan, 1 adi, 2 çətin
	UPROPERTY() bool bKomek = true;
	UPROPERTY() int32 NisRejim = 0; ///< AOyuncu::ENisRejim
	UPROPERTY() FString Ad = TEXT("Komandir"); ///< onlayn oyunda görünən ad
	UPROPERTY() FString SonUnvan;
	UPROPERTY() bool bMikrofon = true;
	UPROPERTY() FString Silah;    ///< Qarabağ döyüşləri üçün axırıncı seçilən silahlar
	UPROPERTY() FString Tapanca;
	UPROPERTY() bool bEkranQuruldu = false; ///< ilk açılışda görüntü ayarları bir dəfə seçilir
	UPROPERTY() float SesDanisiq = .9f;
};

/// Menyular, saxlanan gediş və xəritələr arasında keçid
UCLASS()
class TAKTIKI_API UTaktikiGi : public UGameInstance {
	GENERATED_BODY()
public:
	virtual void Init() override;
	UPROPERTY() TObjectPtr<UTaktikiSaxla> Sx;
	FString Silah, Tapanca; ///< seçilmiş silahlar (boş: ssenarinin öz silahı)
	int32 Secilen = 0, Sinif = 0; ///< seçilmiş əməliyyat (100+: komanda meydanı); silahxanada açıq bölmə
	int32 Rejim = 0;              ///< ATaktikiOyun::ERejim: otaq açanda seçilən
	EMenyu SilahdanGeri = EMenyu::SECIM;
	TSharedPtr<struct FStreamableHandle> Yuklenen; ///< silah, səs və model: döyüşdə diskdən oxunub kadrı ləngitməsin
	FString Bildiris;             ///< bağlantı xətası: onlayn səhifədə göstərilir
	bool bAnaya = false;
	void Qosul(const FString &Unvan); ///< başqasının otağına gir: ünvan və ya internet otağının kodu
	TSharedPtr<class FKanal> Kanal;   ///< internet otağı (ev sahibində və ya dostda)
	void KanalAc();
	void KanalBagla() { Kanal.Reset(), bKanalQos = false; }
	virtual void Shutdown() override;
	void YaziAc(bool bKomanda);       ///< yazışma sətri
	bool Yazir() const { return YaziV.IsValid(); }
	void YaziBagla();
	bool EvSahibi() const;            ///< otağı bu kompüter açıb
	bool Onlayn() const;
	UPROPERTY() TArray<TObjectPtr<class UTexture2D>> Referans; ///< menyuda göstərilən şəkillər
	FEmr Emr;                     ///< planlanan Qarabağ əməliyyatı: xəritədən xəritəyə keçəndə qalır
	bool bKesf = false;           ///< planlama otağında əməliyyatın növü: kəşfiyyat dəstəsinin sızması
	bool bPlanDavam = false;      ///< planlama otağı hazır planla açılır (döyüşdən qayıdanda)
	void Planla(bool bDavam = false); ///< planlama otağını aç
	void DoyuseBasla();           ///< hazır planla döyüşə
	double Proqnoz = -1;          ///< simulyasiyanın verdiyi uğur ehtimalı, nəticə səhifəsi üçün
	void Ac(EMenyu S);
	void SilahxanaAc(EMenyu Geri); ///< planlamadan, fasilədən və ya döyüşün içindən (I)
	FString EsasSilah() const;     ///< seçilən, yoxdursa ssenarinin öz silahı
	FString TapancaAd() const;
	EMenyu Sehife() const { return Sh; }
	void Basla(int32 No); ///< əməliyyatı yüklə
	void AnaMenyu();
	void NeticeYaz(const FString &Kod, int32 Ulduz, double Vaxt);
	void Saxla();
	void Tetbiq(); ///< ayarları oyuna ver
	int32 CemUlduz() const;

private:
	EMenyu Sh = EMenyu::YOX;
	TSharedPtr<class SWidget> Vid, YaziV;
	TSharedPtr<class SWidget> PlanVid; ///< silahxana açıq olanda gözləyən planlama səhifəsi: kamera və plan yerində qalır
	bool bKanalQos = false; ///< kod yazılıb: kanal hazır olan kimi oyuna keçilir
	bool KanalTik(float);
	void Kec(const FString &Xerite, const FString &Secim);
};
