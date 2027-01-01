#include "oyuncu.h"

#include "esas.h"
#include "gulle_sistemi.h"
#include "hava.h"
#include "hud.h"
#include "qumbara.h"
#include "ses.h"
#include "xerite.h"
#include "yer_silah.h"

#include <godot_cpp/classes/input.hpp>
#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/classes/input_event_mouse_motion.hpp>

namespace {
Basis fy(double a) { return Basis(V_UST, a); }
double sec3(int i, double a, double b, double c) { return i == 0 ? a : (i == 1 ? b : c); }
} // namespace

// ---------- qurulma ----------
Oyuncu *Oyuncu::yarat(Esas *oyun, const String &w) {
	Oyuncu *o = memnew(Oyuncu);
	o->dugum = o;
	o->oyun = oyun;
	o->ad = "Komandir";
	o->set_collision_layer(2);
	o->set_collision_mask(1);
	o->set_floor_max_angle(deg_to_rad(50));
	o->set_floor_snap_length(.35);
	o->kapsul.instantiate();
	o->kapsul->set_radius(.24);
	o->kapsul->set_height(1.72);
	o->cs = forma_qoy(o, o->kapsul, V(0, .88, 0));
	o->govde = Govde::yarat(o, o, oyun, true, false);
	o->add_child(o->govde);
	o->bas = dugum_yarat<Node3D>(o);
	o->kam = dugum_yarat<Camera3D>(o->bas);
	o->model = dugum_yarat<Node3D>(o->kam);
	o->kam->set_near(.02);
	o->kam->set_far(4500);
	o->kam->set_fov(FOV);
	// Silahın günəşi: oyunçunun öz bədəni silaha kölgə salmasın. Kölgədə olub-olmamağımız şüa ilə yoxlanır.
	DirectionalLight3D *gun = memnew(DirectionalLight3D);
	gun->set_as_top_level(true);
	gun->set_cull_mask(2);
	gun->set_sky_mode(DirectionalLight3D::SKY_MODE_LIGHT_ONLY);
	gun->set_color(oyun->hava->hal().gunes);
	gun->set_param(Light3D::PARAM_ENERGY, oyun->hava->hal().silah_e);
	gun->set_basis(baxan(-oyun->hava->gunes));
	o->add_child(gun);
	o->gun = gun;
	o->kuy.instantiate();
	o->kuy->set_frequency(.35);
	o->qollar();
	o->slotlar = { yeni_slot(w), yeni_slot("P38") };
	o->sec(0);
	return o;
}

Oyuncu::Slot Oyuncu::yeni_slot(const String &w) {
	const Silah &d = SilahModel::S(w);
	const std::vector<String> nov = SilahModel::patronlar(w);
	Slot s;
	s.ad = w;
	s.lule = d.patron;
	s.daraq = { d.daraq, d.patron };
	for (int i = 0; i < d.daraq_say; i++) s.ehtiyat.push_back({ d.daraq, nov.size() > 1 && i < d.daraq_say / 3 ? nov[1] : nov[0] });
	s.avto = d.avto;
	s.sifir = d.sifir;
	return s;
}

/// Birinci şəxs qolları: əsgərin öz modelindən kəsilib, silahı skelet həlli ilə tutur
void Oyuncu::qollar() {
	Node *n = sehne_al("res://model/esger/qollar.glb")->instantiate();
	qol_k = dugum_yarat<Node3D>(kam);
	qol_k->add_child(n);
	Skeleton3D *sk = altlar<Skeleton3D>(n)[0];
	qs.qur(sk);
	MeshInstance3D *m = Object::cast_to<MeshInstance3D>(sk->get_child(0));
	m->set_layer_mask(2);
	m->set_surface_override_material(0, Govde::parca("m01_body", "d"));
	kolgesiz(m);
	m->set_extra_cull_margin(2.0);
	const Basis b = fy(-.42) * Govde::R180;
	qol_k->set_transform(Transform3D(b, -(b * V(0, 1.70, .10))));
	qs.barmaq(SAG, TUTMA_SAG);
	qs.barmaq(SOL, TUTMA_SOL);
}

void Oyuncu::sec(int i) {
	sl = i;
	Slot &w = slotlar[i];
	silah = w.ad;
	S = &SilahModel::S(silah);
	avto = w.avto;
	dol = Dol();
	surgu_t = -1;
	surgu_g = 0;
	at_t = -1;
	TypedArray<Node> c = model->get_children();
	for (int j = 0; j < c.size(); j++) Object::cast_to<Node>(c[j])->queue_free();
	hisse = SilahModel::yarat(model, silah);
	for (MeshInstance3D *m : altlar<MeshInstance3D>(model)) {
		kolgesiz(m);
		m->set_layer_mask(2);
	}
	govde->silah_ver(silah);
	sifirla(w.sifir);
	yuk = 20.0 + yuk_say * 1.5 + qumbara * .4;
	for (const Slot &q : slotlar) {
		const Silah &d = SilahModel::S(q.ad);
		const Patron &p = Balistika::patron(d.patron);
		const double g = (p.kutle + p.barit) * 1.9;
		yuk += d.kutle + .12 * (q.ehtiyat.size() + 1) + q.daraq.n * g;
		for (const Daraq &e : q.ehtiyat) yuk += e.n * g;
	}
}

void Oyuncu::sifirla(int m) {
	sifir = int(clampi(m, S->tapanca ? 50 : 100, S->optikali() ? 1200 : 500));
	slotlar[sl].sifir = sifir;
	sifir_b = Balistika::sifir_bucagi(S->patron, sifir, S->nh);
}

void Oyuncu::deyis(int i) {
	if ((i == sl && dey_hedef < 0) || i >= int(slotlar.size()) || dey_t > 0) return;
	dey_hedef = i;
	dey_t = .75;
	dol = Dol();
	tetik = false;
	Ses::ui("toxunma", -18);
}

// ---------- zərbə ----------
double Oyuncu::sahe() { return sec3(durus, .55, .32, .12); }
void Oyuncu::zirehe(double e, const Gulle &) {
	beden.zirehe_deydi(e);
	bastir(1.2);
	oyun->hud->zerbe(.5);
}
void Oyuncu::vuruldu(const Gulle &, int, const Vector3 &, const Vector3 &) {
	bastir(1.4);
	oyun->hud->zerbe(1.0);
	tepme_v += V2(randfn(0, 2), 2);
	sars = 1.2;
	burul_v += randfn(0, 1.5);
	yer_v += V2(randfn(0, .3), -.5);
}
void Oyuncu::dalga(double kpa, const Vector3 &) {
	beden.dalga(kpa);
	basqi = minf(basqi + kpa / 15.0, 1.5);
	sars = minf(sars + kpa / 14.0, 1.8);
	tepme_v += V2(randfn(0, 1), 1) * minf(kpa / 12.0, 3);
	if (kpa > 35) Ses::ui("cinqilti", -14);
}

// ---------- idarə ----------
void Oyuncu::_unhandled_input(const Ref<InputEvent> &e) {
	if (!idare || beden.hussuz) return;
	if (Ref<InputEventMouseMotion> m = e; m.is_valid()) {
		if (Input::get_singleton()->get_mouse_mode() != Input::MOUSE_MODE_CAPTURED) return;
		const double h = .0021 * std::tan(deg_to_rad(kam->get_fov() * .5)) / std::tan(deg_to_rad(FOV * .5)) * (nisan ? .8 : 1.0);
		const Vector2 d = m->get_relative();
		if (d.y > 0) yigi = maxf(yigi - d.y * h, 0); // oyunçu lüləni özü aşağı çəkir
		gecik = (gecik - d * h * .10).limit_length(.09);
		fir_y(this, get_rotation().y - d.x * h);
		meyl = clampf(meyl - d.y * h, -1.45, 1.45);
		return;
	}
	if (Ref<InputEventMouseButton> b = e; b.is_valid()) {
		const bool basili = b->is_pressed();
		switch (b->get_button_index()) {
			case MOUSE_BUTTON_LEFT:
				tetik = basili;
				if (basili) atis_cehdi(true);
				break;
			case MOUSE_BUTTON_RIGHT: nisan_dugme(basili); break;
			case MOUSE_BUTTON_WHEEL_UP:
			case MOUSE_BUTTON_WHEEL_DOWN: {
				if (!basili) break;
				if (nisan) {
					const int y = b->get_button_index() == MOUSE_BUTTON_WHEEL_UP ? 1 : -1;
					sifirla(sifir + y * (sifir + y > 100 ? 100 : 50));
					Ses::ui("klik", -20);
				} else {
					deyis((sl + 1) % int(slotlar.size()));
				}
				break;
			}
			default: break;
		}
		return;
	}
	Ref<InputEventKey> k = e;
	if (k.is_null() || !k->is_pressed() || k->is_echo()) return;
	switch (k->get_physical_keycode()) {
		case KEY_C: durus = durus == 1 ? 0 : 1; break;
		case KEY_Z: durus = durus == 2 ? 0 : 2; break;
		case KEY_R: doldur(); break;
		case KEY_X: nov_deyis(); break;
		case KEY_F: gotur(); break;
		case KEY_G:
			if (at_t < 0 && !dol && qumbara > 0) {
				at_t = 0;
				atildi = at_tustu = false;
			}
			break;
		case KEY_3:
			if (at_t < 0 && !dol && tustu_say > 0) {
				at_t = 0;
				atildi = false;
				at_tustu = true;
			}
			break;
		case KEY_1: deyis(0); break;
		case KEY_2: deyis(1); break;
		case KEY_B:
			if (S->avto) {
				avto = !avto;
				slotlar[sl].avto = avto;
				Ses::ui("klik", -12);
			}
			break;
		case KEY_L:
			lazer = !lazer;
			Ses::ui("klik", -14);
			break;
		default: break;
	}
}

/// Sağ düymə: basılı saxla = nişan, qısa bas = nişanda qal, təkrar bas = çıx
void Oyuncu::nisan_dugme(bool basildi) {
	if (basildi) {
		if (nisan_qal) {
			nisan_qal = false;
			nisan = false;
			nisan_bas = -1.0;
		} else {
			nisan = true;
			nisan_bas = t;
		}
	} else if (nisan_bas >= 0) {
		if (t - nisan_bas < .22) nisan_qal = true;
		else nisan = false;
		nisan_bas = -1.0;
	}
}

// ---------- daraq, güllə növü, silah götürmə ----------
int Oyuncu::say_nov(const String &nov) const {
	int n = 0;
	for (const Daraq &e : slotlar[sl].ehtiyat) n += e.nov == nov;
	return n;
}

void Oyuncu::doldur(const String &nov) {
	Slot &w = slotlar[sl];
	const bool eyni = nov.is_empty();
	if (dol || dey_t > 0 || at_t >= 0 || surgu_t >= 0) return;
	if (eyni && w.daraq.n >= S->daraq && !w.lule.is_empty()) return;
	const String ist = eyni ? w.daraq.nov : nov;
	int en = -1;
	auto axtar = [&](bool hamisi) {
		for (int i = 0; i < int(w.ehtiyat.size()); i++)
			if ((hamisi || w.ehtiyat[i].nov == ist) && (en < 0 || w.ehtiyat[i].n > w.ehtiyat[en].n)) en = i;
	};
	axtar(false);
	if (en < 0 && eyni) axtar(true);
	if (en < 0) {
		oyun->mesaj(ad, w.ehtiyat.empty() ? "Daraq bitdi! Yerdən silah götürün (F)."_s : "Bu növ daraq qalmayıb."_s);
		return;
	}
	if (w.ehtiyat[en].n <= w.daraq.n && eyni && !w.lule.is_empty()) return;
	const bool bos = w.lule.is_empty();
	dol = Dol();
	dol.var = true;
	dol.T = (bos ? S->bos : S->doldur) * (2.0 - beden.qol);
	dol.bos = bos;
	dol.yeni = w.ehtiyat[en];
	w.ehtiyat.erase(w.ehtiyat.begin() + en);
	Ses::ui("toxunma", -14);
}

void Oyuncu::nov_deyis() {
	const std::vector<String> n = SilahModel::patronlar(silah);
	if (n.size() < 2) {
		oyun->mesaj(ad, "Bu silah üçün bir növ patron var."_s);
		return;
	}
	doldur(slotlar[sl].daraq.nov == n[0] ? n[1] : n[0]);
}

YerSilah *Oyuncu::yaxin_silah() {
	YerSilah *en = nullptr;
	double em = SONSUZ;
	const Vector3 on = -sutun(kam->get_global_basis(), 2), kp = kam->get_global_position();
	TypedArray<Node> a = get_tree()->get_nodes_in_group(SN("yer_silah"));
	for (int i = 0; i < a.size(); i++) {
		YerSilah *y = Object::cast_to<YerSilah>(a[i]);
		const Vector3 v = y->get_global_position() - kp;
		const double m = v.length() * (1.6 - v.normalized().dot(on));
		if (v.length() < 2.7 && v.dot(on) > 0 && m < em) {
			em = m;
			en = y;
		}
	}
	return en;
}

void Oyuncu::gotur() {
	YerSilah *y = yaxin_silah();
	if (!y || dey_t > 0 || dol) return;
	for (Slot &w : slotlar) { // eyni silah: yalnız daraqlar
		if (w.ad != y->ad) continue;
		const int n = int(y->ehtiyat.size()) + (y->daraq.n > 0 ? 1 : 0);
		if (n == 0) {
			oyun->mesaj(ad, "Silahda patron yoxdur.");
			return;
		}
		w.ehtiyat.insert(w.ehtiyat.end(), y->ehtiyat.begin(), y->ehtiyat.end());
		if (y->daraq.n > 0) w.ehtiyat.push_back(y->daraq);
		oyun->mesaj(ad, vformat("%d daraq götürüldü (%s)."_s, n, y->ad));
		Ses::ui("daraq", -10);
		y->queue_free();
		return;
	}
	const Silah &ys = SilahModel::S(y->ad);
	const int i = ys.tapanca ? 1 : 0;
	const Slot k = slotlar[i];
	YerSilah *at = YerSilah::yarat(k.ad);
	at->daraq = k.daraq;
	if (!k.lule.is_empty()) at->daraq.n++;
	at->ehtiyat = k.ehtiyat;
	oyun->add_child(at);
	at->set_process_mode(PROCESS_MODE_PAUSABLE);
	const Vector3 arxa = sutun(get_global_basis(), 2);
	at->set_global_transform(Transform3D(fy(get_rotation().y + 1.3) * Basis(V_ARXA, 1.4), get_global_position() + V(0, .8, 0) - arxa * .5));
	at->set_linear_velocity(-arxa * .6);
	Slot &s = slotlar[i];
	s.ad = y->ad;
	s.lule = y->daraq.n > 0 ? y->daraq.nov : String();
	s.daraq = { std::max(y->daraq.n - 1, 0), y->daraq.nov };
	s.ehtiyat = y->ehtiyat;
	s.avto = ys.avto;
	s.sifir = ys.sifir;
	oyun->mesaj(ad, vformat("%s götürüldü."_s, y->ad));
	y->queue_free();
	sec(i);
	dey_t = .38;
	dey_hedef = -1;
	Ses::ui("daraq", -8);
}

// ---------- atış ----------
void Oyuncu::atis_cehdi(bool ilk) {
	if (dol || ates_t > 0 || sari_t > 0 || surgu_t >= 0 || dey_t > 0 || at_t >= 0 || !idare || beden.hussuz) return;
	Slot &w = slotlar[sl];
	if (w.lule.is_empty()) {
		if (ilk) {
			Ses::ui("klik", -10);
			if (!w.ehtiyat.empty()) doldur();
		}
		return;
	}
	if (!(ilk || avto)) return;
	const String nov = w.lule;
	ates_t = (t - son_at > .3 ? 0.0 : ates_t) + 60.0 / S->tempo;
	salvo = t - son_at < .25 ? salvo + 1 : 1;
	son_at = t;
	teti_k = 1.0;
	w.lule = String();
	if (S->surgulu) {
		surgu_t = 0.0;
	} else {
		if (w.daraq.n > 0) {
			w.daraq.n--;
			w.lule = w.daraq.nov;
		}
		surgu_g = 1.0;
		gilz_at(nov);
	}
	const Vector3 kp = kam->get_global_position(), vel = get_velocity();
	const Basis kb = kam->get_global_basis();
	Vector3 yon = istiqamet();
	const double sigma = S->moa * .000291 / 3.0;
	const Vector3 ag = model->get_global_transform() * hisse.agiz;
	Vector3 agiz = kp - sutun(kb, 1) * S->nh + yon * .6;
	if (nisan_k < .8) { // beldən atəş: lülə 40 m-də nişan xətti ilə kəsişir
		agiz = ag;
		yon = (kp + yon * 40.0 - agiz).normalized();
	}
	const double s1 = randfn(0, sigma), s2 = randfn(0, sigma);
	yon = (yon + sutun(kb, 0) * s1 + sutun(kb, 1) * s2).normalized();
	if (!oyun->xerite->gorunur(kp, agiz)) agiz = kp + yon * .1;
	oyun->gulleler->at(agiz, yon * Balistika::patron(nov).v0 * randfn(1, .004) + V(vel.x, is_on_floor() ? 0.0 : vel.y, vel.z), nov, this, w.daraq.n % 5 == 0);
	oyun->gulleler->agiz_alovu(ag, -sutun(model->get_global_basis(), 2), S->tapanca ? .8 : 1.0);
	Ses::ates(S->patron, agiz, true);
	oyun->ates_sesi(agiz, this);
	// Geri təpmə: bucaq sürəti ω = I·h/J ; duruş gövdənin nə qədər möhkəm dayaq olduğunu müəyyən edir.
	// Avtomatik silahda impuls iki hissədə gəlir: güllə + qaz dərhal, sürgü çərçivəsi isə arxaya çatanda. Sürgü qabağa bağlananda lülə bir az enir.
	const double I = Balistika::tepme_impulsu(nov, S->qaz);
	const double om = I * S->qol / S->J * sec3(durus, 1.05, .95, .84) * (nisan ? 1.0 : 1.25) * (1.6 - .6 * beden.qol);
	const double T = 60.0 / S->tempo, g = I / (S->kutle + 2.5), p1 = S->surgulu ? 1.0 : .66, ct = signf(randf() - .42);
	tepme_v += V2(om * randfn(.10, .26), om) * p1;
	geri_v += g * 1.55 * p1;
	burul_v += ct * om * randf_range(.55, 1.25);
	yer_v += V2(randfn(.02, .05), randf_range(.03, .10)) * g;
	sars = minf(sars + .30 + g * .28, 1.25);
	if (!S->surgulu) {
		zrb.push_back({ minf(T * .40, .034), om * (1 - p1) * 1.15, g * 1.55 * (1 - p1) });
		zrb.push_back({ minf(T * .86, .075), -om * .16, -g * .30 });
	}
	// atıcının tutmadığı qalxma: ilk atəşlərdə böyükdür, sonra bədən ona uyğunlaşır
	const double qx = om * .0068 / (1.0 + .16 * (salvo - 1)) * randf_range(.7, 1.3);
	meyl = minf(meyl + qx, 1.45);
	yigi += qx * .55;
	fir_y(this, get_rotation().y + om * randfn(-.0006, .0030));
}

void Oyuncu::gilz_at(const String &nov) {
	const Transform3D m = model->get_global_transform();
	const double a = randf_range(3.0, 4.6), b = randf_range(.9, 1.9), c = randf_range(.1, 1.5);
	oyun->gulleler->gilz_at(m * hisse.gilz, sutun(m.basis, 0) * a + sutun(m.basis, 1) * b - sutun(m.basis, 2) * c + get_velocity(), nov, m.basis);
}

Vector3 Oyuncu::istiqamet() const {
	Vector2 f = silah_ferqi();
	if (nisan_k < .5) f += V2(-.004, .002);
	return (kam->get_global_basis() * Basis::from_euler(V(f.y + sifir_b, f.x, 0)) * V_ON).normalized();
}

// ---------- hərəkət ----------
void Oyuncu::_physics_process(double dt) {
	t += dt;
	beden.yenile(dt);
	basqi = maxf(basqi - dt * .45, 0);
	ates_t = maxf(ates_t - dt, -dt);
	mexanizm(dt);
	if (tetik && avto) atis_cehdi(false);
	if (beden.hussuz) {
		durus = 2;
		nisan = false;
		nisan_qal = false;
	}
	Input *in = Input::get_singleton();
	auto k = [&](Key a) { return idare && !beden.hussuz && in->is_physical_key_pressed(a); };
	const Vector2 g = V2(double(k(KEY_D)) - k(KEY_A), double(k(KEY_S)) - k(KEY_W)).limit_length();
	const bool qac = k(KEY_SHIFT) && g.y < -.5 && durus == 0 && !nisan && yorgun < .95 && beden.ayaq > .5;
	double maks = sec3(durus, 2.9, 1.5, .55) * (qac ? 1.95 : 1.0) * (nisan ? .55 : 1.0) * clampf(1.28 - yuk / 100.0, .6, 1.05) * beden.ayaq * lerpf(.6, 1, beden.gucu());
	if (sari_t > 0) maks *= .15;
	const Vector3 w = fy(get_rotation().y) * V(g.x, 0, g.y) * maks;
	Vector3 v = get_velocity();
	const double ivme = is_on_floor() ? 9.0 : 1.0;
	v.x = move_toward(v.x, w.x, ivme * dt);
	v.z = move_toward(v.z, w.z, ivme * dt);
	if (is_on_floor()) {
		if (k(KEY_SPACE) && durus == 0 && yorgun < .9 && beden.ayaq > .7) {
			v.y = 3.0;
			yorgun += .06;
		} else if (v.y < 0) {
			v.y = -.5;
		}
	}
	v.y -= Balistika::G * dt;
	const double vy = v.y;
	set_velocity(v);
	move_and_slide();
	if (is_on_floor() && vy < -2.2) {
		yer_v.y += vy * .13;
		tepme_v.y += vy * .10;
		sars = minf(sars - vy * .06, 1);
		Ses::ui(addim_sesi(), -12, .8);
	}
	const double hiz = xz(get_velocity()).length();
	yorgun = clampf(yorgun + (qac && hiz > 2 ? dt * .045 * yuk / 28.0 : -dt * .05 * beden.nefes), 0, 1);
	addim += hiz * dt;
	if (addim > (qac ? 1.1 : .8) && is_on_floor()) {
		addim = 0;
		Ses::ui(addim_sesi(), qac ? -12 : (durus == 0 ? -20 : -29), randf_range(.9, 1.1));
		if (qac) yer_v += V2(.05 * signf(std::sin(t * 7)), -.10);
		oyun->sesi_yay(get_global_position(), sec3(durus, qac ? 22.0 : 9.0, 3.5, 1.5));
	}
	hund = move_toward(hund, sec3(durus, 1.66, 1.10, .38), dt * 2.2);
	kapsul->set_height(clampf(hund + .1, .5, 1.75));
	cs->set_position(V(0, kapsul->get_height() * .5 + .02, 0));
	govde->durus = clampf((1.66 - hund) / .56, 0, 1) + clampf((1.10 - hund) / .78, 0, 1);
	govde->poza(hiz, meyl, !qac, dt);
	egil = move_toward(egil, double(k(KEY_E)) - k(KEY_Q), dt * 4);
	akustika(dt);
	sari(dt, k(KEY_H));
	silah_yenile(dt, k(KEY_SHIFT), hiz, qac);
	lazer_yenile();
}

/// Ayaq altındakı səthə görə addım səsi
const char *Oyuncu::addim_sesi() {
	const Vector3 p = get_global_position();
	const Sua h = oyun->xerite->isin(p + V(0, .3, 0), p - V(0, .5, 0));
	const Mat m = h && h.collider ? Maneler::cismin_mati(h.collider) : Mat::TORPAQ;
	return m == Mat::AGAC ? "addimt" : (m == Mat::TORPAQ || m == Mat::QUM ? "addim" : "addimb");
}
/// Tavan altında otaq akustikası, silahın günəşi
void Oyuncu::akustika(double dt) {
	gun->set_param(Light3D::PARAM_ENERGY, move_toward(gun->get_param(Light3D::PARAM_ENERGY), oyun->hava->hal().silah_e * gun_h, dt * 9));
	gun->set_visible(kam->is_current());
	otaq_t -= dt;
	if (otaq_t > 0) return;
	otaq_t = .12;
	const Vector3 p = kam->get_global_position();
	const Basis b = kam->get_global_basis();
	gun_h = oyun->xerite->gorus(p - sutun(b, 1) * .15 - sutun(b, 2) * .3, p + oyun->hava->gunes * 120) ? 1.0 : 0.0;
	Ses::otaq = oyun->xerite->gorunur(p, p + V(0, 9, 0)) ? 0.0 : 1.0;
	Ses::kar = clampf(beden.qulaq / 9.0, 0, 1);
}

void Oyuncu::sari(double dt, bool basili) {
	Yara *y = beden.sarinacaq();
	if (!basili || !y) {
		sari_t = 0;
		return;
	}
	sari_t += dt;
	if (sari_t > 3.5) {
		beden.sari(*y);
		sari_t = 0;
	}
}

// ---------- silahın fizikası ----------
void Oyuncu::silah_yenile(double dt, bool tut, double hiz, bool qac) {
	auto ky = [this](double a, double b) { return double(kuy->get_noise_2d(a, b)); };
	nisan_k = move_toward(nisan_k, nisan && !dol && dey_t <= 0 && at_t < 0 && !qac ? 1.0 : 0.0, dt * (4.4 - S->kutle * .32));
	// yay-amortizator: çiyin və əzələ reaksiyası. Silahın öz tezliyi gövdəninkindən yüksəkdir.
	for (size_t i = zrb.size(); i-- > 0;) {
		zrb[i].t -= dt;
		if (zrb[i].t > 0) continue;
		const Zerbe z = zrb[i];
		zrb.erase(zrb.begin() + i);
		tepme_v += V2(z.om * randfn(.08, .22), z.om);
		geri_v += z.g;
		burul_v -= z.om * randf_range(.2, .7) * signf(burul_v + .001);
	}
	// Çiyinə sıxılmış avtomat 4-5 Hs ilə geri qayıdır (gövdənin yavaş yırğalanması deyil); beldən atəşdə dayaq zəifdir.
	const double w0 = sec3(durus, 27.0, 29.0, 31.0) * lerpf(.62, 1.0, nisan_k) * lerpf(.6, 1, beden.qol) * (S->tapanca ? .62 : 1.0), z = .8, h = dt * .25;
	for (int i = 0; i < 4; i++) {
		tepme_v += (-tepme * w0 * w0 - tepme_v * 2 * z * w0) * h;
		tepme += tepme_v * h;
		geri_v += (-geri * 520 - geri_v * 27) * h;
		geri = clampf(geri + geri_v * h, -.03, .06);
		burul_v += (-burul * 620 - burul_v * 24) * h;
		burul += burul_v * h;
		yer_v += (-yer_ * 420 - yer_v * 26) * h;
		yer_ += yer_v * h;
	}
	sars = maxf(sars - dt * 8.5, 0);
	if (yigi > 0 && t - son_at > .09) {
		const double q = yigi * minf(1.0, dt * 6.5);
		meyl -= q;
		yigi -= q;
	}
	// nəfəs və əl titrəməsi (rad)
	double nef = 1.0;
	if (nisan && tut && nefes_borc < .9) {
		nefes_t += dt;
		nef = nefes_t < 5 ? .22 : 1.8;
		if (nefes_t > 6) nefes_borc = 1.0;
	} else {
		nefes_t = maxf(nefes_t - dt * 1.5, 0);
		nefes_borc = maxf(nefes_borc - dt * .25, 0);
	}
	const double amp = sec3(durus, .0036, .0021, .00065) * (1 + yorgun * 3.2 + basqi * 1.6 + hiz * .8 + nefes_borc) * nef * (2.6 - beden.gucu() - .6 * beden.qol);
	sirg = V2(ky(t * 2.2, 0) * 1.6, std::sin(t * TAU * (.24 + yorgun * .35)) * .6 + ky(0, t * 2.2) * 1.2) * amp;
	const double kp = kam_payi();
	const Vector2 tit = V2(ky(t * 40, 9), ky(9, t * 40)) * basqi * .02;
	bas->set_position(V(egil * .32, hund - absf(egil) * .05 + std::sin(addim * 3.5) * .012 * minf(hiz, 1), 0));
	fir_z(bas, -egil * .22);
	const Vector3 sr = V(ky(t * 95, 31), ky(31, t * 95), ky(t * 80, 77)) * (sars * sars * (nisan ? .0036 : .0052));
	kam->set_rotation(V(meyl + (tepme.y + sirg.y) * kp + tit.y + sr.x, (tepme.x + sirg.x) * kp + tit.x + sr.y, sr.z * 1.6 + burul * .10));
	kam->set_position(V(0, yer_.y * .35, geri * .28));
	const bool opt = S->optikali();
	const double b = opt ? S->boyut : 1.22;
	kam->set_fov(rad_to_deg(2 * std::atan(std::tan(deg_to_rad(FOV * .5)) / lerpf(1.0, b, smoothstep(opt ? .6 : 0.0, 1.0, nisan_k)))));
	model_yenile(dt, hiz, qac);
	const bool gor = !(opt && nisan_k > .85) && idare && kam->is_current();
	model->set_visible(gor);
	qol_k->set_visible(gor);
}

/// Birinci şəxsdə silah və qollar
void Oyuncu::model_yenile(double dt, double hiz, bool qac) {
	const Vector2 f = silah_ferqi();
	const double e = smoothstep(0, 1, nisan_k);
	gecik = gecik.lerp(Vector2(), clampf(dt * 9, 0, 1));
	qk = move_toward(qk, qac ? 1.0 : 0.0, dt * 4.5);
	const double q = smoothstep(0, 1, qk);
	const bool tab = S->tapanca;
	const Vector3 bel = tab ? V(.085, -.150, -.40) : V(.118, -.132, -.315), ads = V(0, -S->nh, -S->goz);
	const Vector3 add = V(std::sin(addim * 3.9) * .010, -absf(std::cos(addim * 3.9)) * .012, 0) * clampf(hiz / 2.5, 0, 1.6) * (1.0 - .85 * e);
	const double yv = (get_global_basis().inverse() * get_velocity()).x;
	yan_e = lerpf(yan_e, clampf(yv * .012, -.05, .05), clampf(dt * 6, 0, 1));
	const Vector3 nf = V(kuy->get_noise_2d(t * 1.6, 50) * .004, std::sin(t * 1.5) * .0022, 0) * (1.0 - .92 * e);
	Vector3 hp = bel.lerp(ads, e) + add + nf;
	Vector3 rr = V(0, 0, -yan_e * (1.0 - .6 * e)) + V(.018 * (1 - e), .055 * (1 - e), -.03 * (1 - e)) + V(gecik.y, gecik.x, -gecik.x * .5) * (1.0 - .9 * e);
	hp += V(-.03, -.06, .05) * q;
	rr += V(-.10, .75, .28) * q;

	Tutus::Doldurma d;
	Tutus::El Rr = Tutus::sag(hisse, *S), L = Tutus::sol(hisse, *S);
	double sg = surgu_g, qx = 0;
	if (dol) {
		d = Tutus::doldurma(hisse, *S, dol.u, dol.bos, V(-.16, -.36, .06));
		Rr = d.sag;
		L = d.sol;
		hp += V(-.045, .095, -.095) * d.egim;
		rr += V(.42, .16, tab ? -.35 : -.62) * d.egim;
		if (dol.bos) {
			sg = d.surgu;
			qx = d.qalx;
		}
	} else if (slotlar[sl].lule.is_empty() && !S->surgulu && !S->akm) {
		sg = 1.0; // boş silahda sürgü geridə qalır
	}
	if (surgu_t >= 0) {
		const Tutus::Surgu c = Tutus::surgu_cek(hisse, *S, surgu_t);
		Rr = c.sag;
		sg = c.surgu;
		qx = c.qalx;
		rr += V(.02, 0, .10) * c.surgu * (1.0 - .6 * e);
	}
	if (dey_t > 0) {
		const double k = std::sin(clampf(dey_t / .75, 0, 1) * PI);
		hp.y -= .42 * k;
		rr.x -= .9 * k;
	}
	if (at_t >= 0) { // qumbara: sol əl atır, silah aşağı enir
		const double k = std::sin(clampf(at_t / .95, 0, 1) * PI);
		hp += V(.06, -.10, .04) * k;
		rr.x -= .25 * k;
		const Transform3D tm = model->get_transform().affine_inverse();
		const Vector3 a0 = V(-.30, -.38, -.05), a1 = V(-.26, .06, -.05), a2 = V(-.06, .02, -.60);
		const Vector3 p = a0.lerp(a1, smoothstep(.1, .45, at_t)).lerp(a2, smoothstep(.45, .62, at_t)).lerp(a0, smoothstep(.7, .95, at_t));
		L = { tm * p, tm.basis * V(.1, .75, -.65), tm.basis * V(.3, -.5, -.8) };
	}
	mp = mp.lerp(hp, clampf(dt * 16, 0, 1));
	mr = mr.lerp(rr, clampf(dt * 14, 0, 1));
	if (e > .98 && !dol && surgu_t < 0) {
		mp = hp;
		mr = rr;
	}
	model->set_position(mp + V(yer_.x * (1.0 - .8 * e), yer_.y * (1.0 - .85 * e), geri * (1.0 - .28 * e)));
	model->set_basis(Basis::from_euler(mr) * Basis::from_euler(V(f.y + geri * .35 * (1 - e), f.x, 0)) * Basis(V_ARXA, burul));
	teti_k = maxf(teti_k - dt * 7, 0);
	Tutus::hisseler(hisse, *S, sg, qx, tetik ? 1.0 : teti_k);
	if (hisse.cekme) hisse.cekme->set_transform(hisse.cekme0);
	if (hisse.daraq) {
		hisse.daraq->set_transform(d.var ? d.daraq * hisse.daraq0 : hisse.daraq0);
		hisse.daraq->set_visible(d.var ? d.gor : true);
	}
	const Transform3D qt = qol_k->get_transform(), w = qt.affine_inverse() * model->get_transform();
	const Basis qi = qt.basis.inverse();
	qs.tut(SAG, w * Rr.p, w.basis * Rr.f, w.basis * Rr.o, qi * V(.65, -1, .15));
	qs.tut(SOL, w * L.p, w.basis * L.f, w.basis * L.o, qi * V(-.60, -1, .10));
}

/// Daraq, sürgü, silah dəyişmə və qumbaranın vaxt xətti
void Oyuncu::mexanizm(double dt) {
	Slot &w = slotlar[sl];
	surgu_g = maxf(surgu_g - dt * (S->tempo / 60.0) * 1.5, 0);
	if (dol) {
		dol.u += dt / dol.T;
		const double k = dol.bos ? .70 : .86;
		if (!dol.cixdi && dol.u > k * .24) {
			dol.cixdi = true;
			Ses::ui("daraq_cix", -9);
			if (w.daraq.n > 0) w.ehtiyat.push_back(w.daraq);
			else if (hisse.daraq) oyun->gulleler->bos_daraq(hisse.daraq, get_velocity()); // boş daraq yerə düşür
			w.daraq = { 0, dol.yeni.nov };
		}
		if (!dol.oturdu && dol.u >= k) {
			dol.oturdu = true;
			w.daraq = dol.yeni;
			Ses::ui("daraq_otur", -6);
			geri_v -= .25;
			tepme_v.y += .10;
		}
		if (dol.bos && !dol.bagla && dol.u > (S->akm ? .86 : (S->surgulu ? .88 : k + .13))) {
			dol.bagla = true;
			Ses::ui("surgu", -5);
			w.daraq.n--;
			w.lule = w.daraq.nov;
		}
		if (dol.u >= 1) dol = Dol();
	}
	if (surgu_t >= 0) {
		const double u0 = surgu_t;
		surgu_t += dt * S->tempo / 60.0;
		auto kecdi = [&](double x) { return u0 < x && surgu_t >= x; };
		if (kecdi(.30)) Ses::ui("surgu_ac", -7);
		if (kecdi(.50)) gilz_at(S->patron);
		if (kecdi(.72)) {
			Ses::ui("surgu", -7);
			if (w.daraq.n > 0) {
				w.daraq.n--;
				w.lule = w.daraq.nov;
			}
		}
		if (surgu_t >= 1) surgu_t = -1;
	}
	if (dey_t > 0) {
		dey_t -= dt;
		if (dey_hedef >= 0 && dey_t < .38) {
			const int h = dey_hedef;
			dey_hedef = -1;
			sec(h);
			Ses::ui("daraq_otur", -16);
		}
	}
	if (at_t >= 0) {
		at_t += dt;
		if (at_t > .56 && !atildi) {
			atildi = true;
			(at_tustu ? tustu_say : qumbara)--;
			const Basis b = kam->get_global_basis();
			Qumbara::at(oyun, this, kam->get_global_position() - sutun(b, 2) * .55 - sutun(b, 0) * .12, -sutun(b, 2) * 15.5 + sutun(b, 1) * 3.4 + get_velocity() * .6, at_tustu);
		}
		if (at_t > .95) at_t = -1;
	}
}

/// Lazer məsafəölçən
void Oyuncu::lazer_yenile() {
	lazer_p = V_SONSUZ;
	if (!lazer) return;
	const Vector3 a = kam->get_global_position();
	const Sua h = oyun->xerite->isin(a, a - sutun(kam->get_global_basis(), 2) * 3500);
	lazer_m = h ? a.distance_to(h.position) : 0.0;
	if (h) lazer_p = h.position;
}
