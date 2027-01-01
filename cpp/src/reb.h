#pragma once
#include "umumi.h"
class Esas;

/// Radioelektron mübarizə: sərbəst fəzada enerji balansı. Güclər dBm, qazanc spektr genişləndirmədən gələn dB.
namespace Reb {
inline constexpr double MANEE_W = 60.0;
/// Rabitə keyfiyyəti 0..1: siqnal / (maneə + küy). d1: verici-qəbuledici, d2: maneə-qəbuledici
double keyfiyyet(double p_w, double d1, double m_w, double d2, double mhz, double qazanc);
/// Qərargah retranslyatoru 50 W, 2.5 km -> bizim qəbuledici
double radio(Esas *oyun, const Vector3 &p);
/// Dron: idarə 2 W, maneə dronun yanında daha güclüdür
double dron(Esas *oyun, const Vector3 &operator_p, const Vector3 &d);
} // namespace Reb

namespace Partlayis {
/// Sadovski düsturu: zərbə dalğasının artıq təzyiqi (kPa). w: TNT ekvivalenti (kq), yerüstü partlayışda ×2.
inline double tezyiq(double w, double r) {
	double z = std::pow(w * 2.0, 1.0 / 3.0) / maxf(r, .3);
	return 1000.0 * (.084 * z + .27 * z * z + .7 * z * z * z);
}
} // namespace Partlayis
