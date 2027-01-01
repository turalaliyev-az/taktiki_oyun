#include "cedvel_sinagi.h"

#include "maneler.h"

namespace {
void yaz(const String &s) { UtilityFunctions::print(s); }
double suret(const char *patron, double m) { return Balistika::cedvel(patron, { m })[0].v; }
/// Patronun m metrdən materiala deşmə dərinliyi (m)
double desme(const char *patron, Mat mat, double m) { return Maneler::derinlik(Balistika::patron(patron), mat, suret(patron, m)); }
} // namespace

void CedvelSinagi::yoxla(const String &ad, double deyer, double ist, double tol) {
	const double f = absf(deyer - ist) / absf(ist);
	if (f > tol) sehv++;
	yaz(vformat("%s %-46s hesab %9.2f  istinad %9.2f  fərq %5.1f%%"_s, f <= tol ? "OK  "_s : "SƏHV"_s, ad, deyer, ist, f * 100));
}

void CedvelSinagi::_ready() {
	yaz("-- .338 Scenar 16.2 q, V0=905 (Lapua 2011 kataloqu)");
	static const double V_IST[] = { 905, 856, 762, 631, 513, 409, 328 }, D_IST[] = { 0, 0, -.336, -2.165, -6.238, -13.721, -26.585 };
	const std::vector<double> mes{ 0, 100, 300, 600, 900, 1200, 1500 };
	const std::vector<Balistika::Setir> c = Balistika::cedvel(".338", mes);
	const double h = .05, buc = (h - c[1].dusme) / 100.0;
	for (size_t i = 1; i < mes.size(); i++) {
		yoxla(vformat("sürət %d m"_s, mes[i]), c[i].v, V_IST[i], .04);
		if (i > 1) yoxla(vformat("düşmə %d m (100 m sıfır)"_s, mes[i]), c[i].dusme + buc * mes[i] - h, D_IST[i], .07);
	}
	yaz("-- Deşmə"_s);
	yoxla("M80 -> polad, 620 m (NATO 3.45 mm)", desme("7.62x51", Mat::POLAD, 620) * 1000, 3.45, .2);
	yoxla("M993 zirehdeşən -> polad, 100 m (18 mm)"_s, desme("7.62x51 AP", Mat::POLAD, 100) * 1000, 18.0, .25);
	yoxla("M995 zirehdeşən -> polad, 100 m (12 mm)"_s, desme("5.56 AP", Mat::POLAD, 100) * 1000, 12.0, .25);
	struct Hal { const char *patron; Mat mat; double m; };
	static const Hal HAL[] = {
		{ "7.62x39 AP", Mat::POLAD, 200 }, { ".338 AP", Mat::POLAD, 100 }, { "7.62x39", Mat::POLAD, 300 }, { "5.56", Mat::POLAD, 100 },
		{ "7.62x39", Mat::KERPIC, 100 }, { "5.56", Mat::KERPIC, 100 }, { "7.62x51", Mat::AGAC, 100 }, { "7.62x51", Mat::BETON, 50 },
		{ ".338", Mat::BETON, 50 }, { "7.62x51", Mat::QUM, 100 }, { "5.56", Mat::ET, 20 }, { "9x19", Mat::AGAC, 20 },
	};
	for (const Hal &t : HAL) {
		const bool polad = t.mat == Mat::POLAD;
		yaz(vformat("     %-8s -> %-7s %4d m: %6.1f %s", t.patron, Maneler::M(t.mat).kod, t.m, desme(t.patron, t.mat, t.m) * (polad ? 1000 : 100), polad ? "mm" : "sm"));
	}
	for (const char *p : { "5.56", "7.62x51", ".338", "5.56 AP", "7.62x51 AP" })
		yaz(vformat("     zireh 20 mm, %-8s 50 m: qalıq %d m/s"_s, p, Maneler::qaliq_suret(Balistika::patron(p), Mat::ZIREH, suret(p, 50), .02)));
	yaz("-- Külək 5 m/s yandan, .338, 1000 m"_s);
	{
		Balistika::KulekSaxla saxla(V(5, 0, 0));
		yaz(vformat("     sürüşmə %.2f m"_s, Balistika::cedvel(".338", { 1000 })[0].yan));
	}
	yaz("SƏHV SAYI: "_s + itos(sehv));
	get_tree()->quit(sehv ? 1 : 0);
}
