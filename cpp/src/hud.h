#pragma once
#include "balistika.h"
#include "beden.h"

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/noise_texture2d.hpp>

class Esas;
class Oyuncu;

/// Ekran göstəriciləri: nişan, optika toru, atəş kartı, kompas, silah, yaralar, dəstə, pelenq, dron görüntüsü.
class Hud : public Control {
	GDCLASS(Hud, Control)

public:
	struct Mesaj { String kim, metn; double t; };
	std::vector<Mesaj> mesajlar;
	double z = 0; ///< zərbə qızartısı
	bool komek = true;
	std::vector<Balistika::Setir> dope; ///< cari silahın atəş kartı

	static Hud *yarat(Esas *oyun);
	void zerbe(double x) { z = maxf(z, x); }
	void mesaj(const String &kim, const String &metn);

	void _ready() override;
	void _process(double dt) override;
	void _draw() override;

protected:
	static void _bind_methods() {}

private:
	Esas *oyun = nullptr;
	Ref<NoiseTexture2D> kuy_t;
	String dope_s;

	void yaz(const Vector2 &p, const String &s, int olcu = 15, const Color &c = R(.92, .94, .90), HorizontalAlignment h = HORIZONTAL_ALIGNMENT_LEFT, double en = -1);
	void duz(const Rect2 &r, const Color &c) { draw_rect(r, c); }
	void nisangah(Oyuncu *o, const Vector2 &m, double ppr);
	void optika(const Vector2 &m, double ppr, Oyuncu *o);
	void kompas(Oyuncu *o, const Vector2 &m);
	void silah(Oyuncu *o);
	void beden(const Vector2 &p, Beden &b, Oyuncu *o);
	void pelenq(const Vector2 &p);
	void dron(const Vector2 &m);
	void deste(Oyuncu *o);
	void mesaj_ciz();
	void komek_ciz();
};
