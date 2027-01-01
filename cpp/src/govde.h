#pragma once
#include "canli.h"
#include "silah_model.h"
#include "skelet.h"
#include "tutus.h"

#include <godot_cpp/classes/area3d.hpp>
#include <godot_cpp/classes/joint3d.hpp>
#include <godot_cpp/classes/rigid_body3d.hpp>
#include <godot_cpp/classes/standard_material3d.hpp>

class Esas;
class YerSilah;

/// Hərəkət yazıları (motion capture)
enum Klip {
	K_YOX = -1,
	K_DUR, K_DUR2, K_DUR3, K_BAX, K_GOZLE, K_BAX2, K_ESEBI, K_DANIS, K_DANIS2, K_DINLE,
	K_YERI, K_QAC, K_QAC_TEZ, K_AXSA, K_COMEL_YERI, K_AT, K_SARIMA,
	K_SAY
};
enum Danis { SUSUR, DANISIR, DINLEYIR };

/// Real insan modeli (22 hərəkətli sümük + barmaqlar), motion-capture yeriş, silahı iki əllə tutma, zərbə zonaları və ölümdə fiziki reqdoll.
/// Model Microsoft Rocketbox (MIT) kitabxanasındandır, zonalar və orqanlar sümüklərə bağlıdır.
class Govde : public Node3D {
	GDCLASS(Govde, Node3D)

public:
	/// Skelet fəzası (üz +z) ilə oyun fəzası (üz -z) arasında dönmə
	static const Basis R180;

	Canli *canli = nullptr; ///< dəstə ekranındakı modellərdə nullptr
	std::vector<RID> zona_rid;
	Area3D *zonalar[Zona::SAY] = {};
	Node3D *silah_n = nullptr;
	SilahHisse hisse;
	String silah;
	const Silah *S = nullptr;
	MeshInstance3D *mesh = nullptr;

	// sahibin verdiyi vəziyyət
	double durus = 0;            ///< 0 ayaq üstə, 1 çöməlmə, 2 uzanma
	double doldur_u = -1, surgu_u = -1;
	bool teslim = false;
	bool hazir = false;          ///< silah çiyində, lülə aşağı (döyüş gərginliyi)
	double baxilan = SONSUZ;     ///< başın baxdığı dünya bucağı (sonsuz: özü seçir)
	Danis danis = SUSUR;
	int yara_tut = Zona::YOX;    ///< əl ilə tutulan yara zonası

	// oxunan nəticələr
	Vector3 goz_y = V(0, 1.66, 0);
	double nk = 0;               ///< nişan duruşunun çəkisi
	double by = 0;               ///< başın gövdəyə nisbətən bucağı
	double rd_t = 0;             ///< reqdollun yaşı

	static Govde *yarat(Node3D *sahib, Canli *canli, Esas *oyun, bool dost, bool gorunen = true, const String &silah = String(), int model = 0);
	static Ref<StandardMaterial3D> reng(const String &ad, const Color &c, double kobud = .95);
	/// Əsgər modelinin hissəsi: m01_body + d/e
	static Ref<StandardMaterial3D> parca(const String &ad, const String &forma);

	void silah_ver(const String &ad);
	YerSilah *silah_at(const Vector3 &v = Vector3());
	/// suret: m/s, meyl: nişan bucağı (rad), nisan: silah çiyində və hədəfdə
	void poza(double suret, double meyl, bool nisan, double dt);
	void tek_hereket(Klip k, double guc = 1.0, bool tam = false);
	bool tek_var() const { return tek.ad != K_YOX; }

	/// Zərbə: əzələnin sarsılması. Güllənin impulsu kiçikdir (3-8 N·s), bədəni əsasən ağrı refleksi tərpədir.
	void vurulma(const Vector3 &yon, double guc, int zona = SINE);
	/// Yanından güllə keçdi
	void diksin(double x);
	void atis();
	double lule_yaw() const { return get_global_rotation().y + ny; }

	/// Hissələr oynaqlarla bağlı ayrı kütlələrdir: diz və dirsək yalnız bir istiqamətdə bükülür.
	/// tonus: əzələ tonusunun qaldığı saniyələr (baş zədəsində 0: dərhal boşalır), muv: yaralı yıxılır, sonra özünə gəlir
	void reqdoll(const Vector3 &suret, const Vector3 &impuls, int zona, const Vector3 &nokte, double tonus = .45, bool muv = false);
	/// Yaralı yıxılandan sonra: gövdənin yeri və istiqaməti (sahibi ora köçür), poza yumşaq keçidlə davam edir
	void reqdoll_bitir();
	bool sakitdir() const;
	bool cisim_var() const { return rd != RD_YOX; }      ///< reqdoll başlayıb (bitmiş də daxil)
	RigidBody3D *cisim_al(int z) const { return cisim[z]; } ///< hissənin fiziki cismi (yoxdursa nullptr)

	void _ready() override;
	void _process(double dt) override;
	void _physics_process(double dt) override;

protected:
	static void _bind_methods() {}

private:
	friend class Sinaq; ///< avtomatik sınaqlar
	struct Yazi { int n; double uz; int bas; std::vector<Quaternion> q; std::vector<Vector3> y; };
	struct Dayaq { bool var = false; Vector3 p, p0; double y = 0, y0 = 0, u = -1, q = 0, xeta = 0, T = .3; };
	struct Tek { Klip ad = K_YOX; double t = 0, uz = 0, guc = 1; bool tam = false; };
	struct Tonus { int z, v; Basis b; double guc; };
	enum { RD_YOX, RD_VAR, RD_BITDI };
	using Poza = std::array<Quaternion, S_SAY>;

	Node3D *sahib = nullptr;
	Esas *oyun = nullptr;
	Node3D *kok = nullptr;
	Skeleton3D *sk = nullptr;
	Skelet s;
	int bag_s[Zona::SAY] = {};          ///< zonanın sümüyü
	Transform3D bag_t[Zona::SAY];       ///< zonanın sümüyə nisbətən yeri
	bool gorunen = true;
	int model = 0;

	double hk = 0, qk = 0, dk = 0, mv = 0;                 // çəkilər 0..1
	double ny = 0, np = 0;                                 // silahın gövdəyə nisbətən bucağı
	double bp = 0, bax_t = 0, bax_y = 0, bax_p = 0;        // baş
	double donme = 0, hz = 0, faz = 0, nefes = 0;
	Vector2 hv0, meyl_i;                                   // ivmədən əyilmə
	Vector3 sb, sbv;                                       // zərbə yayı
	double co = 0, cov = 0, cekil = 0, tepme = 0;          // çanağın çökməsi, diksinmə, atış
	int gec = -1;
	double gecikme = 0;
	Dayaq ayaq[2];
	Klip idl = K_DUR, idl0 = K_YOX;
	double idl_t = 0, idl0_t = 0, idl_k = 1, idl_son = 5;
	Tek tek;
	Poza P, Q;
	Vector3 pp;

	int rd = RD_YOX;
	RigidBody3D *cisim[Zona::SAY] = {};
	std::vector<uint64_t> oynaqlar;
	std::vector<Tonus> ton;
	double ton_T = .4;
	bool muveqqeti = false;
	Transform3D kec_p, silah_el, sol_el;
	Poza kec_q;
	double kec_k = 0;

	void zonalari_qur();
	void zona_sil();
	const Yazi &yazi(Klip k);
	Vector3 yazi_oxu(const Yazi &k, double t, bool dovri, Poza &o) const;
	void qat(Klip k, double t, double w, bool dovri = true, bool ilk = false);
	void bosdur(double dt);
	double yer_y(const Vector3 &p) const;
	void dayaq(int k, const Vector3 &ist, double yaw, double dt);
	Transform3D kok_yeri(double uz) const;
	void silah_tut(const Transform3D &sf, const Basis &si, const Vector3 &goz, double na, double uz);
	void teslim_ol();
	void qarisdir(double dt, const Transform3D &sf);
	void cisimden();
	void oynaqlari_sil();
	void cisimleri_sil();
};
