#pragma once
#include "canli.h"

#include <godot_cpp/classes/canvas_layer.hpp>
#include <godot_cpp/classes/color_rect.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/label.hpp>

class Dron;
class EkranFx;
class Esger;
class GulleSistemi;
class Hava;
class Hud;
class ManeeStansiyasi;
class Oyuncu;
class PlanOtagi;
class Topcu;
class Tustu;
class Gece;
class Xerite;
class XeriteEkran;

/// Oyunun axını: plan -> əməliyyat -> hesabat.
class Esas : public Node3D {
	GDCLASS(Esas, Node3D)

public:
	enum OyunHal { PLAN, OYUN, BITDI };
	enum Emr { IZLE, DUR, GET, BASDIR };
	enum KesfNov { PEYK, DRON, RADIO };
	enum RolNo { HUCUMCU, NISANCI, SNAYPER, TIBBCI, RABITECI, ISTEHKAMCI, ROL_SAY };
	struct Giris { String ad; Vector2 p; String tesvir; };
	struct Rol { String ad, silah, tesvir; };
	static constexpr int GIRIS_SAY = 4, DESTE_SAY = 4;
	static const Giris &GIRIS(int i);
	static const Rol &ROL(int i);
	static const String &DESTE(int i);

	/// Plandakı seçimlər
	struct Secim { std::vector<int> kesf{ PEYK, RADIO }; int deste = 3, silah = 0, giris = 1, hava = 0; }; ///< hava: Hava::Nov (sınaqlarda gündüz)
	/// Kəşf olunmuş hədəf: təxmini yer, xəta radiusu, vaxt
	struct Kesf { Vector3 p; double r = 0, t = 0; String ad; bool esger = true; };
	struct Pelenq { Vector2 p; double a, t; };
	struct Olcu { double a, t; bool manee; };
	struct Risk { double aciq, uz; int say; double risk; };

	OyunHal hal = PLAN;
	double vaxt = 0;
	Xerite *xerite = nullptr;
	Hava *hava = nullptr;
	GulleSistemi *gulleler = nullptr;
	Topcu *topcu = nullptr;
	Tustu *tustu = nullptr;
	EkranFx *fx = nullptr;
	Gece *gece = nullptr;
	ManeeStansiyasi *kecid = nullptr;
	Oyuncu *oyuncu = nullptr;
	Dron *dron = nullptr;
	std::vector<Esger *> esgerler;
	Secim secim;
	std::vector<int> rollar{ HUCUMCU, NISANCI, TIBBCI, RABITECI };
	HashMap<uint64_t, Kesf> kesf;
	std::vector<Pelenq> pelenq;
	std::vector<Olcu> olculer;
	Vector3 isare = V_SONSUZ;      ///< xəritədə qoyulan işarə
	std::vector<bool> yol_aciq;    ///< seçilmiş yolun görünən hissələri
	CanvasLayer *ui = nullptr;
	Hud *hud = nullptr;
	PlanOtagi *plan = nullptr;
	XeriteEkran *xe = nullptr;
	ColorRect *son = nullptr;      ///< hesabat ekranı
	bool ates_icaze = false, dron_baxis = false, pelenq_rejim = false;
	int top_qalan = 3, dron_say = 1;
	String meqsed;

	// axın
	void basla();
	void yeniden();
	void bitir(bool qelebe);
	void mesaj(const String &kim, const String &metn);

	// qüvvələr
	std::vector<Esger *> dusmenler() const;
	std::vector<Canli *> bizimkiler() const;
	std::vector<Canli *> dusmen_hedefleri() const;
	std::vector<Canli *> canlilar() const;
	std::vector<Esger *> deste_doyuscu() const; ///< dəstənin döyüşə bilən üzvləri
	/// Verilmiş yerin 15 m yaxınında bu rolda sağ döyüşçü
	Esger *yaxin_rol(int rol, const Vector3 &p) const;
	double rabite_db(const Vector3 &p) const;

	// plan
	void kesfiyyat();
	std::vector<Vector2> plan_yolu(int i) const;
	/// Risk: yolun hər 12 m-i məlum düşmən mövqelərindən görünürmü (real görünüş xətti)
	Risk risk_hesabla(int i = -1);
	String muzakire();
	static String kulek_adi();

	// dəstək
	void topcu_cagir();
	void dron_rejimi(bool x);
	void dron_itdi();
	void dron_qayitdi();
	void xerite_ac(bool x);
	void emr(Emr x);
	void yuk_qoy();
	/// Yalnız REB qalıb: qələbə üçün onu söndürmək lazımdır
	bool reb_qalib() const;
	bool reb_yaxin() const; ///< oyunçu aparatın yanındadır, əl ilə söndürə bilər
	static constexpr double REB_SAN = 2.5;
	double reb_t = 0; ///< F düyməsinin saxlandığı vaxt
	void sualanma(const Vector3 &p, const char *tip);

	// hadisələr
	void gulle_kecdi(const Vector3 &a, const Vector3 &b, Canli *s);
	void ates_sesi(const Vector3 &p, Canli *s);
	void sesi_yay(const Vector3 &p, double r);
	void partlayis_oldu(const Vector3 &p);
	void heyecan(const Vector3 &p, Esger *m);
	void kesf_et(Esger *e);
	void itki(Esger *e);

	void _ready() override;
	void _physics_process(double dt) override;
	void _unhandled_input(const Ref<InputEvent> &e) override;

protected:
	static void _bind_methods() {}

private:
	Label *fasile = nullptr;
	static constexpr double HUSSUZ_GOZLE = 4.0; ///< huşsuz komandirin əvəz olunmasına qədər, s
	int itkiler = 0, yaralilar = 0, ilk_say = 0, bizi_tapdi = 0;
	bool reb_xeber = false;
	double hal_t = 0;     ///< jurnala yazılan vəziyyətin sayğacı
	int64_t en_kadr = 0;  ///< son yazıdan bəri ən uzun kadr, ms
	int64_t son_kadr = 0; ///< axırıncı fizika kadrının real vaxtı, ms
	double hussuz_t = 0, basladi = 0, son_atis = 0, son_yer_t = -99.0, pelenq_t = 0, yoxla_t = 0;

	Gorev qur();
	void hal_yaz();
	void dusmen(const Vector3 &p, double yaw, const std::vector<Vector2> &marsrut = {}, bool sabit = false, bool dolan = false, const char *silah = "AKM");
	void dusmen_yarat();
	void fasile_ver(bool x);
	Vector3 baxilan() const;
	void olc(const Vector3 &p, bool manee);
	void bizi_esit();
	void yoxla();
	bool ayiq_mi() const;
	void evez();
};
