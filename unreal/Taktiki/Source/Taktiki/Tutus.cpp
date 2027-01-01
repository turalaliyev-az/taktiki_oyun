#include "Tutus.h"

#include "Skelet.h"

namespace gd {
namespace Tutus {
namespace {
struct Acar { double t; El e; };

/// Əl daraqda. asagi: daraq yuvadan nə qədər çıxıb (m)
El daraq_t(const SilahHisse &h, const Silah &S, double asagi = 0) {
	switch (S.Dq) {
		case EDaraq::Ust: return { h.daraq_yeri + V(-.045 - asagi * .9, -.030 + asagi * .25, -.02 - asagi * .5), V(.42, .10, -.90), V(.88, -.30, .36) };
		case EDaraq::Tek: return { h.daraq_yeri + V(-.006, -.086 - asagi * .7, .012 + asagi * .6), V(.35, .40, -.85), V(.20, .90, .38) };
		case EDaraq::Raket: return { h.daraq_yeri + V(-.010, -.058 - asagi * .5, -asagi * 2.4), V(.62, .22, -.75), V(.42, .90, .10) };
		default: return { h.daraq_yeri + V(-.004, -.075 - asagi, -.005 + asagi * .15), V(.25, .12, -.96), V(.96, .02, .25) };
	}
}
/// Qoşma dəstəyi sol əldə: ovuc sağa baxır, barmaqlar üstdən qarmaqlayır
El cekme_sol(const SilahHisse &h, double geri = 0) { return { h.cekme_yeri + V(-.030, .012, .030 + geri), V(.35, .10, -.93), V(.92, -.25, .28) }; }
El surgu_t(const SilahHisse &h, const Silah &S, double geri = 0, double qalx = 0) {
	if (S.Sinif == ESinif::Pulemyot && S.bKod && S.Cek == ECek::Sag && !S.bArtiq) return { h.cekme_yeri + V(.026, .006, .040 + geri), V(-.45, -.1, -.88), V(-.80, -.25, .5) };
	return { h.gilz + V(.030 + .012 * qalx, .006 + .035 * qalx, .045 + geri), V(-.55, -.1, -.8), V(-.75, -.35, .5) };
}
El qat(const El &a, const El &b, double k) {
	k = smoothstep(0, 1, k);
	return { a.p.lerp(b.p, k), a.f.lerp(b.f, k).normalized(), a.o.lerp(b.o, k).normalized() };
}
El yol(const std::vector<Acar> &ac, double u) {
	for (size_t i = 1; i < ac.size(); i++)
		if (u <= ac[i].t) return qat(ac[i - 1].e, ac[i].e, (u - ac[i - 1].t) / maxf(ac[i].t - ac[i - 1].t, .001));
	return ac.back().e;
}
} // namespace

El sag(const SilahHisse &h, const Silah &S) {
	return { h.sag_el + V(.004, .012, .0), S.tapanca ? V(-.05, .05, -1) : V(-.10, .12, -1), V(-1, -.05, .10) };
}
El sol(const SilahHisse &h, const Silah &S) {
	if (S.tapanca) return { h.sol_el + V(-.018, 0, -.012), V(.45, -.15, -.88), V(.88, .05, .45) };
	return { h.sol_el + V(-.006, .002, 0), V(.62, .22, -.75), V(.42, .90, .10) };
}

Doldurma doldurma(const SilahHisse &h, const Silah &S, double u, bool bos, const Vector3 &cib) {
	El L = sol(h, S), Rr = sag(h, S), d0 = daraq_t(h, S), d1 = daraq_t(h, S, .16), c{ cib, V(.3, -.75, -.55), V(.9, .3, .1) };
	const double k = bos ? .70 : .86; // daraq yerinə oturduğu an
	std::vector<Acar> ac = { { 0, L }, { k * .17, d0 }, { k * .30, d1 }, { k * .55, c }, { k * .60, c }, { k * .84, d1 }, { k, d0 } };
	Doldurma o;
	o.var = true;
	o.sag = Rr;
	if (!bos) {
		ac.push_back({ 1.0, L });
	} else if (S.surgulu || S.Cek == ECek::Sag) {
		ac.push_back({ k + .12, L });
		El s0 = surgu_t(h, S);
		if (S.surgulu) {
			El s1 = surgu_t(h, S, S.yol, 1);
			o.sag = yol({ { 0, Rr }, { .70, Rr }, { .78, s1 }, { .83, s1 }, { .90, surgu_t(h, S, 0, 1) }, { .94, s0 }, { 1, Rr } }, u);
			o.surgu = 1.0 - clampf((u - .83) / .07, 0, 1);
			o.qalx = 1.0 - clampf((u - .90) / .04, 0, 1);
		} else {
			El s1 = surgu_t(h, S, S.yol);
			o.sag = yol({ { 0, Rr }, { .68, Rr }, { .77, s0 }, { .84, s1 }, { .87, s1 }, { 1, Rr } }, u);
			o.surgu = u < .85 ? clampf((u - .77) / .07, 0, 1) : clampf(1 - (u - .85) / .02, 0, 1);
			o.cekme = o.surgu;
			if (S.bTutucu) o.surgu = u < .85 ? 1 : o.surgu; // SVD, M82: sürgü onsuz da arxadadır
		}
	} else if (S.Cek == ECek::Sol && !S.tapanca) { // sol əl qoşma dəstəyini çəkib buraxır
		El s0 = cekme_sol(h), s1 = cekme_sol(h, S.yol);
		ac.push_back({ k + .10, s0 });
		ac.push_back({ k + .16, s1 });
		ac.push_back({ k + .18, s1 });
		ac.push_back({ 1.0, L });
		o.cekme = u < k + .17 ? clampf((u - k - .10) / .06, 0, 1) : clampf(1 - (u - k - .17) / .02, 0, 1);
		o.surgu = S.bTutucu && u < k + .17 ? 1.0 : o.cekme;
	} else {
		El sl{ S.tapanca ? V(-.03, .0, -.02) : V(-.045, .004, .03), V(.2, .35, -.9), V(1, 0, .1) }, sl2 = sl;
		sl2.p += V(.018, 0, 0);
		ac.push_back({ k + .09, sl });
		ac.push_back({ k + .12, sl2 });
		ac.push_back({ k + .16, sl });
		ac.push_back({ 1.0, L });
		o.surgu = 1.0 - clampf((u - k - .12) / .02, 0, 1);
	}
	o.sol = yol(ac, u);
	o.gor = S.Dq == EDaraq::Raket ? u > k * .56 : !(u > k * .50 && u < k * .62);
	if (u > k * .17 && u < k) { // daraq əldə olanda ovucla birlikdə hərəkət edir
		Basis q = Skelet::cerceve(o.sol.f, o.sol.o) * Skelet::cerceve(d0.f, d0.o).transposed();
		o.daraq = Transform3D(q, o.sol.p - q * d0.p);
	}
	if (S.Dq == EDaraq::Baraban) { // baraban yerindən sola açılır, gilizlər tökülür, yenisi dolur
		const double a = S.tapanca ? smoothstep(k * .06, k * .20, u) * (1 - smoothstep(k * .90, k, u)) : 0;
		o.daraq = Transform3D(Basis(), V(-.034, -.010, 0) * a);
		o.gor = true;
	}
	o.egim = smoothstep(0, .12, u) * (1 - smoothstep(k + .02, 1, u));
	return o;
}

Doldurma tek_doldurma(const SilahHisse &h, const Silah &S, int faza, double u, const Vector3 &cib) {
	const El L = sol(h, S), d0 = daraq_t(h, S), d1 = daraq_t(h, S, .10), c{ cib, V(.3, -.75, -.55), V(.9, .3, .1) };
	Doldurma o;
	o.var = true;
	o.sag = sag(h, S);
	o.egim = faza == 0 ? smoothstep(0, 1, u) : (faza == 1 ? 1 : 1 - smoothstep(0, 1, u));
	o.sol = faza == 0 ? qat(L, c, u) : (faza == 1 ? yol({ { 0, c }, { .42, d1 }, { .64, d0 }, { .72, d0 }, { 1, c } }, u) : qat(c, L, u));
	o.gor = faza == 1 && u < .66;
	const Basis q = Skelet::cerceve(o.sol.f, o.sol.o) * Skelet::cerceve(d0.f, d0.o).transposed();
	o.daraq = Transform3D(q, o.sol.p - q * d0.p);
	o.surgu = S.bTutucu ? 1 : 0;
	return o;
}

Pompa pompa_cek(const SilahHisse &h, const Silah &S, double u) {
	const double g = smoothstep(.16, .42, u) * (1 - smoothstep(.52, .84, u));
	El L = sol(h, S);
	L.p.z += S.yol * g;
	return { L, g };
}

Surgu surgu_cek(const SilahHisse &h, const Silah &S, double u) {
	El Rr = sag(h, S), s = surgu_t(h, S), q = surgu_t(h, S, 0, 1), g = surgu_t(h, S, S.yol, 1);
	return { yol({ { 0, Rr }, { .12, Rr }, { .28, s }, { .38, q }, { .54, g }, { .60, g }, { .76, q }, { .84, s }, { 1, Rr } }, u),
		smoothstep(.28, .38, u) * (1 - smoothstep(.76, .84, u)), smoothstep(.38, .54, u) * (1 - smoothstep(.60, .76, u)) };
}

void hisseler(const SilahHisse &h, const Silah &S, double surgu, double qalx, double tetik, double cekme) {
	if (h.surgu) {
		Transform3D t = h.surgu0;
		t.origin.z += S.yol * surgu;
		if (qalx > 0) t = Transform3D(Basis(V_ARXA, qalx * 1.15), Vector3()) * t;
		h.surgu->set_transform(t);
	}
	if (h.cekme && S.bKod) h.cekme->set_transform(Transform3D(Basis(), h.cekme0.origin + V(0, 0, S.yol * cekme)));
	if (h.tetik) h.tetik->set_transform(h.tetik0 * Transform3D(Basis(S.tapanca || S.mosin ? V_ARXA : V_SAG, -tetik * .22), Vector3()));
}
} // namespace Tutus
} // namespace gd
