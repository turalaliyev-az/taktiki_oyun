#pragma once
#include "balistika.h"

#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/panel_container.hpp>
#include <godot_cpp/classes/rich_text_label.hpp>
#include <godot_cpp/classes/style_box_flat.hpp>

class Esas;
class Govde;

/// Dəstə bölməsi: döyüşçülər çöldə, real işıqda dayanır. Hər birinin rolu və silahı seçilir, göstəricilər oyunun öz fizikasından hesablanır.
class DesteEkran : public Control {
	GDCLASS(DesteEkran, Control)

public:
	static constexpr int YER_SAY = 5; ///< komandir + 4 döyüşçü
	struct Dost {
		uint64_t g = 0; ///< Govde (sahibi Esas düyünüdür)
		String silah;
		double x = 0;
		PanelContainer *kart = nullptr;
		Label *ad = nullptr, *rol = nullptr, *alt = nullptr;
		Button *evvelki = nullptr, *sonraki = nullptr;
		Govde *govde() const;
	};
	std::function<void()> deyisdi;
	Vector3 yer = V_SONSUZ, on = V_ON; ///< düzülüşün mərkəzi və üzünün istiqaməti
	Dost dostlar[YER_SAY];
	int secili = 0;

	static DesteEkran *yarat(Esas *oyun, Camera3D *kam);
	int say() const;
	String silah_ad(int i) const;
	void klik(int i);
	void dovr(int i, int d);
	void yenile();

	void _ready() override;
	void _process(double dt) override;
	void _exit_tree() override;

protected:
	static void _bind_methods() {}

private:
	Esas *oyun = nullptr;
	Camera3D *kam = nullptr;
	RichTextLabel *melumat = nullptr;
	PanelContainer *alt = nullptr;

	void kart_qur(int i);
	void yer_tap();
	void melumat_yaz();
	void duz();
	void alt_duz();
};
