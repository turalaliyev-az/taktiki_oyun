#include "maneler.h"

namespace Maneler {

static constexpr Material CEDVEL[] = {
	{ "polad", 2.75e9, 7850, 17, true, "metal" },
	{ "beton", 3.9e8, 2350, 13, true, "das" },
	{ "kerpic", 1.4e8, 1900, 11, true, "das" },
	{ "agac", 2.9e7, 500, 6, false, "agac" },
	{ "suse", 1.0e8, 2500, 5, false, "suse" },
	{ "torpaq", 3.0e7, 1600, 9, true, "torpaq" },
	{ "qum", 3.0e7, 1600, 5, true, "torpaq" },
	{ "su", 1.0e5, 1000, 6, false, "su" },
	{ "et", 1.0e6, 1050, 2, false, "beden" },
	{ "sumuk", 1.2e8, 1800, 5, false, "beden" },
	{ "zireh", 1.95e9, 3000, 12, true, "metal" },
	{ "kevlar", 6.5e8, 1400, 16, true, "metal" },
};

const Material &M(Mat m) { return CEDVEL[int(m)]; }
Mat cismin_mati(const Object *o) { return Mat(int(o->get_meta(SN("mat"), int(Mat::TORPAQ)))); }
void mat_qoy(Object *o, Mat m) { o->set_meta(SN("mat"), int(m)); }

static double k(const GulleFiz &p, Mat m) {
	if (M(m).sert) return p.k_sert;
	return m == Mat::ET || m == Mat::SU ? p.k_yumsaq : 1.0;
}
static double uzunluq(const GulleFiz &p, Mat m) {
	const Material &x = M(m);
	if (p.nuveli() && x.sert) return p.nuve_kutle / (x.rho * PI * p.nuve_cap * p.nuve_cap * .25 * k(p, m));
	return p.kutle / (x.rho * PI * p.cap * p.cap * .25 * k(p, m));
}
double derinlik(const GulleFiz &p, Mat m, double v) { return uzunluq(p, m) * std::log(1.0 + .5 * M(m).rho * v * v / M(m).a); }
double qaliq_suret(const GulleFiz &p, Mat m, double v, double qalinliq) {
	double ab = M(m).a / (.5 * M(m).rho);
	double v2 = (v * v + ab) * std::exp(-qalinliq / uzunluq(p, m)) - ab;
	return v2 > 0 ? std::sqrt(v2) : 0.0;
}

} // namespace Maneler
