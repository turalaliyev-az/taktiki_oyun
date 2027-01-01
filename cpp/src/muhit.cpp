#include "muhit.h"

#include "balistika.h"

#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/cylinder_mesh.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/surface_tool.hpp>
#include <godot_cpp/classes/viewport.hpp>

// Təsadüfi ədədlər sabit toxumludur: çəkilmə sırası dəyişsə, ağaclar və ot başqa cür olar. Ona görə hər ədəd ayrıca sətirdə götürülür.

void MeshQur::elave_et(const Ref<ArrayMesh> &m) const {
	Array a;
	a.resize(Mesh::ARRAY_MAX);
	a[Mesh::ARRAY_VERTEX] = v;
	a[Mesh::ARRAY_NORMAL] = n;
	if (uv.size()) a[Mesh::ARRAY_TEX_UV] = uv;
	if (uv2.size()) a[Mesh::ARRAY_TEX_UV2] = uv2;
	if (c.size()) a[Mesh::ARRAY_COLOR] = c;
	a[Mesh::ARRAY_INDEX] = ix;
	m->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, a);
}
Ref<ArrayMesh> MeshQur::mesh() const {
	Ref<ArrayMesh> m = yeni<ArrayMesh>();
	elave_et(m);
	return m;
}

Ref<Texture2D> Muhit::sek(const String &ad) { return yukle<Texture2D>(String("res://model/tex/") + ad); }

Ref<StandardMaterial3D> Muhit::pbr(const char *ad, double metr, const Color &reng, double met, double normal) {
	using BM = BaseMaterial3D;
	Ref<StandardMaterial3D> m = yeni<StandardMaterial3D>();
	String y(ad);
	m->set_texture(BM::TEXTURE_ALBEDO, sek(y + "_diff.jpg"));
	m->set_albedo(reng);
	m->set_feature(BM::FEATURE_NORMAL_MAPPING, true);
	m->set_texture(BM::TEXTURE_NORMAL, sek(y + "_nor.jpg"));
	m->set_normal_scale(normal);
	Ref<Texture2D> a = sek(y + "_arm.jpg");
	m->set_texture(BM::TEXTURE_ROUGHNESS, a);
	m->set_roughness_texture_channel(BM::TEXTURE_CHANNEL_GREEN);
	m->set_roughness(1.0);
	m->set_feature(BM::FEATURE_AMBIENT_OCCLUSION, true);
	m->set_texture(BM::TEXTURE_AMBIENT_OCCLUSION, a);
	m->set_ao_texture_channel(BM::TEXTURE_CHANNEL_RED);
	if (met > 0) {
		m->set_metallic(met);
		m->set_texture(BM::TEXTURE_METALLIC, a);
		m->set_metallic_texture_channel(BM::TEXTURE_CHANNEL_BLUE);
	}
	m->set_flag(BM::FLAG_UV1_USE_TRIPLANAR, true);
	m->set_flag(BM::FLAG_UV1_USE_WORLD_TRIPLANAR, true);
	m->set_uv1_triplanar_blend_sharpness(8.0);
	m->set_uv1_scale(Vector3(1, 1, 1) / metr);
	return m;
}

Ref<ShaderMaterial> Muhit::seyder(const char *ad, Param p) {
	Ref<ShaderMaterial> m = yeni<ShaderMaterial>();
	m->set_shader(yukle<Shader>(String("res://seyder/") + ad + ".gdshader"));
	for (const auto &k : p) m->set_shader_parameter(k.first, k.second);
	return m;
}

Ref<Mesh> Muhit::modelden(const String &ad) {
	Node *s = sehne_al(String("res://model/esya/") + ad + ".glb")->instantiate();
	Ref<Mesh> m = altlar<MeshInstance3D>(s)[0]->get_mesh();
	memdelete(s);
	return m;
}

// ---------- küknar ----------
Ref<ArrayMesh> Muhit::kuknar(int toxum, double hh, double en, bool sade) {
	Ref<RandomNumberGenerator> r = yeni<RandomNumberGenerator>();
	r->set_seed(toxum);
	Ref<SurfaceTool> st = yeni<SurfaceTool>();
	st->begin(Mesh::PRIMITIVE_TRIANGLES);
	Ref<CylinderMesh> g = yeni<CylinderMesh>();
	g->set_top_radius(.025);
	g->set_bottom_radius(.17);
	g->set_height(hh);
	g->set_radial_segments(9);
	g->set_rings(5);
	st->append_from(g, 0, Transform3D(Basis(), V(0, hh * .5, 0)));
	Ref<ArrayMesh> out = st->commit();

	MeshQur q;
	double y = 1.1 + r->randf() * .3;
	while (y < hh - .15) {
		const double t = y / hh;
		const int say = sade ? 4 : (t < .75 ? 7 : 5);
		const double a0 = r->randf() * TAU;
		for (int i = 0; i < say; i++) {
			const double a = a0 + TAU * i / say + r->randf_range(-.25, .25);
			const double L = lerpf(en, .30, std::pow(t, .85)) * r->randf_range(.80, 1.18);
			const Vector3 o = V(std::cos(a), 0, std::sin(a)), yan = V(-std::sin(a), 0, std::cos(a));
			const double meyl = lerpf(-.10, .55, t) + r->randf_range(-.10, .10);
			const double yy = y + r->randf_range(-.15, .15);
			const double isare = i % 2 ? 1 : -1;
			double ks[2];
			int kn = 0;
			if (sade) {
				ks[kn++] = r->randf_range(.35, .7) * isare;
			} else { // iki kart: yastı və əyilmiş
				ks[kn++] = r->randf_range(-.25, .25);
				ks[kn++] = r->randf_range(.9, 1.2) * isare;
			}
			for (int ki = 0; ki < kn; ki++) {
				const double k = ks[ki];
				const bool yasti = absf(k) < .5;
				const Vector3 e = yan * std::cos(k) + V_UST * std::sin(k);
				const double w = L * (yasti ? .52 : .42) * (sade ? 1.5 : 1.0), x0 = yasti ? .10 : .20;
				const int b0 = int(q.v.size());
				for (int j = 0; j < 3; j++) {
					const double s = j * .5;
					const Vector3 p = V(0, yy + L * (meyl * s - .30 * s * s), 0) + o * L * s;
					for (int z : { -1, 1 }) {
						q.v.push_back(p + e * w * z);
						q.uv.push_back(V2(lerpf(x0, 1 - x0, (z + 1) * .5), lerpf(.97, .04, s)));
						q.n.push_back((o * (.35 + .4 * s) + V_UST * .75 + e * z * .25).normalized());
						q.uv2.push_back(V2(s * L * .5, 0));
						q.c.push_back(R(lerpf(.38, 1.0, smoothstep(0.0, .75, s)) * lerpf(.82, 1.0, t), 0, 0));
					}
				}
				for (int j = 0; j < 2; j++) {
					int z = b0 + j * 2;
					q.ucbucaq(z, z + 1, z + 2);
					q.ucbucaq(z + 1, z + 3, z + 2);
				}
			}
		}
		y += lerpf(.52, .34, t) * (sade ? 1.35 : 1.0);
	}
	q.elave_et(out);
	return out;
}

void Muhit::sep(Node3D *v, const Ref<Mesh> &mesh, const Ref<Material> &mat, const std::vector<Transform3D> &trs, double parca, double uzaq, bool kolge, double basla) {
	HashMap<Vector2i, std::vector<Transform3D>> q;
	for (const Transform3D &t : trs) q[Vector2i(floori(t.origin.x / parca), floori(t.origin.z / parca))].push_back(t);
	for (const auto &a : q) {
		Ref<MultiMesh> mm = yeni<MultiMesh>();
		mm->set_transform_format(MultiMesh::TRANSFORM_3D);
		mm->set_mesh(mesh);
		mm->set_instance_count(int(a.value.size()));
		const Vector3 o = V((a.key.x + .5) * parca, 0, (a.key.y + .5) * parca);
		for (size_t i = 0; i < a.value.size(); i++) {
			Transform3D t = a.value[i];
			t.origin -= o;
			mm->set_instance_transform(int(i), t);
		}
		MultiMeshInstance3D *n = memnew(MultiMeshInstance3D);
		n->set_multimesh(mm);
		n->set_position(o);
		if (mat.is_valid()) n->set_material_override(mat);
		if (uzaq > 0) {
			n->set_visibility_range_end(uzaq + parca * .7);
			n->set_visibility_range_end_margin(6);
		}
		if (basla > 0) {
			n->set_visibility_range_begin(basla + parca * .7);
			n->set_visibility_range_begin_margin(6);
		}
		if (!kolge) kolgesiz(n);
		v->add_child(n);
	}
}

Ref<ArrayMesh> Muhit::kise(const Vector3 &s) {
	MeshQur q;
	const int A = 20, B = 12;
	auto us = [](double x, double k) { return signf(x) * std::pow(absf(x), k); };
	for (int j = 0; j <= B; j++)
		for (int i = 0; i < A; i++) {
			double f = -PI * .5 + PI * j / B, a = TAU * i / A;
			Vector3 p = V(us(std::cos(f), .55) * us(std::cos(a), .45) * s.x * .5, us(std::sin(f), .75) * s.y * .5, us(std::cos(f), .55) * us(std::sin(a), .5) * s.z * .5);
			p.y *= 1.0 - .35 * std::pow(absf(p.x) / (s.x * .5), 4);
			p.y += .006 * std::sin(p.x * 40) * std::cos(p.z * 33);
			q.v.push_back(p);
			q.n.push_back((p / s / s).normalized());
		}
	for (int j = 0; j < B; j++)
		for (int i = 0; i < A; i++) {
			int a = j * A + i, b = j * A + (i + 1) % A;
			q.ucbucaq(a, a + A, b);
			q.ucbucaq(b, a + A, b + A);
		}
	return q.mesh();
}

Ref<ArrayMesh> Muhit::tirler(const std::vector<Tir> &s) {
	Ref<SurfaceTool> st = yeni<SurfaceTool>();
	st->begin(Mesh::PRIMITIVE_TRIANGLES);
	Ref<BoxMesh> b = yeni<BoxMesh>();
	for (const Tir &t : s) {
		Vector3 v = t.b - t.a, y = v.normalized(), x = y.cross(absf(y.z) < .9 ? V_ON : V_SAG).normalized();
		st->append_from(b, 0, Transform3D(Basis(x * t.q, v, x.cross(y) * t.q), (t.a + t.b) * .5));
	}
	return st->commit();
}

// ---------- ot ----------
void Muhit::ot_qur(const Ref<Texture2D> &xer, const Ref<Texture2D> &kuy) {
	Ref<RandomNumberGenerator> r = yeni<RandomNumberGenerator>();
	r->set_seed(9);
	const Vector2 kl = xz(Balistika::kulek) * .05;
	// dəstə: müxtəlif yerlərdən çıxan və kənara əyilən dar yarpaq topaları (kəsişən böyük lövhələr yuxarıdan ulduz kimi görünürdü)
	auto kart = [&](double en, double hh) {
		Ref<SurfaceTool> st = yeni<SurfaceTool>();
		st->begin(Mesh::PRIMITIVE_TRIANGLES);
		for (int k = 0; k < 5; k++) {
			const double a = TAU * k / 5.0 + r->randf_range(-.5, .5);
			const Vector3 d = V(std::cos(a), 0, std::sin(a));
			const double e = en * r->randf_range(.19, .27);
			const double m1 = r->randf_range(.03, .20), m2 = r->randf_range(-.12, .12);
			const Vector3 m = V(-d.z, 0, d.x) * m1 * (k % 2 ? 1 : -1) + d * m2;
			const double u0 = r->randf_range(0, .52), by = hh * r->randf_range(.75, 1.1);
			const Vector3 ey = m.normalized() * r->randf_range(.05, .16) + V(0, by, 0);
			const int Q[6][2] = { { -1, 0 }, { 1, 0 }, { 1, 1 }, { -1, 0 }, { 1, 1 }, { -1, 1 } };
			for (const auto &q : Q) {
				st->set_normal(V(0, 1, 0));
				st->set_uv(V2(u0 + (q[0] + 1) * .24, 1 - q[1]));
				st->add_vertex(m + d * e * q[0] + ey * q[1]);
			}
		}
		return st->commit();
	};
	Ref<ArrayMesh> k0 = kart(1.05, .39);
	qat(r, k0, seyder("ot", { { "sek", sek("ot_kart0.png") }, { "xer", xer }, { "kuy", kuy }, { "yaxin", 1.0 }, { "uzaq", 95.0 }, { "kulek", kl } }), 16.0, 6, 2.6);
	Ref<ArrayMesh> k1 = kart(1.0, .38);
	qat(r, k1, seyder("ot", { { "sek", sek("ot_kart1.png") }, { "xer", xer }, { "kuy", kuy }, { "yaxin", 1.0 }, { "uzaq", 70.0 }, { "kulek", kl } }), 16.0, 5, 2.4);
	const std::pair<const char *, double> TOPA[] = { { "ot0", 2.2 }, { "ot2", 2.6 }, { "ot3", 3.4 }, { "ot4", 5.0 } };
	for (const auto &q : TOPA)
		qat(r, modelden(q.first), seyder("ot", { { "sek", sek("ot_d.png") }, { "xer", xer }, { "kuy", kuy }, { "uzaq", 11.0 }, { "kulek", kl }, { "kes", .35 } }), 6.0, 2, q.second);
}

void Muhit::qat(const Ref<RandomNumberGenerator> &r, const Ref<Mesh> &mesh, const Ref<Material> &mat, double T, int nr, double six) {
	Qat q;
	q.T = T;
	q.son = Vector2i(99999, 0);
	for (Ref<MultiMesh> &mm : q.mms) {
		mm.instantiate();
		mm->set_transform_format(MultiMesh::TRANSFORM_3D);
		mm->set_mesh(mesh);
		const int n = int(T * T * six);
		mm->set_instance_count(n);
		for (int i = 0; i < n; i++) {
			const double b = r->randf_range(.75, 1.25), don = r->randf() * TAU, hund = r->randf_range(.8, 1.25);
			const double x = r->randf_range(-.5, .5) * T, z = r->randf_range(-.5, .5) * T;
			mm->set_instance_transform(i, Transform3D(Basis(V_UST, don).scaled(V(b, b * hund, b)), V(x, 0, z)));
		}
		mm->set_custom_aabb(AABB(V(-T * .55, -15, -T * .55), V(T * 1.1, 110, T * 1.1)));
	}
	for (int i = -nr; i <= nr; i++)
		for (int j = -nr; j <= nr; j++) {
			if (V2(i, j).length() > nr + .3) continue;
			MultiMeshInstance3D *n = memnew(MultiMeshInstance3D);
			n->set_material_override(mat);
			kolgesiz(n);
			add_child(n);
			q.d.push_back({ n, i, j });
		}
	qatlar.push_back(std::move(q));
}

void Muhit::_process(double) {
	Camera3D *c = get_viewport()->get_camera_3d();
	if (!c) return;
	const Vector3 p = c->get_global_position();
	for (Qat &q : qatlar) {
		const Vector2i a(roundi(p.x / q.T), roundi(p.z / q.T));
		if (a == q.son) continue;
		q.son = a;
		for (const Xana &x : q.d) {
			const int i = a.x + x.i, j = a.y + x.j;
			x.n->set_multimesh(q.mms[posmod(i * 7 + j * 13, 3)]);
			x.n->set_position(V(i * q.T, 0, j * q.T));
		}
	}
}
