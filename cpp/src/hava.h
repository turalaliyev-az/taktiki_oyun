#pragma once
#include "canli.h"

#include <godot_cpp/classes/camera_attributes_practical.hpp>
#include <godot_cpp/classes/directional_light3d.hpp>
#include <godot_cpp/classes/environment.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/classes/spot_light3d.hpp>
#include <godot_cpp/classes/standard_material3d.hpp>

class Esas;
class Esger;

/// Bazanın lampası: güllə və ya yaxın partlayış söndürür, yandığı yer gecə düşmən üçün işıqlıdır.
class Lampa : public Node3D {
	GDCLASS(Lampa, Node3D)

public:
	Esas *oyun = nullptr;
	SpotLight3D *isiq = nullptr;
	bool yanir = false, sag = true;

	/// p: lampanın yeri, yon: işığın istiqaməti, direk: altında dəmir dirək var
	static Lampa *yarat(Esas *oyun, const Vector3 &p, const Vector3 &yon, double uzaq, double bucaq, const Color &c, bool direk);
	void yandir(double guc);
	void vuruldu();

protected:
	static void _bind_methods() {}

private:
	Ref<StandardMaterial3D> suse;
	void sondur();
};

/// Günün vaxtı və hava: göy, günəş və ya ay, duman, yağış, bazanın lampaları, düşmən fənərləri.
/// Görünüşlə yanaşı düşmənin görmə və eşitmə məsafəsini də dəyişir.
class Hava : public Node3D {
	GDCLASS(Hava, Node3D)

public:
	enum Nov { GUNDUZ, SEHER, QURUB, YAGIS, GECE, SAY };
	struct Hal {
		String ad, tesvir;
		const char *sema;
		double sema_u, azimut, hund;  ///< günəşin şəkildəki yeri (0..1), dünyadakı azimutu və hündürlüyü (dərəcə)
		Color gunes;
		double gunes_e, silah_e, yumsaq; ///< günəşin gücü, birinci şəxs silahında gücü, bucaq ölçüsü
		double sema_e, muhit_e;       ///< göyün və ondan gələn işığın gücü
		Color duman;
		double duman_six, hecm;       ///< uzaq duman, işıq şüaları görünən həcmli duman
		double parlaqliq, orta;       ///< ekspozisiya, açıq yerin orta parlaqlığı (gözün uyğunlaşması üçün)
		double doyma, kontrast;
		double gorus;                 ///< meteoroloji görünüş məsafəsi, m (Koşmider)
		double isiq;                  ///< gözün seçmə qabiliyyəti: gündüz 1
		double ses;                   ///< səsin eşidilmə məsafəsinə vurulur
		double yagis, temperatur;
		bool lampa;
	};
	static const Hal &NOV(int i);

	Esas *oyun = nullptr;
	int nov = GUNDUZ;
	Vector3 gunes;                    ///< günəşə (gecə aya) tərəf istiqamət
	std::vector<Lampa *> lampalar;
	Ref<CameraAttributesPractical> goz; ///< gözün uyğunlaşması və fokus

	static Hava *yarat(Esas *oyun);
	const Hal &hal() const { return NOV(nov); }
	/// Əməliyyat başlayanda çağırılır
	void tetbiq(int nov);
	/// Məsafə, duman, qaranlıq və işıqlanmaya görə seçilmə sürətinə vurulan əmsal
	/// bax: baxan (dəstədə hamının, düşməndə bir neçə nəfərin gecə görmə cihazı var)
	double gorunme(const Canli *bax, const Vector3 &goz, Canli *hedef, double m) const;
	/// Lampa və fənərlərdən düşən işıq (0..1)
	double isiqlanma(const Vector3 &p) const;
	/// Atəşin alovu gecə atanı bir anlıq göstərir
	void atis(const Canli *s);
	/// Partlayış yaxındakı lampaları söndürür
	void partlayis(const Vector3 &p, double tnt);
	/// Dam dağılanda yağış içəri düşür
	void dam_yenile(const Rect2 &r);
	double lampa_payi() const; ///< yanan lampaların payı

	void _process(double dt) override;

protected:
	static void _bind_methods() {}

private:
	struct Fener { uint64_t kim; SpotLight3D *isiq; MeshInstance3D *suse; };
	std::vector<Fener> fenerler;
	std::vector<MultiMeshInstance3D *> damcilar;
	HashMap<uint64_t, double> atislar;
	Ref<Image> dam_i;
	Ref<ImageTexture> dam;
	double simsek_t = 0, parilti = 0, t = 0;

	void lampa_qur();
	void fener_qur();
	void yagis_qur();
	void simsek(double dt);
};
