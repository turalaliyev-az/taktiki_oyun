#include "gece.h"

#include "ekran_fx.h"
#include "esas.h"
#include "esger.h"
#include "govde.h"
#include "hava.h"
#include "muhit.h"
#include "oyuncu.h"
#include "ses.h"
#include "sua.h"
#include "xerite.h"

#include <godot_cpp/classes/cylinder_mesh.hpp>
#include <godot_cpp/classes/environment.hpp>
#include <godot_cpp/classes/quad_mesh.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/classes/sphere_mesh.hpp>
#include <godot_cpp/classes/standard_material3d.hpp>
#include <godot_cpp/classes/world3d.hpp>

#include <algorithm>

namespace {
constexpr double SUA_UZ = 400.0, RAKET_OMUR = 34.0, RAKET_QALXMA = 2.2;
constexpr size_t SUA_SAY = 9;
void qlobal(double x) { RenderingServer::get_singleton()->global_shader_parameter_set(SN("istilik"), x); }
} // namespace

Gece *Gece::yarat(Esas *oyun) {
	Gece *g = memnew(Gece);
	g->oyun = oyun;
	oyun->gece = g;
	oyun->add_child(g);
	qlobal(0); // əvvəlki əməliyyatdan qalmasın
	g->isti_m = Muhit::seyder("isti", { { "guc", 1.0 / ISTI_E } });
	Ref<QuadMesh> q = yeni<QuadMesh>();
	q->set_size(V2(1, 1));
	const Ref<ShaderMaterial> x = Muhit::seyder("iq", { { "guc", .030 } }), n = Muhit::seyder("iq", { { "nokte", true }, { "guc", .16 } });
	for (size_t i = 0; i < SUA_SAY; i++) {
		Sua_ s{ gorunen_cisim(g, qutu_mesh(V(.004, .004, 1)), x), gorunen_cisim(g, q, n) };
		for (MeshInstance3D *m : { s.xett, s.nokte }) {
			kolgesiz(m);
			m->set_as_top_level(true);
			m->set_extra_cull_margin(2);
			m->set_visible(false);
		}
		g->sualar.push_back(s);
	}
	SpotLight3D *l = memnew(SpotLight3D); // dar şüa: 100 m-ə qədər meşəni və otağı açır
	l->set_as_top_level(true);
	l->set_param(Light3D::PARAM_RANGE, 120);
	l->set_param(Light3D::PARAM_SPOT_ANGLE, 11);
	l->set_param(Light3D::PARAM_SPOT_ATTENUATION, .8);
	l->set_param(Light3D::PARAM_ATTENUATION, .55);
	l->set_param(Light3D::PARAM_ENERGY, .16);
	l->set_param(Light3D::PARAM_SPECULAR, .2);
	l->set_param(Light3D::PARAM_VOLUMETRIC_FOG_ENERGY, .4);
	l->set_shadow(true);
	l->set_cull_mask(BUTUN_QATLAR & ~2u);
	l->set_visible(false);
	g->add_child(l);
	g->isiqlandirici = l;
	return g;
}

// ---------- paylanma ----------
void Gece::tetbiq() {
	if (oyun->hava->nov != Hava::GECE) return;
	// qüllədəki iki atıcı və kənar gəzintidən iki nəfər: fənər yox, cihaz gəzdirirlər
	int gezen = 0;
	for (Esger *e : oyun->dusmenler()) {
		const bool xaric = !e->sabit && e->rol == Esger::ROL_DOLAN && !e->marsrut.empty();
		if (e->sabit || (xaric && gezen++ < 2)) cihaz_tax(e);
	}
	raket_t = randf_range(5, 9);
}

/// Dəbilqənin qabağında iki boru. Baş zonasının öz fəzası: üz -z, mərkəz göz hündürlüyündən bir az yuxarı
void Gece::cihaz_tax(Esger *e) {
	if (e->teref == 1) cihazlilar[e->id()] = true;
	Area3D *b = e->govde->zonalar[BAS];
	if (!b) return;
	const Ref<StandardMaterial3D> m = Govde::reng("ggc", R(.035, .037, .035), .55);
	Node3D *n = dugum_yarat<Node3D>(b);
	Ref<CylinderMesh> boru = yeni<CylinderMesh>(), goz = yeni<CylinderMesh>();
	boru->set_top_radius(.017);
	boru->set_bottom_radius(.021);
	boru->set_height(.075);
	goz->set_top_radius(.018);
	goz->set_bottom_radius(.018);
	goz->set_height(.004);
	Ref<StandardMaterial3D> par = yeni<StandardMaterial3D>(); // linzanın zəif parıltısı: yaxından cihazlı əsgəri ələ verir
	par->set_albedo(R(.01, .03, .02));
	par->set_metallic(.6);
	par->set_roughness(.1);
	par->set_feature(BaseMaterial3D::FEATURE_EMISSION, true);
	par->set_emission(R(.10, .75, .42));
	par->set_emission_energy_multiplier(.02);
	for (double x : { -.033, .033 }) {
		MeshInstance3D *c = gorunen_cisim(n, boru, m, V(x, -.018, -.160)), *g = gorunen_cisim(n, goz, par, V(x, -.018, -.199));
		c->set_rotation(V(PI * .5, 0, 0));
		g->set_rotation(V(PI * .5, 0, 0));
		kolgesiz(c);
		kolgesiz(g);
	}
	kolgesiz(gorunen_cisim(n, qutu_mesh(V(.085, .018, .030)), m, V(0, .010, -.140)));
	kolgesiz(gorunen_cisim(n, qutu_mesh(V(.030, .070, .022)), m, V(0, .045, -.128)));
}

// ---------- oyunçu ----------
bool Gece::iq_silahi() const {
	const Oyuncu *o = oyun->oyuncu;
	return o && o->S && !o->S->tapanca && !o->S->mosin;
}

void Gece::iq_deyis() {
	if (!iq_silahi()) return oyun->mesaj("Silah", "Bu silahda infraqırmızı blok yoxdur."_s);
	iq = (iq + 1) % 3;
	Ses::ui("klik", -12, 1.2);
	static const char *const AD[] = { "İnfraqırmızı blok söndü.", "İnfraqırmızı lazer yandı. Yalnız gecə görmə cihazı ilə görünür.", "İnfraqırmızı lazer və işıqlandırıcı yandı. Cihazı olan düşmən sizi görəcək." };
	oyun->mesaj("Silah", String::utf8(AD[iq]));
}

double Gece::iq_izi(const Canli *c) const {
	if (static_cast<const Canli *>(oyun->oyuncu) != c || oyun->fx->aktiv() != GGC || !iq_silahi()) return 0;
	return iq == LAZER_ISIQ ? .95 : (iq == LAZER ? .75 : 0.0);
}

String Gece::veziyyet() const {
	const int c = oyun->fx->aktiv();
	if (c == ISTILIK) return "İSTİLİK KAMERASI  (J çıxar)"_s;
	if (c == GGC) return "GECƏ CİHAZI  "_s + (iq_silahi() ? (iq == SONUK ? "İQ sönük"_s : (iq == LAZER ? "İQ lazer"_s : "İQ lazer + işıq"_s)) : String()) + "  (K, U)"_s;
	return oyun->hava->nov == Hava::GECE ? "K gecə cihazı, J istilik kamerası"_s : String();
}

// ---------- istilik ----------
/// Səhnə hər tərəfdən bərabər işıqlanır (istilik kamerası üçün lampa və ay yoxdur), isti cisimlər bənövşəyi açarla çəkilir, ekran onu ağa çevirir
void Gece::istilik(bool x) {
	istilik_var = x;
	Environment *e = oyun->xerite->duman_muhit.ptr();
	if (x) {
		kohne = { int(e->get_background()), int(e->get_ambient_source()), int(e->get_tonemapper()), e->get_ambient_light_energy(), e->get_adjustment_saturation(), e->get_adjustment_contrast(), e->get_ambient_light_color(), e->is_volumetric_fog_enabled(), e->is_fog_enabled(), e->is_glow_enabled() };
		e->set_background(Environment::BG_COLOR);
		e->set_bg_color(R(.02 * ISTI_GUC, .02 * ISTI_GUC, .02 * ISTI_GUC));
		e->set_ambient_source(Environment::AMBIENT_SOURCE_COLOR);
		e->set_ambient_light_color(R(1, 1, 1));
		e->set_ambient_light_energy(ISTI_GUC);
		e->set_tonemapper(Environment::TONE_MAPPER_LINEAR);
		e->set_adjustment_saturation(1);
		e->set_adjustment_contrast(1);
		e->set_volumetric_fog_enabled(false);
		e->set_fog_enabled(false);
		e->set_glow_enabled(false);
	} else {
		e->set_background(Environment::BGMode(kohne.fon));
		e->set_ambient_source(Environment::AmbientSource(kohne.muhit));
		e->set_ambient_light_color(kohne.reng);
		e->set_ambient_light_energy(kohne.guc);
		e->set_tonemapper(Environment::ToneMapper(kohne.ton));
		e->set_adjustment_saturation(kohne.doyma);
		e->set_adjustment_contrast(kohne.kontrast);
		e->set_volumetric_fog_enabled(kohne.hecm);
		e->set_fog_enabled(kohne.duman);
		e->set_glow_enabled(kohne.parilti);
	}
	oyun->hava->goz->set_auto_exposure_enabled(!x);
	qlobal(x ? 1 : 0);
	isti_t = 0;
	if (!x) istileri_yenile();
}

/// Bədən istisi: sağ əsgər 1-ə yaxın, həlak olan bir neçə dəqiqəyə ətrafın temperaturuna enir
void Gece::istileri_yenile() {
	const Ref<Material> m = istilik_var ? Ref<Material>(isti_m) : Ref<Material>();
	for (Esger *e : oyun->esgerler) {
		MeshInstance3D *g = e->govde ? e->govde->mesh : nullptr;
		if (!g) continue;
		double isti = .92;
		if (e->beden.olu) {
			if (!olum_t.has(e->id())) olum_t[e->id()] = oyun->vaxt;
			isti = .28 + .60 * std::exp(-(oyun->vaxt - olum_t[e->id()]) / 150.0);
		}
		g->set_material_overlay(m);
		if (istilik_var) g->set_instance_shader_parameter(SN("isti"), isti);
	}
	if (Oyuncu *o = oyun->oyuncu)
		for (MeshInstance3D *g : altlar<MeshInstance3D>(o->qol_k)) {
			g->set_material_overlay(m);
			if (istilik_var) g->set_instance_shader_parameter(SN("isti"), .30);
		}
}

// ---------- infraqırmızı şüalar ----------
void Gece::suani_qoy(size_t i, const Vector3 &a, const Vector3 &yon, const TypedArray<RID> &xaric) {
	const Sua h = sua_at(get_world_3d(), a, a + yon * SUA_UZ, 1 | 4, xaric, true);
	const double m = h ? a.distance_to(h.position) : SUA_UZ;
	Sua_ &s = sualar[i];
	const Basis b = baxan(yon);
	s.xett->set_global_transform(Transform3D(b.scaled_local(V(1, 1, maxf(m, .05))), a + yon * (m * .5)));
	s.xett->set_visible(true);
	s.nokte->set_visible(bool(h));
	if (h) s.nokte->set_global_position(h.position + h.normal * .02);
}

void Gece::sualari_yenile() {
	for (Sua_ &s : sualar) {
		s.xett->set_visible(false);
		s.nokte->set_visible(false);
	}
	Oyuncu *o = oyun->oyuncu;
	const bool ggc = oyun->fx->aktiv() == GGC, oz = o && ggc && iq_silahi() && !o->beden.olu && !o->beden.hussuz && !o->dol;
	isiqlandirici->set_visible(oz && iq == LAZER_ISIQ);
	if (!ggc) return;
	if (oz && iq != SONUK) {
		const Vector3 a = o->model->get_global_transform() * o->hisse.agiz, kp = o->kam->get_global_position(), y = o->istiqamet();
		const Vector3 yon = o->nisan_k < .8 ? (kp + y * 40.0 - a).normalized() : y;
		TypedArray<RID> x;
		x.push_back(o->get_rid());
		for (const RID &r : o->govde->zona_rid) x.push_back(r);
		suani_qoy(0, a, yon, x);
		isiqlandirici->set_global_transform(Transform3D(baxan(yon), kp + yon * .5));
	}
	size_t i = 1;
	for (Esger *e : oyun->esgerler) {
		if (i >= sualar.size()) break;
		if (e->beden.olu || e->beden.hussuz || !e->gorur || !(e->teref == 0 || cihazli(e)) || !e->govde->silah_n || (e->govde->S && e->govde->S->tapanca)) continue;
		if (e->hal == Esger::YERDE || e->hal == Esger::TESLIM || (e->teref == 0 && oyun->hava->nov != Hava::GECE)) continue;
		const Transform3D w = e->govde->silah_n->get_global_transform();
		TypedArray<RID> x;
		x.push_back(e->get_rid());
		for (const RID &r : e->govde->zona_rid) x.push_back(r);
		suani_qoy(i++, w * e->govde->hisse.agiz, -sutun(w.basis, 2).normalized(), x);
	}
}

// ---------- işıqlandırıcı raket ----------
void Gece::raket_at(const Vector3 &hardan, const Vector3 &hedef) {
	Raket r;
	r.p = hardan + V(0, 1.8, 0);
	const Vector3 son = hedef + V(-Balistika::kulek.x * 8, 95, -Balistika::kulek.z * 8);
	r.v = (son - r.p) / RAKET_QALXMA;
	SpotLight3D *l = memnew(SpotLight3D);
	l->set_as_top_level(true);
	l->set_color(R(1.0, .90, .72));
	l->set_param(Light3D::PARAM_RANGE, 260);
	l->set_param(Light3D::PARAM_SPOT_ANGLE, 66);
	l->set_param(Light3D::PARAM_SPOT_ATTENUATION, .7);
	l->set_param(Light3D::PARAM_ATTENUATION, .5);
	l->set_param(Light3D::PARAM_SIZE, .3);
	l->set_param(Light3D::PARAM_VOLUMETRIC_FOG_ENERGY, 1.2);
	l->set_param(Light3D::PARAM_SHADOW_BIAS, .12);
	l->set_shadow(true);
	l->set_visible(false);
	add_child(l);
	l->set_basis(Basis(V_SAG, -PI * .5));
	r.isiq = l;
	Ref<SphereMesh> sm = yeni<SphereMesh>();
	sm->set_radius(.35);
	sm->set_height(.7);
	Ref<StandardMaterial3D> m = yeni<StandardMaterial3D>();
	m->set_shading_mode(BaseMaterial3D::SHADING_MODE_UNSHADED);
	m->set_flag(BaseMaterial3D::FLAG_DISABLE_FOG, true);
	m->set_albedo(R(14, 11.5, 8));
	r.alov = gorunen_cisim(this, sm, m);
	r.alov->set_as_top_level(true);
	kolgesiz(r.alov);
	r.alov->set_global_position(r.p);
	Ses::cal("fit", r.p, 6, 20, .6);
	raketler.push_back(r);
}

double Gece::raket_isigi(const Vector3 &p) const {
	double en = 0;
	for (const Raket &r : raketler)
		if (r.isiq->is_visible()) en = maxf(en, .95 * (1.0 - smoothstep(70.0, 190.0, xz(p - r.p).length())));
	return en;
}

void Gece::raketleri_yenile(double dt) {
	for (Raket &r : raketler) {
		r.t += dt;
		const double y = r.t - RAKET_QALXMA;
		if (y < 0) {
			r.p += r.v * dt;
		} else { // paraşütdə: küləklə sürüşür, yırğalanır, işığı titrəyir
			r.p += V(Balistika::kulek.x * .55, -2.3, Balistika::kulek.z * .55) * dt;
			const double s = smoothstep(0, .5, y) * (1.0 - smoothstep(RAKET_OMUR - 3, RAKET_OMUR, y)), tit = 1.0 + .07 * std::sin(t * 31) + .06 * std::sin(t * 47.3 + 1);
			r.isiq->set_visible(s > 0);
			r.isiq->set_param(Light3D::PARAM_ENERGY, 2.3 * s * tit);
			r.isiq->set_global_position(r.p);
			r.isiq->set_basis(Basis(V_SAG, -PI * .5 + .10 * std::sin(t * 1.1)) * Basis(V_UST, .10 * std::sin(t * .83 + 2)));
			r.alov->set_scale(Vector3(1, 1, 1) * real_t(maxf(.05, s * tit)));
		}
		r.alov->set_global_position(r.p);
	}
	raketler.erase(std::remove_if(raketler.begin(), raketler.end(), [](const Raket &r) {
		if (r.t < RAKET_QALXMA + RAKET_OMUR) return false;
		r.isiq->queue_free();
		r.alov->queue_free();
		return true;
	}), raketler.end());

	if (oyun->hava->nov != Hava::GECE || raket_say <= 0 || !raketler.empty()) return;
	Esger *atan = nullptr;
	for (Esger *e : oyun->dusmenler())
		if (e->hal == Esger::DOYUS && !e->beden.olu && !e->beden.hussuz && e->son_yer != V_SONSUZ && (!atan || !e->gorur)) atan = e;
	if (!atan) return;
	raket_t -= dt;
	if (raket_t > 0) return;
	raket_t = randf_range(45, 75);
	raket_say--;
	raket_at(atan->yer(), atan->son_yer);
	if (!xeberdar) {
		xeberdar = true;
		oyun->mesaj("Dəstə"_s, "İşıqlandırıcı raket! Kölgəyə çəkilin, işıqda bizi gündüz kimi görürlər."_s);
	}
}

// ---------- axın ----------
void Gece::_process(double dt) {
	if (oyun->hal == Esas::PLAN || get_tree()->is_paused()) return;
	t += dt;
	const bool x = oyun->fx->aktiv() == ISTILIK;
	if (x != istilik_var) istilik(x);
	if (istilik_var && (isti_t -= dt) <= 0) {
		isti_t = .5;
		istileri_yenile();
	}
	sualari_yenile();
	raketleri_yenile(dt);
}
