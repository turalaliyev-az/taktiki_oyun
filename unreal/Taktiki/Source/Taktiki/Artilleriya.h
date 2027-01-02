#pragma once
#include "Async/Future.h"
#include "Emeliyyat.h"
#include "GameFramework/Actor.h"
#include "Artilleriya.generated.h"

class AOyuncu;
class AQosun;
class ATexnika;
class UStaticMeshComponent;
class UPointLightComponent;
enum class ETex : uint8;

/// Artilleriya sistemləri, yaxından uzağa. Reaktivlər sonda
enum class ETop : uint8 { MINA, D30, S1, S3, GRAD, TOS, SMERC, SAY };
struct FTopNov {
	ETex T;
	const TCHAR *Ad, *Qisa;
	int32 Silah;             ///< batareyadakı qurğu
	double Tnt, Polad;       ///< mərmidəki partlayıcı və qəlpə (kq)
	double Desme;            ///< birbaşa dəyəndə deşdiyi zireh (mm)
	double Surt;             ///< havanın müqaviməti (1/m)
	double V0[6];            ///< doldurmalar: başlanğıc sürət (m/s), zəifdən güclüyə; 0: yoxdur
	double Muh;              ///< raket mühərrikinin işləmə vaxtı (s), 0: lüləli
	double SUz, SYan;        ///< səpələnmə: məsafənin payı, uzununa və yana (orta kvadratik)
	double Xeta;             ///< yeni hədəfə ilk atışın səhvi: məsafənin payı
	double Doldur;           ///< atışlar arası (s)
	double Yig, Acil;        ///< yığılma və mövqedə açılma (s)
	double Uz0, Uz1, Sap;    ///< mövqe: hədəfdən məsafə (m) və arxaya nisbətən bucaq (dərəcə)
	double Teh, Yax, Xeb;    ///< öz adamlarımız üçün təhlükəli radius, atəş açılmayan radius, xəbərdarlıq dairəsi (m)
	int32 Say[3];            ///< sursat: fuqas (raket), tüstü, işıq
	int32 Paket[3];          ///< reaktiv: yaylımın seçimləri
	double Iz;               ///< hər atışın mövqeni ələ verməsi
	const TCHAR *Menbe;      ///< həqiqi göstəricilər
	bool Reaktiv() const { return Muh > 0; }
};
TAKTIKI_API const FTopNov &TopNov(ETop T);

/// Atışın həlli: hansı doldurma və bucaqla hədəfə düşür
struct FHell {
	bool bVar = false;
	int32 Dol = 0;           ///< doldurma
	double Buc = 0, T = 0, Zirve = 0; ///< bucaq (rad), uçuş vaxtı (s), ən yüksək nöqtə (m, lülədən)
};

/// Artilleriyanın özü: batareyaların mövqeləri və yerdəyişməsi, mərmi və raketlərin həqiqi uçuşu,
/// düzəliş, əks-batareya mübarizəsi, atəş tapşırıqları. Hər iki tərəf buradan atır
UCLASS()
class TAKTIKI_API AArtilleriya : public AActor {
	GENERATED_BODY()
public:
	AArtilleriya();
	static AArtilleriya *Al(const UObject *W);
	void Qur(AQosun *Q);
	virtual void Tick(float Dt) override;
	virtual void EndPlay(const EEndPlayReason::Type R) override;

	enum EMermiN : uint8 { FUQAS, TUSTU, ISIQ };
	enum EHal : uint8 { HAZIR, YIGILIR, YOLDA, ACILIR };
	enum ERejim : uint8 { YAYLIM, TESIR /* dörd yaylım ardıcıl */, ANI /* bir silahın mərmiləri eyni anda düşür */, SINAQ /* bir mərmi */, REJIM_SAY };
	struct FBat {
		ETop Nov = ETop::MINA;
		int32 Teref = 0, No = 0;
		TArray<TWeakObjectPtr<ATexnika>> M, Yuk; ///< silahlar; yerisiz silahları aparan maşınlar
		TArray<FVector2D> Mv;                    ///< mövqelər (yerli m)
		int32 Mi = 0;                            ///< indiki mövqe
		EHal Hal = HAZIR;
		double HalT = 0;
		int32 Say[3] = {};
		double Dol = 0, DolM = 1;                ///< yenidən doldurma: qalan və tam
		double Iz = 0;                           ///< mövqe nə qədər aşkarlanıb (1: düşmən yerini bilir)
		double GelT = -1;                        ///< üstünə atəş gəlir: qalan vaxt
		double SurT = 0;                         ///< sursat maşını
		FVector2D Son = FVector2D(1e9, 1e9), Xt = FVector2D::ZeroVector; ///< tuşlanmış hədəf; qalan səhv: uzununa, yana (m)
		double Bil = 0;                          ///< səhvin gözlənilən böyüklüyü (m)
		int32 Duz = 0;                           ///< verilən düzəlişlərin sayı
		TFuture<TArray<TArray<FVector2D>>> Yol;
		bool bYol = false;
		double AxT = 0;                          ///< süni komandir: növbəti qərar
		const FTopNov &N() const { return TopNov(Nov); }
		FVector2D Yer() const { return Mv.IsValidIndex(Mi) ? Mv[Mi] : FVector2D::ZeroVector; }
	};
	TArray<FBat> Bat;                            ///< əvvəl bizimkilər (ETop sırası ilə), sonra düşmən
	int32 Canli(const FBat &B) const;            ///< atəş aça bilən silah
	bool Hazir(const FBat &B) const { return B.Hal == HAZIR && B.Dol <= 0 && Canli(B) > 0; }
	FString HalYaz(const FBat &B) const;

	/// Atəş. P: yerli m. Qaytarır: ilk mərminin düşməsinə qalan vaxt, mənfi: olmur
	double Atis(int32 Bi, const FVector2D &P, int32 Say, EMermiN Nv, ERejim R, AOyuncu *Kim, FString *Niye = nullptr, double Hazirliq = -1);
	/// Komandirin çağırışı: bir sınaq mərmisi, düzəliş, sonra təsir atəşi
	bool Cagir(ETop T, const FVector2D &P, int32 Say, AOyuncu *Kim, double *T0 = nullptr, double Hazirliq = -1); ///< Hazirliq >= 0: atəş əvvəlcədən hesablanıb, sınaqsız (səhv, m)
	bool YerDeyis(int32 Bi);                     ///< növbəti mövqeyə keç
	FHell Hell(const FTopNov &N, const FVector &A, const FVector &B, bool bDik = false) const;
	TArray<FHell> Heller(const FTopNov &N, const FVector &A, const FVector &B) const; ///< relyefin üstündən keçən bütün həllər, uçuş vaxtına görə
	FHell BatHelli(const FBat &B, const FVector2D &P) const;
	void Tusla(FBat &B, const FVector2D &P);     ///< lülələri hədəfə döndər
	bool Tuslanib(const FBat &B) const;
	bool Atir(int32 Bi) const { return Atislar.ContainsByPredicate([Bi](const FAtis &X) { return X.Bi == Bi; }); } ///< yaylım davam edir
	bool Mesgul(int32 Bi) const { return Isler.ContainsByPredicate([Bi](const FIs &X) { return X.Bi == Bi; }); }
	FVector2D Merkez(const FBat &B) const; ///< qurğuların orta yeri (yolda da)
	double Yayilma(const FBat &B, const FVector2D &P) const; ///< bu nöqtədə mərmilərin gözlənilən səpələnməsi (m)
	int32 Oyuncunun = -1;                        ///< oyunçunun idarə etdiyi batareya

	// havadakı mərmilər
	struct FUcan {
		const FTopNov *N = nullptr;
		FVector P, V;                            ///< m, m/s
		FVector2D Hd;                            ///< nişan nöqtəsi
		double V0 = 0, Yas = 0, Qal = 0, T = 0, IzM = 0;
		int32 Teref = 0, Bi = -1, Grup = 0;
		EMermiN Nv = FUQAS;
		TWeakObjectPtr<AOyuncu> Kim;
		UStaticMeshComponent *C = nullptr;
		UPointLightComponent *L = nullptr;
		bool bFit = false;
	};
	TArray<FUcan> Ucan;
	struct FDeydi { FVector P; double T; };      ///< axırıncı düşmə: mərmi kamerası üçün
	FDeydi SonDeydi{ FVector::ZeroVector, -99 };

	// atəş tapşırıqları
	enum ETap : uint8 { EKS, ZIREH, SUSDUR, TUSTUP, ISIQT, BARAJ };
	struct FTap {
		ETap Nov = EKS;
		FVector2D P;
		TWeakObjectPtr<ATexnika> M;
		double T = 0, R = 60;
		int32 Lazim = 1, Olan = 0;
		FString Ad, Meslehet;                    ///< nə etmək, hansı sistemlə
	};
	TArray<FTap> Tap;
	int32 TapBitdi = 0, TapQacdi = 0;
	int32 EksVur = 0;                            ///< susdurulan düşmən batareyaları
	void TapVer(double Dt);                      ///< oyunçu artilleriyada olanda

	/// Düşmən artilleriyası: görünən hədəfə atəş (rəhbər çağırır)
	bool DusmenAtesi(const FVector2D &P);
	double YerH(const FVector2D &P) const;       ///< yerin hündürlüyü (yerli m)

private:
	UPROPERTY() TObjectPtr<AQosun> Qs;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Hovuz;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Isiqlar;
	UPROPERTY() TObjectPtr<class UStaticMesh> Mesh[3]; ///< mərmi, mina, raket
	struct FAtis { TWeakObjectPtr<ATexnika> M; double T; FHell H; FVector2D P; int32 Bi, Grup; EMermiN Nv; TWeakObjectPtr<AOyuncu> Kim; double Goz = 0; };
	TArray<FAtis> Atislar;
	struct FGrup { int32 Bi; FVector2D P; int32 Say, Dusen = 0; FVector2D Cem = FVector2D::ZeroVector; bool bBax = false; double T = 0; };
	TMap<int32, FGrup> Gruplar;
	int32 GrupNo = 0;
	struct FIs { int32 Bi; FVector2D P; int32 Say; TWeakObjectPtr<AOyuncu> Kim; int32 Mer = 0; double T = 0, Hz = -1; };
	TArray<FIs> Isler;
	double TapT = 6, EksT = 0;
	bool bIlkEks = false;
	FVector2D Yuva(const FBat &B, int32 Mi, int32 I) const;
	void BatYenile(int32 Bi, double Dt);
	void SuniKomandir(int32 Bi, double Dt);
	void Yerles(FBat &B);
	void AtisYenile(double Dt);
	void UcusYenile(double Dt);
	void Dusdu(int32 I, const FVector &Q, const FHitResult *H, const FVector &Yon);
	void Buraxil(int32 I);
	void Duzelis(FGrup &G);
	bool Gorunur(const FVector2D &P) const;      ///< düşən yeri kimsə görür
	void XetaQur(FBat &B, const FVector2D &P, double Hazirliq);
	void IslerYenile(double Dt);
	void TapYoxla(const FVector &Q, const FTopNov &N, EMermiN Nv);
	void TapBitir(int32 I, bool b);
	void EksBatareya(int32 Bi);                  ///< atdıqca mövqe aşkarlanır
	double Yon() const;
};
