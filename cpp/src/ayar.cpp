#include "ayar.h"

#include "esas.h"
#include "xerite.h"

#include <godot_cpp/classes/config_file.hpp>
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/classes/viewport.hpp>

namespace {
constexpr const char *FAYL = "user://ayar.cfg";
int secilen = -1;
bool sinaq() { return OS::get_singleton()->get_cmdline_user_args().size() > 0; }
} // namespace

int Ayar::keyfiyyet() {
	if (secilen >= 0) return secilen;
	secilen = YUKSEK;
	Ref<ConfigFile> f = yeni<ConfigFile>();
	if (!sinaq() && f->load(FAYL) == OK) secilen = int(clampi(int(f->get_value("qrafika", "keyfiyyet", int(YUKSEK))), 0, KEYFIYYET_SAY - 1));
	return secilen;
}

void Ayar::sec(int k, Esas *oyun) {
	secilen = int(clampi(k, 0, KEYFIYYET_SAY - 1));
	if (!sinaq()) {
		Ref<ConfigFile> f = yeni<ConfigFile>();
		f->load(FAYL);
		f->set_value("qrafika", "keyfiyyet", secilen);
		f->save(FAYL);
	}
	tetbiq(oyun);
}

void Ayar::tetbiq(Esas *oyun) {
	const int k = keyfiyyet();
	Viewport *v = oyun->get_viewport();
	RenderingServer *r = RenderingServer::get_singleton();
	const Ref<Environment> &e = oyun->xerite->duman_muhit;
	// aşağıda səhnə kiçik ölçüdə çəkilir və FSR ilə böyüdülür
	v->set_scaling_3d_mode(k == YUKSEK ? Viewport::SCALING_3D_MODE_BILINEAR : Viewport::SCALING_3D_MODE_FSR);
	v->set_scaling_3d_scale(k == ASAGI ? .67f : (k == ORTA ? .82f : 1.f));
	v->set_msaa_3d(k == ASAGI ? Viewport::MSAA_DISABLED : Viewport::MSAA_2X);
	v->set_screen_space_aa(k == ASAGI ? Viewport::SCREEN_SPACE_AA_FXAA : Viewport::SCREEN_SPACE_AA_DISABLED);
	r->directional_shadow_atlas_set_size(k == ASAGI ? 2048 : 4096, true);
	r->environment_set_volumetric_fog_volume_size(k == ASAGI ? 40 : 64, k == ASAGI ? 40 : 64);
	e->set_ssil_enabled(k == YUKSEK);
	e->set_ssao_enabled(k != ASAGI);
}
