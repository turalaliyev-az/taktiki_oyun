#include "tutus.h"

#include "skelet.h"

namespace Tutus {
namespace {
struct Acar { double t; El e; };

El daraq_t(const SilahHisse &h, double asagi = 0) { return { h.daraq_yeri + V(-.004, -.075 - asagi, -.005 + asagi * .15), V(.25, .12, -.96), V(.96, .02, .25) }; }
El surgu_t(const SilahHisse &h, double geri = 0, double qalx = 0) {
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
	El L = sol(h, S), Rr = sag(h, S), d0 = daraq_t(h), d1 = daraq_t(h, .16), c{ cib, V(.3, -.75, -.55), V(.9, .3, .1) };
	const double k = bos ? .70 : .86; // daraq yerinə oturduğu an
	std::vector<Acar> ac = { { 0, L }, { k * .17, d0 }, { k * .30, d1 }, { k * .55, c }, { k * .60, c }, { k * .84, d1 }, { k, d0 } };
	Doldurma o;
	o.var = true;
	o.sag = Rr;
	if (!bos) {
		ac.push_back({ 1.0, L });
	} else if (S.surgulu || S.akm) {
		ac.push_back({ k + .12, L });
		El s0 = surgu_t(h);
		if (S.surgulu) {
			El s1 = surgu_t(h, S.yol, 1);
			o.sag = yol({ { 0, Rr }, { .70, Rr }, { .78, s1 }, { .83, s1 }, { .90, surgu_t(h, 0, 1) }, { .94, s0 }, { 1, Rr } }, u);
			o.surgu = 1.0 - clampf((u - .83) / .07, 0, 1);
			o.qalx = 1.0 - clampf((u - .90) / .04, 0, 1);
		} else {
			El s1 = surgu_t(h, S.yol);
			o.sag = yol({ { 0, Rr }, { .68, Rr }, { .77, s0 }, { .84, s1 }, { .87, s1 }, { 1, Rr } }, u);
			o.surgu = u < .85 ? clampf((u - .77) / .07, 0, 1) : clampf(1 - (u - .85) / .02, 0, 1);
		}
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
	o.gor = !(u > k * .50 && u < k * .62);
	if (u > k * .17 && u < k) { // daraq əldə olanda ovucla birlikdə hərəkət edir
		Basis q = Skelet::cerceve(o.sol.f, o.sol.o) * Skelet::cerceve(d0.f, d0.o).transposed();
		o.daraq = Transform3D(q, o.sol.p - q * d0.p);
	}
	o.egim = smoothstep(0, .12, u) * (1 - smoothstep(k + .02, 1, u));
	return o;
}

Surgu surgu_cek(const SilahHisse &h, const Silah &S, double u) {
	El Rr = sag(h, S), s = surgu_t(h), q = surgu_t(h, 0, 1), g = surgu_t(h, S.yol, 1);
	return { yol({ { 0, Rr }, { .12, Rr }, { .28, s }, { .38, q }, { .54, g }, { .60, g }, { .76, q }, { .84, s }, { 1, Rr } }, u),
		smoothstep(.28, .38, u) * (1 - smoothstep(.76, .84, u)), smoothstep(.38, .54, u) * (1 - smoothstep(.60, .76, u)) };
}

void hisseler(const SilahHisse &h, const Silah &S, double surgu, double qalx, double tetik) {
	if (h.surgu) {
		Transform3D t = h.surgu0;
		t.origin.z += S.yol * surgu;
		if (qalx > 0) t = Transform3D(Basis(V_ARXA, qalx * 1.15), Vector3()) * t;
		h.surgu->set_transform(t);
	}
	if (h.tetik) h.tetik->set_transform(h.tetik0 * Transform3D(Basis(S.tapanca || S.mosin ? V_ARXA : V_SAG, -tetik * .22), Vector3()));
}
} // namespace Tutus
