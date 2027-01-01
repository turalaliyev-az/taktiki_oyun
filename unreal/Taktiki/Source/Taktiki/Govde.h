#pragma once
#include "Beden.h"
#include "Silah.h"
#include "Skelet.h"
#include "Tutus.h"

class USkeletalMesh;
class UAnimSequence;

namespace gd {
/// Hərəkət yazıları (motion capture)
enum Klip {
	K_YOX = -1,
	K_DUR, K_DUR2, K_DUR3, K_BAX, K_GOZLE, K_BAX2, K_ESEBI, K_DANIS, K_DANIS2, K_DINLE,
	K_YERI, K_QAC, K_QAC_TEZ, K_AXSA, K_COMEL_YERI, K_AT, K_SARIMA,
	K_SAY
};
enum Danis { SUSUR, DANISIR, DINLEYIR };

/// Bədənin pozası: motion-capture yeriş, silahı iki əllə tutma, zərbə reaksiyası.
/// Godot versiyasındakı `Govde::poza` hesabı; nəticə skeletin yerli pozası və silahın yeridir.
class TAKTIKI_API Govde {
public:
	/// Skelet fəzası (üz +z) ilə oyun fəzası (üz -z) arasında dönmə
	static const Basis R180;

	const Silah *S = nullptr;
	SilahHisse hisse;
	Skeleton3D iskelet;
	Skelet s;

	// sahibin verdiyi vəziyyət
	Transform3D dunya;           ///< ayaqların dünya yeri (Godot fəzası)
	Vector3 suret_v;             ///< dünya sürəti, m/s
	double hedef_yaw = 0;        ///< silahın istədiyi dünya bucağı
	double ayaq_saglam = 1;
	double uzaq = 0;             ///< kameradan məsafə, m
	std::function<double(const Vector3 &)> yer_y = [](const Vector3 &p) { return p.y; }; ///< ayağın altındakı səth (dünya y)
	double durus = 0;            ///< 0 ayaq üstə, 1 çöməlmə, 2 uzanma
	double doldur_u = -1, surgu_u = -1;
	bool boru_bos = false; ///< raket atılıb, boru boşdur
	bool hazir = false;          ///< silah çiyində, lülə aşağı (döyüş gərginliyi)
	double baxilan = INFINITY;   ///< başın baxdığı dünya bucağı (sonsuz: özü seçir)
	Danis danis = SUSUR;
	int yara_tut = Zona::YOX;    ///< əl ilə tutulan yara zonası

	// nəticələr
	Transform3D kok;             ///< skeletin personaja nisbətən yeri
	Transform3D silah_n;         ///< silahın personaja nisbətən yeri
	Vector3 goz_y{ 0, 1.66, 0 };
	double nk = 0, by = 0;       ///< nişan duruşunun çəkisi; başın gövdəyə nisbətən bucağı

	bool qur(USkeletalMesh *m);
	/// suret: m/s, meyl: nişan bucağı (rad), nisan: silah çiyində və hədəfdə
	void poza(double suret, double meyl, bool nisan, double dt);
	void tek_hereket(Klip k, double guc = 1.0, bool tam = false);
	bool tek_var() const { return tek.ad != K_YOX; }
	void vurulma(const Vector3 &yon, double guc, int zona = 2);
	void diksin(double x);
	void atis();
	double lule_yaw(double gyaw) const { return gyaw + ny; }
	Transform3D zona_yeri(int z) const { return kok * s.g[size_t(bag_s[z])] * bag_t[z]; }
	int zona_sumuk(int z) const { return bag_s[z]; }
	const Transform3D &zona_bag(int z) const { return bag_t[z]; }

private:
	struct Yazi { int n = 0; double uz = 0; int bas = 0; std::vector<Quaternion> q; std::vector<Vector3> y; };
	struct Dayaq { bool var = false; Vector3 p, p0; double y = 0, y0 = 0, u = -1, q = 0, xeta = 0, T = .3; };
	struct Tek { Klip ad = K_YOX; double t = 0, uz = 0, guc = 1; bool tam = false; };
	using Poza = std::array<Quaternion, S_SAY>;

	Skeleton3D *sk = nullptr;
	int bag_s[Zona::SAY] = {};
	Transform3D bag_t[Zona::SAY];
	double hk = 0, qk = 0, dk = 0, mv = 0;
	double ny = 0, np = 0;
	double bp = 0, bax_t = 0, bax_y = 0, bax_p = 0;
	double donme = 0, hz = 0, faz = 0, nefes = 0;
	Vector2 hv0, meyl_i;
	Vector3 sb, sbv;
	double co = 0, cov = 0, cekil = 0, tepme = 0;
	int gec = -1;
	double gecikme = 0;
	Dayaq ayaq[2];
	Klip idl = K_DUR, idl0 = K_YOX;
	double idl_t = 0, idl0_t = 0, idl_k = 1, idl_son = 5;
	Tek tek;
	Poza P, Q;
	Vector3 pp;
	Transform3D sol_el;

	const Yazi &yazi(Klip k);
	Vector3 yazi_oxu(const Yazi &k, double t, bool dovri, Poza &o) const;
	void qat(Klip k, double t, double w, bool dovri = true, bool ilk = false);
	void bosdur(double dt);
	void dayaq(int k, const Vector3 &ist, double yaw, double dt);
	Transform3D kok_yeri(double uz) const;
	void silah_tut(const Transform3D &sf, const Basis &si, const Vector3 &goz, double na, double uz);
};
} // namespace gd
