#pragma once
#include "umumi.h"

class Esas;

/// 155 mm batareya, 8.4 km uzaqda. Atəş həlli mərminin real trayektoriyasını inteqrasiya edir, səpələnmə
/// başlanğıc sürət (σ 1.1 m/s) və bucaq xətalarından yaranır, əl ilə qoyulmur.
class Topcu : public Node3D {
	GDCLASS(Topcu, Node3D)

public:
	struct Mermi { double t; Vector3 p; bool fit; Vector3 yon; };
	struct Ucus { double mesafe, yan, vaxt; };
	static constexpr double V0 = 565.0;

	Esas *oyun = nullptr;
	Vector3 batareya = V(-3100, 60, -7800);
	std::vector<Mermi> ucusda;

	Topcu();
	static Ucus trayektoriya(double yuks, double v0, double y0, double y1, double dt = .1);
	/// Verilmiş məsafə üçün lülə bucağı (kəsən üsulu)
	static double hell(double mesafe, double y0, double y1);
	/// -> ilk mərminin düşmə vaxtı (s)
	double ates_ac(const Vector3 &hedef, int say, double yayli = 7.0);
	void duzelis() { xeta *= .2f; }
	/// sayi: qəlpə sayı (0 = 155 mm üçün polad kütləsindən hesablanır)
	void partlat(const Vector3 &p, double tnt, double polad, int sayi = 0);
	void _physics_process(double dt) override;

protected:
	static void _bind_methods() {}

private:
	Vector2 xeta; ///< meteo xətası (m): düzəlişlə azalır
};
