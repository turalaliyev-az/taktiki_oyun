#pragma once
#include "Obyekt.h"
#include "Texnika.generated.h"

class AEsger;
class UCameraComponent;

enum class ETex : uint8 { TANK, PDM, OSA, TOP, RSZO, S1, S3, MINA, TOS, SMERC, YUK, SAY };
/// Yerüstü texnikanın göstəriciləri. Zireh: mm polad ekvivalenti
struct FTexNov {
	const TCHAR *Ad, *Model;
	double Suret, Geri, Tecil, Donme;      ///< m/s, m/s, m/s², °/s
	double QulleD, LuleD, LuleAlt, LuleUst; ///< °/s, °/s, °, °
	double En, Uz, Hund;                   ///< yarım en, yarım uzunluq, hündürlük (m)
	double Alin, Yan, Arxa, Dam;
	bool bTirtil;
	double Gorus;                          ///< hədəfi seçmə məsafəsi (m)
};
TAKTIKI_API const FTexNov &TexNov(ETex T);

/// Mərminin uçuş cədvəli: M metrdə uçuş vaxtı (s) və düşmə (m)
struct FUcusM { double T, Dusme; };
TAKTIKI_API FUcusM MermiUcusu(FName Patron, double M);

/// Tank, PDM, zenit kompleksi, artilleriya və yük maşını. Relyef üzərində öz asqısı ilə gedir, qülləsi sabitləşdirilib, zirehi tərəflərə görə hesablanır.
/// İdarə: süni intellekt (verilən yol və gördüyü hədəflər) və ya içinə minən oyunçu
UCLASS()
class TAKTIKI_API ATexnika : public AActor, public IHedef, public IElCat {
	GENERATED_BODY()
public:
	ATexnika();
	static ATexnika *Yarat(UWorld *W, ETex Nov, int32 Teref, const FVector2D &P, double Yaw); ///< P: yerli x, z (m)
	static const TArray<ATexnika *> &Hami(const UWorld *W);

	ETex Nov = ETex::TANK;
	int32 Teref = 1, No = 0;
	FString Ad;
	const FTexNov &N() const { return TexNov(Nov); }
	double Can = 1;
	bool bDagildi = false, bDayanib = false /* hərəkət hissəsi sıradan çıxıb */, bSilahsiz = false;
	bool Sagdir() const { return !bDagildi; }
	bool bGozetci = true; ///< heyət ətrafı izləyir; kəşfiyyat əməliyyatında həyəcana qədər piyadanı axtarmır
	bool Susub() const { return bDagildi || (bSilahsiz && (Artilleriya() || Nov == ETex::OSA)); } ///< daha təhlükəli deyil: dağılıb, ya da atəş aça bilmir
	FString Hal() const;  ///< zədənin qısa adı, sağlamdırsa boş
	/// Yaxında partlayan iri mərminin qəlpələri. N: mərmidəki qəlpələrin sayı, R: məsafə (m), Iri: 15 kq-lıq mərmiyə nisbətən iriliyi
	void QelpeDeydi(double N, double R, double Iri, const FVector &P, ACanli *Kim);
	double V = 0;         ///< m/s, müsbət: irəli
	FVector Merkez() const { return GetActorLocation() + GetActorUpVector() * N().Hund * 55; }
	FVector NisanV = FVector::ZeroVector; ///< sürücünün nişan aldığı hədəfin sürəti (m/s)
	FVector SuretV() const { return GetActorForwardVector() * V; } ///< m/s

	// süni intellekt
	TArray<FVector2D> Yol; ///< yerli x, z (m)
	int32 Yi = 0;
	bool bSabit = false;   ///< mövqedədir: yerindən tərpənmir
	bool bAtes = true;     ///< atəşə icazə
	// qapalı mövqedəki batareya: hədəfi döyüş rəhbəri və ya oyunçu verir
	bool bBatareya = false;
	void Tusla(const FVector &Yon) { NisYon = Yon, TusT = 4; }
	double TusT = 0; ///< artilleriya sistemi tuşlayır: öz nişanını almır
	void BatareyaAtesi(FVector *Agiz = nullptr); ///< atəşin görüntüsü və səsi; mərmini artilleriya sistemi uçurur. Agiz: lülənin ucu (m)
	void Get(const TArray<FVector2D> &Y);
	AActor *Hedef() const { return Hd.Get(); }
	int32 TustuSay = 2;    ///< tüstü qumbaraatanının qalan yaylımı
	bool TustuAt();        ///< qabağa tüstü pərdəsi
	bool Reaktiv() const { return Nov == ETex::RSZO || Nov == ETex::TOS || Nov == ETex::SMERC; }
	bool Luleli() const { return Nov == ETex::TOP || Nov == ETex::S1 || Nov == ETex::S3 || Nov == ETex::MINA; }
	bool Artilleriya() const { return Luleli() || Reaktiv(); }
	bool Yerisiz() const { return Nov == ETex::TOP || Nov == ETex::MINA; } ///< özü gedə bilmir: yük maşını aparır
	static int32 BoruSay(ETex T) { return T == ETex::RSZO ? 40 : T == ETex::TOS ? 24 : T == ETex::SMERC ? 12 : 1; }
	void Kocur(const FVector2D &P, double Yw); ///< yerisiz silah yeni mövqeyə qoyulur (yerli m)
	void Gizlet(bool b);   ///< yük maşınının kuzovundadır
	FString XeberAd() const; ///< xəbərdə kiçik hərflə: "tank 2", amma "T-72 tankı"
	void Xeber(const FVector &P); ///< hədəfin yeri bildirildi: o tərəfə baxır

	// oyunçu
	UPROPERTY() TObjectPtr<AOyuncu> Surucu;
	void Min(AOyuncu *O);
	void Dus();
	int32 IcindeSay() const { return Icinde.Num(); }
	bool bElan = false; ///< dəstə bu düşmən maşınını gördüyünü artıq deyib
	bool bBelli = true; ///< xəritədə göstərilir: kəşfiyyat və ya dəstə görüb
	void Dondur(double X, double Y); ///< siçan (rad)
	bool bNisangah = false;          ///< nişançının optikası
	double Boyutme = 1;
	struct FSursat { FName Patron; const TCHAR *Ad; int32 Say; double Doldur; int32 Salvo; };
	TArray<FSursat> Srs;
	int32 Sc = 0;
	double DolT = 0;                 ///< doldurmağa qalan vaxt (s)
	double NisanM = 0;               ///< məsafəölçən (m)
	FVector NisanP = FVector::ZeroVector;
	double LuleXeta() const;         ///< lülənin nişan nöqtəsindən fərqi (rad)
	FVector LuleUcu() const;         ///< sm
	FVector LuleYonu() const;
	double QulleYaw() const { return QYaw; }

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type R) override;
	virtual void Tick(float Dt) override;
	virtual void GulleDeydi(const FGulle &B, double Derinlik) override;
	virtual void Partladi(double Kpa, const FVector &P, ACanli *Kim) override;
	/// Zərbə. Des: deşmə (mm), P: m, Yon: mərminin istiqaməti
	void Vur(double Des, const FVector &P, const FVector &Yon, ACanli *Kim, int32 KimTeref);
	virtual FString ElYazi() const override;
	virtual void Et(AOyuncu *O) override { Min(O); }
	virtual bool Hazirdir() const override;
	virtual double ElMuddet() const override { return .5; }
	virtual double ElUzaq() const override { return N().Uz * 100 + 260; }

	/// Aradan görünür: yaxında binalar və ağaclarla, uzaqda relyeflə
	static bool Gorunur(const UWorld *W, const FVector &A, const FVector &B, const AActor *Kim, const AActor *Kimi);
	UPROPERTY() TObjectPtr<UCameraComponent> Kam;

private:
	UPROPERTY() TObjectPtr<UBoxComponent> Qab;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Govde;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Ged[2];
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Qulle;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Lule;
	UPROPERTY() TObjectPtr<UAudioComponent> SesM;
	UPROPERTY() TObjectPtr<UAudioComponent> SesT;
	FVector2D P2 = FVector2D::ZeroVector; ///< yerli x, z (m)
	double Yaw = 0, Z = 0, ZV = 0, Faz[2] = {};
	FQuat Meyl = FQuat::Identity;
	double Yel = 0, YelV = 0, YanY = 0, YanV = 0, SonV = 0; ///< asqının yayları (dərəcə)
	double QYaw = 0, LPit = 0, Geri = 0;
	FVector NisYon = FVector::ForwardVector; ///< istənilən lülə istiqaməti (dünya)
	FVector HedefNq = FVector::ZeroVector;   ///< süni intellektin nişan nöqtəsi (sm)
	double BaxYaw = 0, BaxPit = -8;
	double QazI = 0, SukI = 0;
	bool bAt = false, bPul = false;
	double PulT = 0, SalvoT = 0;
	int32 SalvoQ = 0, BoruN = 0;
	TWeakObjectPtr<AActor> Hd;
	double HdT = 0, AxT = 0, GorT = 0, AtT = 0, BilT = 99, TikT = 0, GeriT = 0, RpgT = 0, TozT = 0, SesN = 0, RadarA = 0, DurT = 0, KecT = 0;
	FVector BilY = FVector::ZeroVector;
	FVector2D TikY = FVector2D::ZeroVector;
	int32 TikN = 0;
	double Lz = 1;      ///< nişan səhvinin əmsalı
	UPROPERTY() TArray<TObjectPtr<AEsger>> Icinde; ///< oyunçu ilə minən dəstə
	double GorKam = 0;
	FVector QulleU = FVector::ZeroVector, QulleD = FVector::ZeroVector; ///< partlayışda uçan qüllə: sürət (m/s), fırlanma (°/s)
	void Qur(ETex T, int32 Tr);
	void Idare(double Dt);
	void Suni(double Dt);
	void Surucu_(double Dt, bool bHedef, double M); ///< verilən yolla gedir
	bool Agir() const { return Nov == ETex::TANK || Nov == ETex::TOS; } ///< tank zirehi
	void ZedeDe();
	void Tab(const TCHAR *S); ///< zərbə heç nə etmədi: səbəbi
	int32 ZedeH = 0;          ///< artıq deyilən zədələr
	double TabT = 0;
	void HedefSec();
	void Hereket(double Dt);
	void Silah(double Dt);
	void Kamera(double Dt);
	void AtesAc();
	void Pulemyot(double Dt);
	void GorunusYenile(double Dt);
	bool Mane(const FVector2D &P, double Yw);
	double YerZ(double X, double Y) const; ///< m
	friend class AYuk; // gövdəyə qoyulan yük
	void Dagit(bool bSursat, ACanli *Kim);
	void Sarsil(const FVector &P); ///< m
	FVector Nisanla(const FVector &P, FName Patron, const FVector &Sr) const; ///< P-yə (sm) dəymək üçün lülə istiqaməti
};
