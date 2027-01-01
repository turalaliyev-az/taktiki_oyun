#include "gulle_sistemi.h"

#include "dron.h"
#include "esas.h"
#include "govde.h"
#include "hava.h"
#include "manee.h"
#include "oyuncu.h"
#include "ses.h"
#include "silah_model.h"
#include "sua.h"
#include "tustu.h"
#include "xerite.h"

#include <godot_cpp/classes/capsule_shape3d.hpp>
#include <godot_cpp/classes/curve.hpp>
#include <godot_cpp/classes/curve_texture.hpp>
#include <godot_cpp/classes/gradient.hpp>
#include <godot_cpp/classes/gradient_texture1_d.hpp>
#include <godot_cpp/classes/quad_mesh.hpp>

namespace {
constexpr uint32_t MASKA = 1 | 4;
constexpr uint32_t SILAHSIZ = BUTUN_QATLAR & ~2u; ///< 2-ci qat: birinci şəxsin silahı
using PPM = ParticleProcessMaterial;
using BM = BaseMaterial3D;

/// Materiala görə zərbə: toz rəngi, tozun gücü, qırıq rəngi, qırıq sayı payı, qırıq ölçüsü
struct Zerbe { Color toz; double guc; Color qir; double pay, olcu; };
const Zerbe &zerbe(Mat m) {
	static const Zerbe beton = { R(.60, .585, .555), 1.0, R(.62, .60, .57), 1.0, .020 }, kerpic = { R(.70, .47, .37), 1.0, R(.55, .30, .22), 1.0, .022 },
					   torpaq = { R(.58, .50, .39), 1.45, R(.30, .24, .17), 1.0, .020 }, qum = { R(.74, .65, .49), 1.3, R(.52, .43, .30), .7, .018 },
					   agac = { R(.60, .50, .38), .55, R(.70, .54, .34), 1.0, .026 }, polad = { R(.50, .49, .47), .40, R(.30, .30, .30), .25, .010 },
					   suse = { R(.85, .90, .92), .35, R(.82, .92, .95), 1.0, .016 }, su = { R(.80, .86, .88), 1.1, R(.88, .93, .95), 1.0, .030 },
					   et = { R(.42, .37, .30), .45, R(.25, .02, .02), 0.0, .01 };
	switch (m) {
		case Mat::KERPIC: return kerpic;
		case Mat::TORPAQ: return torpaq;
		case Mat::QUM: return qum;
		case Mat::AGAC: return agac;
		case Mat::POLAD: return polad;
		case Mat::SUSE: return suse;
		case Mat::SU: return su;
		case Mat::ET: return et;
		default: return beton;
	}
}

void param(const Ref<PPM> &m, PPM::Parameter p, double a, double b) {
	m->set_param_min(p, a);
	m->set_param_max(p, b);
}
Ref<GradientTexture1D> renq_kecidi(const Color &a, const Color &b, double orta = -1, const Color &c = Color()) {
	Ref<Gradient> g = yeni<Gradient>();
	g->set_color(0, a);
	g->set_color(1, b);
	if (orta >= 0) g->add_point(orta, c);
	Ref<GradientTexture1D> t = yeni<GradientTexture1D>();
	t->set_gradient(g);
	return t;
}
Ref<StandardMaterial3D> alov_m(const char *tx, const Vector2 &ol, const Vector2 &yer) {
	Ref<StandardMaterial3D> m = yeni<StandardMaterial3D>();
	m->set_shading_mode(BM::SHADING_MODE_UNSHADED);
	m->set_transparency(BM::TRANSPARENCY_ALPHA);
	m->set_blend_mode(BM::BLEND_MODE_ADD);
	m->set_cull_mode(BM::CULL_DISABLED);
	m->set_texture(BM::TEXTURE_ALBEDO, yukle<Texture2D>(String(GulleSistemi::FX) + tx + ".png"));
	m->set_albedo(R(1.9, 1.7, 1.45));
	m->set_uv1_scale(V(ol.x, ol.y, 1));
	m->set_uv1_offset(V(yer.x, yer.y, 0));
	return m;
}
Ref<QuadMesh> kvadrat(double en, double hund, const Ref<Material> &m) {
	Ref<QuadMesh> q = yeni<QuadMesh>();
	q->set_size(V2(en, hund));
	q->set_material(m);
	return q;
}
Ref<PPM> prosesi(GPUParticles3D *p) { return p->get_process_material(); }

struct Izler { HashMap<String, std::pair<Ref<Texture2D>, Ref<Texture2D>>> t; };
struct IzE;
} // namespace

// ---------- hazırlıq ----------
void GulleSistemi::_ready() {
	for (int i = 0; i < 56; i++) toz.d.push_back(zerre("bulud", 7, 2.1, 1.45, false, .85));
	for (int i = 0; i < 48; i++) qir.d.push_back(zerre("parca", 14, 1.1, 1.0, true, .92));
	for (int i = 0; i < 20; i++) qan.d.push_back(zerre("qan", 7, .55, .30, false, .95));
	for (int i = 0; i < 20; i++) { // qığılcım: uçuş istiqamətinə uzanan işıqlı xətlər
		GPUParticles3D *p = zerre(nullptr, 12, .38, 1.0, false, .95);
		Ref<PPM> m = prosesi(p);
		m->set_gravity(V(0, -9.8, 0));
		param(m, PPM::PARAM_DAMPING, 2, 5);
		param(m, PPM::PARAM_INITIAL_LINEAR_VELOCITY, 4, 15);
		m->set_spread(48);
		m->set_particle_flag(PPM::PARTICLE_FLAG_ALIGN_Y_TO_VELOCITY, true);
		param(m, PPM::PARAM_ANGLE, 0, 0);
		m->set_color_ramp(renq_kecidi(R(1, .92, .7), R(.9, .25, .03, 0)));
		m->set_param_texture(PPM::PARAM_SCALE, Ref<Texture2D>());
		Ref<StandardMaterial3D> sm = yeni<StandardMaterial3D>();
		sm->set_shading_mode(BM::SHADING_MODE_UNSHADED);
		sm->set_blend_mode(BM::BLEND_MODE_ADD);
		sm->set_transparency(BM::TRANSPARENCY_ALPHA);
		sm->set_flag(BM::FLAG_ALBEDO_FROM_VERTEX_COLOR, true);
		sm->set_albedo(R(4, 3.2, 2.4));
		Ref<BoxMesh> b = qutu_mesh(V(.0035, .075, .0035));
		b->set_material(sm);
		p->set_draw_pass_mesh(0, b);
		qig.d.push_back(p);
	}
	for (int i = 0; i < 4; i++) { // partlayışın sıçratdığı torpaq kəltənləri və közlər
		GPUParticles3D *p = zerre("parca", 90, 3.2, 1.0, true, 1);
		p->set_visibility_aabb(AABB(V(-60, -20, -60), V(120, 80, 120)));
		sel_t.d.push_back(p);
		GPUParticles3D *q = memnew(GPUParticles3D);
		q->set_one_shot(true);
		q->set_emitting(false);
		q->set_explosiveness_ratio(1);
		q->set_amount(70);
		q->set_lifetime(1.5);
		q->set_use_local_coordinates(false);
		q->set_visibility_aabb(AABB(V(-60, -20, -60), V(120, 80, 120)));
		kolgesiz(q);
		q->set_process_material(prosesi(qig.d[0])->duplicate());
		Ref<PPM> m = prosesi(q);
		m->set_spread(88);
		m->set_lifetime_randomness(.6);
		Ref<BoxMesh> b = qutu_mesh(V(.014, .16, .014));
		Ref<StandardMaterial3D> km = Object::cast_to<BoxMesh>(qig.d[0]->get_draw_pass_mesh(0).ptr())->get_material()->duplicate();
		km->set_albedo(R(5, 2.6, 1.0));
		b->set_material(km);
		q->set_draw_pass_mesh(0, b);
		add_child(q);
		sel_q.d.push_back(q);
	}
	for (int i = 0; i < 260; i++) desik.push_back(decal(70));
	Ref<Texture2D> qt = yukle<Texture2D>(String(FX) + "qan_iz.png");
	for (int i = 0; i < 40; i++) {
		Decal *d = decal(50);
		d->set_texture(Decal::TEXTURE_ALBEDO, qt);
		qan_d.d.push_back(d);
	}
	Ref<StandardMaterial3D> im = yeni<StandardMaterial3D>();
	im->set_shading_mode(BM::SHADING_MODE_UNSHADED);
	im->set_albedo(R(1, .62, .25));
	im->set_feature(BM::FEATURE_EMISSION, true);
	im->set_emission(R(1, .5, .15));
	im->set_emission_energy_multiplier(5);
	for (int i = 0; i < 24; i++) {
		MeshInstance3D *mi = gorunen_cisim(this, qutu_mesh(V(.025, .025, 1)), im);
		mi->set_visible(false);
		kolgesiz(mi);
		iz.push_back(mi);
	}
	alov = memnew(OmniLight3D);
	alov->set_color(R(1, .75, .4));
	alov->set_param(Light3D::PARAM_RANGE, 6);
	alov->set_param(Light3D::PARAM_ENERGY, 0);
	alov->set_cull_mask(SILAHSIZ); // alov silahın qabağındadır, içini işıqlandırmır
	add_child(alov);
	effektler();
}

Decal *GulleSistemi::decal(double uz) {
	Decal *d = memnew(Decal);
	d->set_size(V(.12, .10, .12));
	d->set_visible(false);
	d->set_enable_distance_fade(true);
	d->set_distance_fade_begin(uz);
	d->set_cull_mask(SILAHSIZ);
	add_child(d);
	return d;
}

/// Hissəcik mənbəyi: toz və duman yumşaq, qırıqlar isə ağırlıqla düşür və fırlanır
GPUParticles3D *GulleSistemi::zerre(const char *tx, int say, double omur, double kv, bool agir, double part) {
	GPUParticles3D *p = memnew(GPUParticles3D);
	p->set_one_shot(true);
	p->set_emitting(false);
	p->set_explosiveness_ratio(part);
	p->set_amount(say);
	p->set_lifetime(omur);
	p->set_use_local_coordinates(false);
	p->set_randomness_ratio(.4);
	p->set_visibility_aabb(AABB(V(-4, -4, -4), V(8, 8, 8)));
	kolgesiz(p);
	Ref<PPM> m = yeni<PPM>();
	m->set_direction(V(0, 0, -1));
	param(m, PPM::PARAM_ANGLE, -180, 180);
	m->set_param_max(PPM::PARAM_ANIM_OFFSET, 1.0);
	m->set_lifetime_randomness(.45);
	const Color ag = R(1, 1, 1, 1), sef = R(1, 1, 1, 0);
	if (agir) {
		m->set_gravity(V(0, -9.8, 0));
		param(m, PPM::PARAM_DAMPING, .5, 1.5);
		param(m, PPM::PARAM_ANGULAR_VELOCITY, -700, 700);
		m->set_spread(38);
		param(m, PPM::PARAM_INITIAL_LINEAR_VELOCITY, 1.5, 6);
		m->set_color_ramp(renq_kecidi(ag, sef, .8, ag));
	} else {
		m->set_gravity(V(Balistika::kulek.x * .5, .10, Balistika::kulek.z * .5));
		param(m, PPM::PARAM_DAMPING, 5, 9);
		param(m, PPM::PARAM_ANGULAR_VELOCITY, -40, 40);
		m->set_spread(24);
		param(m, PPM::PARAM_INITIAL_LINEAR_VELOCITY, .6, 6);
		m->set_color_ramp(renq_kecidi(ag, sef, .30, R(1, 1, 1, .60)));
		Ref<Curve> c = yeni<Curve>();
		c->add_point(V2(0, .22));
		c->add_point(V2(.18, .62));
		c->add_point(V2(1, 1));
		Ref<CurveTexture> ct = yeni<CurveTexture>();
		ct->set_curve(c);
		m->set_param_texture(PPM::PARAM_SCALE, ct);
	}
	p->set_process_material(m);
	add_child(p);
	if (tx && String(tx) == "bulud") {
		p->set_draw_pass_mesh(0, kvadrat(kv, kv, Tustu::material("bulud", 0, false, .85, 0, .15)));
	} else if (tx) {
		Ref<StandardMaterial3D> sm = yeni<StandardMaterial3D>();
		sm->set_billboard_mode(BM::BILLBOARD_PARTICLES);
		sm->set_flag(BM::FLAG_BILLBOARD_KEEP_SCALE, true);
		sm->set_particles_anim_h_frames(2);
		sm->set_particles_anim_v_frames(2);
		sm->set_particles_anim_loop(false);
		sm->set_flag(BM::FLAG_ALBEDO_FROM_VERTEX_COLOR, true);
		sm->set_texture(BM::TEXTURE_ALBEDO, yukle<Texture2D>(String(FX) + tx + ".png"));
		sm->set_roughness(1);
		sm->set_specular(0);
		sm->set_feature(BM::FEATURE_BACKLIGHT, true); // toz və qırıq gün işığını buraxır, arxadan işıqlananda qaralmır
		sm->set_backlight(R(.55, .55, .55));
		if (agir) {
			sm->set_transparency(BM::TRANSPARENCY_ALPHA_SCISSOR);
			sm->set_alpha_scissor_threshold(.5);
		} else {
			sm->set_transparency(BM::TRANSPARENCY_ALPHA);
			sm->set_proximity_fade_enabled(true);
			sm->set_proximity_fade_distance(.12);
			sm->set_distance_fade(BM::DISTANCE_FADE_PIXEL_ALPHA);
			sm->set_distance_fade_min_distance(.25);
			sm->set_distance_fade_max_distance(.9);
		}
		p->set_draw_pass_mesh(0, kvadrat(kv, kv, sm));
	}
	return p;
}

// ---------- lülə alovu, gilz, boş daraq ----------
void GulleSistemi::effektler() {
	Ref<StandardMaterial3D> on[4], yn[2];
	for (int i = 0; i < 4; i++) on[i] = alov_m("alov", V2(.5, .5), V2(i % 2, i / 2) * .5);
	for (int i = 0; i < 2; i++) yn[i] = alov_m("alov_yan", V2(1, .5), V2(0, i * .5));
	for (int i = 0; i < 12; i++) {
		Node3D *kok = memnew(Node3D);
		kok->set_visible(false);
		add_child(kok);
		kolgesiz(gorunen_cisim(kok, kvadrat(.24, .24, on[i % 4]), Ref<Material>()));
		for (int b = 0; b < 2; b++) { // iki kəsişən yan müstəvi: alov yandan da görünür
			MeshInstance3D *u = gorunen_cisim(kok, kvadrat(.34, .12, yn[i % 2]), Ref<Material>());
			u->set_basis(Basis(V_ARXA, b * PI * .5) * Basis(V_UST, PI * .5));
			u->set_position(V(0, 0, -.16));
			kolgesiz(u);
		}
		alovlar.push_back(kok);
		al_t.push_back(0);
		GPUParticles3D *p = zerre("bulud", 4, 1.3, .55, false, .8);
		Ref<PPM> pm = prosesi(p);
		pm->set_spread(16);
		param(pm, PPM::PARAM_INITIAL_LINEAR_VELOCITY, 2.0, 9.0);
		param(pm, PPM::PARAM_DAMPING, 9, 16);
		pm->set_color(R(.62, .62, .62, .13));
		tustu.push_back(p);
	}
}

/// Gündüz alov yalnız bir kadr görünür və hər atəşdə fərqlidir. Barıt qazı nazikdir, küləklə dağılır.
void GulleSistemi::agiz_alovu(const Vector3 &p, const Vector3 &yon, double olcu) {
	const Basis b = baxan(yon);
	if (randf() < .82) {
		Node3D *a = alovlar[ali];
		a->set_visible(true);
		double don = randf() * TAU;
		a->set_global_transform(Transform3D(b * Basis(V_ARXA, don), p).scaled_local(Vector3(1, 1, 1) * olcu * randf_range(.45, 1.10)));
		al_t[ali] = 2;
	}
	GPUParticles3D *t = tustu[ali];
	t->set_global_transform(Transform3D(b, p + yon * .10));
	t->restart();
	ali = (ali + 1) % alovlar.size();
	alov->set_global_position(p + yon * .35);
	const bool gece = oyun->hava->nov == Hava::GECE; // qaranlıqda alov ətrafı daha çox işıqlandırır
	alov->set_param(Light3D::PARAM_RANGE, gece ? 13 : 6);
	alov->set_param(Light3D::PARAM_ENERGY, (gece ? 2.6 : 1.7) * olcu);
}

void GulleSistemi::_process(double) {
	for (size_t i = 0; i < alovlar.size(); i++)
		if (alovlar[i]->is_visible()) {
			al_t[i]--;
			alovlar[i]->set_visible(al_t[i] > 0);
		}
}

void GulleSistemi::gilz_at(const Vector3 &p, const Vector3 &v, const String &patron, const Basis &b) {
	if (p.distance_to(Ses::dinleyici()) > 30) return;
	RigidBody3D *r;
	size_t no;
	if (gilzler.d.size() < 60) {
		r = memnew(RigidBody3D);
		r->set_mass(.012);
		r->set_collision_layer(0);
		r->set_collision_mask(1);
		r->set_contact_monitor(true);
		r->set_max_contacts_reported(1);
		r->set_process_mode(PROCESS_MODE_PAUSABLE);
		Ref<CapsuleShape3D> cs = yeni<CapsuleShape3D>();
		cs->set_radius(.006);
		cs->set_height(.04);
		fir_x(forma_qoy(r, cs), PI * .5);
		MeshInstance3D *m = memnew(MeshInstance3D);
		m->set_name("m");
		r->add_child(m);
		r->set_physics_material_override(fiz_mat(.5, .35));
		r->set_angular_damp(2);
		oyun->add_child(r);
		no = gilzler.d.size();
		gilzler.d.push_back(r);
		gilz_ses.push_back(false);
		r->connect("body_entered", lam_a(this, [this, r, no](const Variant **, int) {
			if (gilz_ses[no]) return;
			gilz_ses[no] = true;
			Ses::cal("gilz", r->get_global_position(), -12, 1.2);
		}));
	} else {
		no = gilzler.i;
		r = gilzler.al();
	}
	gilz_ses[no] = false;
	Object::cast_to<MeshInstance3D>(r->get_child(1))->set_mesh(SilahModel::gilz(patron));
	r->set_global_transform(Transform3D(b, p));
	r->set_linear_velocity(v);
	r->set_angular_velocity(b * V(randf_range(-12, 12), randf_range(25, 60), randf_range(-12, 12)));
	r->set_sleeping(false);
}

void GulleSistemi::bos_daraq(Node3D *m, const Vector3 &v) {
	RigidBody3D *r = memnew(RigidBody3D);
	r->set_mass(.12);
	r->set_collision_layer(8);
	r->set_collision_mask(1);
	MeshInstance3D *k = Object::cast_to<MeshInstance3D>(m->duplicate());
	r->add_child(k);
	const AABB ab = k->get_aabb();
	oyun->add_child(r);
	r->set_process_mode(PROCESS_MODE_PAUSABLE);
	r->set_global_transform(m->get_global_transform());
	k->set_transform(Transform3D());
	forma_qoy(r, qutu_forma(ab.size.max(Vector3(.02, .02, .02))), ab.get_center());
	r->set_linear_velocity(v + V(0, -.8, 0));
	r->set_angular_velocity(V(randf_range(-3, 3), 0, randf_range(-3, 3)));
	const uint64_t no = kimlik(r);
	sonra(this, .45, false, [no]() {
		if (RigidBody3D *x = obyekt<RigidBody3D>(no)) Ses::cal("daraq_dus", x->get_global_position(), -8, 1.5);
	});
	sonra(this, 90, false, [no]() {
		if (RigidBody3D *x = obyekt<RigidBody3D>(no)) x->queue_free();
	});
}

// ---------- atış ----------
void GulleSistemi::at(const Vector3 &p, const Vector3 &v, const String &patron, Canli *sahib, bool izli) {
	const Patron &d = Balistika::patron(patron);
	Gulle b;
	b.p = b.bas = p;
	b.v = v;
	b.d = d;
	b.bc = d.bc * Balistika::BC_SI;
	b.eyri = d.eyri;
	b.izli = izli;
	if (sahib) {
		b.sahib = sahib->id();
		if (sahib->govde)
			for (const RID &r : sahib->govde->zona_rid) b.xaric.push_back(r);
	}
	g.push_back(b);
	if (sahib && sahib == oyun->oyuncu) stat.atis++;
}

void GulleSistemi::qelpe(const Vector3 &p, const Vector3 &v, double kutle) {
	const double cap = std::pow(kutle / 7850.0, 1.0 / 3.0) * 1.15;
	Gulle b;
	b.p = b.bas = p;
	b.v = v;
	b.d.kutle = kutle;
	b.d.cap = cap;
	b.d.k_sert = 1.6;
	b.d.k_yumsaq = 1.3;
	b.bc = kutle / (cap * cap);
	b.eyri = Eyri::QELPE;
	b.cat = true;
	g.push_back(b);
}

void GulleSistemi::_physics_process(double dt) {
	alov->set_param(Light3D::PARAM_ENERGY, maxf(0, alov->get_param(Light3D::PARAM_ENERGY) - dt * 70));
	const double ses = Balistika::ses_sureti();
	const Vector3 din = Ses::dinleyici();
	size_t ii = 0;
	for (size_t i = g.size(); i-- > 0;) {
		Gulle b = std::move(g[i]); // uçuş zamanı siyahı böyüyə bilər
		b.yas += dt;
		Balistika::Addim r = Balistika::addim(b.p, b.v, b.bc, b.eyri, dt);
		const Vector3 p0 = b.p;
		const bool yasa = ucur(b, r.p, r.v);
		const double v = b.v.length();
		if (!b.cat && v > 0) { // yanından keçən səsüstü güllə: şaqqıltı
			Vector3 q = parcada_yaxin(din, p0, b.p);
			double m = q.distance_to(din);
			if (m < 14 && v > ses && q != p0 && q != b.p && oyun->oyuncu && b.sahib != oyun->oyuncu->id()) {
				Ses::cal("saqqilti", q, 3.0 - m * .5, 7);
				oyun->oyuncu->bastir(1.2 / (1.0 + m));
				if (m < 3.5) Ses::cal("fit", q, -4, 4);
			}
		}
		if (b.izli && ii < iz.size() && yasa && b.yas > .03) {
			MeshInstance3D *mi = iz[ii++];
			mi->set_visible(true);
			double u = minf(p0.distance_to(b.p), 9.0);
			mi->set_global_position(b.p);
			if (absf(b.v.normalized().y) < .99) mi->look_at(b.p + b.v);
			double kal = clampf(din.distance_to(b.p) / 60.0, .5, 4.0);
			mi->set_scale(V(kal, kal, u));
		}
		if (!yasa || b.yas > 6 || v < 45 || b.p.y < -8) g.erase(g.begin() + i);
		else g[i] = std::move(b);
	}
	for (size_t j = ii; j < iz.size(); j++) iz[j]->set_visible(false);
}

bool GulleSistemi::ucur(Gulle &b, const Vector3 &p1, const Vector3 &v1) {
	Vector3 a = b.p, yon = (p1 - a).normalized();
	double qaldi = a.distance_to(p1);
	b.v = v1;
	const Ref<World3D> dunya = get_world_3d();
	for (int k = 0; k < 12; k++) {
		const Vector3 son = a + yon * qaldi;
		const Sua h = sua_at(dunya, a, son, MASKA, b.xaric, true);
		// su səthi (y = 0)
		if (a.y > 0 && son.y <= 0 && (!h || h.position.y < 0)) {
			Vector3 w = a.lerp(son, a.y / (a.y - son.y));
			toz_at(w, V_UST, Mat::SU, 1.5);
			Ses::cal("su", w);
			if (rad_to_deg(std::asin(-yon.y)) < 6 && randf() < .8) {
				b.v = V(b.v.x, -b.v.y * .5, b.v.z) * .75;
				b.p = w + V(0, .02, 0);
				stat.rikoset++;
				return true;
			}
			return false;
		}
		oyun->gulle_kecdi(a, h ? h.position : son, canli_tap(b.sahib));
		if (!h) {
			b.p = son;
			return true;
		}
		Object *kat = h.collider;
		if (!kat) return false;
		const Vector3 p = h.position, n = h.normal;
		const Mat mat = Maneler::cismin_mati(kat);
		const Maneler::Material &M = Maneler::M(mat);
		const double v = b.v.length();
		qaldi -= a.distance_to(p);
		if (kat->has_meta(SN("zona"))) {
			if (!bedene(b, Object::cast_to<Area3D>(kat), p, yon)) return false;
			a = b.p;
			yon = b.v.normalized();
			qaldi = maxf(qaldi, .01);
			continue;
		}
		if (kat->has_meta(SN("hedef"))) {
			Object *hd = kat->get_meta(SN("hedef"));
			if (ManeeStansiyasi *ms = Object::cast_to<ManeeStansiyasi>(hd)) ms->vuruldu(b);
			else if (Dron *dr = Object::cast_to<Dron>(hd)) dr->vuruldu();
			else if (Lampa *lm = Object::cast_to<Lampa>(hd)) lm->vuruldu();
		}
		const double buc = rad_to_deg(std::asin(clampf(absf(yon.dot(n)), 0, 1)));
		if (buc < M.rikoset + randfn(0, 2.0)) {
			const Vector3 vn = n * b.v.dot(n), vt = b.v - vn;
			double k1 = randf_range(.72, .9), k2 = randf_range(.15, .4);
			b.v = (vt * k1 - vn * k2).rotated(n, randfn(0, .05));
			b.bc *= .4;
			b.p = p + n * .02;
			b.xaric = TypedArray<RID>();
			toz_at(p, n, mat, .8);
			if (mat == Mat::POLAD || randf() < .35) qigilcim(p, n);
			Ses::cal(M.ses, p, 0, 5);
			if (v > 200) Ses::cal("rikoset", p, -2, 7);
			stat.rikoset++;
			return true;
		}
		const double maks = Maneler::derinlik(b.d, mat, v);
		const Vector3 c = kat->has_meta(SN("yekpare")) ? V_SONSUZ : cixis(kat, p, yon, maks);
		izi(p, n, mat, b.d.cap);
		toz_at(p, n, mat, clampf(b.d.kutle * v * v / 3000.0, .5, 2.2));
		Ses::cal(M.ses, p, b.cat ? -6 : 0, 5);
		if (mat == Mat::POLAD) qigilcim(p, n);
		if (c == V_SONSUZ) return false;
		const double vq = Maneler::qaliq_suret(b.d, mat, v, p.distance_to(c));
		if (vq < 40) return false;
		const double itki = 1.0 - vq / v;
		double s1 = randfn(0, 1), s2 = randfn(0, 1), s3 = randfn(0, 1);
		yon = (yon + V(s1, s2, s3) * .07 * itki).normalized();
		b.v = yon * vq;
		if (itki > .03) b.bc *= lerpf(1.0, .35, minf(itki * 2, 1));
		b.xaric.push_back(h.rid);
		stat.desme++;
		toz_at(c, yon, mat, 1.0);
		izi(c, yon, mat, b.d.cap * 1.6);
		a = c + yon * .002;
		qaldi = maxf(qaldi * vq / v, .01);
	}
	b.p = a;
	return true;
}

/// Eyni cismin arxa üzünü geriyə şüa ilə tap
Vector3 GulleSistemi::cixis(Object *kat, const Vector3 &p, const Vector3 &yon, double maks) {
	TypedArray<RID> x;
	const Ref<World3D> dunya = get_world_3d();
	for (int i = 0; i < 8; i++) {
		Sua h = sua_at(dunya, p + yon * maks, p + yon * .0002, MASKA, x, true);
		if (!h) return V_SONSUZ;
		if (h.collider == kat) return h.position;
		x.push_back(h.rid);
	}
	return V_SONSUZ;
}

bool GulleSistemi::bedene(Gulle &b, Area3D *z, const Vector3 &p, const Vector3 &yon) {
	Govde *gv = Object::cast_to<Govde>(z->get_meta(SN("govde")));
	Canli *kim = gv ? gv->canli : nullptr;
	const int zona = z->get_meta(SN("zona"));
	const Hisse hisse = Zona::hisse(zona);
	double v = b.v.length();
	const double m = b.d.kutle;
	b.xaric.push_back(z->get_rid());
	Vector3 c = cixis(z, p, yon, .8);
	if (c == V_SONSUZ) c = p + yon * .15;
	if (!kim) { // plan ekranındakı model
		b.p = c + yon * .003;
		return true;
	}
	const Vector3 lp = z->to_local(p), lc = z->to_local(c), lyon = (lc - lp).normalized();
	// zireh: sinədə ön/arxa 25×30 sm lövhə, başda dəbilqə
	if (hisse == SINE && absf(lyon.z) > .45 && absf(lp.x) < .13 && absf(lp.y) < .155) {
		double vz = Maneler::qaliq_suret(b.d, Mat::ZIREH, v, .02 / absf(lyon.z));
		Ses::cal("metal", p, -7, 4);
		if (vz < 50) {
			kim->zirehe(.5 * m * v * v, b);
			toz_at(p, -yon, Mat::BETON, .6);
			return false;
		}
		v = vz;
	} else if (hisse == BAS && lp.y > .0) {
		double vz = Maneler::qaliq_suret(b.d, Mat::KEVLAR, v, .009);
		Ses::cal("metal", p, -5, 4);
		if (vz < 50) {
			kim->zirehe(.5 * m * v * v * 1.6, b);
			return false;
		}
		v = vz;
	}
	const double yol = lp.distance_to(lc), v2 = Maneler::qaliq_suret(b.d, Mat::ET, v, yol);
	Vector3 uc = lc;
	if (v2 <= 0) uc = lp + lyon * minf(Maneler::derinlik(b.d, Mat::ET, v), yol);
	const double e = .5 * m * (v * v - v2 * v2);
	const bool canli = !kim->beden.olu;
	const std::vector<const char *> o = kim->beden.yarala(hisse, lp, uc, e, b.d.cap, b.d.k_yumsaq);
	toz_at(p, -yon, Mat::ET, .55);
	Ses::cal("beden", p, 1, 6);
	if (v2 > 60) {
		toz_at(c, yon, Mat::ET, .7);
		qan_izi(c, yon);
	}
	const double mes = b.bas.distance_to(p);
	kim->vuruldu(b, zona, b.v.normalized() * m * (v - v2), p);
	Canli *atan = canli_tap(b.sahib);
	if (canli && deydi) deydi(atan, kim, mes);
	if (canli && atan && atan == oyun->oyuncu) {
		stat.deyen++;
		stat.uzaq = maxf(stat.uzaq, mes);
		for (const char *x : o) stat.orqan[String::utf8(x)]++;
	}
	b.v = yon * v2;
	b.p = c + yon * .003;
	b.bc *= .5;
	return v2 > 45;
}

// ---------- zərbə effektləri ----------
void GulleSistemi::toz_at(const Vector3 &p, const Vector3 &n, Mat mat, double olcu) {
	const double m = p.distance_to(Ses::dinleyici());
	if (m > 900) return;
	const Zerbe &z = zerbe(mat);
	const Basis b = baxan(n);
	const bool yer = mat == Mat::TORPAQ || mat == Mat::QUM || mat == Mat::SU;

	GPUParticles3D *t = toz.al();
	t->set_global_transform(Transform3D(b, p + n * .03));
	Ref<PPM> k = prosesi(t);
	Color c = z.toz;
	c.a = mat != Mat::ET ? .90f : .34f;
	k->set_color(c);
	k->set_param_max(PPM::PARAM_INITIAL_LINEAR_VELOCITY, (yer ? 8.5 : 6.0) * olcu);
	k->set_spread(yer ? 15 : 30);
	k->set_param_max(PPM::PARAM_SCALE, z.guc * olcu * 1.25);
	k->set_param_min(PPM::PARAM_SCALE, z.guc * olcu * .5);
	k->set_gravity(V(Balistika::kulek.x * .5, yer ? -1.6 : -.15, Balistika::kulek.z * .5));
	t->restart();

	if (z.pay > 0 && m < 160) {
		GPUParticles3D *q = qir.al();
		q->set_global_transform(Transform3D(b, p + n * .02));
		k = prosesi(q);
		k->set_color(z.qir);
		k->set_param_min(PPM::PARAM_SCALE, z.olcu * .8 * olcu);
		k->set_param_max(PPM::PARAM_SCALE, z.olcu * 2.6 * olcu);
		k->set_param_max(PPM::PARAM_INITIAL_LINEAR_VELOCITY, (yer ? 7.5 : 5.5) * minf(olcu, 1.5));
		k->set_spread(yer ? 22 : 46);
		q->set_amount_ratio(clampf(z.pay * olcu * .7, .2, 1));
		q->restart();
	}
	if (mat == Mat::ET && m < 120) {
		GPUParticles3D *q = qan.al();
		q->set_global_transform(Transform3D(b, p + n * .04));
		k = prosesi(q);
		k->set_color(R(.30, .025, .02, .85));
		k->set_param_max(PPM::PARAM_INITIAL_LINEAR_VELOCITY, 3.5);
		param(k, PPM::PARAM_SCALE, .35, .9);
		q->restart();
	}
}

void GulleSistemi::qelpe_seli(const Vector3 &p, double W) {
	const Basis b = baxan(V_UST);
	GPUParticles3D *a = sel_t.al(), *q = sel_q.al();
	a->set_global_transform(Transform3D(b, p + V(0, .2, 0)));
	Ref<PPM> m = prosesi(a);
	m->set_color(R(.22, .175, .125));
	m->set_spread(46);
	param(m, PPM::PARAM_SCALE, .035 * W, .16 * W);
	param(m, PPM::PARAM_INITIAL_LINEAR_VELOCITY, 5 * W, 17 * W);
	a->restart();
	q->set_global_transform(Transform3D(b, p + V(0, .2, 0)));
	m = prosesi(q);
	param(m, PPM::PARAM_INITIAL_LINEAR_VELOCITY, 9 * W, 32 * W);
	param(m, PPM::PARAM_DAMPING, 6, 16);
	q->restart();
}

void GulleSistemi::qigilcim(const Vector3 &p, const Vector3 &n) {
	if (p.distance_to(Ses::dinleyici()) > 250) return;
	GPUParticles3D *q = qig.al();
	q->set_global_transform(Transform3D(baxan(n), p + n * .02));
	q->set_amount_ratio(randf_range(.35, 1));
	q->restart();
	if (randf() < .4) {
		alov->set_global_position(p + n * .15);
		alov->set_param(Light3D::PARAM_ENERGY, maxf(alov->get_param(Light3D::PARAM_ENERGY), .7));
	}
}

/// Dəlik izi: betonda krater güllənin diametrindən 8-12 dəfə, metalda dəlik 1.2 dəfə böyükdür
void GulleSistemi::izi(const Vector3 &p, const Vector3 &n, Mat mat, double cap) {
	const char *f = "beton";
	double o = 17.0;
	switch (mat) {
		case Mat::SUSE:
		case Mat::ET:
		case Mat::SU: return;
		case Mat::POLAD: f = "metal"; o = 4.2; break;
		case Mat::AGAC: f = "agac"; o = 7.0; break;
		case Mat::KERPIC: f = "kerpic"; o = 18.0; break;
		case Mat::TORPAQ:
		case Mat::QUM: f = "torpaq"; o = 14.0; break;
		default: break;
	}
	auto &t = kes<Izler, IzE>().t;
	if (!t.has(f)) {
		String y = String(FX) + "iz_" + f;
		t[f] = { yukle<Texture2D>(y + ".png"), yukle<Texture2D>(y + "_n.png") };
	}
	const auto &tx = t[f];
	Decal *d = desik[di];
	di = (di + 1) % desik.size();
	d->set_texture(Decal::TEXTURE_ALBEDO, tx.first);
	d->set_texture(Decal::TEXTURE_NORMAL, tx.second);
	qoy(d, p, n, clampf(cap * o * randf_range(.8, 1.25), .024, .26));
}

void GulleSistemi::qoy(Decal *d, const Vector3 &p, const Vector3 &n, double o) {
	d->set_size(V(o, .10, o));
	d->set_visible(true);
	d->set_global_position(p);
	Vector3 y = n.normalized(), x = y.cross(absf(y.y) < .9 ? V_UST : V_SAG).normalized();
	d->set_global_basis(Basis(x, y, x.cross(y)) * Basis(V_UST, randf() * TAU));
}

/// Bədəndən çıxan güllənin arxasındakı divara və ya yerə düşən qan
void GulleSistemi::qan_izi(const Vector3 &p, const Vector3 &yon) {
	double s1 = randfn(0, .12), s2 = randfn(0, .12);
	Sua h = oyun->xerite->isin(p, p + (yon + V(s1, -.35, s2)).normalized() * 3.2);
	if (!h) return;
	Decal *d = qan_d.al();
	double o = randf_range(.25, .75);
	qoy(d, h.position, h.normal, o);
	d->set_size(V(o, .25, o));
}
