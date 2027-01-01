#include "sua.h"

#include <godot_cpp/classes/physics_direct_space_state3d.hpp>
#include <godot_cpp/classes/physics_intersect_ray_result3d.hpp>
#include <godot_cpp/classes/physics_ray_query_parameters3d.hpp>

namespace {
/// Sorğu obyektləri təkrar işlədilir: saniyədə minlərlə şüa atılır
struct Sorgu {
	Ref<PhysicsRayQueryParameters3D> cisim = yeni<PhysicsRayQueryParameters3D>(), zona = yeni<PhysicsRayQueryParameters3D>();
	Ref<PhysicsIntersectRayResult3D> n = yeni<PhysicsIntersectRayResult3D>();
	Sorgu() {
		zona->set_collide_with_areas(true);
		zona->set_hit_from_inside(false);
		zona->set_hit_back_faces(false);
	}
};
struct SorguE;
} // namespace

Sua sua_at(const Ref<World3D> &dunya, const Vector3 &a, const Vector3 &b, uint32_t maska, const TypedArray<RID> &xaric, bool zonalar) {
	Sorgu &s = kes<Sorgu, SorguE>();
	const Ref<PhysicsRayQueryParameters3D> &q = zonalar ? s.zona : s.cisim;
	q->set_from(a);
	q->set_to(b);
	q->set_collision_mask(maska);
	q->set_exclude(xaric);
	Sua r;
	if (!dunya->get_direct_space_state()->intersect_ray_into(q, s.n)) return r;
	r.var = true;
	r.position = s.n->get_position();
	r.normal = s.n->get_normal();
	r.collider = ObjectDB::get_instance(s.n->get_collider_id());
	r.rid = s.n->get_collider_rid();
	return r;
}
