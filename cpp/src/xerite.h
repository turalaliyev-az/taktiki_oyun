#pragma once
#include "maneler.h"
#include "muhit.h"
#include "sua.h"

#include <godot_cpp/classes/a_star_grid2d.hpp>
#include <godot_cpp/classes/directional_light3d.hpp>
#include <godot_cpp/classes/environment.hpp>
#include <godot_cpp/classes/fast_noise_lite.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/noise_texture2d.hpp>
#include <godot_cpp/classes/camera_attributes.hpp>
#include <godot_cpp/classes/static_body3d.hpp>
#include <godot_cpp/classes/world_environment.hpp>

/// Örtük mövqeyi: gizlənmə yeri, atəş üçün çıxılan nöqtə, növü
struct Movqe {
	enum Tip { YAN, UST, GOZLE, ACIQ };
	bool var = false;
	Vector3 yer, pik;
	Tip tip = YAN;
	explicit operator bool() const { return var; }
};

/// 1 km² sahil ərazisi, düşmən bazası, yol tapma şəbəkəsi və dağıla bilən divarlar.
class Xerite : public Node3D {
	GDCLASS(Xerite, Node3D)

public:
	static constexpr double YARIM = 512.0, ADD = 4.0, BAZA_Y = 16.0;
	static constexpr int SAY = 257;
	static inline const Vector2 BAZA = Vector2(0, -40);
	static inline const Vector3 GUNES = Vector3(-.374f, .745f, .552f); ///< göy şəklindəki günəşin istiqaməti (hündürlük 48°)
	/// Yol şəbəkəsi: baza ətrafı 0.5 m xanalar
	static constexpr double SX = -76.0, SZ = -108.0, XANA = .5;
	static constexpr int SEN = 304, SUZ = 272;

	/// Dağıla bilən parça. hedd: dağılma təzyiqi (kPa)
	struct Parca { StaticBody3D *b; double hedd; String qrup; Vector3 olcu; Mat mat; };
	struct Bina { int say = 0, dagilan = 0; std::vector<StaticBody3D *> dam; };
	struct Ortuk { Vector3 p; double en; };
	struct Masin { Vector3 p; Node3D *n; bool yanib = false; };

	std::vector<float> h;
	std::vector<Parca> parcalar;
	std::vector<Masin> masinlar;
	std::vector<Vector2> agaclar;
	std::vector<Vector3> qayalar;
	HashMap<Vector2i, std::vector<Ortuk>> ortuk_t; ///< 6 m-lik xana -> divar, konteyner, maneə kənarları, ağac və qayalar
	Ref<Texture2D> peyk;                           ///< üstdən şəkil (plan və xəritə ekranı üçün)
	Muhit *muhit = nullptr;
	DirectionalLight3D *gunes = nullptr;
	Ref<Environment> duman_muhit;
	std::function<void(const Rect2 &)> dam_dagildi; ///< bina damı uçanda (yağış içəri düşür)

	void qur();
	double y(double x, double z) const;
	Vector3 yerde(double x, double z, double ust = 0) const { return V(x, y(x, z) + ust, z); }
	Ref<Material> material(const String &ad) const { return materiallar[ad]; }

	/// Fiziki qutu. mat: güllə üçün material, gor: görünüş. hedd: dağılma təzyiqi (kPa), 0 = dağılmaz.
	StaticBody3D *qutu(const Vector3 &c, const Vector3 &s, Mat mat, const String &gor = String(), double hedd = 0, const String &qrup = String(), bool mane = true);
	/// Yalnız görünüş
	MeshInstance3D *gor(Node3D *v, const Vector3 &c, const Vector3 &s, const char *mat);

	// xidmətlər
	bool sebekede(const Vector3 &p) const { return p.x > SX && p.x < SX + SEN * XANA && p.z > SZ && p.z < SZ + SUZ * XANA; }
	bool bos(const Vector3 &p) const { return !sebekede(p) || !dolu(int((p.x - SX) / XANA), int((p.z - SZ) / XANA)); }
	std::vector<Vector3> yol(const Vector3 &a, const Vector3 &b);
	void ortukleri_tap();
	/// Təhlükəyə qarşı ən yaxşı mövqe. Şərt: çöməlib gizlənmək olur VƏ yana addımla və ya qalxmaqla atəş açmaq olur. f: nöqtənin əlavə xalı
	Movqe movqe(const Vector3 &kim, const Vector3 &teh, const Vector3 &merkez, double r, const std::function<double(const Vector3 &)> &f);
	Sua isin(const Vector3 &a, const Vector3 &b) const { return sua_at(get_world_3d(), a, b, 1); }
	bool gorunur(const Vector3 &a, const Vector3 &b) const { return !isin(a, b); }
	/// Göz üçün görünüş: ağac yarpağı və kol da bağlayır (güllə isə onların içindən keçir)
	bool gorus(const Vector3 &a, const Vector3 &b) const { return !sua_at(get_world_3d(), a, b, 1 | 16); }
	/// Partlayış təzyiqi ilə divarların dağılması -> dağılan parça sayı
	int dagit(const Vector3 &p, double tnt);
	/// Üstdən ortoqrafik "peyk" şəkli
	Gorev peyk_cek();
	/// Yanmış maşın: boya qaralır, brezent yox olur
	void yandir(Masin &m);
	/// Yağış: beton, dəmir və taxta tündləşir və parlayır
	void islat(double yas);
	void goz_qoy(const Ref<CameraAttributes> &g) { mhit->set_camera_attributes(g); }
	/// Ərazi hündürlüyünü bilən şeyder (yağış, sıçrama)
	Ref<ShaderMaterial> yagis_materiali(const char *ad) const { return Muhit::seyder(ad, { { "xer", xer_t }, { "kuy", kuy_t } }); }
	/// 10 rəqəmli hərbi koordinat (1 m dəqiqlik): kvadrat 38T KL, şimal = -z
	static String koordinat(const Vector3 &p);

protected:
	static void _bind_methods() {}

private:
	friend class Sinaq; ///< avtomatik sınaqlar
	enum Ox { OX_X, OX_Z };
	struct Bosluq { double bas, en, alt, ust; bool suse = false; };
	struct Bosluqlar { std::vector<Bosluq> n, s, w, e; };

	HashMap<String, Ref<StandardMaterial3D>> materiallar;
	HashMap<String, Bina> binalar;
	Ref<FastNoiseLite> kuy, mese_k;
	Ref<ImageTexture> xer_t, kuy_t;
	Ref<AStarGrid2D> astar;
	std::vector<uint8_t> doluluq; ///< astar-ın güzgüsü: tez-tez yoxlanır
	std::vector<Transform3D> kiseler;
	StaticBody3D *son_parca = nullptr;
	WorldEnvironment *mhit = nullptr;
	Ref<RandomNumberGenerator> rng;
	HashMap<Vector3i, StaticBody3D *> hc; ///< ağac formaları: 32 m-lik kvadratda bir cisim
	Ref<Shape3D> hf[3];
	std::vector<Ref<ShaderMaterial>> ym;

	bool dolu(int i, int j) const { return doluluq[size_t(j) * SEN + i]; }
	double hund_hesabla(double x, double z) const;
	void yer();
	void ufuq();
	void su();
	void isiq();
	Ref<ImageTexture> kuy_sekli() const;
	Ref<NoiseTexture2D> kuy_teksturu(double tezlik, bool normal = false, double gucu = 6.0) const;
	Ref<ShaderMaterial> yer_materiali(bool uzaq = false) const;
	void materiallari_qur();
	void xana(const Vector3 &c, const Vector3 &s, bool dolu);
	void divar(const Vector3 &p, double uz, double hun, double qal, Ox ox, Mat mat, const std::vector<Bosluq> &bosluq, double hedd, const String &qrup, const String &gor = String());
	void cerceve(StaticBody3D *p, double en, double alt, double ust, double qal, Ox ox, Mat mat);
	void bina(const String &ad, double x, double z, double en, double der, double hun, double qal, Mat mat, double hedd, const Bosluqlar &b, Mat dam_mat = Mat::BETON, double dam_qal = .16, const String &gor = String());
	void konteyner(double x, double z, Ox ox, const char *gor);
	void qum_kisesi(double x, double z, double uz, Ox ox, int sira = 5);
	MeshInstance3D *model(const String &ad, const Vector3 &p, double yaw, double b = 1.0);
	void esya(const String &ad, double x, double z, double yaw, Mat mat, double ust = 0, double b = 1.0);
	void masin(double x, double z, bool bx);
	void qulle(double x, double z);
	void baza();
	StaticBody3D *govde_cisim(const Vector3 &p, const Ref<Shape3D> &forma, Mat mat, int qat = 1);
	void sekil(bool yarpaq, const Vector3 &p, int forma, double b);
	void agaclari_ek();
	Ref<ShaderMaterial> yarpaq();
	Ref<ArrayMesh> agrengli(const Ref<Mesh> &m) const;
	Vector2i bos_xana(const Vector3 &p) const;
	bool xett_bos(const Vector3 &a, const Vector3 &b) const;
	void ortuk_qoy(const Vector3 &p, double en);
	void qiriq(const Parca &d, const Vector3 &p);
};
