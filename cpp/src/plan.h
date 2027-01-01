#pragma once
#include "umumi.h"

#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/color_rect.hpp>
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/rich_text_label.hpp>
#include <godot_cpp/classes/scroll_container.hpp>
#include <godot_cpp/classes/v_box_container.hpp>

class DesteEkran;
class Esas;
class XeriteEkran;

/// Missiyadan əvvəl müzakirə: kəşfiyyat mənbəyi, dəstə, silah, sızma nöqtəsi, dəstək və hesablanan risk.
class PlanOtagi : public Control {
	GDCLASS(PlanOtagi, Control)

public:
	enum Bolme { KESF, DESTE, SILAH, GIRIS, HAVA, QRAFIKA, BOLME_SAY };
	struct Secenek { String ad, tesvir; };
	struct Sira {
		std::vector<Button *> duyme;
		std::vector<String> tesvir;
		Label *izah = nullptr;
	};
	XeriteEkran *xe = nullptr;
	DesteEkran *deste = nullptr;
	RichTextLabel *muzakire = nullptr, *risk = nullptr;
	ScrollContainer *sc = nullptr;
	Sira sira[BOLME_SAY];

	static PlanOtagi *yarat(Esas *oyun, Camera3D *kam);
	/// Sol hissə: xəritə və ya canlı dəstə
	void goster(bool deste_mi);
	void yenile();

	void _ready() override;
	void _exit_tree() override;

protected:
	static void _bind_methods() {}

private:
	Esas *oyun = nullptr;
	Camera3D *kam = nullptr;
	VBoxContainer *qutu = nullptr;
	ColorRect *fon = nullptr, *sag_fon = nullptr;
	Button *basla_d = nullptr;
	Button *rejim[2] = {};

	bool secilib(Bolme b, int i) const;
	int &secim(Bolme b);
	void sec(Bolme b, int i);
	void duz();
	void bas(const String &t, int olcu, const Color &c = R(.80, .72, .45));
	Label *metn(const String &t, int olcu, const Color &c);
	RichTextLabel *rich();
	void sira_qur(Bolme b, const std::vector<Secenek> &v);
	void xeriteden(const Vector2 &p);
};
