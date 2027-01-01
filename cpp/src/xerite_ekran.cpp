#include "xerite_ekran.h"

#include "dron.h"
#include "esas.h"
#include "oyuncu.h"
#include "xerite.h"

#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/classes/input_event_mouse_motion.hpp>

#include <initializer_list>

namespace {
PackedVector2Array coxbucaq(std::initializer_list<Vector2> n) {
	PackedVector2Array a;
	for (const Vector2 &p : n) a.push_back(p);
	return a;
}
} // namespace

XeriteEkran *XeriteEkran::yarat(Esas *oyun) {
	XeriteEkran *x = memnew(XeriteEkran);
	x->oyun = oyun;
	x->set_clip_contents(true);
	x->set_mouse_filter(MOUSE_FILTER_STOP);
	return x;
}
void XeriteEkran::sigdir() {
	olcek = minf(get_size().x, get_size().y) / 1024.0;
	merkez = Vector2();
}

void XeriteEkran::_gui_input(const Ref<InputEvent> &e) {
	if (Ref<InputEventMouseMotion> m = e; m.is_valid()) {
		sican = m->get_position();
		if (sur) {
			merkez -= m->get_relative() / olcek;
			yol += m->get_relative().length();
		}
	} else if (Ref<InputEventMouseButton> b = e; b.is_valid()) {
		const Vector2 p = b->get_position();
		const MouseButton d = b->get_button_index();
		if (d == MOUSE_BUTTON_LEFT) {
			sur = b->is_pressed();
			if (sur) yol = 0;
			else if (yol < 6 && secildi) secildi(d2e(p));
		} else if (b->is_pressed() && (d == MOUSE_BUTTON_WHEEL_UP || d == MOUSE_BUTTON_WHEEL_DOWN)) {
			const Vector2 a = d2e(p);
			olcek = clampf(olcek * (d == MOUSE_BUTTON_WHEEL_UP ? 1.2 : .833), minf(get_size().x, get_size().y) / 1100.0, 8);
			merkez += a - d2e(p);
		}
	}
	merkez = merkez.clamp(Vector2(-512, -512), Vector2(512, 512));
}

void XeriteEkran::_process(double) {
	if (is_visible_in_tree()) queue_redraw();
}

void XeriteEkran::yaz(const Vector2 &p, const String &s, const Color &c, int olcu) {
	const Ref<Font> f = get_theme_default_font();
	draw_string_outline(f, p, s, HORIZONTAL_ALIGNMENT_LEFT, -1, olcu, 4, R(0, 0, 0, .8));
	draw_string(f, p, s, HORIZONTAL_ALIGNMENT_LEFT, -1, olcu, c);
}

void XeriteEkran::_draw() {
	draw_rect(Rect2(Vector2(), get_size()), R(.05, .07, .08));
	tor();
	for (const Esas::Pelenq &x : oyun->pelenq) {
		const Vector2 q = e2d(x.p);
		draw_line(q, q + V2(std::sin(x.a), -std::cos(x.a)) * 900 * olcek, R(1, .85, .2, clampf(1.0 - (oyun->vaxt - x.t) / 240.0, .15, .8)), 1.5);
		draw_circle(q, 3, R(1, .85, .2));
	}
	kesfiyyat();
	if (plan) plan_ciz();
	else quvveler();
	if (oyun->isare != V_SONSUZ) {
		const Vector2 q = e2d(xz(oyun->isare));
		const Color c = R(1, .5, .1);
		draw_arc(q, 11, 0, TAU, 24, c, 2);
		for (const Vector2 &v : { Vector2(1, 0), Vector2(0, 1), Vector2(-1, 0), Vector2(0, -1) }) draw_line(q + v * 6, q + v * 18, c, 2);
		yaz(q + V2(16, -10), Xerite::koordinat(oyun->isare), R(1, .7, .3), 14);
	}
	const Vector2 m = d2e(sican);
	if (absf(m.x) < 512 && absf(m.y) < 512)
		yaz(V2(44, get_size().y - 14), vformat("38T KL %s   hündürlük %d m"_s, Xerite::koordinat(V(m.x, 0, m.y)), oyun->xerite->y(m.x, m.y)), Color(1, 1, 1), 15);
}

/// Peyk şəkli və 100 m-lik koordinat toru
void XeriteEkran::tor() {
	const Vector2 a = e2d(V2(-512, -512)), b = e2d(V2(512, 512));
	if (oyun->xerite->peyk.is_valid()) draw_texture_rect(oyun->xerite->peyk, Rect2(a, b - a), false, R(.92, .95, .92));
	const Color c = R(0, 0, 0, .38), y = R(1, 1, 1, .75);
	for (int i = -5; i <= 5; i++) {
		const double k = i * 100;
		draw_line(e2d(V2(k, -512)), e2d(V2(k, 512)), c);
		draw_line(e2d(V2(-512, k)), e2d(V2(512, k)), c);
		yaz(V2(e2d(V2(k, 0)).x + 3, 14), vformat("%03d", 420 + i), y, 11);
		yaz(V2(3, e2d(V2(0, k)).y - 3), vformat("%03d", 680 - i), y, 11);
	}
}

void XeriteEkran::kesfiyyat() {
	for (const KeyValue<uint64_t, Esas::Kesf> &x : oyun->kesf) {
		const Esas::Kesf &k = x.value;
		const Vector2 q = e2d(xz(k.p));
		const Color c = R(1, .25, .18, plan ? 1.0 : clampf(1.0 - (oyun->vaxt - k.t) / 180.0, .25, 1.0));
		if (k.r > 3) {
			draw_arc(q, k.r * olcek, 0, TAU, 40, c, 1.5);
			draw_circle(q, k.r * olcek, R(1, .2, .15, .10));
		}
		draw_colored_polygon(coxbucaq({ q + V2(0, -7), q + V2(7, 0), q + V2(0, 7), q + V2(-7, 0) }), c);
		if (!k.ad.is_empty() && olcek > 1.1) yaz(q + V2(10, 4), k.ad, c, 11);
	}
}

/// Sızma nöqtələri və seçilmiş yol (qırmızı hissə düşmənə görünür)
void XeriteEkran::plan_ciz() {
	for (int i = 0; i < Esas::GIRIS_SAY; i++) {
		const Esas::Giris &g = Esas::GIRIS(i);
		const Vector2 q = e2d(g.p);
		const bool s = i == oyun->secim.giris;
		const Color c = s ? R(.35, .75, 1) : R(.75, .85, .95, .75);
		if (s) {
			const std::vector<Vector2> y = oyun->plan_yolu(i);
			for (size_t j = 0; j + 1 < y.size(); j++)
				draw_dashed_line(e2d(y[j]), e2d(y[j + 1]), oyun->yol_aciq.size() > j && oyun->yol_aciq[j] ? R(1, .4, .25) : R(.4, .85, 1), 3, 9);
		}
		draw_circle(q, s ? 10 : 7, c);
		yaz(q + V2(14, 5), vformat("%d. %s", i + 1, g.ad), c, 14);
	}
}

void XeriteEkran::quvveler() {
	for (Canli *d : oyun->bizimkiler()) {
		const double yaw = d->dugum->get_rotation().y;
		const Vector2 q = e2d(xz(d->yer())), f = V2(-std::sin(yaw), -std::cos(yaw)), o = f.orthogonal();
		draw_colored_polygon(coxbucaq({ q + f * 11, q + o * 6 - f * 6, q - o * 6 - f * 6 }), d == static_cast<Canli *>(oyun->oyuncu) ? R(.35, .8, 1) : R(.4, .9, .5));
	}
	if (oyun->dron) {
		const Vector2 q = e2d(xz(oyun->dron->get_global_position()));
		draw_arc(q, 7, 0, TAU, 12, R(.5, 1, 1), 2);
		yaz(q + V2(10, 4), "dron", R(.5, 1, 1), 12);
	}
}
