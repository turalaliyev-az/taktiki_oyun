#pragma once
#include "umumi.h"

/// Bədən hissəsinin növü
enum Hisse { BAS, BOYUN, SINE, QARIN, BAZU, SAID, BUD, BALDIR, HISSE_SAY };

/// Zərbə zonaları: 0-3 mərkəz (Hisse ilə eyni), sonra sol (4-7) və sağ (8-11) ətraflar
namespace Zona {
inline constexpr int SAY = 12, YOX = -1;
inline constexpr int ad(Hisse h, bool sag = false) { return h < BAZU ? int(h) : int(h) + (sag ? 4 : 0); }
inline constexpr Hisse hisse(int z) { return Hisse(z < 8 ? z : z - 4); }
/// Skelet fəzasında tərəf: -1 sol ətraf, +1 sağ ətraf, 0 mərkəz
inline constexpr int teref(int z) { return z < 4 ? 0 : (z < 8 ? -1 : 1); }
} // namespace Zona

struct Yara {
	Hisse hisse;
	std::vector<const char *> organ;
	double axin = 0; ///< qan itkisi, l/dəq
	bool sarildi = false;
};

/// İnsan anatomiyası: orqanlar bədən zonasının daxilində həndəsi olaraq yerləşir (parça + radius, metr).
/// Güllə kanalı ilə orqan arasındakı məsafə real hesablanır, yara da ona görə yaranır.
class Beden {
public:
	double qan = 5.0;
	std::vector<Yara> yaralar;
	double agri = 0;
	double sok = 0;      ///< kəskin zərbə, tez keçir
	double urek_t = -1;  ///< ürək zədəsindən sonra huşun qaldığı saniyələr
	bool olu = false, hussuz = false, iflic = false;
	double ayaq = 1, qol = 1, nefes = 1;
	String sebeb;
	double qulaq = 0;    ///< müvəqqəti karlıq (s)

	static String hisse_adi(Hisse h);

	/// Lokal kanal a->b, verilən enerji (J) -> zədələnmiş orqanların adları
	std::vector<const char *> yarala(Hisse h, const Vector3 &a, const Vector3 &b, double enerji, double cap, double k = 1.0);
	void zirehe_deydi(double enerji);
	/// Zərbə dalğası (kPa). Hədlər: qulaq 35, ağciyər 100, ölümcül ~400
	void dalga(double kpa);
	void oldur(const String &s);
	double axin() const;
	void yenile(double dt);
	/// Döyüş qabiliyyəti 0..1
	double gucu() const;
	/// Ən çox qanaxan sarınmamış yara (yoxdursa nullptr)
	Yara *sarinacaq();
	bool sarinacaq_var() { return sarinacaq() != nullptr; }
	void sari(Yara &y);
};
