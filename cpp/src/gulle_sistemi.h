#pragma once
#include "canli.h"
#include "maneler.h"

#include <godot_cpp/classes/area3d.hpp>
#include <godot_cpp/classes/decal.hpp>
#include <godot_cpp/classes/gpu_particles3d.hpp>
#include <godot_cpp/classes/omni_light3d.hpp>
#include <godot_cpp/classes/particle_process_material.hpp>
#include <godot_cpp/classes/rigid_body3d.hpp>
#include <godot_cpp/classes/standard_material3d.hpp>

class Esas;

/// Uçuşda olan güllə və ya qəlpə
struct Gulle {
	Vector3 p, v;
	GulleFiz d;
	double bc = 0; ///< ballistik əmsal, kq/m²
	Eyri eyri = Eyri::G7;
	uint64_t sahib = 0; ///< atanın kimliyi (canli_tap)
	Vector3 bas;        ///< atıldığı yer
	double yas = 0;
	bool izli = false;
	TypedArray<RID> xaric; ///< artıq keçdiyi və ya toxunmayacağı cisimlər
	bool cat = false;      ///< qəlpə
};

/// Uçuşda olan hər güllə ayrıca cisimdir: hava müqaviməti, düşmə, külək, deşmə, rikoşet, anatomik yara.
class GulleSistemi : public Node3D {
	GDCLASS(GulleSistemi, Node3D)

public:
	static constexpr const char *FX = "res://tekstur/fx/";
	struct Stat {
		int atis = 0, deyen = 0;
		double uzaq = 0;
		HashMap<String, int> orqan;
		int desme = 0, rikoset = 0;
	};

	Esas *oyun = nullptr;
	std::vector<Gulle> g;
	Stat stat;
	std::vector<Decal *> desik;
	size_t di = 0;
	/// Canlıya dəyəndə: atan (nullptr ola bilər), dəyilən, məsafə
	std::function<void(Canli *, Canli *, double)> deydi;

	void at(const Vector3 &p, const Vector3 &v, const String &patron, Canli *sahib, bool izli = false);
	/// Mərmi qəlpəsi: real qəlpə kimi uçur
	void qelpe(const Vector3 &p, const Vector3 &v, double kutle);
	/// Zərbə yeri: toz, qırıq, palçıq fontanı, qan
	void toz_at(const Vector3 &p, const Vector3 &n, Mat mat, double olcu = 1.0);
	void qigilcim(const Vector3 &p, const Vector3 &n);
	/// Partlayışdan sıçrayan torpaq və közərən qırıqlar. W: TNT^(1/3)
	void qelpe_seli(const Vector3 &p, double W);
	void agiz_alovu(const Vector3 &p, const Vector3 &yon, double olcu = 1.0);
	void gilz_at(const Vector3 &p, const Vector3 &v, const String &patron, const Basis &b = Basis());
	/// Boş daraq əldən yerə düşür
	void bos_daraq(Node3D *m, const Vector3 &v);

	void _ready() override;
	void _process(double dt) override;
	void _physics_process(double dt) override;

protected:
	static void _bind_methods() {}

private:
	template <class T> struct Hovuz {
		std::vector<T *> d;
		size_t i = 0;
		T *al() { T *x = d[i]; i = (i + 1) % d.size(); return x; }
	};
	Hovuz<GPUParticles3D> toz, qir, qig, qan; ///< toz buludu, qırıqlar, qığılcım, qan dumanı
	Hovuz<GPUParticles3D> sel_t, sel_q; ///< partlayış: torpaq kəltənləri, közlər
	Hovuz<Decal> qan_d;
	std::vector<MeshInstance3D *> iz;
	OmniLight3D *alov = nullptr;
	std::vector<Node3D *> alovlar;
	std::vector<int> al_t;
	std::vector<GPUParticles3D *> tustu;
	size_t ali = 0;
	Hovuz<RigidBody3D> gilzler;
	std::vector<bool> gilz_ses;

	Decal *decal(double uz);
	GPUParticles3D *zerre(const char *tx, int say, double omur, double kv, bool agir, double part);
	void effektler();
	bool ucur(Gulle &b, const Vector3 &p1, const Vector3 &v1);
	Vector3 cixis(Object *kat, const Vector3 &p, const Vector3 &yon, double maks);
	bool bedene(Gulle &b, Area3D *z, const Vector3 &p, const Vector3 &yon);
	void izi(const Vector3 &p, const Vector3 &n, Mat mat, double cap);
	void qoy(Decal *d, const Vector3 &p, const Vector3 &n, double o);
	void qan_izi(const Vector3 &p, const Vector3 &yon);
};
