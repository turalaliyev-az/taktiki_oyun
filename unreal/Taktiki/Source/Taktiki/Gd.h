#pragma once
// Godot versiyasının riyaziyyatı (sağ sistem, y yuxarı, -z ön, metr). Poza, tutuş və skelet hesabı
// Godot layihəsindən olduğu kimi gətirilib; nəticə ən sonda Unreal fəzasına (sol sistem, z yuxarı, sm) çevrilir.
#include "Umumi.h"

#include "Components/SceneComponent.h"
#include "ReferenceSkeleton.h"

#include <array>
#include <cmath>
#include <functional>
#include <vector>

namespace gd {
inline constexpr double PI_ = 3.14159265358979323846, TAU = 2 * PI_;
inline double absf(double x) { return std::fabs(x); }
inline double signf(double x) { return x > 0 ? 1.0 : (x < 0 ? -1.0 : 0.0); }
inline double minf(double a, double b) { return a < b ? a : b; }
inline double maxf(double a, double b) { return a > b ? a : b; }
inline double clampf(double x, double a, double b) { return x < a ? a : (x > b ? b : x); }
inline double lerpf(double a, double b, double t) { return a + (b - a) * t; }
inline double fposmod(double a, double b) { double r = std::fmod(a, b); if ((r < 0) != (b < 0) && r != 0) r += b; return r + 0.0; }
inline double wrapf(double x, double a, double b) { return a + fposmod(x - a, b - a); }
inline double smoothstep(double a, double b, double x) {
	if (a == b) return x <= a ? 0.0 : 1.0;
	const double s = clampf((x - a) / (b - a), 0, 1);
	return s * s * (3.0 - 2.0 * s);
}
inline double move_toward(double a, double b, double d) { return absf(b - a) <= d ? b : a + signf(b - a) * d; }
inline double angle_difference(double a, double b) { const double f = std::fmod(b - a, TAU); return std::fmod(2.0 * f, TAU) - f; }
inline double lerp_angle(double a, double b, double t) { return a + angle_difference(a, b) * t; }
inline double rotate_toward(double a, double b, double d) {
	const double f = angle_difference(a, b), m = absf(f);
	return a + clampf(d, m - PI_, m) * (f >= 0 ? 1.0 : -1.0);
}
inline double randf() { return FMath::FRand(); }
inline double randf_range(double a, double b) { return Ixtiyari(a, b); }
inline double randfn(double o, double s) { return Qauss(o, s); }

struct Vector2 {
	double x = 0, y = 0;
	Vector2 operator+(const Vector2 &b) const { return { x + b.x, y + b.y }; }
	Vector2 operator-(const Vector2 &b) const { return { x - b.x, y - b.y }; }
	Vector2 operator*(double k) const { return { x * k, y * k }; }
	Vector2 operator/(double k) const { return { x / k, y / k }; }
	Vector2 operator-() const { return { -x, -y }; }
	Vector2 &operator+=(const Vector2 &b) { return *this = *this + b; }
	double length_squared() const { return x * x + y * y; }
	double length() const { return std::sqrt(x * x + y * y); }
	Vector2 lerp(const Vector2 &b, double t) const { return *this + (b - *this) * t; }
	Vector2 limit_length(double m = 1) const { const double l = length(); return l > m ? *this * (m / l) : *this; }
};
struct Vector3 {
	double x = 0, y = 0, z = 0;
	Vector3 operator+(const Vector3 &b) const { return { x + b.x, y + b.y, z + b.z }; }
	Vector3 operator-(const Vector3 &b) const { return { x - b.x, y - b.y, z - b.z }; }
	Vector3 operator*(double k) const { return { x * k, y * k, z * k }; }
	Vector3 operator/(double k) const { return { x / k, y / k, z / k }; }
	Vector3 operator-() const { return { -x, -y, -z }; }
	Vector3 &operator+=(const Vector3 &b) { return *this = *this + b; }
	Vector3 &operator-=(const Vector3 &b) { return *this = *this - b; }
	Vector3 &operator*=(double k) { return *this = *this * k; }
	bool operator!=(const Vector3 &b) const { return x != b.x || y != b.y || z != b.z; }
	double dot(const Vector3 &b) const { return x * b.x + y * b.y + z * b.z; }
	Vector3 cross(const Vector3 &b) const { return { y * b.z - z * b.y, z * b.x - x * b.z, x * b.y - y * b.x }; }
	double length_squared() const { return dot(*this); }
	double length() const { return std::sqrt(dot(*this)); }
	double distance_to(const Vector3 &b) const { return (*this - b).length(); }
	Vector3 normalized() const { const double l = length(); return l > 0 ? *this / l : Vector3(); }
	Vector3 lerp(const Vector3 &b, double t) const { return *this + (b - *this) * t; }
};
inline Vector3 operator*(double k, const Vector3 &v) { return v * k; }
inline Vector3 V(double x, double y, double z) { return { x, y, z }; }
inline Vector2 V2(double x, double y) { return { x, y }; }
inline const Vector3 V_UST{ 0, 1, 0 }, V_ALT{ 0, -1, 0 }, V_SAG{ 1, 0, 0 }, V_ON{ 0, 0, -1 }, V_ARXA{ 0, 0, 1 };

struct Quaternion {
	double x = 0, y = 0, z = 0, w = 1;
	Quaternion() = default;
	Quaternion(double X, double Y, double Z, double W) : x(X), y(Y), z(Z), w(W) {}
	Quaternion(const Vector3 &ox, double a) { const double s = std::sin(a * .5); x = ox.x * s; y = ox.y * s; z = ox.z * s; w = std::cos(a * .5); }
	Quaternion operator*(const Quaternion &b) const {
		return { w * b.x + x * b.w + y * b.z - z * b.y, w * b.y + y * b.w + z * b.x - x * b.z, w * b.z + z * b.w + x * b.y - y * b.x, w * b.w - x * b.x - y * b.y - z * b.z };
	}
	double dot(const Quaternion &b) const { return x * b.x + y * b.y + z * b.z + w * b.w; }
	Quaternion inverse() const { return { -x, -y, -z, w }; }
	Quaternion normalized() const { const double l = std::sqrt(dot(*this)); return { x / l, y / l, z / l, w / l }; }
	Quaternion slerp(const Quaternion &b0, double t) const {
		Quaternion b = b0;
		double c = dot(b);
		if (c < 0) { b = { -b.x, -b.y, -b.z, -b.w }; c = -c; }
		double k0 = 1 - t, k1 = t;
		if (c < .9995) { const double o = std::acos(c), s = std::sin(o); k0 = std::sin((1 - t) * o) / s; k1 = std::sin(t * o) / s; }
		return Quaternion(x * k0 + b.x * k1, y * k0 + b.y * k1, z * k0 + b.z * k1, w * k0 + b.w * k1).normalized();
	}
};

/// Ortonormal baza: c[i] = i-ci sütun
struct Basis {
	Vector3 c[3] = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } };
	Basis() = default;
	Basis(const Vector3 &x, const Vector3 &y, const Vector3 &z) : c{ x, y, z } {}
	Basis(const Quaternion &q) {
		const double x = q.x, y = q.y, z = q.z, w = q.w;
		c[0] = { 1 - 2 * (y * y + z * z), 2 * (x * y + w * z), 2 * (x * z - w * y) };
		c[1] = { 2 * (x * y - w * z), 1 - 2 * (x * x + z * z), 2 * (y * z + w * x) };
		c[2] = { 2 * (x * z + w * y), 2 * (y * z - w * x), 1 - 2 * (x * x + y * y) };
	}
	Basis(const Vector3 &ox, double a) : Basis(Quaternion(ox, a)) {}
	Vector3 operator*(const Vector3 &v) const { return c[0] * v.x + c[1] * v.y + c[2] * v.z; }
	Basis operator*(const Basis &b) const { return { *this * b.c[0], *this * b.c[1], *this * b.c[2] }; }
	Basis transposed() const { return { { c[0].x, c[1].x, c[2].x }, { c[0].y, c[1].y, c[2].y }, { c[0].z, c[1].z, c[2].z } }; }
	Basis inverse() const { return transposed(); }
	Basis orthonormalized() const {
		const Vector3 x = c[0].normalized(), y = (c[1] - x * x.dot(c[1])).normalized();
		return { x, y, x.cross(y) };
	}
	Quaternion get_rotation_quaternion() const {
		const double m00 = c[0].x, m11 = c[1].y, m22 = c[2].z, t = m00 + m11 + m22;
		Quaternion q;
		if (t > 0) {
			const double s = std::sqrt(t + 1) * 2;
			q = { (c[1].z - c[2].y) / s, (c[2].x - c[0].z) / s, (c[0].y - c[1].x) / s, .25 * s };
		} else if (m00 > m11 && m00 > m22) {
			const double s = std::sqrt(1 + m00 - m11 - m22) * 2;
			q = { .25 * s, (c[1].x + c[0].y) / s, (c[2].x + c[0].z) / s, (c[1].z - c[2].y) / s };
		} else if (m11 > m22) {
			const double s = std::sqrt(1 + m11 - m00 - m22) * 2;
			q = { (c[1].x + c[0].y) / s, .25 * s, (c[2].y + c[1].z) / s, (c[2].x - c[0].z) / s };
		} else {
			const double s = std::sqrt(1 + m22 - m00 - m11) * 2;
			q = { (c[2].x + c[0].z) / s, (c[2].y + c[1].z) / s, .25 * s, (c[0].y - c[1].x) / s };
		}
		return q.normalized();
	}
	Basis slerp(const Basis &b, double t) const { return Basis(get_rotation_quaternion().slerp(b.get_rotation_quaternion(), t)); }
	/// YXZ ardıcıllığı
	static Basis from_euler(const Vector3 &r) { return Basis(V_UST, r.y) * Basis(V_SAG, r.x) * Basis(V_ARXA, r.z); }
};
inline Vector3 sutun(const Basis &b, int i) { return b.c[i]; }

struct Transform3D {
	Basis basis;
	Vector3 origin;
	Transform3D() = default;
	Transform3D(const Basis &b, const Vector3 &o) : basis(b), origin(o) {}
	Vector3 operator*(const Vector3 &v) const { return basis * v + origin; }
	Transform3D operator*(const Transform3D &t) const { return { basis * t.basis, *this * t.origin }; }
	Transform3D affine_inverse() const { const Basis i = basis.transposed(); return { i, -(i * origin) }; }
};

// ---------- Unreal ilə çevirmə ----------
inline FVector UeP(const Vector3 &v) { return FVector(v.x, v.z, v.y) * METR; }           ///< dünya / skelet nöqtəsi
inline FVector UeY(const Vector3 &v) { return FVector(v.x, v.z, v.y); }                  ///< istiqamət
inline Vector3 GdP(const FVector &v) { return V(v.X, v.Z, v.Y) / METR; }
inline Vector3 GdY(const FVector &v) { return V(v.X, v.Z, v.Y); }
inline FQuat UeQ(const Quaternion &q) { return FQuat(-q.x, -q.z, -q.y, q.w); }
inline Quaternion GdQ(const FQuat &q) { return Quaternion(-q.X, -q.Z, -q.Y, q.W); }
/// Hər iki tərəfi (x, z, y) ilə çevrilən fəza
inline FTransform UeT(const Transform3D &t) { return FTransform(UeQ(t.basis.get_rotation_quaternion()), UeP(t.origin)); }
inline Transform3D GdT(const FTransform &t) { return Transform3D(Basis(GdQ(t.GetRotation())), GdP(t.GetLocation())); }
/// Personajın yerli fəzası (Godot: -z ön) -> aktorun yerli fəzası (Unreal: +x ön)
inline FVector UeOn(const Vector3 &v) { return FVector(-v.z, v.x, v.y); }
inline FTransform UeAktor(const Transform3D &t) {
	return FTransform(FMatrix(UeOn(t.basis.c[0]), UeOn(t.basis.c[2]), UeOn(t.basis.c[1]), UeOn(t.origin) * METR));
}
/// Aktorun dünya fırlanması (dərəcə) <-> Godot-un y bucağı (radian)
inline double GdYaw(double Dr) { return -FMath::DegreesToRadians(Dr) - PI_ * .5; }
inline double UeYaw(double Rd) { return FMath::RadiansToDegrees(-Rd - PI_ * .5); }

/// Skeletin cari pozası (yerli fırlanma və yerdəyişmə)
class Skeleton3D {
public:
	void qur(const FReferenceSkeleton &R) {
		const int n = R.GetRawBoneNum();
		rest.resize(n);
		val.resize(n);
		ad.resize(n);
		miqyas.resize(n);
		for (int i = 0; i < n; i++) {
			const FTransform &t = R.GetRawRefBonePose()[i];
			rest[i] = GdT(t);
			miqyas[i] = t.GetScale3D();
			val[i] = R.GetParentIndex(i);
			ad[i] = R.GetBoneName(i);
		}
		sakit();
	}
	void sakit() {
		q.resize(rest.size());
		p.resize(rest.size());
		for (size_t i = 0; i < rest.size(); i++) {
			q[i] = rest[i].basis.get_rotation_quaternion();
			p[i] = rest[i].origin;
		}
	}
	int get_bone_count() const { return int(rest.size()); }
	int find_bone(const FString &a) const {
		const FName n(*a), n2(*a.Replace(TEXT(" "), TEXT("-"))); // idxalda boşluq tire ilə əvəz olunur
		for (size_t i = 0; i < ad.size(); i++)
			if (ad[i] == n || ad[i] == n2) return int(i);
		return -1;
	}
	int get_bone_parent(int i) const { return val[i]; }
	const Transform3D &get_bone_rest(int i) const { return rest[i]; }
	Transform3D get_bone_global_rest(int i) const { return val[i] >= 0 ? get_bone_global_rest(val[i]) * rest[i] : rest[i]; }
	Transform3D get_bone_pose(int i) const { return Transform3D(Basis(q[i]), p[i]); }
	const Vector3 &get_bone_pose_position(int i) const { return p[i]; }
	const Quaternion &get_bone_pose_rotation(int i) const { return q[i]; }
	void set_bone_pose_rotation(int i, const Quaternion &x) { q[i] = x; }
	void set_bone_pose_position(int i, const Vector3 &x) { p[i] = x; }
	FName bone_name(int i) const { return ad[i]; }
	/// Unreal-ın yerli sümük pozası
	void ver(TArray<FTransform> &o) const {
		o.SetNum(int32(q.size()));
		for (size_t i = 0; i < q.size(); i++) o[int32(i)] = FTransform(UeQ(q[i]), UeP(p[i]), miqyas[i]);
	}

private:
	std::vector<Transform3D> rest;
	std::vector<int> val;
	std::vector<FName> ad;
	std::vector<FVector> miqyas;
	std::vector<Quaternion> q;
	std::vector<Vector3> p;
};

/// Silahın hərəkətli hissəsi
class MeshInstance3D {
public:
	TWeakObjectPtr<USceneComponent> c;
	void set_transform(const Transform3D &t) { if (c.IsValid()) c->SetRelativeTransform(UeT(t)); }
	void set_visible(bool b) { if (c.IsValid()) c->SetVisibility(b); }
};
} // namespace gd
