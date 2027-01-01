#pragma once
#include "umumi.h"

/// Müqavimət əyrisi. QELPE: nizamsız qəlpə, demək olar sabit yüksək müqavimət (faktiki Cd)
enum class Eyri { G7, G1, QELPE };

/// Güllənin deşmə üçün lazım olan fiziki göstəriciləri.
/// k_sert: sərt maneədə güllənin əzilməsi (nüvəyə görə), k_yumsaq: toxumada aşma/fraqmentasiya.
struct GulleFiz {
	double kutle = 0, cap = 0;
	double k_sert = 1, k_yumsaq = 1;
	double nuve_kutle = 0, nuve_cap = 0; ///< zirehdeşən nüvə (0: yoxdur), sərt maneəni nüvə deşir
	bool nuveli() const { return nuve_kutle > 0; }
};

struct Patron : GulleFiz {
	String kod, ad;
	double v0 = 0, bc = 0;
	Eyri eyri = Eyri::G7;
	double barit = 0;
};

/// Xarici ballistika: G7/G1 standart müqavimət əyriləri, hava sıxlığı, külək, cazibə.
/// Bütün vahidlər SI: metr, saniyə, kiloqram.
namespace Balistika {
inline constexpr double G = 9.80665;
inline constexpr double BC_SI = 703.0696; ///< ballistik əmsal (lb/in²) -> kq/m²

extern double temperatur_c, tezyiq_pa;
extern Vector3 kulek; ///< m/s, havanın hərəkəti

/// Kapsam boyu küləyi dəyişir, sonra əvvəlki halına qaytarır
struct KulekSaxla {
	Vector3 kohne;
	explicit KulekSaxla(const Vector3 &yeni) : kohne(kulek) { kulek = yeni; }
	~KulekSaxla() { kulek = kohne; }
};

struct Addim { Vector3 p, v; };
struct Setir { double m, v, t, dusme, yan; }; ///< atəş cədvəlinin bir sətri

const Patron &patron(const String &kod);
bool patron_var(const String &kod);

double hava_sixligi();
double ses_sureti();
double cd(Eyri e, double mach);
/// Havadakı təcil. bc_si: kq/m²; Fd/m = ρ·v²·Cd·π / (8·BC)
Vector3 tecil(const Vector3 &v, double bc_si, Eyri e, double rho, double ses);
/// Orta nöqtə (RK2) addımı
Addim addim(const Vector3 &p, const Vector3 &v, double bc_si, Eyri e, double dt);
/// Atəş cədvəli: -z istiqamətində atış, düşmə lülə oxuna görə (m)
std::vector<Setir> cedvel(const String &patron, const std::vector<double> &mesafeler, double v0 = 0);
/// Nişangahın sıfırlanması üçün lülənin nişan xəttinə bucağı (radian)
double sifir_bucagi(const String &patron, double mesafe, double nisan_hund = .065);
/// Atıcının azad geri təpmə impulsu (N·s): güllə + barıt qazları. qaz: susdurucu/kompensator < 1
double tepme_impulsu(const String &patron, double qaz = 1.0);
} // namespace Balistika
