#include "esger.h"

#include "esas.h"
#include "gulle_sistemi.h"
#include "hava.h"
#include "oyuncu.h"
#include "qumbara.h"
#include "ses.h"

#include <godot_cpp/classes/capsule_shape3d.hpp>

double Esger::son_q = -99.0;

namespace {
struct CedvelE;
HashMap<String, std::vector<Balistika::Setir>> &cedveller() { return kes<HashMap<String, std::vector<Balistika::Setir>>, CedvelE>(); }
int model_no = 0;
Basis fy(double a) { return Basis(V_UST, a); }
} // namespace

const char *Esger::hal_adi(Hal h) {
	static const char *A[HAL_SAY] = { "novbe", "subhe", "doyus", "teslim", "yerde", "izle", "dur", "get" };
	return A[h];
}
const char *Esger::faza_adi(Faza f) {
	static const char *A[FAZA_SAY] = { "", "diks", "qac", "gizli", "pik", "ates", "qayit", "aciq", "axtar", "at", "qacq", "yoxla" };
	return A[f];
}

Esger *Esger::yarat(Esas *oyun, int teref, const String &ad, const String &silah, int model) {
	Esger *e = memnew(Esger);
	e->dugum = e;
	e->oyun = oyun;
	e->teref = teref;
	e->ad = ad;
	e->silah = silah;
	e->bax_t = randf() * .25;
	e->dus_t = randf();
	e->radio_t = randf_range(5, 40);
	e->qum = randf() < .6 ? 1 : 0;
	e->set_collision_layer(2);
	e->set_collision_mask(1);
	e->set_floor_max_angle(deg_to_rad(52));
	e->set_floor_snap_length(.4);
	Ref<CapsuleShape3D> c = yeni<CapsuleShape3D>();
	c->set_radius(.22);
	c->set_height(1.7);
	e->cs = forma_qoy(e, c, V(0, .87, 0));
	e->govde = Govde::yarat(e, e, oyun, teref == 0, true, silah, model < 0 ? model_no : model);
	model_no++;
	e->add_child(e->govde);
	const Silah &S = SilahModel::S(silah);
	e->daraq = S.daraq;
	if (!cedveller().has(S.patron)) cedvel_qur(S.patron);
	return e;
}

void Esger::cedvel_qur(const String &p) {
	std::vector<double> m;
	for (int i = 0; i < 25; i++) m.push_back(i * 50.0);
	Balistika::KulekSaxla k{ Vector3() };
	cedveller()[p] = Balistika::cedvel(p, m);
}
Esger::Ucus Esger::ucus(const String &p, double d) {
	const std::vector<Balistika::Setir> &c = cedveller()[p];
	const double x = clampf(d / 50.0, 0, c.size() - 1.001);
	const int i = int(x);
	return { lerpf(c[i].dusme, c[i + 1].dusme, x - i), lerpf(c[i].t, c[i + 1].t, x - i) };
}

Vector3 Esger::goz() {
	if (RigidBody3D *c = govde->cisim_al(BAS)) return c->get_global_position();
	return get_global_position() + get_global_basis() * govde->goz_y;
}
Vector3 Esger::merkez() {
	if (RigidBody3D *c = govde->cisim_al(SINE)) return c->get_global_position();
	const double d = govde->durus;
	return get_global_position() + V(0, d <= 1 ? lerpf(1.2, .75, clampf(d, 0, 1)) : lerpf(.75, .2, d - 1), 0);
}
double Esger::sahe() {
	static const double A[3] = { .55, .32, .12 };
	return hal != YERDE ? A[durus] : .14;
}

// ---------- zərbə, qorxu, yara ----------
void Esger::bastir(double x) {
	if (x > .12 && basqi < 1.0) govde->diksin(clampf(x * 1.7, .2, .85));
	basqi = minf(basqi + x, 1.5);
}

void Esger::dalga(double kpa, const Vector3 &p) {
	beden.dalga(kpa);
	basqi = minf(basqi + kpa / 25.0, 1.8);
	xeber(p, 60);
	govde->diksin(minf(kpa / 12.0, 1));
	const Vector3 m = merkez(), yon = (m - p).normalized();
	if (beden.olu) {
		oldu(yon * minf(kpa * .5, 260), SINE, m);
		return;
	}
	if (kpa > 45 && hal != YERDE) yixil(yon * minf(kpa * .5, 160), SINE, m);
}

void Esger::zirehe(double e, const Gulle &b) {
	beden.zirehe_deydi(e);
	const Vector3 yon = b.v.normalized();
	govde->vurulma(yon, .75, SINE);
	bastir(.8);
	menbe(b);
	if (beden.sok > randf_range(.8, 1.5) && hal != YERDE) yixil(yon * 6, SINE, merkez());
}

void Esger::vuruldu(const Gulle &b, int zona, const Vector3 &imp, const Vector3 &p) {
	basqi = minf(basqi + .9, 1.5);
	menbe(b);
	if (beden.olu) {
		oldu(imp, zona, p);
		return;
	}
	govde->vurulma(imp.normalized(), clampf(.45 + imp.length() * .08, .45, 1), zona);
	const Hisse h = Zona::hisse(zona);
	// ağrı şoku: yarası ağır olan yıxılır və döyüşdən çıxır
	if (hal != YERDE && (beden.iflic || beden.hussuz || beden.ayaq < .2 || beden.sok > randf_range(.65, 1.5) || beden.agri > randf_range(.8, 1.5))) yixil(imp, zona, p);
	else if (h == BUD || h == BALDIR) durus = std::max(durus, 1);
	if (fe == ATES || fe == PIK || fe == ACIQ) kec(mvq ? QAYIT : DIKS, mvq ? .9 : .1);
}

void Esger::menbe(const Gulle &b) {
	Canli *s = canli_tap(b.sahib);
	if (s && s->teref != teref) xeber(s->yer(), b.bas.distance_to(get_global_position()) * .06);
}

/// Yaralı fiziki olaraq yıxılır (reqdoll), sonra özünə gəlib yarasını tutur və örtüyə sürünür
void Esger::yixil(const Vector3 &imp, int zona, const Vector3 &p) {
	hal = YERDE;
	nisan_t = 0;
	yerde_t = 0;
	fe = YOX;
	nis = false;
	yer_min = randf_range(1.1, 2.6);
	const double tn = beden.hussuz || beden.iflic ? .06 : randf_range(.30, .75);
	if ((!govde->cisim_var() && durus < 2) || beden.hussuz) {
		const Vector3 v = get_velocity(), n = p != V_SONSUZ ? p : merkez();
		const int z = govde->zonalar[zona] ? zona : int(SINE);
		sonda(this, [this, v, imp, z, n, tn]() { govde->reqdoll(v, imp, z, n, tn, true); });
	}
	durus = 2;
	set_velocity(Vector3());
	if (teref == 0) oyun->mesaj(ad, beden.yaralar.empty() ? "Yıxıldım!"_s : "Yaralandım! "_s + Beden::hisse_adi(beden.yaralar.back().hisse));
	oyun->itki(this);
}

void Esger::oldu(const Vector3 &imp, int zona, const Vector3 &p) {
	if (!is_physics_processing()) return;
	set_physics_process(false);
	cs->set_deferred("disabled", true);
	set_collision_layer(0);
	mvq = Movqe();
	fe = YOX;
	const int z = govde->zonalar[zona] ? zona : int(SINE);
	const bool ani = z == BAS || z == BOYUN || beden.iflic || beden.hussuz;
	const Vector3 v = get_velocity();
	const double tn = ani ? .04 : randf_range(.25, .85);
	sonda(this, [this, v, imp, z, p, tn]() { govde->reqdoll(v, imp, z, p, tn); });
	oyun->itki(this);
}

Vector3 Esger::yerde(double dt) {
	yerde_t += dt;
	surunme += dt;
	Yara *y = beden.sarinacaq();
	if (govde->cisim_var()) { // hələ yıxılır və ya huşsuzdur
		set_velocity(Vector3());
		if (govde->rd_t > yer_min && (govde->sakitdir() || govde->rd_t > 4.5) && !beden.hussuz) {
			const Vector3 c = govde->cisim_al(QARIN)->get_global_position();
			govde->reqdoll_bitir();
			Sua h = oyun->xerite->isin(c + V(0, .4, 0), c - V(0, 3, 0));
			Vector3 q = get_global_position();
			q.y = h ? h.position.y : real_t(oyun->xerite->y(c.x, c.z));
			set_global_position(q);
			baxis = get_rotation().y;
			govde->yara_tut = yara_zona();
		}
		return Vector3();
	}
	durus = 2;
	if (y && surunme > 6 && !beden.hussuz) {
		beden.sari(*y);
		surunme = 0;
		govde->yara_tut = yara_zona();
	}
	// yüngül yaralı və ya zirehinə dəymiş əsgər özünə gəlib döyüşə qayıda bilər
	if (yerde_t > 8 && !y && !beden.iflic && !beden.hussuz && beden.ayaq > .3 && beden.sok < .1 && beden.agri < .62 && beden.qan > 3.6) {
		yerde_t = 0;
		hal = teref == 0 ? IZLE : DOYUS;
		durus = 1;
		mvq = Movqe();
		fe = YOX;
		govde->yara_tut = Zona::YOX;
		if (teref == 0) oyun->mesaj(ad, "Ayağa qalxıram, davam edirəm."_s);
		return Vector3();
	}
	if (beden.hussuz || beden.iflic || beden.sok > .55 || son_yer == V_SONSUZ) return Vector3();
	goz_t -= dt; // açıqdadırsa örtüyə sürünür
	if (goz_t <= 0) {
		goz_t = 3.0;
		mvq = acigam(.25) ? movqe_tap(get_global_position(), 9) : Movqe();
	}
	if (mvq && !catdi(mvq.yer, .6)) return yeri(mvq.yer, .42);
	return Vector3();
}

int Esger::yara_zona() {
	const Yara *y = beden.sarinacaq();
	if (!y || y->hisse == BAS) return Zona::YOX;
	for (int z = 0; z < Zona::SAY; z++) // sol əl özünü tuta bilməz
		if (govde->zonalar[z] && Zona::hisse(z) == y->hisse && z != Zona::ad(SAID) && z != Zona::ad(BAZU)) return z;
	return Zona::YOX;
}

void Esger::xeber(const Vector3 &p, double xeta) {
	if (!doyuscu()) return;
	if (gorur && xeta > 3) return; // hədəfi özü görür, dolaşıq xəbər onu çaşdırmır
	son_yer = p + V(randfn(0, 1), 0, randfn(0, 1)) * xeta;
	son_vaxt = oyun->vaxt;
	if (teref == 1 && (hal == NOVBE || hal == SUBHE)) {
		const Hal y = xeta > 25 ? SUBHE : DOYUS;
		if (hal != y) {
			hal = y;
			kec(YOX, 0);
			yol_hedef = V_SONSUZ;
		}
	}
}

std::vector<Canli *> Esger::dusmenler() const {
	if (teref == 1) return oyun->dusmen_hedefleri();
	std::vector<Esger *> d = oyun->dusmenler();
	return { d.begin(), d.end() };
}
std::vector<Canli *> Esger::yoldaslar() const {
	if (teref == 0) return oyun->bizimkiler();
	std::vector<Esger *> d = oyun->dusmenler();
	return { d.begin(), d.end() };
}

// ---------- əsas dövr ----------
void Esger::_physics_process(double dt) {
	beden.yenile(dt);
	basqi = maxf(basqi - dt * .35, 0);
	if (beden.olu) {
		oldu(Vector3(), QARIN, merkez());
		return;
	}
	if (beden.hussuz && (hal != YERDE || !govde->cisim_var())) yixil();
	if (ev == V_SONSUZ) {
		ev = get_global_position();
		ev_y = baxis;
	}
	Vector3 ist;
	nis = false;
	govde->hazir = false;
	govde->baxilan = SONSUZ;
	govde->danis = SUSUR;
	if (hal == YERDE) {
		ist = yerde(dt);
	} else if (hal != TESLIM) {
		bax_t -= dt;
		if (bax_t <= 0) {
			bax_t = .2;
			bax(.2);
			yaxin();
		}
		ist = dusun(dt);
		nisan(dt);
		ates(dt);
		radio(dt);
		Yara *y = beden.sarinacaq();
		if (y && basqi < .2 && !gorur && (fe == YOX || fe == GIZLI)) {
			surunme += dt;
			if (surunme > 5) {
				beden.sari(*y);
				surunme = 0;
			}
		}
	}
	if (govde->cisim_var()) return;
	Vector3 v = get_velocity();
	Vector2 h = xz(v), i2;
	if (ist.length_squared() > .01 || ayril.length_squared() > .04) i2 = xz(ist + ayril);
	h = h.move_toward(i2, dt * (i2.length() > h.length() ? 6.5 : 9.0));
	v.x = h.x;
	v.z = h.y;
	const bool yerdedir = is_on_floor();
	v.y = yerdedir ? -1.0 : v.y - Balistika::G * dt;
	set_velocity(v);
	if (h.length_squared() > .002 || !yerdedir) move_and_slide();
	const double hiz = h.length();
	don(dt, hiz);
	ad_m += hiz * dt;
	if (ad_m > (hiz > 3.6 ? 1.45 : .74) && hiz > .5) {
		ad_m = 0;
		const Vector3 p = get_global_position();
		Ses::cal(p.y > Xerite::BAZA_Y - .1 && oyun->xerite->sebekede(p) ? "addimb" : "addim", p, hiz > 3.6 ? -4 : -13, 2.2);
	}
	govde->durus = move_toward(govde->durus, durus, dt * (durus < 2 && govde->durus <= 1 ? 2.4 : 1.5));
	if (govde->surgu_u >= 0) {
		govde->surgu_u += dt * SilahModel::S(silah).tempo / 60.0;
		if (govde->surgu_u > 1) govde->surgu_u = -1;
	}
	govde->doldur_u = doldur_t > 0 ? 1.0 - doldur_t / 3.4 : -1.0;
	if (hal == TESLIM) govde->poza(0, 0, false, dt);
	else govde->poza(hiz, meyl, nis && hiz < 3.6, dt);
}

/// Dayananda əvvəl göz, baş və silah dönür; fərq böyüyəndə ayaqlar yerini dəyişir
void Esger::don(double dt, double hiz) {
	const double ry = get_rotation().y, f = absf(angle_difference(ry, baxis));
	if (hiz > .5 || f > .62) don_ = true;
	else if (f < .07) don_ = false;
	if (don_) fir_y(this, rotate_toward(ry, baxis, dt * (hiz > .5 || nis ? 6.0 : 3.4) * clampf(f * 1.6, .25, 1.0)));
}

void Esger::bax(double dt) {
	const Vector3 g = goz();
	Canli *yax = nullptr;
	double ym = SONSUZ;
	const double by = get_rotation().y + govde->by;
	const Vector3 on = V(-std::sin(by), 0, -std::cos(by));
	Xerite *x = oyun->xerite;
	for (Canli *d : dusmenler()) {
		const uint64_t no = d->id();
		if (!d->canli()) {
			gorme.erase(no);
			continue;
		}
		const Vector3 q = d->merkez(), v = q - g;
		const double m = v.length();
		if (m > 650) continue;
		const double c = on.dot(yatay(v).normalized());
		const double *kohne = gorme.getptr(no);
		double a = kohne ? *kohne : 0.0;
		const double gk = (c < .1 && m > 4) || !(x->gorus(g, d->goz()) || x->gorus(g, q)) ? 0.0 : oyun->hava->gorunme(this, g, d, m);
		if (gk < .015) { // divar, yarpaq, tüstü və ya qatı duman bağlayır
			a = no != hedef ? maxf(a - dt * .25, 0) : maxf(minf(a, .95) - dt * .12, 0);
		} else {
			const double hiz = xz(d->suret()).length();
			const double r = 60.0 * std::sqrt(d->sahe()) / maxf(m, 3) * (1.0 + hiz * .45) * (hal == NOVBE ? .5 : 1.3) * lerpf(.35, 1, c) * gk;
			a = minf(a + r * dt, 2.0);
			Esger *de = d->esger();
			if (a >= 1.0) {
				if (m < ym && (!de || de->hal != YERDE)) {
					ym = m;
					yax = d;
				}
				if (teref == 0 && de) oyun->kesf_et(de);
			} else if (a > .45 && hal == NOVBE) {
				baxis = std::atan2(-v.x, -v.z);
				xeber(q, 30);
			}
		}
		gorme[no] = a;
	}
	gorur = yax != nullptr;
	if (yax) {
		if (hedef != yax->id()) nisan_t = 0;
		const bool yeni = oyun->vaxt - son_vaxt > 6;
		hedef = yax->id();
		son_yer = yax->yer();
		son_vaxt = oyun->vaxt;
		if (fe == AXTAR) kec(DIKS, randf_range(.1, .25));
		if (teref == 1 && hal != DOYUS) {
			hal = DOYUS;
			kec(YOX, 0);
			mvq = Movqe();
		}
		if (yeni) // səslə xəbər verir
			for (Canli *k : yoldaslar()) {
				Esger *e = k->esger();
				if (e && e != this && !e->gorur && e->yer().distance_to(yer()) < 32) e->xeber(son_yer, 2.5);
			}
		if (teref == 1 && !bildirildi && radio_t > 2.5) radio_t = randf_range(1.2, 2.5);
	}
	TypedArray<Node> qlar = get_tree()->get_nodes_in_group(SN("qumbara")); // yaxına düşən qumbaradan qaçır
	for (int i = 0; i < qlar.size(); i++) {
		Qumbara *q = Object::cast_to<Qumbara>(qlar[i]);
		if (!q) continue;
		const Vector3 v = get_global_position() - q->get_global_position();
		if (v.length() < 7.5 && q->t < 3.3 && fe != QACQ && fe != AT && q->get_linear_velocity().length() < 7 && x->gorunur(g, q->get_global_position() + V(0, .1, 0))) {
			axt = get_global_position() + yatay(v).normalized().rotated(V_UST, randfn(0, .4)) * 8;
			yolu.clear();
			kec(QACQ, maxf(q->t + .3, 1.0));
			govde->diksin(.7);
			if (teref == 0) oyun->mesaj(ad, "Qumbara!");
		}
	}
}

/// Yoldaşların içindən keçməmək üçün ayrılma
void Esger::yaxin() {
	ayril = Vector3();
	for (Canli *k : yoldaslar()) {
		if (k == this || k->beden.olu) continue;
		const Vector3 v = yatay(yer() - k->yer());
		const double m = v.length();
		if (m < .95 && m > .01) ayril += v / m * (.95 - m) * 1.4;
	}
}

void Esger::radio(double dt) {
	if (teref == 0) return;
	radio_t -= dt;
	if (radio_t > 0) return;
	radio_t = randf_range(22, 50);
	oyun->sualanma(get_global_position(), "radiostansiya");
	if (hal == DOYUS && son_yer != V_SONSUZ) {
		bildirildi = true;
		oyun->heyecan(son_yer, this);
	}
}

Vector3 Esger::dusun(double dt) {
	dus_t -= dt;
	fe_t -= dt;
	if (fe == QACQ) {
		if (fe_t <= 0) {
			kec(YOX, 0);
			return Vector3();
		}
		if (catdi(axt, .8) || fe_t < .55) {
			durus = 2;
			return Vector3();
		}
		durus = 0;
		return yeri(axt, 5.6);
	}
	if (teref == 0) return dost(dt);
	switch (hal) {
		case NOVBE: return novbe();
		case SUBHE: return subhe();
		case DOYUS:
			if (oyun->vaxt - son_vaxt > 55) {
				hal = SUBHE;
				kec(YOXLA, 14);
				return Vector3();
			}
			return doyus(dt);
		default: return Vector3();
	}
}

// ---------- sakit növbə və şübhə ----------
Vector3 Esger::novbe() {
	durus = 0;
	Esger *ys = nullptr; // dayananda yaxındakı yoldaşla söhbət edir
	for (Canli *c : yoldaslar()) {
		Esger *k = c->esger();
		if (k && k != this && k->hal == NOVBE && k->get_velocity().length() < .3 && k->canli() && k->yer().distance_to(yer()) < 3.4) {
			ys = k;
			break;
		}
	}
	if (marsrut.size() < 2) {
		if (!catdi(ev, 1.4) && !sabit) return yeri(ev, 1.3);
		if (ys && int(oyun->vaxt / 23.0 + std::min(sira, ys->sira)) % 3 > 0) {
			sohbet(ys);
			return Vector3();
		}
		if (dus_t <= 0) {
			dus_t = randf_range(6, 14);
			baxis = ev_y + randf_range(-1.1, 1.1);
		}
		return Vector3();
	}
	if (dus_t > 0) {
		if (ys && dus_t > 1.0) sohbet(ys);
		return Vector3();
	}
	if (catdi(marsrut[mi], 1.2)) {
		mi = (mi + 1) % marsrut.size();
		dus_t = randf() < .7 ? randf_range(3, 11) : 0.0;
	}
	return yeri(marsrut[mi], 1.32 + .05 * (sira % 3));
}
void Esger::sohbet(const Esger *k) {
	baxis = yaw(k->get_global_position());
	govde->danis = int(oyun->vaxt / 5.0 + (sira < k->sira ? 0 : 1)) % 2 == 0 ? DANISIR : DINLEYIR;
}

Vector3 Esger::subhe() {
	const double yas = oyun->vaxt - son_vaxt;
	govde->hazir = true;
	durus = 0;
	auto sakit = [this]() {
		hal = NOVBE;
		kec(YOX, 0);
	};
	if (son_yer == V_SONSUZ) {
		hal = NOVBE;
		return Vector3();
	}
	switch (fe) {
		case YOX:
			baxis = yaw(son_yer);
			durus = 1;
			kec(DIKS, randf_range(.4, 1.1));
			mvq = sabit ? Movqe() : movqe_tap(get_global_position(), 11);
			break;
		case DIKS:
			durus = 1;
			baxis = yaw(son_yer);
			if (fe_t <= 0) kec(mvq ? QAC : GIZLI, mvq ? 7 : randf_range(3, 6));
			break;
		case QAC:
			if (catdi(mvq.yer, .6) || fe_t <= 0) {
				kec(GIZLI, randf_range(3, 9));
				return Vector3();
			}
			return yeri(mvq.yer, 4.4);
		case GIZLI: // örtükdən dinləyir, sonra yarısı yoxlamağa gedir
			durus = std::fmod(oyun->vaxt + sira, 5) < 2.5 ? 1 : 0;
			baxis = yaw(son_yer) + std::sin(oyun->vaxt * .5 + sira) * .5;
			if (fe_t <= 0) {
				const bool cut = sira % 2 == 0;
				kec(cut || rol == ROL_DOLAN ? YOXLA : GIZLI, cut ? 45.0 : randf_range(4, 9));
				axt = son_yer;
			}
			if (yas > 34 && fe != YOXLA) sakit();
			break;
		case YOXLA:
			if (sabit || yas > 60 || fe_t <= 0) {
				sakit();
				return Vector3();
			}
			if (axt == V_SONSUZ) axt = son_yer;
			if (dus_t > 0) {
				baxis += std::sin(oyun->vaxt * 1.4 + sira) * .02;
				return Vector3();
			}
			if (catdi(axt, 2.5)) {
				dus_t = randf_range(1.5, 3.5);
				axt = son_yer + V(randf_range(-11, 11), 0, randf_range(-11, 11));
				return Vector3();
			}
			if (randf() < .004) dus_t = randf_range(.8, 2.0); // ara-sıra dayanıb dinləyir
			return yeri(axt, 1.75);
		default: kec(YOX, 0);
	}
	return Vector3();
}

// ---------- döyüş ----------
Esger::Taktika Esger::taktika() const {
	if (teref == 0) return hal == GET ? IRELI : BASDIR;
	if (rol == ROL_DOLAN) return DOLAN;
	static const Taktika T[3] = { BASDIR, IRELI, MUDAFIE };
	return T[sira % 3];
}
Movqe Esger::movqe_tap(const Vector3 &m, double r) {
	return oyun->xerite->movqe(get_global_position(), son_yer, m, r, [this](const Vector3 &p) { return xal(p); });
}

Vector3 Esger::doyus(double dt) {
	const Vector3 DAYAN;
	const double yas = oyun->vaxt - son_vaxt, uz = mes(son_yer);
	govde->hazir = fe != QAC;
	if ((fe != QAC && fe != AXTAR) || gorur) baxis = yaw(son_yer);
	if (gorur && uz < 9 && (fe == QAC || fe == GIZLI || fe == PIK || fe == AXTAR || fe == QAYIT)) kec(ACIQ, 1.6); // burun-buruna: yerindəcə atır
	switch (fe) {
		case YOX:
			kec(DIKS, randf_range(.10, .40));
			govde->diksin(.6);
			break;
		case DIKS:
			durus = basqi > .4 ? 1 : 0;
			if (fe_t <= 0) qerar();
			break;
		case QAC: {
			const double d = mes(mvq.yer);
			durus = 0;
			if (d < .6 && mvq.tip == Movqe::ACIQ) {
				mvq = Movqe();
				kec(ACIQ, randf_range(3, 6));
				return DAYAN;
			}
			if (d < .6) {
				durus = 1;
				gz_say = 0;
				kec(GIZLI, randf_range(.35, 1.2) + basqi * .8);
				return DAYAN;
			}
			if (fe_t <= 0) {
				qerar();
				return DAYAN;
			}
			if (basqi > 1.25 && d > 7 && !gorur && randf() < dt * 1.5) {
				kec(ACIQ, randf_range(1.2, 2.4));
				return DAYAN;
			}
			const double ty = yaw(son_yer);
			if (absf(angle_difference(get_rotation().y, ty)) < 1.3) govde->baxilan = ty;
			return yeri(mvq.yer, d > 2.2 ? 5.3 : 3.4);
		}
		case GIZLI:
			durus = 1;
			goz_t -= dt;
			if (goz_t <= 0) {
				goz_t = .6;
				if (!sabit && acigam(.6) && hereketde() < 3) {
					qerar();
					return DAYAN;
				}
			}
			if (daraq < SilahModel::S(silah).daraq * .45) doldur();
			if (fe_t <= 0 && doldur_t <= 0) {
				if (basqi > .8 && gz_say < 4) {
					gz_say++;
					fe_t = randf_range(.4, .9);
					return DAYAN;
				}
				if (qumbara_hazir(uz, yas)) return DAYAN;
				const Taktika t = taktika();
				if (!sabit && yas > 11 && t != MUDAFIE && axtaran() < 3 && teref == 1) {
					axt = son_yer;
					kec(AXTAR, 30);
					return DAYAN;
				}
				if (!sabit && (pik_say >= pik_maks || ((t == IRELI || t == DOLAN) && yas > 4)) && hereketde() < 2) {
					pik_maks = int(t != BASDIR ? randi_range(1, 3) : randi_range(2, 5));
					qerar();
					return DAYAN;
				}
				if (!mvq) {
					qerar();
					return DAYAN;
				}
				if (mvq.tip == Movqe::GOZLE) {
					pik_say++;
					fe_t = randf_range(2, 5);
					if (pik_say > 2 || acigam(1.2)) qerar();
				}
				if (!mvq || fe != GIZLI || mvq.tip == Movqe::GOZLE) return DAYAN;
				gz_say = 0;
				pik_d = mvq.tip == Movqe::YAN && randf() < .6 && oyun->xerite->gorunur(son_yer + V(0, 1.4, 0), mvq.pik + V(0, .95, 0)) ? 1 : 0;
				kec(PIK, 1.5);
			}
			return mvq ? addimla(mvq.yer, 1.5) : DAYAN;
		case PIK:
			durus = pik_d;
			nis = true;
			if (mes(mvq.pik) < .16 || fe_t <= 0) {
				kec(ATES, randf_range(1.5, 3.2));
				return DAYAN;
			}
			return addimla(mvq.pik, 1.8);
		case ATES:
			durus = pik_d;
			nis = true;
			if (gorur && basqi < .3 && fe_t < .3 && randf() < dt * 3) fe_t += .7;
			if (basqi > .85 || daraq <= 0 || (fe_t <= 0 && salvo == 0)) {
				pik_say++;
				kec(QAYIT, 1.6);
			}
			break;
		case QAYIT:
			durus = 1;
			if (!mvq) {
				qerar();
				return DAYAN;
			}
			if (mes(mvq.yer) < .2 || fe_t <= 0) {
				gz_say = 0;
				kec(GIZLI, randf_range(.6, 2.0) + basqi * 1.2);
				return DAYAN;
			}
			return addimla(mvq.yer, 2.3);
		case ACIQ: // örtük yoxdur: diz üstə və ya uzanıb atır
			nis = true;
			durus = uz < 12 ? 0 : (uz > 55 || basqi > .45 ? 2 : 1);
			if (daraq <= 0) doldur();
			if (fe_t <= 0 && salvo == 0 && doldur_t <= 0 && hereketde() < 3) qerar();
			if (fe_t < -4) qerar();
			break;
		case AXTAR:
			durus = 0;
			if (fe_t <= 0 || axt == V_SONSUZ) {
				kec(mvq ? GIZLI : DIKS, .5);
				return DAYAN;
			}
			if (dus_t > 0) {
				baxis += std::sin(oyun->vaxt * 1.7 + sira) * .025;
				return DAYAN;
			}
			if (catdi(axt, 2.2)) {
				dus_t = randf_range(.9, 2.2);
				axt = son_yer + V(randf_range(-10, 10), 0, randf_range(-10, 10));
				return DAYAN;
			}
			if (randf() < .006) dus_t = randf_range(.5, 1.1);
			return yeri(axt, 1.8);
		case AT:
			durus = 0;
			govde->hazir = false;
			if (1.35 - fe_t > .62 && !atilib) {
				atilib = true;
				qum--;
				const Basis b = get_global_basis();
				Qumbara::at(oyun, this, goz() + V(0, .25, 0) - sutun(b, 2) * .35 + sutun(b, 0) * .2, qv);
			}
			if (fe_t <= 0) kec(QAYIT, .5);
			break;
		default: kec(YOX, 0);
	}
	return DAYAN;
}

/// Növbəti mövqe: örtük + atəş imkanı + taktikaya uyğun istiqamət. Eyni anda ən çox iki nəfər yer dəyişir, qalanları örtür.
void Esger::qerar() {
	yolu.clear();
	pik_say = 0;
	pik_maks = int(randi_range(1, 4));
	const Vector3 p0 = get_global_position();
	if (sabit) {
		mvq = { true, p0, p0, Movqe::UST };
		kec(GIZLI, randf_range(.4, 1.2));
		return;
	}
	const Vector3 v = yatay(son_yer - p0);
	const double uz = v.length();
	const Vector3 yn = v / maxf(uz, .1);
	Vector3 q = p0;
	double r = 15.0;
	const Taktika t = taktika();
	const bool hc = (t == IRELI || t == DOLAN) && basqi < .9 && hereketde() < 2 && uz > 14;
	if (teref == 0) {
		const Vector3 dy = dayaq_yer();
		r = 13.0;
		if (hal == GET) q += yatay(emr_yer - p0).limit_length(14);
		else if (mes(dy) > 9) q = dy;
	} else if (hc) {
		q += (t == DOLAN ? yn.rotated(V_UST, (sira % 2 ? 1.0 : -1.0) * .95) : yn) * clampf(uz * .5, 6, 17);
		r = 16;
	}
	const Movqe kohne = mvq;
	mvq = movqe_tap(q, r);
	if (!mvq || (mvq.tip == Movqe::GOZLE && !hc)) {
		Movqe m2 = movqe_tap(p0, 24);
		if (m2) mvq = m2;
	}
	if (hal == GET && mvq && mvq.yer.distance_to(emr_yer) > p0.distance_to(emr_yer) + 6) mvq = Movqe();
	if (!mvq) {
		if (!acigam(.6)) {
			if (kohne && mes(kohne.yer) < 1 && kohne.tip != Movqe::ACIQ) mvq = kohne;
			else mvq = { true, p0, p0, Movqe::GOZLE };
			kec(GIZLI, randf_range(1.5, 4));
			return;
		}
		if ((hal == GET || hc) && basqi < .7 && fe != DIKS) { // örtük yoxdur: qısa qaçışla növbəti yerə, sonra uzanıb atəş
			const Vector3 w = yatay(hal == GET ? emr_yer - p0 : yn * 12.0);
			const double don = randf_range(-.4, .4), addim = minf(randf_range(8, 14), w.length());
			Vector3 p = p0 + w.normalized().rotated(V_UST, don) * addim;
			if (oyun->xerite->bos(p)) {
				p.y = oyun->xerite->y(p.x, p.z);
				mvq = { true, p, p, Movqe::ACIQ };
				kec(QAC, 5.5);
				return;
			}
		}
		kec(ACIQ, randf_range(2.2, 4.5));
		return;
	}
	const double d = mes(mvq.yer);
	if (d < .9) {
		kec(GIZLI, randf_range(.4, 1.3));
		return;
	}
	// real yol uzunluğu: divarın o tərəfindəki "yaxın" nöqtə bəzən 40 m dolanma deməkdir
	yolu = oyun->xerite->yol(p0, mvq.yer);
	yol_hedef = mvq.yer;
	yi = 0;
	double L = 0;
	Vector3 c = p0;
	for (const Vector3 &w : yolu) {
		L += c.distance_to(w);
		c = w;
	}
	if (L > d * 2.0 + 9 && !acigam(.6)) {
		mvq = { true, p0, p0, Movqe::GOZLE };
		kec(GIZLI, randf_range(1.5, 4));
		return;
	}
	kec(QAC, L / 2.8 + 3.0);
}

double Esger::xal(const Vector3 &p) const {
	for (Canli *k : yoldaslar()) {
		if (k == this || k->beden.olu) continue;
		const Esger *e = k->esger();
		if ((e && e->mvq && e->mvq.yer.distance_to(p) < 1.7) || k->yer().distance_to(p) < 1.3) return -99.0;
	}
	const double d = p.distance_to(son_yer);
	double x = -maxf(11.0 - d, 0) * .9;
	switch (taktika()) {
		case IRELI: x -= d * .09; break;
		case DOLAN: x += absf(xz(p - son_yer).angle_to(xz(ev - son_yer))) * 3.0 - d * .04; break;
		case MUDAFIE: x -= p.distance_to(ev) * .12; break;
		case BASDIR: break;
	}
	if (teref == 0) x -= p.distance_to(hal == GET ? emr_yer : dayaq_yer()) * .16;
	if (hal == GET) x -= maxf(p.distance_to(emr_yer) - get_global_position().distance_to(emr_yer) - 2.0, 0) * .7; // hücumda geriyə örtük axtarmır
	return x;
}
int Esger::hereketde() const {
	int n = 0;
	for (Canli *c : yoldaslar()) {
		Esger *k = c->esger();
		n += k && k != this && k->fe == QAC && k->doyuscu() && k->yer().distance_to(yer()) < 40;
	}
	return n;
}
int Esger::axtaran() const {
	int n = 0;
	for (Canli *c : yoldaslar()) {
		Esger *k = c->esger();
		n += k && k->fe == AXTAR && k->doyuscu();
	}
	return n;
}
/// Təhlükə bu hündürlükdəki bədənimi görürmü
bool Esger::acigam(double h) const { return son_yer != V_SONSUZ && oyun->xerite->gorunur(son_yer + V(0, 1.5, 0), get_global_position() + V(0, h, 0)); }

/// Qumbara: 38° bucaqla atış, sürət məsafədən hesablanır; yoldaş yaxındadırsa və ya tavan varsa atmır
bool Esger::qumbara_hazir(double uz, double yas) {
	if (qum <= 0 || uz < 13 || uz > 33 || yas > 7 || oyun->vaxt - son_q < 11 || (teref == 0 && !oyun->ates_icaze)) return false;
	for (Canli *k : yoldaslar())
		if (k->canli() && k->yer().distance_to(son_yer) < 11) return false;
	const Vector3 a = goz() + V(0, .25, 0), d = son_yer - a;
	const double x = xz(d).length() * .93, b = .663, pay = 2.0 * std::cos(b) * std::cos(b) * (x * std::tan(b) - d.y);
	if (pay <= 0) return false;
	const double v = std::sqrt(Balistika::G * x * x / pay);
	if (v > 21) return false;
	qv = yatay(d).normalized() * v * std::cos(b) + V(0, v * std::sin(b), 0);
	qv += V(randfn(0, .5), randfn(0, .3), randfn(0, .5));
	Vector3 o = a, w = qv; // yolun ilk yarısı boşdurmu
	for (int i = 0; i < 5; i++) {
		const Vector3 n = o + w * .22;
		w.y -= Balistika::G * .22;
		if (!oyun->xerite->gorunur(o, n)) return false;
		o = n;
	}
	son_q = oyun->vaxt;
	atilib = false;
	durus = 0;
	kec(AT, 1.35);
	govde->tek_hereket(K_AT, 1.0, true);
	return true;
}

// ---------- bizim dəstə ----------
Vector3 Esger::dayaq_yer() const {
	if (hal == IZLE) return oyun->oyuncu->get_global_position();
	return tut_yer != V_SONSUZ ? tut_yer : get_global_position();
}

Vector3 Esger::dost(double dt) {
	basdir_t -= dt;
	Oyuncu *o = oyun->oyuncu;
	govde->hazir = true;
	if (hal != son_hal) {
		son_hal = hal;
		mvq = Movqe();
		kec(YOX, 0);
		if (hal == DUR) tut_yer = get_global_position();
	}
	if (basdir_t > 0 && !gorur) {
		son_yer = basdir_yer - V(0, .4, 0);
		son_vaxt = oyun->vaxt;
	}
	if (vezife == Esas::TIBBCI && basqi < .6 && !(gorur && oyun->ates_icaze))
		if (Canli *x = yarali()) return mualice(x, dt);
	const bool temas = son_yer != V_SONSUZ && ((gorur && oyun->ates_icaze) || basqi > .3 || (oyun->ates_icaze && oyun->vaxt - son_vaxt < 7));
	if (hal == GET && catdi(emr_yer, 4.0)) {
		hal = DUR;
		son_hal = DUR;
		tut_yer = emr_yer;
		oyun->mesaj(ad, "Mövqedəyəm."_s);
	}
	if (temas && (hal == GET || mes(dayaq_yer()) < (temas_ ? 34.0 : 26.0))) {
		if (!temas_) {
			temas_ = true;
			mvq = Movqe();
			kec(YOX, 0);
		}
		return doyus(dt);
	}
	if (temas_) {
		temas_ = false;
		mvq = Movqe();
		kec(YOX, 0);
	}
	if (hal == GET) {
		durus = 0;
		return yeri(emr_yer, 3.4);
	}
	const double oy = o->get_rotation().y;
	if (hal == IZLE) {
		static const double X[4] = { -4.0, 4.0, -7.5, 7.5 }, Z[4] = { 3.5, 4.5, 8.0, 9.0 };
		const Vector3 q = o->get_global_position() + fy(oy) * V(X[sira % 4], 0, Z[sira % 4]);
		const double m = mes(q), os = xz(o->get_velocity()).length();
		gedir = m > (gedir ? 1.2 : 3.0);
		if (gedir) {
			dur_t = 0;
			durus = o->durus < 2 || m > 12 ? 0 : 2;
			if (o->durus == 1 && m < 12) durus = 1;
			return yeri(q, durus == 0 ? clampf(os + (m - 1.5) * .45, 1.3, 5.3) : (durus == 1 ? 1.7 : .55));
		}
	} else if (!catdi(tut_yer, 1.5)) {
		durus = 0;
		return yeri(tut_yer, 2.0);
	}
	// dayananda hərə öz sektoruna baxır, bir azdan diz üstə çökür
	dur_t += dt;
	durus = hal == IZLE && o->durus ? o->durus : (dur_t > 2.5 + sira ? 1 : 0);
	if (dus_t <= 0) {
		static const double SEKTOR[4] = { .55, -.55, 2.3, -2.3 };
		dus_t = randf_range(4, 9);
		baxis = oy + SEKTOR[sira % 4] + randf_range(-.35, .35);
	}
	return Vector3();
}

/// Tibbçi: 60 m-dəki ən yaxın yaralı (komandir daxil)
Canli *Esger::yarali() const {
	Canli *en = nullptr;
	double m = 60.0;
	for (Canli *b : oyun->bizimkiler()) {
		if (b == this || b->beden.olu || b->beden.iflic) continue;
		Esger *e = b->esger();
		if (!b->beden.sarinacaq_var() && !(e && e->hal == YERDE)) continue;
		const double d = b->merkez().distance_to(get_global_position());
		if (d < m) {
			m = d;
			en = b;
		}
	}
	return en;
}
Vector3 Esger::mualice(Canli *x, double dt) {
	Vector3 p = x->merkez();
	p.y = x->yer().y;
	if (!catdi(p, 1.3)) {
		durus = 0;
		mualice_t = 0;
		return yeri(p, catdi(p, 3) ? 2.2 : 5.0);
	}
	durus = 1;
	baxis = yaw(p);
	mualice_t += dt;
	govde->hazir = false;
	govde->baxilan = baxis;
	if (!govde->tek_var()) govde->tek_hereket(K_SARIMA, 1.0, true);
	if (mualice_t > 3.5) {
		mualice_t = 0;
		Beden &b = x->beden;
		if (Yara *y = b.sarinacaq()) {
			const Hisse h = y->hisse;
			b.sari(*y);
			oyun->mesaj(ad, vformat("%s: %s sarındı."_s, x->ad, Beden::hisse_adi(h)));
		} else { // ağrıkəsici
			b.agri *= .5;
			b.sok *= .3;
			if (Esger *e = x->esger()) e->yerde_t += 6;
		}
	}
	return Vector3();
}

// ---------- hərəkət ----------
double Esger::yaw(const Vector3 &p) const {
	const Vector3 v = get_global_position() - p;
	return std::atan2(v.x, v.z);
}
/// Qısa məsafədə dəqiq yerləşmə (yol axtarmadan)
Vector3 Esger::addimla(const Vector3 &p, double hiz) const {
	const Vector3 d = yatay(p - get_global_position());
	const double m = d.length();
	return m < .10 ? Vector3() : d / m * minf(hiz, m * 5.0);
}

Vector3 Esger::yeri(const Vector3 &p, double hiz) {
	const Vector3 p0 = get_global_position();
	if (yol_hedef.distance_to(p) > 1.2 || yolu.empty() || yol_hedef == V_SONSUZ) {
		yol_hedef = p;
		yolu = oyun->xerite->yol(p0, p);
		yi = 0;
	}
	while (yi + 1 < yolu.size() && catdi(yolu[yi], .45 + hiz * .05)) yi++;
	if (yi >= yolu.size()) return Vector3();
	Vector3 d = yatay(yolu[yi] - p0);
	const double m = d.length();
	const bool sonuncu = yi == yolu.size() - 1;
	if (sonuncu && m < .3) {
		yolu.clear();
		return Vector3();
	}
	d = d / maxf(m, .01);
	if (is_on_wall() && !oyun->xerite->sebekede(p0)) d = d.rotated(V_UST, sira % 2 ? .9 : -.9);
	// insan yerindəcə 90° dönə bilmir: istiqamət tədricən dəyişir, döngədə yavaşıyır
	const Vector3 h = yatay(get_velocity());
	double k = 1.0;
	if (h.length() > 1.2) {
		const double a = h.signed_angle_to(d, V_UST);
		k = clampf(1.25 - absf(a) * .55, .35, 1);
		if (m > 1.0) d = h.normalized().rotated(V_UST, clampf(a, -.32, .32));
	}
	if (!nis) baxis = std::atan2(-d.x, -d.z);
	if (sonuncu) k = minf(k, clampf(m * .8, .35, 1));
	return d * hiz * k * clampf(beden.ayaq, .2, 1) * lerpf(.6, 1, beden.gucu());
}

// ---------- atəş ----------
void Esger::doldur() {
	if (doldur_t > 0 || daraq >= SilahModel::S(silah).daraq) return;
	doldur_t = 3.4;
	ehtiyat = std::max(ehtiyat - 1, 0);
	salvo = 0;
	const Vector3 y = goz();
	Ses::cal("daraq_cix", y, -4, 3);
	sonra(this, 2.4, false, [y]() { Ses::cal("daraq_otur", y, -4, 3); });
}

void Esger::nisan(double dt) {
	double m = 0;
	if (nis && son_yer != V_SONSUZ) {
		Canli *hd = gorur ? canli_tap(hedef) : nullptr;
		const Vector3 q = hd ? hd->merkez() : (basdir_t > 0 ? basdir_yer : son_yer + V(0, 1.0, 0)), d = q - goz();
		baxis = std::atan2(-d.x, -d.z);
		m = std::atan2(double(d.y), double(xz(d).length()));
	}
	meyl = lerpf(meyl, m, clampf(dt * 9, 0, 1));
}

void Esger::ates(double dt) {
	ates_t = maxf(ates_t - dt, -dt);
	const Silah &s = SilahModel::S(silah);
	if (doldur_t > 0) {
		doldur_t -= dt;
		if (doldur_t <= 0) daraq = s.daraq;
		return;
	}
	if (daraq <= 0) {
		doldur();
		return;
	}
	if (!nis || fe == PIK || (teref == 0 && !oyun->ates_icaze)) {
		if (!nis) nisan_t = maxf(nisan_t - dt, 0);
		salvo = 0;
		return;
	}
	Vector3 nokte, hiz;
	double genis = 0;
	const double yas = oyun->vaxt - son_vaxt;
	Canli *hd = gorur ? canli_tap(hedef) : nullptr;
	if (hd && hd->canli()) {
		nisan_t += dt;
		nokte = hd->merkez();
		hiz = hd->suret();
		if (!oyun->xerite->gorunur(goz(), nokte)) nokte = hd->goz() - V(0, .06, 0);
	} else if (teref == 0 && basdir_t > 0) {
		nokte = basdir_yer;
		genis = .012;
		nisan_t = 1;
	} else if (son_yer != V_SONSUZ && yas < 6) { // basdırma: son gördüyü yerə, divarın arxasına da vurur
		nokte = son_yer + V(0, .9, 0);
		genis = .014;
		nisan_t += dt;
	} else {
		salvo = 0;
		return;
	}
	const Vector3 g = goz() - V(0, .08, 0), d = nokte - g;
	const double m = d.length();
	if (teref == 1 && m > (s.optikali() ? 600.0 : 230.0)) return; // optikasız avtomatın effektiv məsafəsindən uzağa atmır
	const double yw = std::atan2(-d.x, -d.z);
	if (absf(angle_difference(govde->lule_yaw(), yw)) > .09 + .8 / maxf(m, 4) || govde->nk < .75 || ates_t > 0 || (salvo == 0 && nisan_t < .30 + m / 260.0)) return;
	if (salvo == 0) {
		for (Canli *k : yoldaslar()) {
			if (k == this) continue;
			const Vector3 km = k->merkez(), q = parcada_yaxin(km, g, nokte);
			if (q.distance_to(km) < .8 && q.distance_to(nokte) > 1.5) {
				ates_t = .4;
				return;
			}
		}
		if (genis > 0 && !oyun->xerite->gorunur(g, g + d.normalized() * minf(m, 3.0))) { // burnunun qabağındakı divara atmır
			ates_t = .5;
			return;
		}
		if (s.surgulu || !s.avto) salvo_m = 1;
		else salvo_m = int(m < 45 ? randi_range(3, 6) : (m < 130 ? randi_range(2, 4) : randi_range(1, 2)));
	}
	static const double DAYAQ[3] = { 1.0, .75, .5 };
	const Ucus u = ucus(s.patron, m);
	Vector3 yon = (nokte + hiz * u.vaxt - V(0, u.dusme, 0) - g).normalized();
	double x = ((teref ? .0068 : .0030) + (teref ? .020 : .009) * std::exp(-nisan_t * .7) + .014 * basqi + genis) * lerpf(2.2, 1, beden.gucu()) * (2.0 - beden.qol) * (1.0 + .22 * salvo) * DAYAQ[durus];
	x += xz(get_velocity()).length() * .004;
	const Basis b = get_global_basis();
	const double s1 = randfn(0, x), s2 = randfn(0, x * .8);
	yon = (yon + sutun(b, 0) * s1 + V_UST * (s2 + .0016 * salvo)).normalized();
	const Vector3 agiz = g + yon * .55;
	oyun->gulleler->at(agiz, yon * Balistika::patron(s.patron).v0 * randfn(1, .008), s.patron, this, daraq % 4 == 0);
	govde->atis();
	if (s.surgulu) govde->surgu_u = 0.0;
	const Transform3D st = govde->silah_n->get_global_transform();
	oyun->gulleler->agiz_alovu(st * govde->hisse.agiz, yon, 1.0);
	const double g1 = randf_range(2.2, 3.4), g2 = randf_range(-.4, .8), g3 = randf_range(1.0, 1.9);
	oyun->gulleler->gilz_at(st * govde->hisse.gilz, sutun(b, 0) * g1 + sutun(b, 2) * g2 + V(0, g3, 0), s.patron, st.basis);
	Ses::ates(s.patron, agiz, false);
	oyun->ates_sesi(agiz, this);
	daraq--;
	salvo++;
	if (salvo >= salvo_m || daraq <= 0) {
		salvo = 0;
		ates_t = maxf(randf_range(.35, .95) + m / 420.0, s.surgulu ? 60.0 / s.tempo + .4 : 0.0);
	} else {
		ates_t += 60.0 / s.tempo;
	}
}

void Esger::teslim_ol() {
	hal = TESLIM;
	durus = 1;
	set_collision_layer(0);
	gorur = false;
	fe = YOX;
	mvq = Movqe();
	govde->silah_at();
	govde->teslim = true;
}
