#pragma once
#include "Canli.h"
#include "Oyuncu.generated.h"

class UCameraComponent;
class USkeletalMeshComponent;
class USpotLightComponent;
class ADron;

/// Birinci şəxs: hərəkət, duruşlar, silahın geri təpməsi, daraq dəyişmə, gecə görmə cihazı, istilik kamerası, lazer, dron və topçu.
UCLASS()
class TAKTIKI_API AOyuncu : public ACanli {
	GENERATED_BODY()
public:
	AOyuncu(const FObjectInitializer &O);
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	virtual FVector Goz() const override;
	virtual void Bastir(double X) override;
	virtual void Zirehe(double Enerji, const FGulle &B) override;
	virtual void Vuruldu(const FGulle &B, int32 Zona, const FVector &Impuls, const FVector &P) override;
	virtual void Yixil(const FVector &Impuls, int32 Zona, const FVector &P) override;
	virtual void Deydi(ACanli *K, double M) override;
	virtual void PawnClientRestart() override; ///< bu kompüterin oyunçusu oldu

	// şəbəkə: hərəkət və silah oyunçunun öz kompüterində, yara və əşyalar serverdədir
	bool Yerli() const { return bYerli; }
	UFUNCTION(Server, Unreliable) void ServerHal(const FCanliNet &N);
	UFUNCTION(Server, Reliable) void ServerAtis(uint8 No, bool bSs, FVector_NetQuantize100 P, FVector_NetQuantize100 V, bool bIzli);
	UFUNCTION(Server, Reliable) void ServerDeydi(const FDeymeNet &N);
	UFUNCTION(Server, Reliable) void ServerMermi(uint8 No, FVector_NetQuantize100 P, FVector_NetQuantizeNormal Yon, FVector_NetQuantize100 Arxa);
	UFUNCTION(Server, Reliable) void ServerQumbara(FVector_NetQuantize100 P, FVector_NetQuantize100 V, bool bTs);
	UFUNCTION(Server, Reliable) void ServerYuk(FVector_NetQuantize100 P, FVector_NetQuantizeNormal N, AActor *Hara);
	UFUNCTION(Server, Reliable) void ServerYukPartlat();
	UFUNCTION(Server, Reliable) void ServerEt(AActor *A);
	UFUNCTION(Server, Reliable) void ServerEmr(uint8 Emr, FVector_NetQuantize100 P, FVector_NetQuantizeNormal Yon);
	UFUNCTION(Server, Reliable) void ServerSari();
	UFUNCTION(Server, Reliable) void ServerHereket(uint8 K);
	UFUNCTION(Client, Reliable) void KlientSursat();
	UFUNCTION(Client, Unreliable) void KlientDeydi(bool bOldu, float Uzq);
	UFUNCTION(Client, Reliable) void KlientZerbe(bool bZireh, FVector_NetQuantizeNormal Yon);
	UFUNCTION(Client, Reliable) void KlientDalga(float Kpa);

	// ekran üçün
	struct FSlot {
		const FSilah *S = nullptr;
		bool bLule = true;
		int32 Rejim = 2; ///< 0 tək, 1 üçlü növbə, 2 avtomatik
		int32 Daraq = 0, Sifir = 100;
		TArray<int32> Ehtiyat;
	};
	/// Silahlar və təchizat. Birinci silah ələ alınır
	void Silahlandir(const TArray<FString> &Adlar, int32 Qm, int32 Ts, int32 Yk, bool bSusdurucu = false);
	void SilahDeyis(const FString &Esas, const FString &Tapanca); ///< döyüşdə silahxanadan başqa silah götürəndə
	void SursatVer(); ///< qutudan hər şeyi tamamla
	bool bSus = false; ///< əsas silahda səsboğucu
	class AActor *ElC() const { return ElH.Get(); }
	double ElT = 0; ///< F saxlanan vaxt
	TArray<TPair<double, double>> ZerbeYon; ///< {vaxt, dünya bucağı}: zərbənin gəldiyi tərəf
	double Hessas = 1; ///< siçan həssaslığı
	double BazaFov = 88;
	bool bIdare = true; ///< menyu açıq olanda söndürülür
	int32 Patronda() const { return W().Daraq + (W().bLule ? 1 : 0); }
	int32 Ehtiyat() const { return W().Ehtiyat.Num(); }
	const TCHAR *RejimAd() const;
	int32 Rejim() const { return W().Rejim; }
	int32 SifirM() const { return W().Sifir; }
	int32 Qumbara = 3, Tustu = 2, YukSay = 2;
	int32 Qoyulan() const;
	bool bDurbin = false; ///< səkkizqat durbin əlindədir
	double DurbinK = 0;   ///< 0..1
	double DurbinM = -1;  ///< lazer məsafəölçəni (m), -1: ölçülmür
	void DurbinQoy(bool b);
	bool Optikada() const { return Silah.Optikali() && nisan_k > .85; }
	double Mesafe() const { return OlcuM; } ///< lazer məsafəölçən (m), <0: söndürülüb
	bool bNisan = false;
	bool Doldurur() const { return DolU >= 0; }
	bool Cihaz() const { return bCihaz; }
	bool Lazer() const { return LzNov > 0; }
	virtual void LazerXetti(FVector &A, FVector &Yon) const override;
	virtual void Isti(bool b) override;
	/// İstilik kamerası (silahda və dronda ayrıca)
	bool Istilik() const { return Dronda() ? bDronIst : bIstilik; }
	void IstilikQoy(bool b);

	// dron: V buraxır, sonra görüntüsünə keçir və qayıdır
	UPROPERTY(ReplicatedUsing = OnRep_Dron) TObjectPtr<ADron> Dron;
	int32 DronSay = 1;
	bool Dronda() const; ///< ekranda dronun görüntüsüdür
	void DronaKec(bool b);
	void DronBitdi(bool bSag); ///< pilotun kompüterində: qayıtdı və ya itdi
	UFUNCTION(Server, Reliable) void ServerDron(FVector_NetQuantize100 P, float Yaw);
	UFUNCTION(Server, Unreliable) void ServerKesf(const TArray<ACanli *> &L);
	UFUNCTION(Client, Reliable) void KlientDronItdi();
	UFUNCTION() void OnRep_Dron();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const override;

	// texnika, helikopter və paraşüt (Minik.cpp)
	UPROPERTY() TObjectPtr<AActor> Minik; ///< içində olduğu maşın və ya helikopter
	void Min(AActor *M);
	void Dus(const FVector &P, double Yaw); ///< ayaqların yeri (sm)
	void ParasutleAtil(const FVector &P, const FVector &V, double Yaw);
	virtual void YereEndi() override;
	bool DuymeIndi(const FKey &K) const { return Bas(K, true); }

	// topçu: N hədəfi göstərir, ikinci N təsdiq edir
	UFUNCTION(Server, Reliable) void ServerTopcu(FVector_NetQuantize100 P);
	double TopcuT = 0; ///< >0: təsdiq gözlənilir (s)
	FVector TopcuP = FVector::ZeroVector;
	bool bYaxinT = false; ///< öz adamlarımız təhlükəli zonadadır: atəş üçün bir dəfə də N lazımdır

	// taktiki xəritə (M)
	bool bXerite = false;
	FVector2D XrK = FVector2D(.5, .5); ///< göstərici, 0..1
	bool bIsare = false;
	FVector Isare = FVector::ZeroVector; ///< özünə qoyduğu nişan
	bool DuymeBasili(const FKey &K) const { return Bas(K, false); } ///< dronda və xəritədə də işləyir
	/// Gözdən və ya dronun kamerasından baxılan nöqtə
	bool BaxisYeri(FHitResult &H, double UzaqM, FVector *Yon = nullptr) const;
	double Yorgun = 0, DeyT = -9, ZerbeT = 0, SariT = 0;
	bool bOldurdu = false, bZirehe = false; ///< axırıncı dəyən güllə: öldürdü; zirehdə qaldı
	double NisanK() const { return nisan_k; }
	/// Nişan xəttinin dəydiyi yer. Hədəfin öz məsafəsi götürülür: xaç hədəfin bir az qabağında olanda arxadakı dağ yox
	struct FNisYer { FVector T = FVector::ZeroVector, V = FVector::ZeroVector; double M = -1, Tu = 0; TWeakObjectPtr<const AActor> Kim; };
	FNisYer NisanYeri(const FVector &A, const FVector &Y) const; ///< A: sm. T (m), V (m/s), M (m, <0: göy)
	FNisYer Nq;                                                  ///< nişan alanda xaçın altındakı yer
	enum ENisRejim { N_TAM, N_MESAFE, N_EL };
	int32 NisRejim = N_TAM; ///< hesablayıcı: hər şey, hədəfin hərəkətindən başqa hər şey, əl ilə sıfırlama
	bool QabaqYeri(FVector &P) const;                            ///< N_MESAFE: gedən hədəfin qabağına nişan yeri (sm)
	FVector AtNis = FVector::ZeroVector;                         ///< axırıncı atışın nişan nöqtəsi (m)
	bool bAtNis = false;
	FVector NisanXetti() const;                                  ///< ekrandakı xaçın və ya nöqtənin istiqaməti
	double NisanXetasi(const FVector &P) const; ///< nişan xətti ilə P nöqtəsi arasındakı bucaq (rad)

	// ---------- hərəkət (Hereket.cpp) ----------
	enum class EHer : uint8 { Yer, Surus, Asma };
	struct FHer {
		EHer Hal = EHer::Yer;
		FVector2D Get = FVector2D::ZeroVector; ///< istənilən istiqamət: x sağ, y irəli
		bool bQac = false, bSakit = false, bUst = false;
		double Hiz = 0, Faza = 0;                                  ///< üfüqi sürət (m/s); addım sayı, tam ədəd ayağın yerə dəydiyi andır
		double TulT = -9, BosT = -9, YerT = -9, AsTap = -9;                   ///< Boşluq basılan, axırıncı dəfə yerdə olunan vaxt
		double SurT = 0, SurSes = 0;                               ///< sürüşmə
		double AsU = 0, AsM = .6, AsH = 0, AsZ = 0, AsV = 0;       ///< maneədən aşma: gedişi 0..1, müddəti, hündürlük (m)
		FVector A0 = FVector::ZeroVector, A1 = FVector::ZeroVector, Kn = FVector::ZeroVector; ///< ayaqların başlanğıc və son yeri, əlin tutduğu kənar (sm)
		double YerZ = 0;                                           ///< axırıncı dəfə yerdə olanda ayağın hündürlüyü (sm)
		double HundV = 0, KamY = 0, KamV = 0, Pille = 0, PilleV = 0;   ///< kameranın yayları (m)
		FVector YvEv = FVector::ZeroVector;
		FVector2D IvM = FVector2D::ZeroVector, IvV = FVector2D::ZeroVector; ///< gövdənin ətaləti: irəli, sağa (m)
		double Cald = 0, YawEv = 0;                                ///< silahın hərəkətdən sonrakı qərarsızlığı
		double Yel = 0, YanM = 0, SurM = 0, AsM_ = 0, HavaV = 0, Divar = 0;
	} Her;
	virtual void Landed(const FHitResult &Hit) override;
	UFUNCTION(Server, Reliable) void ServerDus(float V); ///< hündürdən düşdü (m/s)

	// avtomatik sınaq üçün idarə
	struct FSinaq { bool bVar = false; FVector2D Get = FVector2D::ZeroVector; bool bQac = false, bNisan = false, bAtes = false, bEl = false; int32 Durus = -1; } Sn;
	void Deyis(int32 I);      ///< silahı dəyiş
	void QumbaraAt(bool bTs); ///< qumbara və ya tüstü
	bool YukYeri(FHitResult &H) const;
	void YukQoy();            ///< partlayıcı yükü qarşıdakı səthə yapışdır
	void YukPartlat();
	void Sifirla(int32 M);
	virtual void Dalga(double Kpa, const FVector &P, ACanli *Kim) override;
	void Bax(double Yaw, double PitchRad) { SetActorRotation(FRotator(0, Yaw, 0)); meyl = PitchRad; }
	void CihazQoy(bool b);
	double AddimM() const { return Govde.addim_m; } ///< bir addımın uzunluğu (m)
	void LazerQoy(int32 Nov); ///< 0 yox, 1 görünən, 2 infraqırmızı
	void Doldur();

protected:
	virtual void GorunusQur() override;
	virtual void AddimSesi(double Hz) override;

private:
	bool bYerli = false;
	double NetT = 0;
	void YerliQur();
	void UzaqTick(float Dt);
	void NetYaz(double Dt);
	void ZerbeEffekti(bool bZireh, const FVector &Yon);
	void BedenIsi(double Dt); ///< serverdə: qanaxma, huşunu itirəndə yoldaşın köməyi
	bool bHusEv = false;
	double HusK = 0; ///< ekranın qaralması 0..1
	void DalgaEffekti(double Kpa);
	void EmrVer(int32 Emr, const FVector &P, const FVector &Yon);
	UPROPERTY() TObjectPtr<UCameraComponent> Kam;
	UPROPERTY() TObjectPtr<USkeletalMeshComponent> Qollar;
	UPROPERTY() TObjectPtr<USkeletalMeshComponent> OzBeden; ///< aşağı baxanda görünən öz gövdəsi və ayaqları (başsız, qolsuz)
	UPROPERTY() TObjectPtr<UEsgerAnim> OzAnim;
	void OzBedenIsi();
	UPROPERTY() TObjectPtr<UEsgerAnim> QolAnim;
	UPROPERTY() TObjectPtr<USpotLightComponent> Iq;     ///< infraqırmızı işıqlandırıcı (yalnız cihazda görünür)
	UPROPERTY() TObjectPtr<class UStaticMeshComponent> LzMesh; ///< silahın yanındakı lazer qutusu
	gd::Skeleton3D QolS;
	gd::Skelet qs;
	gd::Transform3D QolT;

	TArray<FSlot> Slot;
	int32 Sl = 0, DeyHedef = -1;
	FSlot &W() { return Slot[Sl]; }
	const FSlot &W() const { return Slot[Sl]; }
	void Sec(int32 I);
	double HundHedef() const;
	void HereketIsi(double Dt);
	bool MinikIsi(double Dt);
	double KulekT = 0;
	void KameraIsi(double Dt);
	UFUNCTION() void HereketBitdi(float Dt, FVector EvYer, FVector EvSur);
	bool AsmaTap();
	void AsmaIsi(double Dt);
	void SurusBasla(bool bUzan);
	void SurusIsi(double Dt);
	void AddimCal(double Db, double Ton);
	bool bCtrl = false, bSurQ = false;
	void Kapsul(double Dt); ///< kapsulun hündürlüyü duruşa görə
	void GilzAt();
	double DeyVaxt = 0, SurguT = -1, AtT = -1, OlcuM = -1, QoyT = -1;
	bool bAtildi = false, bAtTustu = false, bOlcu = false;
	bool bTetik = false, bCihaz = false, bHazir = false;
	bool bIstilik = false, bDronIst = false, bDronBax = false, bDronGozle = false;
	void GorunusYenile(); ///< ekranın rejimi: gözlə, gecə cihazı, istilik
	void DronDuyme();
public:
	void TopcuDuyme();
	bool DestekIsi();                 ///< N basılandan sonra 1-4 dəstəyin növünü seçir. Qaytarır: rəqəm düymələri məşğuldur
	bool HedefYeri(FVector &P) const; ///< baxılan yer: yaxında binalar, uzaqda relyef (sm)

private:
	void XeriteIsi();
	void LazerQutusu();
	gd::Vector3 LazerYeri() const;
	bool Bas(const FKey &K, bool bIlk) const;
	int32 YeniN = 0, TmQ = 3, TmT = 2, TmY = 2;
	TWeakObjectPtr<AActor> ElH;
	double ElAxtar = 0;
	UPROPERTY() TObjectPtr<class UStaticMeshComponent> SusMesh;
	void ElIsi(double Dt);
	void Emrler();
	double DolU = -1, DolT_ = 2.3;
	bool bDolBos = false, bCixdi = false, bOturdu = false, bBagla = false;
	int32 TekF = 0, SalvoQ = 0;         ///< tək-tək doldurmanın fazası; üçlü növbədə qalan atış
	bool bTekSon = false, bGilzVar = false;
	double BarabanA = 0, BarabanH = 0;  ///< barabanın bucağı və hədəfi
	void LuleyeVer();
	bool SusQ() const { return Silah.bSusqun || (bSus && Sl == 0 && Silah.SusOlar()); }

	// silahın fizikası (Godot versiyasındakı adlarla)
	struct FZrb { double t, om, g; };
	TArray<FZrb> zrb;
	double t = 0, ates_t = 0, son_at = -9, meyl = 0, yigi = 0, nisan_k = 0, sars = 0, teti_k = 0, surgu_g = 0, qk = 0, yan_e = 0, hund = 1.66, egil = 0;
	double FovQ = 0, geri = 0, geri_v = 0, burul = 0, burul_v = 0, nefes_t = 0, nefes_borc = 0, sifir_b = 0, OtaqT = 0;
	int32 salvo = 0;
	gd::Vector2 tepme, tepme_v, yer_, yer_v, sirg, gecik, gec_v;
	gd::Vector3 mp, mr;
	gd::Transform3D SilahM; ///< silahın kamera fəzasındakı yeri

	bool Basili(const FKey &K) const;
	bool Indi(const FKey &K) const;
	void AtisCehdi(bool bIlk);
	void AtesXetti(FVector &A, FVector &Yon, FNisYer &N) const;
	void SilahYenile(double Dt, bool bTut, double Hiz, bool bQac);
	void ModelYenile(double Dt, double Hiz, bool bQac);
	void Mexanizm(double Dt);
	double Kuy(double A, double B) const { return FMath::PerlinNoise2D(FVector2D(A + 13.7, B + 5.3)); }
	double S3(double A, double B, double C) const { return Durus == 0 ? A : (Durus == 1 ? B : C); }
};
