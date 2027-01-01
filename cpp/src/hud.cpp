#include "hud.h"

#include "dron.h"
#include "esas.h"
#include "esger.h"
#include "gece.h"
#include "manee.h"
#include "oyuncu.h"
#include "reb.h"
#include "xerite.h"
#include "yer_silah.h"

#include <godot_cpp/classes/font.hpp>

#include <initializer_list>

namespace {
constexpr HorizontalAlignment ORTA = HORIZONTAL_ALIGNMENT_CENTER, SAGDAN = HORIZONTAL_ALIGNMENT_RIGHT;
const Color AG(1, 1, 1);
Vector2 yon(double a) { return V2(std::cos(a), std::sin(a)); }
Vector2 azimut(double a) { return V2(std::sin(a), -std::cos(a)); }
bool ap(const String &nov) { return nov.ends_with("AP"); }
const String &nov(const Oyuncu *o) { return o->slotlar[size_t(o->sl)].daraq.nov; }
} // namespace

Hud *Hud::yarat(Esas *oyun) {
	Hud *h = memnew(Hud);
	h->oyun = oyun;
	h->set_mouse_filter(MOUSE_FILTER_IGNORE);
	Ref<FastNoiseLite> f = yeni<FastNoiseLite>();
	f->set_noise_type(FastNoiseLite::TYPE_VALUE);
	f->set_frequency(.8);
	h->kuy_t.instantiate();
	h->kuy_t->set_width(256);
	h->kuy_t->set_height(256);
	h->kuy_t->set_noise(f);
	return h;
}
void Hud::_ready() { set_anchors_and_offsets_preset(PRESET_FULL_RECT); }

void Hud::mesaj(const String &kim, const String &metn) {
	mesajlar.push_back({ kim, metn, 9.0 });
	if (mesajlar.size() > 6) mesajlar.erase(mesajlar.begin());
}
void Hud::_process(double dt) {
	z = maxf(z - dt * 1.2, 0);
	for (size_t i = mesajlar.size(); i-- > 0;) {
		mesajlar[i].t -= dt;
		if (mesajlar[i].t < 0) mesajlar.erase(mesajlar.begin() + long(i));
	}
	queue_redraw();
}

void Hud::yaz(const Vector2 &p, const String &s, int olcu, const Color &c, HorizontalAlignment h, double en) {
	const Ref<Font> f = get_theme_default_font();
	draw_string_outline(f, p, s, h, en, olcu, 4, R(0, 0, 0, .6));
	draw_string(f, p, s, h, en, olcu, c);
}

void Hud::_draw() {
	if (oyun->hal != Esas::OYUN || !oyun->oyuncu) return;
	Oyuncu *o = oyun->oyuncu;
	Beden &b = o->beden;
	const Vector2 e = get_size(), m = e * .5;
	const double W = e.x, H = e.y;
	const Rect2 ekran(Vector2(), e);
	if (oyun->dron_baxis && oyun->dron) {
		dron(m);
		mesaj_ciz();
		return;
	}
	Camera3D *kam = o->kam;
	nisangah(o, m, H * .5 / std::tan(deg_to_rad(kam->get_fov() * .5))); // piksel / tan
	kompas(o, m);
	silah(o);
	beden(V2(62, H - 104), b, o);
	// rabitə
	Esger *ist = oyun->yaxin_rol(Esas::ISTEHKAMCI, o->get_global_position());
	const double q = Reb::radio(oyun, o->goz());
	yaz(V2(120, H - 24), vformat("Radio %d%%", q * 100), 14, q > .5 ? R(.55, .9, .55) : R(1, .55, .35));
	yaz(V2(120, H - 46), vformat("Topçu %d  Yük %d  Dron %s"_s, oyun->top_qalan, o->yuk_say + (ist ? ist->yuk_say : 0), oyun->dron_say == 0 && !oyun->dron ? "yox" : "var"), 14);
	if (o->lazer) {
		if (o->lazer_m > 0) {
			yaz(m + V2(30, 40), vformat("%d m", roundi(o->lazer_m)), 18, R(1, .4, .35));
			yaz(m + V2(30, 60), Xerite::koordinat(o->lazer_p), 13, R(1, .6, .5));
			draw_rect(Rect2(m - V2(9, 9), V2(18, 18)), R(1, .3, .25, .8), false, 1);
		} else {
			yaz(m + V2(30, 40), "---- m", 18, R(1, .4, .35));
		}
	}
	for (Canli *d : oyun->bizimkiler()) {
		if (d == static_cast<Canli *>(o) || !d->canli()) continue;
		const Vector3 p = d->goz() + V(0, .45, 0);
		if (p.distance_to(o->goz()) >= 90 || kam->is_position_behind(p)) continue;
		const Vector2 x = kam->unproject_position(p);
		draw_circle(x, 3, R(.4, .9, .5, .8));
		yaz(x + V2(-60, -8), d->ad, 11, R(.6, .95, .65, .85), ORTA, 120);
	}
	if (oyun->pelenq_rejim) pelenq(V2(W - 120, 150));
	const Vector3 op = o->get_global_position();
	if (oyun->xerite->y(op.x, op.z) < -1.2) yaz(V2(0, H * .3), "Dərin su, sahilə qayıdın"_s, 18, R(1, .7, .4), ORTA, W);
	if (oyun->reb_qalib() && !oyun->reb_yaxin()) { // son iş: aparatın yeri divar arxasından da görünür
		const Vector3 r = oyun->kecid->get_global_position() + V(0, 2.2, 0);
		if (!kam->is_position_behind(r)) {
			const Vector2 x = kam->unproject_position(r);
			PackedVector2Array u;
			for (const Vector2 &q : { V2(0, -9), V2(8, 0), V2(0, 9), V2(-8, 0) }) u.push_back(x + q);
			draw_colored_polygon(u, R(1, .5, .25, .9));
			yaz(x + V2(-90, -16), vformat("REB-i söndür, %d m"_s, roundi(xz(r - op).length())), 14, R(1, .75, .5), ORTA, 180);
		}
	}
	if (oyun->reb_yaxin()) {
		yaz(V2(0, H * .62), "F saxlayın: REB stansiyasını söndür"_s, 18, R(1, .85, .5), ORTA, W);
		if (oyun->reb_t > 0) duz(Rect2(W * .5 - 90, H * .64, 180 * oyun->reb_t / Esas::REB_SAN, 5), R(1, .8, .4));
	}
	mesaj_ciz();
	deste(o);
	if (komek) komek_ciz();
	if (!oyun->meqsed.is_empty()) yaz(V2(20, 32), oyun->meqsed, 14, R(.9, .85, .65));
	// qan itkisi və zərbə
	const double qan = clampf((4.2 - b.qan) / 1.4, 0, 1);
	if (qan > 0) duz(ekran, R(.02, .01, .01, qan * .75));
	if (z > 0) duz(ekran, R(.35, .02, .0, z * .35));
	if (b.hussuz) {
		duz(ekran, R(0, 0, 0, .9));
		yaz(V2(0, m.y), "Huşunuzu itirdiniz"_s, 22, R(.8, .8, .8), ORTA, W);
		yaz(V2(0, m.y + 30), oyun->deste_doyuscu().empty() ? "Komandanlığı götürən yoxdur, əməliyyat dayandırılır"_s : "Komandanlıq yoldaşınıza keçir"_s, 16, R(.65, .65, .65), ORTA, W);
	}
}

/// Optika toru, kolimator nöqtəsi və ya beldən atəşdə lülənin baxdığı yer
void Hud::nisangah(Oyuncu *o, const Vector2 &m, double ppr) {
	const Vector2 f = o->silah_ferqi(), nq = m + V2(-std::tan(f.x), -std::tan(f.y)) * ppr;
	if (o->S->optik == Silah::OPTIKA && o->nisan_k > .9) {
		optika(m, ppr, o);
	} else if (o->nisan_k > .75 && o->S->optik == Silah::KOLIMATOR) {
		draw_circle(nq, 2.4, R(1, .12, .08, .95));
		draw_circle(nq, 6, R(1, .1, .05, .18));
	} else if (o->nisan_k < .3 && !o->dol && o->qk < .2) {
		const double ac = 9.0 + xz(o->get_velocity()).length() * 5.0 + o->tepme.length() * 400.0;
		for (const Vector2 &v : { Vector2(0, -1), Vector2(0, 1), Vector2(-1, 0), Vector2(1, 0) }) {
			draw_line(nq + v * ac, nq + v * (ac + 7), R(0, 0, 0, .35), 3);
			draw_line(nq + v * ac, nq + v * (ac + 7), R(1, 1, 1, .7), 1.4);
		}
	}
}

void Hud::kompas(Oyuncu *o, const Vector2 &m) {
	const double yaw = fposmod(-rad_to_deg(o->get_rotation().y), 360);
	duz(Rect2(m.x - 210, 14, 420, 26), R(0, 0, 0, .28));
	for (int d = 0; d < 360; d += 5) {
		const double a = wrapf(d - yaw, -180, 180);
		if (absf(a) > 38) continue;
		const double x = m.x + a * 5.4;
		draw_line(V2(x, d % 15 ? 33 : 28), V2(x, 40), R(1, 1, 1, .7));
		if (d % 15) continue;
		yaz(V2(x - 20, 26), d == 0 ? "Şm"_s : (d == 90 ? "Şrq"_s : (d == 180 ? "Cn"_s : (d == 270 ? "Qrb"_s : itos(d)))), 12, AG, ORTA, 40);
	}
	if (oyun->reb_qalib()) { // son iş: aparatın istiqaməti
		const Vector3 v = oyun->kecid->get_global_position() - o->get_global_position();
		const double a = clampf(wrapf(rad_to_deg(std::atan2(v.x, -v.z)) - yaw, -180, 180), -38, 38), x = m.x + a * 5.4;
		draw_circle(V2(x, 48), 5, R(1, .45, .25));
		yaz(V2(x - 60, 68), vformat("REB %d m", roundi(xz(v).length())), 13, R(1, .65, .4), ORTA, 120);
	}
	PackedVector2Array u;
	u.push_back(V2(m.x, 41));
	u.push_back(V2(m.x - 5, 49));
	u.push_back(V2(m.x + 5, 49));
	draw_colored_polygon(u, R(1, .8, .3));
}

void Hud::silah(Oyuncu *o) {
	const double W = get_size().x, H = get_size().y;
	const Oyuncu::Slot &w = o->slotlar[size_t(o->sl)];
	const int tam = o->S->daraq;
	const bool az = w.daraq.n <= tam / 4, zd = ap(w.daraq.nov);
	yaz(V2(W - 330, H - 54), vformat("%s  %s  %s", o->silah, o->avto ? "avto"_s : "tək"_s, zd ? "zirehdeşən"_s : "adi güllə"_s), 15, zd ? R(.95, .75, .4) : R(.8, .82, .78), SAGDAN, 310);
	yaz(V2(W - 330, H - 22), vformat("%d%s / %d", w.daraq.n, w.lule.is_empty() ? "" : "+1", tam), 26, az ? R(1, .5, .4) : AG, SAGDAN, 310);
	for (size_t i = 0; i < w.ehtiyat.size(); i++) { // ehtiyat daraqlar: dolu hissəsi görünür
		const double x = W - 30 - double(i) * 13, h = 22.0 * w.ehtiyat[i].n / tam;
		duz(Rect2(x, H - 104, 9, 24), R(0, 0, 0, .5));
		duz(Rect2(x + 1, H - 81 - h, 7, h), ap(w.ehtiyat[i].nov) ? R(.95, .7, .35) : R(.8, .85, .8));
	}
	yaz(V2(W - 330, H - 112), vformat("sıfır %d m   qumbara %d   tüstü %d"_s, o->sifir, o->qumbara, o->tustu_say), 14, R(.85, .78, .5), SAGDAN, 310);
	if (const String g = oyun->gece->veziyyet(); !g.is_empty()) yaz(V2(W - 430, H - 134), g, 14, R(.62, .92, .82), SAGDAN, 410);
	if (o->dol) yaz(V2(0, H * .74), "Daraq dəyişilir"_s, 15, R(.9, .9, .8), ORTA, W);
	if (YerSilah *y = o->yaxin_silah())
		yaz(V2(0, H * .66), vformat("F  %s götür  (%d patron, +%d daraq)"_s, y->ad, y->daraq.n, int64_t(y->ehtiyat.size())), 17, R(1, .9, .6), ORTA, W);
}

void Hud::optika(const Vector2 &m, double ppr, Oyuncu *o) {
	const double r = get_size().y * .46, k = m.length() * 1.2;
	const Color q = R(0, 0, 0, .95), qara(0, 0, 0);
	const int n = 72;
	for (int i = 0; i < n; i++) {
		const Vector2 a = yon(TAU * i / n), b = yon(TAU * (i + 1) / n);
		PackedVector2Array p;
		for (const Vector2 &x : { m + a * r, m + b * r, m + b * k, m + a * k }) p.push_back(x);
		draw_colored_polygon(p, qara);
	}
	draw_arc(m, r, 0, TAU, 96, qara, 7, true);
	draw_line(m - V2(r, 0), m + V2(r, 0), q, 1.2);
	draw_line(m - V2(0, r), m + V2(0, r), q, 1.2);
	const double mil = ppr * .001; // 1 mil = 1 m / 1000 m
	const int ad = mil > 9 ? 1 : 5;
	for (int i = -60; i <= 60; i++) {
		if (i == 0 || i % ad || absf(i * mil) > r) continue;
		const double u = i % 5 == 0 ? 7.0 : 3.5;
		draw_line(m + V2(i * mil, -u), m + V2(i * mil, u), q, 1.2);
		draw_line(m + V2(-u, i * mil), m + V2(u, i * mil), q, 1.2);
		if (i % 5 == 0 && mil > 5) yaz(m + V2(12, i * mil + 5), itos(std::abs(i)), 11, R(.1, .1, .1));
	}
	draw_circle(m, 1.6, R(.9, .1, .05));
	// atəş kartı: oyunun öz fizikası ilə hesablanır
	const String ad_s = o->silah + nov(o);
	if (dope_s != ad_s) {
		dope_s = ad_s;
		Balistika::KulekSaxla saxla(V(5, 0, 0));
		dope = Balistika::cedvel(nov(o), { 100, 200, 300, 400, 500, 600, 700, 800, 900, 1000 });
	}
	const double x = m.x - r - 175;
	if (x < 4) return;
	yaz(V2(x, m.y - 130), "m    düzəliş   külək 5 m/s"_s, 12, R(.8, .75, .5));
	for (size_t i = 0; i < dope.size(); i++) {
		const Balistika::Setir &d = dope[i];
		const double y = m.y - 110 + double(i) * 19, e = ((o->S->nh - d.dusme) / d.m - o->sifir_b) * 1000;
		yaz(V2(x, y), vformat("%d", d.m), 13);
		yaz(V2(x + 48, y), vformat("%+.1f mil", e), 13);
		yaz(V2(x + 118, y), vformat("%.1f", d.yan / d.m * 1000), 13);
	}
	yaz(V2(x, m.y + 92), vformat("Külək %.0f m/s %s"_s, Balistika::kulek.length(), Esas::kulek_adi()), 12, R(.7, .8, .9));
}

/// Bədən sxemi: yaralı hissələr, qan, sarğı, yorğunluq
void Hud::beden(const Vector2 &p, Beden &b, Oyuncu *o) {
	const double W = get_size().x, H = get_size().y;
	auto r = [&b](std::initializer_list<Hisse> h) {
		double k = 0;
		for (const Yara &y : b.yaralar)
			for (Hisse x : h)
				if (y.hisse == x) k = maxf(k, y.sarildi ? .5 : 1.0);
		return k == 0 ? R(.75, .8, .75, .75) : (k < 1 ? R(.95, .7, .3) : R(.95, .25, .2));
	};
	draw_circle(p + V2(0, -34), 9, r({ BAS, BOYUN }));
	duz(Rect2(p + V2(-12, -23), V2(24, 20)), r({ SINE }));
	duz(Rect2(p + V2(-11, -2), V2(22, 16)), r({ QARIN }));
	for (int k : { -1, 1 }) {
		duz(Rect2(p + V2(k * 18 - 3, -22), V2(6, 34)), r({ BAZU, SAID }));
		duz(Rect2(p + V2(k * 6 - 4, 15), V2(8, 38)), r({ BUD, BALDIR }));
	}
	yaz(p + V2(-42, 74), vformat("Qan %.1f l", b.qan), 13, b.qan > 4 ? AG : R(1, .5, .4));
	if (const Yara *y = b.sarinacaq())
		yaz(V2(0, H * .78), (o->sari_t > 0 ? "Sarınır: "_s : vformat("Qanaxma %.1f l/dəq, H saxlayın: "_s, b.axin())) + Beden::hisse_adi(y->hisse), 17, R(1, .6, .45), ORTA, W);
	if (o->sari_t > 0) duz(Rect2(W * .5 - 90, H * .8, 180 * o->sari_t / 3.5, 5), R(.9, .8, .5));
	if (o->yorgun > .3) duz(Rect2(p + V2(38, 50), V2(4, -80 * o->yorgun)).abs(), R(.9, .75, .4, .7));
}

void Hud::pelenq(const Vector2 &p) {
	draw_circle(p, 82, R(0, .05, .02, .6));
	draw_arc(p, 82, 0, TAU, 48, R(.4, .9, .5, .8), 2);
	yaz(p + V2(-80, -92), "PELENQ", 13, R(.5, .95, .6));
	const double yw = -oyun->oyuncu->get_rotation().y;
	yaz(p + azimut(-yw) * 70 + V2(-8, 5), "Şm"_s, 11, R(.7, .9, .7));
	for (const Esas::Olcu &x : oyun->olculer) {
		const Color c = x.manee ? R(1, .5, .3) : R(1, .9, .4);
		const Vector2 v = azimut(x.a - yw);
		draw_line(p + v * 14, p + v * 76, c, 2);
		yaz(p + v * 58 + V2(-14, 0), vformat("%03d°"_s, roundi(fposmod(rad_to_deg(x.a), 360))), 11, c);
	}
}

void Hud::dron(const Vector2 &m) {
	const double W = get_size().x, H = get_size().y;
	Dron *d = oyun->dron;
	const double k = 1.0 - clampf(d->keyf * 1.35, 0, 1);
	const Color g = R(.7, 1, .8);
	if (k > .02) {
		const double x = -randf() * 256, y = -randf() * 256;
		draw_texture_rect(kuy_t, Rect2(V2(x, y), get_size() + V2(300, 300)), true, R(1, 1, 1, k * .95));
	}
	for (const Vector2 &v : { Vector2(-1, 0), Vector2(1, 0), Vector2(0, -1), Vector2(0, 1) }) draw_line(m + v * 24, m + v * 6, g, 1.5);
	const int bat = int(d->batareya);
	const Vector3 p = d->get_global_position();
	yaz(V2(24, 40), vformat("DRON   siqnal %d%%   batareya %d:%02d", d->keyf * 100, bat / 60, bat % 60), 17, d->keyf > .4 ? g : R(1, .5, .4));
	yaz(V2(24, 64), vformat("hündürlük %d m   operatora %d m"_s, p.y - oyun->xerite->y(p.x, p.z), p.distance_to(oyun->oyuncu->get_global_position())), 14, g);
	if (d->nisan_p != V_SONSUZ) yaz(m + V2(30, 34), Xerite::koordinat(d->nisan_p), 15, g);
	for (Esger *x : oyun->dusmenler()) {
		const Esas::Kesf *q = oyun->kesf.getptr(x->id());
		if (!q || oyun->vaxt - q->t >= .8 || d->kam->is_position_behind(x->merkez())) continue;
		draw_rect(Rect2(d->kam->unproject_position(x->merkez()) - V2(11, 15), V2(22, 30)), R(1, .35, .25), false, 1.5);
	}
	yaz(V2(0, H - 24), "WASD uçuş   Space/Ctrl hündürlük   Təkər zum   T topçu   V geri   G dronu qaytar"_s, 14, g, ORTA, W);
}

/// Dəstə siyahısı: ad, rol, vəziyyət, məsafə
void Hud::deste(Oyuncu *o) {
	double y = 62.0;
	for (Esger *e : oyun->esgerler) {
		if (e->teref != 0) continue;
		const Beden &b = e->beden;
		Color c = R(.55, .9, .6);
		String h = e->hal == Esger::IZLE ? "arxanızca"_s : (e->hal == Esger::DUR ? "mövqedə"_s : (e->hal == Esger::GET ? "irəliləyir"_s : String()));
		if (b.olu) {
			c = R(.5, .5, .5);
			h = "həlak olub"_s;
		} else if (e->hal == Esger::YERDE) {
			c = R(1, .4, .3);
			h = "yaralı, yerdədir"_s;
		} else if (!b.yaralar.empty()) {
			c = R(1, .75, .35);
		}
		if (e->doyuscu() && e->doldur_t > 0) h = "daraq dəyişir"_s;
		else if (e->doyuscu() && e->gorur) h = "düşməni görür"_s;
		duz(Rect2(20, y - 15, 268, 40), R(0, 0, 0, .38));
		duz(Rect2(20, y - 15, 4, 40), c);
		yaz(V2(32, y), e->ad, 14);
		yaz(V2(92, y), vformat("%s, %s", e->vezife >= 0 ? Esas::ROL(e->vezife).ad : String(), e->silah), 12, R(.78, .8, .76));
		yaz(V2(32, y + 17), h, 12, c);
		if (!b.olu) {
			yaz(V2(210, y + 17), vformat("%d m", e->get_global_position().distance_to(o->get_global_position())), 12, R(.75, .78, .75), SAGDAN, 70);
			duz(Rect2(170, y + 12, 52 * clampf((b.qan - 2.5) / 2.5, 0, 1), 3), c);
		}
		y += 44;
	}
}

void Hud::mesaj_ciz() {
	double y = get_size().y - 190.0 - double(mesajlar.size()) * 22;
	for (const Mesaj &x : mesajlar) {
		y += 22;
		yaz(V2(20, y), x.kim + String(": ") + x.metn, 15, R(.85, .95, .85, clampf(x.t, 0, 1)));
	}
}

void Hud::komek_ciz() {
	static const char *const S[] = {
		"WASD hərəkət, Shift qaçış, C çöməl, Z uzan, Q/E əyil",
		"Sağ düymə: nişan (saxla, və ya bir dəfə bas və qalsın)",
		"Nişanda: təkər sıfırlama, Shift nəfəsi saxla",
		"R daraq, X güllə növü (adi / zirehdeşən), B avto / tək",
		"1 tüfəng, 2 tapança, F yerdən silah və daraq götür",
		"G qumbara, 3 tüstü qumbarası, 4 partlayıcı yük, H yaranı sar",
		"M xəritə, L lazer məsafəölçən, T topçu, V dron, N pelenq",
		"Əmrlər: 5 arxamca, 6 dur, 7 ora get, 8 basdır, 9 atəş icazəsi",
		"K gecə görmə cihazı, J istilik kamerası, U infraqırmızı lazer və işıq",
		"F1 bu siyahını gizlət, F11 tam ekran, Esc fasilə",
	};
	const int n = int(std::size(S));
	const double W = get_size().x;
	duz(Rect2(W - 470, 60, 455, n * 21 + 16), R(0, 0, 0, .42));
	for (int i = 0; i < n; i++) yaz(V2(W - 458, 82 + i * 21), String::utf8(S[i]), 14);
}
