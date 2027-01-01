#pragma once
#include "Umumi.h"

/// Qarabağın həqiqi torpağı: relyef (NASA SRTM), örtük (ESA WorldCover), yollar, çaylar, məntəqələr və binalar (OpenStreetMap).
/// Koordinat: metr, mərkəz 39.65 şm.e. 46.65 ş.u.; x şərqə, z cənuba. Fayllar: Content/Qarabag/*.bin (xam/qarabag/qur.py)
namespace Qarabag {
inline constexpr double YARIM = 92160; ///< torpağın yarım tərəfi (m)
inline constexpr int32 TOR_N = 6144;       ///< şəbəkənin tərəfi
inline constexpr double XANA = 30;     ///< şəbəkənin addımı (m)

enum class EOrtuk : uint8 { Yox, Mese, Kol, Ot, Ekin, Seher, Cilpaq, Qar, Su, Bataqliq };
enum class EYer : uint8 { Boyuk, Seher, Kend, Oba, Yer, Zirve, Asirim };
enum class ESahe : uint8 { Yasayis, Senaye, Herbi, Qebir, Bag, Uzumluk };

struct FYol { uint8 Nov; bool bKorpu; float En; int32 Bas, Say; FString Ad; };                     ///< Nov: 0 magistral, 1 asfalt, 2 kənd yolu, 3 torpaq cığır, 4 piyada
struct FSu { uint8 Nov; float En; int32 Bas, Say; FString Ad; };                                   ///< Nov: 0 çay, 1 dərə, 2 kanal. FGol::bCay: enli çayın konturu, suyun səthi relyeflə enir
struct FGol { bool bCay; float Y; FBox2f B; TArray<FVector2f> N; FString Ad; };
struct FYerAdi { EYer Nov; FVector2D P; double Y; FString Ad; };
struct FBinaX { uint8 Nov, Kat; FVector2f P; float Uz, En, Yaw, Dolu; };                           ///< Nov: 0 ev, 1 xaraba, 2 anbar, 3 mərtəbəli, 4 məbəd
struct FSaheX { ESahe Nov; FBox2f B; TArray<FVector2f> N; };
struct FXett { uint8 Nov; int32 Bas, Say; };                                                       ///< 0 dəmir yolu, 1 elektrik xətti, 2 uçuş zolağı, 3 yan yol

/// Yerin bir nöqtəsinin xüsusiyyəti
struct FNoqte {
	double Y = 0;        ///< hündürlük (m)
	double Yol = 1e9;    ///< ən yaxın yolun kənarına məsafə (m); mənfi: yolun üstü
	double Ox = 1e9;     ///< yolun oxuna məsafə
	uint8 YolNov = 255;
	double Su = 1e9;     ///< çayın kənarına məsafə
	double SuY = -1e9;   ///< su səthi
	double Meyl = 0;     ///< xam relyefin mailliyi
	bool bEnli = false;  ///< enli çayın yatağı
};

class TAKTIKI_API FTorpaq {
public:
	static const FTorpaq &Al();   ///< yüklənməyibsə gözləyir
	static void Hazirla();        ///< arxa planda yükləməyə başla
	static bool Hazirdir();

	/// Xam relyef, hamar (B-splayn)
	double Xam(double X, double Z) const;
	/// Oyundakı yer: xam relyef + xırda relyef + yol, çay, göl yataqları. Addim: nümunə addımı (m), kobud addımda xırdalıq hesablanmır
	double Yer(double X, double Z, double Addim = 1, FNoqte *Nq = nullptr) const;
	FVector2D Meyl(double X, double Z, double E = 2) const; ///< (dY/dx, dY/dz)
	EOrtuk Ortuk(double X, double Z) const { return EOrtuk(Xana(X, Z) & 15); }
	/// Ağac örtüyünün sıxlığı 0..1 (qonşu xanalarla hamar)
	double Mese(double X, double Z) const;
	/// Sinfin payı 0..1 (qonşu xanalarla hamar)
	double Pay(EOrtuk O, double X, double Z) const;
	/// A-dan B-yə görüş (yalnız relyef). Hündürlüklər yerdən (m)
	bool Gorunur(const FVector2D &A, double Ha, const FVector2D &B, double Hb, double Addim = 25) const;
	/// Şüanın yerə dəydiyi nöqtə. P, D: x, z, y deyil — Unreal oxları (x şərq, y cənub, z yuxarı), metr
	bool Sua(const FVector &P, const FVector &D, double Uz, FVector &Cix) const;
	const FYerAdi *Yaxin(const FVector2D &P, double R, EYer Son = EYer::Oba) const;
	const FYerAdi *Tap(const FString &Ad) const;
	static bool Icinde(const TArray<FVector2f> &N, double X, double Z);
	/// Yaxındakı yol parçalarını gəz: F(yol, A nöqtəsinin indeksi)
	void Yollar_(const FBox2D &B, TFunctionRef<void(int32, int32)> F) const;
	void Sular_(const FBox2D &B, TFunctionRef<void(int32, int32)> F) const;
	void Binalar_(const FBox2D &B, TFunctionRef<void(const FBinaX &)> F) const;

	TArray<FYol> Yol;
	TArray<FSu> Su;
	TArray<FGol> Gol;
	TArray<FYerAdi> Ad;
	TArray<FBinaX> Bina;
	TArray<FSaheX> Sahe;
	TArray<FXett> Xett;
	TArray<FVector3f> Nq; ///< bütün xətlərin düyünləri: x, z, y

private:
	struct FTor { ///< xana -> parça siyahısı
		static constexpr int32 T = 1536;
		static constexpr double A = 2 * YARIM / T;
		TArray<int32> Bas, L;
		void Qur(const TArray<TPair<FBox2f, int32>> &P);
		static int32 X(double V) { return FMath::Clamp(int32((V + YARIM) / A), 0, T - 1); }
	};
	FTor YolT, SuT, BinaT, GolT;
	TArray<int32> YolSahib, SuSahib; ///< parçanın (ilk düyünün) yolu
	TArray<uint16> Rl;
	TArray<uint8> Or, Sm; ///< örtük; enli çayın payı
	double SuPay(double X, double Z) const;
	void Yukle();
	uint8 Xana(double X, double Z) const;
	float D(int32 I, int32 J) const { return Rl[FMath::Clamp(J, 0, TOR_N) * (TOR_N + 1) + FMath::Clamp(I, 0, TOR_N)] * .1f - 100; }
};
} // namespace Qarabag
