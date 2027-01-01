#include "hava.h"

#include "gece.h"

#include "esas.h"
#include "esger.h"
#include "gulle_sistemi.h"
#include "oyuncu.h"
#include "ses.h"
#include "tustu.h"
#include "xerite.h"

#include <godot_cpp/classes/cylinder_mesh.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/panorama_sky_material.hpp>
#include <godot_cpp/classes/quad_mesh.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/classes/sky.hpp>

#include <algorithm>

const Hava::Hal &Hava::NOV(int i) {
	static const std::vector<Hal> *t = new std::vector<Hal>{
		{ .ad = "Gündüz"_s, .tesvir = "Açıq hava, hər iki tərəf uzağı görür."_s, .sema = "sema", .sema_u = 0, .azimut = 0, .hund = 48,
				.gunes = R(1.0, .94, .85), .gunes_e = 2.7, .silah_e = 2.4, .yumsaq = .5, .sema_e = 1.0, .muhit_e = 1.0, .duman = R(.50, .58, .70), .duman_six = .00055, .hecm = 0,
				.parlaqliq = 1.3, .orta = .24, .doyma = 1.06, .kontrast = 1.04, .gorus = 20000, .isiq = 1.0, .ses = 1.0, .yagis = 0, .temperatur = 18, .lampa = false },
		{ .ad = "Səhər dumanı"_s, .tesvir = "Günəş yeni çıxır, duman uzaq görünüşü kəsir. Yaxınlaşmaq asandır."_s, .sema = "sema_seher", .sema_u = .6073, .azimut = 100, .hund = 8.5,
				.gunes = R(1.0, .66, .38), .gunes_e = 2.6, .silah_e = 2.0, .yumsaq = .9, .sema_e = .42, .muhit_e = 1.0, .duman = R(.62, .56, .52), .duman_six = .0024, .hecm = .010,
				.parlaqliq = 1.3, .orta = .26, .doyma = 1.05, .kontrast = 1.05, .gorus = 900, .isiq = .75, .ses = 1.1, .yagis = 0, .temperatur = 9, .lampa = true },
		{ .ad = "Qürub"_s, .tesvir = "Günəş dəniz tərəfdən, alçaqdan vurur. Uzun kölgələr, gözqamaşdırıcı işıq."_s, .sema = "sema_qurub", .sema_u = .6041, .azimut = 238, .hund = 7,
				.gunes = R(1.0, .52, .26), .gunes_e = 2.7, .silah_e = 2.0, .yumsaq = .9, .sema_e = .27, .muhit_e = 1.0, .duman = R(.56, .42, .42), .duman_six = .0010, .hecm = .004,
				.parlaqliq = 1.5, .orta = .18, .doyma = 1.08, .kontrast = 1.05, .gorus = 7000, .isiq = .65, .ses = 1.0, .yagis = 0, .temperatur = 16, .lampa = true },
		{ .ad = "Yağış"_s, .tesvir = "Leysan addım səsini və atəşi batırır, görünüş azdır. Külək güllələri daha çox aparır."_s, .sema = "sema_yagis", .sema_u = .4691, .azimut = 169, .hund = 55,
				.gunes = R(.86, .92, 1.0), .gunes_e = .22, .silah_e = .3, .yumsaq = 4.0, .sema_e = .16, .muhit_e = 1.0, .duman = R(.40, .44, .48), .duman_six = .0022, .hecm = .006,
				.parlaqliq = 2.1, .orta = .08, .doyma = .92, .kontrast = 1.05, .gorus = 1100, .isiq = .70, .ses = .5, .yagis = 1, .temperatur = 11, .lampa = true },
		{ .ad = "Gecə"_s, .tesvir = "Ay işığı. Düşmən yalnız lampa və fənər altında yaxşı görür. Sizdə gecə görmə cihazı var (K)."_s, .sema = "sema_gece", .sema_u = .5990, .azimut = 150, .hund = 30,
				.gunes = R(.60, .74, 1.0), .gunes_e = .15, .silah_e = .13, .yumsaq = .6, .sema_e = .055, .muhit_e = 1.0, .duman = R(.007, .010, .015), .duman_six = .0012, .hecm = .005,
				.parlaqliq = 4.3, .orta = .009, .doyma = .85, .kontrast = 1.03, .gorus = 5000, .isiq = .12, .ses = 1.25, .yagis = 0, .temperatur = 12, .lampa = true },
	};
	return (*t)[size_t(clampi(i, 0, SAY - 1))];
}

// ---------- lampa ----------
Lampa *Lampa::yarat(Esas *oyun, const Vector3 &p, const Vector3 &yon, double uzaq, double bucaq, const Color &c, bool direk) {
	Lampa *l = memnew(Lampa);
	l->oyun = oyun;
	oyun->hava->add_child(l);
	l->set_global_position(p);
	Xerite *x = oyun->xerite;
	const Vector3 y = V(yon.x, 0, yon.z).normalized();
	if (direk) {
		const double h = p.y - x->y(p.x, p.z) + .35;
		const Vector3 d = p - y * .75;
		x->qutu(V(d.x, p.y + .2 - h * .5, d.z), V(.09, h, .09), Mat::POLAD, "cerceve", 0, String(), false);
		x->gor(l, V(0, .16, 0) - y * .36, V(absf(y.x) > .5 ? .84 : .05, .05, absf(y.x) > .5 ? .05 : .84), "cerceve");
	}
	StaticBody3D *b = x->qutu(p + V(0, .07, 0), V(.30, .10, .30), Mat::POLAD, "qara", 0, String(), false);
	b->set_meta(SN("hedef"), l);
	b->set_meta(SN("yekpare"), true);
	l->suse.instantiate();
	l->suse->set_albedo(R(.35, .35, .33));
	l->suse->set_roughness(.25);
	MeshInstance3D *s = gorunen_cisim(l, qutu_mesh(V(.24, .03, .24)), l->suse);
	kolgesiz(s);
	SpotLight3D *i = memnew(SpotLight3D);
	i->set_color(c);
	i->set_param(Light3D::PARAM_RANGE, uzaq);
	i->set_param(Light3D::PARAM_SPOT_ANGLE, bucaq);
	i->set_param(Light3D::PARAM_SPOT_ATTENUATION, .7);
	i->set_param(Light3D::PARAM_ATTENUATION, 1.1);
	i->set_param(Light3D::PARAM_VOLUMETRIC_FOG_ENERGY, 1.4);
	i->set_param(Light3D::PARAM_SPECULAR, .6);
	i->set_param(Light3D::PARAM_SIZE, .12);
	i->set_shadow(true);
	i->set_param(Light3D::PARAM_SHADOW_BIAS, .05);
	i->set_enable_distance_fade(true);
	i->set_distance_fade_begin(260);
	i->set_distance_fade_shadow(70);
	i->set_distance_fade_length(40);
	i->set_visible(false);
	l->add_child(i);
	i->set_position(V(0, -.06, 0));
	i->set_basis(baxan(yon.normalized()));
	l->isiq = i;
	return l;
}

void Lampa::yandir(double guc) {
	if (!sag) return;
	yanir = guc > 0;
	isiq->set_visible(yanir);
	isiq->set_param(Light3D::PARAM_ENERGY, guc);
	suse->set_feature(BaseMaterial3D::FEATURE_EMISSION, yanir);
	suse->set_emission(isiq->get_color());
	suse->set_emission_energy_multiplier(guc * .9);
}
void Lampa::sondur() {
	yandir(0);
	sag = false;
}
void Lampa::vuruldu() {
	if (!sag) return;
	const bool y = yanir;
	sondur();
	const Vector3 p = get_global_position();
	oyun->gulleler->toz_at(p, V_ALT, Mat::SUSE, 1.2);
	if (y) oyun->gulleler->qigilcim(p, V_ALT);
	Ses::cal("suse", p, 0, 7);
	oyun->sesi_yay(p, 30);
}

// ---------- qurulma ----------
Hava *Hava::yarat(Esas *oyun) {
	Hava *h = memnew(Hava);
	h->oyun = oyun;
	oyun->hava = h;
	oyun->add_child(h);
	h->gunes = Xerite::GUNES.normalized();
	RenderingServer::get_singleton()->global_shader_parameter_set(SN("yas"), 0.0);
	h->lampa_qur();
	return h;
}

void Hava::lampa_qur() {
	const double Y = Xerite::BAZA_Y;
	const Color ISTI = R(1.0, .70, .38), SOYUQ = R(.80, .90, 1.0), OTAQ = R(1.0, .78, .50);
	auto l = [&](double x, double y, double z, const Vector3 &yon, double uz, double b, const Color &c, bool direk = false) { lampalar.push_back(Lampa::yarat(oyun, V(x, Y + y, z), yon, uz, b, c, direk)); };
	// həyət: dirəklər divarın yanında, işıq içəri və qapının qabağına düşür
	l(-5.6, 5.2, .9, V(.25, -1, .35), 19, 68, ISTI, true);
	l(5.6, 5.2, -1.0, V(-.25, -1, -.35), 19, 68, ISTI, true);
	l(49.0, 5.0, -42.6, V(-.35, -1, -.10), 18, 66, ISTI, true);
	l(-31.4, 5.0, -79.0, V(-.10, -1, .35), 17, 66, ISTI, true);
	l(4.0, 5.6, -39.0, V(-.30, -1, -.10), 21, 70, SOYUQ, true);
	l(-46.6, 5.2, -44.0, V(.35, -1, .05), 18, 66, ISTI, true);
	// binaların qapı üstü
	l(-26.2, 2.9, -54.60, V(0, -1, .45), 12, 64, ISTI);
	l(20.8, 2.55, -61.60, V(0, -1, .45), 11, 64, ISTI);
	l(15.65, 3.9, -22.0, V(-.45, -1, 0), 13, 64, SOYUQ);
	l(-29.6, 2.45, -22.7, V(.45, -1, 0), 10, 64, ISTI);
	// otaqlar
	l(-29.0, 3.00, -60.5, V(0, -1, .02), 9, 76, OTAQ);
	l(-21.0, 3.00, -60.5, V(0, -1, .02), 9, 76, OTAQ);
	l(19.0, 2.60, -66.0, V(0, -1, .02), 9, 76, OTAQ);
	l(27.5, 2.60, -66.0, V(0, -1, .02), 9, 76, OTAQ);
	l(23.0, 4.10, -22.0, V(0, -1, .02), 11, 74, SOYUQ);
	l(-34.0, 2.45, -22.5, V(0, -1, .02), 8, 76, OTAQ);
	// dəniz yolunda iki dirək: cənubdan gələni göstərir
	for (double z : { 34.0, 78.0 }) {
		const double x = std::sin(z * .02) * 9.0 * smoothstep(4.0, 50.0, z) + 4.6;
		lampalar.push_back(Lampa::yarat(oyun, oyun->xerite->yerde(x, z, 5.4), V(-.45, -1, 0), 18, 66, ISTI, true));
	}
}

/// Gecə gəzən düşmənlərin sinə fənəri: döyüşdə söndürürlər
void Hava::fener_qur() {
	for (Esger *e : oyun->dusmenler()) {
		if (e->marsrut.empty() || e->sabit || oyun->gece->cihazli(e)) continue;
		SpotLight3D *i = memnew(SpotLight3D);
		i->set_color(R(.92, .96, 1.0));
		i->set_param(Light3D::PARAM_RANGE, 34);
		i->set_param(Light3D::PARAM_SPOT_ANGLE, 19);
		i->set_param(Light3D::PARAM_SPOT_ATTENUATION, 1.3);
		i->set_param(Light3D::PARAM_ATTENUATION, .9);
		i->set_param(Light3D::PARAM_ENERGY, 5);
		i->set_param(Light3D::PARAM_VOLUMETRIC_FOG_ENERGY, 2.2);
		i->set_shadow(true);
		i->set_enable_distance_fade(true);
		i->set_distance_fade_begin(220);
		i->set_distance_fade_shadow(60);
		i->set_distance_fade_length(40);
		e->add_child(i);
		i->set_position(V(.13, 1.36, -.24));
		Ref<StandardMaterial3D> m = yeni<StandardMaterial3D>();
		m->set_shading_mode(BaseMaterial3D::SHADING_MODE_UNSHADED);
		m->set_albedo(R(9, 9.4, 10));
		MeshInstance3D *s = gorunen_cisim(i, qutu_mesh(V(.035, .035, .02)), m);
		kolgesiz(s);
		fenerler.push_back({ e->id(), i, s });
	}
}

void Hava::tetbiq(int n) {
	nov = int(clampi(n, 0, SAY - 1));
	const Hal &h = hal();
	Xerite *x = oyun->xerite;
	Environment *e = x->duman_muhit.ptr();
	DirectionalLight3D *g = x->gunes;
	Balistika::temperatur_c = h.temperatur;
	if (nov != GUNDUZ) {
		const double a = deg_to_rad(h.azimut), el = deg_to_rad(h.hund);
		gunes = V(std::sin(a) * std::cos(el), std::sin(el), -std::cos(a) * std::cos(el));
		Ref<PanoramaSkyMaterial> sm = e->get_sky()->get_material();
		sm->set_panorama(yukle<Texture2D>(String("res://model/") + h.sema + ".exr"));
		sm->set_energy_multiplier(h.sema_e);
		e->set_sky_rotation(V(0, h.sema_u * TAU - a, 0));
	}
	g->set_basis(baxan(-gunes));
	g->set_color(h.gunes);
	g->set_param(Light3D::PARAM_ENERGY, h.gunes_e);
	g->set_param(Light3D::PARAM_SIZE, h.yumsaq);
	e->set_ambient_light_energy(h.muhit_e);
	e->set_tonemap_exposure(h.parlaqliq);
	e->set_fog_light_color(h.duman);
	e->set_fog_density(h.duman_six);
	e->set_adjustment_contrast(h.kontrast);
	e->set_adjustment_saturation(h.doyma);
	if (nov == SEHER || nov == QURUB) { // uzaq ağaclar göyün rənginə qarışsın
		e->set_fog_sun_scatter(.14);
		e->set_fog_aerial_perspective(.85);
	}
	if (nov == GECE) {
		e->set_glow_intensity(.36);
		e->set_glow_bloom(.03);
		e->set_glow_hdr_bleed_threshold(.8);
		e->set_fog_aerial_perspective(.2);
		e->set_fog_sun_scatter(0);
	}
	e->set_volumetric_fog_enabled(h.hecm > 0);
	if (h.hecm > 0) {
		e->set_volumetric_fog_density(h.hecm);
		e->set_volumetric_fog_albedo(R(.92, .94, .97));
		e->set_volumetric_fog_anisotropy(.55);
		e->set_volumetric_fog_length(130);
		e->set_volumetric_fog_detail_spread(2.2);
		e->set_volumetric_fog_ambient_inject(nov == GECE ? .15 : .8);
		e->set_volumetric_fog_sky_affect(.6);
	}
	// göz: açıq yerdə 1, qaranlıq otaqda bir dayanacaq artır, parlaq işıqda azalır
	goz.instantiate();
	goz->set_auto_exposure_enabled(true);
	goz->set_dof_blur_near_distance(.26);
	goz->set_dof_blur_near_transition(.14);
	goz->set_auto_exposure_scale(h.orta);
	goz->set_auto_exposure_speed(1.6);
	goz->set_auto_exposure_min_sensitivity(h.orta * .62 * 800);
	goz->set_auto_exposure_max_sensitivity(h.orta * 2.0 * 800);
	x->goz_qoy(goz);

	x->islat(h.yagis);
	RenderingServer::get_singleton()->global_shader_parameter_set(SN("yas"), h.yagis);
	for (Lampa *l : lampalar) l->yandir(h.lampa ? (nov == GECE ? 3.2 : 4.5) : 0);
	oyun->gece->tetbiq();
	if (nov == GECE) fener_qur();
	if (h.yagis > 0) {
		yagis_qur();
		simsek_t = randf_range(12, 30);
	}
	if (h.yagis > 0 && Balistika::kulek.length() < 4.5) Balistika::kulek = (Balistika::kulek + V(.001, 0, 0)).normalized() * randf_range(5, 9);
	Ses::fon_sus();
	Ses::fon("fon_kulek", h.yagis > 0 ? -19 : -26);
	if (h.yagis > 0) Ses::fon("fon_yagis", -13);
	if (nov == GECE) Ses::fon("fon_gece", -27);
	if (nov == SEHER || nov == GUNDUZ) Ses::fon("fon_qus", nov == SEHER ? -22 : -27);
}

// ---------- yağış ----------
/// Dam xəritəsi: bazada hər yarım metrin üstündə nə var. Damcılar damdan aşağı keçmir.
void Hava::dam_yenile(const Rect2 &r) {
	if (dam_i.is_null()) return;
	const int W = Xerite::SEN, H = Xerite::SUZ;
	const int x0 = int(clampi(floori((r.position.x - Xerite::SX) / Xerite::XANA), 0, W)), x1 = int(clampi(floori((r.position.x + r.size.x - Xerite::SX) / Xerite::XANA) + 1, 0, W));
	const int z0 = int(clampi(floori((r.position.y - Xerite::SZ) / Xerite::XANA), 0, H)), z1 = int(clampi(floori((r.position.y + r.size.y - Xerite::SZ) / Xerite::XANA) + 1, 0, H));
	for (int j = z0; j < z1; j++)
		for (int i = x0; i < x1; i++) {
			const double x = Xerite::SX + (i + .5) * Xerite::XANA, z = Xerite::SZ + (j + .5) * Xerite::XANA;
			const Sua s = oyun->xerite->isin(V(x, 40, z), V(x, 8, z));
			dam_i->set_pixel(i, j, R(s ? s.position.y : oyun->xerite->y(x, z), 0, 0));
		}
	dam->update(dam_i);
}

void Hava::yagis_qur() {
	dam_i = Image::create(Xerite::SEN, Xerite::SUZ, false, Image::FORMAT_RF);
	dam = ImageTexture::create_from_image(dam_i);
	dam_yenile(Rect2(real_t(Xerite::SX), real_t(Xerite::SZ), real_t(Xerite::SEN * Xerite::XANA), real_t(Xerite::SUZ * Xerite::XANA)));
	struct Qat { const char *seyder; int say; Vector3 qutu; double en, uz, guc; };
	const Qat QAT[] = { { "yagis", 9000, V(22, 14, 22), .0034, .36, .55 }, { "yagis", 7000, V(80, 34, 80), .011, 1.1, .24 }, { "sicrama", 2600, V(26, 1, 26), .034, .05, .34 } };
	for (const Qat &q : QAT) {
		Ref<ShaderMaterial> m = oyun->xerite->yagis_materiali(q.seyder);
		m->set_shader_parameter("dam", dam);
		m->set_shader_parameter("dam_d", Vector4(real_t(Xerite::SX), real_t(Xerite::SZ), real_t(Xerite::SEN * Xerite::XANA), real_t(Xerite::SUZ * Xerite::XANA)));
		m->set_shader_parameter("qutu", q.qutu);
		m->set_shader_parameter("kulek", xz(Balistika::kulek) * .55);
		m->set_shader_parameter("olcu", V2(q.en, q.uz));
		m->set_shader_parameter("guc", q.guc);
		Ref<QuadMesh> qm = yeni<QuadMesh>();
		qm->set_size(V2(1, 1));
		qm->set_material(m);
		Ref<MultiMesh> mm = yeni<MultiMesh>();
		mm->set_transform_format(MultiMesh::TRANSFORM_3D);
		mm->set_use_custom_data(true);
		mm->set_mesh(qm);
		mm->set_instance_count(q.say);
		for (int i = 0; i < q.say; i++) {
			mm->set_instance_transform(i, Transform3D());
			mm->set_instance_custom_data(i, R(randf(), randf(), randf(), randf()));
		}
		MultiMeshInstance3D *n = memnew(MultiMeshInstance3D);
		n->set_multimesh(mm);
		n->set_custom_aabb(AABB(V(-600, -50, -600), V(1200, 400, 1200)));
		kolgesiz(n);
		add_child(n);
		damcilar.push_back(n);
	}
}

/// Şimşək: göy və işıq bir anlıq parlayır, gurultu məsafəyə görə gecikir
void Hava::simsek(double dt) {
	Environment *e = oyun->xerite->duman_muhit.ptr();
	const Hal &h = hal();
	simsek_t -= dt;
	if (simsek_t <= 0) {
		simsek_t = randf_range(25, 70);
		parilti = 1;
		const double uz = randf_range(700, 3500);
		sonra(this, uz / 340.0, false, [uz]() { Ses::ui("goy", -6 - uz / 350.0, randf_range(.85, 1.1)); });
	}
	if (parilti <= 0) return;
	parilti = maxf(parilti - dt * 2.6, 0);
	const double p = parilti * parilti * (std::sin(parilti * 38) > -.2 ? 1.0 : .25); // titrəyən boşalma
	Ref<PanoramaSkyMaterial> sm = e->get_sky()->get_material();
	sm->set_energy_multiplier(h.sema_e * (1.0 + 2.2 * p));
	oyun->xerite->gunes->set_param(Light3D::PARAM_ENERGY, h.gunes_e + 2.4 * p);
}

// ---------- görmə ----------
double Hava::isiqlanma(const Vector3 &p) const {
	double en = 0;
	auto bax = [&](SpotLight3D *i, double pay) {
		const Transform3D t = i->get_global_transform();
		const Vector3 v = p - t.origin;
		const double uz = i->get_param(Light3D::PARAM_RANGE), m = v.length();
		if (m > uz) return;
		const double c = m > .5 ? -sutun(t.basis, 2).dot(v / m) : 1.0, k = std::cos(deg_to_rad(i->get_param(Light3D::PARAM_SPOT_ANGLE)));
		if (c < k) return;
		const double q = pay * std::sqrt(1.0 - m / uz) * smoothstep(k, lerpf(k, 1, .5), c);
		if (q > en && (m < 1.5 || oyun->xerite->gorunur(t.origin + v.normalized() * .6, p))) en = q;
	};
	for (Lampa *l : lampalar)
		if (l->yanir) bax(l->isiq, 1.0);
	for (const Fener &f : fenerler)
		if (f.isiq->is_visible()) bax(f.isiq, .9);
	return en;
}

double Hava::gorunme(const Canli *bax, const Vector3 &g, Canli *d, double m) const {
	const Hal &h = hal();
	const double hava = std::exp(-3.912 * m / h.gorus) * oyun->tustu->kecirilme(g, d->merkez());
	if (h.isiq >= .99) return hava;
	const bool cihaz = bax->teref == 0 || oyun->gece->cihazli(bax);
	double q = cihaz ? maxf(h.isiq, .6) : h.isiq;
	if (cihaz && bax->teref == 1) q = maxf(q, oyun->gece->iq_izi(d)); // oyunçunun infraqırmızı lazeri
	if (nov == GECE && q < .95) {
		const double *a = atislar.getptr(d->id());
		if (a && t - *a < .5) q = maxf(q, .8);
		q = maxf(q, lerpf(q, 1.0, maxf(isiqlanma(d->merkez()), oyun->gece->raket_isigi(d->merkez()))));
	}
	return q * hava;
}

void Hava::atis(const Canli *s) {
	if (nov == GECE && s) atislar[const_cast<Canli *>(s)->id()] = t;
}
void Hava::partlayis(const Vector3 &p, double tnt) {
	for (Lampa *l : lampalar)
		if (l->sag && l->get_global_position().distance_to(p) < 9.0 * std::pow(tnt, 1.0 / 3.0)) l->vuruldu();
}
double Hava::lampa_payi() const {
	double n = 0;
	for (const Lampa *l : lampalar) n += l->yanir;
	return n / double(lampalar.size());
}

void Hava::_process(double dt) {
	if (oyun->hal == Esas::PLAN || get_tree()->is_paused()) return;
	t += dt;
	if (hal().yagis > 0) simsek(dt);
	for (Fener &f : fenerler) {
		Canli *c = canli_tap(f.kim);
		Esger *e = c ? c->esger() : nullptr;
		if (!e || e->is_queued_for_deletion()) {
			f.isiq = nullptr;
			continue;
		}
		const bool x = (e->hal == Esger::NOVBE || e->hal == Esger::SUBHE) && !e->beden.olu;
		if (x != f.isiq->is_visible()) f.isiq->set_visible(x);
		if (x) { // yeriyəndə fənər yırğalanır
			const double s = double(f.kim % 97);
			f.isiq->set_rotation(V(-.13 + std::sin(t * 1.3 + s) * .035 + std::sin(t * 5.1 + s) * .008, std::sin(t * .7 + s) * .10, 0));
		}
	}
	fenerler.erase(std::remove_if(fenerler.begin(), fenerler.end(), [](const Fener &f) { return !f.isiq; }), fenerler.end());
}
