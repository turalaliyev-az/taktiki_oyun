#include "beden.h"

#include <cstring>

namespace {
enum class Tip { BEYIN, ANI, AGRI, ARTERIYA, NEFES, UREK, ONURGA, AYAQ, QOL };

struct Orqan {
	const char *ad;
	Vector3 a, b;  ///< orqanın oxu; -z ön, +x sağ tərəf
	double r;      ///< radius
	double el;     ///< müvəqqəti boşluğa həssaslıq
	double qan;    ///< zədələnəndə qan itkisi, l/dəq
	Tip t;
};

const std::vector<Orqan> &orqanlar(Hisse h) {
	static const std::vector<Orqan> T[HISSE_SAY] = {
		{ // baş
			{ "beyin", V(0, .03, -.03), V(0, .03, .04), .062, .7, .6, Tip::BEYIN },
			{ "beyin kötüyü", V(0, -.05, .03), V(0, -.01, .03), .018, .6, .3, Tip::ANI },
			{ "üz sümükləri", V(0, -.05, -.06), V(0, -.02, -.07), .045, .1, .25, Tip::AGRI } },
		{ // boyun
			{ "yuxu arteriyası", V(-.035, -.05, -.015), V(-.035, .05, -.015), .006, .25, 1.4, Tip::ARTERIYA },
			{ "yuxu arteriyası", V(.035, -.05, -.015), V(.035, .05, -.015), .006, .25, 1.4, Tip::ARTERIYA },
			{ "boyun fəqərələri", V(0, -.05, .025), V(0, .05, .025), .018, .15, .1, Tip::ANI },
			{ "nəfəs borusu", V(0, -.05, -.035), V(0, .05, -.035), .011, .1, .1, Tip::NEFES } },
		{ // sinə
			{ "ürək", V(-.015, .01, -.03), V(-.045, -.05, -.045), .040, .45, 3.5, Tip::UREK },
			{ "aorta", V(-.005, .10, .02), V(-.01, -.16, .045), .013, .3, 4.0, Tip::ARTERIYA },
			{ "sağ ağciyər", V(.085, .08, 0), V(.09, -.09, .01), .062, .12, .40, Tip::NEFES },
			{ "sol ağciyər", V(-.09, .08, .01), V(-.10, -.09, .02), .056, .12, .38, Tip::NEFES },
			{ "onurğa", V(0, -.17, .078), V(0, .17, .07), .019, .12, .15, Tip::ONURGA } },
		{ // qarın
			{ "qaraciyər", V(.09, .09, -.02), V(.02, .08, -.045), .052, .6, 1.0, Tip::AGRI },
			{ "dalaq", V(-.10, .08, .03), V(-.09, .05, .03), .030, .6, .7, Tip::AGRI },
			{ "böyrək", V(.065, .05, .05), V(.065, -.02, .05), .028, .5, .5, Tip::AGRI },
			{ "qarın aortası", V(0, .13, .04), V(0, -.05, .045), .011, .3, 3.5, Tip::ARTERIYA },
			{ "bağırsaq", V(-.05, -.03, -.03), V(.05, -.03, -.03), .065, .15, .18, Tip::AGRI },
			{ "onurğa", V(0, .14, .07), V(0, -.12, .07), .021, .12, .15, Tip::ONURGA },
			{ "çanaq sümüyü", V(-.11, -.08, .02), V(.11, -.08, .02), .030, .1, .45, Tip::AYAQ } },
		{ // bazu
			{ "bazu arteriyası", V(.012, .13, .01), V(.012, -.13, .0), .004, .2, .45, Tip::ARTERIYA },
			{ "bazu sümüyü", V(0, .14, 0), V(0, -.14, 0), .012, .12, .08, Tip::QOL } },
		{ // said
			{ "said sümükləri", V(0, .12, 0), V(0, -.12, 0), .015, .12, .10, Tip::QOL } },
		{ // bud
			{ "bud arteriyası", V(.02, .20, -.035), V(.02, -.18, .03), .0055, .25, 1.3, Tip::ARTERIYA },
			{ "bud sümüyü", V(0, .20, 0), V(0, -.20, 0), .015, .12, .25, Tip::AYAQ } },
		{ // baldır
			{ "baldır sümüyü", V(0, .18, -.01), V(0, -.18, -.01), .018, .12, .12, Tip::AYAQ } },
	};
	return T[h];
}

bool etraf(Hisse h) { return h >= BAZU; }
} // namespace

String Beden::hisse_adi(Hisse h) {
	static const char *AD[] = { "baş", "boyun", "sinə", "qarın", "bazu", "said", "bud", "baldır" };
	return String::utf8(AD[h]);
}

std::vector<const char *> Beden::yarala(Hisse h, const Vector3 &a, const Vector3 &b, double enerji, double cap, double k) {
	double uz = maxf(a.distance_to(b), .02);
	// Müvəqqəti boşluğun radiusu: π·r²·P = dE/dx, P ≈ 1 MPa
	double bosluq = std::sqrt(enerji / uz / (PI * 1.0e6));
	std::vector<const char *> adlar;
	double axin = .03 + .00006 * enerji;
	for (const Orqan &o : orqanlar(h)) {
		if (parca_mesafesi(a, b, o.a, o.b) > o.r + cap * .5 * k + bosluq * o.el) continue;
		bool var = false;
		for (const char *x : adlar) var = var || !std::strcmp(x, o.ad);
		if (!var) adlar.push_back(o.ad);
		axin += o.qan;
		switch (o.t) {
			case Tip::ANI: oldur(String::utf8(o.ad)); break;
			case Tip::BEYIN:
				if (enerji > 60) oldur("beyin");
				else hussuz = true;
				break;
			case Tip::UREK:
				if (urek_t < 0) urek_t = randf_range(5, 11);
				break;
			case Tip::ONURGA: iflic = true; ayaq = 0; agri += .3; break;
			case Tip::AYAQ: ayaq = minf(ayaq, h != QARIN ? .15 : .3); agri += .3; break;
			case Tip::QOL: qol *= .35; agri += .25; break;
			case Tip::NEFES: nefes *= .55; agri += .15; break;
			case Tip::AGRI: agri += .3; break;
			case Tip::ARTERIYA: break;
		}
	}
	if (h == BUD || h == BALDIR) ayaq = minf(ayaq, .6);
	if (h == BAZU || h == SAID) qol = minf(qol, .65);
	yaralar.push_back({ h, adlar, axin, false });
	agri = minf(agri + .15 + enerji / 4000.0, 1.2);
	sok = minf(sok + .2 + enerji / 1100.0, 1.5);
	return adlar;
}

void Beden::zirehe_deydi(double enerji) {
	agri = minf(agri + enerji / 14000.0, 1.0);
	sok = minf(sok + enerji / 3500.0, 1.2);
}

void Beden::dalga(double kpa) {
	if (kpa > 20) {
		qulaq = maxf(qulaq, minf(kpa / 6.0, 40.0));
		sok = minf(sok + kpa / 120.0, 1.5);
	}
	if (kpa > 100) {
		nefes *= .5;
		yaralar.push_back({ SINE, { "ağciyər barotravması" }, .5, false });
		agri = 1.0;
	}
	if (kpa > 200 && randf() < (kpa - 200) / 250.0) oldur("zərbə dalğası"_s);
}

void Beden::oldur(const String &s) {
	if (olu) return;
	olu = true;
	sebeb = s;
}

double Beden::axin() const {
	double s = 0;
	for (const Yara &y : yaralar) s += y.axin;
	return s;
}

void Beden::yenile(double dt) {
	if (olu) return;
	qan -= axin() * std::pow(qan / 5.0, 2) * dt / 60.0;
	agri = maxf(agri - dt * .006, minf(.12 * double(yaralar.size()), .6));
	sok = maxf(sok - dt * .22, 0);
	qulaq = maxf(qulaq - dt, 0);
	if (urek_t >= 0) {
		urek_t -= dt;
		if (urek_t < 0) {
			hussuz = true;
			oldur("ürək"_s);
		}
	}
	if (qan < 2.9) hussuz = true;
	if (qan < 2.4) oldur("qan itkisi");
}

double Beden::gucu() const {
	if (olu || hussuz) return 0;
	return clampf(1.0 - agri * .45, .2, 1) * clampf((qan - 2.6) / 1.6, .1, 1) * lerpf(.6, 1, nefes);
}

Yara *Beden::sarinacaq() {
	Yara *e = nullptr;
	for (Yara &y : yaralar)
		if (!y.sarildi && (!e || y.axin > e->axin)) e = &y;
	return e;
}

void Beden::sari(Yara &y) {
	y.sarildi = true;
	y.axin *= etraf(y.hisse) ? .04 : .4; // turniket / basma sarğısı
}
