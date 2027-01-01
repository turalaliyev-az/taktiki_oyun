#include "qumbara.h"

#include "esas.h"
#include "govde.h"
#include "oyuncu.h"
#include "ses.h"
#include "topcu.h"
#include "tustu.h"

#include <godot_cpp/classes/cylinder_mesh.hpp>
#include <godot_cpp/classes/sphere_mesh.hpp>
#include <godot_cpp/classes/sphere_shape3d.hpp>

Qumbara *Qumbara::at(Esas *oyun, Canli *sahib, const Vector3 &p, const Vector3 &v, bool tustu) {
	Qumbara *q = memnew(Qumbara);
	q->oyun = oyun;
	q->tustu = tustu;
	if (tustu) q->t = 1.8;
	else q->add_to_group(SN("qumbara")); // tüstüdən qaçmırlar
	q->set_mass(.40);
	q->set_collision_layer(8);
	q->set_collision_mask(1);
	q->set_use_continuous_collision_detection(true);
	Ref<SphereShape3D> sp = yeni<SphereShape3D>();
	sp->set_radius(.032);
	forma_qoy(q, sp);
	q->set_physics_material_override(fiz_mat(.8, .28));
	q->set_angular_damp(2.5);
	q->set_linear_damp(.05);

	Ref<Material> m = tustu ? Govde::reng("qumbara_t", R(.42, .43, .42), .5) : Govde::reng("qumbara", R(.10, .12, .06), .55), g = Govde::reng("silah_q", R(.25, .25, .24), .4);
	Ref<SphereMesh> kure = yeni<SphereMesh>();
	kure->set_radius(.032);
	kure->set_height(.064);
	gorunen_cisim(q, kure, m);
	Ref<CylinderMesh> bas = yeni<CylinderMesh>();
	bas->set_top_radius(.009);
	bas->set_bottom_radius(.011);
	bas->set_height(.02);
	gorunen_cisim(q, bas, g, V(0, .036, 0));
	fir_z(gorunen_cisim(q, qutu_mesh(V(.004, .055, .013)), g, V(.017, .012, 0)), -.35);

	oyun->add_child(q);
	q->set_process_mode(Node::PROCESS_MODE_PAUSABLE);
	q->set_global_position(p);
	q->set_linear_velocity(v);
	q->set_angular_velocity(V(randf_range(-9, 9), 3, randf_range(-9, 9)));
	if (sahib == oyun->oyuncu) Ses::ui("klik", -8);
	return q;
}

void Qumbara::_physics_process(double dt) {
	t -= dt;
	if (t > 0 || !oyun) return;
	if (tustu) { // gövdə yerdə qalır, tüstü buraxır
		oyun->tustu->perde(this);
		oyun = nullptr;
		const uint64_t no = kimlik(this);
		sonra(this, 60, false, [no]() {
			if (Node *x = obyekt<Node>(no)) x->queue_free();
		});
		return;
	}
	oyun->topcu->partlat(get_global_position() + V(0, .05, 0), .24, .20, 1500);
	oyun = nullptr;
	queue_free();
}
