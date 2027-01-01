#include "xerite.h"

#include "reb.h"

#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/concave_polygon_shape3d.hpp>
#include <godot_cpp/classes/convex_polygon_shape3d.hpp>
#include <godot_cpp/classes/cylinder_shape3d.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/panorama_sky_material.hpp>
#include <godot_cpp/classes/physics_server3d.hpp>
#include <godot_cpp/classes/plane_mesh.hpp>
#include <godot_cpp/classes/rigid_body3d.hpp>
#include <godot_cpp/classes/sky.hpp>
#include <godot_cpp/classes/sphere_shape3d.hpp>
#include <godot_cpp/classes/sub_viewport.hpp>
#include <godot_cpp/classes/viewport_texture.hpp>
#include <godot_cpp/classes/world_environment.hpp>

#include <algorithm>

namespace {
/// Başlanğıc nöqtələri (Esas::GIRIS): ətrafında ağac olmur
const Vector2 GIRIS_P[] = { Vector2(30, 292), Vector2(-262, -205), Vector2(285, -75), Vector2(20, -335) };
double kv(double x, double z) { return V2(x, z).length_squared(); }
/// Kvadratların ucbucaq indeksləri
void kvadrat(PackedInt32Array &ix, int k, int n) {
	for (int i : { k, k + 1, k + n, k + 1, k + n + 1, k + n }) ix.push_back(i);
}
} // namespace

void Xerite::qur() {
	rng.instantiate();
	rng->set_seed(20261231);
	kuy.instantiate();
	kuy->set_seed(77);
	kuy->set_frequency(.006);
	kuy->set_fractal_octaves(4);
	mese_k.instantiate();
	mese_k->set_seed(5);
	mese_k->set_frequency(.012);
	muhit = dugum_yarat<Muhit>(this);
	kuy_t = kuy_sekli();
	materiallari_qur();
	yer();
	ufuq();
	su();
	isiq();
	astar.instantiate();
	astar->set_region(Rect2i(0, 0, SEN, SUZ));
	astar->set_cell_size(V2(XANA, XANA));
	astar->set_diagonal_mode(AStarGrid2D::DIAGONAL_MODE_ONLY_IF_NO_OBSTACLES);
	astar->update();
	doluluq.assign(size_t(SEN) * SUZ, 0);
	baza();
	agaclari_ek();
	muhit->ot_qur(xer_t, kuy_t);
}

// ---------- yer ----------
double Xerite::hund_hesabla(double x, double z) const {
	double y = 14.0 + kuy->get_noise_2d(x, z) * 20.0 + kuy->get_noise_2d(x * 5.0 + 900, z * 5.0) * 2.2;
	y += 44.0 * std::exp(-kv(x + 285, z + 215) / 20000.0);
	y += 30.0 * std::exp(-kv(x - 320, z + 110) / 16000.0);
	y += 34.0 * std::exp(-kv(x - 40, z + 440) / 26000.0);
	y = maxf(y, 3.0);
	y = lerpf(BAZA_Y, y, smoothstep(76.0, 150.0, V2(x, z).distance_to(BAZA)));
	return lerpf(y, -7.0, smoothstep(215.0, 400.0, z + kuy->get_noise_2d(x * 1.5, 40) * 40.0));
}

double Xerite::y(double x, double z) const {
	const double fx = clampf((x + YARIM) / ADD, 0, SAY - 1.001), fz = clampf((z + YARIM) / ADD, 0, SAY - 1.001);
	const int i = int(fx), j = int(fz);
	const double u = fx - i, w = fz - j;
	const double a = h[j * SAY + i], b = h[j * SAY + i + 1], c = h[(j + 1) * SAY + i], d = h[(j + 1) * SAY + i + 1];
	if (u + w <= 1.0) return a + (b - a) * u + (c - a) * w;
	return d + (c - d) * (1.0 - u) + (b - d) * (1.0 - w);
}

void Xerite::yer() {
	h.resize(size_t(SAY) * SAY);
	Ref<Image> im = Image::create(SAY, SAY, false, Image::FORMAT_RGF);
	for (int j = 0; j < SAY; j++)
		for (int i = 0; i < SAY; i++) {
			double x = i * ADD - YARIM, z = j * ADD - YARIM;
			h[j * SAY + i] = float(hund_hesabla(x, z));
			im->set_pixel(i, j, R(h[j * SAY + i], mese_k->get_noise_2d(x, z), 0));
		}
	xer_t = ImageTexture::create_from_image(im);
	MeshQur q;
	for (int j = 0; j < SAY; j++)
		for (int i = 0; i < SAY; i++) {
			const int k = j * SAY + i;
			q.v.push_back(V(i * ADD - YARIM, h[k], j * ADD - YARIM));
			double l = h[j * SAY + maxi(i - 1, 0)], r = h[j * SAY + mini(i + 1, SAY - 1)], u = h[maxi(j - 1, 0) * SAY + i], d = h[mini(j + 1, SAY - 1) * SAY + i];
			q.n.push_back(V(l - r, 2.0 * ADD, u - d).normalized());
			if (i < SAY - 1 && j < SAY - 1) kvadrat(q.ix, k, SAY);
		}
	Ref<ArrayMesh> m = q.mesh();
	StaticBody3D *sb = memnew(StaticBody3D);
	Maneler::mat_qoy(sb, Mat::TORPAQ);
	sb->set_collision_layer(1);
	sb->set_collision_mask(0);
	forma_qoy(sb, m->create_trimesh_shape());
	gorunen_cisim(sb, m, yer_materiali());
	add_child(sb);
}

/// Şeyderlərin dərhal işlədə bildiyi küy (NoiseTexture2D ayrıca axında hazırlanır, burada gözləmək lazımdır)
Ref<ImageTexture> Xerite::kuy_sekli() const {
	Ref<FastNoiseLite> f = yeni<FastNoiseLite>();
	f->set_frequency(.012);
	f->set_fractal_octaves(5);
	f->set_seed(3);
	Ref<Image> im = f->get_seamless_image(512, 512);
	im->generate_mipmaps();
	return ImageTexture::create_from_image(im);
}

Ref<NoiseTexture2D> Xerite::kuy_teksturu(double tezlik, bool normal, double gucu) const {
	Ref<NoiseTexture2D> t = yeni<NoiseTexture2D>();
	t->set_width(512);
	t->set_height(512);
	t->set_seamless(true);
	t->set_generate_mipmaps(true);
	Ref<FastNoiseLite> f = yeni<FastNoiseLite>();
	f->set_frequency(tezlik);
	f->set_fractal_octaves(5);
	t->set_noise(f);
	t->set_as_normal_map(normal);
	t->set_bump_strength(gucu);
	return t;
}

Ref<ShaderMaterial> Xerite::yer_materiali(bool uzaq) const {
	Ref<ShaderMaterial> m = Muhit::seyder("yer", { { "xer", xer_t }, { "kuy", kuy_t }, { "uzaq", uzaq } });
	const char *Q[][2] = { { "ot", "grass_path_2" }, { "me", "forrest_ground_01" }, { "to", "dirt_floor" }, { "qu", "coast_sand_01" }, { "qa", "cliff_side" }, { "yo", "gravel_road" } };
	for (const auto &q : Q) {
		m->set_shader_parameter(String(q[0]) + "_d", Muhit::sek(String(q[1]) + "_diff.jpg"));
		m->set_shader_parameter(String(q[0]) + "_n", Muhit::sek(String(q[1]) + "_nor.jpg"));
	}
	return m;
}

void Xerite::su() {
	Ref<PlaneMesh> p = yeni<PlaneMesh>();
	p->set_size(V2(9000, 4600));
	gorunen_cisim(this, p, Muhit::seyder("su", { { "nm", kuy_teksturu(.02, true, 12) }, { "kuy", kuy_t } }), V(0, 0, 2500));
}

/// Uzaq üfüq: xəritədən kənarda 3.5 km-ə qədər dağlar (yalnız görünüş)
void Xerite::ufuq() {
	const int N = 121;
	const double A = 60.0;
	std::vector<float> y0(size_t(N) * N);
	for (int j = 0; j < N; j++)
		for (int i = 0; i < N; i++) {
			double x = (i - 60) * A, z = (j - 60) * A, r = maxf(absf(x), absf(z)), yy = z < 460 ? hund_hesabla(x, z) : -9.0;
			yy += smoothstep(560.0, 2600.0, r) * (1.0 - smoothstep(-100.0, 260.0, z)) * (70.0 + 210.0 * maxf(0, kuy->get_noise_2d(x * .28 + 400, z * .28) + .25));
			y0[j * N + i] = float(yy - (r < 560 ? 2.5 : 0.0));
		}
	MeshQur q;
	for (int j = 0; j < N; j++)
		for (int i = 0; i < N; i++) {
			q.v.push_back(V((i - 60) * A, y0[j * N + i], (j - 60) * A));
			q.n.push_back(V(y0[j * N + maxi(i - 1, 0)] - y0[j * N + mini(i + 1, N - 1)], 2 * A, y0[maxi(j - 1, 0) * N + i] - y0[mini(j + 1, N - 1) * N + i]).normalized());
			if (i < N - 1 && j < N - 1 && !(absf((i - 59.5) * A) < 480 && absf((j - 59.5) * A) < 480)) kvadrat(q.ix, j * N + i, N);
		}
	kolgesiz(gorunen_cisim(this, q.mesh(), yer_materiali(true)));
}

void Xerite::isiq() {
	DirectionalLight3D *g = memnew(DirectionalLight3D);
	gunes = g;
	g->set_basis(Basis::looking_at(-GUNES.normalized()));
	g->set_color(R(1.0, .94, .85));
	g->set_param(Light3D::PARAM_ENERGY, 2.7);
	g->set_shadow(true);
	g->set_param(Light3D::PARAM_SIZE, .5);
	g->set_param(Light3D::PARAM_SHADOW_MAX_DISTANCE, 230);
	g->set_param(Light3D::PARAM_SHADOW_SPLIT_1_OFFSET, .06);
	g->set_param(Light3D::PARAM_SHADOW_SPLIT_2_OFFSET, .18);
	g->set_param(Light3D::PARAM_SHADOW_SPLIT_3_OFFSET, .45);
	g->set_blend_splits(true);
	g->set_param(Light3D::PARAM_SHADOW_BIAS, .03);
	g->set_param(Light3D::PARAM_SHADOW_NORMAL_BIAS, 1.2);
	g->set_cull_mask(BUTUN_QATLAR & ~2u); // 2-ci qat (birinci şəxsin silahı) öz işığını alır: Oyuncu
	add_child(g);

	Ref<PanoramaSkyMaterial> sm = yeni<PanoramaSkyMaterial>();
	sm->set_panorama(yukle<Texture2D>("res://model/sema.exr"));
	sm->set_energy_multiplier(1.0);
	Ref<Sky> sky = yeni<Sky>();
	sky->set_material(sm);
	sky->set_radiance_size(Sky::RADIANCE_SIZE_256);
	Ref<Environment> e = yeni<Environment>();
	e->set_background(Environment::BG_SKY);
	e->set_sky(sky);
	e->set_ambient_source(Environment::AMBIENT_SOURCE_SKY);
	e->set_ambient_light_energy(1.0);
	e->set_reflection_source(Environment::REFLECTION_SOURCE_SKY);
	e->set_tonemapper(Environment::TONE_MAPPER_AGX);
	e->set_tonemap_exposure(1.0);
	e->set_tonemap_agx_contrast(1.35);
	e->set_ssao_enabled(true);
	e->set_ssao_radius(1.6);
	e->set_ssao_intensity(2.6);
	e->set_ssao_direct_light_affect(.12);
	e->set_ssil_enabled(true);
	e->set_ssil_radius(4.0);
	e->set_ssil_intensity(.8);
	e->set_glow_enabled(true);
	e->set_glow_intensity(.30);
	e->set_glow_bloom(.02);
	e->set_glow_hdr_bleed_threshold(1.3);
	e->set_fog_enabled(true);
	e->set_fog_light_color(R(.50, .58, .70));
	e->set_fog_light_energy(1.0);
	e->set_fog_density(.00055);
	e->set_fog_aerial_perspective(.55);
	e->set_fog_sky_affect(0.0);
	e->set_fog_sun_scatter(.12);
	e->set_adjustment_enabled(true);
	e->set_adjustment_contrast(1.04);
	e->set_adjustment_saturation(1.06);
	WorldEnvironment *we = memnew(WorldEnvironment);
	we->set_environment(e);
	add_child(we);
	mhit = we;
	duman_muhit = e;
}

void Xerite::islat(double yas) {
	if (yas <= 0) return;
	for (const char *a : { "beton", "beton2", "beton3", "kerpic", "agac", "polad", "anbar", "konteyner", "polad2", "qum", "dam", "boya", "brezent", "cerceve", "govde" }) {
		const Ref<StandardMaterial3D> &m = materiallar[a];
		const bool met = m->get_metallic() > .2;
		const Color c = m->get_albedo();
		const double k = lerpf(1.0, met ? .88 : .62, yas);
		m->set_albedo(R(c.r * k, c.g * k, c.b * k, c.a));
		m->set_roughness(m->get_roughness() * lerpf(1.0, met ? .45 : .50, yas));
	}
}

// ---------- tikinti ----------
void Xerite::materiallari_qur() {
	using BM = BaseMaterial3D;
	auto &M = materiallar;
	Ref<StandardMaterial3D> y = yeni<StandardMaterial3D>(); // yanmış maşın: oyun gedəndə hesablansa, 80 ms ilişmə verir
	y->set_albedo(R(.045, .038, .034));
	y->set_roughness(.95);
	y->set_texture(BM::TEXTURE_ALBEDO, kuy_teksturu(.04));
	M["yanmis"] = y;
	M["beton"] = Muhit::pbr("concrete_wall_004", 3.0, R(.92, .92, .90));
	M["beton2"] = Muhit::pbr("concrete_wall_006", 3.0, R(.80, .80, .78));
	M["beton3"] = Muhit::pbr("concrete_floor_02", 2.0, R(.78, .78, .76));
	M["kerpic"] = Muhit::pbr("brick_wall_006", 2.4);
	M["agac"] = Muhit::pbr("old_planks_02", 2.2, R(.95, .90, .84));
	M["polad"] = Muhit::pbr("green_metal_rust", 2.0, R(.80, .86, .78), .6);
	M["anbar"] = Muhit::pbr("corrugated_iron_02", 2.4, R(.86, .88, .86), .7);
	M["konteyner"] = Muhit::pbr("container_side", 2.6, R(.55, .62, .52), .3);
	M["polad2"] = Muhit::pbr("container_side", 2.6, R(.72, .30, .22), .3);
	M["qum"] = Muhit::pbr("hessian_230", .55, R(.98, .90, .74), 0, 1.4);
	M["dam"] = Muhit::pbr("worn_corrugated_iron", 2.6, R(.80, .80, .78), .6);
	M["doseme"] = Muhit::pbr("concrete_floor_02", 2.6);
	M["boya"] = Muhit::pbr("green_metal_rust", 2.6, R(.50, .56, .40), .15);
	M["boya"]->set_flag(BM::FLAG_UV1_USE_WORLD_TRIPLANAR, false);
	M["brezent"] = Muhit::pbr("hessian_230", 1.1, R(.40, .42, .28), 0, .9);
	M["brezent"]->set_flag(BM::FLAG_UV1_USE_WORLD_TRIPLANAR, false);
	auto sade = [&](const char *ad, const Color &c, double kobud, double met = 0) {
		Ref<StandardMaterial3D> m = yeni<StandardMaterial3D>();
		m->set_albedo(c);
		m->set_roughness(kobud);
		m->set_metallic(met);
		M[ad] = m;
		return m;
	};
	sade("suse_t", R(.03, .04, .045), .06, .5);
	sade("qara", R(.035, .036, .038), .72);
	sade("cerceve", R(.11, .105, .085), .6, .2);
	sade("suse", R(.50, .62, .62, .22), .04, .4)->set_transparency(BM::TRANSPARENCY_ALPHA);
	Ref<StandardMaterial3D> gm = sade("govde", R(.21, .165, .125), .95);
	gm->set_texture(BM::TEXTURE_ALBEDO, kuy_teksturu(.03));
	gm->set_feature(BM::FEATURE_NORMAL_MAPPING, true);
	gm->set_texture(BM::TEXTURE_NORMAL, kuy_teksturu(.05, true, 14));
	gm->set_uv1_scale(V(3, 8, 1));
}

StaticBody3D *Xerite::qutu(const Vector3 &c, const Vector3 &s, Mat mat, const String &gor, double hedd, const String &qrup, bool mane) {
	StaticBody3D *b = memnew(StaticBody3D);
	b->set_collision_layer(1);
	b->set_collision_mask(0);
	Maneler::mat_qoy(b, mat);
	b->set_position(c);
	forma_qoy(b, qutu_forma(s));
	gorunen_cisim(b, qutu_mesh(s), materiallar[gor.is_empty() ? String(Maneler::M(mat).kod) : gor]);
	add_child(b);
	son_parca = b;
	if (hedd > 0) {
		parcalar.push_back({ b, hedd, qrup, s, mat });
		if (!qrup.is_empty()) binalar[qrup].say++;
	}
	const double alt = c.y - s.y * .5 - BAZA_Y;
	if (mane && alt < 1.5 && alt + s.y > .45) xana(c, s, true);
	return b;
}

void Xerite::xana(const Vector3 &c, const Vector3 &s, bool dolu_) {
	const double r = .28;
	const int i0 = int(std::ceil((c.x - s.x * .5 - r - SX) / XANA - .5)), i1 = int(std::floor((c.x + s.x * .5 + r - SX) / XANA - .5));
	const int j0 = int(std::ceil((c.z - s.z * .5 - r - SZ) / XANA - .5)), j1 = int(std::floor((c.z + s.z * .5 + r - SZ) / XANA - .5));
	for (int i = std::max(i0, 0); i <= std::min(i1, SEN - 1); i++)
		for (int j = std::max(j0, 0); j <= std::min(j1, SUZ - 1); j++) {
			doluluq[size_t(j) * SEN + i] = dolu_;
			astar->set_point_solid(Vector2i(i, j), dolu_);
		}
}

/// Oxa paralel divar, boşluqlarla (qapı, pəncərə)
void Xerite::divar(const Vector3 &p, double uz, double hun, double qal, Ox ox, Mat mat, const std::vector<Bosluq> &bosluq, double hedd, const String &qrup, const String &gor) {
	const bool X = ox == OX_X;
	auto hisse_qoy = [&](double a, double b, double alt, double ust) {
		if (b - a < .02 || ust - alt < .02) return;
		const int n = int(maxi(1, roundi((b - a) / 3.5)));
		for (int i = 0; i < n; i++) {
			const double x0 = a + (b - a) * i / n, x1 = a + (b - a) * (i + 1) / n;
			const Vector3 c = p + (X ? V((x0 + x1) * .5, 0, 0) : V(0, 0, (x0 + x1) * .5)) + V(0, (alt + ust) * .5, 0);
			qutu(c, X ? V(x1 - x0, ust - alt, qal) : V(qal, ust - alt, x1 - x0), mat, gor, hedd, qrup);
		}
	};
	double x = 0;
	for (const Bosluq &o : bosluq) {
		hisse_qoy(x, o.bas, 0.0, hun);
		hisse_qoy(o.bas, o.bas + o.en, 0.0, o.alt);
		if (o.alt > 0 && son_parca && mat != Mat::POLAD) cerceve(son_parca, o.en, o.alt, o.ust, qal, ox, mat);
		hisse_qoy(o.bas, o.bas + o.en, o.ust, hun);
		if (o.suse) {
			const double m = o.bas + o.en * .5;
			const Vector3 c = p + (X ? V(m, 0, 0) : V(0, 0, m)) + V(0, (o.alt + o.ust) * .5, 0);
			qutu(c, X ? V(o.en, o.ust - o.alt, .005) : V(.005, o.ust - o.alt, o.en), Mat::SUSE, "suse", 4.0);
		}
		x = o.bas + o.en;
	}
	hisse_qoy(x, uz, 0.0, hun);
}

MeshInstance3D *Xerite::gor(Node3D *v, const Vector3 &c, const Vector3 &s, const char *mat) { return gorunen_cisim(v, qutu_mesh(s), materiallar[mat], c); }

/// Pəncərə çərçivəsi və altlığı, divar parçasına bağlıdır (onunla birlikdə dağılır)
void Xerite::cerceve(StaticBody3D *p, double en, double alt, double ust, double qal, Ox ox, Mat mat) {
	const double y0 = alt - alt * .5, hh = ust - alt, dr = minf(qal + .02, .09);
	auto X = [&](double a, double y_, double b) { return ox == OX_X ? V(a, y_, b) : V(b, y_, a); };
	const bool taxta = mat == Mat::AGAC;
	const char *m = taxta ? "agac" : "cerceve";
	for (int k : { -1, 1 }) gor(p, X(k * (en * .5 - .025), y0 + hh * .5, 0), X(.05, hh, dr), m);
	for (double k : { .025, hh - .025 }) gor(p, X(0, y0 + k, 0), X(en, .05, dr), m);
	gor(p, X(0, y0 + hh * .5, 0), X(.035, hh, .05), m);
	gor(p, X(0, y0 - .02, 0), X(en + .14, .05, qal + .12), taxta ? "agac" : "beton3");
}

void Xerite::bina(const String &ad, double x, double z, double en, double der, double hun, double qal, Mat mat, double hedd, const Bosluqlar &b, Mat dam_mat, double dam_qal, const String &gor_) {
	const Vector3 p = V(x, BAZA_Y, z);
	const bool taxta = mat == Mat::AGAC;
	divar(p, en, hun, qal, OX_X, mat, b.n, hedd, ad, gor_);
	divar(p + V(0, 0, der), en, hun, qal, OX_X, mat, b.s, hedd, ad, gor_);
	divar(p, der, hun, qal, OX_Z, mat, b.w, hedd, ad, gor_);
	divar(p + V(en, 0, 0), der, hun, qal, OX_Z, mat, b.e, hedd, ad, gor_);
	gor(this, p + V(en * .5, .012, der * .5), V(en, .03, der), taxta ? "agac" : "doseme");
	if (taxta) // taxta kazarma: künc dirəkləri
		for (int i : { 0, 1 })
			for (int j : { 0, 1 }) gor(this, p + V(en * i, hun * .5, der * j), V(.14, hun, .14), "agac");
	StaticBody3D *d = qutu(p + V(en * .5, hun + dam_qal * .5, der * .5), V(en + .6, dam_qal, der + .6), dam_mat, "dam", 0, String(), false);
	binalar[ad].dam.push_back(d);
}

void Xerite::konteyner(double x, double z, Ox ox, const char *gr) {
	const double L = 6.06, W = 2.44, H = 2.59, t = .002;
	const Vector3 p = V(x, BAZA_Y, z);
	auto s = [&](double a, double b) { return ox == OX_X ? V(a, 0, b) : V(b, 0, a); };
	for (int k : { -1, 1 }) {
		qutu(p + s(0, k * W * .5) + V(0, H * .5, 0), s(L, t) + V(0, H, 0), Mat::POLAD, gr);
		qutu(p + s(k * L * .5, 0) + V(0, H * .5, 0), s(t, W) + V(0, H, 0), Mat::POLAD, gr);
	}
	qutu(p + V(0, H, 0), s(L, W) + V(0, t, 0), Mat::POLAD, gr, 0, String(), false);
	xana(p + V(0, 1, 0), s(L, W) + V(0, 2, 0), true);
	const int n = 22;
	for (int i = 0; i < n; i++)
		for (int k : { -1, 1 }) gor(this, p + s(-L * .5 + L * (i + .5) / n, k * (W * .5 + .012)) + V(0, H * .5, 0), s(.10, .03) + V(0, H - .2, 0), gr);
}

void Xerite::qum_kisesi(double x, double z, double uz, Ox ox, int sira) {
	const bool X = ox == OX_X;
	for (int j = 0; j < sira; j++) {
		const double y0 = BAZA_Y + .10 + j * .19, e = uz - (j % 2) * .12;
		StaticBody3D *b = qutu(V(x, y0, z), X ? V(e, .19, .42) : V(.42, .19, e), Mat::QUM, "qum");
		Object::cast_to<Node3D>(b->get_child(1))->set_visible(false);
		const int nk = int(roundi(uz / .60));
		for (int i = 0; i < nk + 1 - j % 2; i++) {
			const double a = (i - nk * .5 + (j % 2) * .5) * uz / (nk + .3);
			for (int k : { -1, 1 }) {
				const double don = rng->randf_range(-.07, .07), hund = rng->randf_range(.95, 1.1);
				kiseler.push_back(Transform3D(Basis(V_UST, (X ? 0.0 : PI * .5) + don) * Basis::from_scale(V(1, hund, 1)), V(x, y0 + .005, z) + (X ? V(a, 0, k * .11) : V(k * .11, 0, a))));
			}
		}
	}
}

MeshInstance3D *Xerite::model(const String &ad, const Vector3 &p, double yaw, double b) {
	MeshInstance3D *mi = gorunen_cisim(this, Muhit::modelden(ad), Ref<Material>());
	mi->set_transform(Transform3D(Basis(V_UST, yaw).scaled(V(b, b, b)), p));
	return mi;
}

/// Əşya: real model + ölçüsünə uyğun fiziki qutu
void Xerite::esya(const String &ad, double x, double z, double yaw, Mat mat, double ust, double b) {
	MeshInstance3D *mi = model(ad, V(x, BAZA_Y + ust, z), yaw, b);
	const AABB ab = mi->get_mesh()->get_aabb();
	StaticBody3D *sb = memnew(StaticBody3D);
	sb->set_collision_layer(1);
	sb->set_collision_mask(0);
	Maneler::mat_qoy(sb, mat);
	forma_qoy(sb, qutu_forma(ab.size * b));
	add_child(sb);
	sb->set_transform(Transform3D(Basis(V_UST, yaw), mi->get_transform() * ab.get_center()));
	if (ust == 0 && ab.size.y * b > .4) {
		Vector3 s = (Basis(V_UST, yaw) * (ab.size * b)).abs();
		xana(V(x, 0, z), V(maxf(s.x, .5), 1, maxf(s.z, .5)), true);
	}
}

/// 6x6 yük maşını: kabina və bort nazik polad, mühərrik və şassi qalındır (arxasında gizlənmək olar), brezent yalnız görüşü bağlayır
void Xerite::masin(double x, double z, bool bx) {
	const Vector3 p = V(x, BAZA_Y, z);
	const double t = .0012;
	auto s = [&](double a, double y0, double b) { return bx ? V(a, y0, b) : V(b, y0, a); };
	Node3D *n = Object::cast_to<Node3D>(sehne_al("res://model/esya/masin.glb")->instantiate());
	add_child(n);
	n->set_position(p);
	n->set_rotation(V(0, bx ? PI * .5 : 0.0, 0));
	masinlar.push_back({ p, n });
	const char *MATLAR[][2] = { { "boya", "boya" }, { "suse", "suse_t" }, { "teker", "qara" }, { "sasi", "qara" }, { "brezent", "brezent" } };
	for (MeshInstance3D *m : altlar<MeshInstance3D>(n))
		for (int i = 0; i < m->get_mesh()->get_surface_count(); i++) {
			String a = m->get_mesh()->surface_get_material(i)->get_name().get_slice(".", 0);
			for (const auto &k : MATLAR)
				if (a == k[0]) m->set_surface_override_material(i, materiallar[k[1]]);
		}
	auto q = [&](const Vector3 &c, const Vector3 &o, Mat mat, bool mane = true) {
		StaticBody3D *b = qutu(p + c, o, mat, String(), 0, String(), mane);
		Object::cast_to<Node3D>(b->get_child(1))->set_visible(false);
	};
	const Mat POLAD = Mat::POLAD;
	q(s(-2.5, 1.0, 0), s(1.0, .60, .85), POLAD);
	q(s(.2, .83, 0), s(6.6, .20, .95), POLAD);
	for (int k : { -1, 1 }) {
		q(s(-2.25, 1.55, k * 1.2), s(2.4, 1.7, t), POLAD);
		q(s(1.45, 1.5, k * 1.21), s(4.7, .62, t), POLAD);
		for (double w : { -2.52, 1.65, 3.05 }) q(s(w, .61, k * 1.01), s(1.05, 1.1, .02), POLAD); // təkər diski
	}
	for (double w : { -3.42, -1.05 }) q(s(w, 1.5, 0), s(t, 1.6, 2.4), POLAD);
	q(s(-2.2, 2.79, 0), s(1.8, t, 2.4), POLAD, false);
	q(s(1.45, 1.18, 0), s(4.7, .05, 2.4), Mat::AGAC);
	for (double w : { -.9, 3.8 }) q(s(w, 1.5, 0), s(t, .62, 2.4), POLAD);
	govde_cisim(p + s(1.45, 2.35, 0), qutu_forma(s(4.6, 1.1, 2.3)), Mat::AGAC, 16);
}

void Xerite::yandir(Masin &k) {
	const Ref<StandardMaterial3D> &m = materiallar["yanmis"];
	for (MeshInstance3D *x : altlar<MeshInstance3D>(k.n))
		for (int i = 0; i < x->get_mesh()->get_surface_count(); i++) x->set_surface_override_material(i, m);
}

void Xerite::qulle(double x, double z) {
	const Vector3 p = V(x, BAZA_Y, z);
	const Mat AGAC = Mat::AGAC;
	const String yox;
	for (int i : { -1, 1 })
		for (int j : { -1, 1 }) qutu(p + V(i * 1.1, 2.25, j * 1.1), V(.16, 4.5, .16), AGAC);
	qutu(p + V(0, 4.5, 0), V(2.7, .08, 2.7), AGAC, yox, 0, yox, false);
	const double Q[4][3] = { { 0, -1.3, 1 }, { 0, 1.3, 1 }, { -1.3, 0, 0 }, { 1.3, 0, 0 } };
	for (const auto &q : Q) qutu(p + V(q[0], 5.05, q[1]), q[2] ? V(2.7, 1.0, .04) : V(.04, 1.0, 2.7), AGAC, yox, 0, yox, false);
	for (int i : { -1, 1 })
		for (int j : { -1, 1 }) qutu(p + V(i * 1.25, 6.0, j * 1.25), V(.08, 1.4, .08), AGAC, yox, 0, yox, false);
	qutu(p + V(0, 6.75, 0), V(3.2, .05, 3.2), Mat::POLAD, "dam", 0, yox, false);
	// çarpaz dayaqlar, döşəmə tirləri, məhəccər taxtaları və nərdivan
	std::vector<Tir> t;
	for (int k = 0; k < 4; k++) {
		const Basis a(V_UST, k * PI * .5);
		auto tir = [&](double x0, double y0, double z0, double x1, double y1, double q) { t.push_back({ a * V(x0, y0, z0), a * V(x1, y1, z0), q }); };
		for (double y0 : { .15, 2.25 })
			for (int s : { -1, 1 }) tir(-1.1 * s, y0, 1.15, 1.1 * s, y0 + 2.05, .075);
		tir(-1.2, 2.25, 1.12, 1.2, 2.25, .10);
		tir(-1.45, 4.40, 1.12, 1.45, 4.40, .13);
		tir(-1.38, 5.58, 1.32, 1.38, 5.58, .09);
		for (int i = 0; i < 9; i++) tir(-1.2 + i * .30, 4.5, 1.335, -1.2 + i * .30, 5.56, .035);
		tir(-1.6, 6.70, 1.45, 1.6, 6.70, .08);
	}
	for (double s : { -.24, .24 }) t.push_back({ V(1.95, 0, s), V(1.42, 5.5, s), .06 });
	for (int i = 0; i < 15; i++) {
		double y0 = .3 + i * .34, xx = 1.95 - .53 * y0 / 5.5;
		t.push_back({ V(xx, y0, -.24), V(xx, y0, .24), .04 });
	}
	gorunen_cisim(this, Muhit::tirler(t), materiallar["agac"], p);
	for (int i = 0; i < 14; i++) gor(this, p + V(-1.5 + i * .23, 6.79, 0), V(.10, .035, 3.2), "polad");
}

void Xerite::baza() {
	const double Y = BAZA_Y;
	const String q = "hasar";
	divar(V(-50, Y, 0), 100, 2.4, .15, OX_X, Mat::BETON, { { 46, 8, 0, 2.4 } }, 180, q);
	divar(V(-50, Y, -80), 100, 2.4, .15, OX_X, Mat::BETON, { { 14, 3, 0, 2.4 } }, 180, q);
	divar(V(-50, Y, -80), 80, 2.4, .15, OX_Z, Mat::BETON, {}, 180, q);
	divar(V(50, Y, -80), 80, 2.4, .15, OX_Z, Mat::BETON, { { 30, 6, 0, 2.4 } }, 180, q);
	for (const Parca &d : parcalar) { // hasar: dirək, üst daş və tikanlı məftil
		const bool X = d.olcu.x > d.olcu.z;
		const double L = maxf(d.olcu.x, d.olcu.z);
		auto o = [&](double a, double y_, double b) { return X ? V(a, y_, b) : V(b, y_, a); };
		gor(d.b, o(0, 1.23, 0), o(L, .08, .24), "beton3");
		gor(d.b, o(L * .5 - .10, 0, 0), o(.22, 2.42, .27), "beton3");
		gor(d.b, o(0, -1.05, 0), o(L, .32, .21), "beton3");
		for (int k = 0; k < 3; k++) gor(d.b, o(0, 1.40 + k * .13, 0), o(L, .006, .006), "qara");
		gor(d.b, o(L * .5 - .10, 1.45, 0), o(.03, .46, .03), "qara");
	}
	const String qer = "qərargah"_s;
	// Qərargah: 25 sm kərpic
	bina(qer, -34, -66, 16, 11, 3.2, .25, Mat::KERPIC, 75,
			{ .n = { { 4, 1.4, 1.0, 2.2, true }, { 11, 1.4, 1.0, 2.2, true } },
					.s = { { 2, 1.4, 1.0, 2.2, true }, { 7, 1.6, 0, 2.2 }, { 12, 1.4, 1.0, 2.2, true } },
					.w = { { 4, 1.4, 1.0, 2.2, true } },
					.e = { { 4.5, 1.5, 0, 2.2 } } });
	divar(V(-24, Y, -66), 11, 3.2, .12, OX_Z, Mat::KERPIC, { { 6, 1.5, 0, 2.2 } }, 60, qer);
	// Kazarma: 4 sm taxta
	bina("kazarma", 14, -70, 18, 8, 2.8, .04, Mat::AGAC, 25,
			{ .n = { { 3, 1.2, .9, 2.0, true }, { 9, 1.2, .9, 2.0, true } },
					.s = { { 2, 1.2, .9, 2.0, true }, { 6, 1.5, 0, 2.1 }, { 10.5, 1.2, .9, 2.0, true }, { 14.5, 1.2, .9, 2.0, true } },
					.w = { { 3, 1.5, 0, 2.1 } },
					.e = {} },
			Mat::AGAC, .05);
	// Anbar: 1.5 mm dəmir
	bina("anbar", 16, -28, 15, 12, 4.4, .0015, Mat::POLAD, 30, { .n = { { 10, 1.6, 0, 2.2 } }, .s = {}, .w = { { 4, 4, 0, 3.4 } }, .e = {} }, Mat::POLAD, .0015, "anbar");
	// Bunker: 40 sm beton (REB postu)
	bina("bunker", -38, -26, 8, 7, 2.6, .40, Mat::BETON, 600, { .n = { { 3, 1.6, 1.2, 1.55 } }, .s = { { 3, 1.6, 1.2, 1.55 } }, .w = {}, .e = { { 2.5, 1.5, 0, 2.1 } } }, Mat::BETON, .5, "beton2");
	konteyner(-6, -52, OX_X, "konteyner");
	konteyner(1, -52.0, OX_X, "polad2");
	konteyner(-14, -14, OX_Z, "polad2");
	konteyner(38, -52, OX_Z, "konteyner");
	masin(3, -20, true);
	masin(-20, -42, false);
	masin(40, -10, false);
	qum_kisesi(-7, -5, 4, OX_X);
	qum_kisesi(8, -5, 4, OX_X);
	qum_kisesi(42, -47, 4, OX_Z);
	qum_kisesi(-8, -34, 5, OX_X);
	qum_kisesi(10, -44, 4, OX_Z);
	qum_kisesi(-28, -76, 4, OX_X);
	qulle(-45, -5);
	qulle(45, -75);
	// əşyalar: çəlləklər, hərbi qutular, kanistrlər, beton maneələr
	struct Yer { double x, z, a; };
	for (const Yer &a : std::initializer_list<Yer>{ { 24, -20, .1 }, { 25.5, -20.3, .3 }, { 24.2, -21.6, 1.5 }, { 21, -24.5, .4 }, { -3, -66, .2 }, { -1.4, -66.8, 1.2 }, { 6, -36, .7 }, { -37.5, -61, .05 } }) {
		esya("qutu_taxta", a.x, a.z, a.a, Mat::AGAC);
		esya("qutu_taxta", a.x + .05, a.z + .02, a.a + .12, Mat::AGAC, .465);
	}
	for (const Yer &a : std::initializer_list<Yer>{ { 24.6, -18.8, .4 }, { 22.4, -20.5, 1.3 }, { -30.6, -57.8, .1 }, { 17, -64, .2 }, { -34.5, -24.8, 1.57 } }) {
		esya("qutu_herbi", a.x, a.z, a.a, Mat::AGAC);
		esya("patron_qutusu", a.x + .15, a.z, a.a + .5, Mat::POLAD, .30);
	}
	for (const Vector2 &a : { V2(28.6, -17.4), V2(29.25, -17.5), V2(28.9, -18.1), V2(-17.4, -36), V2(-16.8, -36.4), V2(12, -30), V2(12.6, -29.6), V2(45, -30), V2(45.6, -30.3), V2(-46, -60), V2(-45.4, -60.4) })
		esya("celek", a.x, a.y, a.x * 1.7, Mat::POLAD);
	for (const Yer &a : std::initializer_list<Yer>{ { 27.9, -17.0, .3 }, { 27.6, -17.3, 1.1 }, { -18, -35.6, .5 }, { 2, -23.2, .2 }, { 2.5, -23.3, .9 } }) esya("kanistr", a.x, a.z, a.a, Mat::POLAD);
	for (const Yer &a : std::initializer_list<Yer>{ { -9.5, 4.5, .15 }, { -7.8, 4.8, .15 }, { 6.5, 6.0, -.2 }, { 8.2, 5.7, -.15 }, { 55.5, -51, 1.5 }, { 55.8, -43, 1.6 } }) esya("beton_mane", a.x, a.z, a.a, Mat::BETON);
	esya("radio", -35.8, -20.5, 2.6, Mat::POLAD, .74);
	qutu(V(-35.8, Y + .70, -20.5), V(1.4, .05, .7), Mat::AGAC, "agac", 0, String(), false);
}

// ---------- bitki ----------
StaticBody3D *Xerite::govde_cisim(const Vector3 &p, const Ref<Shape3D> &forma, Mat mat, int qat) {
	StaticBody3D *sb = memnew(StaticBody3D);
	sb->set_collision_layer(qat);
	sb->set_collision_mask(0);
	Maneler::mat_qoy(sb, mat);
	sb->set_position(p);
	forma_qoy(sb, forma);
	add_child(sb);
	return sb;
}

/// Minlərlə ağac üçün: 32 m-lik kvadratda bir cisim, içində çoxlu forma (düyün sayı az qalır)
void Xerite::sekil(bool yarpaq_, const Vector3 &p, int forma, double b) {
	if (hf[0].is_null()) {
		Ref<CylinderShape3D> a = yeni<CylinderShape3D>(), c = yeni<CylinderShape3D>();
		a->set_radius(.16);
		a->set_height(7);
		c->set_radius(1.45);
		c->set_height(6);
		Ref<SphereShape3D> d = yeni<SphereShape3D>();
		d->set_radius(.55);
		hf[0] = a;
		hf[1] = c;
		hf[2] = d;
	}
	const Vector3i k(floori(p.x / 32), yarpaq_, floori(p.z / 32));
	if (!hc.has(k)) {
		StaticBody3D *sb = memnew(StaticBody3D);
		sb->set_collision_layer(yarpaq_ ? 16 : 1);
		sb->set_collision_mask(0);
		Maneler::mat_qoy(sb, Mat::AGAC);
		add_child(sb);
		hc[k] = sb;
	}
	PhysicsServer3D::get_singleton()->body_add_shape(hc[k]->get_rid(), hf[forma]->get_rid(), Transform3D(Basis::from_scale(V(b, forma ? b : 1.0, b)), p));
}

// Təsadüfi ədədlərin sırası xəritəni müəyyən edir (toxum sabitdir): hər ədəd ayrıca götürülür.
void Xerite::agaclari_ek() {
	std::vector<Transform3D> trs[3], kol[3], qiji[2];
	int cehd = 0, say = 0;
	auto rr = [&](double a, double b) { return rng->randf_range(a, b); };
	auto yaxin = [](double x, double z) { return V2(x, z).distance_to(BAZA); };
	auto giris = [](double x, double z) { return std::any_of(std::begin(GIRIS_P), std::end(GIRIS_P), [&](const Vector2 &q) { return q.distance_to(V2(x, z)) < 18; }); };
	while (say < 4200 && cehd < 60000) {
		cehd++;
		const double x = rr(-505, 505), z = rr(-505, 260), yy = y(x, z);
		if (yy < 4.5 || yaxin(x, z) < 98 || mese_k->get_noise_2d(x, z) < rr(.0, .30) || (absf(x) < 7 && z > 0) || giris(x, z)) continue;
		const double b = rr(.75, 1.5);
		say++;
		const double don = rng->randf() * TAU, hund = rr(.92, 1.2);
		trs[say % 3].push_back(Transform3D(Basis(V_UST, don).scaled(V(b, b * hund, b)), V(x, yy - .12, z)));
		agaclar.push_back(V2(x, z));
		sekil(false, V(x, yy + 3, z), 0, b);
		sekil(true, V(x, yy + 4.5 * b, z), 1, b); // yarpaq örtüyü (qat 16) görüşü bağlayır, gülləni yox
		if (rng->randf() < .55) {
			const double a = rng->randf() * TAU, m = rr(1.2, 4.0);
			const Vector2 q = V2(x + std::cos(a) * m, z + std::sin(a) * m);
			const int nov = int(rng->randi() % 2);
			const double bq = rr(1.0, 1.9);
			qiji[nov].push_back(Transform3D(Basis(V_UST, a).scaled(V(bq, bq, bq)), yerde(q.x, q.y, -.02)));
		}
	}
	for (int i = 0; i < 1500; i++) {
		const double x = rr(-505, 505), z = rr(-505, 250), yy = y(x, z), mm = mese_k->get_noise_2d(x, z);
		if (yy < 4.8 || yaxin(x, z) < 84 || mm < rr(-.45, .25) || (absf(x) < 8 && z > 0)) continue;
		const double b = rr(.7, 1.35), don = rng->randf() * TAU;
		kol[i % 3].push_back(Transform3D(Basis(V_UST, don).scaled(V(b, b, b)), V(x, yy - .05, z)));
		sekil(true, V(x, yy + .75 * b, z), 2, b);
	}
	if (OS::get_singleton()->get_cmdline_user_args().size()) UtilityFunctions::print("ağac: "_s, say);

	const Ref<Material> yox;
	struct Kuknar { int toxum; double hund, en; };
	const Kuknar OL[3] = { { 1, 9.2, 2.35 }, { 2, 7.6, 2.0 }, { 3, 10.6, 2.5 } };
	for (int i = 0; i < 3; i++) {
		Muhit::sep(muhit, Muhit::kuknar(OL[i].toxum, OL[i].hund, OL[i].en), yox, trs[i], 64, 110);
		Muhit::sep(muhit, Muhit::kuknar(OL[i].toxum, OL[i].hund, OL[i].en, true), yox, trs[i], 64, 0.0, true, 110);
	}
	TypedArray<Node> alt = muhit->get_children();
	for (int i = 0; i < alt.size(); i++) {
		MultiMeshInstance3D *n = Object::cast_to<MultiMeshInstance3D>(alt[i]);
		if (!n || n->get_material_override().is_valid()) continue;
		Ref<Mesh> m = n->get_multimesh()->get_mesh();
		m->surface_set_material(0, materiallar["govde"]);
		m->surface_set_material(1, yarpaq());
	}
	Ref<Material> km = Muhit::seyder("yarpaq", { { "sek", Muhit::sek("kol_d.png") }, { "kes", .4 }, { "reng", V(.85, 1.02, .62) } });
	Ref<Material> qm = Muhit::seyder("yarpaq", { { "sek", Muhit::sek("qiji_d.png") }, { "kes", .4 }, { "reng", V(.95, 1.0, .8) } });
	for (int i = 0; i < 3; i++) Muhit::sep(muhit, agrengli(Muhit::modelden(String("kol") + itos(i))), km, kol[i], 64, 130);
	for (int i = 0; i < 2; i++) Muhit::sep(muhit, agrengli(Muhit::modelden(String("qiji") + itos(i))), qm, qiji[i], 64, 70, false);

	// qayalar: təbii örtük
	Ref<Mesh> das[3] = { Muhit::modelden("das1"), Muhit::modelden("das3"), Muhit::modelden("das4") };
	int qoyulan = 0;
	cehd = 0;
	while (qoyulan < 85 && cehd < 3000) {
		cehd++;
		const double x = rr(-440, 440), z = rr(-460, 290), yy = y(x, z);
		if (yy < .5 || yaxin(x, z) < 88 || (absf(x) < 8 && z > 0) || rng->randf() > .35 + mese_k->get_noise_2d(x + 300, z)) continue;
		qoyulan++;
		const Ref<Mesh> &d = das[qoyulan % 3];
		const double b = rr(.6, 1.9);
		if (b > .9) qayalar.push_back(V(x, z, .75 * b));
		const double e1 = rr(-.2, .2), e2 = rng->randf() * TAU, e3 = rr(-.2, .2);
		const Basis t = Basis::from_euler(V(e1, e2, e3)).scaled(V(b, b, b));
		PackedVector3Array vv = d->surface_get_arrays(0)[Mesh::ARRAY_VERTEX], pts;
		for (int64_t i = 0; i < vv.size(); i += maxi(vv.size() / 90, 1)) pts.push_back(t * vv[i]);
		Ref<ConvexPolygonShape3D> f = yeni<ConvexPolygonShape3D>();
		f->set_points(pts);
		StaticBody3D *sb = govde_cisim(V(x, yy - .22 * b, z), f, Mat::BETON);
		sb->set_meta(SN("yekpare"), true);
		gorunen_cisim(sb, d, yox)->set_basis(t);
	}
	if (!kiseler.empty()) Muhit::sep(muhit, Muhit::kise(V(.62, .205, .30)), materiallar["qum"], kiseler, 200);
}

Ref<ShaderMaterial> Xerite::yarpaq() {
	if (ym.size() < 3) ym.push_back(Muhit::seyder("yarpaq", { { "sek", Muhit::sek(String("budaq") + itos(int64_t(ym.size()) % 2) + ".png") }, { "reng", V(.80, .95, .72) }, { "kes", .38 } }));
	return ym.back();
}

/// Model mesh-inə vertex rəngi (şeyder COLOR.r-i kölgə, UV2-ni yelləncək kimi oxuyur)
Ref<ArrayMesh> Xerite::agrengli(const Ref<Mesh> &m) const {
	Array a = m->surface_get_arrays(0);
	PackedVector3Array v = a[Mesh::ARRAY_VERTEX];
	const AABB ab = m->get_aabb();
	PackedColorArray c;
	PackedVector2Array u;
	for (int64_t i = 0; i < v.size(); i++) {
		double h_ = (v[i].y - ab.position.y) / ab.size.y;
		c.push_back(R(lerpf(.45, 1, h_), 0, 0));
		u.push_back(V2(h_ * .6, 0));
	}
	a[Mesh::ARRAY_COLOR] = c;
	a[Mesh::ARRAY_TEX_UV2] = u;
	Ref<ArrayMesh> o = yeni<ArrayMesh>();
	o->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, a);
	return o;
}

// ---------- yol ----------
Vector2i Xerite::bos_xana(const Vector3 &p) const {
	const Vector2i c(clampi(int((p.x - SX) / XANA), 0, SEN - 1), clampi(int((p.z - SZ) / XANA), 0, SUZ - 1));
	auto bosdur = [&](const Vector2i &d) { return d.x >= 0 && d.y >= 0 && d.x < SEN && d.y < SUZ && !dolu(d.x, d.y); };
	if (bosdur(c)) return c;
	for (int r = 1; r < 14; r++)
		for (int i = -r; i <= r; i++)
			for (int j : { -r, r })
				for (const Vector2i &k : { Vector2i(i, j), Vector2i(j, i) })
					if (bosdur(c + k)) return c + k;
	return c;
}

std::vector<Vector3> Xerite::yol(const Vector3 &a, const Vector3 &b) {
	std::vector<Vector3> out;
	if (!sebekede(a) && !sebekede(b)) { // baza ətrafından keçirsə şəbəkədən istifadə et
		Vector3 m = parcada_yaxin(V(BAZA.x, 0, BAZA.y), V(a.x, 0, a.z), V(b.x, 0, b.z));
		if (xz(m).distance_to(BAZA) > 78.0) return { b };
	}
	const TypedArray<Vector2i> id = astar->get_id_path(bos_xana(a), bos_xana(b), true);
	const int n = int(id.size());
	Vector2i son;
	for (int i = 0; i < n; i++) {
		const Vector2i q = id[i];
		if (i > 0 && i < n - 1) {
			Vector2i d = Vector2i(id[i + 1]) - q;
			if (d == son) continue;
			son = d;
		}
		out.push_back(yerde(SX + (q.x + .5) * XANA, SZ + (q.y + .5) * XANA));
	}
	// ip çəkmə: artıq dönüşlər atılır, insan düz xətlə gedir
	std::vector<Vector3> duz;
	Vector3 c = a;
	int i = 0;
	const int m = int(out.size());
	while (i < m) {
		int j = std::min(i + 14, m - 1);
		while (j > i && !xett_bos(c, out[j])) j--;
		duz.push_back(out[j]);
		c = out[j];
		i = j + 1;
	}
	if (!sebekede(b)) duz.push_back(b);
	return duz;
}

/// Şəbəkədə düz xətt boşdurmu (yol düzləndirmə üçün)
bool Xerite::xett_bos(const Vector3 &a, const Vector3 &b) const {
	if (!sebekede(a) || !sebekede(b)) return false;
	const Vector2 v = V2(b.x - a.x, b.z - a.z), yan = V2(-v.y, v.x).normalized() * .22;
	const int n = int(v.length() / .22) + 1;
	auto xanada = [&](const Vector2 &q) { return dolu(int(clampi(int((q.x - SX) / XANA), 0, SEN - 1)), int(clampi(int((q.y - SZ) / XANA), 0, SUZ - 1))); };
	for (int i = 0; i <= n; i++) {
		Vector2 p = xz(a) + v * (double(i) / n);
		if (xanada(p + yan) || xanada(p - yan)) return false;
	}
	return true;
}

// ---------- örtük nöqtələri ----------
void Xerite::ortukleri_tap() {
	HashMap<Vector2i, bool> tut;
	for (int z = 1; z < SUZ - 1; z++)
		for (int x = 1; x < SEN - 1; x++) {
			if (dolu(x, z) || !(dolu(x + 1, z) || dolu(x - 1, z) || dolu(x, z + 1) || dolu(x, z - 1))) continue;
			const Vector2i k(x / 2, z / 2);
			if (tut.has(k)) continue;
			tut[k] = true;
			ortuk_qoy(yerde(SX + (x + .5) * XANA, SZ + (z + .5) * XANA), 0.0);
		}
	for (const Vector2 &a : agaclar) ortuk_qoy(yerde(a.x, a.y), .42);
	for (const Vector3 &q : qayalar) ortuk_qoy(yerde(q.x, q.y), q.z);
}
void Xerite::ortuk_qoy(const Vector3 &p, double en) { ortuk_t[Vector2i(floori(p.x / 6), floori(p.z / 6))].push_back({ p, en }); }

Movqe Xerite::movqe(const Vector3 &kim, const Vector3 &teh, const Vector3 &merkez, double r, const std::function<double(const Vector3 &)> &f) {
	struct Namized { double xal; Vector3 p; };
	std::vector<Namized> nam;
	const int n = int(r / 6) + 1;
	const Vector2i c(floori(merkez.x / 6), floori(merkez.z / 6));
	for (int i = -n; i <= n; i++)
		for (int j = -n; j <= n; j++) {
			const std::vector<Ortuk> *xs = ortuk_t.getptr(c + Vector2i(i, j));
			if (!xs) continue;
			for (const Ortuk &o : *xs) {
				Vector3 p = o.p;
				if (o.en > 0) {
					p = o.p + yatay(p - teh).normalized() * (o.en + .28);
					p.y = y(p.x, p.z);
				}
				if (p.distance_to(merkez) > r) continue;
				double x = f(p) - kim.distance_to(p) * .16 + randf() * 1.6 - (o.en > 0 && o.en < .5 ? 1.5 : 0.0);
				if (x > -50) nam.push_back({ x, p });
			}
		}
	std::sort(nam.begin(), nam.end(), [](const Namized &a, const Namized &b) { return a.xal > b.xal; });
	const Vector3 t = teh + V(0, 1.5, 0);
	Movqe en, eh;
	double ex = -SONSUZ, ehx = -SONSUZ;
	for (size_t i = 0; i < std::min(nam.size(), size_t(22)); i++) {
		const Vector3 p = nam[i].p;
		if (nam[i].xal < ex - 3) break;
		const Vector3 a0 = p + V(0, .62, 0);
		const Sua h_ = isin(a0, t);
		if (!h_) continue;
		const Vector3 d = yatay(p - teh).normalized(), yan = d.cross(V_UST);
		const double ara = a0.distance_to(h_.position);
		double x = nam[i].xal - maxf(ara - 1.6, 0) * 1.1; // örtük bədənin yanında olmalıdır, uzaqdakı əşya qorumur
		if (x < ex) continue;
		Movqe m;
		if (gorunur(t, p + V(0, 1.52, 0))) {
			m = { true, p, p, Movqe::UST };
			x += .6;
		}
		const int s0 = randf() < .5 ? 1 : -1;
		for (int s : { s0, -s0 }) {
			if (m) break;
			for (double u : { .75, 1.15 }) {
				Vector3 q = p + yan * s * u - d * .05;
				const double qy = y(q.x, q.z);
				q.y = absf(qy - p.y) < 1 ? qy : p.y;
				if (bos(q) && gorunur(p + V(0, .9, 0), q + V(0, .9, 0)) && gorunur(t, q + V(0, 1.45, 0))) {
					m = { true, p, q, Movqe::YAN };
					break;
				}
			}
		}
		if (!m) {
			if (x > ehx && ara < 2.6) {
				ehx = x;
				eh = { true, p, p, Movqe::GOZLE };
			}
			continue;
		}
		if (x > ex) {
			ex = x;
			en = m;
		}
	}
	return en ? en : eh;
}

// ---------- dağılma ----------
int Xerite::dagit(const Vector3 &p, double tnt) {
	int say = 0;
	for (size_t i = parcalar.size(); i-- > 0;) {
		const Vector3 c = parcalar[i].b->get_position(), s = parcalar[i].olcu;
		const Vector3 yax = p.clamp(c - s * .5, c + s * .5);
		if (Partlayis::tezyiq(tnt, maxf(p.distance_to(yax), .5)) < parcalar[i].hedd) continue;
		const Parca d = parcalar[i];
		parcalar.erase(parcalar.begin() + i);
		say++;
		if (d.mat != Mat::SUSE) xana(c, s, false);
		if (!d.qrup.is_empty() && !binalar[d.qrup].dam.empty()) {
			Bina &g = binalar[d.qrup];
			g.dagilan++;
			if (g.dagilan > g.say * .4) {
				Rect2 yer_d(xz(c), Vector2());
				for (StaticBody3D *r : g.dam) {
					for (const Vector2 &k : { V2(-10, -10), V2(10, 10) }) yer_d = yer_d.expand(xz(r->get_position()) + k);
					r->queue_free();
				}
				g.dam.clear();
				if (dam_dagildi) dam_dagildi(yer_d);
			}
		}
		if (say < 40) qiriq(d, p);
		d.b->queue_free();
	}
	return say;
}

void Xerite::qiriq(const Parca &d, const Vector3 &p) {
	auto rr = [&](double a, double b) { return rng->randf_range(a, b); };
	for (int i = 0; i < 3; i++) {
		RigidBody3D *r = memnew(RigidBody3D);
		r->set_collision_layer(8);
		r->set_collision_mask(1 | 8);
		const Vector3 s = V(rr(.2, .6), rr(.15, .5), clampf(minf(d.olcu.x, d.olcu.z), .03, .3));
		r->set_mass(clampf(s.x * s.y * s.z * Maneler::M(d.mat).rho, 1, 200));
		forma_qoy(r, qutu_forma(s));
		gorunen_cisim(r, qutu_mesh(s), materiallar[Maneler::M(d.mat).kod]);
		r->set_position(d.b->get_position() + V(rr(-.5, .5) * d.olcu.x, rr(-.4, .4) * d.olcu.y, rr(-.5, .5) * d.olcu.z));
		add_child(r);
		r->set_linear_velocity((r->get_position() - p).normalized() * rr(4, 13) + V(0, rr(2, 6), 0));
		r->set_angular_velocity(V(rr(-6, 6), rr(-6, 6), rr(-6, 6)));
		const uint64_t no = kimlik(r);
		sonra(this, 90, true, [no]() {
			if (Node *x = obyekt<Node>(no)) x->queue_free();
		});
	}
}

Gorev Xerite::peyk_cek() {
	SubViewport *sv = memnew(SubViewport);
	sv->set_size(Vector2i(2048, 2048));
	sv->set_update_mode(SubViewport::UPDATE_ONCE);
	Camera3D *c = memnew(Camera3D);
	c->set_projection(Camera3D::PROJECTION_ORTHOGONAL);
	c->set_size(YARIM * 2);
	c->set_position(V(0, 400, 0));
	c->set_rotation_degrees(V(-90, 0, 0));
	c->set_far(600);
	Ref<Environment> e = duman_muhit->duplicate();
	e->set_fog_enabled(false);
	e->set_ssao_enabled(false);
	e->set_glow_enabled(false);
	c->set_environment(e);
	sv->add_child(c);
	add_child(sv);
	c->set_current(true);
	for (int i = 0; i < 3; i++) co_await cizgi_kadri(this);
	co_await cizilenden_sonra(this);
	Ref<Image> im = sv->get_texture()->get_image();
	if (im.is_valid()) peyk = ImageTexture::create_from_image(im);
	sv->queue_free();
}

String Xerite::koordinat(const Vector3 &p) { return vformat("%05d %05d", roundi(42000 + p.x), roundi(68000 - p.z)); }
