#pragma once
#include "balistika.h"

#include <godot_cpp/classes/mesh.hpp>

/// Silahın göstəriciləri.
/// J: silah+qol+gövdənin effektiv ətalət momenti (kq·m²), qol: lülə oxunun çiyin dayağından hündürlüyü (m)
/// nh: nişan xəttinin lülədən hündürlüyü, goz: gözün silah üzrə z yeri, but: qundağın sonu, yol: sürgünün gedişi
struct Silah {
	enum Optik { KOLIMATOR, MEXANIKI, OPTIKA };
	String ad, fayl, patron;
	double kutle;
	int tempo, daraq, daraq_say;
	double moa;
	Optik optik;
	double boyut, J, qol, qaz;
	bool avto, surgulu, tapanca;
	int sifir;
	double nh, goz, but, yol, doldur, bos;
	String tesvir;
	bool akm = false, mosin = false; ///< öz mexanizmi olan modellər
	bool optikali() const { return optik == OPTIKA; }
};

/// Daraq: içindəki patron sayı və növü
struct Daraq {
	int n = 0;
	String nov;
};

/// Səhnəyə qoyulmuş modelin hissələri. Lülə -z, lülə oxu y = 0.
struct SilahHisse {
	Node3D *kok = nullptr;
	Vector3 agiz, sag_el, sol_el, gilz, daraq_yeri;
	MeshInstance3D *surgu = nullptr, *cekme = nullptr, *daraq = nullptr, *tetik = nullptr;
	Transform3D surgu0, cekme0, daraq0, tetik0; ///< hissələrin sakit yeri
};

namespace SilahModel {
const Silah &S(const String &ad);
/// Bütün silahların adları (cədvəl sırası ilə)
const std::vector<String> &adlar();
/// Oyunçunun seçə bildiyi əsas silahlar
const std::vector<String> &esas();
/// Modeli v düyünü altında yaradır
SilahHisse yarat(Node3D *v, const String &ad);
/// Gilz modeli
Ref<Mesh> gilz(const String &patron);
/// Silahın mümkün güllə növləri
std::vector<String> patronlar(const String &ad);
} // namespace SilahModel
