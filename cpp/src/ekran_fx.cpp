#include "ekran_fx.h"

#include "dron.h"
#include "esas.h"
#include "gece.h"
#include "hava.h"
#include "muhit.h"
#include "oyuncu.h"
#include "ses.h"
#include "xerite.h"

#include <godot_cpp/classes/viewport.hpp>

#include <algorithm>

EkranFx *EkranFx::yarat(Esas *oyun) {
	EkranFx *e = memnew(EkranFx);
	e->oyun = oyun;
	e->set_layer(0);
	e->m = Muhit::seyder("ekran");
	e->r = memnew(ColorRect);
	e->r->set_anchors_and_offsets_preset(Control::PRESET_FULL_RECT);
	e->r->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
	e->r->set_material(e->m);
	e->add_child(e->r);
	e->set_visible(false);
	return e;
}

void EkranFx::cihaz_deyis(int c) {
	const int yeni = cihaz != c ? c : (c == Gece::ISTILIK ? qayit : 0);
	qayit = yeni == Gece::ISTILIK ? cihaz : 0;
	cihaz_qoy(yeni);
}

void EkranFx::cihaz_qoy(int c, bool derhal) {
	if (c == cihaz) return;
	evvel = aktiv();
	cihaz = c;
	taxma = derhal ? 1 : 0;
	if (!derhal) Ses::ui("klik", -10, c ? 1.0 : .8);
}

void EkranFx::_process(double dt) {
	Oyuncu *o = oyun->oyuncu;
	if (!o || oyun->hal == Esas::PLAN) return;
	set_visible(true);
	const bool fasile = get_tree()->is_paused();
	if (fasile) dt = 0;
	const bool oz = o->kam->is_current(); // dronun kamerasında göz effektləri yoxdur
	const Vector2 ekran = get_viewport()->get_visible_rect().size;
	Camera3D *k = get_viewport()->get_camera_3d();
	PackedVector4Array d;
	for (size_t i = dalgalar.size(); i-- > 0;) {
		Dalga &x = dalgalar[i];
		x.u += dt / x.T;
		if (x.u >= 1) {
			dalgalar.erase(dalgalar.begin() + i);
			continue;
		}
		if (d.size() >= 3 || !k || k->is_position_behind(x.p)) continue;
		const double m = maxf(k->get_global_position().distance_to(x.p), 1.0), rad = x.en * (.06 + .94 * x.u);
		const Vector2 s = k->unproject_position(x.p) / ekran;
		const double r_e = rad / m / std::tan(deg_to_rad(k->get_fov() * .5)) * .5;
		d.push_back(Vector4(s.x, s.y, real_t(r_e), real_t(.030 * std::pow(1.0 - x.u, 1.5) * minf(1.0, r_e * 3))));
	}
	while (d.size() < 3) d.push_back(Vector4());
	m->set_shader_parameter("dalga", d);

	basqi = lerpf(basqi, oz ? clampf(o->basqi * .75, 0, 1) : 0.0, clampf(dt * 7, 0, 1));
	sersem = lerpf(sersem, oz ? clampf(o->beden.qulaq / 9.0 - .25, 0, 1) : 0.0, clampf(dt * 5, 0, 1));
	m->set_shader_parameter("basqi", basqi);
	m->set_shader_parameter("sersem", sersem);
	m->set_shader_parameter("solgun", oz ? clampf((4.6 - o->beden.qan) / 1.6, 0, 1) : 0.0);

	// gecə görmə cihazı: işıq min dəfələrlə güclənir, gündüz isə göz qamaşdırır
	taxma = minf(taxma + dt * 4, 1);
	const bool ist = aktiv() == Gece::ISTILIK, c = aktiv() == Gece::GGC && oz; // istilik kamerası dronda da var
	m->set_shader_parameter("cihaz", ist ? 2.0 : (c ? 1.0 : 0.0));
	const Hava::Hal &h = oyun->hava->hal();
	const double qara = taxma < 1 ? absf(taxma * 2 - 1) : 1.0; // taxılanda bir anlıq qaranlıq
	oyun->xerite->duman_muhit->set_tonemap_exposure((ist ? Gece::ISTI_E : h.parlaqliq) * (c ? (oyun->hava->nov == Hava::GECE ? 5.0 : 2.4) : 1.0) * lerpf(.02, 1, qara));

	// fokus: açıq nişangahla nişan alanda qundaq və arxa nişangah bulanır
	const Ref<CameraAttributesPractical> &g = oyun->hava->goz;
	const bool nis = oz && o->nisan_k > .4 && !o->S->optikali();
	if (nis != g->is_dof_blur_near_enabled()) g->set_dof_blur_near_enabled(nis);
	if (nis) g->set_dof_blur_amount(.045 * smoothstep(.4, 1, o->nisan_k));
}
