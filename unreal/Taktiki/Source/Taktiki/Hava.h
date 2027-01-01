#pragma once
#include "Obyekt.h"
#include "Hava.generated.h"

class AEsger;
class ATexnika;
class UCameraComponent;
class UAudioComponent;

enum class EHava : uint8 { MI17, MI24, SU25, PUA, SAY };
struct FHavNov {
	const TCHAR *Ad, *Model;
	double Suret, Hund;   ///< seyr sürəti (m/s) və yerdən hündürlük (m)
	double Tecil;         ///< m/s²
	double Zireh;         ///< mm: daha az deşən güllə təsir etmir
	double R;             ///< ölçü (m)
};
TAKTIKI_API const FHavNov &HavNov(EHava N);

/// Helikopter, hücum təyyarəsi və pilotsuz aparat. Uçuş kinematikdir: tapşırıqdan istənilən sürət, ondan təcil və meyl çıxır.
UCLASS()
class TAKTIKI_API AHava : public AActor, public IHedef {
	GENERATED_BODY()
public:
	AHava();
	static AHava *Yarat(UWorld *W, EHava Nov, int32 Teref, const FVector2D &P, double Hund, double Yaw); ///< P: yerli x, z (m)
	static const TArray<AHava *> &Hami(const UWorld *W);
	enum EIs : uint8 { GOZLE, ENIS, ATIL, HUCUM, DOVRE, GET };

	EHava Nov = EHava::MI17;
	int32 Teref = 0, No = 0;
	FString Ad;
	EIs Is = GOZLE;
	double Can = 1;
	bool bDagildi = false, bYerde = false;
	const FHavNov &N() const { return HavNov(Nov); }
	bool Sagdir() const { return !bDagildi; }
	bool Heli() const { return Nov == EHava::MI17 || Nov == EHava::MI24; }
	double YerdenHund() const; ///< m
	FVector V = FVector::ZeroVector; ///< m/s

	// tapşırıqlar. Nöqtələr yerli x, z (m)
	void Enis(const TArray<FVector2D> &Yol);                     ///< axırıncı nöqtəyə enib desantı boşaldır
	void Atil(const TArray<FVector2D> &Yol);                     ///< axırıncı nöqtənin üstündə paraşütlə atır
	void Hucum(const FVector2D &Hara, int32 Gedis = 3);          ///< hədəfə bir neçə gediş
	void Dovre(const FVector2D &Hara, double R, double San);     ///< PUA: hədəfin üstündə dövrə
	void Get(double Yaw);                                        ///< döyüş sahəsini tərk edir
	void Vur_(const FVector &P);                                 ///< PUA: göstərilən yerə idarə olunan bomba (sm)
	int32 Bomba = 4;

	// desant
	UPROPERTY() TObjectPtr<AOyuncu> Oy;
	UPROPERTY() TArray<TObjectPtr<AEsger>> Icinde;
	void Mindir(AOyuncu *O, const TArray<AEsger *> &L);
	double CatmaT() const; ///< enişə/atılmaya qalan təxmini vaxt (s)
	bool bYasil = false;   ///< atılmaq olar
	void Dondur(double X, double Y);
	void OyuncuCix();      ///< yerdə düşür, havada paraşütlə atılır

	void Vur(double Ag, const FVector &P, ACanli *Kim);
	bool Tele() ; ///< istilik tələləri buraxır. Qaytarır: raketi aldada bildimi
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type R) override;
	virtual void Tick(float Dt) override;
	virtual void GulleDeydi(const FGulle &B, double Derinlik) override;
	virtual void Partladi(double Kpa, const FVector &P, ACanli *Kim) override;
	UPROPERTY() TObjectPtr<UCameraComponent> Kam;

private:
	UPROPERTY() TObjectPtr<USceneComponent> Kok;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Govde;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Perv;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Quyruq;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Sassi;
	UPROPERTY() TObjectPtr<UAudioComponent> Ses1;
	FVector P = FVector::ZeroVector, A = FVector::ZeroVector; ///< m, m/s²
	int32 KobS = 0;
	double AtT2 = 0, KobT2 = 0;
	double Yaw = 0, Tg = 0, Kren = 0, PerA = 0, IsT = 0, AtT = 0, TeleT = 0, SesG = 0, BosT = 0, KobT = 0, TozT = 0, DusT = 0;
	TArray<FVector2D> Yol;
	int32 Yi = 0, Gedis = 0, Faza = 0, Sira = 0;
	FVector2D Hd = FVector2D::ZeroVector;
	double DvR = 1200, DvT = 0, YawGet = 0;
	TWeakObjectPtr<AActor> HdA;
	double BaxYaw = 0, BaxPit = -10;
	FVector QovK = FVector::ZeroVector;
	void Qur(EHava N, int32 T);
	double YerZ(double X, double Y) const;
	void HeliUc(double Dt);
	void TeyyareUc(double Dt);
	void PuaUc(double Dt);
	void Dus(double Dt);
	void Get_(const FVector &Vh, double YawH, double Dt);
	double AraHund(const FVector2D &Yon, double Uz) const; ///< qarşıdakı ən hündür yer (m)
	AActor *HedefTap(const FVector2D &M, double R, bool bZireh) const;
	void Bosalt(double Dt);
	void Raket(const FVector &Yon);
	void Kamera(double Dt);
	void Gorunus(double Dt);
};

/// İdarə olunan raket və bomba: tank əleyhinə, zenit, PUA-nın bombası
UCLASS()
class TAKTIKI_API ARaket : public AActor {
	GENERATED_BODY()
public:
	enum ENov : uint8 { TEQR, ZENIT, MAM, BOMBA };
	ARaket();
	/// P: sm. Hedef boşdursa, Yer nöqtəsinə uçur. Oy: oyunçunun idarə etdiyi raket (nişangahın baxdığı yerə gedir)
	static ARaket *At(UWorld *W, ENov N, int32 Teref, const FVector &P, const FVector &Yon, AActor *Hedef, const FVector &Yer, AOyuncu *Oy, AActor *Atan, const FVector &V0 = FVector::ZeroVector);
	virtual void Tick(float Dt) override;

private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Mesh;
	UPROPERTY() TObjectPtr<class UPointLightComponent> Isiq;
	ENov Nov = TEQR;
	int32 Teref = 0;
	TWeakObjectPtr<AActor> Hd, Atan;
	TWeakObjectPtr<AOyuncu> Oy;
	FVector P = FVector::ZeroVector, V = FVector::ZeroVector, Yer = FVector::ZeroVector; ///< m
	double Yas = 0, IzM = 0, EnYaxin = 1e9;
	bool bAldandi = false, bYoxlandi = false;
	void Partla(const FVector &Q, AActor *Kime, const FVector &Yon);
};
