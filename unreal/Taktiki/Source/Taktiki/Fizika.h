#pragma once
#include "Umumi.h"

/// Müqavimət əyrisi. Qelpe: nizamsız qəlpə
enum class EEyri : uint8 { G7, G1, Qelpe };

/// Güllənin deşmə üçün lazım olan fiziki göstəriciləri.
/// KSert: sərt maneədə güllənin əzilməsi, KYumsaq: toxumada aşma/fraqmentasiya
struct FGulleFiz {
	double Kutle = 0, Cap = 0;
	double KSert = 1, KYumsaq = 1;
	double NuveKutle = 0, NuveCap = 0; ///< zirehdeşən nüvə (0: yoxdur)
	bool Nuveli() const { return NuveKutle > 0; }
};

struct FPatron : FGulleFiz {
	FName Kod;
	const TCHAR *Ad = TEXT("");
	double V0 = 0, BC = 0;
	EEyri Eyri = EEyri::G7;
	double Barit = 0;
	int32 Say = 1;          ///< qırmanın sayı
	double Yayilma = 0;     ///< qırmanın səpələnməsi (radian, σ)
	double MotorT0 = 0, MotorT1 = 0, MotorA = 0; ///< raket mühərriki: işləmə vaxtı (s) və təcil (m/s²)
	double Tnt = 0, Polad = 0; ///< partlayan mərmi: TNT ekvivalenti və qəlpə kütləsi (kq)
	int32 Qelpe = 0;           ///< xırda qəlpələrin sayı, 0: iri mərmi qəlpəsi
	double Desme = 0;          ///< zirehdeşmə (mm polad)
};

/// Xarici ballistika: G7/G1 əyriləri, hava sıxlığı, külək, cazibə. SI vahidləri, z yuxarı.
namespace Balistika {
inline constexpr double G = 9.80665;
inline constexpr double BC_SI = 703.0696; ///< lb/in² -> kq/m²
extern TAKTIKI_API double TemperaturC, TezyiqPa;
extern TAKTIKI_API FVector Kulek; ///< m/s

struct FAddim { FVector P, V; };
struct FSetir { double M, V, T, Dusme, Yan; };

TAKTIKI_API const FPatron &Patron(FName Kod);
TAKTIKI_API bool Patronmu(FName Kod); ///< belə patron varmı
TAKTIKI_API double HavaSixligi();
TAKTIKI_API double SesSureti();
TAKTIKI_API double Cd(EEyri E, double Mach);
TAKTIKI_API FVector Tecil(const FVector &V, double BcSi, EEyri E, double Rho, double Ses);
/// Orta nöqtə (RK2) addımı
TAKTIKI_API FAddim Addim(const FVector &P, const FVector &V, double BcSi, EEyri E, double Dt);
/// Atəş cədvəli: +x istiqamətində atış
TAKTIKI_API TArray<FSetir> Cedvel(FName Kod, const TArray<double> &Mesafeler, double V0 = 0);
/// Nişangahın sıfırlanması üçün lülənin nişan xəttinə bucağı (radian)
TAKTIKI_API double SifirBucagi(FName Kod, double Mesafe, double NisanHund);
/// A-dan (m) atılan güllənin T nöqtəsindən keçməsi üçün lülənin istiqaməti: məsafə, yamac, külək, raket mühərriki.
/// Vs: atıcının, Vh: hədəfin sürəti (m/s). Çatmırsa false, Yon isə ən uzağa atan istiqamət olur
TAKTIKI_API bool Tusla(FName Kod, const FVector &A, const FVector &T, const FVector &Vs, const FVector &Vh, FVector &Yon, double *Vaxt = nullptr);
/// Azad geri təpmə impulsu (N·s)
TAKTIKI_API double TepmeImpulsu(FName Kod, double Qaz = 1.0);
}

/// Güllənin rast gəldiyi materiallar. Unreal-da fiziki səthin nömrəsi = Mat + 1.
enum class EMat : uint8 { Polad, Beton, Kerpic, Agac, Suse, Torpaq, Qum, Su, Et, Sumuk, Zireh, Kevlar, Say };

/// Terminal ballistika. Ponsele tənliyi: m·dv/dt = -A·k·(a + ½ρv²)
namespace Maneler {
struct FMaterial {
	const TCHAR *Kod;
	double A, Rho;  ///< möhkəmlik (Pa), sıxlıq (kq/m³)
	double Rikoset; ///< kritik bucaq (dərəcə)
	bool bSert;
	const TCHAR *Ses;
};
TAKTIKI_API const FMaterial &M(EMat Mat);
/// Mövcud sürətdə maksimal deşmə dərinliyi (m)
TAKTIKI_API double Derinlik(const FGulleFiz &P, EMat Mat, double V);
/// Qalınlığı keçdikdən sonra qalan sürət; 0 = ilişib qaldı
TAKTIKI_API double QaliqSuret(const FGulleFiz &P, EMat Mat, double V, double Qalinliq);
}
