#include "sinaq.h"

#include "ayar.h"

#include "dron.h"
#include "esas.h"
#include "ekran_fx.h"
#include "esger.h"
#include "gece.h"
#include "govde.h"
#include "gulle_sistemi.h"
#include "hava.h"
#include "hud.h"
#include "manee.h"
#include "oyuncu.h"
#include "qumbara.h"
#include "reb.h"
#include "ses.h"
#include "topcu.h"
#include "tustu.h"
#include "xerite.h"
#include "xerite_ekran.h"
#include "yer_silah.h"

#include <godot_cpp/classes/audio_stream_wav.hpp>
#include <godot_cpp/classes/display_server.hpp>
#include <godot_cpp/classes/environment.hpp>
#include <godot_cpp/classes/input.hpp>
#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/classes/input_event_mouse_motion.hpp>
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/random_number_generator.hpp>
#include <godot_cpp/classes/rich_text_label.hpp>
#include <godot_cpp/classes/time.hpp>

#include <algorithm>

namespace {
void yaz(const String &s) { UtilityFunctions::print(s); }
int64_t ms() { return int64_t(Time::get_singleton()->get_ticks_msec()); }
int64_t us() { return int64_t(Time::get_singleton()->get_ticks_usec()); }
void artir(Dictionary &d, const Variant &k) { d[k] = int64_t(d.get(k, 0)) + 1; }
Dictionary orqanlar(const Beden &b, Dictionary d = Dictionary()) {
	for (const Yara &y : b.yaralar)
		for (const char *o : y.organ) artir(d, String::utf8(o));
	return d;
}
} // namespace

Sinaq *Sinaq::yarat(Esas *oyun) {
	Sinaq *s = memnew(Sinaq);
	s->oyun = oyun;
	return s;
}

void Sinaq::_ready() {
	if (DisplayServer::get_singleton()->get_name() != String("headless")) { // sınaq istifadəçinin siçanını tutmasın
		get_window()->set_flag(Window::FLAG_NO_FOCUS, true);
		get_window()->set_flag(Window::FLAG_MOUSE_PASSTHROUGH, true);
	}
	set_process_mode(PROCESS_MODE_ALWAYS);
	const PackedStringArray a = OS::get_singleton()->get_cmdline_user_args();
	for (const String &x : a)
		if (x.begins_with("hava=")) hava = oyun->secim.hava = int(x.trim_prefix("hava=").to_int());
		else if (x.begins_with("qrafika=")) Ayar::sec(int(x.trim_prefix("qrafika=").to_int()), oyun);
	const String ne = a[0], a1 = a.size() > 1 ? a[1] : String(), a2 = a.size() > 2 ? a[2] : String();
	if (ne == String("hucum")) hucum(int(a1.to_int()));
	else if (ne == String("beyin")) beyin(int(a1.to_int()), a2);
	else if (ne == String("fizika")) fizika();
	else if (ne == String("oyuncu")) oyuncu();
	else if (ne == String("silah")) silah();
	else if (ne == String("nisangah")) nisangah();
	else if (ne == String("seri")) seri(a1);
	else if (ne == String("plan")) plan();
	else if (ne == String("rol")) rol();
	else if (ne == String("diger")) diger();
	else if (ne == String("nisan")) nisan();
	else if (ne == String("donma")) donma(int(a1.to_int()));
	else if (ne == String("hussuz")) hussuz();
	else if (ne == String("tekrar")) tekrar();
	else if (ne == String("gece")) gece();
	else if (ne == String("reb")) reb();
	else if (ne == String("xerite")) xerite_xulase();
	else if (ne == String("poza")) poza_xulase();
	else if (ne == String("deste")) deste_sekli(a1);
	else if (ne == String("foto")) foto(a1);
	else if (ne == String("kino")) kino(a1, int(a2.to_int()));
	else if (ne == String("gorunus")) gorunus(a1, a2);
	else {
		if (ne != String("yoxla")) UtilityFunctions::printerr("Naməlum sınaq: "_s + ne);
		get_tree()->quit(ne == String("yoxla") ? 0 : 1);
	}
}

// ---------- alətlər ----------
Gorev Sinaq::gozle(double san) {
	const int n = int(san * 60);
	for (int i = 0; i < n; i++) {
		co_await fizika_kadri(this);
		if (ms() > 85000) {
			yaz("VAXT BİTDİ"_s);
			get_tree()->quit(1);
		}
	}
}
void Sinaq::yoxla(const String &ad, bool ok, const String &elave) {
	if (!ok) sehv++;
	yaz((ok ? "OK   "_s : "SƏHV "_s) + ad + String("  ") + elave);
}
void Sinaq::bitdi() {
	yaz("SƏHV SAYI: "_s + itos(sehv));
	get_tree()->quit(sehv ? 1 : 0);
}
Gorev Sinaq::bas(Key k, double san) {
	Ref<InputEventKey> e = yeni<InputEventKey>();
	e->set_physical_keycode(k);
	e->set_keycode(k);
	e->set_pressed(true);
	Input::get_singleton()->parse_input_event(e);
	co_await gozle(maxf(san, .05));
	e = e->duplicate();
	e->set_pressed(false);
	Input::get_singleton()->parse_input_event(e);
	co_await gozle(.05);
}
void Sinaq::sican(MouseButton d, bool basili) {
	Ref<InputEventMouseButton> e = yeni<InputEventMouseButton>();
	e->set_button_index(d);
	e->set_pressed(basili);
	Input::get_singleton()->parse_input_event(e);
}
Gorev Sinaq::sic(MouseButton d, double san) {
	sican(d, true);
	co_await gozle(san);
	sican(d, false);
	co_await gozle(.05);
}
std::vector<Esger *> Sinaq::deste() const {
	std::vector<Esger *> a;
	for (Esger *e : oyun->esgerler)
		if (e->teref == 0) a.push_back(e);
	return a;
}
int Sinaq::doyusen() const {
	int n = 0;
	for (Esger *e : oyun->dusmenler()) n += e->doyuscu();
	return n;
}
void Sinaq::dusmenler_dursun(bool dursun) {
	for (Esger *e : oyun->dusmenler()) e->set_physics_process(!dursun);
}
void Sinaq::irelile(const Vector2 &p) {
	for (Esger *e : deste()) {
		e->hal = Esger::GET;
		e->emr_yer = oyun->xerite->yerde(p.x + e->sira * 1.5, p.y);
	}
}
Esger *Sinaq::esger_qoy(int teref, const String &ad, const String &silah, const Vector3 &p, int model) {
	Esger *e = Esger::yarat(oyun, teref, ad, silah, model);
	oyun->add_child(e);
	e->set_global_position(p);
	return e;
}
Camera3D *Sinaq::kamera(double fov) {
	Camera3D *k = dugum_yarat<Camera3D>(oyun);
	k->set_fov(fov);
	k->set_current(true);
	return k;
}
void Sinaq::ver(Oyuncu *o, const String &w) {
	o->slotlar[0] = Oyuncu::yeni_slot(w);
	o->sec(0);
	o->dey_t = 0;
}
void Sinaq::dolu(Oyuncu *o) {
	Oyuncu::Slot &w = o->slotlar[size_t(o->sl)];
	w.lule = o->S->patron;
	w.daraq = { 9, o->S->patron };
	o->ates_t = 0;
	o->surgu_t = -1;
	o->dol = Oyuncu::Dol();
	o->tepme = Vector2();
	o->tepme_v = Vector2();
}

// ---------- hücum və davranış ----------
Gorev Sinaq::hucum(int giris) {
	oyun->secim = { { 0, 2 }, 4, 0, giris, hava };
	co_await gozle(.2);
	oyun->basla();
	int64_t kec = ms();
	double enpis = 0;
	oyun->ates_icaze = true;
	irelile(oyun->plan_yolu(giris).back());
	for (int s = 0; s < 110; s++) {
		co_await gozle(1);
		const int64_t t = ms();
		enpis = maxf(enpis, double(t - kec));
		kec = t;
		if (s == 70)
			for (Esger *e : deste()) {
				e->hal = Esger::GET;
				e->emr_yer = oyun->xerite->yerde(0, -30);
			}
		if (s % 30 == 29) {
			Dictionary h;
			for (Esger *e : oyun->dusmenler()) artir(h, e->beden.olu ? String("olu") : String(Esger::hal_adi(e->hal)));
			Array b;
			for (Esger *e : deste()) b.push_back(vformat("%s:%s(%.0f,%.0f)", e->ad, e->beden.olu ? "olu" : Esger::hal_adi(e->hal), e->get_global_position().x, e->get_global_position().z));
			yaz(vformat("%3d s düşmən %s | biz %s | deşmə %d rikoşet %d"_s, s + 1, h, b, oyun->gulleler->stat.desme, oyun->gulleler->stat.rikoset));
		}
		if (oyun->hal != Esas::OYUN) {
			yaz("BİTDİ: bitdi"_s);
			break;
		}
	}
	for (Esger *e : oyun->dusmenler())
		if (e->beden.olu) yaz(vformat("  %s: %s yara=%d", e->ad, e->beden.sebeb, int64_t(e->beden.yaralar.size())));
	yaz(vformat("ən ağır 1 s simulyasiya: %d ms"_s, enpis));
	get_tree()->quit();
}

/// Davranış izi: hər əsgərin fazaları (kim nə vaxt nə edir)
Gorev Sinaq::beyin(int giris, String kim) {
	oyun->secim = { { 0, 2 }, 4, 0, giris, hava };
	co_await gozle(.2);
	oyun->basla();
	oyun->ates_icaze = true;
	irelile(oyun->plan_yolu(giris).back());
	HashMap<uint64_t, String> iz, son;
	HashMap<String, int> fz;
	int n = 0;
	for (int i = 0; i < 60 * 45; i++) {
		co_await fizika_kadri(this);
		for (Esger *e : oyun->esgerler) {
			const String k = e->beden.olu ? String("olu") : String(Esger::hal_adi(e->hal)) + String(":") + Esger::faza_adi(e->fe);
			fz[k]++;
			n++;
			if (son[e->id()] == k) continue;
			son[e->id()] = k;
			const Vector3 p = e->get_global_position();
			iz[e->id()] += vformat(" %.1f%s%s(%.0f,%.0f)", i / 60.0, k.replace("doyus:", "").replace("get:", ""), e->gorur ? "*" : "", p.x, p.z);
		}
	}
	static const char *const TAKTIKA[] = { "ireli", "basdir", "dolan", "mudafie" };
	for (Esger *e : oyun->esgerler)
		if (e->teref == (kim == String("biz") ? 0 : 1)) yaz(vformat("%s %s %s |%s", e->ad, e->silah, TAKTIKA[e->taktika()], iz[e->id()].right(900)));
	std::vector<std::pair<int, String>> l;
	for (const KeyValue<String, int> &x : fz) l.push_back({ x.value, x.key });
	std::stable_sort(l.begin(), l.end(), [](const auto &a, const auto &b) { return a.first > b.first; });
	for (const auto &x : l) yaz(vformat("   %-16s %4.1f%%", x.second, 100.0 * x.first / n));
	get_tree()->quit();
}

// ---------- fizika ----------
Gorev Sinaq::fizika() {
	co_await gozle(.2);
	Topcu *topcu = oyun->topcu;
	yaz(vformat("-- 155 mm: V0=565, 45° maksimal məsafə %.0f m (istinad 14600)"_s, Topcu::trayektoriya(PI / 4, 565, 0, 0).mesafe));
	const Vector3 h = V(0, 16, -40);
	const int64_t t0 = us();
	topcu->ates_ac(h, 40);
	yaz(vformat("   40 mərmi həlli %.1f ms"_s, (us() - t0) / 1000.0));
	Vector2 s;
	const int n = int(topcu->ucusda.size());
	for (const Topcu::Mermi &m : topcu->ucusda) s += xz(m.p - h);
	s /= real_t(n);
	double d = 0;
	for (const Topcu::Mermi &m : topcu->ucusda) d += (xz(m.p - h) - s).length_squared();
	yaz(vformat("   orta xəta %s m, səpələnmə σ %.1f m, ilk uçuş %.1f s"_s, s, std::sqrt(d / n), topcu->ucusda[0].t));
	topcu->ucusda.clear();
	yaz(vformat("-- Partlayış 7 kq: 5 m %.0f kPa, 10 m %.0f, 30 m %.1f"_s, Partlayis::tezyiq(7, 5), Partlayis::tezyiq(7, 10), Partlayis::tezyiq(7, 30)));
	oyun->basla();
	co_await gozle(.1);
	Balistika::kulek = Vector3();
	for (Esger *e : oyun->esgerler) {
		e->set_physics_process(false);
		e->set_global_position(V(400 + e->sira * 3, 80, -400));
	}
	co_await desme();
	Oyuncu *o = oyun->oyuncu;
	o->set_physics_process(true);
	for (const String &w : SilahModel::adlar()) {
		ver(o, w);
		dolu(o);
		o->nisan = true;
		o->atis_cehdi(true);
		double mx = 0;
		for (int i = 0; i < 40; i++) {
			co_await fizika_kadri(this);
			mx = maxf(mx, o->tepme.y);
		}
		yaz(vformat("-- Təpmə %-10s impuls %.1f N·s, lülənin qalxması %.2f°"_s, w, Balistika::tepme_impulsu(o->S->patron, o->S->qaz), rad_to_deg(mx)));
	}
	const int say0 = int(oyun->xerite->parcalar.size());
	topcu->partlat(V(23, 16.3, -66), 7.0, 36.6);
	yaz(vformat("-- Kazarmaya birbaşa 155 mm: %d divar parçası dağıldı, dam %s"_s, say0 - int(oyun->xerite->parcalar.size()), oyun->xerite->binalar["kazarma"].dam.empty() ? "uçdu"_s : "durur"_s));
	co_await gozle(1);
	const Vector3 k = oyun->kecid->get_global_position();
	for (int q : { 100, 300, 700, 1200 })
		yaz(vformat("-- REB %4d m: qərargah radiosu %d%%, dron %d%%"_s, q, Reb::radio(oyun, k + V(q, 0, 0)) * 100, Reb::dron(oyun, k + V(400, 0, 0), k + V(q * .5, 40, 0)) * 100));
	get_tree()->quit();
}

/// Hədəf əsgər divarların arxasında: hansı patron nədən keçir?
Gorev Sinaq::desme() {
	struct Yer { const char *ad; double a[3], b[3]; };
	static const Yer YERLER[] = {
		{ "kazarma taxta 4 sm", { 28, 17.25, -52 }, { 28, 16, -64 } },
		{ "qərargah kərpic 25 sm", { -30.2, 17.25, -45 }, { -30.2, 16, -57 } },
		{ "hasar beton 15 sm", { 20, 17.25, 20 }, { 20, 16, -4 } },
		{ "anbar dəmir 1.5 mm", { 20, 17.25, -6 }, { 20, 16, -18 } },
		{ "açıq", { -2, 17.25, 40 }, { -2, 16, 10 } },
	};
	static const char *const PATRON[] = { "5.56", "7.62x39", "7.62x51", ".338" };
	for (const Yer &y : YERLER) {
		const Vector3 a = V(y.a[0], y.a[1], y.a[2]), hy = V(y.b[0], y.b[1], y.b[2]);
		for (const char *p : PATRON) {
			int deydi = 0, olu = 0;
			Dictionary org;
			for (int i = 0; i < 8; i++) {
				Esger *e = esger_qoy(1, "h", "AKM", hy);
				e->baxis = PI;
				fir_y(e, PI);
				oyun->esgerler.push_back(e);
				e->set_physics_process(false);
				for (int k = 0; k < 2; k++) co_await fizika_kadri(this);
				const double x = randfn(0, .07), yy = randfn(0, .12);
				const Vector3 b = hy + V(x, 1.25 + yy, 0);
				oyun->gulleler->at(a, (b - a).normalized() * Balistika::patron(p).v0, p, oyun->oyuncu);
				for (int k = 0; k < 3; k++) co_await fizika_kadri(this);
				deydi += e->beden.sok > 0;
				olu += e->beden.olu || e->beden.urek_t > 0;
				org = orqanlar(e->beden, org);
				oyun->esgerler.erase(std::find(oyun->esgerler.begin(), oyun->esgerler.end(), e));
				e->queue_free();
			}
			yaz(vformat("   %-24s %-8s dəymə %2d/8  dərhal ölümcül %2d  %s"_s, String::utf8(y.ad), p, deydi, olu, org));
		}
	}
}

// ---------- idarəetmə ----------
Gorev Sinaq::oyuncu() {
	oyun->secim = { { 1, 2 }, 2, 0, 3, hava };
	co_await gozle(.2);
	oyun->basla();
	Oyuncu *o = oyun->oyuncu;
	GulleSistemi::Stat &stat = oyun->gulleler->stat;
	dusmenler_dursun();
	co_await gozle(.5);
	const Vector3 p = o->get_global_position();
	co_await bas(KEY_W, 1.5);
	const double yol = p.distance_to(o->get_global_position());
	yoxla("W ilə yeriş"_s, yol > 2.0, vformat("%.1f m", yol));
	co_await bas(KEY_Z);
	co_await gozle(.8);
	yoxla("uzanma", o->durus == 2 && o->hund < .5);
	co_await bas(KEY_C);
	co_await gozle(.8);
	yoxla("çöməlmə"_s, o->durus == 1 && absf(o->hund - 1.1) < .1);
	co_await bas(KEY_C);
	co_await gozle(.5);
	co_await sic(MOUSE_BUTTON_LEFT, .5);
	const int n = stat.atis;
	yoxla("avto salvo 0.5 s", n >= 6 && n <= 8, vformat("%d güllə"_s, n));
	co_await bas(KEY_B);
	co_await sic(MOUSE_BUTTON_LEFT, .5);
	yoxla("tək atış"_s, stat.atis == n + 1);
	o->beden.yarala(BUD, V(.02, 0, -.08), V(.02, 0, .08), 900, .0057);
	const double a = o->beden.axin();
	co_await bas(KEY_H, 4.0);
	Array org;
	for (const char *x : o->beden.yaralar[0].organ) org.push_back(String::utf8(x));
	yoxla("turniket", o->beden.axin() < a * .2, vformat("%.2f -> %.2f l/dəq, orqan %s"_s, a, o->beden.axin(), org));
	o->beden = Beden();
	co_await bas(KEY_5);
	co_await bas(KEY_6);
	co_await bas(KEY_7);
	co_await bas(KEY_8);
	co_await bas(KEY_5);
	yoxla("dəstə əmrləri"_s, deste()[0]->hal == Esger::IZLE);
	co_await bas(KEY_M);
	yoxla("xəritə açılır, idarə dayanır"_s, oyun->xe->is_visible() && !o->idare);
	oyun->xe->secildi(V2(22, -66));
	co_await bas(KEY_M);
	yoxla("işarə qoyuldu"_s, oyun->isare != V_SONSUZ, Xerite::koordinat(oyun->isare));
	co_await bas(KEY_V, .1);
	co_await bas(KEY_SPACE, 1.5);
	yoxla("dron qalxır"_s, oyun->dron && oyun->dron->get_global_position().y > o->goz().y + 2);
	co_await bas(KEY_V);
	yoxla("oyunçuya qayıdış"_s, o->kam->is_current() && o->idare);
	co_await bas(KEY_N);
	co_await gozle(3);
	yoxla("pelenq REB-i tapır"_s, !oyun->olculer.empty() && !oyun->pelenq.empty());
	oyun->kecid->isleyir = false;
	dusmenler_dursun(false);
	const int d0 = doyusen();
	co_await bas(KEY_T);
	yoxla("topçu çağırışı"_s, oyun->topcu->ucusda.size() == 6, vformat("%d mərmi yolda"_s, int64_t(oyun->topcu->ucusda.size())));
	co_await gozle(40);
	yoxla("155 mm atəşi baza daxilində itki verdi"_s, doyusen() < d0, vformat("döyüşən %d -> %d"_s, d0, doyusen()));
	oyun->kecid->isleyir = true;
	dusmenler_dursun();
	o->set_global_position(V(-20, 16.1, -81.3));
	fir_y(o, PI);
	o->meyl = 0;
	co_await gozle(.3);
	const int w = int(oyun->xerite->parcalar.size());
	co_await bas(KEY_4);
	o->set_global_position(V(-20, 16.1, -110));
	co_await gozle(9);
	const int w1 = int(oyun->xerite->parcalar.size());
	yoxla("partlayıcı yük hasarı deşir"_s, w1 < w, vformat("%d parça"_s, w - w1));
	const uint64_t kohne = o->id();
	o->beden.oldur("sınaq"_s);
	co_await gozle(.5);
	yoxla("komandir həlak olanda idarə keçir"_s, oyun->oyuncu->id() != kohne && oyun->hal == Esas::OYUN && oyun->oyuncu->kam->is_current(), oyun->oyuncu->ad);
	oyun->kecid->son();
	for (Esger *e : oyun->dusmenler()) {
		if (e->beden.olu) continue;
		e->set_physics_process(true);
		e->beden.oldur("sınaq"_s);
	}
	co_await gozle(2);
	yoxla("qələbə və hesabat"_s, oyun->hal == Esas::BITDI && oyun->son);
	bitdi();
}

Gorev Sinaq::silah() {
	oyun->secim = { { 1, 2 }, 0, 0, 3, hava };
	co_await gozle(.2);
	oyun->basla();
	Oyuncu *o = oyun->oyuncu;
	GulleSistemi::Stat &stat = oyun->gulleler->stat;
	dusmenler_dursun();
	co_await gozle(.5);
	co_await sic(MOUSE_BUTTON_LEFT, .3);
	// --- nişan: real siçan hadisələri ilə ---
	sican(MOUSE_BUTTON_RIGHT, true);
	co_await gozle(.8);
	yoxla("sağ düymə saxlananda nişan alır"_s, o->nisan && o->nisan_k > .99, vformat("nisan_k %.2f, görüş %.1f°"_s, o->nisan_k, o->kam->get_fov()));
	const int sf = o->sifir;
	co_await sic(MOUSE_BUTTON_WHEEL_UP);
	yoxla("nişanda təkər sıfırlama"_s, o->sifir == sf + 100, vformat("%d m", o->sifir));
	co_await sic(MOUSE_BUTTON_WHEEL_DOWN);
	sican(MOUSE_BUTTON_RIGHT, false);
	co_await gozle(.6);
	yoxla("buraxanda nişandan çıxır"_s, !o->nisan && o->nisan_k < .01);
	sican(MOUSE_BUTTON_RIGHT, true);
	co_await gozle(.08);
	sican(MOUSE_BUTTON_RIGHT, false);
	co_await gozle(.8);
	yoxla("qısa basanda nişanda qalır"_s, o->nisan && o->nisan_k > .99);
	co_await sic(MOUSE_BUTTON_RIGHT, .08);
	co_await gozle(.6);
	yoxla("təkrar basanda çıxır"_s, !o->nisan);
	// --- daraq, güllə növü, silahlar ---
	Oyuncu::Slot &w = o->slotlar[0];
	const int q0 = w.daraq.n;
	co_await bas(KEY_R);
	co_await gozle(.9);
	yoxla("daraq çıxıb, lülədə bir patron qalıb"_s, w.daraq.n == 0 && !w.lule.is_empty());
	co_await gozle(2);
	const bool saxlanib = std::any_of(w.ehtiyat.begin(), w.ehtiyat.end(), [q0](const Daraq &x) { return x.n == q0; });
	yoxla("daraq dəyişdi, yarımçıq daraq saxlandı"_s, w.daraq.n == 30 && w.ehtiyat.size() == 6 && saxlanib, vformat("30+1, ehtiyat %d daraq", int64_t(w.ehtiyat.size())));
	co_await bas(KEY_X);
	co_await gozle(3);
	yoxla("X zirehdeşən daraq taxır"_s, w.daraq.nov == String("5.56 AP") && w.lule == String("5.56"), "lülədə hələ "_s + w.lule);
	co_await sic(MOUSE_BUTTON_LEFT);
	yoxla("birinci atışdan sonra lüləyə zirehdeşən keçir"_s, w.lule == String("5.56 AP"));
	w.daraq.n = 0;
	w.lule = "5.56";
	co_await sic(MOUSE_BUTTON_LEFT);
	co_await gozle(.2);
	yoxla("boşalanda sürgü geridə qalır"_s, w.lule.is_empty());
	co_await sic(MOUSE_BUTTON_LEFT);
	co_await gozle(3.2);
	yoxla("boş silahda atəş düyməsi daraq dəyişir"_s, w.daraq.n == 29 && !w.lule.is_empty(), vformat("%d+1", w.daraq.n));
	co_await bas(KEY_2);
	co_await gozle(1);
	yoxla("2 tapançaya keçir"_s, o->silah == String("P38"));
	const int n = stat.atis;
	co_await sic(MOUSE_BUTTON_LEFT);
	yoxla("tapança atır"_s, stat.atis == n + 1);
	co_await bas(KEY_1);
	co_await gozle(1);
	yoxla("1 tüfəngə qayıdır"_s, o->silah == String("M4A1"));
	YerSilah *ys = YerSilah::yarat("AKM");
	ys->ehtiyat = { Daraq{ 30, "7.62x39" } };
	oyun->add_child(ys);
	ys->set_global_position(o->get_global_position() - sutun(o->get_global_basis(), 2) * .9 + V(0, .6, 0));
	co_await gozle(1);
	co_await bas(KEY_F);
	co_await gozle(.8);
	bool yerde = false;
	const TypedArray<Node> ya = get_tree()->get_nodes_in_group(SN("yer_silah"));
	for (int i = 0; i < ya.size(); i++) yerde = yerde || Object::cast_to<YerSilah>(ya[i])->ad == String("M4A1");
	yoxla("F yerdən AKM götürür, M4A1 yerə düşür"_s, o->silah == String("AKM") && yerde, vformat("AKM %d+1, ehtiyat %d", w.daraq.n, int64_t(w.ehtiyat.size())));
	o->meyl = .2;
	co_await bas(KEY_G);
	co_await gozle(1);
	const std::vector<Qumbara *> qb = altlar<Qumbara>(oyun);
	yoxla("qumbara atıldı"_s, qb.size() == 1 && o->qumbara == 2, vformat("%.0f m uçdu"_s, qb.empty() ? 0.0 : qb[0]->get_global_position().distance_to(o->get_global_position())));
	co_await gozle(4);
	yoxla("qumbara partladı"_s, altlar<Qumbara>(oyun).empty());
	bitdi();
}

/// Nişan alınan nöqtə ilə güllənin düşdüyü nöqtə: sıfırlama fizika ilə uzlaşırmı?
Gorev Sinaq::nisangah() {
	co_await gozle(.2);
	oyun->basla();
	co_await gozle(.1);
	Oyuncu *o = oyun->oyuncu;
	o->set_physics_process(false);
	o->set_velocity(Vector3());
	Balistika::kulek = Vector3();
	for (Esger *e : oyun->esgerler) e->set_physics_process(false);
	struct Atis { const char *silah; int m; };
	static const Atis ATIS[] = { { "M4A1", 100 }, { "M4A1", 300 }, { "M110", 500 }, { "AWM", 300 }, { "AWM", 600 }, { "AWM", 900 }, { "AWM", 1200 }, { "AKM", 200 }, { "P38", 50 }, { "Mosin", 300 } };
	for (const Atis &w : ATIS) {
		ver(o, w.silah);
		o->sifirla(w.m);
		o->nisan_k = 1.0;
		o->set_global_position(V(300, 300, 600));
		o->bas->set_rotation(Vector3());
		o->bas->set_position(V(0, 1.66, 0));
		StaticBody3D *lv = memnew(StaticBody3D);
		forma_qoy(lv, qutu_forma(V(20, 20, 1)));
		Maneler::mat_qoy(lv, Mat::TORPAQ);
		lv->set_meta(SN("yekpare"), true);
		lv->set_collision_layer(1);
		oyun->add_child(lv);
		lv->set_global_position(V(300, 301.66, 600.0 - w.m - .5));
		co_await gozle(.1);
		const int n = 10;
		oyun->gulleler->di = 0;
		for (int i = 0; i < n; i++) {
			dolu(o);
			o->sirg = Vector2();
			o->meyl = 0;
			o->set_rotation(Vector3());
			o->kam->set_rotation(Vector3());
			o->atis_cehdi(true);
		}
		co_await gozle(3.0);
		double mx = 0, my = 0, y0 = SONSUZ, y1 = -SONSUZ;
		for (int i = 0; i < n; i++) {
			const Vector3 p = oyun->gulleler->desik[size_t(i)]->get_global_position();
			const double y = p.y - 301.66;
			mx += (p.x - 300.0) / n;
			my += y / n;
			y0 = minf(y0, y);
			y1 = maxf(y1, y);
		}
		yoxla(vformat("%-10s %4d m", w.silah, w.m), absf(my) < .0004 * w.m && absf(mx) < .0004 * w.m, vformat("orta nöqtə %+.1f / %+.1f sm, topluluq %.1f sm"_s, mx * 100, my * 100, (y1 - y0) * 100));
		lv->queue_free();
	}
	bitdi();
}

/// Avtomatik atəşdə yayılma: atıcı heç nə etmir / 0.2 s gecikmə ilə lüləni geri çəkir. Nişan xəttindən yayınma və sinə hədəfinə (45x60 sm) dəymə faizi.
Gorev Sinaq::seri(String sil) {
	static const int MES[4] = { 10, 25, 50, 100 };
	co_await gozle(.2);
	oyun->basla();
	co_await gozle(.1);
	Oyuncu *o = oyun->oyuncu;
	Balistika::kulek = Vector3();
	for (Esger *e : oyun->esgerler) e->queue_free();
	oyun->esgerler.clear();
	for (int hal = 0; hal < 4; hal++) {
		const int du = hal < 2 ? 0 : 2;
		const bool komp = hal % 2;
		std::vector<std::vector<Vector2>> yol;
		int dey[4] = {}, uc[4] = {}, say = 0, ucs = 0;
		double yy = 0;
		for (int tk = 0; tk < 12; tk++) {
			ver(o, sil);
			o->set_global_position(V(-3, 16.2, 9));
			o->set_velocity(Vector3());
			o->durus = du;
			o->set_rotation(Vector3());
			o->meyl = 0;
			o->yigi = 0;
			o->nisan = true;
			o->tetik = false;
			o->beden = Beden();
			o->basqi = 0;
			for (int i = 0; i < 50; i++) {
				o->meyl = 0;
				fir_y(o, 0);
				co_await fizika_kadri(this);
			}
			std::vector<Vector2> gec;
			int nn = o->slotlar[0].daraq.n;
			size_t k = 0;
			o->tetik = true;
			for (int i = 0; i < 90; i++) {
				// insan: gözün 0.2 s əvvəl gördüyü yayınmanı düzəldir
				gec.push_back(V2(o->get_rotation().y, o->meyl));
				if (komp && gec.size() > 12) {
					const Vector2 g = gec[gec.size() - 13];
					o->meyl -= clampf(g.y * .16, -.012, .012);
					fir_y(o, o->get_rotation().y - clampf(g.x * .16, -.012, .012));
					if (g.y > 0) o->yigi = maxf(o->yigi - g.y * .16, 0);
				}
				const Vector3 d = o->istiqamet();
				const double ey = d.y - o->sifir_b, ex = -d.x;
				co_await fizika_kadri(this);
				if (o->slotlar[0].daraq.n >= nn) continue;
				nn = o->slotlar[0].daraq.n;
				if (yol.size() <= k) yol.emplace_back();
				yol[k].push_back(V2(ex, ey) * 1000);
				say++;
				if (k < 3) ucs++;
				for (int m = 0; m < 4; m++) {
					if (absf(ex * MES[m]) >= .225 || absf(ey * MES[m]) >= .30) continue;
					dey[m]++;
					if (k < 3) uc[m]++;
				}
				if (++k >= 10) break;
			}
			o->tetik = false;
			const Vector2 a = yol[0].back(), b = yol[1].back(), c = yol[2].back();
			yy += maxf((a - b).length(), maxf((b - c).length(), (a - c).length())) / 12;
			co_await gozle(.4);
		}
		String c, f;
		for (const std::vector<Vector2> &a : yol) {
			Vector2 orta;
			for (const Vector2 &x : a) orta += x;
			orta /= real_t(a.size());
			c += vformat("%+.0f/%+.0f ", orta.y, orta.x);
		}
		for (int m = 0; m < 4; m++) f += vformat(" %dm:%d%%(ilk3 %d%%)", MES[m], 100 * dey[m] / std::max(say, 1), 100 * uc[m] / std::max(ucs, 1));
		yaz(vformat("%-5s %s %s | 3 güllənin yayılması %.1f mrad | %s|%s"_s, sil, du ? "uzan" : "ayaq", komp ? "komp" : "yox ", yy, c, f));
	}
	get_tree()->quit();
}

/// Yaxşı plan: uzaqdan müşahidə, topçu, snayper, sonra təmizləmə. Missiya udula bilirmi?
Gorev Sinaq::plan() {
	oyun->secim = { { 1, 2 }, 4, 3, 1, hava };
	co_await gozle(.2);
	oyun->basla();
	Oyuncu *o = oyun->oyuncu;
	Xerite *x = oyun->xerite;
	o->durus = 2;
	Esger::cedvel_qur(".338");
	for (Esger *e : deste()) e->hal = Esger::DUR;
	const Vector3 hdf[3] = { V(22, 16, -66), V(-26, 16, -60), V(-26, 16, -20) };
	int hi = 0;
	double son = -9.0;
	bool hucum = false;
	for (int i = 0; i < 600; i++) { // mövqe: bazanı görən yer
		const double qx = randf_range(-330, -200), qz = randf_range(-280, -120);
		const Vector3 w = x->yerde(qx, qz, .1);
		int gg = 0;
		for (const Vector3 &h : hdf) gg += x->gorunur(w + V(0, .4, 0), h + V(0, 6, 0));
		if (gg < 3) continue;
		o->set_global_position(w);
		for (Esger *e : deste()) e->set_global_position(x->yerde(w.x + e->sira * 3 - 5, w.z + 4, .1));
		break;
	}
	for (int s = 0; s < 560; s++) {
		co_await gozle(.5);
		if (oyun->hal != Esas::OYUN) break;
		o = oyun->oyuncu;
		if (hi < 3 && oyun->topcu->ucusda.empty() && s % 8 == 0 && s > 6) {
			oyun->isare = hdf[hi];
			const int k = oyun->top_qalan;
			oyun->topcu_cagir();
			if (oyun->top_qalan < k) hi++;
		}
		Esger *h = nullptr;
		for (Esger *e : oyun->dusmenler())
			if (e->doyuscu() && x->gorunur(o->goz(), e->goz()) && (!h || e->get_global_position().distance_to(o->goz()) < h->get_global_position().distance_to(o->goz()))) h = e;
		if (h && oyun->vaxt - son > 2.5 && s > 20 && !o->beden.hussuz) {
			son = oyun->vaxt;
			const Vector3 a = o->goz() + V(0, .1, 0), q = h->merkez();
			const Esger::Ucus u = Esger::ucus(o->S->patron, a.distance_to(q));
			const Vector3 d0 = (q + h->get_velocity() * u.vaxt - V(0, u.dusme, 0) - a).normalized();
			const double s1 = randfn(0, .0012), s2 = randfn(0, .0012), s3 = randfn(0, .0012);
			const Vector3 d = (d0 + V(s1, s2, s3)).normalized();
			oyun->gulleler->at(a + d * .6, d * Balistika::patron(o->S->patron).v0, o->S->patron, o);
			oyun->ates_sesi(a, o);
		}
		if (Yara *y = o->beden.sarinacaq()) o->beden.sari(*y);
		const int qalan = doyusen();
		if (!hucum && hi >= 3 && oyun->topcu->ucusda.empty() && s > 170) {
			hucum = true;
			yaz(vformat("HÜCUM %d s, düşmən qalıb %d"_s, s / 2, qalan));
			for (Esger *e : oyun->deste_doyuscu()) {
				e->hal = Esger::GET;
				e->emr_yer = x->yerde(-36.5 + e->sira * 2, -84);
			}
		}
		if (hucum && s % 90 == 89) {
			o->set_global_position(x->yerde(-40, -90, .1));
			std::vector<Esger *> hh;
			for (Esger *e : oyun->dusmenler())
				if (e->doyuscu()) hh.push_back(e);
			if (!hh.empty())
				for (Esger *e : oyun->deste_doyuscu()) {
					e->hal = Esger::GET;
					e->emr_yer = hh[size_t(e->sira) % hh.size()]->get_global_position();
				}
		}
		if (hucum && s % 90 == 60 && oyun->kecid->isleyir) oyun->kecid->son();
		if (s % 80 == 79) {
			int biz = 0;
			for (Canli *c : oyun->bizimkiler()) biz += c->canli() && !c->beden.hussuz;
			yaz(vformat("%3d s: düşmən %d, biz %d, topçu qalıb %d"_s, (s + 1) / 2, qalan, biz, oyun->top_qalan));
		}
	}
	RichTextLabel *l = oyun->son ? Object::cast_to<RichTextLabel>(oyun->son->get_child(0)) : nullptr;
	yaz("NƏTİCƏ: "_s + (oyun->hal == Esas::BITDI ? "bitdi  " : "oyun  ") + (l ? l->get_text().replace("\n", " | ") : String()));
	get_tree()->quit();
}

/// Rolların real təsiri: tibbçi, rabitəçi, istehkamçı
Gorev Sinaq::rol() {
	Xerite *x = oyun->xerite;
	oyun->secim.deste = 4;
	oyun->rollar = { Esas::TIBBCI, Esas::RABITECI, Esas::ISTEHKAMCI, Esas::HUCUMCU };
	co_await gozle(.2);
	oyun->basla();
	Oyuncu *o = oyun->oyuncu;
	for (Esger *e : oyun->dusmenler()) {
		e->set_physics_process(false);
		Vector3 p = e->get_global_position();
		p.y = 200;
		e->set_global_position(p);
	}
	co_await gozle(.5);
	Esger *t = nullptr, *r = nullptr, *i = nullptr, *h = nullptr;
	for (Esger *e : deste()) {
		if (e->vezife == Esas::TIBBCI) t = e;
		if (e->vezife == Esas::RABITECI) r = e;
		if (e->vezife == Esas::ISTEHKAMCI) i = e;
		if (e->vezife == Esas::HUCUMCU) h = e;
	}
	yoxla("rollar və silahlar"_s, t && r && i && h && i->silah == String("AKM"), vformat("%s %s %s", t->silah, i->silah, h->silah));
	const Vector3 op = o->get_global_position();
	h->set_global_position(x->yerde(op.x + 14, op.z + 6, .1));
	h->hal = Esger::DUR;
	h->beden.yarala(BUD, V(0, .1, -.1), V(0, .1, .1), 900, .0057);
	h->yixil();
	const bool yarali = h->beden.sarinacaq_var();
	const double ax = h->beden.axin();
	for (int k = 0; k < 24; k++) {
		co_await gozle(.5);
		if (!h->beden.sarinacaq_var()) break;
	}
	yoxla("tibbçi yaralını tapıb sarıyır"_s, yarali && !h->beden.sarinacaq_var() && t->get_global_position().distance_to(h->get_global_position()) < 2.5, vformat("qanaxma %.2f -> %.2f l/dəq"_s, ax, h->beden.axin()));
	const Vector3 kp = oyun->kecid->get_global_position();
	o->set_global_position(x->yerde(kp.x - 330, kp.z, .1));
	r->set_global_position(x->yerde(o->get_global_position().x + 3, o->get_global_position().z, .1));
	r->hal = Esger::DUR;
	co_await gozle(.1);
	const double q1 = Reb::radio(oyun, o->goz());
	r->set_global_position(r->get_global_position() - V(60, 0, 0));
	const double q0 = Reb::radio(oyun, o->goz());
	yoxla("rabitəçi yaxında radio güclənir"_s, q1 > q0 + .1, vformat("%d%% -> %d%%", q0 * 100, q1 * 100));
	i->set_physics_process(false);
	o->set_physics_process(false);
	o->yuk_say = 0;
	o->set_global_position(V(20, 16.05, 1.6));
	fir_y(o, 0);
	o->meyl = 0;
	o->kam->set_rotation(Vector3());
	i->set_global_position(V(26, 16.1, 4));
	co_await gozle(.2);
	const int n = int(x->parcalar.size());
	oyun->yuk_qoy();
	o->set_global_position(V(20, 16.05, 30));
	co_await gozle(8.6);
	const int n1 = int(x->parcalar.size());
	yoxla("istehkamçının yükü hasarı deşir"_s, i->yuk_say == 2 && n1 < n, vformat("qalan yük %d, dağılan parça %d"_s, i->yuk_say, n - n1));
	bitdi();
}

/// Səslərin səviyyəsi və yamacda sürüşməmə
Gorev Sinaq::diger() {
	Array pis;
	for (const KeyValue<String, Ref<AudioStream>> &x : Ses::hamisi()) {
		Ref<AudioStreamWAV> w = x.value;
		const PackedByteArray d = w->get_data();
		double e = 0;
		int pk = 0;
		for (int64_t i = 0; i + 1 < d.size(); i += 2) {
			const int v = int16_t(uint16_t(d[i]) | uint16_t(d[i + 1]) << 8);
			e += double(v) * v;
			pk = std::max(pk, std::abs(v));
		}
		const double rms = std::sqrt(e / double(d.size() / 2));
		if (pk < 20000 || rms < 150 || rms > 26000) pis.push_back(vformat("%s pik %d rms %d", x.key, pk, rms));
	}
	yoxla(vformat("%d səs sintez olunub, səviyyələri normaldır"_s, int64_t(Ses::hamisi().size())), pis.is_empty(), Variant(pis).stringify());
	oyun->secim.deste = 0;
	co_await gozle(.2);
	oyun->basla();
	Oyuncu *o = oyun->oyuncu;
	for (Esger *e : oyun->esgerler) e->set_physics_process(false);
	double en = 0;
	for (int du = 0; du < 3; du++)
		for (int i = 0; i < 12; i++) {
			const double x = randf_range(-300, 300), z = randf_range(-400, 200);
			if (V2(x, z).distance_to(Xerite::BAZA) < 85) continue;
			o->durus = du;
			o->set_velocity(Vector3());
			o->set_global_position(oyun->xerite->yerde(x, z, .15));
			co_await gozle(.7);
			const Vector3 p = o->get_global_position();
			co_await gozle(.8);
			en = maxf(en, p.distance_to(o->get_global_position()));
		}
	yoxla("yamacda dayananda sürüşmür"_s, en < .05, vformat("ən çox %.2f m"_s, en));
	bitdi();
}

Gorev Sinaq::nisan() {
	co_await gozle(.2);
	oyun->basla();
	Oyuncu *o = oyun->oyuncu;
	dusmenler_dursun();
	co_await gozle(1);
	sican(MOUSE_BUTTON_RIGHT, true);
	co_await gozle(1.0);
	yaz(vformat("basılı: nisan=%s k=%s fov=%s tut=%d"_s, o->nisan, o->nisan_k, o->kam->get_fov(), int(Input::get_singleton()->get_mouse_mode())));
	Ref<InputEventMouseMotion> m = yeni<InputEventMouseMotion>();
	m->set_relative(V2(100, 0));
	const double r0 = o->get_rotation().y;
	Input::get_singleton()->parse_input_event(m);
	co_await gozle(.1);
	yaz(vformat("siçan 100 px: %s dərəcə"_s, rad_to_deg(o->get_rotation().y - r0)));
	sican(MOUSE_BUTTON_RIGHT, false);
	co_await gozle(.6);
	yaz(vformat("buraxıldı: k=%s"_s, o->nisan_k));
	get_tree()->quit();
}

/// Xəritənin rəqəmlə xülasəsi: relyef, ağaclar, dağılan parçalar, örtük nöqtələri və 20 000 görünüş xətti. Dəyişiklikdən sonra eyni qalmalıdır.
Gorev Sinaq::xerite_xulase() {
	co_await gozle(.2);
	Xerite *x = oyun->xerite;
	double sh = 0, sh2 = 0, sa = 0, so = 0;
	for (float v : x->h) {
		sh += v;
		sh2 += double(v) * v;
	}
	yaz(vformat("relyef: n=%d cem=%.3f kv=%.3f", int64_t(x->h.size()), sh, sh2));
	for (const Vector2 &a : x->agaclar) sa += a.x * 1.7 + a.y;
	yaz(vformat("agac: n=%d cem=%.3f", int64_t(x->agaclar.size()), sa));
	double sq = 0;
	for (const Vector3 &q : x->qayalar) sq += q.x * 1.7 + q.y + q.z * 3;
	yaz(vformat("qaya: n=%d cem=%.3f", int64_t(x->qayalar.size()), sq));
	Vector3 pm;
	for (const Xerite::Parca &p : x->parcalar) pm += p.b->get_global_position();
	yaz(vformat("parca: n=%d cem=%.2f %.2f %.2f", int64_t(x->parcalar.size()), pm.x, pm.y, pm.z));
	int no = 0;
	for (const KeyValue<Vector2i, std::vector<Xerite::Ortuk>> &k : x->ortuk_t)
		for (const Xerite::Ortuk &o : k.value) {
			no++;
			so += o.p.x * 1.7 + o.p.z + o.en;
		}
	yaz(vformat("ortuk: xana=%d n=%d cem=%.2f", int64_t(x->ortuk_t.size()), no, so));
	Ref<RandomNumberGenerator> r = yeni<RandomNumberGenerator>();
	r->set_seed(12345);
	int g1 = 0, g2 = 0, m1 = 0, m2 = 0;
	double uz = 0;
	for (int i = 0; i < 20000; i++) {
		const double ax = r->randf_range(-400, 400), az = r->randf_range(-400, 300), bx = r->randf_range(-90, 90), bz = r->randf_range(-130, 50), h = r->randf_range(.5, 1.7);
		const Vector3 a = x->yerde(ax, az, h), b = x->yerde(bx, bz, 1.6);
		const bool u = x->gorunur(a, b), v = x->gorus(a, b);
		g1 += u;
		g2 += v;
		const Vector3 c = x->yerde(ax + bx * .3, az + bz * .3, 1.2); // yaxın məsafə: meşənin içi
		m1 += x->gorunur(a, c);
		m2 += x->gorus(a, c);
		const Sua s = x->isin(a + V(0, 60, 0), a - V(0, 5, 0));
		uz += s ? s.position.y : 0.0;
	}
	yaz(vformat("gorunus: uzaq guelle=%d goz=%d, yaxin guelle=%d goz=%d, ustden=%.2f", g1, g2, m1, m2, uz));
	get_tree()->quit();
}

/// Duruşların rəqəmlə xülasəsi: göz, əl, çanaq və ayaqların orta yeri (idle yazıları təsadüfidir, ona görə 24 təkrarın ortası)
Gorev Sinaq::poza_xulase() {
	struct Hal { const char *ad; double durus, suret; bool nisan, hazir; };
	static const Hal HAL[] = { { "ayaq", 0, 0, false, false }, { "ayaq hazir", 0, 0, false, true }, { "ayaq nisan", 0, 0, true, true }, { "comel", 1, 0, false, false }, { "comel hazir", 1, 0, false, true },
		{ "comel nisan", 1, 0, true, true }, { "uzan nisan", 2, 0, true, true }, { "yeris", 0, 1.4, false, false }, { "qacis", 0, 4.4, false, true }, { "comel yeris", 1, 1.4, false, true } };
	static const Sumuk SUMUK[] = { S_BAS, S_EL, S_EL_R, S_CANAQ, S_AYAQ, S_AYAQ_R };
	co_await gozle(.2);
	for (const Hal &h : HAL) {
		Vector3 g, y[6];
		double nk = 0;
		const int n = 24;
		for (int i = 0; i < n; i++) {
			Esger *e = esger_qoy(1, "x", "AKM", V(-4, 16.0, 22), i);
			e->set_physics_process(false);
			e->set_velocity(V(0, 0, -h.suret));
			Govde *b = e->govde;
			b->durus = h.durus;
			for (int k = 0; k < 90; k++) {
				b->hazir = h.hazir;
				b->poza(h.suret, 0, h.nisan, 1.0 / 60);
				if (h.suret > 0) e->set_global_position(e->get_global_position() + V(0, 0, -h.suret / 60));
			}
			g += b->goz_y / n;
			nk += b->nk / n;
			for (int k = 0; k < 6; k++) y[k] += b->s.G(SUMUK[k]).origin / n;
			e->queue_free();
		}
		String t = vformat("%-12s goz %.3f %.3f %.3f nk %.2f |", h.ad, g.x, g.y, g.z, nk);
		for (const Vector3 &v : y) t += vformat(" %.2f,%.2f,%.2f", v.x, v.y, v.z);
		yaz(t);
		co_await gozle(.05);
	}
	get_tree()->quit();
}

/// Uzun döyüş: bot bazaya gedir, vuruşur, yaralanır. Oyunçu idarəsiz və ya yerində ilişib qalmamalıdır
Gorev Sinaq::donma(int toxum) {
	UtilityFunctions::seed(toxum);
	oyun->secim = { { 0, 2 }, toxum % 5, 0, toxum % 4, hava };
	co_await gozle(.2);
	oyun->basla();
	oyun->ates_icaze = true;
	Input *in = Input::get_singleton();
	auto duyme = [in](Key k, bool basili) {
		Ref<InputEventKey> e = yeni<InputEventKey>();
		e->set_physical_keycode(k);
		e->set_keycode(k);
		e->set_pressed(basili);
		in->parse_input_event(e);
	};
	double hus = 0, en_hus = 0, durub = 0, en_dur = 0, yan = 0;
	int64_t kec = us(), en_kadr = 0;
	int komandir = 1, i = 0;
	Oyuncu *o = oyun->oyuncu;
	bool gedir = false;
	Vector3 dur_yer;
	for (; i < 600 * 60 && oyun->hal == Esas::OYUN && ms() < 80000; i++) {
		co_await fizika_kadri(this);
		const int64_t u = us();
		if (i > 60) en_kadr = std::max(en_kadr, u - kec);
		kec = u;
		if (oyun->oyuncu != o) {
			o = oyun->oyuncu;
			komandir++;
		}
		hus = o->beden.hussuz && !o->beden.olu ? hus + 1 / 60.0 : 0;
		en_hus = maxf(en_hus, hus);
		Esger *h = nullptr;
		double ym = 160;
		if (i % 6 == 0) {
			for (Esger *e : oyun->dusmenler()) {
				const double m = e->get_global_position().distance_to(o->goz());
				if (e->doyuscu() && m < ym && oyun->xerite->gorunur(o->goz(), e->merkez())) {
					ym = m;
					h = e;
				}
			}
			const bool get = !h;
			if (get != gedir) {
				gedir = get;
				duyme(KEY_W, get);
			}
			if (h) {
				const Vector3 v = h->merkez() - o->goz();
				fir_y(o, std::atan2(-v.x, -v.z));
				o->meyl = std::atan2(v.y, xz(v).length());
			}
			o->nisan = h != nullptr;
			o->tetik = h && i % 60 < 24;
			if (o->slotlar[size_t(o->sl)].daraq.n == 0) o->doldur();
		}
		if (gedir) { // bazanın içində gəzir, ilişəndə yana dönür
			const Vector3 p = o->get_global_position(), hd = V(30 * std::sin(i * .0021), 0, -35 + 30 * std::cos(i * .0013));
			fir_y(o, std::atan2(p.x - hd.x, p.z - hd.z) + yan);
			o->meyl = 0;
		}
		if (gedir && !o->beden.hussuz && o->beden.ayaq > .5 && !o->beden.olu) {
			durub += 1 / 60.0;
			if (xz(o->get_global_position() - dur_yer).length() > .6) {
				dur_yer = o->get_global_position();
				durub = 0;
			}
			if (durub > 1.5 && i % 60 == 0) yan = randf_range(-PI, PI);
			else if (durub < 1 && i % 200 == 0) yan = 0;
			if (durub > 8 && i % 60 == 0) yaz(vformat("ilişib: %.1f,%.1f,%.1f yan %.1f duruş %d sürət %.2f"_s, dur_yer.x, dur_yer.y, dur_yer.z, yan, o->durus, xz(o->get_velocity()).length()));
			en_dur = maxf(en_dur, durub);
		} else {
			durub = 0;
		}
		if (i % 3600 == 3599) yaz(vformat("%3d s: düşmən %d, qan %.2f huşsuz %.0f s, komandir %d"_s, (i + 1) / 60, doyusen(), o->beden.qan, hus, komandir));
	}
	const Vector3 p = o->get_global_position();
	yaz(vformat("NƏTİCƏ: %s %d s, komandir %d, dəstə %d, qan %.2f, axın %.3f, yer (%.0f,%.0f)"_s, oyun->hal == Esas::BITDI ? "bitdi" : "davam edir", i / 60, komandir, toxum % 5, o->beden.qan, o->beden.axin(), p.x, p.z));
	yoxla("huşsuz qalma < 10 s"_s, en_hus < 10, vformat("%.1f s", en_hus));
	yoxla("yerində ilişmə < 15 s"_s, en_dur < 15, vformat("%.1f s", en_dur));
	yoxla("ən uzun kadr < 100 ms"_s, en_kadr < 100000, vformat("%.1f ms", en_kadr / 1000.0));
	bitdi();
}

/// Huşunu itirən komandir: idarə yoldaşa keçir, yoldaş qalmayıbsa missiya hesabatla bitir
/// Eyni pəncərədə hava-hava yenidən başlama: yağış → gecə → gündüz. Əvvəlkindən heç nə qalmamalıdır.
Gorev Sinaq::tekrar() {
	static int gedis = 0, sehvler = 0;
	static const int HAVA[] = { Hava::YAGIS, Hava::GECE, Hava::GUNDUZ };
	const int n = HAVA[gedis];
	oyun->secim = { { 0, 2 }, 2, 0, 0, n };
	co_await gozle(.2);
	yoxla(vformat("%d: plan otağında fon səsi yoxdur"_s, n), Ses::calinan_fon().is_empty(), String(", ").join(Ses::calinan_fon()));
	oyun->basla();
	co_await gozle(2);
	const Vector3 p = oyun->oyuncu->get_global_position() + V(6, 0, -14);
	oyun->tustu->partlayis(p, .3);
	oyun->tustu->perde(oyun->hava);
	co_await gozle(2);
	const PackedStringArray f = Ses::calinan_fon();
	yoxla(vformat("%d: fon səsləri havaya uyğundur"_s, n), f.has("fon_yagis") == (n == Hava::YAGIS) && f.has("fon_gece") == (n == Hava::GECE) && f.has("fon_kulek"), String(", ").join(f));
	yoxla(vformat("%d: temperatur havanınkıdır"_s, n), absf(Balistika::temperatur_c - Hava::NOV(n).temperatur) < .01, vformat("%.0f", Balistika::temperatur_c));
	const PackedStringArray arq = OS::get_singleton()->get_cmdline_user_args();
	if (arq.size() > 1) co_await cek(arq[1], vformat("tekrar_%d", gedis));
	sehvler += sehv;
	if (++gedis == 3) {
		sehv = sehvler;
		bitdi();
	} else oyun->yeniden();
}

/// Düşmən qalmayanda oyunçu REB-ə yönəldilir, aparat F ilə söndürülür və əməliyyat qələbə ilə bitir
Gorev Sinaq::reb() {
	oyun->secim = { { 0, 1 }, 1, 0, 0, hava };
	co_await gozle(.2);
	oyun->basla();
	dusmenler_dursun();
	co_await gozle(1);
	Oyuncu *o = oyun->oyuncu;
	yoxla("başda REB göstərilmir"_s, !oyun->reb_qalib());
	for (Esger *e : oyun->dusmenler()) e->beden.oldur("sınaq");
	co_await gozle(1.5);
	yoxla("düşmən qalmayanda REB-ə yönəldir"_s, oyun->reb_qalib() && oyun->meqsed.contains("REB"_s) && oyun->kesf.has(kimlik(oyun->kecid)) && oyun->hal == Esas::OYUN, oyun->meqsed);
	co_await bas(KEY_F, 3);
	yoxla("uzaqdan F söndürmür"_s, oyun->kecid->isleyir);
	const Vector3 r = oyun->kecid->get_global_position();
	o->set_global_position(oyun->xerite->yerde(r.x, r.z + 1.7, .1));
	fir_y(o, 0);
	co_await gozle(.5);
	const PackedStringArray arq = OS::get_singleton()->get_cmdline_user_args();
	if (arq.size() > 1) {
		co_await cek(arq[1], "reb");
		o->set_global_position(oyun->xerite->yerde(r.x + 22, r.z + 16, .1));
		fir_y(o, std::atan2(22.0, 16.0) + .15);
		co_await gozle(.5);
		co_await cek(arq[1], "reb_uzaq");
		o->set_global_position(oyun->xerite->yerde(r.x, r.z + 1.7, .1));
		fir_y(o, 0);
		co_await gozle(.5);
	}
	co_await bas(KEY_F, 1);
	yoxla("qısa basış söndürmür"_s, oyun->kecid->isleyir);
	co_await bas(KEY_F, 3);
	co_await gozle(1.5);
	yoxla("F saxlayanda sönür və qələbə olur"_s, !oyun->kecid->isleyir && oyun->hal == Esas::BITDI);
	bitdi();
}

/// Gecə vasitələri: cihazın taxılması, düşmənin cihazı, infraqırmızı lazerin iz qoyması, istilik kamerasından qayıdış, raket
Gorev Sinaq::gece() {
	oyun->secim = { { 0, 2 }, 3, 0, 0, Hava::GECE };
	co_await gozle(.2);
	oyun->basla();
	dusmenler_dursun();
	co_await gozle(1);
	Oyuncu *o = oyun->oyuncu;
	Gece *g = oyun->gece;
	Environment *e = oyun->xerite->duman_muhit.ptr();
	yoxla("gecə cihazı özü taxılır"_s, oyun->fx->aktiv() == Gece::GGC);
	Esger *var = nullptr, *yox = nullptr;
	int n = 0;
	for (Esger *d : oyun->dusmenler())
		if (g->cihazli(d)) {
			n++;
			var = d;
		} else yox = d;
	yoxla("cihazlı düşmən 4 nəfərdir"_s, n == 4, itos(n));
	const Vector3 p = o->merkez(), goz = p + V(0, 1, -80);
	auto gor = [&](Esger *b) { return oyun->hava->gorunme(b, goz, o, 80); };
	g->iq = Gece::SONUK;
	const double adi = gor(yox), cih = gor(var);
	g->iq = Gece::LAZER_ISIQ;
	yoxla("cihazlı düşmən qaranlıqda uzağı görür"_s, cih > adi * 3, vformat("%.2f, cihazsız %.2f"_s, cih, adi));
	yoxla("infraqırmızı işığı yalnız cihazlı görür"_s, gor(var) > cih * 1.3 && absf(gor(yox) - adi) < .001, vformat("%.2f, cihazsız %.2f"_s, gor(var), gor(yox)));
	const int ton = int(e->get_tonemapper());
	const double muh = e->get_ambient_light_energy();
	const bool hecm = e->is_volumetric_fog_enabled();
	co_await bas(KEY_J, .1);
	co_await gozle(.6);
	yoxla("J istilik kamerasını açır"_s, oyun->fx->aktiv() == Gece::ISTILIK && e->get_ambient_light_energy() > muh * 3 && oyun->dusmenler()[0]->govde->mesh->get_material_overlay().is_valid());
	co_await bas(KEY_J, .1);
	co_await gozle(.6);
	yoxla("istilikdən sonra işıq əvvəlki kimidir"_s, int(e->get_tonemapper()) == ton && absf(e->get_ambient_light_energy() - muh) < 1e-6 && e->is_volumetric_fog_enabled() == hecm && oyun->dusmenler()[0]->govde->mesh->get_material_overlay().is_null());
	yoxla("istilikdən gecə cihazına qayıdır"_s, oyun->fx->aktiv() == Gece::GGC);
	co_await bas(KEY_U, .1);
	yoxla("U infraqırmızı bloku dəyişir"_s, g->iq == Gece::SONUK);
	g->raket_at(p + V(0, 0, -60), p);
	co_await gozle(4);
	yoxla("raketin işığında adi göz də görür"_s, gor(yox) > adi * 3, vformat("%.2f"_s, gor(yox)));
	co_await gozle(34);
	yoxla("raket sönür"_s, g->raket_sayi() == 0 && absf(gor(yox) - adi) < .001);
	bitdi();
}

Gorev Sinaq::hussuz() {
	oyun->secim = { { 0, 2 }, 2, 0, 0, hava };
	co_await gozle(.2);
	oyun->basla();
	dusmenler_dursun();
	co_await gozle(1);
	Oyuncu *o = oyun->oyuncu;
	const String kim = oyun->deste_doyuscu().front()->ad;
	o->beden.yarala(BALDIR, V(-.05, 0, 0), V(.05, 0, 0), 300, .0057, 1);
	o->beden.sari(o->beden.yaralar[0]);
	o->beden.qan = 2.85; // sarınıb: qan itkisindən ölmür, huşu da qayıtmır
	co_await gozle(2);
	const PackedStringArray arq = OS::get_singleton()->get_cmdline_user_args();
	if (arq.size() > 1) co_await cek(arq[1], "hussuz_1");
	yoxla("əvvəlcə bildiriş görünür"_s, oyun->oyuncu == o && o->beden.hussuz);
	co_await gozle(3);
	o = oyun->oyuncu;
	yoxla("idarə yoldaşa keçir"_s, o->ad == kim && !o->beden.hussuz && o->idare && o->kam->is_current() && oyun->hal == Esas::OYUN, o->ad);
	const Vector3 a = o->get_global_position();
	co_await bas(KEY_W, 1.5);
	yoxla("yeni komandir yeriyir"_s, xz(o->get_global_position() - a).length() > .8, vformat("%.1f m", xz(o->get_global_position() - a).length()));
	for (Esger *e : oyun->deste_doyuscu()) e->beden.hussuz = true;
	o->beden.hussuz = true;
	co_await gozle(5);
	RichTextLabel *l = oyun->son ? Object::cast_to<RichTextLabel>(oyun->son->get_child(0)) : nullptr;
	const String h = l ? l->get_text() : String();
	yoxla("yoldaş qalmayanda missiya bitir"_s, oyun->hal == Esas::BITDI && h.contains("0 həlak"_s), h.get_slice("\n", 3));
	if (arq.size() > 1) co_await cek(arq[1], "hussuz_2");
	bitdi();
}
