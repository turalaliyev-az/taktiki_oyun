#pragma once
#include "silah_model.h"

/// Əllərin silah fəzasındakı yolları: tutma, daraq dəyişmə, sürgü çəkmə. Həm birinci şəxs, həm də əsgərlər üçün.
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
};
struct Surgu { El sag; double qalx, surgu; };

El sag(const SilahHisse &h, const Silah &S);
El sol(const SilahHisse &h, const Silah &S);
/// u: 0..1, bos: lülə boşdur, cib: sinədəki daraq cibinin silah fəzasındakı yeri
Doldurma doldurma(const SilahHisse &h, const Silah &S, double u, bool bos, const Vector3 &cib);
/// Sürgülü tüfəngdə atışdan sonrakı hərəkət. u: 0..1
Surgu surgu_cek(const SilahHisse &h, const Silah &S, double u);
/// Hissələri yerinə qoy
void hisseler(const SilahHisse &h, const Silah &S, double surgu, double qalx = 0, double tetik = 0);
} // namespace Tutus
