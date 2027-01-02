#pragma once
#include "Muhit.h"

enum class EHedef : uint8 {
	DAGIT,    ///< göstərilən sayda obyekti dağıt (stansiya, anbar, çən)
	TEMIZLE,  ///< bütün düşmənləri zərərsizləşdir
	OLDUR,    ///< zabiti zərərsizləşdir
	XILAS,    ///< girovu tap və azad et
	SENED,    ///< sənədləri götür
	KARVAN,   ///< yük maşınlarını dayandır
	MUDAFIE,  ///< dalğaları dəf et
	CIX,      ///< çıxış nöqtəsinə çat
	BAYRAQ,   ///< bayrağı dirəyə qaldır
	TUT,      ///< yeri ələ keçir və saxla (Qarabağ)
	NISANLA,  ///< kəşfiyyat: qurğuları tapıb nişanla
	TEXNIKA,  ///< kəşfiyyat: nişanlanan qurğuları sıradan çıxar
};
/// Vəzifənin bir bəndi. Yerlər Godot koordinatındadır (x sağ, z cənub; metr)
struct FHedefT {
	EHedef Nov;
	const TCHAR *Metn;
	FVector2D Yer = FVector2D::ZeroVector;
	double R = 6;
	int32 Say = 1;
	int32 Merhele = 0;
};
struct FDusmenT {
	double X = 0, Z = 0, Yaw = 0;
	const TCHAR *Silah = nullptr; ///< boş: qarışıq siyahıdan
	TArray<FVector2D> Marsrut;
	double Y = 0;            ///< axtarış hündürlüyü (qüllə, mərtəbə)
	bool bSabit = false, bFener = false, bZabit = false, bCihaz = false;
};
struct FObyektT {
	enum ENov { ANBAR, CEN, SENED, SURSAT, BAYRAQ } Nov;
	double X, Z, Yaw = 0;
	int32 Merhele = 0;
};
struct FDalgaT { double Gecikme; int32 Say; TArray<FVector2D> Giris; int32 Raket = 0; }; ///< Raket: qumbaraatanlı əsgərlərin sayı
struct FSsenari {
	const TCHAR *Kod, *Ad, *AltAd, *Xerite;
	EGun Gun;
	const TCHAR *Vaxt, *Tesvir, *Plan;
	FVector2D Bas;
	double BasYaw = 0;
	TArray<FHedefT> Hedefler;
	TArray<FDusmenT> Dusmenler;
	TArray<FObyektT> Obyektler;
	int32 Deste = 0;
	const TCHAR *Silah = TEXT("M4A1"), *Tapanca = TEXT("Glock 17");
	int32 Qumbara = 3, Tustu = 2, Yuk = 0;
	int32 Dron = 1, Topcu = 0; ///< kəşfiyyat dronu, 155 mm-lik batareyanın atəşi
	bool bReb = false;         ///< maneə stansiyası dronun rabitəsini pozur
	bool bSusdurucu = false;
	bool bSizma = false;       ///< kəşfiyyat dəstəsinin sızması: həyəcanı ASizma idarə edir
	// girov
	bool bGirov = false;
	FVector Girov = FVector::ZeroVector; ///< x, y, z (Godot)
	// karvan
	int32 Masin = 0;
	TArray<FVector2D> Yol;
	double KarvanT = 45;
	// müdafiə
	TArray<FDalgaT> Dalgalar;
	FVector2D Merkez = FVector2D::ZeroVector;
	/// Əlavə vəzifə: xal verir, məcburi deyil
	enum EElave { YOX, GIZLI, ITKISIZ, BIR_GULLE, VAXT } Elave = ITKISIZ;
	const TCHAR *ElaveMetn = TEXT("");
	double Vaxtlimit = 0; ///< VAXT üçün saniyə
};
namespace Ssenariler {
TAKTIKI_API const TArray<FSsenari> &Hami();
/// Komanda döyüşünün meydanları. Bas: birinci komanda, Merkez: ikinci komanda. Ümumi nömrə 100-dən başlayır
TAKTIKI_API const TArray<FSsenari> &Meydanlar();
TAKTIKI_API const FSsenari *Nomre(int32 No); ///< 0-dan əməliyyat, 100-dən meydan
inline constexpr int32 QARABAG = 50; ///< Qarabağ əməliyyatı: ssenarini Emeliyyat::Ssenari qurur
inline const FSsenari *Umumi = nullptr;
inline bool Meydandir(int32 No) { return No >= 100; }
/// Körpüdən keçən yolun oxu (şərqdən qərbə). Xəritə və karvan eyni xətti işlədir
TAKTIKI_API const TArray<FVector2D> &KorpuYolu();
/// Şuşa qayasının kənar xətti: verilmiş x üçün z
TAKTIKI_API double SusaQirag(double X);
/// Hava şəklinin mərkəzi (x, z) və tərəfi (m)
TAKTIKI_API FVector PlanYeri(const FString &Xerite);
struct FYoldas { const TCHAR *Ad, *Vezife, *Silah; bool bTibbci; };
TAKTIKI_API const TArray<FYoldas> &Deste();
}
