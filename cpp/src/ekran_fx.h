#pragma once
#include "umumi.h"

#include <godot_cpp/classes/canvas_layer.hpp>
#include <godot_cpp/classes/color_rect.hpp>
#include <godot_cpp/classes/shader_material.hpp>

class Esas;

/// Göz və kamera: zərbə dalğası, basdırılma, sarsıntı, gecə görmə cihazı, nişan alanda yaxının bulanması.
/// Göstəricilərin (HUD) altındakı qatda işləyir.
class EkranFx : public CanvasLayer {
	GDCLASS(EkranFx, CanvasLayer)

public:
	Esas *oyun = nullptr;

	static EkranFx *yarat(Esas *oyun);
	/// Zərbə dalğası dünyada yayılır, ekranda onun arxası əyilir
	void dalga(const Vector3 &p, double W) { dalgalar.push_back({ p, 0, .16 + .05 * W, 26 * W }); }
	/// Gece::Cihaz. Həmin cihaz taxılıbsa çıxarır; istilik kamerasından sonra əvvəlki gecə cihazına qayıdır
	void cihaz_deyis(int c);
	void cihaz_qoy(int c, bool derhal = false);
	int aktiv() const { return taxma > .5 ? cihaz : evvel; } ///< indi gözün qabağında olan cihaz

	void _process(double dt) override;

protected:
	static void _bind_methods() {}

private:
	struct Dalga { Vector3 p; double u, T, en; };
	std::vector<Dalga> dalgalar;
	Ref<ShaderMaterial> m;
	ColorRect *r = nullptr;
	int cihaz = 0, evvel = 0, qayit = 0; ///< qayit: istilik kamerası çıxanda taxılacaq cihaz
	double basqi = 0, sersem = 0, taxma = 1;
};
