#pragma once
#include "Emeliyyat.h"
#include "GameFramework/Actor.h"
#include "Sizma.generated.h"

class AAnbar;
class ACanli;
class AEsger;
class AHava;
class ATaktikiOyun;
class ATexnika;

/// Kəşfiyyat dəstəsinin sızması: qurğuların tapılması və nişanlanması, həyəcanın mərhələləri
/// (görən əsgər radio ilə xəbər verənə qədər onu susdurmaq olar), cəsədin tapılması, axtarış dəstəsi,
/// işıq raketləri, artilleriya cavabı, dəstənin eyni anda atəşi və helikopterlə çıxış
UCLASS()
class TAKTIKI_API ASizma : public AActor {
	GENERATED_BODY()
public:
	ASizma();
	static ASizma *Al(const UObject *W);
	void Qur(ATaktikiOyun *G, const FEmr &E);
	virtual void Tick(float Dt) override;
	virtual void EndPlay(const EEndPlayReason::Type R) override;

	enum ESev : uint8 { SAKIT, SUBHE, RADIO, HEYECAN, AXTARIS } Sev = SAKIT;
	double RadT = 0, RadM = 8;                  ///< RADIO: xəbərin getməsinə qalan vaxt (s)
	bool Heyecan() const { return Sev >= HEYECAN; }
	int32 HeySay = 0;                           ///< neçə dəfə ümumi həyəcan qalxıb

	struct FNis {
		TWeakObjectPtr<ATexnika> T;
		FString Ad;
		FVector2D Txm;                          ///< təxmini yer (yerli m): tapılana qədər göstərilir
		bool bNis = false, bVur = false;
		double K = 0;                           ///< nişanlanma 0..1
	};
	TArray<FNis> Nis;
	int32 Nisanlanan() const;
	int32 Vurulan() const;
	bool Hedefdir(const ATexnika *M) const { return Nis.ContainsByPredicate([M](const FNis &X) { return X.T.Get() == M; }); }
	bool DeqiqYer(const FVector2D &P, double R) const; ///< nişanlanmış hədəfin yanıdır: koordinat lazerlə ölçülüb, sınaq mərmisi lazım deyil
	FVector HedefYeri(bool bVurma) const;              ///< növbəti qurğu: nişanlamaq və ya vurmaq üçün (sm)

	// oyunçunun nə qədər göründüyü
	double Gor = 0;                             ///< 0..1: ən diqqətli düşmənin yığdığı
	FVector GorP = FVector::ZeroVector;         ///< o düşmənin yeri (sm)
	int32 Nisanda = 0;                          ///< dəstədən neçə nəfərin hədəfi nişandadır
	bool bSerbest = false;                      ///< dəstəyə sərbəst atəş icazəsi

	bool CixisHazir() const;                    ///< helikopter yerdədir (və ya artıq gözləməyin mənası yoxdur)
	const AHava *Helikopter() const { return Hel.Get(); }
	void HeyecanQaldir(const FVector &P, const TCHAR *Niye, bool bGorundu);

private:
	TWeakObjectPtr<ATaktikiOyun> G;
	FEmr E;
	TWeakObjectPtr<AHava> Hel;
	TWeakObjectPtr<AEsger> Cagiran;             ///< radio ilə xəbər verən
	TSet<TWeakObjectPtr<ACanli>> Tapilan;       ///< tapılmış cəsədlər
	FVector SonP = FVector::ZeroVector;         ///< bizi axırıncı gördükləri yer (sm)
	double T = 0, YenT = 0, SonT = -999, SubT = 0, IsiqT = 0, TopT = 0, AxtT = 0, HelT = -1, BirT = 0;
	int32 IsiqSay = 0, TopSay = 0, SonAtis = 0;
	bool bDeyildi = false, bYaxin = false;
	FVector2D Yerli(const FVector2D &P) const { return P - E.Mk; }
	void Nisanla(double Dt);
	void Yenile(double Dt);
	void AxtarisDestesi();
};
