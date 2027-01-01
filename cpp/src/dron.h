#pragma once
#include "canli.h"

#include <godot_cpp/classes/audio_stream_player3d.hpp>
#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/input_event.hpp>

class Esas;

/// Kvadrokopter: külək sürükləyir, batareya bitir, düşmən eşidir və vura bilir, REB rabitəni kəsir.
class Dron : public Node3D, public Canli {
	GDCLASS(Dron, Node3D)

public:
	Vector3 v;
	Camera3D *kam = nullptr;
	double meyl = -.5, batareya = 480.0;
	double keyf = 1.0; ///< rabitə keyfiyyəti
	bool aktiv = false, evde = false;
	Vector3 nisan_p = V_SONSUZ; ///< kameranın baxdığı yer

	static Dron *yarat(Esas *oyun);
	void buraxildi();
	void vuruldu();

	bool canli() override { return can > 0; }
	Vector3 goz() override { return get_global_position(); }
	Vector3 merkez() override { return get_global_position(); }
	double sahe() override { return .03; }
	Vector3 suret() override { return v; }

	void _unhandled_input(const Ref<InputEvent> &e) override;
	void _physics_process(double dt) override;

protected:
	static void _bind_methods() {}

private:
	Esas *oyun = nullptr;
	int can = 2;
	AudioStreamPlayer3D *ses = nullptr;
	double itki_t = 0, tara_t = 0;
	void tara();
};
