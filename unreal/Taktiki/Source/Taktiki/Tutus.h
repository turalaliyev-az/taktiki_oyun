#pragma once
#include "Silah.h"

/// Əllərin silah fəzasındakı yolları: tutma, daraq dəyişmə, sürgü çəkmə. Həm birinci şəxs, həm də əsgərlər üçün.
namespace gd {
namespace Tutus {
/// Əlin vəziyyəti: nöqtə, barmaq istiqaməti, ovuc istiqaməti
struct El { Vector3 p, f, o; };

/// Daraq dəyişmənin bir anı
struct Doldurma {
	bool var = false;    ///< hesablanıb
	El sol, sag;
	Transform3D daraq;   ///< daraqın yerdəyişməsi
	bool gor = true;     ///< daraq görünür
	double surgu = 0, qalx = 0, egim = 0;
	double cekme = 0;    ///< qoşma dəstəyinin gedişi 0..1
};
struct Surgu { El sag; double qalx, surgu; };
struct Pompa { El sol; double surgu; };

El sag(const SilahHisse &h, const Silah &S);
El sol(const SilahHisse &h, const Silah &S);
/// u: 0..1, bos: lülə boşdur, cib: sinədəki daraq cibinin silah fəzasındakı yeri
Doldurma doldurma(const SilahHisse &h, const Silah &S, double u, bool bos, const Vector3 &cib);
/// Sürgülü tüfəngdə atışdan sonrakı hərəkət. u: 0..1
Surgu surgu_cek(const SilahHisse &h, const Silah &S, double u);
/// Pompalı tüfəngdə sol əlin qundaqçıqla gedişi. u: 0..1
Pompa pompa_cek(const SilahHisse &h, const Silah &S, double u);
/// Patronları tək-tək yükləmə. faza 0: əl kəmərə, 1: bir patron, 2: əl yerinə
Doldurma tek_doldurma(const SilahHisse &h, const Silah &S, int faza, double u, const Vector3 &cib);
/// Hissələri yerinə qoy
void hisseler(const SilahHisse &h, const Silah &S, double surgu, double qalx = 0, double tetik = 0, double cekme = 0);
} // namespace Tutus
} // namespace gd
