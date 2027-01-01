#pragma once
#include "umumi.h"

#include <godot_cpp/classes/audio_stream_player3d.hpp>
#include <godot_cpp/classes/decal.hpp>
#include <godot_cpp/classes/gpu_particles3d.hpp>
#include <godot_cpp/classes/omni_light3d.hpp>
#include <godot_cpp/classes/particle_process_material.hpp>
#include <godot_cpp/classes/shader_material.hpp>

class Esas;

/// Partlayış, yanğın və tüstü. Şəkillər 3B maye simulyasiyasından bişirilib, işıq hər tərəfdən ayrıca hesablanır:
/// tüstü günəşdən, ay işığından, lampadan və öz alovundan işıqlanır, kölgə tərəfi tünd qalır.
class Tustu : public Node3D {
	GDCLASS(Tustu, Node3D)

public:
	Esas *oyun = nullptr;

	/// Bir növ hissəcik topası
	struct Topa {
		const char *sekil;     ///< partlayis, torpaq, bulud, yanma
		int say = 1;
		double omur = 1, olcu = 1;
		Color reng = R(1, 1, 1);
		double v0 = 0, v1 = 0, yayilma = 0, sonme = 0, cazibe = 0, kulek = 0;
		double boyume0 = 1, boyume1 = 1; ///< ömrün əvvəlində və sonunda ölçü
		double isti = 0, gedis = 1, dovr = 0, yumsaq = .6;
		double radius = 0;     ///< çıxma sahəsi
		double qabaq = 0;      ///< kameraya tərəf çəkilir (cismin içində qalmasın)
		bool dik = false, davam = false, halqa = false;
		double itme = .55;     ///< ömrün hansı hissəsindən sonra seyrəlir
	};
	static Ref<ShaderMaterial> material(const char *sekil, double isti = 0, bool dik = false, double gedis = 1, double dovr = 0, double yumsaq = .6, double qabaq = 0);
	static GPUParticles3D *topa(Node *valideyn, const Topa &t);

	/// tnt: kq. Od kürəsi, torpaq sütunu, yer boyu toz halqası, uzun qalan tüstü, qəlpə qığılcımı, zərbə dalğası, his ləkəsi
	void partlayis(const Vector3 &p, double tnt);
	/// Davamlı yanğın: alov, qara tüstü sütunu, titrəyən işıq, səs
	void yandir(const Vector3 &p, double olcu, double san);
	/// Tüstü qumbarası: 40 s tüstü buraxır, hər iki tərəfin görməsini bağlayır
	void perde(Node3D *menbe);
	/// Teksturaları əvvəlcədən oxuyur ki, ilk partlayış ilişməsin
	static void hazirla();
	/// a-dan b-yə baxanda tüstüdən keçən işıq payı (1: açıqdır). Süni intellektin görməsi buna baxır
	double kecirilme(const Vector3 &a, const Vector3 &b) const;
	/// His ləkəsi
	void his(const Vector3 &p, double en);

	void _process(double dt) override;

protected:
	static void _bind_methods() {}

private:
	struct Yanan { Node3D *kok; OmniLight3D *isiq; std::vector<GPUParticles3D *> p; AudioStreamPlayer3D *ses; double qalan, guc, faz; };
	struct Parilti { OmniLight3D *isiq; double u, T, guc; };
	/// Görməni bağlayan tüstü kürəsi: radius r0-dan r1-ə T saniyədə böyüyür, omur bitəndə seyrəlir
	struct Bulud { Vector3 p, v; double r0, r1, T, omur, six, yas = 0; };
	std::vector<Yanan> yananlar;
	std::vector<Parilti> pariltilar;
	std::vector<Bulud> buludlar;
	std::vector<Decal *> hisler;
	size_t hi = 0;
	double t = 0;
};
