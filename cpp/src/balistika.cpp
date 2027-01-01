#include "balistika.h"

namespace Balistika {

double temperatur_c = 15.0;
double tezyiq_pa = 101325.0;
Vector3 kulek;

namespace {
struct Noqte { double mach, cd; };

constexpr Noqte G7[] = {
	{ 0.0, .1198 }, { 0.5, .1194 }, { 0.6, .1194 }, { 0.7, .1202 }, { 0.75, .1215 }, { 0.8, .1242 }, { 0.825, .1266 }, { 0.85, .1306 }, { 0.875, .1368 },
	{ 0.9, .1464 }, { 0.925, .1660 }, { 0.95, .2054 }, { 0.975, .2993 }, { 1.0, .3803 }, { 1.025, .4015 }, { 1.05, .4043 }, { 1.075, .4034 }, { 1.1, .4014 },
	{ 1.15, .3955 }, { 1.2, .3884 }, { 1.3, .3732 }, { 1.4, .3580 }, { 1.5, .3440 }, { 1.6, .3315 }, { 1.7, .3209 }, { 1.8, .3117 }, { 1.9, .3042 }, { 2.0, .2980 },
	{ 2.2, .2864 }, { 2.4, .2752 }, { 2.6, .2643 }, { 2.8, .2533 }, { 3.0, .2424 }, { 3.2, .2313 }, { 3.4, .2205 }, { 3.6, .2106 }, { 4.0, .1935 }, { 5.0, .1618 }
};
constexpr Noqte G1[] = {
	{ 0.0, .2629 }, { 0.2, .2344 }, { 0.4, .2104 }, { 0.6, .2034 }, { 0.7, .2165 }, { 0.8, .2546 }, { 0.85, .2901 }, { 0.9, .3415 }, { 0.95, .4084 }, { 1.0, .4805 },
	{ 1.05, .5427 }, { 1.1, .5883 }, { 1.15, .6191 }, { 1.2, .6393 }, { 1.3, .6589 }, { 1.4, .6621 }, { 1.5, .6573 }, { 1.6, .6474 }, { 1.8, .6210 }, { 2.0, .5934 },
	{ 2.2, .5695 }, { 2.5, .5397 }, { 3.0, .5133 }, { 3.5, .5040 }, { 4.0, .5006 }, { 5.0, .4988 }
};
constexpr Noqte QELPE[] = { { 0.0, .80 }, { 0.7, .85 }, { 1.0, 1.15 }, { 1.4, 1.25 }, { 2.0, 1.15 }, { 5.0, 1.05 } };

template <size_t N> double oxu(const Noqte (&t)[N], double mach) {
	if (mach >= t[N - 1].mach) return t[N - 1].cd;
	size_t a = 0, b = N - 1;
	while (b - a > 1) {
		size_t o = (a + b) >> 1;
		if (t[o].mach <= mach) a = o;
		else b = o;
	}
	return lerpf(t[a].cd, t[b].cd, (mach - t[a].mach) / (t[b].mach - t[a].mach));
}

const HashMap<String, Patron> &patronlar() {
	static const HashMap<String, Patron> *t = nullptr;
	if (t) return *t;
	auto *m = new HashMap<String, Patron>();
	auto elave = [m](const char *kod, const char *ad, double kutle, double cap, double v0, double bc, Eyri e, double barit, double ks, double ky, double nk = 0, double nc = 0) {
		Patron p;
		p.kod = kod;
		p.ad = String::utf8(ad);
		p.kutle = kutle; p.cap = cap; p.k_sert = ks; p.k_yumsaq = ky; p.nuve_kutle = nk; p.nuve_cap = nc;
		p.v0 = v0; p.bc = bc; p.eyri = e; p.barit = barit;
		(*m)[p.kod] = p;
	};
	elave("5.56", "5.56×45 mm (SS109 tipli)", .00402, .00570, 900, .151, Eyri::G7, .00170, 1.3, 2.6);
	elave("7.62x39", "7.62×39 mm (polad nüvəli)", .0079, .00792, 715, .138, Eyri::G7, .00160, 1.0, 1.5);
	elave("7.62x51", "7.62×51 mm (M80 tipli)", .0095, .00782, 838, .200, Eyri::G7, .00300, 2.0, 1.7);
	elave(".338", ".338 LM 16.2 q (OTM)", .0162, .00861, 905, .322, Eyri::G7, .00620, 2.0, 1.9);
	elave("7.62x54R", "7.62×54R mm (LPS tipli)", .0096, .00790, 845, .190, Eyri::G7, .00310, 1.6, 1.5);
	// zirehdeşən: volfram/polad nüvə
	elave("5.56 AP", "5.56×45 mm zirehdeşən (M995 tipli)", .0034, .00570, 1013, .148, Eyri::G7, .00175, 1.05, 1.2, .00235, .0045);
	elave("7.62x39 AP", "7.62×39 mm zirehdeşən (BZ tipli)", .0077, .00792, 735, .142, Eyri::G7, .00160, 1.0, 1.2, .0045, .0060);
	elave("7.62x51 AP", "7.62×51 mm zirehdeşən (M993 tipli)", .0082, .00782, 930, .189, Eyri::G7, .00310, 1.05, 1.2, .0059, .0056);
	elave(".338 AP", ".338 LM zirehdeşən", .0161, .00861, 900, .280, Eyri::G7, .00620, 1.05, 1.2, .0092, .0066);
	elave("9x19", "9×19 mm", .0080, .00902, 360, .150, Eyri::G1, .00040, 2.4, 1.3);
	t = m;
	return *t;
}
} // namespace

const Patron &patron(const String &kod) {
	const Patron *p = patronlar().getptr(kod);
	CRASH_COND_MSG(!p, "Naməlum patron: "_s + kod);
	return *p;
}
bool patron_var(const String &kod) { return patronlar().has(kod); }

double hava_sixligi() { return tezyiq_pa / (287.05 * (temperatur_c + 273.15)); }
double ses_sureti() { return 331.3 * std::sqrt(1.0 + temperatur_c / 273.15); }

double cd(Eyri e, double mach) {
	switch (e) {
		case Eyri::G7: return oxu(G7, mach);
		case Eyri::G1: return oxu(G1, mach);
		default: return oxu(QELPE, mach);
	}
}

Vector3 tecil(const Vector3 &v, double bc_si, Eyri e, double rho, double ses) {
	Vector3 n = v - kulek;
	double s = n.length();
	if (s < .01) return V(0, -G, 0);
	return n * real_t(-rho * s * cd(e, s / ses) * PI / (8.0 * bc_si)) + V(0, -G, 0);
}

Addim addim(const Vector3 &p, const Vector3 &v, double bc_si, Eyri e, double dt) {
	double rho = hava_sixligi(), c = ses_sureti();
	Vector3 vm = v + tecil(v, bc_si, e, rho, c) * dt * .5;
	return { p + vm * dt, v + tecil(vm, bc_si, e, rho, c) * dt };
}

std::vector<Setir> cedvel(const String &kod, const std::vector<double> &mes, double v0) {
	const Patron &d = patron(kod);
	Vector3 p, v = V(0, 0, -(v0 > 0 ? v0 : d.v0));
	double t = 0;
	size_t i = 0;
	const double dt = .002;
	std::vector<Setir> out;
	out.reserve(mes.size());
	while (i < mes.size() && t < 12.0) {
		if (mes[i] <= 0) {
			out.push_back({ 0, v.length(), 0, 0, 0 });
			i++;
			continue;
		}
		Addim r = addim(p, v, d.bc * BC_SI, d.eyri, dt);
		while (i < mes.size() && -r.p.z >= mes[i]) {
			double f = (mes[i] + p.z) / (p.z - r.p.z);
			Vector3 q = p.lerp(r.p, f);
			out.push_back({ mes[i], v.lerp(r.v, f).length(), t + dt * f, q.y, q.x });
			i++;
		}
		p = r.p;
		v = r.v;
		t += dt;
	}
	return out;
}

double sifir_bucagi(const String &kod, double mesafe, double nisan_hund) {
	KulekSaxla sakit{ Vector3() };
	std::vector<Setir> c = cedvel(kod, { mesafe });
	return c.empty() ? 0.0 : std::atan2(nisan_hund - c[0].dusme, mesafe);
}

double tepme_impulsu(const String &kod, double qaz) {
	const Patron &d = patron(kod);
	return d.kutle * d.v0 + d.barit * 1.6 * d.v0 * qaz;
}

} // namespace Balistika
