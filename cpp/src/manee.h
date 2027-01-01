#pragma once
#include "umumi.h"

class Esas;
struct Gulle;

/// Düşmənin REB stansiyası (maneə generatoru). Aparat blokunu güllə, partlayış və ya yerləşdirilən yük dağıdır.
class ManeeStansiyasi : public Node3D {
	GDCLASS(ManeeStansiyasi, Node3D)

public:
	bool isleyir = true;
	int can = 3;
	Esas *oyun = nullptr;
	std::function<void()> sondu;

	void vuruldu(const Gulle &b);
	void dalga(double kpa) { if (kpa > 90) son(); }
	void son();
	void _ready() override;

protected:
	static void _bind_methods() {}
};
