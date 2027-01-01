#pragma once
#include "canli.h"
#include "silah_model.h"

#include <godot_cpp/classes/rigid_body3d.hpp>

/// Yerə düşmüş silah: real çəki, içindəki patron və ehtiyat daraqlarla birlikdə götürülə bilər.
class YerSilah : public RigidBody3D {
	GDCLASS(YerSilah, RigidBody3D)

public:
	String ad;
	Daraq daraq;
	std::vector<Daraq> ehtiyat;
	SilahHisse hisse;

	static YerSilah *yarat(const String &ad, Canli *sahib = nullptr);

protected:
	static void _bind_methods() {}
};
