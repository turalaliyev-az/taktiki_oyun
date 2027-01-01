#include "esas.h"

#include "ayar.h"
#include "dron.h"
#include "ekran_fx.h"
#include "esger.h"
#include "gece.h"
#include "gulle_sistemi.h"
#include "hava.h"
#include "hud.h"
#include "manee.h"
#include "oyuncu.h"
#include "plan.h"
#include "reb.h"
#include "ses.h"
#include "sinaq.h"
#include "topcu.h"
#include "tustu.h"
#include "xerite.h"
#include "xerite_ekran.h"

#include <godot_cpp/classes/display_server.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/input.hpp>
#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/performance.hpp>
#include <godot_cpp/classes/random_number_generator.hpp>
#include <godot_cpp/classes/rich_text_label.hpp>
#include <godot_cpp/classes/time.hpp>
#include <godot_cpp/classes/viewport.hpp>

#include <algorithm>

// ---------- cədvəllər ----------
const Esas::Giris &Esas::GIRIS(int i) {
	static const std::vector<Giris> *t = new std::vector<Giris>{
		{ "Sahil (qayıqla)"_s, V2(30, 292), "Cənubdan gecə qayığı ilə. Yol açıqdır, amma darvazaya ən qısa xətt."_s },
		{ "Qərb təpəsi"_s, V2(-262, -205), "Hündürlük, bazanın içi görünür. Snayper və müşahidə üçün."_s },
		{ "Şərq meşəsi"_s, V2(285, -75), "Ağacların arxasından şərq darvazasına."_s },
		{ "Şimal yamacı"_s, V2(20, -335), "Kiçik şimal keçidinə, kazarmanın arxasına."_s },
	};
	return (*t)[size_t(i)];
}
const String &Esas::DESTE(int i) {
	static const std::vector<String> *t = new std::vector<String>{ "Rəşad"_s, "Elvin"_s, "Murad"_s, "Kənan"_s };
	return (*t)[size_t(i)];
}
const Esas::Rol &Esas::ROL(int i) {
	static const std::vector<Rol> *t = new std::vector<Rol>{
		{ "Hücumçu"_s, "M4A1"_s, "Yaxın döyüş və sürətli irəliləyiş."_s },
		{ "Nişançı"_s, "M110"_s, "Dəstəni 300-600 m-dən dəqiq atəşlə qoruyur."_s },
		{ "Snayper"_s, "AWM"_s, "Uzaq qüllələri götürür. Ağır və yavaşdır, yaxın döyüşə yaramır."_s },
		{ "Tibbçi"_s, "M4A1"_s, "Yaralıların yanına gedir, qanaxmanı saxlayır və onları ayağa qaldırır."_s },
		{ "Rabitəçi"_s, "M4A1"_s, "İstiqamətli antenası maneəni 10 dB zəiflədir. 15 m yaxınında olanda topçu çağırışı daha etibarlıdır."_s },
		{ "İstehkamçı"_s, "AKM"_s, "Üç əlavə partlayıcı yük daşıyır. 15 m yaxınında olanda ondan istifadə edirsiniz."_s },
	};
	return (*t)[size_t(i)];
}

namespace {
bool var(const std::vector<int> &v, int x) { return std::find(v.begin(), v.end(), x) != v.end(); }
void sican_rejimi(bool azad) { Input::get_singleton()->set_mouse_mode(azad ? Input::MOUSE_MODE_VISIBLE : Input::MOUSE_MODE_CAPTURED); }
} // namespace

// ---------- qurulma ----------
void Esas::_ready() {
	UtilityFunctions::randomize();
	const double istiq = randf() * TAU, guc = randf_range(1.5, 6.0);
	Balistika::kulek = V_SAG.rotated(V_UST, real_t(istiq)) * guc;
	Balistika::temperatur_c = 18;
	xerite = dugum_yarat<Xerite>(this);
	xerite->qur();
	Hava::yarat(this);
	Gece::yarat(this);
	Ses::fon_sus(); // Ses avtomatik yüklənir, əvvəlki əməliyyatdan qalan yağış səsi plan otağında eşidilməsin
	xerite->dam_dagildi = [this](const Rect2 &r) { // cisimlər kadrın sonunda silinir
		sonra(this, .1, false, [this, r]() { hava->dam_yenile(r); });
	};
	gulleler = memnew(GulleSistemi);
	gulleler->oyun = this;
	add_child(gulleler);
	tustu = memnew(Tustu);
	tustu->oyun = this;
	add_child(tustu);
	topcu = memnew(Topcu);
	topcu->oyun = this;
	add_child(topcu);
	kecid = memnew(ManeeStansiyasi);
	kecid->oyun = this;
	kecid->set_position(V(-26, Xerite::BAZA_Y, -20));
	add_child(kecid);
	kecid->sondu = [this]() {
		mesaj("Qərargah"_s, "Maneə kəsildi, rabitə bərpa olundu."_s);
		yoxla();
	};
	gulleler->deydi = [this](Canli *s, Canli *k, double m) {
		if (s && s->teref == 0 && s != static_cast<Canli *>(oyuncu) && k->teref == 1 && k->beden.olu) mesaj(s->ad, vformat("Hədəf vuruldu, %d m."_s, m));
	};
	fx = EkranFx::yarat(this);
	add_child(fx);
	ui = dugum_yarat<CanvasLayer>(this);
	dusmen_yarat();
	qur();
}

/// Fizika hazır olandan sonrakı qurulma: örtüklər, peyk şəkli, plan otağı
Gorev Esas::qur() {
	for (int i = 0; i < 2; i++) co_await fizika_kadri(this);
	xerite->ortukleri_tap();
	if (DisplayServer::get_singleton()->get_name() != String("headless")) co_await xerite->peyk_cek();
	if (OS::get_singleton()->get_cmdline_user_args().is_empty()) secim.hava = Hava::SEHER;
	kesfiyyat();
	Camera3D *c = memnew(Camera3D);
	c->set_name("plan_kam");
	c->set_position(V(0, 60, 80));
	c->set_rotation(V(deg_to_rad(-30), 0, 0));
	add_child(c);
	c->set_current(true);
	plan = PlanOtagi::yarat(this, c);
	ui->add_child(plan);
	if (OS::get_singleton()->get_cmdline_user_args().size() > 0) add_child(Sinaq::yarat(this));
}

String Esas::kulek_adi() {
	static const char *const AD[8] = { "şimaldan", "şimal-şərqdən", "şərqdən", "cənub-şərqdən", "cənubdan", "cənub-qərbdən", "qərbdən", "şimal-qərbdən" };
	const double a = fposmod(rad_to_deg(std::atan2(-Balistika::kulek.x, Balistika::kulek.z)), 360);
	return String::utf8(AD[roundi(a / 45) % 8]);
}

// ---------- qüvvələr ----------
void Esas::dusmen(const Vector3 &p, double yaw, const std::vector<Vector2> &marsrut, bool sabit, bool dolan, const char *silah) {
	Esger *e = Esger::yarat(this, 1, vformat("Düşmən %d"_s, int64_t(esgerler.size() + 1)), silah);
	e->sira = int(esgerler.size());
	e->baxis = yaw;
	e->sabit = sabit;
	e->rol = dolan ? Esger::ROL_DOLAN : Esger::ORTUK;
	for (const Vector2 &x : marsrut) e->marsrut.push_back(xerite->yerde(x.x, x.y));
	add_child(e);
	e->set_global_position(p);
	fir_y(e, yaw);
	e->set_physics_process(false);
	esgerler.push_back(e);
}

void Esas::dusmen_yarat() {
	auto y = [this](double x, double z) { return xerite->yerde(x, z, .05); };
	const double Y = Xerite::BAZA_Y + 4.6;
	dusmen(V(-45, Y, -5), 2.6, {}, true, false, "Mosin");
	dusmen(V(45, Y, -75), -.8, {}, true, false, "Mosin");
	dusmen(y(-7, -7), PI);
	dusmen(y(8, -7), PI);
	dusmen(y(40, -47), -PI * .5);
	dusmen(y(-30, -10), 0, { V2(-30, -10), V2(30, -6), V2(34, -34), V2(-4, -38) });
	dusmen(y(-28, -12), 0, { V2(-28, -12), V2(28, -8), V2(36, -36), V2(-6, -40) });
	dusmen(y(60, 10), 0, { V2(60, 10), V2(-60, 10), V2(-60, -92), V2(60, -92) }, false, true);
	dusmen(y(62, 12), 0, { V2(62, 12), V2(-62, 12), V2(-62, -94), V2(62, -94) }, false, true);
	dusmen(y(-31, -60), PI);
	dusmen(y(-21, -62), PI * .5, {}, false, true);
	dusmen(y(-20, -57), 0);
	dusmen(y(18, -66), PI);
	dusmen(y(24, -65), PI, {}, false, true);
	dusmen(y(29, -67), 0, {}, false, true);
	dusmen(y(-34, -22), -PI * .5);
	ilk_say = int(esgerler.size());
}

std::vector<Esger *> Esas::dusmenler() const {
	std::vector<Esger *> a;
	for (Esger *e : esgerler)
		if (e->teref == 1) a.push_back(e);
	return a;
}
std::vector<Canli *> Esas::bizimkiler() const {
	std::vector<Canli *> a;
	if (oyuncu) a.push_back(oyuncu);
	for (Esger *e : esgerler)
		if (e->teref == 0) a.push_back(e);
	return a;
}
std::vector<Canli *> Esas::dusmen_hedefleri() const {
	std::vector<Canli *> a = bizimkiler();
	if (dron) a.push_back(dron);
	return a;
}
std::vector<Canli *> Esas::canlilar() const {
	std::vector<Canli *> a;
	for (Esger *e : esgerler)
		if (!e->beden.olu) a.push_back(e);
	if (oyuncu && !oyuncu->beden.olu) a.push_back(oyuncu);
	return a;
}
std::vector<Esger *> Esas::deste_doyuscu() const {
	std::vector<Esger *> a;
	for (Esger *e : esgerler)
		if (e->teref == 0 && e->doyuscu()) a.push_back(e);
	return a;
}

// ---------- plan ----------
void Esas::kesfiyyat() {
	kesf.clear();
	Ref<RandomNumberGenerator> r = yeni<RandomNumberGenerator>();
	r->set_seed(41);
	const bool peyk = var(secim.kesf, PEYK), dr = var(secim.kesf, DRON), radio = var(secim.kesf, RADIO);
	for (Esger *e : dusmenler()) {
		const double a = r->randf(), x = r->randfn(), z = r->randfn();
		const Vector3 p = e->get_global_position(), sapma = V(x, 0, z);
		const bool icerde = bool(xerite->isin(p + V(0, 2.0, 0), p + V(0, 30, 0)));
		Kesf k;
		if (dr && !icerde && a < .85) {
			k.p = p;
			k.r = 2.0;
		} else if (peyk && !icerde && a < .55) {
			k.p = p + sapma * 8;
			k.r = 15.0;
		} else if (radio && e->sira % 3 == 0) {
			k.p = p + sapma * 13;
			k.r = 26.0;
			k.ad = "radio";
		} else {
			continue;
		}
		kesf[e->id()] = k;
	}
	if (radio) {
		Kesf k;
		k.p = kecid->get_global_position() + V(4, 0, -3);
		k.r = 9.0;
		k.ad = "REB";
		k.esger = false;
		kesf[kimlik(kecid)] = k;
	}
}

std::vector<Vector2> Esas::plan_yolu(int i) const {
	static const double SON[GIRIS_SAY][2] = { { 0, 6 }, { -56, -40 }, { 56, -47 }, { -34, -86 } };
	const Vector2 b = V2(SON[i][0], SON[i][1]), a = GIRIS(i).p;
	const int n = int(a.distance_to(b) / 12);
	std::vector<Vector2> out;
	for (int j = 0; j <= n; j++) out.push_back(a.lerp(b, real_t(double(j) / n)));
	return out;
}

Esas::Risk Esas::risk_hesabla(int i) {
	if (i < 0) i = secim.giris;
	const std::vector<Vector2> y = plan_yolu(i);
	double ac = 0, ag = 0;
	yol_aciq.clear();
	const Hava::Hal &hv = Hava::NOV(secim.hava); // qaranlıqda və dumanda düşmən yaxını görür
	const double uzaq = 330.0 * minf(1.0, std::sqrt(hv.isiq) * (hv.gorus < 2000 ? .75 : 1.0));
	for (const Vector2 &p : y) {
		const Vector3 q = xerite->yerde(p.x, p.y, 1.2);
		int g = 0;
		for (const KeyValue<uint64_t, Kesf> &k : kesf)
			if (k.value.esger && k.value.p.distance_to(q) < uzaq && xerite->gorunur(k.value.p + V(0, 1.7, 0), q)) g++;
		yol_aciq.push_back(g > 0);
		ac += g > 0 ? 1.0 : 0.0;
		ag += minf(g, 3) / 3.0;
	}
	int say = 0;
	for (const KeyValue<uint64_t, Kesf> &k : kesf) say += k.value.esger;
	const double bilinmeyen = 1.0 - double(say) / ilk_say, n = double(y.size());
	return { ac / n, GIRIS(i).p.distance_to(y.back()), say, clampf(ag / n * .55 + bilinmeyen * .35 + .28 - secim.deste * .06, 0, 1) };
}

String Esas::muzakire() {
	int en = 0;
	double er = 9.0;
	for (int i = 0; i < GIRIS_SAY; i++) {
		const double a = risk_hesabla(i).aciq;
		if (a < er) {
			er = a;
			en = i;
		}
	}
	risk_hesabla(); // yol_aciq seçilmiş yola qayıtsın
	String t = "[b]Kəşfiyyatçı:[/b] "_s;
	t += en != secim.giris ? vformat("Ən az görünən yol: %s (%d%% açıq). "_s, GIRIS(en).ad, er * 100) : "Seçdiyiniz yol ən az görünəndir. "_s;
	if (var(secim.kesf, DRON)) t += "Dron uçuşundan sonra baza ayıq ola bilər. "_s;
	t += "\n[b]Rabitəçi:[/b] "_s;
	t += var(secim.kesf, RADIO) ? "REB stansiyası bunkerin yanındadır. "_s : "REB stansiyasının yerini bilmirik, radio kəşfiyyat lazımdır. "_s;
	int d = 0;
	while (d < 1200 && Reb::radio(this, kecid->get_global_position() + V(d, 0, 0)) < .5) d += 25;
	t += vformat("O işlədikcə %d m-dən yaxında topçu çağırmaq alınmaya bilər, atəşi uzaqdan verin."_s, d);
	const Hava::Hal &hv = Hava::NOV(secim.hava);
	if (secim.hava == Hava::GECE) t += "\n[b]Komandir:[/b] Gecə düşmən lampa və fənər işığından kənarda bizi zəif görür. Lampaları söndürün. Bir neçə düşməndə gecə cihazı var, onlar infraqırmızı lazerimizi (U) də görür."_s;
	else if (hv.yagis > 0) t += "\n[b]Komandir:[/b] Leysan səsimizi batırır, yaxına getmək olar. Külək güclənəcək."_s;
	else if (hv.gorus < 2000) t += "\n[b]Komandir:[/b] Dumanda uzaqdan atəş çətindir, yaxınlaşmaq asandır."_s;
	const String &s = SilahModel::esas()[size_t(secim.silah)];
	t += "\n[b]Atıcı:[/b] "_s;
	if (s == String("AWM")) t += "Snayperlə yaxın döyüşə girməyin, 300-600 m-dən qüllələri götürün."_s;
	else if (s == String("M110")) t += "M110 qüllələrə yaxşıdır, içəridə çətin olacaq."_s;
	else t += "Kazarma taxtadır, güllə divardan keçir. Qərargahın 25 sm kərpicindən isə heç bir gülləmiz keçmir, pəncərə, qapı və ya partlayıcı yük lazımdır."_s;
	return t;
}

// ---------- əməliyyat ----------
void Esas::basla() {
	if (hal != PLAN) return;
	hal = OYUN;
	plan->queue_free();
	plan = nullptr;
	basladi = vaxt;
	hava->tetbiq(secim.hava);
	Ayar::tetbiq(this);
	Tustu::hazirla();
	if (secim.hava == Hava::GECE) fx->cihaz_qoy(Gece::GGC);
	Esger::son_q = -99.0; // statikdir: əvvəlki əməliyyatın vaxtı qalmasın
	const Vector2 g = GIRIS(secim.giris).p;
	const Vector3 p = xerite->yerde(g.x, g.y, .1);
	const double yaw = std::atan2(p.x - Xerite::BAZA.x, p.z - Xerite::BAZA.y);
	oyuncu = Oyuncu::yarat(this, SilahModel::esas()[size_t(secim.silah)]);
	add_child(oyuncu);
	oyuncu->set_global_position(p);
	fir_y(oyuncu, yaw);
	for (int i = 0; i < secim.deste; i++) {
		static const double YAN[DESTE_SAY] = { -4, 4, -7, 7 };
		const int r = rollar[size_t(i)];
		Esger *e = Esger::yarat(this, 0, DESTE(i), ROL(r).silah, i + 1);
		e->vezife = r;
		e->yuk_say = r == ISTEHKAMCI ? 3 : 0;
		e->sira = i;
		e->hal = Esger::IZLE;
		add_child(e);
		const Vector3 f = Basis(V_UST, real_t(yaw)) * V(YAN[i], 0, 4 + i);
		e->set_global_position(xerite->yerde(p.x + f.x, p.z + f.z, .1));
		e->baxis = yaw;
		esgerler.push_back(e);
	}
	const bool dr = var(secim.kesf, DRON);
	for (Esger *e : dusmenler()) {
		e->set_physics_process(true);
		if (dr && e->hal == Esger::NOVBE && randf() < .3) e->gorme[oyuncu->id()] = .4;
	}
	hud = Hud::yarat(this);
	ui->add_child(hud);
	xe = XeriteEkran::yarat(this);
	ui->add_child(xe);
	xe->set_visible(false);
	xe->secildi = [this](const Vector2 &q) {
		isare = xerite->yerde(q.x, q.y);
		Ses::ui("klik", -14);
	};
	fasile = memnew(Label);
	fasile->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
	fasile->set_vertical_alignment(VERTICAL_ALIGNMENT_CENTER);
	fasile->add_theme_font_size_override(SN("font_size"), 26);
	fasile->set_anchors_and_offsets_preset(Control::PRESET_FULL_RECT);
	fasile->set_visible(false);
	ui->add_child(fasile);
	set_process_mode(PROCESS_MODE_ALWAYS);
	for (Node *n : std::initializer_list<Node *>{ xerite, hava, tustu, gulleler, topcu, kecid, oyuncu }) n->set_process_mode(PROCESS_MODE_PAUSABLE);
	for (Esger *e : esgerler) e->set_process_mode(PROCESS_MODE_PAUSABLE);
	oyuncu->kam->set_current(true);
	sican_rejimi(false);
	mesaj("Qərargah"_s, "Əməliyyat başladı. Atəş açana qədər dəstə susur (9: icazə ver)."_s);
	if (hava->nov == Hava::GECE) mesaj("Avadanlıq"_s, "Gecə görmə cihazı taxılıdır. K çıxar, J istilik kamerası, U infraqırmızı lazer və işıq."_s);
	yoxla();
}

void Esas::mesaj(const String &kim, const String &metn) {
	if (!hud) return;
	hud->mesaj(kim, metn);
	Ses::ui("radio", -22);
}

/// Oyunçunun oyununda hər 10 saniyədən bir jurnala qısa vəziyyət (sınaqlarda yox): yavaşlama və ilişmə sonradan tapılsın
void Esas::hal_yaz() {
	if (vaxt < hal_t || (!OS::get_singleton()->get_cmdline_user_args().is_empty() && !OS::get_singleton()->has_environment("HAL_YAZ"))) return;
	hal_t = vaxt + 10;
	int sag = 0, doyus = 0, qabil = 0;
	for (const Esger *e : esgerler)
		if (e->teref == 1 && !e->beden.olu) {
			sag++;
			doyus += e->hal == Esger::DOYUS;
			qabil += const_cast<Esger *>(e)->doyuscu();
		}
	int yara = 0;
	for (const Yara &y : oyuncu->beden.yaralar) yara += !y.sarildi;
	const Vector3 p = oyuncu->get_global_position();
	UtilityFunctions::print(vformat("HAL %.0f s: FPS %d, ən uzun kadr %d ms, %s, qrafika %d, cihaz %d, düşmən %d (döyüşə yararlı %d, döyüşdə %d), qan %.1f, yer (%.0f, %.0f), video yaddaş %d MB, REB %s, sarınmamış yara %d"_s, vaxt, int64_t(Engine::get_singleton()->get_frames_per_second()), en_kadr, hava->hal().ad, Ayar::keyfiyyet(), fx->aktiv(), sag, qabil, doyus, oyuncu->beden.qan, p.x, p.z,
			int64_t(Performance::get_singleton()->get_monitor(Performance::RENDER_VIDEO_MEM_USED) / 1048576.0), kecid->isleyir ? "işləyir"_s : "sönüb"_s, yara));
	en_kadr = 0;
}

void Esas::_physics_process(double dt) {
	// Əsl donma olsa jurnalda izi qalsın (user://logs)
	const int64_t indi = int64_t(Time::get_singleton()->get_ticks_msec());
	if (son_kadr && indi - son_kadr > 500 && vaxt > 1)
		UtilityFunctions::print(vformat("DONMA: %d ms, oyun vaxtı %.1f s, fasilə %s, xəritə %s, dron %s, uçan mərmi %d"_s, indi - son_kadr, vaxt, get_tree()->is_paused(), xe && xe->is_visible(), dron_baxis, int64_t(topcu->ucusda.size())));
	if (son_kadr) en_kadr = std::max(en_kadr, indi - son_kadr);
	son_kadr = indi;
	if (get_tree()->is_paused()) return;
	vaxt += dt;
	if (hal != OYUN) return;
	hal_yaz();
	yoxla_t -= dt;
	if (yoxla_t <= 0) {
		yoxla_t = 1.0;
		yoxla();
	}
	// REB aparatını əl ilə söndürmək
	reb_t = reb_yaxin() && oyuncu->idare && Input::get_singleton()->is_physical_key_pressed(KEY_F) ? reb_t + dt : 0.0;
	if (reb_t >= REB_SAN) {
		reb_t = 0;
		Ses::ui("klik", -4, .7);
		kecid->son();
	}
	pelenq_t -= dt;
	if (pelenq_t <= 0) {
		pelenq_t = 2.5;
		olculer.erase(std::remove_if(olculer.begin(), olculer.end(), [this](const Olcu &o) { return vaxt - o.t > 5; }), olculer.end());
		if (kecid->isleyir && pelenq_rejim) olc(kecid->get_global_position(), true);
	}
	// huşu özü qayıtmır: idarə yoldaşa keçməsə, oyunçu qara ekranda ilişib qalır
	hussuz_t = oyuncu->beden.hussuz ? hussuz_t + dt : 0.0;
	if (hal == OYUN && (oyuncu->beden.olu || hussuz_t > HUSSUZ_GOZLE)) evez();
}

void Esas::_unhandled_input(const Ref<InputEvent> &ev) {
	Ref<InputEventKey> e = ev;
	if (e.is_null() || !e->is_pressed() || e->is_echo()) return;
	const Key k = e->get_physical_keycode();
	if (k == KEY_F11) {
		DisplayServer *d = DisplayServer::get_singleton();
		d->window_set_mode(d->window_get_mode() == DisplayServer::WINDOW_MODE_FULLSCREEN ? DisplayServer::WINDOW_MODE_WINDOWED : DisplayServer::WINDOW_MODE_FULLSCREEN);
	}
	if (hal == BITDI && (k == KEY_ENTER || k == KEY_SPACE)) yeniden();
	if (hal != OYUN) return;
	if (get_tree()->is_paused()) {
		if (k == KEY_ESCAPE) fasile_ver(false);
		else if (k == KEY_Q) get_tree()->quit();
		else if (k == KEY_Y) yeniden();
		else if (k >= KEY_1 && k <= KEY_3) {
			Ayar::sec(int(k) - KEY_1, this);
			fasile_ver(true);
		}
		return;
	}
	switch (k) {
		case KEY_ESCAPE:
			if (xe->is_visible()) xerite_ac(false);
			else fasile_ver(true);
			break;
		case KEY_M:
		case KEY_TAB: xerite_ac(!xe->is_visible()); break;
		case KEY_F1: hud->komek = !hud->komek; break;
		case KEY_T: topcu_cagir(); break;
		case KEY_V: dron_rejimi(!dron_baxis); break;
		case KEY_G:
			if (dron && dron_baxis) {
				dron->evde = true;
				dron_rejimi(false);
			}
			break;
		case KEY_N:
			pelenq_rejim = !pelenq_rejim;
			pelenq_t = 0;
			break;
		case KEY_4:
			if (!dron_baxis) yuk_qoy();
			break;
		case KEY_K:
			if (!dron_baxis) fx->cihaz_deyis(Gece::GGC);
			break;
		case KEY_J: fx->cihaz_deyis(Gece::ISTILIK); break;
		case KEY_U:
			if (!dron_baxis) gece->iq_deyis();
			break;
		case KEY_5: emr(IZLE); break;
		case KEY_6: emr(DUR); break;
		case KEY_7: emr(GET); break;
		case KEY_8: emr(BASDIR); break;
		case KEY_9:
			ates_icaze = !ates_icaze;
			mesaj("Komandir", ates_icaze ? "Atəş sərbəstdir."_s : "Atəşi saxla."_s);
			break;
		default: break;
	}
}

void Esas::fasile_ver(bool x) {
	if (x != get_tree()->is_paused() && OS::get_singleton()->get_cmdline_user_args().is_empty()) UtilityFunctions::print(vformat("FASİLƏ %.0f s: %s"_s, vaxt, x ? "başladı"_s : "bitdi"_s));
	get_tree()->set_pause(x);
	fasile->set_visible(x);
	static const char *const AD[] = { "aşağı", "orta", "yüksək" };
	fasile->set_text(vformat("FASİLƏ\nEsc davam, Q çıxış, Y yenidən plan\nQrafika: 1 aşağı, 2 orta, 3 yüksək (indi %s)"_s, String::utf8(AD[Ayar::keyfiyyet()])));
	sican_rejimi(x);
}
void Esas::yeniden() {
	get_tree()->set_pause(false);
	sican_rejimi(true);
	get_tree()->reload_current_scene();
}
void Esas::xerite_ac(bool x) {
	xe->set_visible(x);
	oyuncu->idare = !x && !dron_baxis;
	oyuncu->nisan = false;
	oyuncu->nisan_qal = false;
	oyuncu->tetik = false;
	sican_rejimi(x);
	if (!x) return;
	const Vector2 e = get_viewport()->get_visible_rect().size, o = V2(minf(e.x - 60, 1100), e.y - 50);
	xe->set_size(o);
	xe->set_position((e - o) * .5);
	xe->olcek = o.y / 620.0;
	xe->merkez = xz(oyuncu->get_global_position()).lerp(Xerite::BAZA, .5);
}

Esger *Esas::yaxin_rol(int rol, const Vector3 &p) const {
	for (Esger *e : esgerler)
		if (e->teref == 0 && e->vezife == rol && e->doyuscu() && e->get_global_position().distance_to(p) < 15) return e;
	return nullptr;
}
double Esas::rabite_db(const Vector3 &p) const {
	if (hal == PLAN) return std::find(rollar.begin(), rollar.begin() + secim.deste, int(RABITECI)) != rollar.begin() + secim.deste ? 10.0 : 0.0;
	return yaxin_rol(RABITECI, p) ? 10.0 : 0.0;
}

Vector3 Esas::baxilan() const {
	const Vector3 a = oyuncu->kam->get_global_position();
	const Sua h = xerite->isin(a, a - sutun(oyuncu->kam->get_global_basis(), 2) * 2500);
	return h ? h.position : V_SONSUZ;
}

void Esas::emr(Emr x) {
	const Vector3 p = baxilan();
	const std::vector<Esger *> d = deste_doyuscu();
	if (d.empty()) return;
	if ((x == GET || x == BASDIR) && p == V_SONSUZ) return;
	for (int i = 0; i < int(d.size()); i++) {
		Esger *e = d[size_t(i)];
		switch (x) {
			case IZLE:
			case DUR:
				e->hal = x == IZLE ? Esger::IZLE : Esger::DUR;
				e->basdir_t = 0;
				break;
			case GET:
				e->hal = Esger::GET;
				e->emr_yer = p + V((i % 2) * 2.4 - 1.2, 0, (i / 2) * 2.4 - 1.2);
				e->yol_hedef = V_SONSUZ;
				break;
			case BASDIR:
				e->basdir_yer = p + V(0, .4, 0);
				e->basdir_t = 8;
				ates_icaze = true;
				break;
		}
	}
	static const char *const SOZ[4] = { "Arxamca!", "Mövqe tut!", "Göstərdiyim yerə!", "Ora basdırma atəşi!" };
	mesaj("Komandir", String::utf8(SOZ[x]));
	mesaj(d[0]->ad, "Oldu.");
}

void Esas::yuk_qoy() {
	Esger *ist = yaxin_rol(ISTEHKAMCI, oyuncu->get_global_position());
	if (ist && ist->yuk_say <= 0) ist = nullptr;
	if (oyuncu->yuk_say <= 0 && !ist) {
		mesaj("Komandir", "Partlayıcı yük qalmayıb."_s);
		return;
	}
	const Vector3 a = oyuncu->kam->get_global_position();
	const Sua h = xerite->isin(a, a - sutun(oyuncu->kam->get_global_basis(), 2) * 2.6);
	if (!h) {
		mesaj("Komandir", "Yük üçün divara və ya aparata yaxınlaşın."_s);
		return;
	}
	if (ist) ist->yuk_say--;
	else oyuncu->yuk_say--;
	mesaj("Komandir", "Yük qoyuldu, 8 saniyə!"_s);
	Ses::ui("klik", -6);
	MeshInstance3D *m = gorunen_cisim(this, qutu_mesh(V(.2, .12, .08)), xerite->material("qum"));
	m->set_global_position(h.position + h.normal * .05);
	const Vector3 p = h.position + h.normal * .25;
	sonra(this, 8, false, [this, m, p]() {
		m->queue_free();
		topcu->partlat(p, 1.2, 0);
	});
}

// ---------- topçu, dron, radio ----------
void Esas::topcu_cagir() {
	const String BAT = "Batareya";
	Vector3 p = isare;
	enum { XERITE, DRON_, LAZER } menbe = XERITE;
	if (dron_baxis && dron && dron->keyf > .15) {
		p = dron->nisan_p;
		menbe = DRON_;
	} else if (oyuncu->lazer_p != V_SONSUZ) {
		p = oyuncu->lazer_p;
		menbe = LAZER;
	}
	if (p == V_SONSUZ) return mesaj(BAT, "Koordinat yoxdur. Lazer (L), dron və ya xəritə (M) ilə hədəf verin."_s);
	if (top_qalan <= 0) return mesaj(BAT, "Mərmi limiti bitib."_s);
	if (!topcu->ucusda.empty()) return mesaj(BAT, "Mərmilər yoldadır, gözləyin."_s);
	bizi_esit();
	if (randf() > Reb::radio(this, oyuncu->goz()) * 1.6) {
		mesaj("Qərargah"_s, "...kh... təkrar edin... kh..."_s);
		Ses::ui("kuy", -12);
		return;
	}
	for (Canli *d : bizimkiler()) {
		const double m = d->yer().distance_to(p);
		if (m < 130) return mesaj(BAT, vformat("RƏDD: hədəf bizimkilərə %d m-dir. Ən az 130 m."_s, m));
	}
	if (menbe != XERITE) {
		const double x = randfn(0, 1.5), z = randfn(0, 1.5);
		p += V(x, 0, z);
	}
	isare = p;
	top_qalan--;
	const double t = topcu->ates_ac(p, 6);
	mesaj(BAT, vformat("%s, 6 mərmi, uçuş %d saniyə. (%s)"_s, Xerite::koordinat(p), t, menbe == XERITE ? "xəritə"_s : (menbe == DRON_ ? "dron"_s : "lazer"_s)));
	sonra(this, t - 5, false, [this, BAT]() { mesaj(BAT, "5 saniyə, sığının!"_s); });
	sonra(this, t + 10, false, [this, BAT, p]() {
		const bool g = xerite->gorunur(oyuncu->goz(), p + V(0, 6, 0)) || (dron && dron->keyf > .2 && xerite->gorunur(dron->get_global_position(), p + V(0, 3, 0)));
		if (!g || hal != OYUN) return;
		topcu->duzelis();
		mesaj(BAT, "Düşmələri gördünüz, düzəliş edildi. Növbəti atəş dəqiq olacaq."_s);
	});
}

void Esas::dron_rejimi(bool x) {
	if (xe->is_visible()) xerite_ac(false);
	if (x && !dron) {
		if (dron_say <= 0) return mesaj("Dron", "Aparat qalmayıb."_s);
		dron_say--;
		dron = Dron::yarat(this);
		dron->set_process_mode(PROCESS_MODE_PAUSABLE);
		add_child(dron);
		dron->set_global_position(oyuncu->goz() + V(0, 1.2, 0) - sutun(oyuncu->get_global_basis(), 2));
		fir_y(dron, oyuncu->get_rotation().y);
		dron->buraxildi();
	}
	if (!x && !dron_baxis) return;
	dron_baxis = x && dron;
	oyuncu->idare = !dron_baxis;
	oyuncu->nisan = false;
	oyuncu->nisan_qal = false;
	oyuncu->tetik = false;
	if (dron) {
		dron->aktiv = dron_baxis;
		if (dron_baxis) dron->evde = false;
	}
	(dron_baxis ? dron->kam : oyuncu->kam)->set_current(true);
}
void Esas::dron_itdi() {
	dron_rejimi(false);
	if (dron) dron->queue_free();
	dron = nullptr;
}
void Esas::dron_qayitdi() {
	dron_itdi();
	dron_say = 1;
	mesaj("Dron", "Aparat qayıtdı, batareya dəyişildi."_s);
}

void Esas::sualanma(const Vector3 &p, const char *) {
	if (pelenq_rejim) olc(p, false);
}
void Esas::olc(const Vector3 &p, bool manee) {
	const Vector3 o = oyuncu->get_global_position();
	const double a = std::atan2(p.x - o.x, -(p.z - o.z)) + randfn(0, deg_to_rad(2.0));
	olculer.push_back({ a, vaxt, manee });
	if (pelenq.empty() || pelenq.back().p.distance_to(xz(o)) > 25 || absf(angle_difference(pelenq.back().a, a)) > .12) {
		pelenq.push_back({ xz(o), a, vaxt });
		if (pelenq.size() > 14) pelenq.erase(pelenq.begin());
	}
}

/// Bizim hər radio çağırışımızı düşmənin REB postu da pelenqləyə bilər
void Esas::bizi_esit() {
	if (!kecid->isleyir || randf() > .4) return;
	bizi_tapdi++;
	int n = 0;
	for (Esger *e : dusmenler()) {
		if (!(e->doyuscu() && e->rol == Esger::ROL_DOLAN && e->hal == Esger::NOVBE && n < 2)) continue;
		e->xeber(oyuncu->get_global_position(), 45);
		e->hal = Esger::SUBHE;
		n++;
	}
	if (n > 0) mesaj("Rabitəçi"_s, "Efirimizi pelenqləyiblər, yerinizi dəyişin!"_s);
}

// ---------- hadisələr ----------
void Esas::gulle_kecdi(const Vector3 &a, const Vector3 &b, Canli *s) {
	for (Esger *e : esgerler) {
		if (static_cast<Canli *>(e) == s || !e->doyuscu()) continue;
		const Vector3 m = e->merkez(), q = parcada_yaxin(m, a, b);
		const double u = q.distance_squared_to(m);
		if (u < 9 && q != a) {
			e->bastir(.34 / (1.0 + std::sqrt(u) * .5));
			if (s && s->teref != e->teref) e->xeber(s->yer(), 12);
		}
	}
}
void Esas::ates_sesi(const Vector3 &p, Canli *s) {
	const bool biz = s == static_cast<Canli *>(oyuncu);
	if (biz && !ates_icaze) ates_icaze = true;
	hava->atis(s);
	if (vaxt - son_atis < .25 && !biz) return;
	son_atis = vaxt;
	if (s->teref != 0) return;
	for (Esger *e : dusmenler()) {
		const double m = e->get_global_position().distance_to(p);
		if (m < 520 * hava->hal().ses) e->xeber(p, m * .13);
	}
}
void Esas::sesi_yay(const Vector3 &p, double r) {
	for (Esger *e : dusmenler())
		if (e->get_global_position().distance_to(p) < r * hava->hal().ses) e->xeber(p, 26);
}
void Esas::partlayis_oldu(const Vector3 &p) {
	for (Esger *e : dusmenler()) {
		if (e->hal != Esger::NOVBE || e->get_global_position().distance_to(p) >= 400) continue;
		const double x = randfn(0, 25), z = randfn(0, 25);
		e->hal = Esger::SUBHE;
		e->son_yer = p + V(x, 0, z);
		e->son_vaxt = vaxt;
	}
}
void Esas::heyecan(const Vector3 &p, Esger *m) {
	for (Esger *e : dusmenler())
		if (e != m) e->xeber(p, 14);
}
void Esas::kesf_et(Esger *e) {
	Kesf k;
	k.p = e->get_global_position();
	k.r = 1.0;
	k.t = vaxt;
	kesf[e->id()] = k;
}
void Esas::itki(Esger *e) {
	if (e->teref == 1 && e->beden.olu) kesf.erase(e->id());
	sonda(this, [this]() { yoxla(); });
}

void Esas::yoxla() {
	if (hal != OYUN) return;
	auto doyuscular = [this]() {
		std::vector<Esger *> d;
		for (Esger *e : dusmenler())
			if (e->doyuscu()) d.push_back(e);
		return d;
	};
	auto teslim = [this](Esger *e) {
		e->teslim_ol();
		mesaj("Kəşfiyyatçı"_s, "Biri təslim olur, atəş açmayın!"_s);
	};
	std::vector<Esger *> d = doyuscular();
	const size_t n = d.size();
	if (n > 0 && n <= 3 && ayiq_mi()) {
		for (Esger *e : d)
			if ((!e->gorur && e->basqi > .3) || (n == 1 && e->basqi > .5)) teslim(e);
		// son qalanlar: kəşfiyyat təxmini yerlərini verir, ümidsiz qalanlar isə təslim ola bilər
		if (vaxt - son_yer_t > 20) {
			son_yer_t = vaxt;
			mesaj("Kəşfiyyatçı"_s, "Qalan düşmənin təxmini yeri xəritədədir (M)."_s);
			for (Esger *e : d) {
				const double x = randfn(0, 4), z = randfn(0, 4);
				Kesf k;
				k.p = e->get_global_position() + V(x, 0, z);
				k.r = 12.0;
				k.t = vaxt;
				kesf[e->id()] = k;
			}
		}
		const std::vector<Canli *> biz = bizimkiler();
		for (Esger *e : d) {
			const bool yaxin = std::any_of(biz.begin(), biz.end(), [e](Canli *b) { return b->canli() && b->yer().distance_to(e->get_global_position()) < 30; });
			if (!e->sabit && !e->gorur && randf() < (yaxin ? .10 : .012)) teslim(e);
		}
	}
	d = doyuscular();
	const int64_t q = int64_t(d.size());
	meqsed = vformat("Döyüşən düşmən: %s    REB stansiyası: %s"_s, q > 4 ? vformat("təxminən %d"_s, (q + 3) / 4 * 4) : itos(q), kecid->isleyir ? "işləyir"_s : "susdurulub"_s);
	if (d.empty() && !kecid->isleyir) return bitir(true);
	if (!d.empty()) return;
	const Vector3 r = kecid->get_global_position();
	meqsed = vformat("Düşmən qalmayıb. Qalan iş: REB stansiyasını söndürün, %d m"_s, roundi(xz(r - oyuncu->get_global_position()).length()));
	if (reb_xeber) return;
	reb_xeber = true;
	mesaj("Qərargah"_s, "Düşmən qalmayıb. REB stansiyası hələ işləyir: hündür antenalı dirəyin yanındakı aparat."_s);
	mesaj("Qərargah"_s, "İstiqaməti kompasda və xəritədədir. Yanında F saxlayın, ya da güllə və ya yüklə (4) dağıdın."_s);
	Kesf k;
	k.p = r;
	k.r = 3;
	k.t = vaxt;
	k.ad = "REB";
	k.esger = false;
	kesf[kimlik(kecid)] = k;
}
bool Esas::reb_qalib() const { return hal == OYUN && reb_xeber && kecid->isleyir; }
bool Esas::reb_yaxin() const { return hal == OYUN && kecid->isleyir && !dron_baxis && !oyuncu->beden.olu && !oyuncu->beden.hussuz && kecid->get_global_position().distance_to(oyuncu->get_global_position()) < 2.6; }
bool Esas::ayiq_mi() const {
	for (Esger *e : esgerler)
		if (e->teref == 1 && e->beden.olu) return true;
	return false;
}

/// Komandir həlak olsa və ya huşunu itirsə idarə növbəti döyüşçüyə keçir
void Esas::evez() {
	const bool olu = oyuncu->beden.olu;
	(olu ? itkiler : yaralilar)++;
	hussuz_t = 0;
	dron_rejimi(false);
	const std::vector<Esger *> d = deste_doyuscu();
	if (d.empty()) return bitir(false);
	Esger *e = d[0];
	Oyuncu *kohne = oyuncu, *y = Oyuncu::yarat(this, e->silah);
	add_child(y);
	y->set_process_mode(PROCESS_MODE_PAUSABLE);
	y->ad = e->ad;
	y->set_global_position(e->get_global_position());
	fir_y(y, e->get_rotation().y);
	y->beden = e->beden;
	esgerler.erase(std::find(esgerler.begin(), esgerler.end(), e));
	e->queue_free();
	oyuncu = y;
	kohne->queue_free();
	y->kam->set_current(true);
	mesaj(y->ad, olu ? vformat("Komandir həlak oldu (%s). Komandanlığı mən götürürəm."_s, kohne->beden.sebeb) : "Komandir huşunu itirdi. Komandanlığı mən götürürəm."_s);
}

void Esas::bitir(bool qelebe) {
	UtilityFunctions::print(vformat("NƏTİCƏ %.0f s: %s"_s, vaxt, qelebe ? "qələbə"_s : "məğlubiyyət"_s));
	hal = BITDI;
	sican_rejimi(true);
	oyuncu->idare = false;
	xe->set_visible(false);
	int olu = itkiler, yar = yaralilar, d_olu = 0, d_teslim = 0, d_yarali = 0;
	for (Esger *e : esgerler) {
		if (e->teref == 0) {
			if (e->beden.olu) olu++;
			else if (!e->beden.yaralar.empty()) yar++;
		} else if (e->beden.olu) {
			d_olu++;
		} else if (e->hal == Esger::TESLIM) {
			d_teslim++;
		} else if (e->hal == Esger::YERDE) {
			d_yarali++;
		}
	}
	const GulleSistemi::Stat &s = gulleler->stat;
	const int t = int(vaxt - basladi);
	son = memnew(ColorRect);
	son->set_color(R(.03, .04, .04, .86));
	son->set_anchors_and_offsets_preset(Control::PRESET_FULL_RECT);
	ui->add_child(son);
	RichTextLabel *l = memnew(RichTextLabel);
	l->set_use_bbcode(true);
	l->set_size(V2(760, 520));
	son->add_child(l);
	l->set_position((get_viewport()->get_visible_rect().size - l->get_size()) * .5);
	l->add_theme_font_size_override(SN("normal_font_size"), 18);
	l->add_theme_font_size_override(SN("bold_font_size"), 32);
	PackedStringArray org;
	for (const KeyValue<String, int> &x : s.orqan) org.push_back(vformat("%s %d", x.key, x.value));
	String m = vformat("[b]%s[/b]\n\nMüddət: %d:%02d\n"_s, qelebe ? "BAZA TƏMİZLƏNDİ"_s : "ƏMƏLİYYAT UĞURSUZ"_s, t / 60, t % 60);
	m += vformat("Bizim itki: %d həlak, %d yaralı\nDüşmən: %d həlak, %d təslim, %d yaralı\n\n"_s, olu, yar, d_olu, d_teslim, d_yarali);
	m += vformat("Atışlarınız: %d, dəyən: %d (%d%%)\nƏn uzaq dəymə: %d m\n"_s, s.atis, s.deyen, 100.0 * s.deyen / std::max(s.atis, 1), s.uzaq);
	m += vformat("Deşilən maneə (hamı): %d, rikoşet: %d\nZədələdiyiniz orqanlar: %s\n"_s, s.desme, s.rikoset, org.is_empty() ? String("yoxdur") : String(", ").join(org));
	m += vformat("Düşmən bizi pelenqləyib: %d dəfə\n\n[color=#e0c060]Enter: yeni plan[/color]"_s, bizi_tapdi);
	l->set_text(m);
}
