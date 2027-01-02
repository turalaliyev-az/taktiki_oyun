#pragma once
#include "Umumi.h"
#include "Subsystems/WorldSubsystem.h"
#include "Zerbe.generated.h"

class ACanli;

/// Gözlənilən zərbə: harada, neçə saniyəyə və nə qədər geniş
struct FZerbe {
	int32 No = 0;
	FString Ad;                    ///< "Artilleriya", "Su-25"
	int32 Teref = 0;               ///< atəş açan tərəf
	FVector P = FVector::ZeroVector; ///< mərkəz (m)
	double R = 90;                 ///< bu radiusda zərbə dalğası və qəlpə təhlükəlidir (m)
	double T = 10;                 ///< ilk partlayışa qalan vaxt (s)
	double Son = 6;                ///< ilk partlayışdan axırıncıya qədər (s)
	TWeakObjectPtr<const AActor> Kim; ///< hava gəmisi: yeri və vaxtı uçuşa görə təzələnir
	double TezeT = 0;              ///< axırıncı təzələnmədən keçən vaxt
	TArray<FVector> Halqa;         ///< yerdəki çevrə (sm): ekranda çəkilir
	bool bXeber = false;
	double Gorunme() const { return Teref == 0 ? 1e9 : 5; } ///< düşmənin atəşi yalnız fit eşidiləndə bilinir
	bool Bilinir() const { return T < Gorunme(); }
};

/// Zərbə xəbərdarlığı: bizim və düşmənin artilleriyası, raketləri və aviasiyası hədəfi burada elan edir.
/// Ekran təhlükəni buradan oxuyur, dəstə zonadan özü çıxır, piyada və texnika zonaya girmir
UCLASS()
class TAKTIKI_API UZerbeSistemi : public UTickableWorldSubsystem {
	GENERATED_BODY()
public:
	static UZerbeSistemi *Al(const UObject *W);
	/// Mərmilər yoldadır. P: m. Qaytarır: nömrə
	int32 Elan(const FString &Ad, int32 Teref, const FVector &P, double R, double T, double Son);
	/// Uçan gəminin zərbəsi: hər kadrda çağırıla bilər
	void Tezele(const AActor *Kim, const FString &Ad, int32 Teref, const FVector &P, double R, double T, double Son);
	void Qurtar(const AActor *Kim); ///< hücum bitdi
	const TArray<FZerbe> &Hami() const { return L; }
	/// P nöqtəsi (m) üçün ən təhlükəli zərbə: zonanın içində, ya da kənarına Ara metrdən yaxın
	const FZerbe *Tehluke(const FVector &P, double Ara = 0, int32 YalnizTeref = -1) const;
	/// Zonadan ən qısa çıxış nöqtəsi (m)
	static FVector CixisYeri(const FZerbe &Z, const FVector &P);
	/// P nöqtəsindən Ara metrdən yaxın öz adamımız. M: məsafə (m)
	static ACanli *YaxinDost(const UWorld *W, int32 Teref, const FVector &P, double Ara, double *M = nullptr);

	virtual void Tick(float Dt) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UZerbeSistemi, STATGROUP_Tickables); }
	virtual bool DoesSupportWorldType(const EWorldType::Type T) const override { return T == EWorldType::Game || T == EWorldType::PIE; }

private:
	TArray<FZerbe> L;
	int32 Say = 0;
	double QacT = 0, BipT = 0;
	void HalqaQur(FZerbe &Z) const;
	void Xeber(FZerbe &Z);
};
