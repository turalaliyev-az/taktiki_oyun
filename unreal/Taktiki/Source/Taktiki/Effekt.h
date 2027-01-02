#pragma once
#include "Fizika.h"
#include "GameFramework/Actor.h"
#include "Effekt.generated.h"

class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UDecalComponent;
class UMaterialInstanceDynamic;
class AMuhit;

/// Toz, qəlpə, qan, qığılcım, lülə alovu, izli güllə, gilz və dəlik izləri.
/// Hissəciklər C++-da hesablanır və hər növ bir çağırışla (instancing) çəkilir.
UCLASS()
class TAKTIKI_API AEffekt : public AActor {
	GENERATED_BODY()
public:
	AEffekt();
	static AEffekt *Al(const UObject *Kim);
	// bütün yerlər metrlədir
	void Toz(const FVector &P, const FVector &N, EMat M, double Olcu);
	void Qigilcim(const FVector &P, const FVector &N);
	void Iz(const FVector &P, const FVector &N, EMat M, double Cap, USceneComponent *K);
	void QanIzi(const FVector &P, const FVector &Yon);
	void AgizAlovu(const FVector &P, const FVector &Yon, bool bOz);
	void Gilz(const FTransform &Silah, const FVector &V, const TCHAR *Ad = TEXT("p556"));
	void Partlayis(const FVector &P, double Tnt);
	/// Uçan binanın toz buludu. En: radius (m), Hun: hündürlük (m)
	void Ucqun(const FVector &P, double En, double Hun);
	/// Bir tüstü topası: raketin izi, arxa qaz
	void Tustu(const FVector &P, double Olcu, double Omur, double Six, const FVector &V = FVector::ZeroVector);
	void IstiTele(const FVector &P, const FVector &V); ///< helikopterin istilik tələsi
	/// Tüstü pərdəsi (qumbaradan)
	void Perde(const FVector &P);
	/// Yanğın. Qaytarır: söndürmək üçün nömrə
	int32 Yandir(const FVector &P, double Olcu, double San);
	void His(const FVector &P, double En);
	/// Rəngli işarə tüstüsü (çıxış nöqtəsi)
	void Nisan(const FVector &P, const FLinearColor &R, double San);
	/// A-dan B-yə tüstünün içindən görünmə payı 0..1
	double Kecirilme(const FVector &A, const FVector &B) const;
	/// Günün işığını tüstü materiallarına ver
	void Isiqlandir(const AMuhit *M);
	void Izli(int32 No, const FVector &A, const FVector &B, const FVector &Goz);
	void IzliBitir(int32 Say);
	int32 ZerreSayi() const;

	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;

private:
	enum ENov { DUMAN, QAN, PARCA, ALOV, ALOVYAN, QIGILCIM, NOV_SAY };
	struct FZerre {
		FVector P, V;
		double Yas = 0, Omur = 1, O0 = 1, O1 = 1, Cekil = 0, Agir = 0, Don = 0, DonV = 0, Uzun = 0;
		FLinearColor R;
		float Kadr = 0;
		bool bYer = false;
	};
	struct FGilz { FVector P, V, W; FQuat Q; double Yas = 0; bool bYerde = false; int32 Nov = 0; };
	// simulyasiyadan bişirilmiş topalar (8x8 kadr)
	enum EFx { F_TORPAQ, F_BULUD, F_PARTLAYIS, F_YANMA, FX_SAY };
	struct FTopa {
		EFx Sekil = F_BULUD;
		int32 Say = 1;
		double Omur = 1, Olcu = 1;
		FLinearColor R = FLinearColor::White;
		double Isti = 0, V0 = 0, V1 = 0, Yayilma = 180, Sonme = 0, Cazibe = 0, Kulek = 0, B0 = 1, B1 = 1, Gedis = 1, Dovr = 0, Yumsaq = .6, Radius = 0, Qabaq = 0;
		bool bHalqa = false, bDik = false, bDavam = false;
		double Itme = .5;
	};
	struct FFx {
		FVector P, V, A;
		double Yas = 0, Omur = 1, Olcu = 1, B0 = 1, B1 = 1, Sonme = 0, Don = 0, DonV = 0, Isti = 0, Gedis = 1, Dovr = 0, Ofs = 0, Yumsaq = .6, Qabaq = 0, Itme = .5;
		FLinearColor R;
		bool bDik = false, bGuzgu = false, bDavam = false;
	};
	struct FMenbe { FTopa T; FVector P; double Qalan = 1, Yigim = 0; int32 No = 0; };
	struct FBulud { FVector P; double R0, R1, T, Omur, Six, Yas = 0; }; ///< görünməni kəsən tüstü kürəsi
	struct FOdIsiq { UPointLightComponent *L = nullptr; double Yas = 0, T = 0, Guc = 0, Faz = 0; int32 No = 0; double Qalan = 0; };
	TArray<FFx> Fx[FX_SAY];
	TArray<FMenbe> Menbeler;
	TArray<FBulud> Buludlar;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> FxI[4];
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> FxM[4];
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> OdL; ///< partlayış və yanğın işıqları
	TArray<FOdIsiq> Od;
	TArray<TWeakObjectPtr<UDecalComponent>> Hisler;
	int32 MenbeNo = 0, FxKohne[4] = {};
	struct FTele { FVector P, V; double Yas = 0, D = 0; };
	TArray<FTele> Teleler;
	struct FGec { double T; TFunction<void()> F; };
	TArray<FGec> Gecikme;
	void Topa(const FTopa &T, const FVector &P, int32 Say = 0);
	void FxTick(float Dt, const FVector &Goz);
	void OdYandir(const FVector &P, double Guc, double Omur, double Radius, int32 No, double Qalan);
	TArray<FZerre> Z[NOV_SAY];
	TArray<FGilz> Gz;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> I[NOV_SAY];
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> IzI;
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> GilzI;
	TArray<FString> GilzAd;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Isiq;
	TArray<double> IsiqT;
	int32 IsiqNo = 0;
	TArray<TWeakObjectPtr<UDecalComponent>> Izler;

	FZerre &Yeni(ENov N);
	UDecalComponent *Dekal(const TCHAR *Mat, const FVector &P, const FVector &N, double Olcu, USceneComponent *K, double Derin = 6);
	UInstancedStaticMeshComponent *IsmQur(const FString &Ad, const TCHAR *Mesh, UMaterialInterface *Mat, int32 Say, int32 Data);
};
