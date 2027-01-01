#pragma once
// Bütün fayllar üçün ümumi alətlər: riyaziyyat, təsadüfi ədədlər, lambda Callable, resurs yükləmə, korutin.

#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/box_mesh.hpp>
#include <godot_cpp/classes/box_shape3d.hpp>
#include <godot_cpp/classes/collision_object3d.hpp>
#include <godot_cpp/classes/collision_shape3d.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/geometry_instance3d.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/packed_scene.hpp>
#include <godot_cpp/classes/physics_material.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/scene_tree_timer.hpp>
#include <godot_cpp/classes/window.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/variant/callable_custom.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/variant/variant.hpp>

#include <cmath>
#include <coroutine>
#include <functional>
#include <limits>
#include <utility>
#include <vector>

using namespace godot;

// ---------- sabitlər ----------
inline constexpr double PI = 3.14159265358979323846;
inline constexpr double TAU = 6.28318530717958647692;
inline constexpr double SONSUZ = std::numeric_limits<double>::infinity();
inline const Vector3 V_SONSUZ(INFINITY, INFINITY, INFINITY); ///< "yer məlum deyil"
inline const Vector3 V_UST(0, 1, 0), V_ALT(0, -1, 0), V_SAG(1, 0, 0), V_ON(0, 0, -1), V_ARXA(0, 0, 1);
inline constexpr uint32_t BUTUN_QATLAR = 0xFFFFF;

// ---------- mətn ----------
/// UTF-8 mətn: "Rəşad"_s
inline String operator""_s(const char *s, size_t n) { return String::utf8(s, int64_t(n)); }
/// Bir dəfə yaradılan StringName (kitabxana bağlananda toxunulmur)
#define SN(x) ([]() -> const StringName & { static const StringName *_s = new StringName(x); return *_s; }())

// ---------- riyaziyyat (skalyarlar həmişə double) ----------
inline double absf(double x) { return std::fabs(x); }
inline double signf(double x) { return x > 0 ? 1.0 : (x < 0 ? -1.0 : 0.0); }
inline double minf(double a, double b) { return a < b ? a : b; }
inline double maxf(double a, double b) { return a > b ? a : b; }
inline double clampf(double x, double a, double b) { return x < a ? a : (x > b ? b : x); }
inline double lerpf(double a, double b, double t) { return a + (b - a) * t; }
inline int64_t mini(int64_t a, int64_t b) { return a < b ? a : b; }
inline int64_t maxi(int64_t a, int64_t b) { return a > b ? a : b; }
inline int64_t clampi(int64_t x, int64_t a, int64_t b) { return x < a ? a : (x > b ? b : x); }
inline int64_t roundi(double x) { return int64_t(std::round(x)); }
inline int64_t floori(double x) { return int64_t(std::floor(x)); }
inline int64_t posmod(int64_t a, int64_t b) { int64_t r = a % b; return (r < 0) != (b < 0) && r ? r + b : r; }
inline double fposmod(double a, double b) { double r = std::fmod(a, b); if ((r < 0) != (b < 0) && r != 0) r += b; return r + 0.0; }
inline double wrapf(double x, double a, double b) { return a + fposmod(x - a, b - a); }
inline double deg_to_rad(double x) { return x * PI / 180.0; }
inline double rad_to_deg(double x) { return x * 180.0 / PI; }
inline double linear_to_db(double x) { return std::log(x) * 8.6858896380650365530225783783321; }
inline double smoothstep(double a, double b, double x) {
	if (a == b) return x <= a ? 0.0 : 1.0;
	double s = clampf((x - a) / (b - a), 0, 1);
	return s * s * (3.0 - 2.0 * s);
}
inline double move_toward(double a, double b, double d) { return absf(b - a) <= d ? b : a + signf(b - a) * d; }
inline double angle_difference(double a, double b) { double f = std::fmod(b - a, TAU); return std::fmod(2.0 * f, TAU) - f; }
inline double lerp_angle(double a, double b, double t) { return a + angle_difference(a, b) * t; }
inline double rotate_toward(double a, double b, double d) {
	double f = angle_difference(a, b), m = absf(f);
	return a + clampf(d, m - PI, m) * (f >= 0 ? 1.0 : -1.0);
}

// ---------- təsadüfi ədədlər (mühərrikin ümumi generatoru) ----------
inline double randf() { return UtilityFunctions::randf(); }
inline int64_t randi() { return UtilityFunctions::randi(); }
inline double randf_range(double a, double b) { return UtilityFunctions::randf_range(a, b); }
inline int64_t randi_range(int64_t a, int64_t b) { return UtilityFunctions::randi_range(a, b); }
inline double randfn(double orta, double sapma) { return UtilityFunctions::randfn(orta, sapma); }

// ---------- vektor və matris ----------
namespace godot {
inline Vector3 operator*(const Basis &b, const Vector3 &v) { return b.xform(v); }
inline Vector3 operator*(const Transform3D &t, const Vector3 &v) { return t.xform(v); }
} // namespace godot
inline Vector3 sutun(const Basis &b, int i) { return b.get_column(i); }
inline Vector2 xz(const Vector3 &v) { return Vector2(v.x, v.z); }
inline Vector3 yatay(Vector3 v) { v.y = 0; return v; }
/// 3B vektor: hesablama double-dır, saxlanma float
inline Vector3 V(double x, double y, double z) { return Vector3(real_t(x), real_t(y), real_t(z)); }
inline Vector2 V2(double x, double y) { return Vector2(real_t(x), real_t(y)); }
inline Color R(double r, double g, double b, double a = 1.0) { return Color(float(r), float(g), float(b), float(a)); }
/// n istiqamətinə baxan baza (şaquli istiqamətdə də etibarlı)
inline Basis baxan(const Vector3 &n) { return Basis::looking_at(n, absf(n.y) < .95 ? V_UST : V_SAG); }
/// İki parçanın ən yaxın nöqtələri arasındakı məsafə
double parca_mesafesi(const Vector3 &p1, const Vector3 &p2, const Vector3 &q1, const Vector3 &q2);
Vector3 parcada_yaxin(const Vector3 &p, const Vector3 &a, const Vector3 &b);

// ---------- düyünlər və resurslar ----------
template <class T> Ref<T> yeni() { Ref<T> r; r.instantiate(); return r; }
template <class T> Ref<T> yukle(const String &yol) { return ResourceLoader::get_singleton()->load(yol); }
template <class T> T *dugum_yarat(Node *valideyn) { T *n = memnew(T); valideyn->add_child(n); return n; }
template <class T> T *obyekt(uint64_t id) { return id ? Object::cast_to<T>(ObjectDB::get_instance(id)) : nullptr; }
inline uint64_t kimlik(const Object *o) { return o ? uint64_t(o->get_instance_id()) : 0; }

inline void fir_y(Node3D *n, double y) { Vector3 r = n->get_rotation(); r.y = real_t(y); n->set_rotation(r); }
inline void fir_x(Node3D *n, double x) { Vector3 r = n->get_rotation(); r.x = real_t(x); n->set_rotation(r); }
inline void fir_z(Node3D *n, double z) { Vector3 r = n->get_rotation(); r.z = real_t(z); n->set_rotation(r); }
inline void kolgesiz(GeometryInstance3D *g) { g->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF); }

/// Yalnız görünən cisim
MeshInstance3D *gorunen_cisim(Node *valideyn, const Ref<Mesh> &mesh, const Ref<Material> &mat, const Vector3 &p = Vector3());
Ref<BoxMesh> qutu_mesh(const Vector3 &olcu);
/// Fiziki forma əlavə edir
CollisionShape3D *forma_qoy(CollisionObject3D *cisim, const Ref<Shape3D> &forma, const Vector3 &p = Vector3());
Ref<BoxShape3D> qutu_forma(const Vector3 &olcu);
Ref<PhysicsMaterial> fiz_mat(double surtunme, double sicrama);

/// Adı verilmiş sinifdən bütün alt düyünlər (səhnə sahibindən asılı olmadan)
template <class T> std::vector<T *> altlar(Node *kok) {
	std::vector<T *> out;
	TypedArray<Node> a = kok->find_children("*", T::get_class_static(), true, false);
	for (int i = 0; i < a.size(); i++)
		if (T *t = Object::cast_to<T>(a[i])) out.push_back(t);
	return out;
}
/// Səhnə keşi: hər fayl bir dəfə oxunur
Ref<PackedScene> sehne_al(const String &yol);

// ---------- lambda -> Callable ----------
/// sahib məhv olubsa çağırış səssizcə buraxılır
Callable lam(Object *sahib, std::function<void()> f);
Callable lam_a(Object *sahib, std::function<void(const Variant **, int)> f);
/// Kadrın sonunda icra et
void sonda(Object *sahib, std::function<void()> f);
/// san saniyədən sonra icra et. hemise: fasilədə də işləyir
void sonra(Node *sahib, double san, bool hemise, std::function<void()> f);

// ---------- korutin (GDScript-dəki await) ----------
/// co_await siqnal(...) və co_await başqa_gorev() işləyir. Nəticə gözlənilmirsə özü sona qədər gedir.
class Gorev {
public:
	struct promise_type {
		std::coroutine_handle<> davam;
		bool sahibsiz = false;
		Gorev get_return_object() { return Gorev(std::coroutine_handle<promise_type>::from_promise(*this)); }
		std::suspend_never initial_suspend() noexcept { return {}; }
		struct Son {
			bool await_ready() noexcept { return false; }
			std::coroutine_handle<> await_suspend(std::coroutine_handle<promise_type> h) noexcept {
				std::coroutine_handle<> d = h.promise().davam;
				if (h.promise().sahibsiz) h.destroy();
				return d ? d : std::noop_coroutine();
			}
			void await_resume() noexcept {}
		};
		Son final_suspend() noexcept { return {}; }
		void return_void() {}
		void unhandled_exception() { std::abort(); }
	};

	explicit Gorev(std::coroutine_handle<promise_type> h) : h(h) {}
	Gorev(Gorev &&o) noexcept : h(std::exchange(o.h, nullptr)) {}
	Gorev(const Gorev &) = delete;
	~Gorev() {
		if (!h) return;
		if (h.done()) h.destroy();
		else h.promise().sahibsiz = true;
	}
	bool await_ready() const noexcept { return h.done(); }
	void await_suspend(std::coroutine_handle<> d) noexcept { h.promise().davam = d; }
	void await_resume() noexcept {}

private:
	std::coroutine_handle<promise_type> h;
};

struct SiqnalGozle {
	Object *menbe;
	StringName ad;
	Object *sahib;
	bool await_ready() const noexcept { return false; }
	void await_suspend(std::coroutine_handle<> h) { menbe->connect(ad, lam(sahib, [h]() { h.resume(); }), Object::CONNECT_ONE_SHOT); }
	void await_resume() noexcept {}
};
inline SiqnalGozle siqnal(Object *menbe, const StringName &ad, Object *sahib) { return SiqnalGozle{ menbe, ad, sahib }; }
inline SiqnalGozle fizika_kadri(Node *n) { return siqnal(n->get_tree(), SN("physics_frame"), n); }
inline SiqnalGozle cizgi_kadri(Node *n) { return siqnal(n->get_tree(), SN("process_frame"), n); }
SiqnalGozle cizilenden_sonra(Node *n);

// ---------- ömür boyu keşlər ----------
/// Kitabxana bağlananda (mühərrik hələ işləyərkən) boşaldılacaq keşlər
void kesi_qeyd_et(std::function<void()> bosalt);
void kesleri_bosalt();
/// Mühərrik obyekti saxlayan statik keş: ilk istifadədə yaranır, kitabxana bağlananda silinir
template <class T, class Etiket> T &kes() {
	static T *t = nullptr;
	if (!t) {
		t = new T();
		kesi_qeyd_et([]() { delete t; t = nullptr; });
	}
	return *t;
}
