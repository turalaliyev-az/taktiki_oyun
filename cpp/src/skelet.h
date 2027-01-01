#pragma once
#include "umumi.h"

#include <godot_cpp/classes/skeleton3d.hpp>

#include <array>

/// Hərəkətli sümüklər. Sol tərəfin nömrəsinə 4 əlavə edəndə sağ tərəf alınır.
enum Sumuk {
	S_CANAQ, S_BEL, S_BEL1, S_BEL2, S_BOYUN, S_BAS,
	S_KUREK, S_BAZU, S_SAID, S_EL, // sol
	S_KUREK_R, S_BAZU_R, S_SAID_R, S_EL_R,
	S_BUD, S_BALDIR, S_AYAQ, S_BARMAQ, // sol
	S_BUD_R, S_BALDIR_R, S_AYAQ_R, S_BARMAQ_R,
	S_SAY
};
enum Yan { SOL = 0, SAG = 1 };
inline constexpr Sumuk yanda(Sumuk s, int yan) { return Sumuk(int(s) + 4 * yan); }

/// Barmaqların bükülməsi: baş, şəhadət, orta, adsız, çeçələ (hər oynağın radianı)
using Barmaqlar = std::array<double, 5>;
inline constexpr Barmaqlar TUTMA_SAG{ .35, .55, 1.25, 1.3, 1.3 }, TUTMA_SOL{ .25, .85, .9, .95, .95 }, BOS_EL{ .2, .4, .5, .55, .6 };

/// İnsan skeleti üzərində hesab: düz kinematika, iki sümüklü qol/ayaq həlli, ovuc və barmaqlar.
/// Skelet fəzası: üz +z, yuxarı +y, personajın solu +x.
class Skelet {
public:
	Skeleton3D *sk = nullptr;
	std::array<int, S_SAY> ix{};      ///< Sumuk -> skeletdəki nömrə
	std::vector<int> val;             ///< valideyn sümüklər
	std::vector<Transform3D> g, r;    ///< cari və sakit qlobal vəziyyətlər
	Basis el[2];                      ///< ovucun sakit bazası

	void qur(Skeleton3D *s);
	Transform3D &G(Sumuk a) { return g[ix[a]]; }
	const Transform3D &Rst(Sumuk a) const { return r[ix[a]]; }
	void oxu();
	/// Sakit haldan qlobal fırlanma
	Basis ferq(Sumuk a) const { return g[ix[a]].basis * r[ix[a]].basis.inverse(); }
	/// Sümüyün qlobal fırlanmasını qoy; uşaqların mövqeyi oxu() və ya yer() ilə yenilənir
	void fir(Sumuk a, Basis b);
	void yer(Sumuk a);
	/// İki sümüklü həll. h: hədəf (skelet fəzası), qutb: dirsək/diz istiqaməti
	void iki(Sumuk a, Sumuk b, Sumuk c, const Vector3 &h, const Vector3 &qutb, const Vector3 &menteshe = Vector3());
	/// Ovucu nöqtəyə qoy. p: tutulan nöqtə, f: barmaq istiqaməti, o: ovucun baxdığı tərəf (hamısı skelet fəzasında)
	void tut(Yan k, const Vector3 &p, const Vector3 &f, const Vector3 &o, const Vector3 &dirsek, double qalinliq = .026);
	void barmaq(Yan k, const Barmaqlar &q);

	static Basis cerceve(Vector3 x, Vector3 y);
};
