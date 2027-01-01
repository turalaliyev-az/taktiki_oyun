#pragma once
#include "umumi.h"

#include <godot_cpp/classes/world3d.hpp>

/// Fiziki dünyaya atılan şüanın nəticəsi
struct Sua {
	bool var = false;
	Vector3 position, normal;
	Object *collider = nullptr;
	RID rid;
	explicit operator bool() const { return var; }
};
/// zonalar: Area3D-lər də sayılır (güllə üçün; cismin içindən və arxa üzdən dəymə sayılmır)
Sua sua_at(const Ref<World3D> &dunya, const Vector3 &a, const Vector3 &b, uint32_t maska, const TypedArray<RID> &xaric = TypedArray<RID>(), bool zonalar = false);
