#pragma once
#include "canli.h"
#include "govde.h"
#include "tutus.h"

#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/capsule_shape3d.hpp>
#include <godot_cpp/classes/character_body3d.hpp>
#include <godot_cpp/classes/directional_light3d.hpp>
#include <godot_cpp/classes/fast_noise_lite.hpp>
#include <godot_cpp/classes/input_event.hpp>

class Esas;
class YerSilah;

/// Birinci şəxs: kütlədən asılı hərəkət, yorğunluq, nəfəs, impulsdan hesablanan geri təpmə, real sıfırlama.
class Oyuncu : public CharacterBody3D, public Canli {
	GDCLASS(Oyuncu, CharacterBody3D)

public:
	static constexpr double FOV = 58.0;
	/// Daşınan silah. lule: lülədəki güllənin növü (boş: atılıb)
	struct Slot { String ad, lule; Daraq daraq; std::vector<Daraq> ehtiyat; bool avto = false; int sifir = 100; };
	/// Gedən daraq dəyişmə
	struct Dol {
		bool var = false;
		double u = 0, T = 1;
		bool bos = false;
		Daraq yeni;
		bool cixdi = false, oturdu = false, bagla = false;
		explicit operator bool() const { return var; }
	};

	String silah = "M4A1";
	const Silah *S = nullptr;
	std::vector<Slot> slotlar;
	int sl = 0;
	Dol dol;
	Node3D *bas = nullptr;
	Camera3D *kam = nullptr;
	Node3D *model = nullptr, *qol_k = nullptr;
	SilahHisse hisse;
	int qumbara = 3, tustu_say = 2, yuk_say = 2;
	bool avto = true;
	int sifir = 100;
	double sifir_b = 0; ///< nişangahın lüləyə bucağı
	int durus = 0;
	double hund = 1.66, meyl = 0;
	bool nisan = false, nisan_qal = false;
	double nisan_k = 0, qk = 0;
	Vector2 tepme, tepme_v;  ///< geri təpmənin bucağı (x: yan, y: yuxarı) və sürəti
	double yorgun = 0, basqi = 0, sari_t = 0;
	double surgu_t = -1;
	bool tetik = false;
	bool lazer = false;
	Vector3 lazer_p = V_SONSUZ;
	double lazer_m = 0;
	bool idare = true;

	static Oyuncu *yarat(Esas *oyun, const String &silah);
	static Slot yeni_slot(const String &silah);
	void sec(int i); ///< silahı ələ al
	void sifirla(int m);
	void deyis(int i);
	void doldur(const String &nov = String());
	void nov_deyis(); ///< adi / zirehdeşən
	void gotur();
	YerSilah *yaxin_silah();
	int say_nov(const String &nov) const;
	void atis_cehdi(bool ilk);
	Vector2 silah_ferqi() const { return (tepme + sirg) * (1.0 - kam_payi()); }
	/// Güllənin çıxma istiqaməti: kamera + silahın kameraya nisbətən yayınması + sıfırlama bucağı
	Vector3 istiqamet() const;

	bool canli() override { return !beden.olu; }
	Vector3 goz() override { return get_global_position() + V(0, hund, 0); }
	Vector3 merkez() override { return get_global_position() + V(0, hund * .7, 0); }
	double sahe() override;
	Vector3 suret() override { return get_velocity(); }
	void bastir(double x) override { basqi = minf(basqi + x, 1.5); }
	void dalga(double kpa, const Vector3 &p) override;
	void zirehe(double enerji, const Gulle &b) override;
	void vuruldu(const Gulle &b, int zona, const Vector3 &impuls, const Vector3 &p) override;

	void _unhandled_input(const Ref<InputEvent> &e) override;
	void _physics_process(double dt) override;

protected:
	static void _bind_methods() {}

private:
	friend class Sinaq; ///< avtomatik sınaqlar
	struct Zerbe { double t, om, g; }; ///< gözləyən mexaniki zərbə: qalan vaxt, bucaq impulsu, geri impulsu

	Esas *oyun = nullptr;
	CollisionShape3D *cs = nullptr;
	Ref<CapsuleShape3D> kapsul;
	Skelet qs;
	double surgu_g = 0, dey_t = 0;
	int dey_hedef = -1;
	double at_t = -1;
	bool atildi = false, at_tustu = false; ///< at_tustu: atılan tüstü qumbarasıdır
	double nisan_bas = -1;
	Vector2 gecik, sirg;
	double teti_k = 0, egil = 0, geri = 0, geri_v = 0;
	double nefes_t = 0, nefes_borc = 0, ates_t = 0, addim = 0, yuk = 0, t = 0;
	std::vector<Zerbe> zrb;
	double burul = 0, burul_v = 0; ///< silahın lülə oxu ətrafında burulması
	Vector2 yer_, yer_v;           ///< yana-yuxarı yerdəyişmə
	double sars = 0, son_at = -9, yigi = 0, otaq_t = 0, yan_e = 0;
	int salvo = 0;
	DirectionalLight3D *gun = nullptr;
	double gun_h = 1;
	Ref<FastNoiseLite> kuy;
	Vector3 mp = V(.11, -.5, -.2), mr;

	void qollar();
	void nisan_dugme(bool basildi);
	void gilz_at(const String &nov);
	double kam_payi() const { return S->optikali() && nisan_k > .9 ? 1.0 : .45; }
	const char *addim_sesi();
	void akustika(double dt);
	void sari(double dt, bool basili);
	void silah_yenile(double dt, bool tut, double hiz, bool qac);
	void model_yenile(double dt, double hiz, bool qac);
	void mexanizm(double dt);
	void lazer_yenile();
};
