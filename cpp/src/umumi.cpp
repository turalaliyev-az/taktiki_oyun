#include "umumi.h"

#include <godot_cpp/classes/rendering_server.hpp>

// ---------- lambda -> Callable ----------
namespace {
class LambdaCallable : public CallableCustom {
	std::function<void(const Variant **, int)> f;
	uint64_t sahib;

	static bool beraber(const CallableCustom *a, const CallableCustom *b) { return a == b; }
	static bool kicik(const CallableCustom *a, const CallableCustom *b) { return a < b; }

public:
	LambdaCallable(Object *o, std::function<void(const Variant **, int)> fn) : f(std::move(fn)), sahib(kimlik(o)) {}
	uint32_t hash() const override { return uint32_t(uintptr_t(this) >> 4); }
	String get_as_text() const override { return "C++ lambda"; }
	CompareEqualFunc get_compare_equal_func() const override { return beraber; }
	CompareLessFunc get_compare_less_func() const override { return kicik; }
	bool is_valid() const override { return ObjectDB::get_instance(sahib) != nullptr; }
	ObjectID get_object() const override { return ObjectID(sahib); }
	void call(const Variant **a, int n, Variant &r, GDExtensionCallError &e) const override {
		e.error = GDEXTENSION_CALL_OK;
		r = Variant();
		if (is_valid()) f(a, n);
	}
};
} // namespace

Callable lam_a(Object *sahib, std::function<void(const Variant **, int)> f) { return Callable(memnew(LambdaCallable(sahib, std::move(f)))); }
Callable lam(Object *sahib, std::function<void()> f) {
	return lam_a(sahib, [f = std::move(f)](const Variant **, int) { f(); });
}
void sonda(Object *sahib, std::function<void()> f) { lam(sahib, std::move(f)).call_deferred(); }
void sonra(Node *sahib, double san, bool hemise, std::function<void()> f) {
	SceneTree *agac = sahib->get_tree();
	if (!agac) agac = Object::cast_to<SceneTree>(Engine::get_singleton()->get_main_loop());
	agac->create_timer(san, hemise)->connect(SN("timeout"), lam(sahib, std::move(f)), Object::CONNECT_ONE_SHOT);
}
SiqnalGozle cizilenden_sonra(Node *n) { return siqnal(RenderingServer::get_singleton(), SN("frame_post_draw"), n); }

// ---------- həndəsə ----------
Vector3 parcada_yaxin(const Vector3 &p, const Vector3 &a, const Vector3 &b) {
	Vector3 n = b - a;
	double l2 = n.length_squared();
	if (l2 < 1e-20) return a;
	double d = n.dot(p - a) / l2;
	return d <= 0 ? a : (d >= 1 ? b : a + n * d);
}

double parca_mesafesi(const Vector3 &p1, const Vector3 &p2, const Vector3 &q1, const Vector3 &q2) {
	Vector3 u = p2 - p1, v = q2 - q1, w = p1 - q1;
	double a = u.dot(u), e = v.dot(v), f = v.dot(w), s, t;
	if (a <= 1e-9 && e <= 1e-9) return p1.distance_to(q1);
	if (a <= 1e-9) {
		s = 0;
		t = clampf(f / e, 0, 1);
	} else {
		double c = u.dot(w);
		if (e <= 1e-9) {
			t = 0;
			s = clampf(-c / a, 0, 1);
		} else {
			double b = u.dot(v), m = a * e - b * b;
			s = m > 1e-12 ? clampf((b * f - c * e) / m, 0, 1) : 0.0;
			t = (b * s + f) / e;
			if (t < 0) {
				t = 0;
				s = clampf(-c / a, 0, 1);
			} else if (t > 1) {
				t = 1;
				s = clampf((b - c) / a, 0, 1);
			}
		}
	}
	return (p1 + u * s).distance_to(q1 + v * t);
}

// ---------- keşlər ----------
static std::vector<std::function<void()>> &bosaldanlar() {
	static auto *v = new std::vector<std::function<void()>>();
	return *v;
}
void kesi_qeyd_et(std::function<void()> f) { bosaldanlar().push_back(std::move(f)); }
void kesleri_bosalt() {
	for (auto &f : bosaldanlar()) f();
	bosaldanlar().clear();
}

struct SehneKesi;
Ref<PackedScene> sehne_al(const String &yol) {
	auto &k = kes<HashMap<String, Ref<PackedScene>>, SehneKesi>();
	auto it = k.find(yol);
	if (it != k.end()) return it->value;
	Ref<PackedScene> s = yukle<PackedScene>(yol);
	ERR_FAIL_COND_V_MSG(s.is_null(), s, "Model tapılmadı: "_s + yol);
	k[yol] = s;
	return s;
}

// ---------- hazır cisimlər ----------
MeshInstance3D *gorunen_cisim(Node *valideyn, const Ref<Mesh> &mesh, const Ref<Material> &mat, const Vector3 &p) {
	MeshInstance3D *mi = memnew(MeshInstance3D);
	mi->set_mesh(mesh);
	if (mat.is_valid()) mi->set_material_override(mat);
	mi->set_position(p);
	valideyn->add_child(mi);
	return mi;
}
Ref<BoxMesh> qutu_mesh(const Vector3 &olcu) {
	Ref<BoxMesh> b = yeni<BoxMesh>();
	b->set_size(olcu);
	return b;
}
CollisionShape3D *forma_qoy(CollisionObject3D *cisim, const Ref<Shape3D> &forma, const Vector3 &p) {
	CollisionShape3D *cs = memnew(CollisionShape3D);
	cs->set_shape(forma);
	cs->set_position(p);
	cisim->add_child(cs);
	return cs;
}
Ref<BoxShape3D> qutu_forma(const Vector3 &olcu) {
	Ref<BoxShape3D> b = yeni<BoxShape3D>();
	b->set_size(olcu);
	return b;
}
Ref<PhysicsMaterial> fiz_mat(double surtunme, double sicrama) {
	Ref<PhysicsMaterial> m = yeni<PhysicsMaterial>();
	m->set_friction(surtunme);
	m->set_bounce(sicrama);
	return m;
}
