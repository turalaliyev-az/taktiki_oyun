#pragma once
#include "canli.h"

#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/global_constants.hpp>
#include <godot_cpp/classes/image.hpp>

class Esas;
class Esger;
class Oyuncu;

/// Avtomatik sınaqlar: oyun `-- <ad> [arqumentlər]` ilə açılanda işləyir (sina.sh bunları çağırır).
class Sinaq : public Node {
	GDCLASS(Sinaq, Node)

public:
	static Sinaq *yarat(Esas *oyun);
	void _ready() override;

protected:
	static void _bind_methods() {}

private:
	Esas *oyun = nullptr;
	int sehv = 0;
	int hava = 0; ///< `hava=N` arqumenti: Hava::Nov
	std::vector<Ref<Image>> kadr; ///< görünüş vərəqinin şəkilləri

	// alətlər
	Gorev gozle(double san);
	void yoxla(const String &ad, bool ok, const String &elave = String());
	void bitdi();                                      ///< səhv sayını yaz və çıx
	Gorev bas(Key k, double san = 0);                  ///< düyməni bas və burax
	Gorev sic(MouseButton d, double san = .05);
	void sican(MouseButton d, bool basili);
	std::vector<Esger *> deste() const;                ///< dəstə üzvləri (həlak olanlar da)
	int doyusen() const;                               ///< döyüşən düşmən sayı
	void dusmenler_dursun(bool dursun = true);
	void irelile(const Vector2 &p);                    ///< dəstəni verilmiş yerə göndər
	Esger *esger_qoy(int teref, const String &ad, const String &silah, const Vector3 &p, int model = -1);
	Camera3D *kamera(double fov);
	static void ver(Oyuncu *o, const String &silah);   ///< oyunçuya silah ver
	static void dolu(Oyuncu *o);                       ///< silahı atışa hazırla

	// sınaqlar
	Gorev hucum(int giris);
	Gorev beyin(int giris, String kim);
	Gorev fizika();
	Gorev desme();
	Gorev oyuncu();
	Gorev silah();
	Gorev nisangah();
	Gorev seri(String silah);
	Gorev plan();
	Gorev rol();
	Gorev diger();
	Gorev donma(int toxum);
	Gorev hussuz();
	Gorev nisan();
	Gorev tekrar();
	Gorev gece();
	Gorev reb();
	Gorev xerite_xulase();
	Gorev poza_xulase();

	// görünüş
	Gorev cek(String qovluq, String ad);
	Gorev al(double olcek = .5);
	void vereq(const String &yol, int sutun);
	Gorev deste_sekli(String q);
	Gorev foto(String q);
	Gorev kino(String ne, int sira);
	Gorev kino_ates();
	Gorev kino_doyus();
	Gorev kino_deste();
	Gorev kino_dusmen(int sira);
	Gorev gorunus(String q, String ne);
	Gorev qol(String q);
	Gorev qol_daraq(std::vector<double> anlar, bool bos);
	Gorev duruslar(String q);
	Gorev olum(String q);
	Gorev muhit(String q);
	Gorev hava_sekli(String q);
	Gorev effekt(String q);
	Gorev gece_sekli(String q);
	Gorev ilk_defe();
	Gorev orta_isiq(Array *cixis);
};
