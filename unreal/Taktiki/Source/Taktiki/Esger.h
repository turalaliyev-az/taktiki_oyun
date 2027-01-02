#pragma once
#include "Canli.h"
#include "Obyekt.h"
#include "Esger.generated.h"

class USpotLightComponent;

/// Əsgərin spawn məlumatı
struct FEsgerQur {
	FString Silah = TEXT("M4A1"), Ad;
	int32 Model = 1, Sira = 0, Teref = 1;
	TArray<FVector> Marsrut;
	bool bSabit = false, bFener = false, bCihaz = false;
	bool bTibbci = false, bZabit = false, bGirov = false;
	bool bHucum = false;           ///< dalğa: birbaşa Hucum nöqtəsinə gedir
	bool bBot = false;             ///< komanda döyüşünün botu: dəstəyə tabe deyil
	FVector Hucum = FVector::ZeroVector;
	double Bacariq = 1;            ///< nişan səhvinin bölməsi
	int32 Qumbara = -1;            ///< -1: özü seçir
	bool bSus = false;             ///< səsboğucu
};

/// Süni intellektli əsgər: növbə, şübhə, örtükdən döyüş, yaralanma; bizim dəstə (əmrlərlə) və girov.
UCLASS()
class TAKTIKI_API AEsger : public ACanli, public IElCat {
	GENERATED_BODY()
public:
	static inline bool bKor = false; ///< yoxlama rejimi: heç kimi görmür, eşitmir
	enum EHal : uint8 { NOVBE, SUBHE, DOYUS, YERDE, IZLE, DUR, GET, GIROV };
	enum EFaza : uint8 { YOX, DIKS, QAC, GIZLI, PIK, ATES, QAYIT, ACIQ, YOXLA, AT, QACQ };
	enum EMovqe : uint8 { M_YOX, M_UST, M_YAN, M_GOZLE };
	struct FMovqe { EMovqe Tip = M_YOX; FVector Yer = FVector::ZeroVector, Pik = FVector::ZeroVector; explicit operator bool() const { return Tip != M_YOX; } };

	AEsger(const FObjectInitializer &O);
	/// Spawn-dan dərhal sonra
	void Qur(const FEsgerQur &Q);
	static AEsger *Yarat(UWorld *W, const FVector &Ayaq, double Yaw, const FEsgerQur &Q);
	bool bZabit = false, bTibbci = false, bGirov = false, bAzad = false; ///< bAzad: girov xilas olunub
	bool bDeste = false; ///< oyunçunun dəstəsindədir (əmrlərə tabedir). Komanda döyüşündəki botlar öz başına vuruşur
	void HucumYeri(const FVector &P) { HucumYer = P; }
	/// Dəstəyə əmr. P: GET və BASDIR üçün nöqtə
	void Emr(EHal H, const FVector &P = FVector::ZeroVector);
	/// Komandir başqa bölmədədir: dəstə öz başına plan üzrə gedir. true: yenə komandirin arxasınca
	void DesteQoy(bool b);
	void ZonadanQac(const FVector &P, double San) { ZonaP = P, ZonaT = San, UzanT = 0; } ///< zərbə zonasından çıx (sm)
	void Yat(double San) { UzanT = San, ZonaT = 0; }                                    ///< partlayışa az qalıb: yerə uzan
	void Basdirma(const FVector &P, double San);
	void AzadEt();
	virtual FString ElYazi() const override { return TEXT("girovu azad et"); }
	virtual void Et(AOyuncu *O) override { AzadEt(); }
	virtual bool Hazirdir() const override { return bGirov && !bAzad && Sagdir(); }
	virtual double ElMuddet() const override { return 2.2; }
	static inline bool bAtesIcaze = true; ///< bizim dəstəyə atəş icazəsi
	bool Doyuscu() const { return Sagdir() && Hl != YERDE && !bGirov; }
	bool Sabitdir() const { return bSabit; }
	bool Hucumda() const { return bHucum; }
	void HucumaKec(const FVector &P); ///< əks-hücum: növbəni atıb verilən yerə gedir
	const ACanli *HedefC() const { return Hedef.Get(); }
	EHal Hal() const { return Hl; }
	EFaza Faza() const { return Fz; }
	bool Gorur() const { return bGorur; }
	double GormeK(const ACanli *K) const { const double *A = Gorme.Find(const_cast<ACanli *>(K)); return A ? *A : 0; } ///< bu adamı nə qədər seçib: 1 - gördü
	static inline bool bGizli = false;   ///< kəşfiyyat: düşmən səssiz atəşi yalnız şübhə kimi qəbul edir, dəstə hədəfləri bölüşür
	static inline bool bBirlikde = false; ///< kəşfiyyat: dəstə komandirin atəşi ilə eyni anda nişandakı hədəfə atır
	void Xeber(const FVector &P, double XetaM);
	/// Səs eşidildi (atəş, addım). GucM: eşidilmə məsafəsi
	void SesEsitdi(const FVector &P, double GucM);
	void Icerde(AActor *M);                            ///< texnikanın içinə
	void Cole(const FVector &P, double Yw);            ///< texnikadan düşür (ayaqların yeri, sm)
	void Parasut(const FVector &P, const FVector &V);  ///< helikopterdən atılır
	virtual void YereEndi() override;
	void TexnikaGor(class ATexnika *T);                ///< qumbaraatanla vurmaq üçün
	bool TexnikayaAtir() const { return bTex; }
	bool DronaAtir() const { return bDrn; }
	void DronEsitdi(class ADron *D); ///< yaxındakı dronun vızıltısı: axtarır, görəndə atır

	virtual void Tick(float Dt) override;
	virtual void BasdiGulle(double X, const FGulle &B) override;
	virtual void Zirehe(double Enerji, const FGulle &B) override;
	virtual void Vuruldu(const FGulle &B, int32 Zona, const FVector &Impuls, const FVector &P) override;
	virtual void Dalga(double Kpa, const FVector &P, ACanli *Kim) override;

protected:
	virtual void GorunusQur() override;

private:
	void UzaqTick(float Dt); ///< müştəri kompüterində: yalnız görünüş
	void NetYaz();
	int32 Sira = 0;
	TArray<FVector> Marsrut;
	int32 Mi = 0;
	bool bSabit = false, bGorur = false, bDon = false;
	EHal Hl = NOVBE;
	EFaza Fz = YOX;
	double FzT = 0, BaxT = 0, DusT = 0, GozT = 0, AtesT = 0, NisanT = 0, DoldurT = 0, SariT = 0, YerdeT = 0, XeberT = 0;
	double Baxis = 0, EvYaw = 0, Meyl = 0, SonVaxt = -99, GorVaxt = -99;
	double TixT = 0, YanT = 0, YanI = 1; ///< ilişmə: nə qədər tərpənmir, yana addımın vaxtı və tərəfi
	int32 TixSay = 0;
	FVector TixYer = FVector::ZeroVector;
	FVector TixSon = FVector(1e9); ///< əvvəlki kadrdakı yer: əsl sürət (maneənin içində mühərrik sürəti saxlayır)
	TMap<TWeakObjectPtr<ACanli>, double> Gorme; ///< hər hədəfin seçilmə yığımı
	TWeakObjectPtr<ACanli> Hedef;
	bool bCihaz = false, bHucum = false, bTemas = false, bGedir = false, bAtildi = false, bSozDedi = false;
	FVector HucumYer = FVector::ZeroVector, EmrYer = FVector::ZeroVector, TutYer = FVector::ZeroVector, BasdirYer = FVector::ZeroVector, Qv = FVector::ZeroVector;
	EHal SonHal = NOVBE;
	FVector ZonaP = FVector::ZeroVector;
	double ZonaT = 0, UzanT = 0;
	double BasdirT = 0, DurT = 0, MualiceT = 0, SonQ = -99, Bacariq = 1;
	int32 Qum = 0;
	FVector Ev = FVector::ZeroVector, SonYer = FVector::ZeroVector, Axt = FVector::ZeroVector;
	bool bSonYer = false, bNis = false;
	FMovqe Mv;
	int32 Raket = 3; ///< ağır silahda qalan doldurma
	int32 Daraq = 30, Salvo = 0, SalvoM = 3, PikSay = 0, PikMaks = 2, PikD = 0;
	TArray<FVector> Yol;
	int32 Yi = 0;
	double YolBosT = 0; ///< yol tapılmayıb: bu vaxta qədər yenidən axtarılmır
	FVector YolHedef = FVector(1e9);
	double AddimM = 0, Tq = 0;
	UPROPERTY() TObjectPtr<USpotLightComponent> Fener;
	bool bFenerli = false;
	TWeakObjectPtr<class ADron> Drn;
	double DrnT = 0;  ///< dronu yaddan çıxarana qədər (s)
	bool bDrn = false; ///< bu kadrda drona nişan alır
	void DronaBax(double Dt, FVector &Ist);
	TWeakObjectPtr<class ATexnika> TexH;
	double TexT = 0;
	bool bTex = false;
	void TexnikayaBax(double Dt, FVector &Ist);

	double Vaxt() const;
	double Yaw(const FVector &P) const;
	double Mes(const FVector &P) const { return FVector::Dist2D(P, GetActorLocation()) / METR; }
	bool Acigam(double Hund) const;
	bool Bosdur(const FVector &A, const FVector &B) const; ///< arada görüşü kəsən yoxdur
	void Kec(EFaza F, double T) { Fz = F; FzT = T; }
	void Bax(double Dt);
	FVector Dusun(double Dt);
	FVector Novbe();
	FVector Dost(double Dt);
	FVector GirovHal();
	ACanli *Yarali() const;
	FVector Mualice(ACanli *X, double Dt);
	FVector DayaqYer() const;
	bool QumbaraHazir(double Uz, double Yas);
	void QumbaradanQac();
	int32 Hereketde() const;
	bool Yerinde(const FVector &P, double M) const { return Mes(P) < M; }
	FVector Subhe();
	FVector Doyus(double Dt);
	void Qerar();
	FMovqe MovqeTap(const FVector &Merkez, double R);
	FVector Yeri(const FVector &P, double Hiz);
	FVector Addimla(const FVector &P, double Hiz) const;
	void Ates(double Dt);
	void Doldur();
	void EhtiyatSilah();
	double DoldurM() const; ///< doldurma vaxtı (s)
	double AtesM() const;   ///< silahın təsirli məsafəsi (m)
};
