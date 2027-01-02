#pragma once
#include "Canli.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/HUD.h"
#include "Ssenari.h"
#include "TaktikiOyun.generated.h"

class AOyuncu;
class AStansiya;
class AEsger;
class AMasin;
class AAnbar;
class AEsyaEl;
class ABayraq;

/// Əməliyyatın müştərilərə göndərilən halı
USTRUCT()
struct FOyunNet {
	GENERATED_BODY()
	UPROPERTY() uint8 SNo = 255; ///< 255: hələ qurulmayıb
	UPROPERTY() uint8 Rejim = 0;
	UPROPERTY() uint8 Merhele = 0;
	UPROPERTY() uint8 Hal = 0;
	UPROPERTY() uint8 Dalga = 0;
	UPROPERTY() uint8 Ulduz = 0;
	UPROPERTY() uint8 Bayraq = 0; ///< 1 əlavə, 2 sağ, 4 həyəcan
	UPROPERTY() int16 Dusmen = 0;
	UPROPERTY() int16 DusmenSay = 0;
	UPROPERTY() int16 Itki = 0;
	UPROPERTY() int16 Xal0 = 0;
	UPROPERTY() int16 Xal1 = 0;
	UPROPERTY() uint16 Vaxt = 0;
	UPROPERTY() uint8 KarvanT = 0;
	UPROPERTY() uint8 DalgaT = 0;
	UPROPERTY() uint8 Topcu = 0;
	UPROPERTY() TArray<uint8> Hh; ///< bitib<<7 | say
	UPROPERTY() FString Sebeb;
	UPROPERTY() FVector_NetQuantize10 Kulek = FVector::ZeroVector;
};
/// Bir atəş: hər kompüter gülləni özü uçurur
USTRUCT()
struct FAtisNet {
	GENERATED_BODY()
	UPROPERTY() TObjectPtr<ACanli> Kim;
	UPROPERTY() uint8 Silah = 0;
	UPROPERTY() uint8 Bayraq = 0; ///< 1 səsboğucu, 2 izli
	UPROPERTY() FVector_NetQuantize100 P = FVector::ZeroVector;
	UPROPERTY() FVector_NetQuantize10 V = FVector::ZeroVector;
};

/// Əməliyyatın gedişi: ssenarini qurur, vəzifələri izləyir, nəticəni hesablayır. Ssenari seçilməyibsə, əsas menyunun arxa planıdır.
/// Məntiq serverdə (tək oyunda elə həmin kompüterdə) işləyir, müştərilər N-dən oxuyur.
UCLASS()
class TAKTIKI_API ATaktikiOyun : public AGameStateBase {
	GENERATED_BODY()
public:
	ATaktikiOyun();
	static ATaktikiOyun *Al(const UObject *W);
	void Basla(const FString &Secim); ///< serverdə, xəritə hazır olanda
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const override;

	enum EHal : uint8 { GEDIR, QELEBE, MEGLUB, MENYU } Hal = GEDIR;
	enum ERejim : uint8 { TEK, BIRGE, KOMANDA } Rejim = TEK; ///< BIRGE: dostlarla eyni əməliyyat, KOMANDA: iki komanda bir-birinə qarşı
	struct FHedefHal { bool bBitdi = false; int32 Say = 0; };
	const FSsenari *S = nullptr;
	int32 SNo = 0, Merhele = 0, Dusmen = 0, DusmenSay = 0, Dalga = 0, Ulduz = 0, Itki = 0;
	int32 Xal[2] = {}; ///< komanda döyüşünün hesabı
	static int32 XalHedef(); ///< qələbə üçün lazım olan xal
	static constexpr int32 VAXT_HEDEF = 720, KOMANDA_SAY = 6;
	TArray<FHedefHal> Hh;
	struct FGelen { FDusmenT D; FVector Hara; };
	TArray<FGelen> Gelenler; ///< hamısı bir kadrda yaranıb oyunu dondurmasın deyə növbə ilə çıxan əsgərlər
	double GelenT = 0;
	double HalT = 0, Vaxt = 0, DalgaT = 0, KarvanT = 0;
	bool bKomek = false, bFps = false, bHeyecan = false, bElave = true, bSag = true;
	FString Sebeb;
	AOyuncu *Oyuncu() const { return O; }
	/// Bu kompüterin oyunçusu hazırdır: silah və təchizat verilir
	void YerliOyuncu(AOyuncu *P);
	/// Serverə yeni oyunçu qoşuldu
	void OyuncuGeldi(APlayerController *C);
	int32 Terefim() const;
	/// Cari əsas vəzifə (yoxdursa -1) və onun dünya yeri
	int32 CariHedef() const;
	FVector HedefYeri(int32 I) const;
	void Gece(bool b);
	/// Ekranın solunda görünən qısa xəbər. Kim boşdursa, sistem xəbəridir. Serverdən hamıya gedir
	static void Mesaj(const UObject *W, const FString &S, const FString &Kim = FString());
	static void MesajY(const UObject *W, const FString &S, const FString &Kim = FString()); ///< yalnız bu kompüterdə
	struct FXeber { FString Kim, S; double T; };
	TArray<FXeber> Xeberler;
	struct FYazi { FString Kim, S; int32 Teref; bool bKomanda; double T; };
	TArray<FYazi> Yazilar; ///< oyunçuların yazışması
	void YaziElave(const FString &Kim, const FString &S, int32 Teref, bool bKomanda);
	/// Atəşi və partlayışı müştərilərə göndər. P: m, V: m/s
	static void AtisYay(ACanli *Kim, int32 Silah, bool bSus, const FVector &P, const FVector &V, bool bIzli);
	static void PartlayisYay(UWorld *W, const FVector &P, double Tnt, double Polad, bool bTop);
	UPROPERTY(Replicated) TArray<TObjectPtr<AEsger>> Deste;
	UPROPERTY(Replicated) TObjectPtr<AEsger> Girov;
	UPROPERTY(Replicated) TObjectPtr<AEsger> Zabit;
	UPROPERTY(Replicated) TArray<TObjectPtr<AMasin>> Masinlar;
	UPROPERTY(Replicated) TObjectPtr<AEsyaEl> Sened;
	UPROPERTY(Replicated) TArray<TObjectPtr<AAnbar>> Anbarlar;
	UPROPERTY(Replicated) TObjectPtr<ABayraq> Direk;
	UPROPERTY() TObjectPtr<class AQosun> Qosun;             ///< Qarabağ döyüşünün rəhbəri
	UPROPERTY() TObjectPtr<class ASizma> Sizma;             ///< kəşfiyyat dəstəsinin sızması
	AEsger *DusmenQoy(const FDusmenT &D, bool bHucum = false, const FVector &Hucum = FVector::ZeroVector);
	UPROPERTY() TObjectPtr<class UTextureRenderTarget2D> PlanRt; ///< döyüş sahəsinin yuxarıdan görünüşü
	UPROPERTY() TObjectPtr<class UTextureRenderTarget2D> GenisRt; ///< ətrafın görünüşü: pilotun və batareyanın dairəvi xəritəsi
	static constexpr double GENIS_M = 9000;
	bool bGozle = false;                                    ///< torpaq yüklənir
	const FSsenari *SGoz = nullptr;                          ///< torpaq hazır olanda başlayan əməliyyat
	void QarabagBasla();
	AStansiya *Stansiya() const { return St.Get(); }

	// kəşfiyyat: dronun gördüyü düşmənlər bir müddət xəritədə və ekranda qalır
	struct FKesf { FVector P; double T; };
	static constexpr double KESF_T = 14;
	TMap<TWeakObjectPtr<ACanli>, FKesf> Kesf;
	static constexpr double TUT_XEBER = 25;
	double TutQ = 0; ///< yer bizdədir, amma ətrafda düşmən qalıb: neçə saniyədir. TUT_XEBER-dən sonra dəstə qalanların yerini deyir
	UFUNCTION(NetMulticast, Unreliable) void KesfM(uint8 Teref, const TArray<ACanli *> &L);
	// topçu: 155 mm-lik batareyanın altı mərmisi
	int32 TopcuSay = 0;
	struct FUcan { FVector P; double T; bool bFit = false; };
	TArray<FUcan> Ucanlar;
	void TopcuCagir(ACanli *Kim, const FVector &P); ///< serverdə
	UFUNCTION(NetMulticast, Reliable) void TopcuM(const TArray<FVector_NetQuantize10> &P, const TArray<float> &T);
	// taktiki xəritə: dünya nöqtəsi <-> hava şəklində 0..1
	FVector2D XeriteNoqtesi(const FVector &P) const;
	FVector XeriteYeri(const FVector2D &U) const;
	/// Yerin səthi: (x, z) Godot metri, Y: relyefdən hündürlük (mərtəbə, qüllə)
	FVector YerTap(double X, double Z, double Y = 0) const;

private:
	UPROPERTY(ReplicatedUsing = OnRep_Nt) FOyunNet Nt;
	UFUNCTION() void OnRep_Nt();
	UFUNCTION(NetMulticast, Reliable) void MesajM(const FString &Kim, const FString &Mt);
	UFUNCTION(NetMulticast, Unreliable) void AtisM(const TArray<FAtisNet> &L);
	UFUNCTION(NetMulticast, Reliable) void PartlayisM(FVector_NetQuantize100 P, float Tnt, float Polad, bool bTop);
	TArray<FAtisNet> Atislar;
	void XeberElave(const FString &Kim, const FString &Mt);
	void NetYaz();
	void KlientQur();
	void Techizat();
	bool bQurulub = false;
	AOyuncu *OyuncuQoy(class ATaktikiNezaret *C);
	void OyuncularYenile(double Dt);
	// komanda döyüşü
	void KomandaYenile(double Dt);
	void BotQoy(int32 Teref);
	FVector Canlanma(int32 Teref) const;
	FVector GizliYer(const FVector &M, double R, int32 Teref) const; ///< M ətrafında düşmənə görünməyən, çatılan yer
	void Oldu(ACanli *Olen);
	double BotT = 0, BotGoz[2] = {};
	int32 BotNo = 0;
	UPROPERTY() TObjectPtr<AOyuncu> O;
	UPROPERTY() TObjectPtr<class ACameraActor> MenyuKam;
	TWeakObjectPtr<AStansiya> St;
	int32 Nomre = 0, SonDus = 0;
	double TakviyeT = -1, XalT = 0, TutT = 0, TutXeberT = 0;
	int32 TutSay = 0; ///< son xəbərdə deyilən say
	void QalanlariDe(const FVector &P, double R, double Dt);
	void PlanCek();
	TWeakObjectPtr<ACanli> TopcuKim;
	void TopcuYenile(double Dt);
	int32 IsiqSay = 3; ///< düşmənin qalan işıq raketləri
	double IsiqT = -1;
	void IsiqYenile(double Dt);
	bool bCixNisan = false, bNetice = false;
	void Qur();
	void MenyuQur();
	double SonDalgaV = 0;   ///< son dalğanın çağırıldığı vaxt
	bool bCekildi = false; ///< "düşmən geri çəkildi" xəbəri verilib
	void DalgaCagir();
	void HedefYenile(double Dt);
	void DusHerkes(AMasin *M);

public:
	void Bitir(bool b, const FString &Niye = FString()); ///< əməliyyatın sonu: uğur, yoxsa məğlubiyyət
};

/// Ekran məlumatı
UCLASS()
class TAKTIKI_API ATaktikiHud : public AHUD {
	GENERATED_BODY()
	UPROPERTY() TObjectPtr<class UFont> Srift;
public:
	virtual void DrawHUD() override;

private:
	double Fps = 0, K = 1, W = 1920, IlkT = -1, HazirT = -1;
	double XrMq = 0; ///< dairəvi xəritənin radiusu (m)
	int32 XrPil = 0; ///< O düyməsi: adi, geniş, yaxın
	bool Ek(const FVector &P, FVector2D &S) const;                                        ///< dünya (sm) -> ekran (1080-lik ölçü)
	void YerCevre(const TArray<FVector> &L, double En, const FLinearColor &C);
	TArray<FVector> CevreQur(const FVector2D &P, double R, int32 N) const;                ///< yerlə gedən çevrə, P: m
	void Dolu(const TArray<FVector2D> &L, const FLinearColor &C);
	void Ox(const FVector2D &C, double Dr, double R, const FLinearColor &Rg);
	void MiniXerite(const ATaktikiOyun *G, const AOyuncu *O);                             ///< yuxarıda dairəvi xəritə-kompas
	void ZerbeEkrani(const ATaktikiOyun *G, const AOyuncu *O);                            ///< öz atəşimizin xəbərdarlığı
	void BolmeEkrani(const AOyuncu *O, const class ABolme *B);                            ///< artilleriyaçı, operator, pilot
	void BolmeNisanlari(const AOyuncu *O);
	void BolmeSilahlari(const class ABolme *B, const FString &Hal, const FLinearColor &C, double Dolu01);
	void BolmeSecimi(const class ABolme *B);
	void Perde(const ATaktikiOyun *G); ///< başlanğıc: şeyder və teksturalar hazır olana qədər gözlədir
	static constexpr double H = 1080;
	void Yaz(const FString &S, double X, double Y, int32 Olcu, const FLinearColor &C, int32 Duz = 0, bool bQalin = false); ///< Duz: 0 sol, 1 orta, 2 sağ
	void Qutu(double X, double Y, double En, double Hun, const FLinearColor &C);
	void Xett(double X0, double Y0, double X1, double Y1, double En, const FLinearColor &C); ///< pikseldə
	void Retikul(double Cx, double Cy);
	void Kompas(const ATaktikiOyun *G);
	void Hedefler(const ATaktikiOyun *G);
	void SizmaEkrani(const ATaktikiOyun *G, const AOyuncu *O); ///< həyəcan göstəricisi, kimin gördüyü
	double QurguSiyahisi(const ATaktikiOyun *G, double Y);     ///< vəzifənin altında qurğular
	void DurbinEkrani(const AOyuncu *O);
	void Dostlar(const ATaktikiOyun *G);
	void Silah(const AOyuncu *O);
	void Veziyyet(const AOyuncu *O);
	void YaraYaz(const AOyuncu *O); ///< yaralananda nə baş verdiyi və nə etmək lazım olduğu
	void Merkez(const ATaktikiOyun *G, const AOyuncu *O);
	void Hesab(const ATaktikiOyun *G);    ///< Tab: oyunçular və xal
	void Yazisma(const ATaktikiOyun *G);  ///< söhbət və kimin danışdığı
	void Canlanma(const ATaktikiOyun *G); ///< həlak olanda gözləmə
	void DronEkrani(const AOyuncu *O);
	void TexnikaEkrani(const AOyuncu *O, const class ATexnika *T); ///< içində oturduğu maşın: nişangah, sursat, zədə
	void HavaEkrani(const AOyuncu *O, const class AHava *M);       ///< desant helikopterində
	void DestekEkrani(const ATaktikiOyun *G, const AOyuncu *O);    ///< çağırıla bilən topçu və aviasiya
	void Cevre(double X, double Y, double R, double En, const FLinearColor &C, int32 N = 40); ///< pikseldə
	void Xerite(const ATaktikiOyun *G, const AOyuncu *O);
	void Dunyada(const FVector &P, const FLinearColor &C, const FString &Ad, double Olcu = 8); ///< dünyadakı nöqtənin romb nişanı və məsafəsi
};
