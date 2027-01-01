#pragma once
#include "canli.h"

#include <godot_cpp/classes/rigid_body3d.hpp>

class Esas;

/// Hücum qumbarası: 0.40 kq, 180 q partlayıcı (≈0.24 kq TNT), 4 saniyəlik gecikmə, təxminən 1500 xırda polad qəlpə.
class Qumbara : public RigidBody3D {
	GDCLASS(Qumbara, RigidBody3D)

public:
	double t = 4.0;
	bool tustu = false; ///< tüstü qumbarası

	static Qumbara *at(Esas *oyun, Canli *sahib, const Vector3 &p, const Vector3 &v, bool tustu = false);
	void _physics_process(double dt) override;

protected:
	static void _bind_methods() {}

private:
	Esas *oyun = nullptr;
};
