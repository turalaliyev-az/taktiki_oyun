#pragma once
#include "umumi.h"

#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/classes/random_number_generator.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/standard_material3d.hpp>
#include <godot_cpp/classes/texture2d.hpp>

/// Nöqtədən nöqtəyə tir: a, b, qalınlıq
struct Tir { Vector3 a, b; double q; };

/// Görünən mühit: PBR materiallar, HDRI göy, ot, küknar, kol, qaya, qum kisələri. Şəkillər Poly Haven (CC0).
class Muhit : public Node3D {
	GDCLASS(Muhit, Node3D)

public:
	using Param = std::initializer_list<std::pair<const char *, Variant>>;

	static Ref<Texture2D> sek(const String &ad);
	/// metr: teksturanın bir təkrarının ölçüsü, met: metallıq
	static Ref<StandardMaterial3D> pbr(const char *ad, double metr, const Color &reng = R(1, 1, 1), double met = 0, double normal = 1);
	static Ref<ShaderMaterial> seyder(const char *ad, Param p = {});
	/// glb-dən tək mesh
	static Ref<Mesh> modelden(const String &ad);
	/// Gövdə + pillələrlə düzülmüş budaq kartları. Budaq şəkli real küknarın yuxarıdan görünüşüdür.
	static Ref<ArrayMesh> kuknar(int toxum, double hund, double en, bool sade = false);
	/// Eyni mesh-in çoxlu nüsxəsi, hissələrə bölünmüş (görünməyən hissə çəkilmir)
	static void sep(Node3D *v, const Ref<Mesh> &mesh, const Ref<Material> &mat, const std::vector<Transform3D> &trs, double parca, double uzaq = 0, bool kolge = true, double basla = 0);
	/// Yumşaq qum kisəsi forması
	static Ref<ArrayMesh> kise(const Vector3 &s);
	/// Tirlər (qəfəs dirək, dayaq, nərdivan) bir mesh-də
	static Ref<ArrayMesh> tirler(const std::vector<Tir> &s);
	/// Kamera ilə gedən ot toru, hündürlük şeyderdə hesablanır
	void ot_qur(const Ref<Texture2D> &xer, const Ref<Texture2D> &kuy);
	void _process(double dt) override;

protected:
	static void _bind_methods() {}

private:
	struct Xana { MultiMeshInstance3D *n; int i, j; };
	struct Qat { double T; Ref<MultiMesh> mms[3]; std::vector<Xana> d; Vector2i son; };
	std::vector<Qat> qatlar;
	void qat(const Ref<RandomNumberGenerator> &r, const Ref<Mesh> &mesh, const Ref<Material> &mat, double T, int nr, double six);
};

/// Hazır massivlərdən mesh
struct MeshQur {
	PackedVector3Array v, n;
	PackedVector2Array uv, uv2;
	PackedColorArray c;
	PackedInt32Array ix;
	void ucbucaq(int a, int b, int d) { ix.push_back(a); ix.push_back(b); ix.push_back(d); }
	void elave_et(const Ref<ArrayMesh> &m) const;
	Ref<ArrayMesh> mesh() const;
};
