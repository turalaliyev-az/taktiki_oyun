#pragma once
#include "Beden.h"
#include "GameFramework/Character.h"
#include "Govde.h"
#include "Canli.generated.h"

struct FGulle;
class UStaticMeshComponent;
class UEsgerAnim;

/// Canlının dəyişməyən tərəfi: ad, tərəf, görünüş. Serverdən bir dəfə gəlir
USTRUCT()
struct FKimlik {
	GENERATED_BODY()
	enum : uint8 { VAR = 1, ZABIT = 2, GIROV = 4, FENER = 8, TIBBCI = 16, DESTE = 32 };
	UPROPERTY() FString Ad;
	UPROPERTY() uint8 Teref = 0;
	UPROPERTY() uint8 Model = 0;
	UPROPERTY() uint8 Sira = 0;
	UPROPERTY() uint8 Bayraq = 0;
};
/// Pozanı uzaq kompüterdə qurmaq üçün hər kadr göndərilən hal
USTRUCT()
struct FCanliNet {
	GENERATED_BODY()
	enum : uint8 { NISAN = 1, HAZIR = 2, AZAD = 4, BORU_BOS = 8, SUS = 16, GORUR = 32, LAZER = 64, LAZER_IQ = 128 };
	UPROPERTY() uint8 Silah = 255; ///< Silahlar::Hami nömrəsi
	UPROPERTY() uint8 Durus = 0;
	UPROPERTY() uint8 Hal = 0;
	UPROPERTY() uint8 Bayraq = 0;
	UPROPERTY() uint8 Doldur = 0;  ///< 0: yox, 1..255: gediş
	UPROPERTY() uint8 Hereket = 0; ///< yuxarı 3 bit sayğac, aşağı 5 bit hərəkət
	UPROPERTY() int16 Meyl = 0;    ///< rad/10000
	UPROPERTY() int16 Baxis = 0;   ///< dərəcə*180
};
/// Bədənin halı (qan, ağrı, yaralar)
USTRUCT()
struct FBedenNet {
	GENERATED_BODY()
	UPROPERTY() float Qan = 5;
	UPROPERTY() float Agri = 0;
	UPROPERTY() float Sok = 0;
	UPROPERTY() float Ayaq = 1;
	UPROPERTY() float Qol = 1;
	UPROPERTY() float Nefes = 1;
	UPROPERTY() float Qulaq = 0;
	UPROPERTY() uint8 Bayraq = 0; ///< 1 ölü, 2 huşsuz, 4 iflic, 8 huşsuza kömək edən var
	UPROPERTY() uint8 Ayil = 0;   ///< huşsuz oyunçunun qalan vaxtı (0.1 s) + 1
	UPROPERTY() TArray<uint8> Yara; ///< hissə | sarınıb<<7, qanaxma*60 (cüt-cüt)
	UPROPERTY() FString Sebeb;
};
/// Yıxılma: reqdoll hər kompüterdə ayrıca hesablanır, təkan eynidir
USTRUCT()
struct FYixilNet {
	GENERATED_BODY()
	UPROPERTY() bool bVar = false;
	UPROPERTY() uint8 Zona = 0;
	UPROPERTY() FVector_NetQuantize100 Impuls = FVector::ZeroVector;
	UPROPERTY() FVector_NetQuantize100 P = FVector::ZeroVector;
};

/// Güllənin və süni intellektin hədəf kimi gördüyü canlı: əsgər və oyunçu.
/// Bədən, silah modeli, poza və reqdoll burada, qərarlar törəmə siniflərdədir.
UCLASS(Abstract)
class TAKTIKI_API ACanli : public ACharacter {
	GENERATED_BODY()
public:
	ACanli(const FObjectInitializer &O);

	FBeden Beden;
	FSilah Silah;
	FString Ad;
	int32 Teref = 0;        ///< 0 = bizimkilər, 1 = düşmən
	bool bOyuncu = false;
	bool bIcerde = false;   ///< texnikanın içindədir: görünmür və vurulmur
	TWeakObjectPtr<AActor> MinikA;
	void IceriGir(AActor *M);
	void ColeCix(const FVector &AyaqP, double Yaw); ///< sm
	struct FDesant { int32 Hal = 0; FVector V = FVector::ZeroVector, P0 = FVector::ZeroVector; double T = 0, YerT = -99; FVector2D Idare = FVector2D::ZeroVector; TWeakObjectPtr<class AParasut> Pr; } Ds; ///< Hal: 1 sərbəst düşmə, 2 günbəz
	void DesantBasla(const FVector &P, const FVector &V); ///< P: sm, V: m/s
	void DesantIsi(double Dt);
	virtual void YereEndi() {}
	double YerdenHund() const; ///< ayaqdan yerə (m)
	double Basqi = 0;       ///< basdırılma 0..1.5
	int32 Durus = 0;        ///< 0 ayaq üstə, 1 çöməlmə, 2 uzanma

	static ACanli *Oyuncu(const UWorld *W); ///< bu kompüterin öz oyunçusu
	static ACanli *Lider(const UWorld *W, const FVector *Yaxin = nullptr); ///< dəstənin arxasınca getdiyi sağ oyunçu
	static const TArray<ACanli *> &Hami(const UWorld *W);
	static FVector ZonaOlcu(EHisse H); ///< x en, y uzunluq, z dərinlik (m)

	bool Sagdir() const { return !Beden.bOlu; }
	FVector Ayaq() const;                ///< ayaqların yeri (sm)
	virtual FVector Goz() const;         ///< sm
	virtual FVector Merkez() const;      ///< sm
	double Sahe() const { return Durus == 0 ? .55 : (Durus == 1 ? .32 : .12); }
	FTransform ZonaYeri(int32 Z) const;
	int32 SumukZonasi(FName Sumuk) const { const int32 *Z = Zonalar.Find(Sumuk); return Z ? *Z : Zona::YOX; }

	virtual void Bastir(double X) { Basqi = FMath::Min(Basqi + X, 1.5); }
	virtual void BasdiGulle(double X, const FGulle &) { Bastir(X); }
	virtual void Zirehe(double Enerji, const FGulle &) { Beden.ZireheDeydi(Enerji); }
	virtual void Vuruldu(const FGulle &B, int32 Zona, const FVector &Impuls, const FVector &P);
	virtual void Deydi(ACanli *, double) {}
	/// Partlayış dalğası: P metrlə
	virtual void Dalga(double Kpa, const FVector &P, ACanli *Kim);
	/// Reqdoll: cansız və ya huşsuz bədən
	virtual void Yixil(const FVector &Impuls, int32 Zona, const FVector &P);
	void AzaleVer(double K); ///< yıxılan bədənin əzələ gərginliyi 1..0
	FTimerHandle AzTm;
	static constexpr double AZALE = 1500;
	bool Yixilib() const { return bReqdoll; }

	int32 LzNov = 0; ///< yanan lazer: 0 yox, 1 görünən, 2 infraqırmızı
	virtual void LazerXetti(FVector &A, FVector &Yon) const; ///< şüanın başlanğıcı (sm) və istiqaməti
	// istilik kamerası: T 0..1 temperatur
	static void IstiQoy(class UPrimitiveComponent *C, bool b, double T);
	virtual void Isti(bool b);

	// şəbəkə
	UPROPERTY(ReplicatedUsing = OnRep_Kimlik) FKimlik Kimlik;
	UPROPERTY(Replicated) FCanliNet Net;
	TWeakObjectPtr<ACanli> SonVuran; ///< axırıncı zərbəni vuran (xal üçün)
	bool bSayildi = false;
	bool Server() const { return HasAuthority(); }
	/// Başqasının atəşi bu kompüterdə: alov, səs, gilz, pozanın təpməsi. P: m
	void AtisGoster(const FSilah &S, bool bSus, const FVector &P, const FVector &Yon);
	/// Uzaq kompüterdə dəyən güllənin görünən təsiri
	void ZerbeGoster(const FVector &Yon, double Guc, int32 Zona) { Govde.vurulma(gd::GdY(Yon), Guc, Zona); }
	void TekHereket(gd::Klip K); ///< bir dəfəlik hərəkət: bütün kompüterlərdə
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const override;
	virtual void PostNetReceiveLocationAndRotation() override;

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type R) override;

protected:
	gd::Govde Govde;
	FVector GovdeSur = FVector::ZeroVector; ///< gövdənin kapsuldan sürüşməsi (yerli, sm): öz oyunçusunda göz kameranın yerinə düşür
	bool bReqdoll = false;
	UPROPERTY() TObjectPtr<USceneComponent> SilahKok;
	UPROPERTY() TMap<FName, TObjectPtr<UStaticMeshComponent>> SilahHisse;
	UPROPERTY() TObjectPtr<UEsgerAnim> Anim;
	gd::MeshInstance3D Hs[4]; ///< surgu, daraq, tetik, cekme

	bool ModelQur(const TCHAR *Ad); ///< /Game/Esger/<ad>
	void SilahQur(USceneComponent *Valideyn, bool bBirinciSexs);
	/// Govde-nin girişlərini doldurub pozanı hesablayır və skeletə verir
	void Poza(double Suret, double Meyl, bool bNisan, double HedefYaw, double Dt);
	/// Lülə ucunun dünya yeri (sm)
	FVector Agiz() const;
	FTransform SilahYeri() const { return SilahKok->GetComponentTransform(); }
	double LuleIsti = 0; ///< atəşdən qızan lülə 0..1

	UPROPERTY(ReplicatedUsing = OnRep_Beden) FBedenNet BedenN;
	UPROPERTY(ReplicatedUsing = OnRep_Yixil) FYixilNet YixilN;
	UFUNCTION() void OnRep_Kimlik();
	UFUNCTION() void OnRep_Beden();
	UFUNCTION() void OnRep_Yixil();
	virtual void GorunusQur() {} ///< Kimlik-dən model və geyim
	bool bGorunus = false;
	int32 SilahNo = -1;
	void BedenYay(double Dt);    ///< server: bədənin halını paylaş
	void UzaqPoza(double Dt);    ///< Net-dən poza
	virtual void UzaqSilah();    ///< Net.Silah dəyişib
	virtual void AddimSesi(double) {} ///< uzaq oyunçunun addımı (server: süni intellekt eşidir)
	void YerAyagi();             ///< ayaqların yerə uyğunlaşması

private:
	FVector Surusme = FVector::ZeroVector; ///< şəbəkə düzəlişinin yumşaldılması
	double MeylG = 0, BedenT = 0, UzAddim = 0, OluT = -1, IstiT = 0;
	uint8 HerKohne = 0;
	TMap<FName, int32> Zonalar;
};
