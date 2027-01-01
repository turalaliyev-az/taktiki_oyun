#include "manee.h"

#include "esas.h"
#include "gulle_sistemi.h"
#include "muhit.h"
#include "xerite.h"

void ManeeStansiyasi::_ready() {
	Xerite *x = oyun->xerite;
	StaticBody3D *b = x->qutu(get_global_position() + V(0, .75, 0), V(1.1, 1.5, .8), Mat::POLAD, "polad");
	b->set_meta(SN("hedef"), this);
	b->set_meta(SN("yekpare"), true);
	auto gor = [&](const std::vector<Tir> &t, const char *mat) { gorunen_cisim(this, Muhit::tirler(t), x->material(mat)); };

	// üçbucaqlı qəfəs dirək (10 m) və dartma trosları
	const Vector3 ku = V(0, 0, -.95);
	const double H = 10.0;
	std::vector<Tir> d;
	Vector3 k[3];
	for (int i = 0; i < 3; i++) {
		k[i] = ku + V(std::cos(TAU * i / 3), 0, std::sin(TAU * i / 3)) * .20;
		d.push_back({ k[i], k[i] + V(0, H, 0), .035 });
	}
	for (int j = 0; j < 25; j++)
		for (int i = 0; i < 3; i++) {
			d.push_back({ k[i] + V(0, j * .4, 0), k[(i + 1) % 3] + V(0, (j + 1) * .4, 0), .012 });
			d.push_back({ k[i] + V(0, j * .4, 0), k[(i + 1) % 3] + V(0, j * .4, 0), .012 });
		}
	gor(d, "cerceve");
	std::vector<Tir> tr;
	for (int i = 0; i < 3; i++) {
		double a = TAU * i / 3 + .5;
		for (double h : { 5.0, 9.4 }) tr.push_back({ ku + V(std::cos(a), 0, std::sin(a)) * 3.0, ku + V(0, h, 0), .010 });
	}
	// loqoperiodik antenalar (müxtəlif diapazonlar) və şaquli antenalar
	std::vector<Tir> an;
	for (int i = 0; i < 3; i++) {
		double a = TAU * i / 3 + .2;
		Vector3 o = V(std::cos(a), 0, std::sin(a)), y = V(0, 9.7 - i * .75, 0) + ku;
		an.push_back({ y, y + o * 1.7, .035 });
		for (int j = 0; j < 11; j++) {
			double L = .62 * std::pow(.86, j);
			Vector3 m = y + o * (.25 + 1.4 * (1 - std::pow(.86, j)) / .81);
			an.push_back({ m - V(0, L, 0), m + V(0, L, 0), .010 });
		}
	}
	for (int i = 0; i < 4; i++) {
		double a = TAU * i / 4;
		an.push_back({ V(std::cos(a) * .45, 1.5, std::sin(a) * .30), V(std::cos(a) * .47, 3.4, std::sin(a) * .32), .014 });
	}
	an.push_back({ ku + V(0, H, 0), ku + V(0, H + 2.4, 0), .022 });
	gor(an, "polad");
	gor(tr, "qara");
	// aparat bloku: üz paneli, ventilyasiya, kabellər
	std::vector<Tir> p;
	for (int i = 0; i < 4; i++) {
		p.push_back({ V(-.48, .38 + i * .32, .405), V(.48, .38 + i * .32, .405), .025 });
		for (double a : { -.33, -.11, .11, .33 }) p.push_back({ V(a, .46 + i * .32, .40), V(a, .46 + i * .32, .43), .05 });
	}
	for (int s : { -1, 1 }) p.push_back({ V(s * .50, .1, .41), V(s * .50, 1.45, .41), .035 });
	p.push_back({ V(.2, .05, -.4), ku + V(0, .05, 0), .05 });
	p.push_back({ V(.56, .5, 0), V(1.5, .03, .4), .04 });
	gor(p, "qara");
	// generator
	x->gor(this, V(1.75, .45, .45), V(1.1, .75, .65), "polad2");
	x->gor(this, V(1.75, .05, .45), V(1.3, .10, .75), "qara");
	x->gor(this, V(2.05, .98, .30), V(.07, .45, .07), "qara");
}

void ManeeStansiyasi::vuruldu(const Gulle &b) {
	if (Maneler::derinlik(b.d, Mat::POLAD, b.v.length()) <= .003) return;
	if (--can <= 0) son();
}

void ManeeStansiyasi::son() {
	if (!isleyir) return;
	isleyir = false;
	oyun->gulleler->toz_at(get_global_position() + V(0, 1.5, 0), V_UST, Mat::POLAD, 3);
	if (sondu) sondu();
}
