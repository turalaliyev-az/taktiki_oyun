#pragma once
#include "Canli.h"
#include "Manken.generated.h"

/// Hərəkət sınağının adamı: süni intellekt və oyunçu yoxdur, sürəti və istiqaməti sınaq verir. Poza oyundakı ilə eyni koddur.
UCLASS()
class AManken : public ACanli {
	GENERATED_BODY()
public:
	AManken(const FObjectInitializer &O) : Super(O) {}
	struct FHal {
		const TCHAR *Ad;
		double Ireli = 0, Yan = 0;      ///< istənilən sürət, m/s
		bool bNisan = false, bHazir = false;
		int32 Durus = 0;
		double DonS = 0;                ///< dönmə sürəti, dərəcə/s
		double Tes = 8;                 ///< təcil, m/s²
		double Ayaq = 1;
		double Dayan = -1;              ///< bu saniyədə dayanır
		double Addim = .12;             ///< şəkillərin arası, s
		double Olum = -1;               ///< bu saniyədə vurulub yıxılır
		double Zerbe = -1;              ///< bu saniyədə sinəsinə güllə dəyir
		bool bHavada = false;
	};
	void Qur(const TCHAR *Model, const TCHAR *SilahAd);
	void Ver(const FHal &H, double Vaxt, double Dt);
	/// Ayağın yerdə sürüşməsi: yığılan ölçülər
	struct FOlcu { TArray<double> Z[2]; TArray<double> S[2]; TArray<double> Canaq; FVector Ev[2]; bool bVar = false; } Ol;
	void Olc(double Dt);
	void OlcuSifir() { Ol = FOlcu(); }
	FVector Cn() const { return bReqdoll ? GetMesh()->GetBoneLocation(GetMesh()->GetBoneName(0)) * FVector(1, 1, 0) + FVector(0, 0, Ayaq().Z) : Ayaq(); } ///< kameranın izlədiyi yer
	FString Netice() const;
private:
	FVector Sur = FVector::ZeroVector; ///< m/s, dünya
};
