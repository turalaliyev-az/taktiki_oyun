#include "reb.h"

#include "esas.h"
#include "manee.h"

namespace Reb {

static double dbm(double w) { return 10.0 * std::log10(w * 1000.0); }
static double itki(double m, double mhz) { return 20.0 * std::log10(maxf(m, 1) / 1000.0) + 20.0 * std::log10(mhz) + 32.44; }

double keyfiyyet(double p_w, double d1, double m_w, double d2, double mhz, double qazanc) {
	double s = dbm(p_w) - itki(d1, mhz);
	double kuy = std::pow(10, -100.0 / 10.0);
	if (m_w > 0) kuy += std::pow(10, (dbm(m_w) - itki(d2, mhz) - qazanc) / 10.0);
	double snr = s - 10.0 * std::log10(kuy);
	return clampf((snr - 2.0) / 14.0, 0, 1);
}

static double manee_w(Esas *o) { return o->kecid && o->kecid->isleyir ? MANEE_W : 0.0; }
static double manee_m(Esas *o, const Vector3 &p) { return o->kecid ? p.distance_to(o->kecid->get_global_position()) : 1e4; }

double radio(Esas *oyun, const Vector3 &p) { return keyfiyyet(50, 2500, manee_w(oyun), manee_m(oyun, p), 60, 28 + oyun->rabite_db(p)); }
double dron(Esas *oyun, const Vector3 &op, const Vector3 &d) { return keyfiyyet(2, op.distance_to(d), manee_w(oyun), manee_m(oyun, d), 2400, 24); }

} // namespace Reb
