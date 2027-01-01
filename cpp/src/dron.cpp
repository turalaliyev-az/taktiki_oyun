#include "dron.h"

#include "esas.h"
#include "esger.h"
#include "govde.h"
#include "oyuncu.h"
#include "reb.h"
#include "ses.h"
#include "xerite.h"

#include <godot_cpp/classes/area3d.hpp>
#include <godot_cpp/classes/input.hpp>
#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/classes/input_event_mouse_motion.hpp>

Dron *Dron::yarat(Esas *oyun) {
	Dron *d = memnew(Dron);
	d->dugum = d;
	d->oyun = oyun;
	d->ad = "Dron";
	d->kam = dugum_yarat<Camera3D>(d);
	d->kam->set_fov(55);
	d->kam->set_far(4000);
	d->kam->set_position(V(0, -.12, 0));
	Ref<Material> m = Govde::reng("silah", R(.055, .058, .06), .45);
	gorunen_cisim(d, qutu_mesh(V(.22, .07, .3)), m);
	gorunen_cisim(d, qutu_mesh(V(.6, .02, .03)), m);
	gorunen_cisim(d, qutu_mesh(V(.6, .02, .03)), m, V(0, 0, .1));
	Area3D *a = memnew(Area3D);
	a->set_collision_layer(4);
	a->set_collision_mask(0);
	Maneler::mat_qoy(a, Mat::AGAC);
	a->set_meta(SN("hedef"), d);
	forma_qoy(a, qutu_forma(V(.55, .16, .4)));
	d->add_child(a);
	d->ses = dugum_yarat<AudioStreamPlayer3D>(d);
	d->ses->set_unit_size(5);
	d->ses->set_max_db(0);
	d->ses->set_volume_db(-8);
	return d;
}

void Dron::buraxildi() {
	ses->set_stream(Ses::axin("dron"));
	ses->play();
	v = V(0, 4, 0);
}

void Dron::vuruldu() {
	if (--can > 0) return;
	oyun->mesaj("Dron", "Siqnal kəsildi, aparat vuruldu."_s);
	oyun->dron_itdi();
}

void Dron::_unhandled_input(const Ref<InputEvent> &e) {
	if (!aktiv) return;
	if (Ref<InputEventMouseMotion> m = e; m.is_valid() && Input::get_singleton()->get_mouse_mode() == Input::MOUSE_MODE_CAPTURED) {
		fir_y(this, get_rotation().y - m->get_relative().x * .002);
		meyl = clampf(meyl - m->get_relative().y * .002, -1.55, .3);
	}
	if (Ref<InputEventMouseButton> b = e; b.is_valid() && b->is_pressed()) {
		MouseButton d = b->get_button_index();
		if (d == MOUSE_BUTTON_WHEEL_UP || d == MOUSE_BUTTON_WHEEL_DOWN) kam->set_fov(clampf(kam->get_fov() * (d == MOUSE_BUTTON_WHEEL_UP ? .85 : 1.18), 8, 60));
	}
}

void Dron::_physics_process(double dt) {
	const Vector3 p = get_global_position(), og = oyun->oyuncu->goz(), oy = oyun->oyuncu->get_global_position();
	Xerite *x = oyun->xerite;
	batareya -= dt;
	keyf = Reb::dron(oyun, og, p) * (x->gorunur(og + V(0, .4, 0), p) ? 1.0 : .75);
	itki_t = keyf < .12 ? itki_t + dt : maxf(itki_t - dt * 2, 0);
	if (itki_t > 3 && !evde) {
		evde = true;
		oyun->mesaj("Dron", "Rabitə itdi (maneə). Avtomatik qayıdış."_s);
		oyun->dron_rejimi(false);
	}
	if (batareya < 40 && !evde) {
		evde = true;
		oyun->mesaj("Dron", "Batareya azdır, qayıdır."_s);
	}
	Vector3 ist;
	if (evde) {
		Vector3 q = oy + V(0, 25, 0) - p;
		ist = q.limit_length(12);
		if (xz(q).length() < 4) {
			ist = V(0, -5, 0);
			if (p.y < oy.y + 2.5) {
				oyun->dron_qayitdi();
				return;
			}
		}
	} else if (aktiv && keyf > .12) {
		auto k = [](Key a) { return Input::get_singleton()->is_physical_key_pressed(a) ? 1.0 : 0.0; };
		ist = Basis(V_UST, get_rotation().y) * V(k(KEY_D) - k(KEY_A), 0, k(KEY_S) - k(KEY_W)) * 14 + V(0, k(KEY_SPACE) - k(KEY_CTRL), 0) * 6;
	}
	v = v.lerp(ist + Balistika::kulek * .12, clampf(dt * 1.6, 0, 1));
	Vector3 yeni = p + v * dt;
	if (Sua h = x->isin(p, yeni + v.normalized() * .3)) {
		v = h.normal * 1.5;
		yeni = p + v * dt;
	}
	yeni.y = clampf(yeni.y, maxf(x->y(yeni.x, yeni.z), 0) + .5, 220);
	set_global_position(yeni);
	fir_x(kam, meyl);
	tara_t -= dt;
	if (tara_t <= 0) {
		tara_t = .5;
		tara();
	}
}

void Dron::tara() {
	const Vector3 a = kam->get_global_position();
	Sua h = oyun->xerite->isin(a, a - sutun(kam->get_global_basis(), 2) * 2500);
	nisan_p = h ? h.position : V_SONSUZ;
	for (Esger *d : oyun->dusmenler()) {
		const Vector3 q = d->merkez();
		const double m = a.distance_to(q);
		if (d->canli() && m < 45) d->xeber(get_global_position(), 26); // vızıltını eşidir
		if (aktiv && keyf > .3 && m < 260 && kam->is_position_in_frustum(q) && oyun->xerite->gorus(a, q + V(0, .4, 0))) oyun->kesf_et(d);
	}
}
