#include "govde.h"

#include "esas.h"
#include "xerite.h"
#include "yer_silah.h"

#include <godot_cpp/classes/animation.hpp>
#include <godot_cpp/classes/animation_player.hpp>
#include <godot_cpp/classes/box_shape3d.hpp>
#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/capsule_shape3d.hpp>
#include <godot_cpp/classes/collision_shape3d.hpp>
#include <godot_cpp/classes/cone_twist_joint3d.hpp>
#include <godot_cpp/classes/hinge_joint3d.hpp>
#include <godot_cpp/classes/physics_material.hpp>
#include <godot_cpp/classes/viewport.hpp>

#include <memory>

const Basis Govde::R180(Vector3(-1, 0, 0), Vector3(0, 1, 0), Vector3(0, 0, -1));

namespace {
const Vector3 OL[HISSE_SAY] = { V(.165, .25, .20), V(.12, .09, .12), V(.35, .33, .25), V(.32, .30, .23), V(.105, .28, .105), V(.085, .27, .085), V(.165, .41, .175), V(.12, .42, .125) };
constexpr double KUTLE[HISSE_SAY] = { 5.0, 1.5, 24.0, 17.0, 2.2, 1.8, 8.0, 4.5 };
constexpr double TONUS[HISSE_SAY] = { 30, 0, 260, 0, 22, 12, 230, 190 };       ///< oynağı tutan əzələnin gücü
constexpr double YIXILMA[HISSE_SAY] = { 1.25, .1, 1.1, .6, 1.0, .9, .1, .1 };  ///< yıxılanda hissənin sürət payı
const char *KLIP_AD[K_SAY] = { "dur", "dur2", "dur3", "bax", "gozle", "bax2", "esebi", "danis", "danis2", "dinle", "yeri", "qac", "qac_tez", "axsa", "comel_yeri", "at", "sarima" };
constexpr Klip SAKIT[] = { K_DUR, K_DUR2, K_DUR3, K_BAX, K_GOZLE, K_BAX2, K_ESEBI, K_DUR3 };
const char *MODEL[3] = { "m01", "m03", "m04" };

struct Kes {
	HashMap<String, Ref<StandardMaterial3D>> mat;
	Ref<Animation> anim[3][K_SAY];
	bool anim_var[3] = {};
};
struct KesE;
Kes &k_() { return kes<Kes, KesE>(); }

Basis fy(double a) { return Basis(V_UST, a); }
Basis fx(double a) { return Basis(V_SAG, a); }
Basis fz(double a) { return Basis(V_ARXA, a); }

/// Zonanın reqdollda bağlandığı zona və oynağın sümüyü
int zona_valideyni(int z) {
	bool sag = Zona::teref(z) > 0;
	switch (Zona::hisse(z)) {
		case BAS: return SINE;
		case SINE: return QARIN;
		case BAZU: return SINE;
		case SAID: return Zona::ad(BAZU, sag);
		case BUD: return QARIN;
		case BALDIR: return Zona::ad(BUD, sag);
		default: return Zona::YOX;
	}
}
Sumuk zona_oynagi(int z) {
	int k = Zona::teref(z) > 0 ? SAG : SOL;
	switch (Zona::hisse(z)) {
		case BAS: return S_BOYUN;
		case SINE: return S_BEL1;
		case BAZU: return yanda(S_BAZU, k);
		case SAID: return yanda(S_SAID, k);
		case BUD: return yanda(S_BUD, k);
		default: return yanda(S_BALDIR, k);
	}
}
} // namespace

// ---------- qurulma ----------
Ref<StandardMaterial3D> Govde::reng(const String &ad, const Color &c, double kobud) {
	auto &mat = k_().mat;
	if (auto *m = mat.getptr(ad)) return *m;
	Ref<StandardMaterial3D> m = yeni<StandardMaterial3D>();
	m->set_albedo(c);
	m->set_roughness(kobud);
	mat[ad] = m;
	return m;
}

Ref<StandardMaterial3D> Govde::parca(const String &ad, const String &forma) {
	auto &mat = k_().mat;
	String k = ad + forma;
	if (auto *m = mat.getptr(k)) return *m;
	Ref<StandardMaterial3D> m = yeni<StandardMaterial3D>();
	String y = String("res://model/esger/") + ad;
	m->set_texture(BaseMaterial3D::TEXTURE_ALBEDO, yukle<Texture2D>(y + (forma.is_empty() ? String() : String("_") + forma) + ".jpg"));
	m->set_feature(BaseMaterial3D::FEATURE_NORMAL_MAPPING, true);
	m->set_texture(BaseMaterial3D::TEXTURE_NORMAL, yukle<Texture2D>(y + "_n.jpg"));
	m->set_texture(BaseMaterial3D::TEXTURE_ROUGHNESS, yukle<Texture2D>(y + "_r.jpg"));
	m->set_roughness(1.0);
	m->set_specular(.35);
	if (ad.ends_with("head")) {
		m->set_feature(BaseMaterial3D::FEATURE_SUBSURFACE_SCATTERING, true);
		m->set_subsurface_scattering_strength(.12);
		m->set_specular(.45);
	}
	mat[k] = m;
	return m;
}

Govde *Govde::yarat(Node3D *sahib, Canli *canli, Esas *oyun, bool dost, bool gorunen, const String &silah, int model) {
	Govde *g = memnew(Govde);
	g->sahib = sahib;
	g->canli = canli;
	g->oyun = oyun;
	g->gorunen = gorunen;
	g->model = model % 3;
	g->faz = randf();
	g->idl_t = randf() * 4;
	g->idl_son = randf_range(4, 9);
	g->nefes = randf() * 9;

	g->kok = memnew(Node3D);
	g->add_child(g->kok);
	g->kok->set_basis(R180);
	g->silah_n = memnew(Node3D);
	g->add_child(g->silah_n);

	String f = MODEL[g->model];
	Node *n = sehne_al(String("res://model/esger/") + f + ".glb")->instantiate();
	g->kok->add_child(n);
	g->sk = altlar<Skeleton3D>(n)[0];
	g->mesh = Object::cast_to<MeshInstance3D>(g->sk->get_child(0));
	g->s.qur(g->sk);
	AnimationPlayer *ap = altlar<AnimationPlayer>(n)[0];
	Kes &k = k_();
	if (!k.anim_var[g->model]) {
		for (int i = 0; i < K_SAY; i++) k.anim[g->model][i] = ap->get_animation(KLIP_AD[i]);
		k.anim_var[g->model] = true;
	}
	memdelete(ap);

	static const char *HISSELER[] = { "body", "head", "helmet", "equipment" };
	for (int i = 0; i < g->mesh->get_mesh()->get_surface_count(); i++) {
		Ref<StandardMaterial3D> m = i < 4 ? parca(f + "_" + HISSELER[i], i == 1 ? "" : (dost ? "d" : "e")) : reng("qara", R(.05, .05, .05), .6);
		g->mesh->set_surface_override_material(i, m);
	}
	if (!gorunen) g->mesh->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_SHADOWS_ONLY);
	g->zonalari_qur();
	g->silah_ver(silah);
	g->s.barmaq(SAG, TUTMA_SAG);
	g->s.barmaq(SOL, TUTMA_SOL);
	return g;
}

void Govde::silah_ver(const String &ad) {
	TypedArray<Node> kohne = silah_n->get_children();
	for (int i = 0; i < kohne.size(); i++) Object::cast_to<Node>(kohne[i])->queue_free();
	hisse = SilahHisse();
	silah = ad;
	S = nullptr;
	if (ad.is_empty()) return;
	S = &SilahModel::S(ad);
	hisse = SilahModel::yarat(silah_n, ad);
	if (!gorunen)
		for (MeshInstance3D *m : altlar<MeshInstance3D>(silah_n)) m->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_SHADOWS_ONLY);
}

void Govde::_ready() { poza(0, 0, false, .02); }

// ---------- zərbə zonaları ----------
void Govde::zonalari_qur() {
	auto z = [this](int no, Sumuk sumuk, const Vector3 &c, const Vector3 &ox) {
		const Vector3 on(0, 0, 1);
		Vector3 y = ox.normalized(), zz = -(on - y * on.dot(y)).normalized();
		Area3D *a = memnew(Area3D);
		a->set_collision_layer(4);
		a->set_collision_mask(0);
		a->set_monitoring(false);
		Maneler::mat_qoy(a, Mat::ET);
		a->set_meta(SN("zona"), no);
		a->set_meta(SN("govde"), this);
		CollisionShape3D *cs = memnew(CollisionShape3D);
		Ref<BoxShape3D> b = yeni<BoxShape3D>();
		b->set_size(OL[Zona::hisse(no)]);
		cs->set_shape(b);
		a->add_child(cs);
		add_child(a);
		zona_rid.push_back(a->get_rid());
		zonalar[no] = a;
		bag_s[no] = s.ix[sumuk];
		bag_t[no] = s.Rst(sumuk).affine_inverse() * Transform3D(Basis(y.cross(zz), y, zz), c);
	};
	z(BAS, S_BAS, V(0, 1.715, .025), V_UST);
	z(BOYUN, S_BOYUN, V(0, 1.555, .0), V_UST);
	z(SINE, S_BEL2, V(0, 1.345, .005), V_UST);
	z(QARIN, S_BEL, V(0, 1.03, .0), V_UST);
	for (int k = 0; k < 2; k++) {
		auto p = [&](Sumuk a) { return s.Rst(yanda(a, k)).origin; };
		auto uzuv = [&](Hisse h, Sumuk a, Sumuk b) { z(Zona::ad(h, k == SAG), yanda(a, k), (p(a) + p(b)) * .5, p(a) - p(b)); };
		uzuv(BAZU, S_BAZU, S_SAID);
		uzuv(SAID, S_SAID, S_EL);
		uzuv(BUD, S_BUD, S_BALDIR);
		uzuv(BALDIR, S_BALDIR, S_AYAQ);
	}
}

void Govde::zona_sil() {
	for (Area3D *&z : zonalar) {
		if (z) z->queue_free();
		z = nullptr;
	}
	zona_rid.clear();
}

// ---------- hərəkət yazıları ----------
/// Yazı bir dəfə kadr-kadr oxunur. Dövri yerişlərdə faza sol dabanın irəli nöqtəsindən başlayır ki, yeriş-qaçış keçidində ayaqlar qarışmasın.
const Govde::Yazi &Govde::yazi(Klip ad) {
	static std::unique_ptr<Yazi> T[3][K_SAY];
	std::unique_ptr<Yazi> &k = T[model][ad];
	if (k) return *k;
	Ref<Animation> a = k_().anim[model][ad];
	k = std::make_unique<Yazi>();
	const int n = int(maxi(int64_t(std::round(a->get_length() * 30)), 2));
	k->n = n;
	k->uz = n / 30.0;
	k->q.resize(size_t(n) * S_SAY);
	k->y.resize(n);
	for (int j = 0; j < S_SAY; j++) {
		int i = s.ix[j], tr = -1, tp = -1;
		Quaternion rq = sk->get_bone_rest(i).basis.get_rotation_quaternion();
		String bn = sk->get_bone_name(i);
		for (int t = 0; t < a->get_track_count(); t++) {
			if (String(a->track_get_path(t).get_concatenated_subnames()) != bn) continue;
			if (a->track_get_type(t) == Animation::TYPE_ROTATION_3D) tr = t;
			else if (a->track_get_type(t) == Animation::TYPE_POSITION_3D && j == 0) tp = t;
		}
		for (int f = 0; f < n; f++) k->q[size_t(f) * S_SAY + j] = tr >= 0 ? a->rotation_track_interpolate(tr, f / 30.0) : rq;
		if (j == 0)
			for (int f = 0; f < n; f++) k->y[f] = tp >= 0 ? a->position_track_interpolate(tp, f / 30.0) : sk->get_bone_rest(i).origin;
	}
	double en = -SONSUZ;
	k->bas = 0;
	for (int f = 0; f < n; f++) {
		for (int j = 0; j < S_SAY; j++) sk->set_bone_pose_rotation(s.ix[j], k->q[size_t(f) * S_SAY + j]);
		sk->set_bone_pose_position(0, k->y[f]);
		s.oxu();
		double z = s.G(S_AYAQ).origin.z - s.g[0].origin.z;
		if (z > en) {
			en = z;
			k->bas = f;
		}
	}
	return *k;
}

Vector3 Govde::yazi_oxu(const Yazi &k, double t, bool dovri, Poza &o) const {
	const int n = k.n;
	double x = t * 30.0;
	x = dovri ? fposmod(x, n) : clampf(x, 0, n - 1.001);
	int i0 = int(x) % n, i1 = dovri ? (i0 + 1) % n : int(mini(i0 + 1, n - 1));
	double f = x - int(x);
	const Quaternion *a = &k.q[size_t(i0) * S_SAY], *b = &k.q[size_t(i1) * S_SAY];
	for (int j = 0; j < S_SAY; j++) o[j] = a[j].slerp(b[j], f);
	return k.y[i0].lerp(k.y[i1], f);
}

/// P pozasına w çəkisi ilə qarışdır
void Govde::qat(Klip ad, double t, double w, bool dovri, bool ilk) {
	const Yazi &k = yazi(ad);
	if (ilk) {
		pp = yazi_oxu(k, t, dovri, P);
		return;
	}
	if (w < .01) return;
	Vector3 y = yazi_oxu(k, t, dovri, Q);
	for (int j = 0; j < S_SAY; j++) P[j] = P[j].slerp(Q[j], w);
	pp = pp.lerp(y, w);
}

/// Dayananda: ağırlığı ayaqdan ayağa keçirir, ətrafa baxır
void Govde::bosdur(double dt) {
	idl_t += dt;
	idl_son -= dt;
	idl_k = minf(idl_k + dt * 1.6, 1.0);
	Klip ist = K_YOX;
	if (danis == DANISIR) ist = std::fmod(idl_t, 16) < 8 ? K_DANIS : K_DANIS2;
	else if (danis == DINLEYIR) ist = K_DINLE;
	else if (nk > .5 || hazir) ist = K_DUR;
	bool sohbet = idl == K_DANIS || idl == K_DANIS2 || idl == K_DINLE;
	if ((ist != K_YOX && ist != idl) || (ist == K_YOX && (idl_son <= 0 || sohbet))) {
		idl0 = idl;
		idl0_t = idl_t;
		idl = ist != K_YOX ? ist : SAKIT[randi() % int64_t(std::size(SAKIT))];
		idl_t = randf() * 2;
		idl_k = 0;
		idl_son = randf_range(5, 11);
	}
}

void Govde::tek_hereket(Klip k, double guc, bool tam) { tek = { k, 0.0, yazi(k).uz, guc, tam }; }

// ---------- vəziyyətin qurulması ----------
/// Ayağın altındakı səth: relyefdə xəritədən, tikilidə gövdənin səviyyəsi
double Govde::yer_y(const Vector3 &p) const {
	double y = get_global_position().y;
	if (!oyun || !oyun->xerite) return y;
	double h = oyun->xerite->y(p.x, p.z);
	return absf(h - y) < .45 ? h : y;
}

/// Ayaq yerə bərkidilir, gövdə çox uzaqlaşanda və ya dönəndə addım atır
void Govde::dayaq(int k, const Vector3 &ist, double yaw, double dt) {
	Dayaq &d = ayaq[k], &o = ayaq[1 - k];
	if (d.u < 0) {
		double x = V2(ist.x - d.p.x, ist.z - d.p.z).length(), a = absf(angle_difference(d.y, yaw));
		d.xeta = x + a * .22;
		if ((x > .13 || a > .50) && o.u < 0 && d.xeta >= o.xeta - .02) {
			d.u = 0;
			d.p0 = d.p;
			d.y0 = d.y;
			d.T = clampf(.34 - x * .22, .17, .34);
		}
	}
	if (d.u >= 0) {
		d.u += dt / d.T;
		double q = smoothstep(0, 1, d.u);
		d.p = d.p0.lerp(ist, q);
		d.y = lerp_angle(d.y0, yaw, q);
		d.q = std::sin(clampf(d.u, 0, 1) * PI) * (.045 + .13 * minf(d.p0.distance_to(ist), .7));
		if (d.u >= 1) {
			d.u = -1;
			d.q = 0;
			d.xeta = 0;
		}
	}
}

void Govde::poza(double suret, double meyl, bool nisan, double dt) {
	if (!is_inside_tree() || rd != RD_YOX) return;
	gecikme += dt;
	Camera3D *km = get_viewport()->get_camera_3d();
	const Vector3 gp = get_global_position();
	double uzaq = km ? km->get_global_position().distance_to(gp) : 0.0;
	if (gorunen && dt < .5 && uzaq > 90 && km->get_fov() > 20) { // uzaqdakılar daha seyrək yenilənir
		gec++;
		if (gec % 3 != 0) return;
	}
	dt = minf(gecikme, .1);
	gecikme = 0;
	nefes += dt;
	const bool esg = canli != nullptr;
	const double gyaw = esg ? get_global_rotation().y : get_rotation().y;
	const double com = clampf(durus, 0, 1), uz = clampf(durus - 1, 0, 1);
	Vector2 hv;
	if (esg && suret > .1) {
		Vector3 v = get_global_basis().inverse() * canli->suret();
		hv = V2(v.x, -v.z);
	}
	hz = lerpf(hz, suret, clampf(dt * 9, 0, 1));
	mv = move_toward(mv, hz > .35 ? 1.0 : 0.0, dt * (hz > .35 ? 5.0 : 3.6));
	Vector2 iv = (hv - hv0) / maxf(dt, .001);
	hv0 = hv;
	meyl_i = meyl_i.lerp(iv.limit_length(9) * .022, clampf(dt * 7, 0, 1));

	// --- çəkilər ---
	nk = move_toward(nk, nisan ? 1.0 : 0.0, dt * (nisan ? 4.2 : 2.6));
	hk = move_toward(hk, hazir ? 1.0 : 0.0, dt * 3.0);
	dk = move_toward(dk, danis ? 1.0 : 0.0, dt * 2);
	qk = move_toward(qk, hz > 3.9 && !nisan ? 1.0 : 0.0, dt * 4.5);
	const double na = smoothstep(0, 1, nk), ha = maxf(smoothstep(0, 1, hk) * (1 - qk), na);
	const bool tab = S && S->tapanca;
	cekil = maxf(cekil - dt * 1.9, 0);
	const double ck = smoothstep(0, 1, cekil);
	tepme = maxf(tepme - dt * 11, 0);
	for (int i = 0; i < 2; i++) {
		sbv += (-sb * 210.0 - sbv * 13.0) * dt * .5;
		sb += sbv * dt * .5;
		cov += (-co * 120.0 - cov * 15.0) * dt * .5;
		co += cov * dt * .5;
	}

	// --- göz → baş → silah → gövdə → ayaq ardıcıllığı ---
	const double hed = esg ? canli->baxis_al(gyaw) : gyaw;
	const double ferq = clampf(angle_difference(gyaw, hed), -1.25, 1.25);
	ny = lerpf(ny, clampf(ferq, -.95, .95) * maxf(ha, .25), clampf(dt * 7.5, 0, 1));
	np = lerpf(np, meyl, clampf(dt * 10, 0, 1));
	bax_t -= dt;
	if (bax_t <= 0) {
		bax_t = randf_range(.5, 2.4);
		double gen = na > .5 ? .22 : (hazir ? .75 : .55);
		bax_y = randf() < .75 ? randfn(0, gen) : 0.0;
		bax_p = randfn(0, .07);
	}
	const bool ozu = !std::isfinite(baxilan);
	double hy = ozu ? ferq + bax_y * (1 - na) : angle_difference(gyaw, baxilan);
	by = lerpf(by, clampf(hy, -1.2, 1.2), clampf(dt * 8, 0, 1));
	bp = lerpf(bp, bax_p * (1 - na) + meyl * .5, clampf(dt * 6, 0, 1));

	// --- yazıların qarışığı ---
	bosdur(dt);
	if (idl0 == K_YOX || idl_k >= 1) {
		qat(idl, idl_t, 1, true, true);
	} else {
		qat(idl0, idl0_t + idl_t, 1, true, true);
		qat(idl, idl_t, smoothstep(0, 1, idl_k));
	}
	const bool geri = hv.y < -.2 && absf(hv.x) < 1.4 * absf(hv.y);
	double yon = donme;
	if (hz > .25 && hv.length() > .1) yon = geri ? std::atan2(-hv.x, -hv.y) : std::atan2(hv.x, hv.y);
	donme = lerp_angle(donme, clampf(yon, -1.65, 1.65), clampf(dt * 9, 0, 1));
	if (mv > .01 && uz < .9) {
		struct { Klip ad; double w, addim; } kl[3];
		int kn;
		const bool axs = esg && canli->beden.ayaq < .5;
		if (axs) {
			kl[0] = { K_AXSA, 1.0, .76 };
			kn = 1;
		} else {
			kl[0] = { K_YERI, 1.0, 1.50 };
			kl[1] = { K_QAC, clampf((hz - 1.6) / 1.4, 0, 1), 2.36 };
			kl[2] = { K_QAC_TEZ, clampf((hz - 3.4) / 2.2, 0, 1), 3.50 };
			kn = 3;
		}
		const double yavas = 1 - clampf((hz - 1.9) / 1.4, 0, 1);
		double dv = kl[0].addim;
		for (int i = 0; i < kn; i++) dv = lerpf(dv, kl[i].addim, kl[i].w);
		if (com > .3 && !axs) dv = lerpf(dv, 1.45 + .25 * clampf(hz - 1.4, 0, 2), com * yavas);
		faz = fposmod(faz + dt * maxf(hz, .35) / dv * (geri ? -1.0 : 1.0), 1.0);
		const double mq = smoothstep(0, 1, mv);
		auto yeris = [&](Klip ad, double w) {
			const Yazi &k = yazi(ad);
			qat(ad, (k.bas / double(k.n) + faz) * k.uz, w);
		};
		bool ilk = true;
		for (int i = 0; i < kn; i++) {
			if (kl[i].w <= .01) continue;
			yeris(kl[i].ad, kl[i].w * (ilk ? mq : 1.0));
			ilk = false;
		}
		double cw = com * yavas * mq;
		if (cw > .01 && !axs) yeris(K_COMEL_YERI, cw);
	}
	double ta = 0;
	if (tek_var()) {
		tek.t += dt;
		double w = smoothstep(0, .09, tek.t) * (1 - smoothstep(tek.uz - .22, tek.uz, tek.t)) * tek.guc;
		ta = tek.tam ? w : 0.0;
		Vector3 y = yazi_oxu(yazi(tek.ad), tek.t, false, Q);
		for (int j = 0; j < S_SAY; j++)
			if (tek.tam || (j > S_CANAQ && j < S_BUD)) P[j] = P[j].slerp(Q[j], w);
		if (tek.tam) pp = pp.lerp(y, w);
		if (tek.t >= tek.uz) tek = Tek();
	}
	for (int j = 0; j < S_SAY; j++) sk->set_bone_pose_rotation(s.ix[j], P[j]);
	sk->set_bone_pose_position(0, pp);
	s.oxu();

	// --- ayaqlar: yeriş yazısı və yerə bərkidilmiş dayaq ---
	const double mov = maxf(smoothstep(0, 1, mv) * (1 - uz), ta), kd = com * (1 - mov) * (1 - uz), pd = donme * .42 * mov;
	Vector3 ay[2];
	Basis ab[2];
	const Basis dq = fy(-pd), dt_ = fy(-donme);
	const Transform3D mw = get_global_transform() * Transform3D(R180, Vector3()), tersi = mw.affine_inverse();
	double cok = 0;
	const double gen = maxf(na, hk * .8);
	const Vector3 ist_p[2] = { V(.105, 0, .03).lerp(V(.125, 0, .19), gen).lerp(V(.13, 0, .27), com), V(-.105, 0, -.03).lerp(V(-.15, 0, -.17), gen).lerp(V(-.15, 0, -.40), com) };
	const double ist_y[2] = { .10, -.22 - .38 * ha * (1 - com) };
	for (int k = 0; k < 2; k++) {
		const Sumuk AY = yanda(S_AYAQ, k);
		const Transform3D fg = s.G(AY);
		const Vector3 nt = V(k == SOL ? .10 : -.10, 0, 0);
		const Vector3 a = dq * nt + dt_ * (fg.origin - nt);
		const Basis ba = fy(-donme * .75) * fg.basis, rf = s.Rst(AY).basis;
		if (uz >= .5) {
			ay[k] = a;
			ab[k] = ba;
			continue;
		}
		Vector3 dw = mw * V(ist_p[k].x, 0, ist_p[k].z);
		double dy = gyaw + ist_y[k] + ny * .25;
		Dayaq &d = ayaq[k];
		if (!d.var) {
			d = Dayaq();
			d.var = true;
			d.p = d.p0 = dw;
			d.y = d.y0 = dy;
		}
		if (mov > .85) {
			d.p = mw * a;
			d.y = gyaw - donme * .75;
			d.u = -1;
			d.q = 0;
		} else if (ayaq[0].var && ayaq[1].var) {
			dayaq(k, dw, dy, dt);
		}
		Vector3 pl = tersi * V(d.p.x, gp.y, d.p.z);
		pl.y = lerpf(.102, k == SAG ? .13 : .102, kd) + d.q;
		Basis pb = fy(angle_difference(gyaw, d.y)) * fx((k == SAG ? 1.05 * kd : 0.0) + d.q * 2.2) * rf;
		ay[k] = pl.lerp(a, mov);
		ab[k] = pb.orthonormalized().slerp(ba.orthonormalized(), mov);
		if (uzaq < 60) {
			double yh = yer_y(mw * ay[k]) - gp.y;
			ay[k].y += yh;
			cok = minf(cok, yh);
		}
	}

	// --- çanaq ---
	Transform3D pg = s.g[0];
	pg = Transform3D(dq * pg.basis, dq * pg.origin);
	pg.origin.y += -.36 * kd + cok * .8 - co - .13 * ck * (1 - com * .6) - .035 * maxf(na, hk) * (1 - com) * (1 - smoothstep(0, 1, mv)) + std::sin(nefes * 1.6) * .002;
	pg.origin.x -= sb.z * .10;
	pg.origin.z -= meyl_i.y * .10;
	pg.basis = fx((.07 * qk + .06 * mov * com) * (1 - uz)) * pg.basis;
	sk->set_bone_pose_position(0, pg.origin);
	s.g[0] = pg;
	s.fir(S_CANAQ, pg.basis);
	s.yer(S_BEL);
	if (uz > 0) { // sürünmə
		double sr = std::sin(faz * TAU);
		if (uz > .5) faz = fposmod(faz + suret * dt * .9, 1.0);
		for (int k = 0; k < 2; k++) {
			double i = k == SOL ? 1.0 : -1.0, c = maxf(sr * i, 0) * clampf(suret * 2, 0, 1);
			ay[k] = ay[k].lerp(V(i * (.20 + .16 * c), .12 + .26 * c, -.02), uz);
			ab[k] = ab[k].orthonormalized().slerp((fy(i * .7) * fx(1.1) * s.Rst(yanda(S_AYAQ, k)).basis).orthonormalized(), uz);
		}
	}

	// --- gövdə: silah istiqaməti, ivmə, zərbə, nəfəs ---
	const double yan = (tab ? -.05 : -.42) * ha * (1 - uz) + ny * .85;
	const double eg = (.05 + .10 * ha + .10 * com * (1 - mov) + .22 * com * mov + .13 * qk + .30 * ck) * (1 - uz) + std::sin(nefes * 1.6) * .010;
	const Basis hd = (fy(yan + sb.y) * fx(eg - np * .55 * na * (1 - uz) - .16 * uz + sb.x + clampf(meyl_i.y, -.2, .2)) * fz(sb.z + clampf(meyl_i.x, -.16, .16))).orthonormalized();
	const Basis hp = s.ferq(S_CANAQ).orthonormalized();
	const Sumuk bel[3] = { S_BEL, S_BEL1, S_BEL2 };
	Basis srb[3];
	for (int i = 0; i < 3; i++) srb[i] = s.ferq(bel[i]);
	const double klp = maxf(lerpf(.88, .22, ha) * (1 - uz) * (1 - .4 * ck), .30 * mov);
	for (int i = 0; i < 3; i++) { // yazının öz gövdə hərəkəti (yelləncək, nəfəs) saxlanır, üstünə döyüş duruşu qoyulur
		double p = (i + 1) / 3.0;
		Basis kl2 = fy(yan * p * (1 - ha)) * fx((eg * .6 + sb.x) * p) * fz(sb.z * p) * srb[i];
		Basis hd2 = hp.slerp(hd, p);
		s.yer(bel[i]);
		s.fir(bel[i], hd2.orthonormalized().slerp(kl2.orthonormalized(), klp) * s.Rst(bel[i]).basis);
	}
	for (int k = 0; k < 2; k++) s.yer(yanda(S_BUD, k));

	// --- baş ---
	const Transform3D sf = kok_yeri(uz);
	const Basis si = sf.basis.inverse();
	s.yer(S_BOYUN);
	const Basis bb = si * fy(lerpf(by, ny, na)) * fx(lerpf(bp, np, na) - .10 * na * (1 - uz) - .28 * ck + sb.x * .5) * fz(-.17 * na * (tab ? 0.0 : 1.0) + sb.z * .6) * R180;
	s.fir(S_BOYUN, s.ferq(S_BEL2).orthonormalized().slerp(bb.orthonormalized(), .5) * s.Rst(S_BOYUN).basis);
	s.yer(S_BAS);
	s.fir(S_BAS, bb * s.Rst(S_BAS).basis);
	for (int k = 0; k < 2; k++) {
		s.yer(yanda(S_KUREK, k));
		s.yer(yanda(S_BAZU, k));
	}
	for (int k = 0; k < 2; k++) {
		const double i = k == SOL ? 1.0 : -1.0;
		Vector3 yn = V(.8 * i, 0, .35);
		if (uz < .5) yn = (fy(ayaq[k].var ? angle_difference(gyaw, ayaq[k].y) * .7 : 0.0) * V(.06 * i, -.15, 1.0)).lerp(dq * V(.05 * i, -.15, 1.0), mov);
		s.iki(yanda(S_BUD, k), yanda(S_BALDIR, k), yanda(S_AYAQ, k), ay[k], yn, V_SAG);
		s.fir(yanda(S_AYAQ, k), ab[k]);
	}

	// --- silah və qollar ---
	const Vector3 goz = sf * (s.G(S_BAS) * (s.Rst(S_BAS).affine_inverse() * V(-.032, 1.686, .094)));
	goz_y = goz;
	kok->set_transform(sf);
	const bool kc = kec_k > 0;
	if (teslim) {
		teslim_ol();
	} else if (S && ta < .5) {
		silah_tut(sf, si, goz, na, uz);
		sol_el = (sf * s.G(S_EL)).affine_inverse() * silah_n->get_transform();
	} else if (S && tek.ad == K_SARIMA) {
		silah_n->set_transform(sf * s.G(S_BEL2) * (s.Rst(S_BEL2).affine_inverse() * Transform3D(fz(.55) * fx(-PI * .5) * fz(PI * .5), V(.02, 1.30, -.24))));
	} else if (S) {
		silah_n->set_transform(sf * s.G(S_EL) * sol_el);
	}
	if (kc) qarisdir(dt, sf);
	for (int z = 0; z < Zona::SAY; z++)
		if (zonalar[z]) zonalar[z]->set_transform(sf * s.g[bag_s[z]] * bag_t[z]);
}

/// Reqdolldan canlı vəziyyətə yumşaq keçid
void Govde::qarisdir(double dt, const Transform3D &sf) {
	kec_k = maxf(kec_k - dt / 1.15, 0);
	double w = smoothstep(0, 1, kec_k);
	Transform3D T = (get_global_transform() * sf).affine_inverse() * kec_p;
	for (int j = 0; j < S_SAY; j++) {
		int i = s.ix[j];
		Quaternion c = sk->get_bone_pose_rotation(i);
		if (i == 0) {
			sk->set_bone_pose_position(0, sk->get_bone_pose_position(0).lerp(T.origin, w));
			c = c.slerp(T.basis.orthonormalized().get_rotation_quaternion(), w);
		} else {
			c = c.slerp(kec_q[j], w);
		}
		sk->set_bone_pose_rotation(i, c);
	}
	s.oxu();
}

Transform3D Govde::kok_yeri(double uz) const {
	double u = smoothstep(0, 1, uz);
	return Transform3D(fx(-u * (PI * .5 - .06)) * R180, V(0, .075 * u + .25 * std::sin(u * PI), 1.30 * u));
}

void Govde::silah_tut(const Transform3D &sf, const Basis &si, const Vector3 &goz, double na, double uz) {
	const Silah &w = *S;
	const double tt = std::sin(nefes * 1.6) * .004, ty = std::sin(nefes * 1.1 + 1.0) * .003;
	const Basis bn = fy(ny + ty + sb.y * .7) * fx(np + tt + sb.x * -.5 + tepme * .030) * fz(sb.z * .5);
	const Vector3 on = goz + bn * V(0, -w.nh, -w.goz + tepme * .030);
	// sakit: lülə aşağı-sola; hazır: qundaq çiyində, lülə 30° aşağı; qaçışda silah sinədə
	const double sal = std::sin(faz * TAU * 2) * .035 * mv;
	Basis ba = w.tapanca ? fx(-.75) : fy(.62 + ny * .5) * fx(-.62 + sal * .6);
	Vector3 oa = goz + (w.tapanca ? V(-.02, -.42, -.24) : V(-.01, -.40 + sal * .3, -.17));
	const Basis hb = fy(ny + .10) * fx(-.50 + np * .5 + sal * .5);
	const Vector3 ho = goz + fy(ny) * V(.035, -.165, -w.goz + .015) + hb * V(0, -w.nh, 0) * .5;
	const double hw = smoothstep(0, 1, hk);
	ba = ba.orthonormalized().slerp(hb.orthonormalized(), hw);
	oa = oa.lerp(ho, hw);
	if (qk > 0) {
		ba = ba.orthonormalized().slerp((fy(1.0 + std::sin(faz * TAU) * .10) * fx(.45 + sal)).orthonormalized(), qk);
		oa = oa.lerp(goz + V(.02 + std::sin(faz * TAU) * .025, -.38 + sal * .5, -.18), qk);
	}
	const double k = maxf(na, uz);
	Tutus::Doldurma d;
	if (doldur_u >= 0) d = Tutus::doldurma(hisse, w, clampf(doldur_u, 0, 1), true, V(-.12, -.32, .10));
	Basis wb = ba.orthonormalized().slerp(bn.orthonormalized(), k);
	Vector3 wo = oa.lerp(on, k);
	if (d.egim > 0) {
		wb = wb * fx(.22 * d.egim) * fz(.25 * d.egim);
		wo += V(.03, -.05, .02) * d.egim;
	}
	silah_n->set_transform(Transform3D(wb, wo));
	const Transform3D ws = sf.affine_inverse() * silah_n->get_transform();
	const Tutus::El L = d.var ? d.sol : Tutus::sol(hisse, w);
	Tutus::El Rr = d.var ? d.sag : Tutus::sag(hisse, w);
	double sg = d.var ? d.surgu : (w.surgulu ? 0.0 : tepme), qx = 0;
	if (surgu_u >= 0) {
		Tutus::Surgu c = Tutus::surgu_cek(hisse, w, surgu_u);
		Rr = c.sag;
		sg = c.surgu;
		qx = c.qalx;
	}
	Tutus::hisseler(hisse, w, sg, qx);
	if (hisse.daraq) {
		hisse.daraq->set_transform(d.var ? d.daraq * hisse.daraq0 : hisse.daraq0);
		hisse.daraq->set_visible(d.var ? d.gor : true);
	}
	const Vector3 as = si * V_ALT, sgv = si * V_SAG;
	s.tut(SAG, ws * Rr.p, ws.basis * Rr.f, ws.basis * Rr.o, as + sgv * .55);
	if (yara_tut != Zona::YOX && !d.var) { // sol əl yaranı sıxır
		Transform3D z = s.g[bag_s[yara_tut]] * bag_t[yara_tut];
		Vector3 q = z * V(.02, 0, -.09);
		s.tut(SOL, q, (si * V(.8, -.4, 0)).normalized(), (z.origin - q).normalized(), as - sgv * .45);
	} else if (dk < .5) {
		s.tut(SOL, ws * L.p, ws.basis * L.f, ws.basis * L.o, as - sgv * .45);
	}
}

void Govde::teslim_ol() {
	for (int k = 0; k < 2; k++) {
		double i = k == SOL ? 1.0 : -1.0;
		Vector3 b = s.G(S_BAS) * (s.Rst(S_BAS).affine_inverse() * V(i * .10, 1.73, -.06));
		s.tut(Yan(k), b, V(-i * .6, .5, -.4), V(-i * .4, 0, .9), V(i, .1, -.1));
	}
}

// ---------- zərbəyə reaksiya ----------
void Govde::vurulma(const Vector3 &yon, double guc, int zona) {
	Vector3 l = get_global_basis().inverse() * yon;
	double g = clampf(guc, .1, 1.0), tr = randf() < .5 ? -1.0 : 1.0;
	double sag = Zona::teref(zona) ? double(Zona::teref(zona)) : tr;
	switch (Zona::hisse(zona)) {
		case BUD:
		case BALDIR:
			cov += 2.6 * g;
			sbv += V(3.0, 1.0 * sag, 3.4 * sag) * g;
			break;
		case BAZU:
		case SAID:
			sbv += V(1.4, -6.5 * sag, 2.0 * sag) * g;
			cov += .7 * g;
			break;
		case BAS: sbv += V(-l.z * 7.0, l.x * 5.0, l.x * 4.0) * g; break;
		default:
			sbv += V(4.5 * g - l.z * 3.0, 2.0 * tr, l.x * 4.0) * g;
			cov += 1.6 * g;
	}
	cekil = maxf(cekil, .55 * g);
}
void Govde::diksin(double x) {
	cekil = clampf(maxf(cekil, x), 0, 1);
	sbv += V(randf_range(.5, 1.6), randf_range(-1, 1), randf_range(-1, 1)) * x;
}
void Govde::atis() {
	tepme = 1.0;
	sbv += V(-.55, randf_range(-.15, .35), randf_range(-.2, .2));
}

// ---------- reqdoll ----------
void Govde::reqdoll(const Vector3 &suret, const Vector3 &impuls, int zona, const Vector3 &nokte, double tonus, bool muv) {
	if (rd != RD_YOX) {
		if (!muv && muveqqeti) {
			muveqqeti = false;
			zona_sil();
			if (S) silah_at();
		}
		return;
	}
	silah_el = (sk->get_global_transform() * s.G(S_EL_R)).affine_inverse() * silah_n->get_global_transform();
	muveqqeti = muv;
	ton_T = maxf(tonus, .01);
	kec_k = 0;
	oynaqlar.clear();
	ton.clear();
	rd = RD_VAR;
	Node *dunya = sahib->get_parent();
	for (int z = 0; z < Zona::SAY; z++) {
		if (z == BOYUN || !zonalar[z]) continue;
		const Hisse h = Zona::hisse(z);
		RigidBody3D *r = memnew(RigidBody3D);
		r->set_mass(KUTLE[h]);
		r->set_collision_layer(8);
		r->set_collision_mask(1);
		CollisionShape3D *cs = memnew(CollisionShape3D);
		Ref<CapsuleShape3D> c = yeni<CapsuleShape3D>();
		if (h == SINE || h == QARIN) {
			c->set_radius(.125);
			c->set_height(.36);
			fir_z(cs, PI * .5);
		} else {
			double rad = minf(OL[h].x, OL[h].z) * .5;
			c->set_radius(rad);
			c->set_height(maxf(OL[h].y, rad * 2.02));
		}
		cs->set_shape(c);
		r->add_child(cs);
		r->set_linear_damp(.1);
		r->set_angular_damp(2.2);
		r->set_use_continuous_collision_detection(true);
		Ref<PhysicsMaterial> pm = yeni<PhysicsMaterial>();
		pm->set_friction(.95);
		r->set_physics_material_override(pm);
		dunya->add_child(r);
		r->set_global_transform(zonalar[z]->get_global_transform().orthonormalized());
		r->set_linear_velocity(suret);
		cisim[z] = r;
	}
	for (int z = 0; z < Zona::SAY; z++) {
		const int v = zona_valideyni(z);
		if (!cisim[z] || v == Zona::YOX) continue;
		const Hisse h = Zona::hisse(z);
		const Vector3 yer = (sk->get_global_transform() * s.G(zona_oynagi(z))).origin;
		const Basis b = cisim[z]->get_global_basis(), pb = cisim[v]->get_global_basis();
		Joint3D *j;
		if (h == SAID || h == BALDIR) {
			HingeJoint3D *hj = memnew(HingeJoint3D);
			j = hj;
			hj->set_flag(HingeJoint3D::FLAG_USE_LIMIT, true);
			dunya->add_child(j);
			j->set_global_transform(Transform3D(Basis(sutun(b, 1), sutun(b, 2), sutun(b, 0)), yer)); // z oxu = zonanın x oxu
			// cari bükülmədən başlayaraq qalan hərəkət həddi
			double cari = sutun(pb, 1).signed_angle_to(sutun(b, 1), sutun(pb, 0));
			double asagi = h == BALDIR ? -2.3 : -.05, yuxari = h == BALDIR ? .05 : 2.3;
			hj->set_param(HingeJoint3D::PARAM_LIMIT_LOWER, minf(-(yuxari - cari), -.02));
			hj->set_param(HingeJoint3D::PARAM_LIMIT_UPPER, maxf(cari - asagi, .02));
		} else {
			ConeTwistJoint3D *cj = memnew(ConeTwistJoint3D);
			j = cj;
			dunya->add_child(j);
			j->set_global_transform(Transform3D(b * fz(PI * .5), yer));
			cj->set_param(ConeTwistJoint3D::PARAM_SWING_SPAN, h == BUD || h == BAZU ? .85 : .4);
			cj->set_param(ConeTwistJoint3D::PARAM_TWIST_SPAN, .35);
		}
		oynaqlar.push_back(kimlik(j));
		ton.push_back({ z, v, (pb.inverse() * b).orthonormalized(), TONUS[h] * randf_range(.55, 1.0) });
		j->set_node_a(cisim[v]->get_path());
		j->set_node_b(cisim[z]->get_path());
		j->set_exclude_nodes_from_collision(true);
	}
	// bir ayağın dayağı birinci itir, gövdə o tərəfə aşır
	const Hisse zh = Zona::hisse(zona);
	int zeif = randf() < .5 ? -1 : 1;
	if (zh == BUD || zh == BALDIR) zeif = Zona::teref(zona);
	for (Tonus &x : ton) {
		Hisse h = Zona::hisse(x.z);
		if ((h == BUD || h == BALDIR) && Zona::teref(x.z) == zeif) x.guc *= .18;
	}
	Vector3 yn = yatay(impuls);
	yn = yn.length() > .5 ? yn.normalized() : Vector3();
	yn = yn * .55 + get_global_basis() * V(.5 * zeif, 0, randf_range(-.7, .5));
	if (suret.length() > 1.5) yn = suret.normalized() * .6;
	for (int z = 0; z < Zona::SAY; z++)
		if (cisim[z]) cisim[z]->set_linear_velocity(cisim[z]->get_linear_velocity() + yn * YIXILMA[Zona::hisse(z)] * (tonus > .1 ? 1.0 : .35));
	if (S && !teslim && !muv) silah_at(suret + V(0, .4, 0));
	RigidBody3D *hc = cisim[zona] ? cisim[zona] : cisim[SINE];
	hc->apply_impulse(impuls, nokte - hc->get_global_position());
	if (!muv) zona_sil();
	rd_t = 0;
	set_process(true);
	set_physics_process(true);
	s.barmaq(SAG, BOS_EL);
	s.barmaq(SOL, BOS_EL);
}

/// Əzələ tonusu: oynaqlar bir müddət duruşu saxlamağa çalışır, sonra boşalır
void Govde::_physics_process(double dt) {
	if (rd != RD_VAR) {
		set_physics_process(false);
		return;
	}
	rd_t += dt;
	const double k = 1.0 - smoothstep(ton_T * .25, ton_T, rd_t), sn = rd_t > ton_T ? .035 : 1.0; // sonra yalnız passiv sərtlik qalır
	for (const Tonus &x : ton) {
		RigidBody3D *c = cisim[x.z], *p = cisim[x.v];
		Quaternion q = (p->get_global_basis() * x.b * c->get_global_basis().inverse()).orthonormalized().get_rotation_quaternion();
		if (q.w < 0) q = -q;
		Vector3 t = Vector3(q.x, q.y, q.z) * 2.0 * x.guc * maxf(k, sn * .5) - (c->get_angular_velocity() - p->get_angular_velocity()) * (x.guc * .016 * maxf(k, .25));
		c->apply_torque(t);
		p->apply_torque(-t);
	}
}

bool Govde::sakitdir() const {
	return rd == RD_VAR && cisim[SINE]->get_linear_velocity().length() < .35 && cisim[QARIN]->get_linear_velocity().length() < .35;
}

void Govde::oynaqlari_sil() {
	for (uint64_t id : oynaqlar)
		if (Node *j = obyekt<Node>(id)) j->queue_free();
	oynaqlar.clear();
}
void Govde::cisimleri_sil() {
	for (RigidBody3D *&c : cisim) {
		if (c) c->queue_free();
		c = nullptr;
	}
	ton.clear();
}

void Govde::reqdoll_bitir() {
	cisimden();
	kec_p = sk->get_global_transform() * s.g[0];
	for (int j = 0; j < S_SAY; j++) kec_q[j] = sk->get_bone_pose_rotation(s.ix[j]);
	Vector3 v = yatay(cisim[SINE]->get_global_position() - cisim[QARIN]->get_global_position());
	if (v.length() < .05) v = -sutun(get_global_basis(), 2);
	v = v.normalized();
	sahib->set_global_position(V(kec_p.origin.x, sahib->get_global_position().y, kec_p.origin.z) + v * .35);
	fir_y(sahib, std::atan2(-v.x, -v.z));
	oynaqlari_sil();
	cisimleri_sil();
	rd = RD_YOX;
	ayaq[0] = ayaq[1] = Dayaq();
	kec_k = 1.0;
	durus = 2.0;
	set_process(false);
	set_physics_process(false);
	s.barmaq(SAG, TUTMA_SAG);
	s.barmaq(SOL, TUTMA_SOL);
}

YerSilah *Govde::silah_at(const Vector3 &v) {
	if (!S) return nullptr;
	YerSilah *y = YerSilah::yarat(silah, canli);
	sahib->get_parent()->add_child(y);
	y->set_global_transform(silah_n->get_global_transform().orthonormalized());
	y->set_linear_velocity(v);
	y->set_angular_velocity(V(1, .5, 2));
	silah_ver(String());
	return y;
}

/// Sümükləri fiziki cisimlərdən oxu
void Govde::cisimden() {
	const Transform3D t = sk->get_global_transform().affine_inverse();
	Transform3D B[Zona::SAY];
	for (int z = 0; z < Zona::SAY; z++)
		if (cisim[z]) B[z] = t * cisim[z]->get_global_transform() * bag_t[z].affine_inverse();
	for (int i : s.ix) {
		int z = Zona::YOX;
		for (int x = 0; x < Zona::SAY; x++)
			if (cisim[x] && bag_s[x] == i) z = x;
		if (z != Zona::YOX) {
			Transform3D p = s.val[i] >= 0 ? s.g[s.val[i]] : Transform3D(), y = p.affine_inverse() * B[z];
			sk->set_bone_pose_rotation(i, y.basis.orthonormalized().get_rotation_quaternion());
			if (i == s.ix[S_BEL]) sk->set_bone_pose_position(i, y.origin);
			s.g[i] = p * sk->get_bone_pose(i);
		} else if (i == 0) {
			Transform3D q = B[QARIN] * (s.Rst(S_BEL).affine_inverse() * s.r[0]);
			sk->set_bone_pose_position(0, q.origin);
			sk->set_bone_pose_rotation(0, q.basis.orthonormalized().get_rotation_quaternion());
			s.g[0] = q;
		} else {
			s.g[i] = s.g[s.val[i]] * sk->get_bone_pose(i);
		}
	}
}

void Govde::_process(double) {
	if (rd != RD_VAR) {
		set_process(false);
		return;
	}
	cisimden();
	if (muveqqeti) {
		for (int z = 0; z < Zona::SAY; z++)
			if (cisim[z] && zonalar[z]) zonalar[z]->set_global_transform(cisim[z]->get_global_transform());
		if (S) silah_n->set_global_transform(sk->get_global_transform() * s.G(S_EL_R) * silah_el);
	}
	if (rd_t > 14 && !muveqqeti) { // cisim yerdə qalır, fizikası dayanır
		oynaqlari_sil();
		cisimleri_sil();
		rd = RD_BITDI;
		set_process(false);
	}
}
