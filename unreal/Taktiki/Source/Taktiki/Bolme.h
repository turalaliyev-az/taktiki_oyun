#pragma once
#include "Artilleriya.h"
#include "Async/Future.h"
#include "Emeliyyat.h"
#include "GameFramework/Actor.h"
#include "Bolme.generated.h"
class AEsger;

class AOyuncu;
class AHava;
class AQosun;
class ATexnika;
class UCameraComponent;

/// Oyunçunun başqa bölmədə döyüşməsi: artilleriya batareyası, reaktiv qurğular, Mi-24, Su-25, zərbə PUA-sı.
/// Komandirin bədəni dəstənin yanında qalır, dəstə o vaxt plan üzrə özü gedir. Tab: bölmə seçimi
UCLASS()
class TAKTIKI_API ABolme : public AActor {
	GENERATED_BODY()
public:
	ABolme();
	static ABolme *Al(const UObject *W);
	void Qur(AQosun *Q);
	virtual void Tick(float Dt) override;

	ERol Rol = ERol::KOMANDIR;
	bool Aktiv() const { return Rol != ERol::KOMANDIR; }
	bool bPanel = false;                     ///< seçim siyahısı açıqdır
	bool Olar(ERol R, FString *Niye = nullptr) const; ///< bu bölməyə keçmək olar
	bool Sec(ERol R);                        ///< KOMANDIR: dəstəyə qayıt
	FString Hal(ERol R) const;               ///< siyahıdakı qısa vəziyyət: qalan mərmi, gəmi

	// nişan
	void Dondur(double X, double Y);         ///< siçan (rad)
	FVector NisanP = FVector::ZeroVector;    ///< çarpazın altındakı yer (sm)
	double NisanM = 0;                       ///< ona qədər məsafə (m)
	bool bNisanVar = false;
	double DostM = 1e9;                      ///< nişan nöqtəsindən ən yaxın öz adamımıza məsafə (m)
	double Boyutme = 1;
	bool bOptika = false;
	double BaxYaw = 0, BaxPit = -10;

	// artilleriya
	bool Artilleriya() const { return Rol == ERol::TOPCU || Rol == ERol::RSZO; }
	bool bMovqe = false;                     ///< mövqenin görünüşü (false: müşahidə dronu)
	struct FMermi { const TCHAR *Ad; int32 Say; };
	TArray<FMermi> Sursat;                   ///< artilleriyada mərmi növləri, aviasiyada silahlar
	int32 Sc = 0;
	int32 Bi = 0;                            ///< idarə olunan batareya (ETop sırası)
	AArtilleriya::FBat *Bat() const;
	AArtilleriya *Art() const;
	void BatSec(int32 Yeni);                 ///< başqa batareyaya keç
	AArtilleriya::ERejim Rejim = AArtilleriya::YAYLIM;
	static const TCHAR *RejimAd(AArtilleriya::ERejim R);
	bool bMerKam = false;                    ///< mərminin ardınca gedən kamera
	FHell Hell;                              ///< indiki nişanın həlli: doldurma, bucaq, uçuş vaxtı
	double Yay = 24;                         ///< indiki səpələnmə (m)
	double DolT = 0, DolM = 1;               ///< doldurma: qalan və tam vaxt
	bool Tuslanib() const;                   ///< lülələr hədəfə dönüb
	struct FUcan { FVector2D P; double T, M; }; ///< havadakı yaylım
	TArray<FUcan> Ucan;
	double Yaxin() const;                    ///< öz adamlarımız bundan yaxındırsa atəş açılmır (m)
	double SurT = 0;                         ///< PUA-nın dolu əvəzinə qalan vaxt
	double TestiqT = 0;                      ///< təhlükəli yaxın: ikinci basış gözlənilir

	// aviasiya
	AHava *Gemi() const { return Hv.Get(); }
	int32 Tele = 6;
	double BazaT = -1;                       ///< >=0: bazada sursat doldurulur
	bool BazaYeri() const;                   ///< sursat doldurulan arxa zonadadır
	double BazaMes() const;                  ///< doldurma zonasına qalan məsafə (m)
	double Xeberdar = 0;
	UPROPERTY() TObjectPtr<UCameraComponent> Kam;

private:
	UPROPERTY() TObjectPtr<AQosun> Qs;
	TWeakObjectPtr<AHava> Hv;
	int32 GemiSay[int32(ERol::SAY)] = {};    ///< qalan gəmilər
	int32 SonBat[2] = { int32(ETop::S3), int32(ETop::GRAD) }; ///< hər bölmədə axırıncı batareya
	double HelT = 0;
	FVector MkP = FVector::ZeroVector;       ///< mərmi kamerasının yeri (m)
	double MkT = 0;
	bool MermiKamerasi(double Dt);
	FVector Mp = FVector::ZeroVector;        ///< müşahidə dronunun yeri (m)
	FVector KamP = FVector::ZeroVector;
	double At1 = 0, At2 = 0, QayT = 0, GozT = 0, DesteT = 0, IlkT = 0, BipT = 0, BayraqT = 0;
	double SecT[int32(ERol::SAY)] = {};      ///< gəmidən çıxandan sonra gözləmə
	int32 Yi = 0;
	bool bYolBas = false;
	int32 Ehtiyat = 3, SonD = -1;            ///< qalan ehtiyat dəstələr; düşmənin axırıncı sayı
	double EhtT = 0, DurT = 0;               ///< dəstə sıradan çıxandan və düşmənin sayı dəyişəndən keçən vaxt
	void EhtiyatGetir();
	void TexnikaAxtar(const FVector2D &Mk);  ///< boş qalan tankımız görünməyən düşmənin üstünə gedir
	TFuture<TArray<FVector2D>> AxYol;        ///< onun arxa planda hesablanan yolu
	TWeakObjectPtr<ATexnika> AxT;
	double AxG = 0;
	TMap<TWeakObjectPtr<AEsger>, FVector> GeriT; ///< hər döyüşçünün axırıncı yeri (X, Y) və orada neçə saniyə qaldığı (Z)
	double OptB = 4, KohYaw = 0, KohPit = 0;
	AOyuncu *Oy() const;
	void Cix();                              ///< indiki bölmədən
	void Qayit();
	void GemiYarat();
	void Silahla();
	void Nisanla(const FVector &A, const FRotator &R);
	void TopcuIsi(double Dt);
	void UcusIsi(double Dt);
	void PuaIsi(double Dt);
	void Kesfet(double Dt);
	void DesteIsi(double Dt);
	void Panel();
};
