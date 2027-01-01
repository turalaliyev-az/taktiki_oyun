#include "silah_model.h"

#include <godot_cpp/classes/fast_noise_lite.hpp>
#include <godot_cpp/classes/noise_texture2d.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/standard_material3d.hpp>

#include <cstring>

namespace SilahModel {
namespace {

struct Cedvel {
	std::vector<Silah> v;
	HashMap<String, int> ix;
	std::vector<String> adlar, esas;
};

Cedvel *cedvel_qur() {
	auto *c = new Cedvel();
	c->v = {
		{ "M4A1", "m4", "5.56", 3.4, 720, 30, 6, 2.0, Silah::KOLIMATOR, 1.0, .34, .040, .9, true, false, false, 100, .068, .135, .34, .068, 2.3, 2.8,
				"Avtomat, kollimator nişangah. Yüngül və dəqiq, zəif təpmə."_s },
		{ "AKM", "akm", "7.62x39", 3.7, 600, 30, 6, 3.2, Silah::MEXANIKI, 1.0, .34, .057, .8, true, false, false, 100, .0475, .23, .42, .075, 2.6, 3.3,
				"Avtomat, mexaniki nişangah. Güclü təpmə, taxta və kərpici yaxşı deşir."_s },
		{ "M110", "m110", "7.62x51", 4.9, 600, 20, 5, 1.0, Silah::OPTIKA, 6.0, .46, .045, .8, false, false, false, 200, .076, .17, .38, .075, 2.5, 3.0,
				"Yarımavtomat, 6x optika. 800 m-ə qədər dəqiq."_s },
		{ "AWM", "awm", ".338", 6.9, 40, 5, 6, .5, Silah::OPTIKA, 12.0, .75, .04, .45, false, true, false, 300, .082, .24, .44, .095, 3.0, 4.2,
				"Snayper, sürgülü, 12x optika. 1200 m və daha uzaq."_s },
		{ "Mosin", "mosin", "7.62x54R", 4.3, 34, 5, 5, 1.6, Silah::OPTIKA, 3.5, .55, .05, 1.0, false, true, false, 200, .034, .20, .44, .08, 3.2, 4.4,
				"Köhnə sürgülü tüfəng, 3.5x optika."_s },
		{ "P38", "tapanca", "9x19", .96, 420, 8, 3, 5.0, Silah::MEXANIKI, 1.0, .062, .05, 1.0, false, false, true, 50, .0155, .43, .05, .035, 1.7, 2.1,
				"Tapança, 8 patron."_s },
	};
	for (size_t i = 0; i < c->v.size(); i++) {
		Silah &s = c->v[i];
		s.akm = s.fayl == String("akm");
		s.mosin = s.fayl == String("mosin");
		c->ix[s.ad] = int(i);
		c->adlar.push_back(s.ad);
	}
	c->esas = { "M4A1", "AKM", "M110", "AWM" };
	return c;
}
const Cedvel &cedvel() {
	static const Cedvel *c = cedvel_qur();
	return *c;
}

/// Silah səthləri: rəng (sRGB), metallik, kobudluq, dənəvərlik, kənar sürtünməsi, taxta damarı, sürtünən yerin rəngi
struct Seth {
	const char *ad;
	Color reng;
	double metal, kobud, dene, asinma, damar;
	Color alt;
};
const Seth SETH[] = {
	{ "metal", R(.235, .235, .240), .45, .42, .15, .75, 0, R(.62, .62, .63) },
	{ "metal_k", R(.44, .44, .45), .85, .34, .1, .5, 0, R(.72, .72, .72) },
	{ "alum", R(.212, .214, .219), .15, .50, .25, .62, 0, R(.60, .60, .61) },
	{ "alum_k", R(.36, .36, .37), .5, .42, .2, .5, 0, R(.68, .68, .68) },
	{ "polimer", R(.200, .200, .196), 0, .66, .9, .10, 0, R(.34, .34, .33) },
	{ "polimer_k", R(.255, .255, .25), 0, .56, .7, .1, 0, R(.36, .36, .35) },
	{ "rezin", R(.15, .15, .15), 0, .85, .8, 0, 0, R(.3, .3, .3) },
	{ "tan", R(.55, .475, .37), .05, .60, .6, .28, 0, R(.64, .60, .53) },
	{ "tan_k", R(.62, .55, .44), .1, .52, .4, .3, 0, R(.66, .62, .56) },
	{ "taxta", R(.46, .245, .125), 0, .38, .1, .30, 1, R(.60, .40, .24) },
	{ "taxta_k", R(.52, .32, .18), 0, .38, .1, .3, 1, R(.62, .44, .28) },
};

struct Kes {
	HashMap<String, Ref<ShaderMaterial>> seth;
	HashMap<uint64_t, bool> suse;
	HashMap<String, Ref<Mesh>> gilz;
	Ref<NoiseTexture2D> kuy;
};
struct KesE;
Kes &k_() { return kes<Kes, KesE>(); }

Ref<NoiseTexture2D> kuy() {
	Kes &k = k_();
	if (k.kuy.is_null()) {
		k.kuy = yeni<NoiseTexture2D>();
		k.kuy->set_width(512);
		k.kuy->set_height(512);
		k.kuy->set_seamless(true);
		k.kuy->set_generate_mipmaps(true);
		Ref<FastNoiseLite> f = yeni<FastNoiseLite>();
		f->set_frequency(.022);
		f->set_fractal_octaves(5);
		k.kuy->set_noise(f);
	}
	return k.kuy;
}

Ref<ShaderMaterial> seth_materiali(const Seth &q, const String &ad) {
	Kes &k = k_();
	if (auto *m = k.seth.getptr(ad)) return *m;
	Ref<ShaderMaterial> s = yeni<ShaderMaterial>();
	s->set_shader(yukle<Shader>("res://seyder/silah.gdshader"));
	s->set_shader_parameter("kuy", kuy());
	s->set_shader_parameter("reng", q.reng);
	s->set_shader_parameter("metal", q.metal);
	s->set_shader_parameter("kobud", q.kobud);
	s->set_shader_parameter("dene", q.dene);
	s->set_shader_parameter("asinma", q.asinma);
	s->set_shader_parameter("damar", q.damar);
	s->set_shader_parameter("alt_reng", q.alt);
	s->set_shader_parameter("alt_metal", q.metal > 0 ? .85 : 0.0);
	s->set_shader_parameter("kenar", ad.ends_with("_k") ? 1.0 : 0.0);
	k.seth[ad] = s;
	return s;
}

void materialla(MeshInstance3D *m) {
	Ref<Mesh> mesh = m->get_mesh();
	for (int i = 0; i < mesh->get_surface_count(); i++) {
		Ref<StandardMaterial3D> k = mesh->surface_get_material(i);
		if (k.is_null()) continue;
		String a = k->get_name().get_slice(".", 0);
		if (a == String("suse")) { // nişangah şüşəsi şəffafdır
			uint64_t id = k->get_instance_id();
			if (k_().suse.has(id)) continue;
			k_().suse[id] = true;
			k->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);
			k->set_albedo(R(.10, .14, .16, .10));
			k->set_metallic(0);
			k->set_roughness(.08);
			k->set_specular(.3);
			continue;
		}
		for (const Seth &q : SETH)
			if (a == String(q.ad)) m->set_surface_override_material(i, seth_materiali(q, a));
	}
}
} // namespace

const Silah &S(const String &ad) {
	const int *i = cedvel().ix.getptr(ad);
	CRASH_COND_MSG(!i, "Naməlum silah: "_s + ad);
	return cedvel().v[*i];
}
const std::vector<String> &adlar() { return cedvel().adlar; }
const std::vector<String> &esas() { return cedvel().esas; }

SilahHisse yarat(Node3D *v, const String &ad) {
	const Silah &d = S(ad);
	Node3D *s = Object::cast_to<Node3D>(sehne_al(String("res://model/silah/") + d.fayl + ".glb")->instantiate());
	v->add_child(s);
	SilahHisse h;
	h.kok = s;
	enum { AGIZ = 1, SAG = 2, SOL = 4, GILZ = 8, DARAQ = 16 };
	int var = 0;
	for (Node3D *n : altlar<Node3D>(s)) {
		String a = n->get_name();
		if (auto *m = Object::cast_to<MeshInstance3D>(n)) {
			if (a == String("surgu")) h.surgu = m;
			else if (a == String("cekme")) h.cekme = m;
			else if (a == String("daraq")) h.daraq = m;
			else if (a == String("tetik")) h.tetik = m;
			materialla(m);
		} else {
			Vector3 p = n->get_position();
			if (a == String("agiz")) { h.agiz = p; var |= AGIZ; }
			else if (a == String("sag_el")) { h.sag_el = p; var |= SAG; }
			else if (a == String("sol_el")) { h.sol_el = p; var |= SOL; }
			else if (a == String("gilz")) { h.gilz = p; var |= GILZ; }
			else if (a == String("daraq_yeri")) { h.daraq_yeri = p; var |= DARAQ; }
		}
	}
	// modelində nöqtəsi olmayan silahlar üçün
	if (d.tapanca || d.mosin) {
		const bool t = d.tapanca;
		if (!(var & AGIZ)) h.agiz = t ? V(0, 0, -.176) : V(0, 0, -.79);
		if (!(var & SAG)) h.sag_el = t ? V(0, -.068, .012) : V(0, -.05, .175);
		if (!(var & SOL)) h.sol_el = t ? V(0, -.082, .002) : V(0, -.035, -.20);
		if (!(var & GILZ)) h.gilz = t ? V(.012, .012, -.03) : V(.02, .012, .0);
		if (!(var & DARAQ)) h.daraq_yeri = t ? V(0, -.10, .005) : V(0, -.075, .01);
	}
	if (d.tapanca && h.daraq) h.daraq->set_position(h.daraq->get_position() + V(0, -.002, -.10));
	h.sol_el.z = maxf(h.sol_el.z, -.17);
	if (h.surgu) h.surgu0 = h.surgu->get_transform();
	if (h.cekme) h.cekme0 = h.cekme->get_transform();
	if (h.daraq) h.daraq0 = h.daraq->get_transform();
	if (h.tetik) h.tetik0 = h.tetik->get_transform();
	return h;
}

Ref<Mesh> gilz(const String &patron) {
	if (auto *m = k_().gilz.getptr(patron)) return *m;
	static const char *FAYL[][2] = { { "5.56", "p556" }, { "7.62x39", "p762x39" }, { "7.62x51", "p762x51" }, { "7.62x54R", "p762x51" }, { ".338", "p338" }, { "9x19", "p9" } };
	String f, p = patron.trim_suffix(" AP");
	for (auto &x : FAYL)
		if (p == String(x[0])) f = x[1];
	Node *s = sehne_al(String("res://model/silah/") + f + ".glb")->instantiate();
	Ref<Mesh> m = altlar<MeshInstance3D>(s)[0]->get_mesh();
	memdelete(s);
	k_().gilz[patron] = m;
	return m;
}

std::vector<String> patronlar(const String &ad) {
	const String &p = S(ad).patron;
	String ap = p + String(" AP");
	if (Balistika::patron_var(ap)) return { p, ap };
	return { p };
}

} // namespace SilahModel
