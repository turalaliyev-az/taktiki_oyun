// Görünüş sınaqları: ekran şəkilləri, görünüş vərəqləri və video səhnələri
#include "sinaq.h"

#include "deste_ekran.h"
#include "dron.h"
#include "ekran_fx.h"
#include "esas.h"
#include "esger.h"
#include "gece.h"
#include "gulle_sistemi.h"
#include "hava.h"
#include "hud.h"
#include "manee.h"
#include "oyuncu.h"
#include "plan.h"
#include "qumbara.h"
#include "topcu.h"
#include "tustu.h"
#include "xerite.h"

#include <godot_cpp/classes/display_server.hpp>
#include <godot_cpp/classes/input.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/classes/time.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/classes/viewport_texture.hpp>

namespace {
void yaz(const String &s) { UtilityFunctions::print(s); }
int64_t ms() { return int64_t(Time::get_singleton()->get_ticks_msec()); }
int64_t us() { return int64_t(Time::get_singleton()->get_ticks_usec()); }
void sican_azad() { Input::get_singleton()->set_mouse_mode(Input::MOUSE_MODE_VISIBLE); }
void vsync_yox() { DisplayServer::get_singleton()->window_set_vsync_mode(DisplayServer::VSYNC_DISABLED); }
String hal_faza(const Esger *e) { return String(Esger::hal_adi(e->hal)) + String(":") + Esger::faza_adi(e->fe); }
} // namespace

// ---------- şəkil çəkmə ----------
Gorev Sinaq::cek(String qovluq, String ad) {
	for (int i = 0; i < 4; i++) co_await cizgi_kadri(this);
	co_await cizilenden_sonra(this);
	get_viewport()->get_texture()->get_image()->save_png(qovluq + String("/") + ad + String(".png"));
}
Gorev Sinaq::al(double olcek) {
	for (int i = 0; i < 2; i++) co_await cizgi_kadri(this);
	co_await cizilenden_sonra(this);
	Ref<Image> im = get_viewport()->get_texture()->get_image();
	im->resize(int(im->get_width() * olcek), int(im->get_height() * olcek), Image::INTERPOLATE_LANCZOS);
	kadr.push_back(im);
}
void Sinaq::vereq(const String &yol, int sutun) {
	const int w = kadr[0]->get_width(), h = kadr[0]->get_height(), n = int(kadr.size());
	Ref<Image> o = Image::create(w * sutun, h * ((n + sutun - 1) / sutun), false, kadr[0]->get_format());
	for (int i = 0; i < n; i++) o->blit_rect(kadr[size_t(i)], Rect2i(0, 0, w, h), Vector2i((i % sutun) * w, (i / sutun) * h));
	o->save_png(yol);
	kadr.clear();
}

/// Plan otağının dəstə bölməsi və əməliyyatda dəstə siyahısı
Gorev Sinaq::deste_sekli(String q) {
	co_await gozle(.4);
	co_await cek(q, "d1");
	oyun->secim.deste = 3;
	oyun->plan->goster(true);
	oyun->plan->yenile();
	co_await gozle(.8);
	co_await cek(q, "d2");
	oyun->plan->deste->klik(4);
	oyun->plan->deste->dovr(2, 1);
	oyun->plan->deste->dovr(4, 1);
	co_await gozle(.6);
	co_await cek(q, "d3");
	oyun->secim.giris = 1;
	oyun->basla();
	sican_azad();
	co_await gozle(1.2);
	Oyuncu *o = oyun->oyuncu;
	o->meyl = -.08;
	fir_y(o, o->get_rotation().y + PI);
	co_await gozle(.4);
	co_await cek(q, "d4");
	oyun->hud->komek = false;
	oyun->fx->cihaz_qoy(0, true); // gecə əməliyyatında cihaz özü taxılır, şəkillər isə gözlədir
	dusmenler_dursun();
	o->set_global_position(V(-4, 16.1, 14));
	fir_y(o, -.2);
	o->meyl = 0;
	o->nisan = true;
	co_await gozle(1);
	co_await cek(q, "d5");
	o->nisan = false;
	o->deyis(1);
	co_await gozle(1.2);
	co_await cek(q, "d6");
	o->nisan = true;
	co_await gozle(.8);
	co_await cek(q, "d7");
	get_tree()->quit();
}

Gorev Sinaq::foto(String q) {
	const int64_t yuk = ms();
	vsync_yox();
	co_await gozle(1.5);
	co_await cek(q, "1_plan");
	oyun->secim.giris = 1;
	oyun->basla();
	sican_azad();
	co_await gozle(2);
	Oyuncu *o = oyun->oyuncu;
	o->meyl = -.10;
	co_await gozle(.5);
	co_await cek(q, "2_tepe");
	dusmenler_dursun();
	o->set_global_position(V(-4, 16.1, 22));
	fir_y(o, 0);
	o->meyl = 0;
	co_await gozle(1);
	o->nisan = true;
	co_await gozle(1);
	co_await cek(q, "3_nisan");
	o->nisan = false;
	Esger *e = oyun->esgerler[2];
	e->set_global_position(V(-3, 16.05, 14));
	fir_y(e, 2.8);
	e->baxis = 2.8;
	e->hal = Esger::DOYUS;
	for (int i = 0; i < 30; i++) e->govde->poza(0, 0, true, .05);
	o->set_global_position(V(-4, 16.1, 17.5));
	o->meyl = -.08;
	co_await gozle(.7);
	co_await cek(q, "4_esger");
	oyun->gulleler->at(o->goz() + V(0, -.05, -.5), (e->merkez() + V(0, .15, 0) - o->goz()).normalized() * 900, "7.62x51", o);
	e->beden.oldur("sınaq"_s);
	e->set_physics_process(true);
	co_await gozle(1.8);
	o->meyl = -.3;
	co_await gozle(.3);
	co_await cek(q, "5_reqdoll");
	o->meyl = 0;
	o->set_global_position(V(8, 16.1, -30));
	fir_y(o, -.35);
	co_await gozle(.5);
	co_await cek(q, "6_baza");
	oyun->topcu->partlat(V(23, 16.3, -66), 7, 36);
	co_await gozle(.35);
	co_await cek(q, "7_partlayis");
	co_await gozle(5);
	co_await cek(q, "8_dagilma");
	oyun->dron_rejimi(true);
	oyun->dron->set_global_position(V(-20, 60, 30));
	fir_y(oyun->dron, 0);
	oyun->dron->meyl = -.8;
	oyun->kecid->isleyir = false;
	co_await gozle(.6);
	oyun->dron->set_global_position(V(-10, 62, 20));
	co_await gozle(.3);
	co_await cek(q, "9_dron");
	oyun->dron_rejimi(false);
	oyun->xerite_ac(true);
	co_await gozle(.3);
	co_await cek(q, "10_xerite");
	oyun->xerite_ac(false);
	oyun->pelenq_rejim = true;
	oyun->kecid->isleyir = true;
	ver(o, "AWM");
	o->durus = 2;
	const Vector3 hq = oyun->esgerler[0]->merkez();
	oyun->dron_itdi();
	for (int i = 0; i < 400; i++) {
		const double a = randf() * TAU, r = randf_range(180, 300);
		const Vector3 w = oyun->xerite->yerde(hq.x + std::cos(a) * r, hq.z + std::sin(a) * r, .1);
		if (w.y <= 5 || !oyun->xerite->gorunur(w + V(0, .35, 0), hq)) continue;
		o->set_global_position(w);
		break;
	}
	oyun->hud->komek = false;
	o->lazer = true;
	co_await gozle(1.5);
	const Vector3 v = hq - o->goz();
	fir_y(o, std::atan2(-v.x, -v.z));
	o->meyl = std::atan2(v.y, xz(v).length());
	o->nisan = true;
	co_await gozle(1.6);
	yaz(vformat("nişan %s meyl %s"_s, o->kam->unproject_position(hq), o->meyl));
	co_await cek(q, "11_snayper");
	o->nisan = false;
	int n = 0;
	const int64_t t = ms();
	while (ms() - t < 2000) {
		co_await cizgi_kadri(this);
		n++;
	}
	yaz(vformat("FPS (vsync daxil): %s  başlanğıc yükləmə bitdi: %d ms"_s, n / 2.0, yuk));
	oyun->bitir(true);
	co_await gozle(.3);
	co_await cek(q, "12_hesabat");
	get_tree()->quit();
}

// ---------- video (--write-movie ilə) ----------
/// Hərəkətli yoxlama: atəş, yaxın döyüş, dəstənin hücumu və ya bir düşmənin davranışı
Gorev Sinaq::kino(String ne, int sira) {
	oyun->secim = { { 0, 2 }, 0, 0, 0, hava };
	co_await gozle(.3);
	oyun->basla();
	sican_azad();
	oyun->hud->komek = false;
	oyun->oyuncu->set_global_position(V(-4, 16.1, 14));
	fir_y(oyun->oyuncu, 0);
	if (ne == String("ates")) co_await kino_ates();
	else if (ne == String("doyus")) co_await kino_doyus();
	else if (ne == String("deste")) co_await kino_deste();
	else co_await kino_dusmen(sira);
	get_tree()->quit();
}

Gorev Sinaq::kino_ates() {
	Oyuncu *o = oyun->oyuncu;
	auto kadr_yaz = []() { yaz("KADR " + itos(Engine::get_singleton()->get_frames_drawn())); };
	dusmenler_dursun();
	o->set_global_position(V(20, 16.1, 8.5));
	fir_y(o, 0);
	co_await gozle(.5);
	kadr_yaz();
	o->tetik = true;
	co_await gozle(.45);
	o->tetik = false;
	co_await gozle(.5);
	o->nisan = true;
	co_await gozle(.6);
	kadr_yaz();
	o->tetik = true;
	co_await gozle(.55);
	o->tetik = false;
	co_await gozle(.6);
	o->nisan = false;
	ver(o, "AKM");
	o->set_global_position(V(-26, 16.1, 12));
	fir_y(o, .3);
	o->meyl = -.32;
	co_await gozle(.5);
	kadr_yaz();
	o->tetik = true;
	co_await gozle(.5);
	o->tetik = false;
	co_await gozle(.4);
}

/// Oyunçunun gözü ilə yaxın döyüş: bot ən yaxın görünən düşmənə nişan alır
Gorev Sinaq::kino_doyus() {
	Oyuncu *o = oyun->oyuncu;
	Xerite *x = oyun->xerite;
	oyun->ates_icaze = true;
	o->set_global_position(V(-3, 16.1, 9));
	fir_y(o, -.1);
	ver(o, "M4A1");
	for (int i = 0; i < 3; i++) {
		Esger *e = esger_qoy(0, vformat("D%d", i), "M4A1", V(-6 + i * 4, 16.1, 13), i + 1);
		e->sira = i;
		e->hal = Esger::IZLE;
		oyun->esgerler.push_back(e);
	}
	Esger *h = nullptr;
	double tn = 0;
	for (int i = 0; i < 13 * 60; i++) {
		o->beden = Beden();
		if (o->slotlar[0].daraq.n < 2) {
			dolu(o);
			o->slotlar[0].daraq.n = 28;
		}
		if (!h || !h->doyuscu() || !x->gorunur(o->goz(), h->merkez())) {
			h = nullptr;
			double ym = 90.0;
			for (Esger *e : oyun->dusmenler()) {
				const double m = e->get_global_position().distance_to(o->get_global_position());
				if (!e->doyuscu() || m >= ym || !x->gorunur(o->goz(), e->merkez())) continue;
				ym = m;
				h = e;
			}
		}
		if (h) {
			tn += 1.0 / 60;
			const Vector3 v = h->merkez() - o->goz();
			fir_y(o, o->get_rotation().y + clampf(angle_difference(o->get_rotation().y, std::atan2(-v.x, -v.z)), -.05, .05));
			o->meyl = lerpf(o->meyl, std::atan2(v.y, xz(v).length()), .12);
			o->nisan = true;
			const bool ust = o->istiqamet().angle_to(v) * v.length() < .28;
			o->tetik = o->nisan_k > .95 && (ust || o->tetik) && std::fmod(tn, .9) < .30;
		} else {
			tn = 0;
			o->tetik = false;
			o->nisan = false;
			fir_y(o, o->get_rotation().y + std::sin(i * .02) * .004);
			o->meyl = lerpf(o->meyl, 0, .05);
		}
		if (i % 60 == 0) {
			const double m = h ? h->get_global_position().distance_to(o->get_global_position()) : 0.0;
			yaz(vformat("%d s hədəf=%s %d m dəyən=%d atış=%d"_s, i / 60, h ? h->ad : String("-"), m, oyun->gulleler->stat.deyen, oyun->gulleler->stat.atis));
		}
		co_await fizika_kadri(this);
	}
}

/// Dəstənin hücumu arxadan
Gorev Sinaq::kino_deste() {
	Oyuncu *o = oyun->oyuncu;
	oyun->ates_icaze = true;
	oyun->hud->set_visible(false);
	o->idare = false;
	Camera3D *k = kamera(50);
	o->set_global_position(V(6, 16.1, 90));
	std::vector<Esger *> kim;
	for (int i = 0; i < 4; i++) {
		Esger *e = esger_qoy(0, vformat("D%d", i), "M4A1", oyun->xerite->yerde(-6 + i * 4, 62, .1), i + 1);
		e->sira = i;
		e->hal = Esger::GET;
		e->vezife = i == 2 ? Esas::TIBBCI : Esas::HUCUMCU;
		e->emr_yer = V(-2 + i * 2, 16, 6);
		oyun->esgerler.push_back(e);
		kim.push_back(e);
	}
	for (int i = 0; i < 16 * 60; i++) {
		o->beden = Beden();
		Vector3 c;
		for (Esger *e : kim) c += e->get_global_position() / 4.0;
		k->set_global_position(k->get_global_position().lerp(c + V(7, 3.0, 9), i ? .04 : 1.0));
		k->look_at(c + V(0, 1, -6));
		if (i % 60 == 0) {
			String s = vformat("%d s ", i / 60);
			for (Esger *e : kim) s += vformat(" %s(%.0f,%.0f)", hal_faza(e), e->get_global_position().x, e->get_global_position().z);
			yaz(s);
		}
		co_await fizika_kadri(this);
	}
}

/// Bir düşmənin davranışı: növbə, atəş səsi, yaxından keçən güllələr, yaralanma
Gorev Sinaq::kino_dusmen(int sira) {
	Oyuncu *o = oyun->oyuncu;
	Camera3D *k = kamera(42);
	oyun->hud->set_visible(false);
	o->idare = false;
	Esger *e = oyun->esgerler[size_t(sira)];
	o->set_global_position(V(-4, 16.1, 34));
	double tt = 0;
	for (int i = 0; i < 13 * 60; i++) {
		o->beden = Beden();
		tt += 1.0 / 60;
		const Vector3 c = e->merkez() - V(0, .1, 0), f = int(tt / 3.5) % 2 == 0 ? V(2.6, .5, 3.4) : V(-3.4, .5, 2.4);
		k->set_global_position(k->get_global_position().lerp(c + f, i ? .08 : 1.0));
		k->look_at(c);
		if (i == 120) {
			oyun->ates_sesi(o->goz(), o);
			e->xeber(o->get_global_position(), 1);
		}
		const Vector3 a = o->goz() + V(0, 1.5, 0);
		if (i > 200 && i % 50 == 0 && !e->beden.olu) oyun->gulleler->at(a, (e->merkez() + V(.8, .3, 0) - a).normalized() * 850, "5.56", o);
		if (i == 540) oyun->gulleler->at(e->merkez() + V(0, -.15, 6), V(0, 0, -800), "5.56", o);
		if (i % 30 == 0) yaz(vformat("%.1f s hal=%s durus=%d gorur=%s sürət=%.1f basqi=%.2f daraq=%d yer=%s"_s, tt, hal_faza(e), e->durus, e->gorur, xz(e->get_velocity()).length(), e->basqi, e->daraq, e->get_global_position().round()));
		co_await fizika_kadri(this);
	}
}

// ---------- görünüş vərəqləri ----------
/// qol (birinci şəxs), esger (duruşlar), olum (reqdoll), muhit (ərazi və FPS)
Gorev Sinaq::gorunus(String q, String ne) {
	oyun->secim = { { 0, 2 }, 0, 0, 0, hava };
	co_await gozle(.3);
	oyun->basla();
	sican_azad();
	Oyuncu *o = oyun->oyuncu;
	oyun->hud->komek = false;
	dusmenler_dursun();
	o->set_global_position(V(-4, 16.1, 22));
	fir_y(o, 0);
	co_await gozle(1);
	if (ne == String("qol")) co_await qol(q);
	else if (ne == String("esger")) co_await duruslar(q);
	else if (ne == String("olum")) co_await olum(q);
	else if (ne == String("muhit")) co_await muhit(q);
	else if (ne == String("hava")) co_await hava_sekli(q);
	else if (ne == String("effekt")) co_await effekt(q);
	else if (ne == String("gece")) co_await gece_sekli(q);
	else if (ne == String("ilk")) co_await ilk_defe();
	get_tree()->quit();
}

/// Daraq dəyişmənin verilmiş anlarını çək
Gorev Sinaq::qol_daraq(std::vector<double> anlar, bool bos) {
	Oyuncu *o = oyun->oyuncu;
	Oyuncu::Slot &w = o->slotlar[size_t(o->sl)];
	w.daraq.n = bos ? 0 : 2;
	if (bos) w.lule = String();
	o->dol = Oyuncu::Dol();
	o->doldur();
	o->set_physics_process(false);
	for (size_t n = 0; n < anlar.size(); n++) {
		o->dol.u = anlar[n] - .001;
		for (int i = 0; i < 25; i++) o->model_yenile(.03, 0, false);
		co_await al(.42);
	}
	o->dol = Oyuncu::Dol();
	w.daraq.n = o->S->daraq;
	w.lule = o->S->patron;
	o->set_physics_process(true);
	co_await gozle(.3);
}

Gorev Sinaq::qol(String q) {
	Oyuncu *o = oyun->oyuncu;
	const std::vector<double> dolu_an{ .14, .30, .72, .86 }, bos_an{ .84 }, bir{ .25 }, tab{ .45 };
	o->set_global_position(V(-4, 16.1, 14));
	oyun->hud->set_visible(true);
	co_await al(.42);
	o->nisan = true;
	co_await gozle(.8);
	co_await al(.42);
	o->nisan = false;
	co_await gozle(.4);
	co_await qol_daraq(dolu_an, false);
	co_await qol_daraq(bos_an, true);
	static const char *const SILAH[] = { "AKM", "AWM", "M110" };
	for (int i = 0; i < 3; i++) {
		ver(o, SILAH[i]);
		co_await gozle(.5);
		co_await al(.42);
		if (i == 0) {
			o->nisan = true;
			co_await gozle(.8);
			co_await al(.42);
			o->nisan = false;
			co_await gozle(.4);
		}
		if (i < 2) {
			co_await qol_daraq(bir, false);
			co_await qol_daraq(bos_an, true);
		}
		if (i == 1) {
			o->atis_cehdi(true);
			co_await gozle(.72);
			co_await al(.42);
			co_await gozle(1.2);
		}
	}
	o->deyis(1);
	co_await gozle(1.2);
	co_await al(.42);
	o->nisan = true;
	co_await gozle(.7);
	co_await al(.42);
	o->nisan = false;
	co_await gozle(.3);
	co_await qol_daraq(tab, false);
	vereq(q + String("/qol.png"), 4);
}

Gorev Sinaq::duruslar(String q) {
	enum { SADE, DOLDUR, TESLIM };
	struct Hal { const char *silah; double durus, suret; bool nisan; double meyl; int ne; };
	static const Hal HAL[] = {
		{ "M4A1", 0, 0, true, 0, SADE }, { "M4A1", 0, 0, false, 0, SADE }, { "AKM", 1, 0, true, .1, SADE }, { "AKM", 2, 0, true, 0, SADE },
		{ "M4A1", 0, 1.4, false, 0, SADE }, { "AKM", 0, 3.4, true, 0, SADE }, { "M4A1", 0, 5.6, false, 0, SADE }, { "Mosin", 0, 0, true, -.3, SADE },
		{ "AKM", 1, 1.4, true, 0, SADE }, { "M4A1", 1, 0, false, 0, TESLIM }, { "AKM", 0, 0, true, 0, DOLDUR }, { "M110", 2, .6, true, 0, SADE },
	};
	Oyuncu *o = oyun->oyuncu;
	Camera3D *k = kamera(40);
	o->idare = false;
	o->set_visible(false);
	oyun->hud->set_visible(false);
	o->set_global_position(V(-4, 16.1, 60));
	for (const Hal &h : HAL) {
		Esger *e = esger_qoy(h.silah[0] == 'M' && h.silah[1] != 'o' ? 0 : 1, "x", h.silah, V(-4, 16.0, 22));
		e->set_physics_process(false);
		e->set_velocity(V(0, 0, -h.suret));
		Govde *g = e->govde;
		g->durus = h.durus;
		g->teslim = h.ne == TESLIM;
		if (h.ne == DOLDUR) g->doldur_u = .3;
		for (int i = 0; i < 45; i++) g->poza(h.suret, h.meyl, h.nisan, .03);
		const Vector3 c = V(-4, 16.0 + (h.durus < .5 ? .95 : (h.durus < 1.5 ? .65 : .3)), 22);
		k->set_global_position(c + V(-2.2, .35, -2.3));
		k->look_at(c);
		co_await al(.42);
		k->set_global_position(c + V(2.6, .25, .9));
		k->look_at(c);
		co_await al(.42);
		e->queue_free();
	}
	vereq(q + String("/esger.png"), 6);
}

Gorev Sinaq::olum(String q) {
	static const double GOZLE[] = { .15, .3, .5, 1.8 }, SURET[] = { -2.5, 0, 1 }, IX[] = { 0, 6, -5 }, IZ[] = { 6, 0, 4 };
	static const int ZONA[] = { Zona::ad(SINE), Zona::ad(BAS), Zona::ad(BUD, true) };
	Oyuncu *o = oyun->oyuncu;
	Camera3D *k = kamera(45);
	o->idare = false;
	oyun->hud->set_visible(false);
	o->set_global_position(V(-4, 16.1, 60));
	for (int j = 0; j < 3; j++) {
		Esger *e = esger_qoy(1, "x", "AKM", V(-4, 16.05, 20));
		oyun->esgerler.push_back(e);
		e->set_physics_process(false);
		for (int i = 0; i < 30; i++) e->govde->poza(0, 0, true, .03);
		co_await gozle(.2);
		k->set_global_position(V(-6.4, 17.2, 17.0));
		k->look_at(V(-4, 16.5, 20));
		e->beden.oldur("sınaq"_s);
		e->set_velocity(V(0, 0, SURET[j]));
		e->set_physics_process(true);
		e->oldu(V(IX[j], 0, IZ[j]), ZONA[j], e->merkez());
		for (int i = 0; i < 4; i++) {
			co_await gozle(GOZLE[i]);
			co_await al(.42);
		}
		Array dz;
		auto bucaq = [&](Hisse a, Hisse b, bool sag) {
			const Basis u = e->govde->cisim_al(Zona::ad(a, sag))->get_global_basis(), v = e->govde->cisim_al(Zona::ad(b, sag))->get_global_basis();
			dz.push_back(roundi(rad_to_deg(sutun(u, 1).signed_angle_to(sutun(v, 1), sutun(u, 0)))));
		};
		for (int s = 0; s < 2; s++) {
			bucaq(BUD, BALDIR, s == 1);
			bucaq(BAZU, SAID, s == 1);
		}
		yaz("diz/dirsək bucaqları: "_s + Variant(dz).stringify());
		e->set_visible(false);
	}
	vereq(q + String("/olum.png"), 4);
}

Gorev Sinaq::muhit(String q) {
	static const double YER[][4] = { { 30, 60, .15, -.25 }, { -9.5, -14, -2.2, -.12 }, { 24, -14, .2, -.12 }, { -190, -150, -1.6, -.12 }, { -4, 14, 0, .02 },
		{ 10, -30, .9, -.03 }, { 26, 262, 1.2, -.06 }, { -150, -215, 2.6, -.05 }, { -4, -12, -.75, -.08 }, { 200, -170, 1.0, -.05 } };
	Oyuncu *o = oyun->oyuncu;
	vsync_yox();
	oyun->hud->set_visible(false);
	Array fps;
	for (const double(&v)[4] : YER) {
		o->set_global_position(oyun->xerite->yerde(v[0], v[1], .1));
		fir_y(o, v[2]);
		o->meyl = v[3];
		co_await gozle(.6);
		co_await al();
		const int64_t t = us();
		for (int i = 0; i < 90; i++) co_await cizgi_kadri(this);
		fps.push_back(roundi(90e6 / double(us() - t)));
	}
	RenderingServer *r = RenderingServer::get_singleton();
	yaz(vformat("FPS 1600x900: %s  çəkilən üçbucaq %d, çağırış %d, VRAM %d MB"_s, fps, r->get_rendering_info(RenderingServer::RENDERING_INFO_TOTAL_PRIMITIVES_IN_FRAME),
			r->get_rendering_info(RenderingServer::RENDERING_INFO_TOTAL_DRAW_CALLS_IN_FRAME), r->get_rendering_info(RenderingServer::RENDERING_INFO_VIDEO_MEM_USED) / 1048576));
	vereq(q + String("/muhit.png"), 2);
}

/// Ekranın orta xətti parlaqlığı: Hava::Hal::orta üçün
Gorev Sinaq::orta_isiq(Array *cixis) {
	Environment *e = oyun->xerite->duman_muhit.ptr();
	const double eks = e->get_tonemap_exposure();
	const bool g = e->is_glow_enabled();
	e->set_tonemapper(Environment::TONE_MAPPER_LINEAR);
	e->set_tonemap_exposure(.12);
	e->set_adjustment_enabled(false);
	e->set_glow_enabled(false);
	oyun->hava->goz->set_auto_exposure_enabled(false);
	oyun->fx->set_process(false); // ekspozisiyanı hər kadr özü yazır
	oyun->fx->set_visible(false);
	for (int i = 0; i < 3; i++) co_await cizgi_kadri(this);
	co_await cizilenden_sonra(this);
	Ref<Image> im = get_viewport()->get_texture()->get_image();
	double t = 0;
	int n = 0;
	for (int y = 4; y < im->get_height(); y += 14)
		for (int x = 4; x < im->get_width(); x += 14, n++) t += im->get_pixel(x, y).srgb_to_linear().get_luminance();
	cixis->push_back(Math::snapped(t / n / .12, .001));
	e->set_tonemapper(Environment::TONE_MAPPER_AGX);
	e->set_tonemap_exposure(eks);
	e->set_adjustment_enabled(true);
	e->set_glow_enabled(g);
	oyun->hava->goz->set_auto_exposure_enabled(true);
	oyun->fx->set_process(true);
}

/// Seçilmiş havanın eyni yerlərdən görünüşü
Gorev Sinaq::hava_sekli(String q) {
	static const double YER[][4] = { { -200, -160, -1.75, -.03 }, { -4, 30, 0, .02 }, { -9.5, -14, -2.2, -.08 }, { 26, 262, 1.2, -.02 }, { -150, -215, 2.6, -.02 }, { -29, -57.5, .3, -.08 }, { 30, 60, 2.6, -.06 }, { -14, -40, -1.0, -.06 } };
	Oyuncu *o = oyun->oyuncu;
	vsync_yox();
	oyun->hud->set_visible(false);
	Array fps, orta;
	for (const double(&v)[4] : YER) {
		o->set_global_position(oyun->xerite->yerde(v[0], v[1], .1));
		fir_y(o, v[2]);
		o->meyl = v[3];
		co_await gozle(2.2);
		co_await al();
		const int64_t t = us();
		for (int i = 0; i < 60; i++) co_await cizgi_kadri(this);
		fps.push_back(roundi(60e6 / double(us() - t)));
		co_await orta_isiq(&orta);
	}
	yaz(vformat("%s  FPS: %s  orta işıq: %s"_s, oyun->hava->hal().ad, fps, orta));
	vereq(q + String("/hava") + itos(hava) + String(".png"), 2);
}

/// Partlayış (155 mm, yük, qumbara), yanan maşın, güllə tozu: ardıcıl anlar
Gorev Sinaq::effekt(String q) {
	Oyuncu *o = oyun->oyuncu;
	vsync_yox();
	oyun->hud->set_visible(false);
	auto yer = [&](double x, double z, double yaw, double meyl) {
		o->set_global_position(oyun->xerite->yerde(x, z, .1));
		fir_y(o, yaw);
		o->meyl = meyl;
	};
	struct Hal { Vector3 p; double tnt; double x, z, yaw, meyl; };
	const Hal HAL[] = { { V(-4, 16.2, -28), 7.0, -6, 24, 0, .14 }, { V(4.6, 16.4, -17.5), 1.2, -2, -2, -.35, .06 }, { V(-10, 16.2, -30), .18, -12, -21, 0, -.02 } };
	static const double AN[] = { .035, .09, .22, .55, 1.1, 2.2 };
	Array fps;
	for (const Hal &h : HAL) {
		yer(h.x, h.z, h.yaw, h.meyl);
		co_await gozle(.8);
		o->beden = Beden();
		oyun->topcu->partlat(h.p, h.tnt, 0);
		double t = 0;
		for (double a : AN) {
			co_await gozle(a - t);
			t = a;
			co_await al(.42);
		}
		const int64_t t0 = us();
		for (int i = 0; i < 40; i++) co_await cizgi_kadri(this);
		fps.push_back(roundi(40e6 / double(us() - t0)));
	}
	// yanan maşın və divara dəyən güllələr
	yer(-2, -2, -.35, .06);
	co_await gozle(5);
	co_await al(.42);
	yer(10, -12, .75, .10);
	co_await gozle(1);
	co_await al(.42);
	yer(20, 7, 0, -.04);
	co_await gozle(.8);
	for (int i = 0; i < 6; i++) {
		oyun->gulleler->at(V(18.4 + i * .5, 17.7, 6), V(0, 0, -880), "5.56", o);
		co_await gozle(.07);
	}
	co_await al(.42);
	co_await gozle(.35);
	co_await al(.42);
	yer(20, 24, 0, -.10);
	co_await gozle(.6);
	for (int i = 0; i < 6; i++) {
		oyun->gulleler->at(V(18.6 + i * .6, 17.7, 24), V(0, -26 - i * 6, -300), "7.62x39", nullptr);
		co_await gozle(.05);
	}
	co_await gozle(.12);
	co_await al(.42);
	oyun->gulleler->agiz_alovu(V(20.4, 17.4, 20.5), V(.7, 0, -.7), 1);
	co_await al(.42);
	// tüstü pərdəsi, düşmənin görməsi, basdırılma, nişan, gecə görmə cihazı
	yer(-3, 26, 0, .02);
	Qumbara::at(oyun, o, V(-3, 17.6, 18), V(0, 1, -3), true);
	co_await gozle(1);
	const Vector3 A = V(-3, 17.5, 4), B = o->merkez();
	Array kc;
	for (int i = 0; i < 4; i++) {
		co_await gozle(2.2);
		kc.push_back(Math::snapped(oyun->tustu->kecirilme(A, B), .01));
		if (i == 1 || i == 3) co_await al(.42);
	}
	yaz("tüstü pərdəsindən görünmə 3-10 s: "_s + Variant(kc).stringify());
	o->basqi = 1.3;
	yer(-12, -14, -2.2, -.02);
	co_await gozle(.25);
	co_await al(.42);
	ver(o, "AKM");
	o->nisan = true;
	co_await gozle(1.6);
	co_await al(.42);
	o->nisan = false;
	oyun->fx->cihaz_qoy(Gece::GGC);
	co_await gozle(1.6);
	co_await al(.42);
	yer(-4, 30, 0, .02);
	co_await gozle(1.2);
	co_await al(.42);
	yaz("FPS (155 mm, yük, qumbara tüstüsündə): "_s + Variant(fps).stringify());
	vereq(q + String("/effekt") + itos(hava) + String(".png"), 3);
}

/// Gecə vasitələri: gözlə, gecə cihazı, infraqırmızı işıqlandırıcı, istilik kamerası, tüstü arxası, raket
Gorev Sinaq::gece_sekli(String q) {
	Oyuncu *o = oyun->oyuncu;
	vsync_yox();
	auto yer = [&](double x, double z, double yaw, double meyl) {
		o->set_global_position(oyun->xerite->yerde(x, z, .1));
		fir_y(o, yaw);
		o->meyl = meyl;
	};
	Array fps;
	auto olc = [&]() -> Gorev {
		const int64_t t = us();
		for (int i = 0; i < 40; i++) co_await cizgi_kadri(this);
		fps.push_back(roundi(40e6 / double(us() - t)));
	};
	const int CIHAZ[] = { Gece::GOZ, Gece::GGC, Gece::ISTILIK };
	static const double YER[][4] = { { -9.5, -14, -2.2, -.04 }, { -200, -160, -1.75, -.03 } };
	for (const double(&v)[4] : YER) {
		yer(v[0], v[1], v[2], v[3]);
		for (int c : CIHAZ) {
			oyun->fx->cihaz_qoy(c);
			co_await gozle(1.6);
			co_await al(.5);
			co_await olc();
		}
	}
	oyun->fx->cihaz_qoy(Gece::GGC);
	oyun->gece->iq = Gece::LAZER_ISIQ;
	co_await gozle(1.4);
	co_await al(.5);
	yer(-3, 26, 0, .02); // tüstü pərdəsinin arxasındakı düşmən: cihazla görünmür, istiliklə görünür
	Qumbara::at(oyun, o, V(-3, 17.6, 18), V(0, 1, -3), true);
	co_await gozle(7);
	co_await al(.5);
	oyun->fx->cihaz_qoy(Gece::ISTILIK);
	co_await gozle(1);
	co_await al(.5);
	oyun->fx->cihaz_qoy(Gece::GOZ);
	yer(-4, 60, 0, .02);
	oyun->gece->raket_at(V(-4, 16, -10), V(-4, 16, 10));
	co_await gozle(5);
	co_await al(.5);
	co_await olc();
	oyun->fx->cihaz_qoy(Gece::GGC);
	co_await gozle(1.5);
	co_await al(.5);
	Esger *e = oyun->dusmenler()[2]; // cihazlı əsgərin başı yaxından
	for (Esger *d : oyun->dusmenler())
		if (oyun->gece->cihazli(d) && !d->sabit) e = d;
	oyun->fx->cihaz_qoy(Gece::GOZ);
	const Vector3 g = e->goz(), on = -sutun(e->get_global_basis(), 2);
	Camera3D *k = dugum_yarat<Camera3D>(oyun);
	k->set_fov(30);
	k->look_at_from_position(g + on * 1.5 + V(.7, .05, .3), g, V_UST);
	k->make_current();
	co_await gozle(1.5);
	co_await al(.5);
	yaz("FPS: "_s + Variant(fps).stringify());
	vereq(q + String("/gece.png"), 3);
}

/// Hər effekt ilk və ikinci dəfə görünəndə ən uzun kadr: seyder və teksturanın oyun vaxtı hazırlanması ani donma verir
Gorev Sinaq::ilk_defe() {
	Oyuncu *o = oyun->oyuncu;
	vsync_yox();
	o->set_global_position(oyun->xerite->yerde(-6, 24, .1));
	fir_y(o, 0);
	co_await gozle(2);
	struct Is { const char *ad; std::function<void()> f; };
	const std::vector<Is> isler = {
		{ "sakit", []() {} },
		{ "tüstü pərdəsi", [&]() { Qumbara::at(oyun, o, V(-3, 17.6, 14), V(0, 1, -3), true); } },
		{ "adi qumbara", [&]() { Qumbara::at(oyun, o, V(-3, 17.6, 4), V(0, 1, -3)); } },
		{ "atəş", [&]() { o->atis_cehdi(true); } },
		{ "torpağa güllə", [&]() { oyun->gulleler->at(V(-6, 18, 20), V(0, -60, -500), "7.62x39", nullptr); } },
		{ "qumbara partlayışı", [&]() { oyun->topcu->partlat(V(-10, 16.2, 2), .18, 0); } },
		{ "155 mm", [&]() { oyun->topcu->partlat(V(-4, 16.2, -28), 7.0, 0); } },
		{ "maşın yanır", [&]() { oyun->topcu->partlat(V(4.6, 16.4, -17.5), 1.2, 0); } },
		{ "gecə cihazı", [&]() { oyun->fx->cihaz_deyis(Gece::GGC); } },
		{ "istilik kamerası", [&]() { oyun->fx->cihaz_deyis(Gece::ISTILIK); } },
		{ "işıqlandırıcı raket", [&]() { oyun->gece->raket_at(V(-4, 16, -10), V(-4, 16, 10)); } },
		{ "nişan", [&]() { o->nisan = !o->nisan; } },
	};
	for (const Is &x : isler) {
		int64_t en[2] = { 0, 0 }, cagiris = 0, an = 0;
		for (int k = 0; k < 2; k++) {
			const int64_t c0 = us();
			x.f();
			cagiris = std::max(cagiris, us() - c0);
			int64_t son = us();
			const int64_t bas = son;
			while (us() - bas < 1700000) {
				co_await cizgi_kadri(this);
				if (us() - son > en[k]) {
					en[k] = us() - son;
					an = us() - bas;
				}
				son = us();
			}
			o->beden = Beden();
			o->beden.qulaq = 0;
		}
		yaz(vformat("%s: ilk %.0f ms, ikinci %.0f ms (çağırış %.1f ms, ən uzun kadr %.2f s-də)"_s, String::utf8(x.ad), en[0] / 1000.0, en[1] / 1000.0, cagiris / 1000.0, an / 1e6));
	}
}
