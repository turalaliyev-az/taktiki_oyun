#pragma once
#include "umumi.h"

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/input_event.hpp>

class Esas;

/// Taktiki xəritə: peyk şəkli, koordinat toru, kəşfiyyat işarələri, pelenq xətləri, hədəf seçimi.
class XeriteEkran : public Control {
	GDCLASS(XeriteEkran, Control)

public:
	Vector2 merkez;
	double olcek = 1.0; ///< piksel / metr
	bool plan = false;
	std::function<void(const Vector2 &)> secildi; ///< xəritədə nöqtə seçiləndə (metr)

	static XeriteEkran *yarat(Esas *oyun);
	Vector2 e2d(const Vector2 &p) const { return get_size() * .5 + (p - merkez) * olcek; }
	Vector2 d2e(const Vector2 &p) const { return (p - get_size() * .5) / olcek + merkez; }
	void sigdir();

	void _gui_input(const Ref<InputEvent> &e) override;
	void _process(double dt) override;
	void _draw() override;

protected:
	static void _bind_methods() {}

private:
	Esas *oyun = nullptr;
	Vector2 sican;
	bool sur = false;
	double yol = 0;

	void yaz(const Vector2 &p, const String &s, const Color &c, int olcu = 13);
	void tor();
	void kesfiyyat();
	void plan_ciz();
	void quvveler();
};
