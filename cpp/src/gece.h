#pragma once
#include "canli.h"

#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/spot_light3d.hpp>

class Esas;
class Esger;

/// Gecə döyüşünün vasitələri: gecə görmə cihazı (GGC), istilik kamerası, silahdakı infraqırmızı lazer və işıqlandırıcı,
/// düşmənin cihazlı əsgərləri və işıqlandırıcı raketi. Cihazın ekrandakı görüntüsü EkranFx-dədir.
class Gece : public Node3D {
	GDCLASS(Gece, Node3D)

public:
	enum Cihaz { GOZ, GGC, ISTILIK };         ///< ekran.gdshader-dəki `cihaz` ilə eyni sıra
	enum Iq { SONUK, LAZER, LAZER_ISIQ };     ///< silahdakı infraqırmızı blok
	static constexpr double ISTI_GUC = 20.0;  ///< istilik görüntüsündə hər yerə bərabər düşən işıq: lampa və ay itir
	static constexpr double ISTI_E = .55 / ISTI_GUC; ///< istilik görüntüsünün ekspozisiyası

	Esas *oyun = nullptr;
	int iq = LAZER;

	static Gece *yarat(Esas *oyun);
	/// Əməliyyat başlayanda: gecədirsə cihazlar paylanır, oyunçununku taxılır
	void tetbiq();
	void iq_deyis();
	/// Düşmənin bu əsgərində gecə görmə cihazı var
	bool cihazli(const Canli *c) const { return cihazlilar.has(const_cast<Canli *>(c)->id()); }
	/// Oyunçunun infraqırmızı işığı yanır: cihazı olan düşmən onu görür (0..1)
	double iq_izi(const Canli *c) const;
	/// İşıqlandırıcı raketin yerdəki işığı (0..1)
	double raket_isigi(const Vector3 &p) const;
	void raket_at(const Vector3 &hardan, const Vector3 &hedef);
	int raket_sayi() const { return int(raketler.size()); }
	String veziyyet() const; ///< göstəricilər üçün qısa mətn

	void _process(double dt) override;

protected:
	static void _bind_methods() {}

private:
	struct Sua_ { MeshInstance3D *xett = nullptr, *nokte = nullptr; };
	struct Raket { Vector3 p, v; double t = 0; SpotLight3D *isiq = nullptr; MeshInstance3D *alov = nullptr; };
	struct Kohne { int fon = 0, muhit = 0, ton = 0; double guc = 1, doyma = 1, kontrast = 1; Color reng; bool hecm = false, duman = false, parilti = false; };

	HashMap<uint64_t, bool> cihazlilar;
	std::vector<Sua_> sualar;       ///< 0: oyunçu, qalanları dəstə və cihazlı düşmən
	std::vector<Raket> raketler;
	SpotLight3D *isiqlandirici = nullptr;
	Ref<ShaderMaterial> isti_m;
	Kohne kohne;
	bool istilik_var = false, xeberdar = false;
	double raket_t = 6, isti_t = 0, t = 0;
	int raket_say = 4;
	HashMap<uint64_t, double> olum_t; ///< həlak olanın soyuması

	bool iq_silahi() const;
	void cihaz_tax(Esger *e);
	void istilik(bool x);
	void istileri_yenile();
	void suani_qoy(size_t i, const Vector3 &a, const Vector3 &yon, const TypedArray<RID> &xaric);
	void sualari_yenile();
	void raketleri_yenile(double dt);
};
