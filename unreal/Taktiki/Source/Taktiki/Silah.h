#pragma once
#include "Gd.h"

enum class EOptik : uint8 { Kolimator, Mexaniki, Optika };
enum class ESinif : uint8 { Avtomat, Pp, Pulemyot, Snayper, Ov, Agir, Tapanca, Say };
/// Boş silahın lüləsinə patron necə verilir: saxlayıcını burax, sağ əllə çək, sol əllə çək
enum class ECek : uint8 { Burax, Sag, Sol };
/// Daraq dəyişmə: aşağıdan, yuxarıdan (P90), tək-tək patron, baraban, qabaqdan raket
enum class EDaraq : uint8 { Alt, Ust, Tek, Baraban, Raket };
enum class EMermi : uint8 { Gulle, Qirxliq, Raket };

/// Silahın göstəriciləri.
/// J: silah+qol+gövdənin effektiv ətalət momenti (kq·m²), qol: lülə oxunun çiyin dayağından hündürlüyü (m)
/// nh: nişan xəttinin lülədən hündürlüyü, goz: gözün silah üzrə yeri, yol: sürgünün gedişi
struct FSilah {
	const TCHAR *Ad = TEXT("M4A1");
	const TCHAR *Fayl = TEXT("m4");
	ESinif Sinif = ESinif::Avtomat;
	FName Patron = "5.56";
	double kutle = 3.4;
	int32 tempo = 720, daraq = 30, daraq_say = 6;
	double moa = 2.0;
	EOptik Optik = EOptik::Kolimator;
	double boyut = 1;
	double J = .34, qol = .040, qaz = .9;
	int32 sifir = 100;
	double nh = .068, goz = .135, but = .34, yol = .068, doldur = 2.3, bos = 2.8;
	bool avto = true, surgulu = false, tapanca = false, mosin = false;
	int32 Salvo = 0;              ///< 3: üçlü növbə rejimi var
	bool bPompa = false;          ///< hər atışdan sonra sol əllə qundaqçıq çəkilir
	bool bTutucu = true;          ///< boşalanda sürgü arxada qalır
	bool bArtiq = true;           ///< lülədə əlavə patron ola bilər (açıq sürgülü silahlarda və barabanda yox)
	bool bSusqun = false;         ///< səsboğucu lülənin özündədir
	ECek Cek = ECek::Burax;
	EDaraq Dq = EDaraq::Alt;
	EMermi Mermi = EMermi::Gulle;
	const TCHAR *Tesvir = TEXT("");
	const TCHAR *Ses = TEXT("5_56"), *GilzAd = TEXT("p556"); ///< GilzAd boş: gilz atılmır
	double SesTz = 1, SesDb = 0;  ///< səsin tonu və gücü
	// modelin nöqtələri (Godot fəzası, lülə -z): lülə ucu, əllər, gilz pəncərəsi, daraq; hissələrin sakit yeri
	bool bKod = false;            ///< model kodla qurulub: nöqtələr modelin soketlərindən oxunur
	gd::Vector3 agiz{ 0, 0, -.446 }, sag_el{ 0, -.072, .096 }, sol_el{ 0, -.026, -.17 }, gilz{ .022, .007, .01 }, daraq_yeri{ .002, -.06, 0 };
	gd::Vector3 surgu0, daraq0{ .002, -.06, 0 }, tetik0{ 0, -.042, .062 }, cekme_yeri{ 0, .01, .05 };
	bool bCekme = true;
	bool Optikali() const { return Optik == EOptik::Optika; }
	bool Tek() const { return Dq == EDaraq::Tek; }
	/// Lülənin ucuna səsboğucu taxmaq olar
	bool SusOlar() const { return !bSusqun && Mermi == EMermi::Gulle && (Sinif == ESinif::Avtomat || Sinif == ESinif::Pp || Sinif == ESinif::Snayper || Sinif == ESinif::Tapanca) && Dq != EDaraq::Baraban; }
	/// Ehtiyatın sayı nə ilə ölçülür
	const TCHAR *EhtiyatAd() const { return Tek() ? TEXT("patron") : (Dq == EDaraq::Raket ? TEXT("raket") : (Dq == EDaraq::Baraban ? TEXT("dolum") : (Sinif == ESinif::Pulemyot ? TEXT("qutu") : TEXT("daraq")))); }
};

namespace Silahlar {
TAKTIKI_API const TArray<FSilah> &Hami();
TAKTIKI_API const FSilah &S(const FString &Ad);
TAKTIKI_API int32 No(const TCHAR *Ad); ///< Hami siyahısındakı yeri (şəbəkə üçün)
TAKTIKI_API const TCHAR *SinifAd(ESinif S);
}

namespace gd {
using Silah = FSilah;
/// Səhnəyə qoyulmuş modelin hissələri. Lülə -z, lülə oxu y = 0.
struct SilahHisse {
	Vector3 agiz{ 0, 0, -.446 }, sag_el{ 0, -.072, .096 }, sol_el{ 0, -.026, -.192 }, gilz{ .022, .007, .01 }, daraq_yeri{ .002, -.06, 0 }, cekme_yeri{ 0, .01, .05 };
	MeshInstance3D *surgu = nullptr, *cekme = nullptr, *daraq = nullptr, *tetik = nullptr;
	Transform3D surgu0, cekme0, daraq0{ Basis(), { .002, -.06, 0 } }, tetik0{ Basis(), { 0, -.042, .062 } };
};
} // namespace gd
