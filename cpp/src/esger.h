#pragma once
#include "canli.h"
#include "govde.h"
#include "xerite.h"

#include <godot_cpp/classes/character_body3d.hpp>

class Esas;

/// Süni intellekt. Döyüş dövrü: diksinmə -> örtüyə qaçış -> gizlənmə -> çıxıb atəş -> geri çəkilmə -> yer dəyişmə / hücum / yandan dolanma / axtarış.
/// Hər iki tərəf eyni davranışdan, eyni ballistika və anatomiyadan istifadə edir.
class Esger : public CharacterBody3D, public Canli {
	GDCLASS(Esger, CharacterBody3D)

public:
	/// Vəziyyət: növbə, şübhə, döyüş, təslim, yerdə (yaralı); dəstədə: komandirin arxasınca, mövqedə, göstərilən yerə
	enum Hal { NOVBE, SUBHE, DOYUS, TESLIM, YERDE, IZLE, DUR, GET, HAL_SAY };
	/// Döyüş fazası
	enum Faza { YOX, DIKS, QAC, GIZLI, PIK, ATES, QAYIT, ACIQ, AXTAR, AT, QACQ, YOXLA, FAZA_SAY };
	enum Rol { ORTUK, ROL_DOLAN };
	static const char *hal_adi(Hal h);
	static const char *faza_adi(Faza f);

	String silah = "AKM";
	int ehtiyat = 4, daraq = 30;
	Hal hal = NOVBE;
	Faza fe = YOX;
	double fe_t = 0;
	std::vector<Vector3> marsrut;
	bool sabit = false; ///< qüllədəki kimi yerindən tərpənmir
	Rol rol = ORTUK;
	int sira = 0;
	int vezife = -1, yuk_say = 0; ///< dəstədəki rol (Esas::ROL)
	double baxis = 0;             ///< silahın (nişanın) istədiyi dünya bucağı, gövdə onun arxasınca dönür
	double meyl = 0;
	int durus = 0;
	HashMap<uint64_t, double> gorme; ///< hədəf -> nə qədər seçilib (1: görünür)
	uint64_t hedef = 0;
	bool gorur = false;
	Vector3 son_yer = V_SONSUZ; ///< düşmənin bilinən son yeri
	double son_vaxt = -99.0;
	double basqi = 0; ///< basdırılma: yaxından keçən güllələr
	int salvo = 0;
	double doldur_t = 0, nisan_t = 0, ates_t = 0;
	Movqe mvq; ///< tutduğu və ya getdiyi mövqe
	bool nis = false;
	Vector3 emr_yer = V_SONSUZ, basdir_yer = V_SONSUZ, tut_yer = V_SONSUZ, yol_hedef = V_SONSUZ;
	double basdir_t = 0, yerde_t = 0;
	int qum = 0; ///< qumbara
	static double son_q; ///< son qumbaranın vaxtı (hamı üçün)

	static Esger *yarat(Esas *oyun, int teref, const String &ad, const String &silah, int model = -1);
	/// Atıcının bildiyi atəş cədvəli
	static void cedvel_qur(const String &patron);
	struct Ucus { double dusme, vaxt; };
	static Ucus ucus(const String &patron, double mesafe);

	bool canli() override { return !beden.olu && hal != TESLIM; }
	bool doyuscu() { return canli() && !beden.hussuz && hal != YERDE; }
	Vector3 goz() override;
	Vector3 merkez() override;
	double sahe() override;
	Vector3 suret() override { return get_velocity(); }
	double baxis_al(double) override { return baxis; }
	void bastir(double x) override;
	void dalga(double kpa, const Vector3 &p) override;
	void zirehe(double enerji, const Gulle &b) override;
	void vuruldu(const Gulle &b, int zona, const Vector3 &impuls, const Vector3 &p) override;
	Esger *esger() override { return this; }

	/// Təhlükə xəbəri: mövqe + qeyri-müəyyənlik (m)
	void xeber(const Vector3 &p, double xeta = 0);
	void teslim_ol();
	void oldu(const Vector3 &impuls, int zona, const Vector3 &p);
	void _physics_process(double dt) override;

protected:
	static void _bind_methods() {}

private:
	friend class Sinaq; ///< avtomatik sınaqlar
	enum Taktika { IRELI, BASDIR, DOLAN, MUDAFIE };

	Esas *oyun = nullptr;
	CollisionShape3D *cs = nullptr;
	size_t mi = 0;
	std::vector<Vector3> yolu;
	size_t yi = 0;
	int salvo_m = 3;
	double bax_t = 0, dus_t = 0, radio_t = 0;
	bool bildirildi = false;
	double mualice_t = 0, surunme = 0, yer_min = 0;
	int pik_say = 0, pik_maks = 3, pik_d = 0, gz_say = 0;
	double goz_t = 0, dur_t = 0, ev_y = 0;
	Vector3 axt = V_SONSUZ, ev = V_SONSUZ;
	bool temas_ = false, atilib = false, don_ = false, gedir = false;
	Vector3 qv, ayril;
	int son_hal = -1;
	double ad_m = 0;

	void menbe(const Gulle &b);
	void yixil(const Vector3 &impuls = Vector3(), int zona = QARIN, const Vector3 &p = V_SONSUZ);
	Vector3 yerde(double dt);
	int yara_zona();
	std::vector<Canli *> dusmenler() const;
	std::vector<Canli *> yoldaslar() const;

	void don(double dt, double hiz);
	void bax(double dt);
	void yaxin();
	void radio(double dt);
	void kec(Faza f, double t) { fe = f; fe_t = t; }
	double mes(const Vector3 &p) const { return xz(p - get_global_position()).length(); }
	bool catdi(const Vector3 &p, double r) const { return mes(p) < r; }
	double yaw(const Vector3 &p) const;
	Vector3 dusun(double dt);

	Vector3 novbe();
	void sohbet(const Esger *k);
	Vector3 subhe();

	Taktika taktika() const;
	Vector3 doyus(double dt);
	void qerar();
	double xal(const Vector3 &p) const;
	Movqe movqe_tap(const Vector3 &merkez, double r);
	int hereketde() const;
	int axtaran() const;
	bool acigam(double h) const;
	bool qumbara_hazir(double uz, double yas);

	Vector3 dayaq_yer() const;
	Vector3 dost(double dt);
	Canli *yarali() const;
	Vector3 mualice(Canli *x, double dt);

	Vector3 addimla(const Vector3 &p, double hiz) const;
	Vector3 yeri(const Vector3 &p, double hiz);
	void doldur();
	void nisan(double dt);
	void ates(double dt);
};
