#include "deste_ekran.h"

#include "esas.h"
#include "govde.h"
#include "ses.h"
#include "xerite.h"

#include <godot_cpp/classes/h_box_container.hpp>
#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/classes/random_number_generator.hpp>
#include <godot_cpp/classes/v_box_container.hpp>
#include <godot_cpp/classes/viewport.hpp>

namespace {
Ref<StyleBoxFlat> qab(const Color &c, double bosluq = 8, const Color &xett = Color(0, 0, 0, 0)) {
	Ref<StyleBoxFlat> s = yeni<StyleBoxFlat>();
	s->set_bg_color(c);
	s->set_corner_radius_all(3);
	s->set_content_margin_all(bosluq);
	s->set_border_width_all(xett.a > 0 ? 1 : 0);
	s->set_border_color(xett);
	if (xett.a > 0) s->set_border_width(SIDE_TOP, 3);
	return s;
}
Label *yazi(Node *v, int olcu) {
	Label *l = dugum_yarat<Label>(v);
	l->add_theme_font_size_override(SN("font_size"), olcu);
	l->set_clip_text(true);
	return l;
}
/// Güllənin məsafədəki enerjisi oyunun ballistika modelindən alınır
const std::vector<Balistika::Setir> &enerji_cedveli(const String &patron) {
	HashMap<String, std::vector<Balistika::Setir>> &k = kes<HashMap<String, std::vector<Balistika::Setir>>, struct EnerjiKes>();
	if (!k.has(patron)) {
		Balistika::KulekSaxla saxla{ Vector3() };
		k[patron] = Balistika::cedvel(patron, { 0, 100, 300, 600 });
	}
	return k[patron];
}
} // namespace

Govde *DesteEkran::Dost::govde() const { return obyekt<Govde>(g); }

DesteEkran *DesteEkran::yarat(Esas *oyun, Camera3D *kam) {
	DesteEkran *d = memnew(DesteEkran);
	d->oyun = oyun;
	d->kam = kam;
	d->set_mouse_filter(MOUSE_FILTER_STOP);
	return d;
}

void DesteEkran::_ready() {
	yer_tap();
	alt = memnew(PanelContainer);
	alt->add_theme_stylebox_override(SN("panel"), qab(R(.04, .05, .05, .78), 14));
	add_child(alt);
	melumat = memnew(RichTextLabel);
	melumat->set_use_bbcode(true);
	melumat->set_fit_content(true);
	melumat->set_scroll_active(false);
	melumat->add_theme_font_size_override(SN("normal_font_size"), 14);
	melumat->add_theme_font_size_override(SN("bold_font_size"), 16);
	alt->add_child(melumat);
	for (int i = 0; i < YER_SAY; i++) kart_qur(i);
	connect(SN("resized"), lam(this, [this]() { duz(); }));
	connect(SN("visibility_changed"), lam(this, [this]() {
		duz();
		yenile();
	}));
	yenile();
}

void DesteEkran::kart_qur(int i) {
	Dost &d = dostlar[i];
	d.kart = memnew(PanelContainer);
	d.kart->set_mouse_filter(MOUSE_FILTER_PASS);
	add_child(d.kart);
	VBoxContainer *v = dugum_yarat<VBoxContainer>(d.kart);
	v->add_theme_constant_override(SN("separation"), 1);
	d.ad = yazi(v, 16);
	HBoxContainer *s = dugum_yarat<HBoxContainer>(v);
	auto duyme = [this, i, s](const String &w, int yon) {
		Button *b = memnew(Button);
		b->set_text(w);
		b->set_custom_minimum_size(V2(26, 26));
		b->add_theme_font_size_override(SN("font_size"), 17);
		b->connect(SN("pressed"), lam(this, [this, i, yon]() { dovr(i, yon); }));
		s->add_child(b);
		return b;
	};
	d.evvelki = duyme("‹"_s, -1);
	d.rol = yazi(s, 14);
	d.rol->set_h_size_flags(SIZE_EXPAND_FILL);
	d.rol->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
	d.sonraki = duyme("›"_s, 1);
	d.alt = yazi(v, 11);
	d.alt->add_theme_color_override(SN("font_color"), R(.70, .74, .70));
	d.kart->connect(SN("gui_input"), lam_a(this, [this, i](const Variant **a, int) {
		Ref<InputEventMouseButton> e = *a[0];
		if (e.is_valid() && e->is_pressed()) klik(i);
	}));
}

/// Düz və açıq yer: üz günəşə tərəf, kamera ilə dəstə arasında ağac yoxdur
void DesteEkran::yer_tap() {
	Xerite *x = oyun->xerite;
	const Vector3 f = yatay(Xerite::GUNES).normalized().rotated(V_UST, .55), yan = f.cross(V_UST);
	on = f;
	Ref<RandomNumberGenerator> r = yeni<RandomNumberGenerator>();
	r->set_seed(7);
	const Vector3 yoxla[] = { yan * 2.2, -yan * 2.2, f * 3, f * 6, yan * 1.1, -yan * 1.1, f * 1.5, f * 8, f * 9.5, f * 4.5 };
	double en = SONSUZ;
	for (int i = 0; i < 500; i++) {
		const double px = r->randf_range(-330, 330), pz = r->randf_range(-330, 200);
		if (V2(px, pz).distance_to(Xerite::BAZA) < 120) continue;
		const Vector3 a = x->yerde(px, pz);
		if (a.y < 6) continue;
		auto h = [x, &a](const Vector3 &q) { return x->y(a.x + q.x, a.z + q.z); };
		double s = 0;
		for (const Vector3 &q : yoxla) s = maxf(s, absf(h(q) - a.y));
		if (s > .45) continue;
		s += absf(h(yan * 1.8) - h(-yan * 1.8)) * 3.0;
		double uz = 0; // arxada hündür mənzərə olsun
		for (double d : { 60.0, 130.0, 220.0 }) uz = maxf(uz, (h(-f * d) - a.y) / d);
		s -= clampf(uz, 0, .16) * 2.5;
		if (s > en) continue;
		bool temiz = true;
		const Vector3 c = a + f * 7.5 + V(0, 1.4, 0);
		for (int k = -5; k <= 5 && temiz; k++)
			temiz = x->gorus(c, a + yan * k * .75 + V(0, 1.0, 0)) && x->gorus(a + yan * k * .8 + f * 1.5 + V(0, 1, 0), a + yan * k * .8 - f * 9 + V(0, 1.8, 0));
		if (temiz) {
			en = s;
			yer = a;
		}
	}
	if (yer == V_SONSUZ) yer = x->yerde(0, 60);
}

int DesteEkran::say() const { return oyun->secim.deste + 1; }
String DesteEkran::silah_ad(int i) const {
	return i == 0 ? SilahModel::esas()[size_t(oyun->secim.silah)] : Esas::ROL(oyun->rollar[size_t(i) - 1]).silah;
}
void DesteEkran::klik(int i) {
	if (i >= say()) {
		oyun->secim.deste = i;
		if (deyisdi) deyisdi();
	}
	secili = i;
	Ses::ui("klik", -16);
	yenile();
}
void DesteEkran::dovr(int i, int d) {
	if (i == 0) oyun->secim.silah = int(posmod(oyun->secim.silah + d, int64_t(SilahModel::esas().size())));
	else oyun->rollar[size_t(i) - 1] = int(posmod(oyun->rollar[size_t(i) - 1] + d, Esas::ROL_SAY));
	secili = i;
	Ses::ui("daraq_otur", -14);
	if (deyisdi) deyisdi();
	yenile();
}

void DesteEkran::yenile() {
	if (!is_visible_in_tree()) return;
	const int n = say();
	if (secili >= n) secili = 0;
	for (int i = 0; i < YER_SAY; i++) {
		Dost &d = dostlar[i];
		const bool var = i < n;
		const String w = var ? silah_ad(i) : String();
		Govde *g = d.govde();
		if (var && !g) {
			g = Govde::yarat(oyun, nullptr, oyun, true, true, w, i);
			oyun->add_child(g);
			d.g = kimlik(g);
		} else if (g && d.silah != w) {
			g->silah_ver(w);
		}
		d.silah = w;
		if (g) g->set_visible(var);
		d.evvelki->set_visible(var);
		d.sonraki->set_visible(var);
		d.kart->add_theme_stylebox_override(SN("panel"), qab(R(.05, .06, .055, var ? .82 : .45), 8, i == secili && var ? R(.88, .72, .36) : R(.4, .45, .4, .5)));
		if (var) {
			const Silah &S = SilahModel::S(w);
			d.ad->set_text(i == 0 ? String("Siz (komandir)") : Esas::DESTE(i - 1));
			d.rol->set_text(i == 0 ? w : Esas::ROL(oyun->rollar[size_t(i) - 1]).ad);
			d.alt->set_text((i == 0 ? String() : w + String(", ")) + vformat("%d + %d×%d güllə"_s, S.daraq, S.daraq_say, S.daraq));
		} else {
			d.ad->set_text("+ Döyüşçü"_s);
			d.rol->set_text("əlavə et"_s);
			d.alt->set_text(" ");
		}
	}
	melumat_yaz();
	duz();
}

void DesteEkran::melumat_yaz() {
	const String w = silah_ad(secili);
	const Silah &S = SilahModel::S(w);
	const Patron &P = Balistika::patron(S.patron);
	const std::vector<Balistika::Setir> &c = enerji_cedveli(S.patron);
	auto e = [&P](const Balistika::Setir &x) { return roundi(.5 * P.kutle * x.v * x.v); };
	String t;
	if (secili > 0) {
		const Esas::Rol &r = Esas::ROL(oyun->rollar[size_t(secili) - 1]);
		t = vformat("[b]%s: %s[/b]  %s\n", Esas::DESTE(secili - 1), r.ad, r.tesvir);
	}
	t += vformat("[b]%s[/b]  %s\n[color=#a9b3a8]%s   %.1f kq   səpələnmə 300 m-də %d sm\n"_s, w, S.tesvir, P.ad, S.kutle, roundi(S.moa * 2.91 * 3));
	t += vformat("Güllə enerjisi: lülədə %d C, 300 m-də %d C, 600 m-də %d C   uçuş 600 m: %.2f s, düşmə %.1f m[/color]"_s, e(c[0]), e(c[2]), e(c[3]), c[3].t, -c[3].dusme);
	melumat->set_text(t);
}

void DesteEkran::duz() {
	const Vector2 e = get_size();
	if (e.x < 50 || yer == V_SONSUZ || !is_visible_in_tree()) return;
	const Vector2 W = get_viewport_rect().size, gp = get_global_position();
	const double ara = .80;
	// beş nəfər sol hissəyə sığsın: kameranın məsafəsi enə görə hesablanır
	kam->set_fov(26);
	const double tn = std::tan(deg_to_rad(13.0)), en = ara * YER_SAY + .25;
	const double d = maxf(en / e.x * W.y / (2 * tn), 2.75 / (2 * tn)), wpp = 2 * tn * d / W.y;
	const Vector3 yan = on.cross(V_UST), bx = yer + V(0, .72, 0); // aşağıda kartlar üçün yer qalır
	kam->set_global_position(bx + on * d + V(0, .62, 0));
	kam->set_near(2.6);
	kam->look_at(bx);
	kam->set_h_offset((W.x * .5 - (gp.x + e.x * .5)) * wpp);
	kam->set_v_offset(0);
	const double ky = minf(kam->unproject_position(yer - V(0, .12, 0)).y - gp.y + 8, e.y - 215);
	for (int i = 0; i < YER_SAY; i++) {
		static const int SIRA[YER_SAY] = { 0, -1, 1, -2, 2 };
		static const double DONME[YER_SAY] = { .12, -.25, .30, -.45, .42 };
		Dost &q = dostlar[i];
		q.x = SIRA[i] * ara;
		Vector3 p = yer + yan * -q.x + on * (i == 0 ? .30 : -.12 * std::abs(SIRA[i]));
		p.y = real_t(oyun->xerite->y(p.x, p.z));
		if (Govde *g = q.govde()) {
			g->set_global_position(p);
			fir_y(g, std::atan2(-on.x, -on.z) + DONME[i]);
		}
		q.kart->set_size(V2(minf(ara / wpp - 8, 196), 0));
		q.kart->set_position(V2(e.x * .5 + q.x / wpp - q.kart->get_size().x * .5, ky));
	}
	melumat->set_custom_minimum_size(V2(e.x - 46, melumat->get_custom_minimum_size().y));
	alt->set_size(V2(e.x - 16, 0));
	sonda(this, [this]() { alt_duz(); });
}

void DesteEkran::alt_duz() {
	alt->set_size(V2(alt->get_size().x, 0));
	alt->set_position(V2(8, get_size().y - alt->get_size().y - 4));
}

void DesteEkran::_process(double dt) {
	if (!is_visible_in_tree()) return;
	if (alt->get_position().y + alt->get_size().y > get_size().y || alt->get_size().y > 170) alt_duz();
	for (const Dost &d : dostlar) {
		Govde *g = d.govde();
		if (g && g->is_visible()) g->poza(0, 0, false, dt);
	}
}

void DesteEkran::_exit_tree() {
	for (const Dost &d : dostlar)
		if (Govde *g = d.govde()) g->queue_free();
}
