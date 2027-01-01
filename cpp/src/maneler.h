#pragma once
#include "balistika.h"

/// Güllənin rast gəldiyi materiallar
enum class Mat { POLAD, BETON, KERPIC, AGAC, SUSE, TORPAQ, QUM, SU, ET, SUMUK, ZIREH, KEVLAR };

/// Terminal ballistika. Ponsele tənliyi: m·dv/dt = -A·k·(a + ½ρv²)
namespace Maneler {
struct Material {
	const char *kod;
	double a, rho;   ///< möhkəmlik (Pa), sıxlıq (kq/m³)
	double rikoset;  ///< səthlə güllə arasındakı kritik bucaq (dərəcə)
	bool sert;
	const char *ses; ///< zərbə səsi
};
const Material &M(Mat m);
/// Cismin "mat" metası; yoxdursa torpaq sayılır
Mat cismin_mati(const Object *o);
void mat_qoy(Object *o, Mat m);
/// v sürətində maksimal deşmə dərinliyi (m)
double derinlik(const GulleFiz &p, Mat m, double v);
/// Qalınlığı keçdikdən sonra qalan sürət; 0 = ilişib qaldı
double qaliq_suret(const GulleFiz &p, Mat m, double v, double qalinliq);
} // namespace Maneler
