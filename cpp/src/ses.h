#pragma once
#include "umumi.h"

#include <godot_cpp/classes/audio_effect_low_pass_filter.hpp>
#include <godot_cpp/classes/audio_stream_player.hpp>
#include <godot_cpp/classes/audio_stream_player3d.hpp>

/// Atəş, zərbə, addım və mexanizm səsləri real yazılardan hazırlanıb (CC0, mənbələr OXU.md-də), qalanları proqramda sintez olunur.
/// Uzaq səslər 340 m/s ilə gecikir, hava yüksək tezlikləri udur, divar arxasından gələn səs boğulur, tavan altında otaq əks-sədası olur.
/// Avtomatik yüklənən düyündür (ses.tscn), çağırışlar statikdir: Ses::cal(...)
class Ses : public Node {
	GDCLASS(Ses, Node)

public:
	static double otaq; ///< tavan altındayıq (0..1)
	static double kar;  ///< müvəqqəti karlıq (0..1)

	static Vector3 dinleyici();
	/// Fəzada səs. db: gücü, olcu: eşidilmə ölçüsü (m), tz: ton, bogul: maneə arxasında
	static void cal(const String &ad, const Vector3 &p, double db = 0, double olcu = 6, double tz = 1, bool bogul = false);
	/// Atəş: yaxında kəskin zərbə, orta məsafədə sahə əks-sədası, uzaqda yalnız alçaq gurultu
	static void ates(const String &patron, const Vector3 &p, bool oz);
	static void partlayis(const Vector3 &p, double db = 0);
	/// Yersiz (qulaqda) səs
	static void ui(const String &ad, double db = -8, double tz = 1);
	/// Daimi fon (külək, yağış, gecə). Tavan altında boğulur. db < -60: sus
	static void fon(const String &ad, double db);
	static void fon_sus(); ///< bütün fonlar susur (yeni əməliyyat, başqa hava)
	static PackedStringArray calinan_fon(); ///< indi eşidilən fonlar (sınaq üçün)
	static Ref<AudioStream> axin(const String &ad);
	static const HashMap<String, Ref<AudioStream>> &hamisi(); ///< bütün səslər (sınaq üçün)

	void _ready() override;
	void _process(double dt) override;
	void _exit_tree() override;

protected:
	static void _bind_methods() {}

private:
	struct Novbe { double t; String ad; Vector3 p; double db, o, tz, d; bool b; };
	using Dalga = std::vector<float>;
	static Ses *o;

	HashMap<String, Ref<AudioStream>> s;
	HashMap<String, int> say, son;
	std::vector<AudioStreamPlayer3D *> hovuz;
	std::vector<AudioStreamPlayer *> hovuz2, hovuz3; ///< hovuz3: öz silahımız, quyruqlar bir-birini kəsmir
	size_t ix = 0, ix2 = 0, ix3 = 0;
	std::vector<Novbe> novbe;
	double t = 0;
	Ref<AudioEffectLowPassFilter> kf, ff; ///< karlıq, fon süzgəci
	HashMap<String, AudioStreamPlayer *> fonlar;

	void yukle_ses(const String &ad);
	String sec(const String &ad); ///< variantlardan biri, ardıcıl təkrar olmadan
	void yarat(const String &ad, double uz, const std::function<void(Dalga &)> &f);
	void dongu(const String &ad, double uz, const std::function<void(Dalga &)> &f); ///< tikişsiz təkrarlanan səs
	void sintez();
	void sintez_fon();
	bool bagli(const Vector3 &p) const;
};
