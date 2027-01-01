#include "topcu.h"

#include "balistika.h"
#include "esas.h"
#include "gulle_sistemi.h"
#include "hava.h"
#include "manee.h"
#include "reb.h"
#include "ses.h"
#include "tustu.h"
#include "xerite.h"


namespace {
constexpr double KUTLE = 43.2;
constexpr double BC = 2.5 * 703.07; ///< G7, V0=565 ilə 14.6 km maksimal məsafəyə görə uyğunlaşdırılıb
constexpr double TNT = 7.0;         ///< 6.6 kq TNT/B tərkibi
} // namespace

Topcu::Topcu() {
	double a = randfn(0, 1.0), b = randfn(0, 1.0);
	xeta = V2(a * 26, b * 14);
}

Topcu::Ucus Topcu::trayektoriya(double yuks, double v0, double y0, double y1, double dt) {
	Vector3 p = V(0, y0, 0), v = V(std::cos(yuks), std::sin(yuks), 0) * v0, son = p;
	double t = 0;
	while (t < 120) {
		const double hava = 1.225 * std::exp(-p.y / 9100.0), ses = 20.047 * std::sqrt(288.15 - .0065 * p.y);
		const Vector3 vm = v + Balistika::tecil(v, BC, Eyri::G7, hava, ses) * dt * .5;
		son = p;
		p += vm * dt;
		v += Balistika::tecil(vm, BC, Eyri::G7, hava, ses) * dt;
		t += dt;
		if (v.y < 0 && p.y <= y1) {
			double f = (son.y - y1) / (son.y - p.y);
			Vector3 q = son.lerp(p, f);
			return { q.x, q.z, t - dt * (1.0 - f) };
		}
	}
	return { p.x, p.z, t };
}

double Topcu::hell(double mesafe, double y0, double y1) {
	auto f = [&](double x) { return trayektoriya(x, V0, y0, y1).mesafe - mesafe; };
	double a = .2, b = .35, fa = f(a), fb = f(b);
	for (int i = 0; i < 9; i++) {
		if (absf(fb - fa) < .01) break;
		double c = clampf(b - fb * (b - a) / (fb - fa), .02, .78);
		a = b;
		fa = fb;
		b = c;
		fb = f(b);
		if (absf(fb) < .5) break;
	}
	return b;
}

double Topcu::ates_ac(const Vector3 &hedef, int say, double yayli) {
	Balistika::KulekSaxla kulek{ Vector3() }; // meteo düzəlişi hesabda artıq nəzərə alınıb
	const Vector2 d = V2(hedef.x - batareya.x, hedef.z - batareya.z);
	const double mes = d.length();
	const Vector2 yon = d / mes, yan = V2(-yon.y, yon.x);
	const double bucaq = hell(mes, batareya.y, hedef.y);
	double ilk = 0;
	for (int i = 0; i < say; i++) {
		double db = randfn(0, .00025), dv = randfn(0, 1.1);
		Ucus r = trayektoriya(bucaq + db, V0 + dv, batareya.y, hedef.y);
		Vector2 q = xz(batareya) + yon * (r.mesafe + xeta.x) + yan * (xeta.y + mes * randfn(0, .0004));
		double gec = 2.0 + (i / 4) * yayli + randf() * .7;
		ucusda.push_back({ gec + r.vaxt, V(q.x, hedef.y, q.y), false, V(yon.x * .82, -.57, yon.y * .82) });
		if (i == 0) ilk = gec + r.vaxt;
	}
	return ilk;
}

void Topcu::_physics_process(double dt) {
	for (size_t i = ucusda.size(); i-- > 0;) {
		Mermi &m = ucusda[i];
		m.t -= dt;
		if (!m.fit && m.t < 1.6) {
			m.fit = true;
			Ses::cal("vizilti", m.p + V(0, 25, 0), 6, 45);
		}
		if (m.t > 0) continue;
		const Mermi x = m;
		ucusda.erase(ucusda.begin() + i);
		// son hissə: real düşmə bucağı ilə dünyaya şüa
		Sua h = oyun->xerite->isin(x.p - x.yon * 130.0, x.p + x.yon * 60.0);
		partlat(h ? h.position + h.normal * .15 : V(x.p.x, maxf(oyun->xerite->y(x.p.x, x.p.z), 0) + .1, x.p.z), TNT, KUTLE - 6.6);
	}
}

void Topcu::partlat(const Vector3 &p, double tnt, double polad, int sayi) {
	oyun->partlayis_oldu(p);
	Ses::partlayis(p, 6.7 * std::log10(tnt / 7.0) + 7.0);
	oyun->tustu->partlayis(p, tnt);
	for (Canli *k : oyun->canlilar()) {
		const Vector3 q = k->merkez();
		const double r = p.distance_to(q);
		if (r > 160) continue;
		bool aciq = oyun->xerite->gorunur(p + V(0, .6, 0), q);
		k->dalga(Partlayis::tezyiq(tnt, r) * (aciq ? 1.0 : .45), p);
	}
	if (oyun->kecid) oyun->kecid->dalga(Partlayis::tezyiq(tnt, p.distance_to(oyun->kecid->get_global_position())));
	oyun->xerite->dagit(p, tnt);
	oyun->hava->partlayis(p, tnt);
	for (Xerite::Masin &m : oyun->xerite->masinlar) { // yaxın partlayış yanacağı alışdırır
		if (m.yanib || Partlayis::tezyiq(tnt, maxf(p.distance_to(m.p + V(0, 1, 0)) - 1.6, .5)) < 160) continue;
		m.yanib = true;
		oyun->tustu->yandir(m.p + V(0, 1.15, 0), 1.35, randf_range(110, 170));
		Xerite::Masin *k = &m;
		sonra(oyun, 3.5, false, [this, k]() { oyun->xerite->yandir(*k); });
	}
	// Qəlpələr. Gurney sürəti ≈ 1030 m/s. Hər canlıya düşən gözlənilən say N·A/(4πr²)·yan dəstə əmsalı; dəyənlər real qəlpə kimi atılır.
	if (polad <= 0) return;
	const bool top = sayi == 0;
	const double n = top ? polad * 190.0 : double(sayi), mn = top ? .0015 : .00008, mx = top ? .012 : .0004, uzq = top ? 130.0 : 25.0;
	GulleSistemi *gs = oyun->gulleler;
	for (Canli *k : oyun->canlilar()) {
		const Vector3 q = k->merkez();
		const double r = maxf(p.distance_to(q), 1.0);
		if (r > uzq) continue;
		const double goz = n * k->sahe() / (4 * PI * r * r) * 1.6;
		const int say = int(mini(int(goz) + (randf() < goz - int(goz) ? 1 : 0), 9));
		for (int i = 0; i < say; i++) {
			Vector3 hed = q + V(randfn(0, .16), randfn(0, .3) * k->sahe() * 2, randfn(0, .16));
			gs->qelpe(p + V(0, .5, 0), (hed - p - V(0, .5, 0)).normalized() * randf_range(750, 1150), randf_range(mn, mx));
		}
	}
	for (int i = 0; i < (top ? 34 : 12); i++) {
		Vector3 y = V(randfn(0, 1), absf(randfn(0, .45)), randfn(0, 1)).normalized();
		gs->qelpe(p + V(0, .4, 0), y * randf_range(700, 1100), randf_range(mn, mx) * 1.5);
	}
}
