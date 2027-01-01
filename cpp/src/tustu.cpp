#include "tustu.h"

#include "balistika.h"
#include "ekran_fx.h"
#include "esas.h"
#include "gulle_sistemi.h"
#include "hava.h"
#include "muhit.h"
#include "ses.h"
#include "xerite.h"

#include <godot_cpp/classes/curve.hpp>
#include <godot_cpp/classes/curve_texture.hpp>
#include <godot_cpp/classes/fast_noise_lite.hpp>
#include <godot_cpp/classes/gradient.hpp>
#include <godot_cpp/classes/gradient_texture1_d.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/quad_mesh.hpp>

#include <algorithm>

namespace {
using PPM = ParticleProcessMaterial;
struct MatE;
struct HisE;
struct HazirE;

/// Partlayışın yerdə qoyduğu his: şüalı, kənarı dişli ləkə
Ref<ImageTexture> his_sekli() {
	Ref<ImageTexture> &t = kes<Ref<ImageTexture>, HisE>();
	if (t.is_valid()) return t;
	Ref<FastNoiseLite> f = yeni<FastNoiseLite>();
	f->set_seed(12);
	f->set_frequency(.03);
	const int N = 256;
	Ref<Image> im = Image::create(N, N, true, Image::FORMAT_RGBA8);
	for (int y = 0; y < N; y++)
		for (int x = 0; x < N; x++) {
			const double X = (x + .5) / N * 2 - 1, Y = (y + .5) / N * 2 - 1, l = std::sqrt(X * X + Y * Y), a = std::atan2(Y, X);
			const double sua = .5 + .5 * f->get_noise_2d(std::cos(a) * 90, std::sin(a) * 90), n = .5 + .5 * f->get_noise_2d(x * 1.3 + 300, y * 1.3);
			const double g = clampf(1.0 - smoothstep(.10, .45 + .55 * sua, l), 0, 1) * (.55 + .6 * n), i = 1.0 - smoothstep(.0, .30, l);
			im->set_pixel(x, y, R(.030 + .05 * n * (1 - i), .025 + .042 * n * (1 - i), .020 + .032 * n * (1 - i), clampf(g * 1.15, 0, .96)));
		}
	im->generate_mipmaps();
	t = ImageTexture::create_from_image(im);
	return t;
}
} // namespace

Ref<ShaderMaterial> Tustu::material(const char *sekil, double isti, bool dik, double gedis, double dovr, double yumsaq, double qabaq) {
	HashMap<String, Ref<ShaderMaterial>> &k = kes<HashMap<String, Ref<ShaderMaterial>>, MatE>();
	const String ad = String(sekil) + vformat("|%.2f|%s|%.2f|%.1f|%.2f|%.1f", isti, dik, gedis, dovr, yumsaq, qabaq);
	if (Ref<ShaderMaterial> *m = k.getptr(ad)) return *m;
	auto s = [&](const char *x) { return yukle<Texture2D>(String(GulleSistemi::FX) + sekil + x + ".png"); };
	Ref<ShaderMaterial> m = Muhit::seyder("tustu", { { "a_s", s("_a") }, { "b_s", s("_b") }, { "isti", isti }, { "dik", dik }, { "gedis", gedis }, { "dovr", dovr }, { "yumsaq", yumsaq }, { "qabaq", qabaq }, { "yaxin", dik ? 1.5 : minf(yumsaq * 1.4, .9) } });
	k[ad] = m;
	return m;
}

GPUParticles3D *Tustu::topa(Node *v, const Topa &t) {
	GPUParticles3D *g = memnew(GPUParticles3D);
	g->set_amount(t.say);
	g->set_lifetime(t.omur);
	g->set_one_shot(!t.davam);
	g->set_explosiveness_ratio(t.davam ? 0 : 1);
	g->set_use_local_coordinates(false);
	g->set_fixed_fps(0);
	g->set_draw_order(GPUParticles3D::DRAW_ORDER_VIEW_DEPTH);
	kolgesiz(g);
	const double q = t.olcu * 1.5 + (t.v1 + absf(t.cazibe) + 3) * minf(t.omur, 6);
	g->set_visibility_aabb(AABB(V(-q, -q, -q), V(2 * q, 2 * q, 2 * q)));
	Ref<PPM> m = yeni<PPM>();
	auto p = [&](PPM::Parameter x, double a, double b) {
		m->set_param_min(x, a);
		m->set_param_max(x, b);
	};
	m->set_direction(t.halqa ? V_SAG : V_UST);
	m->set_spread(t.halqa ? 180 : t.yayilma);
	if (t.halqa) m->set_flatness(1);
	p(PPM::PARAM_INITIAL_LINEAR_VELOCITY, t.v0, t.v1);
	p(PPM::PARAM_DAMPING, t.sonme * .7, t.sonme * 1.2);
	m->set_gravity(V(Balistika::kulek.x * t.kulek, t.cazibe, Balistika::kulek.z * t.kulek));
	if (t.radius > 0) {
		m->set_emission_shape(PPM::EMISSION_SHAPE_SPHERE);
		m->set_emission_sphere_radius(t.radius);
	}
	p(PPM::PARAM_SCALE, t.say > 1 ? .7 : 1.0, t.say > 1 ? 1.25 : 1.0);
	if (!t.dik) {
		p(PPM::PARAM_ANGLE, -180, 180);
		p(PPM::PARAM_ANGULAR_VELOCITY, -9, 9);
	}
	p(PPM::PARAM_ANIM_OFFSET, 0, 1);
	m->set_lifetime_randomness(t.say > 1 ? .3 : 0);
	m->set_color(t.reng);
	Ref<Gradient> gr = yeni<Gradient>();
	gr->set_color(0, R(1, 1, 1, t.davam ? 0 : 1));
	gr->set_color(1, R(1, 1, 1, 0));
	if (t.davam) gr->add_point(.12, R(1, 1, 1, 1));
	gr->add_point(t.itme, R(1, 1, 1, 1));
	Ref<GradientTexture1D> gt = yeni<GradientTexture1D>();
	gt->set_gradient(gr);
	m->set_color_ramp(gt);
	if (t.boyume0 != t.boyume1) {
		Ref<Curve> c = yeni<Curve>();
		c->set_max_value(maxf(t.boyume0, t.boyume1));
		for (int i = 0; i <= 6; i++) c->add_point(V2(i / 6.0, lerpf(t.boyume0, t.boyume1, std::pow(i / 6.0, .5))));
		Ref<CurveTexture> ct = yeni<CurveTexture>();
		ct->set_curve(c);
		m->set_param_texture(PPM::PARAM_SCALE, ct);
	}
	g->set_process_material(m);
	Ref<QuadMesh> qm = yeni<QuadMesh>();
	qm->set_size(V2(t.olcu, t.olcu));
	if (t.dik) qm->set_center_offset(V(0, t.olcu * .49, 0));
	qm->set_material(material(t.sekil, t.isti, t.dik, t.gedis, t.dovr, t.yumsaq, t.qabaq));
	g->set_draw_pass_mesh(0, qm);
	v->add_child(g);
	g->set_emitting(true);
	return g;
}

void Tustu::partlayis(const Vector3 &p, double tnt) {
	Xerite *x = oyun->xerite;
	const double W = std::pow(tnt, 1.0 / 3.0), o = 13.0 * std::pow(W, 1.35), yer_y = x->y(p.x, p.z);
	const bool su = yer_y < 0 && p.y < 1.0, yerde = p.y - yer_y < 1.5 * W;
	const Color torpaq = su ? R(.80, .84, .86) : R(.30, .245, .18), toz = su ? R(.85, .88, .90) : R(.46, .39, .30);
	Node3D *kok = dugum_yarat<Node3D>(this);
	kok->set_global_position(p);
	// od kürəsi və qalxan qara tüstü: bir böyük + iki kiçik topa. Qumbarada od demək olar görünmür
	const bool boyuk = tnt > .6;
	const double odd = boyuk ? 1.0 : .62;
	GPUParticles3D *od = topa(kok, { .sekil = "partlayis", .say = 1, .omur = 2.6 + 2.4 * W, .olcu = o * odd, .reng = R(.27, .24, .21), .isti = su ? 9.0 : (boyuk ? 26.0 : 12.0), .gedis = boyuk ? .43 : .34, .yumsaq = .15 * o, .dik = true, .itme = .6 });
	od->set_sorting_offset(real_t(.35 * o)); // alov torpaq sütununun qabağında çəkilir
	if (boyuk) topa(kok, { .sekil = "partlayis", .say = 2, .omur = 2.0 + 1.6 * W, .olcu = o * .62, .reng = R(.24, .21, .18), .isti = su ? 6.0 : 20.0, .gedis = .45, .yumsaq = .1 * o, .radius = .10 * o, .dik = true, .itme = .6 })->set_sorting_offset(real_t(.35 * o));
	if (yerde) {
		topa(kok, { .sekil = "torpaq", .say = tnt > 1 ? 2 : 1, .omur = 1.6 + 1.35 * W, .olcu = o * 1.05, .reng = torpaq, .gedis = .62, .yumsaq = .06 * o, .radius = .02 * o, .dik = true, .itme = .7 });
		// yer boyu qaçan toz halqası
		topa(kok, { .sekil = "bulud", .say = int(12 + 8 * W), .omur = 2.0 + 2.0 * W, .olcu = o * .42, .reng = R(toz.r, toz.g, toz.b, .62), .v0 = .55 * o, .v1 = 1.25 * o, .sonme = 1.2 * o, .kulek = .25, .boyume0 = .35, .boyume1 = 1.35, .gedis = .8, .yumsaq = .12 * o, .radius = .05 * o, .halqa = true, .itme = .30 });
	}
	// uzun qalan tüstü: küləklə sürüşür
	topa(kok, { .sekil = "bulud", .say = int(6 + 6 * W), .omur = 6.0 + 8.0 * W, .olcu = o * .62, .reng = R(.34, .32, .30, .42), .v0 = .10 * o, .v1 = .42 * o, .yayilma = 60, .sonme = .35 * o, .cazibe = .25, .kulek = .16, .boyume0 = .45, .boyume1 = 1.7, .gedis = .8, .yumsaq = .15 * o, .radius = .12 * o, .itme = .35 });
	oyun->gulleler->qelpe_seli(p, W);

	const bool gece = oyun->hava->nov == Hava::GECE;
	OmniLight3D *isiq = memnew(OmniLight3D);
	isiq->set_color(R(1, .64, .30));
	isiq->set_param(Light3D::PARAM_RANGE, 26 * W);
	isiq->set_param(Light3D::PARAM_ATTENUATION, 1.3);
	isiq->set_param(Light3D::PARAM_VOLUMETRIC_FOG_ENERGY, 1.5);
	isiq->set_position(V(0, 1.0 + .10 * o, 0));
	isiq->set_shadow(tnt > 1);
	kok->add_child(isiq);
	pariltilar.push_back({ isiq, 0, .25 + .22 * W, (gece ? 9.0 : 22.0) * W });

	oyun->fx->dalga(p, W);
	const Vector3 kul = Balistika::kulek * .12;
	buludlar.push_back({ p + V(0, .24 * o, 0), kul, .10 * o, .30 * o, 1.5, 3.5 + 5.5 * W, .55 });
	if (yerde) buludlar.push_back({ p + V(0, .08 * o, 0), kul, .10 * o, .42 * o, 1.2, 2.0 + 2.0 * W, .35 });
	if (yerde && !su) his(V(p.x, yer_y + (p.y - yer_y < 1 ? p.y - yer_y : 0), p.z), 2.4 * o * .45);
	const uint64_t no = kimlik(kok);
	sonra(this, 10.0 + 8.0 * W, false, [no]() {
		if (Node *k = obyekt<Node>(no)) k->queue_free();
	});
}

double Tustu::kecirilme(const Vector3 &a, const Vector3 &b) const {
	double x = 0;
	const Vector3 d = b - a;
	const double L = d.length();
	if (L < .1) return 1;
	for (const Bulud &q : buludlar) {
		const double r = lerpf(q.r0, q.r1, std::sqrt(clampf(q.yas / q.T, 0, 1)));
		const double s = clampf((q.p - a).dot(d) / (L * L), 0, 1), h = (a + d * s).distance_to(q.p);
		if (h >= r) continue;
		const double yari = std::sqrt(r * r - h * h), m0 = (q.p - a).dot(d) / L; // kürənin içində qalan hissə
		const double uz = minf(m0 + yari, L) - maxf(m0 - yari, 0);
		x += maxf(uz, 0) * q.six * (1.0 - smoothstep(.65, 1, q.yas / q.omur));
	}
	return std::exp(-x);
}

void Tustu::hazirla() {
	his_sekli();
	std::vector<Ref<Texture2D>> &t = kes<std::vector<Ref<Texture2D>>, HazirE>();
	if (!t.empty()) return;
	for (const char *a : { "partlayis_a", "partlayis_b", "torpaq_a", "torpaq_b", "bulud_a", "bulud_b", "yanma_a", "yanma_b" }) t.push_back(yukle<Texture2D>(String(GulleSistemi::FX) + a + ".png"));
}

void Tustu::perde(Node3D *menbe) {
	const Vector3 p = menbe->get_global_position();
	// külək tüstünü aparır, ona görə pərdə küləkaltı tərəfə uzanır
	Node3D *kok = dugum_yarat<Node3D>(this);
	kok->set_global_position(p + V(0, .15, 0));
	GPUParticles3D *g = topa(kok, { .sekil = "bulud", .say = 60, .omur = 13, .olcu = 3.4, .reng = R(.80, .81, .82, .80), .v0 = .7, .v1 = 2.2, .yayilma = 84, .sonme = .35, .cazibe = -.01, .kulek = .020, .boyume0 = .30, .boyume1 = 2.5, .gedis = .9, .yumsaq = 1.0, .radius = .3, .davam = true, .itme = .55 });
	Ses::cal("fit", p, 2, 6, .5);
	const Vector3 k = Balistika::kulek * .10;
	buludlar.push_back({ p + V(0, 1.4, 0), Vector3(), .5, 4.2, 9, 46, 1.1 });
	const uint64_t gid = kimlik(g), kid = kimlik(kok);
	for (int i = 1; i <= 2; i++) sonra(this, 4.0 * i, false, [this, p, k, i]() { buludlar.push_back({ p + V(0, 1.7, 0) + k * (4.0 * i), Vector3(), .8, 4.4, 8, 42, .8 }); });
	sonra(this, 38, false, [gid]() {
		if (GPUParticles3D *x = obyekt<GPUParticles3D>(gid)) x->set_emitting(false);
	});
	sonra(this, 54, false, [kid]() {
		if (Node *x = obyekt<Node>(kid)) x->queue_free();
	});
}

void Tustu::his(const Vector3 &p, double en) {
	Decal *d;
	if (hisler.size() < 24) {
		d = memnew(Decal);
		d->set_texture(Decal::TEXTURE_ALBEDO, his_sekli());
		d->set_cull_mask(BUTUN_QATLAR & ~2u);
		d->set_enable_distance_fade(true);
		d->set_distance_fade_begin(260);
		d->set_upper_fade(.4);
		add_child(d);
		hisler.push_back(d);
	} else {
		d = hisler[hi];
		hi = (hi + 1) % hisler.size();
	}
	d->set_size(V(en, 2.5, en));
	d->set_global_position(p);
	fir_y(d, randf() * TAU);
}

void Tustu::yandir(const Vector3 &p, double o, double san) {
	Yanan y;
	y.kok = dugum_yarat<Node3D>(this);
	y.kok->set_global_position(p);
	const bool yagis = oyun->hava->hal().yagis > 0;
	y.p.push_back(topa(y.kok, { .sekil = "yanma", .say = 4, .omur = 2.6, .olcu = 5.2 * o, .reng = R(.12, .11, .10, .85), .isti = 13, .dovr = 26, .yumsaq = .5, .radius = .85 * o, .qabaq = 1.5, .dik = true, .davam = true, .itme = .7 }));
	// qara yağlı tüstü sütunu
	y.p.push_back(topa(y.kok, { .sekil = "bulud", .say = 34, .omur = 11, .olcu = 2.6 * o, .reng = R(.055, .050, .048, .72), .v0 = 1.9, .v1 = 3.0, .yayilma = 9, .cazibe = .10, .kulek = .13, .boyume0 = .45, .boyume1 = 3.4, .gedis = .9, .yumsaq = .8, .radius = .35 * o, .davam = true, .itme = .35 }));
	y.isiq = memnew(OmniLight3D);
	y.isiq->set_color(R(1, .50, .18));
	y.isiq->set_param(Light3D::PARAM_RANGE, 15 * o);
	y.isiq->set_param(Light3D::PARAM_ATTENUATION, 1.2);
	y.isiq->set_param(Light3D::PARAM_SIZE, .5);
	y.isiq->set_shadow(true);
	y.isiq->set_enable_distance_fade(true);
	y.isiq->set_distance_fade_begin(160);
	y.isiq->set_distance_fade_shadow(50);
	y.isiq->set_position(V(0, 1.5 * o, 0));
	y.kok->add_child(y.isiq);
	y.ses = memnew(AudioStreamPlayer3D);
	y.ses->set_stream(Ses::axin("fon_yanma"));
	y.ses->set_unit_size(5 * o);
	y.ses->set_volume_db(-3);
	y.ses->set_max_distance(160);
	y.kok->add_child(y.ses);
	y.ses->play();
	y.qalan = san * (yagis ? .6 : 1);
	y.guc = (oyun->hava->nov == Hava::GECE ? 3.0 : 5.5) * o;
	y.faz = randf() * 50;
	yananlar.push_back(y);
}

void Tustu::_process(double dt) {
	if (get_tree()->is_paused()) return;
	t += dt;
	for (size_t i = pariltilar.size(); i-- > 0;) {
		Parilti &f = pariltilar[i];
		f.u += dt / f.T;
		if (f.u >= 1) {
			f.isiq->queue_free();
			pariltilar.erase(pariltilar.begin() + i);
			continue;
		}
		f.isiq->set_param(Light3D::PARAM_ENERGY, f.guc * std::pow(1.0 - f.u, 2.2));
		f.isiq->set_color(R(1, lerpf(.78, .38, f.u), lerpf(.50, .10, f.u)));
	}
	for (size_t i = buludlar.size(); i-- > 0;) {
		Bulud &b = buludlar[i];
		b.yas += dt;
		b.p += b.v * dt;
		if (b.yas > b.omur) buludlar.erase(buludlar.begin() + i);
	}
	for (size_t i = yananlar.size(); i-- > 0;) {
		Yanan &y = yananlar[i];
		y.qalan -= dt;
		const double k = clampf(y.qalan / 6.0, 0, 1), s = t + y.faz;
		y.isiq->set_param(Light3D::PARAM_ENERGY, y.guc * k * (.75 + .16 * std::sin(s * 11.3) + .12 * std::sin(s * 17.9 + 1) + .08 * std::sin(s * 31.0)));
		if (y.qalan < 4 && y.p[0]->is_emitting()) y.p[0]->set_emitting(false);
		if (y.qalan < 0 && y.p[1]->is_emitting()) {
			y.p[1]->set_emitting(false);
			y.ses->stop();
			y.isiq->set_visible(false);
		}
		if (y.qalan < -12) {
			y.kok->queue_free();
			yananlar.erase(yananlar.begin() + i);
		}
	}
}
