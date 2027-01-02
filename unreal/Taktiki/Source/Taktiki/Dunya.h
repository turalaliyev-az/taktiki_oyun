#pragma once
#include "Async/Future.h"
#include "Muhit.h"
#include "Qarabag.h"
#include "Dunya.generated.h"

class UYerMesh;
struct FYerVeri;

/// Bütün Qarabağ: kamera ətrafında dəqiq, uzaqda kobud çəkilən torpaq, ağaclar, binalar, yollar və su.
/// Dünyanın sıfır nöqtəsi döyüş yeridir (M0, H0), ona görə əsgər, güllə və yol tapma adi xəritələrdəki kimi işləyir.
UCLASS()
class TAKTIKI_API ADunya : public AActor {
	GENERATED_BODY()
public:
	ADunya();
	static ADunya *Al(const UObject *W); ///< bu xəritədə yoxdursa nullptr
	FVector2D M0 = FVector2D::ZeroVector; ///< sıfır nöqtəsinin Qarabağ koordinatı (m)
	double H0 = 0;
	bool bPlan = false;                   ///< planlama: yuxarıdan baxış, toqquşma və ot yoxdur
	double Doyus = 620;                   ///< ətrafında toqquşma olan döyüş sahəsinin yarım tərəfi (m)
	void Qur(const FVector2D &M, bool bPlanlama);
	bool Hazirdir() const { return bHazir; }
	double Pay() const; ///< yüklənmə 0..1
	bool Sakit() const; ///< gözləyən parça qalmayıb

	/// Oyun nöqtəsi (sm) <-> Qarabağ koordinatı (m)
	FVector2D Qb(const FVector &P) const { return FVector2D(P.X / METR + M0.X, P.Y / METR + M0.Y); }
	FVector Dn(const FVector2D &Q, double Ust = 0) const; ///< yerin üstündə
	/// Şüanın relyefə dəydiyi yer (sm): toqquşma torundan kənarda da işləyir
	bool YereSua(const FVector &A, const FVector &Yn, double M, FVector &C) const;
	double Hund(double X, double Z) const; ///< yerli x, z (m) -> yerli hündürlük (m)
	bool Suda(const FVector &P) const;
	/// Nöqtə (m, yerli) toqquşma toru olan döyüş sahəsindədir
	bool Toqqusur(const FVector &P) const { return bHazir && FMath::Abs(P.X) < Doyus - 4 && FMath::Abs(P.Y) < Doyus - 4; }
	/// Texnika ağacı yıxır. Yıxılmayan şeydirsə (daş, bina) false
	/// Qutudakı bütün binalar: xəritədəkilər və kəndlərə əlavə olunan dağılmış evlər (Qarabağ koordinatı). İstənilən axından çağırıla bilər
	static void Evler_(const FBox2D &B, TFunctionRef<void(const Qarabag::FBinaX &)> F);
	TArray<FVector> Aciq; ///< bitkisiz yerlər: eniş meydançası, top mövqeyi. x, y, radius (sm). Qur-dan əvvəl verilir
	bool AgacYix(class UPrimitiveComponent *C, int32 Sira, const FVector &V);
	/// Partlayış binaya zərər vurur. P: yerli m. Qaytarır: 0 heç nə, 1 zədələndi, 2 uçdu
	int32 BinaZerbe(const FVector &P, double Tnt, class ACanli *Sahib);
	struct FBinaHal { float Zd = 0; uint8 Hal = 0, Ter = 0; }; ///< Hal: 0 bütöv, 1 zədəli, 2 uçub. Ter: dağılan tərəf
	int32 BinaSay(int32 Hal) const;
	virtual void Tick(float Dt) override;
	virtual void EndPlay(const EEndPlayReason::Type R) override;

	struct FNetice { TSharedPtr<FYerVeri> Yer, Yol, Su; FVector Mk; };
	struct FBitkiN { TArray<TArray<FTransform>> T; };
	enum EBitki { AGAC0, AGAC1, AGAC2, AGAC3, KUKNAR, KOL0, KOL1, KOL2, KOL3, KOL4, DAS0, DAS1, DAS2, DAS3, DAS4, BITKI_SAY };
	enum { EV_SAY = 14 };

private:
	struct FDuyun { TFuture<FNetice> F; UYerMesh *C = nullptr, *Yol = nullptr, *Su = nullptr; bool bHazir = false, bGorunur = false, bLazim = false; FNetice N; };
	struct FHucre { TFuture<FBitkiN> F; TArray<class UInstancedStaticMeshComponent *> L; bool bHazir = false, bLazim = false; int32 Sev = 0; };
	TMap<uint64, TUniquePtr<FDuyun>> Yerler;
	TMap<FIntVector, TUniquePtr<FHucre>> Bitki, Ot, Evler; ///< z: dərəcə
	struct FTq { TFuture<TSharedPtr<FYerVeri>> F; UYerMesh *C = nullptr; FVector Mk; };
	TMap<FIntPoint, TUniquePtr<FTq>> Tq;
	UPROPERTY() TArray<TObjectPtr<UStaticMesh>> BitkiM;
	UPROPERTY() TArray<TObjectPtr<UStaticMesh>> OtM;
	UPROPERTY() TArray<TObjectPtr<UStaticMesh>> EvM;
	UPROPERTY() TArray<TObjectPtr<UStaticMesh>> EvZ; ///< hər ev üçün: +x tərəfi dağılmış, -x tərəfi dağılmış, uçmuş
	TMap<FIntPoint, FBinaHal> BinaYad;               ///< yeri (yarım metr) -> zərər: xana silinib yenidən qurulanda da qalır
	struct FCoken { class UStaticMeshComponent *C; FTransform T0; FVector Ox; double T = 0, H = 3; };
	TArray<FCoken> Coken; ///< hazırda uçan binalar
	void Cokdur(UStaticMesh *M, const FTransform &T, class ACanli *Sahib);
	UPROPERTY() TObjectPtr<UStaticMesh> Ortuk;
	UPROPERTY() TObjectPtr<class UMaterialInterface> YerMt;
	UPROPERTY() TObjectPtr<class UMaterialInterface> YolMt;
	UPROPERTY() TObjectPtr<class UMaterialInterface> YarpaqMt;
	UPROPERTY() TObjectPtr<class UMaterialInterface> SuMt;
	UPROPERTY() TObjectPtr<class UPhysicalMaterial> TorpaqFm;
	struct FYixilan { class UStaticMeshComponent *C; FTransform T0; FVector Ox; double T = 0; };
	TArray<FYixilan> Yixilan;
	TArray<FVector2D> Yixilmis; ///< yıxılan ağacların yeri (sm): parça yenidən qurulanda qayıtmasın
	bool bHazir = false, bQuruldu = false;
	double YenT = 0, BasT = 0, NavT = -1;
	int32 IlkTq = 0;
	FVector Kam() const;
	void YerYenile(const FVector2D &K, double Kh);
	void BitkiYenile(const FVector2D &K);
	void OtYenile(const FVector2D &K);
	void EvYenile(const FVector2D &K);
	void TqYenile();
	void Elave(FHucre &H, int32 Nov, UStaticMesh *M, const TArray<FTransform> &T, bool bTq, bool bKolge, double Uzaq);
	void Sil(FHucre &H);
	UYerMesh *Yarat(const TSharedPtr<FYerVeri> &V, UMaterialInterface *M, const FVector &Mk, bool bKolge);
};
