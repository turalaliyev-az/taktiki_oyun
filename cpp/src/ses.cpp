#include "ses.h"

#include "balistika.h"
#include "sua.h"

#include <godot_cpp/classes/audio_effect_hard_limiter.hpp>
#include <godot_cpp/classes/audio_effect_reverb.hpp>
#include <godot_cpp/classes/audio_server.hpp>
#include <godot_cpp/classes/audio_stream_wav.hpp>
#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/viewport.hpp>

Ses *Ses::o = nullptr;
double Ses::otaq = 0;
double Ses::kar = 0;

namespace {
constexpr int HZ = 32000;
struct Cox { const char *ad; int say; };
constexpr Cox COX[] = { { "metal", 5 }, { "das", 5 }, { "agac", 4 }, { "suse", 4 }, { "torpaq", 4 }, { "beden", 4 }, { "addim", 4 }, { "addimb", 4 }, { "addimt", 3 }, { "saqqilti", 4 }, { "fit", 3 } };
constexpr const char *TEK[] = { "daraq_cix", "daraq_otur", "surgu", "surgu_ac", "toxunma", "klik", "daraq_dus", "partlayis", "partlayis_u", "top_uzaq" };
constexpr const char *PAT[] = { "5.56", "7.62x39", "7.62x51", "7.62x54R", "338", "9x19" };
constexpr Cox MESAFE[] = { { "_y", 4 }, { "_o", 3 }, { "_u", 3 } };

using Dalga = std::vector<float>;
struct Mod { double tezlik, guc, sonme; };

/// Rezonator rekursiyası: y[n] = 2r·cos(w)·y[n-1] - r²·y[n-2]
void modlar(Dalga &b, std::initializer_list<Mod> modl) {
	for (const Mod &m : modl) {
		const double w = TAU * m.tezlik / HZ, r = std::exp(-m.sonme / HZ), c = 2.0 * r * std::cos(w), r2 = r * r;
		double y1 = 0, y2 = -m.guc * std::sin(w);
		for (float &x : b) {
			double y = c * y1 - r2 * y2;
			y2 = y1;
			y1 = y;
			x = float(x + y);
		}
	}
}
/// Süzülmüş küy, alc: 0..1 kəsmə
void kuy(Dalga &b, size_t uz, double guc, double son, double alc) {
	double y = 0, e = guc;
	const double r = std::exp(-son / HZ);
	for (size_t i = 0; i < std::min(b.size(), uz); i++) {
		y += alc * (randf_range(-1, 1) - y);
		b[i] = float(b[i] + y * e);
		e *= r;
	}
}
} // namespace

// ---------- hazırlıq ----------
void Ses::_ready() {
	o = this;
	otaq = kar = 0;
	set_process_mode(PROCESS_MODE_ALWAYS);
	// şinlər: Master (məhdudlaşdırıcı + karlıq süzgəci), otaq (tavan altında əks-səda)
	AudioServer *as = AudioServer::get_singleton();
	kf.instantiate();
	kf->set_cutoff(20000);
	as->add_bus_effect(0, kf);
	Ref<AudioEffectHardLimiter> hl = yeni<AudioEffectHardLimiter>();
	hl->set_ceiling_db(-.5);
	hl->set_pre_gain_db(2.0);
	as->add_bus_effect(0, hl);
	as->add_bus();
	as->set_bus_name(1, "otaq");
	as->set_bus_send(1, SN("Master"));
	Ref<AudioEffectReverb> rv = yeni<AudioEffectReverb>();
	rv->set_room_size(.55);
	rv->set_damping(.35);
	rv->set_wet(.34);
	rv->set_dry(.9);
	rv->set_predelay_msec(12);
	as->add_bus_effect(1, rv);
	as->add_bus();
	as->set_bus_name(2, "fon");
	as->set_bus_send(2, SN("Master"));
	ff.instantiate();
	ff->set_cutoff(16000);
	as->add_bus_effect(2, ff);

	for (int i = 0; i < 72; i++) {
		AudioStreamPlayer3D *p = memnew(AudioStreamPlayer3D);
		p->set_attenuation_model(AudioStreamPlayer3D::ATTENUATION_INVERSE_DISTANCE);
		p->set_max_db(3);
		p->set_panning_strength(1.3);
		add_child(p);
		hovuz.push_back(p);
	}
	for (int i = 0; i < 14; i++) hovuz2.push_back(dugum_yarat<AudioStreamPlayer>(this));
	for (int i = 0; i < 24; i++) hovuz3.push_back(dugum_yarat<AudioStreamPlayer>(this));

	for (const Cox &c : COX) {
		say[c.ad] = c.say;
		for (int i = 0; i < c.say; i++) yukle_ses(String(c.ad) + itos(i));
	}
	for (const char *a : TEK) yukle_ses(a);
	for (const char *p : PAT)
		for (const Cox &m : MESAFE) {
			String ad = String(p) + m.ad;
			say[ad] = m.say;
			for (int i = 0; i < m.say; i++) yukle_ses(ad + itos(i));
		}
	sintez();
	sintez_fon();
	s["daraq"] = s["daraq_otur"];
}

void Ses::_exit_tree() {
	if (o == this) o = nullptr;
}

void Ses::yukle_ses(const String &ad) { s[ad] = yukle<AudioStream>(String("res://ses/") + ad + ".wav"); }

String Ses::sec(const String &ad) {
	if (s.has(ad)) return ad;
	const int *nn = say.getptr(ad);
	const int n = nn ? *nn : 3;
	int i = int(randi() % n);
	const int *k = son.getptr(ad);
	if (n > 1 && k && *k == i) i = (i + 1) % n;
	son[ad] = i;
	return ad + itos(i);
}

Ref<AudioStream> Ses::axin(const String &ad) { return o ? o->s[ad] : Ref<AudioStream>(); }
const HashMap<String, Ref<AudioStream>> &Ses::hamisi() { return o->s; }

// ---------- sintez ----------
void Ses::yarat(const String &ad, double uz, const std::function<void(Dalga &)> &f) {
	const int n = int(uz * HZ);
	Dalga b(n, 0.f);
	UtilityFunctions::seed(UtilityFunctions::hash(ad));
	f(b);
	double m = .001;
	for (float x : b) m = maxf(m, absf(x));
	PackedByteArray by;
	by.resize(n * 2);
	uint8_t *w = by.ptrw();
	for (int i = 0; i < n; i++) {
		int16_t q = int16_t(b[i] / m * 30000.0 * minf(1.0, double(n - i) / 400.0));
		w[i * 2] = uint8_t(q & 0xFF);
		w[i * 2 + 1] = uint8_t((q >> 8) & 0xFF);
	}
	Ref<AudioStreamWAV> v = yeni<AudioStreamWAV>();
	v->set_format(AudioStreamWAV::FORMAT_16_BITS);
	v->set_mix_rate(HZ);
	v->set_data(by);
	s[ad] = v;
}

void Ses::sintez() {
	for (int v = 0; v < 3; v++) {
		yarat(String("su") + itos(v), .5, [v](Dalga &b) {
			kuy(b, b.size(), 2.0, 16, .35);
			modlar(b, { { 380.0 + v * 90, .8, 25 } });
		});
		yarat(String("rikoset") + itos(v), .7, [v](Dalga &b) {
			const double f0 = 3300.0 - v * 500;
			double ph = 0;
			for (size_t i = 0; i < b.size(); i++) {
				double t = double(i) / HZ;
				ph += TAU * (f0 * std::exp(-t * 1.9) + 60 * std::sin(t * 95)) / HZ;
				b[i] = float((std::sin(ph) + .35 * std::sin(ph * 2.02)) * std::exp(-t * 5.5) * minf(1, t * 90));
			}
			kuy(b, 400, 1.4, 260, .95);
		});
		yarat(String("gilz") + itos(v), .4, [v](Dalga &b) {
			const double vur[3][2] = { { 0.0, 1.0 }, { .085 + v * .02, .5 }, { .15 + v * .03, .3 } };
			for (const auto &q : vur) {
				const int i0 = int(q[0] * HZ);
				for (double f : { 3900.0 + v * 450, 6700.0 + v * 300, 9100.0 })
					for (int i = i0; i < std::min(int(b.size()), i0 + 4000); i++)
						b[i] = float(b[i] + std::sin(TAU * f * (i - i0) / HZ) * q[1] * std::exp(-(i - i0) * .0021) * (4200.0 / f));
			}
		});
	}
	yarat("vizilti", 1.6, [](Dalga &b) {
		double ph = 0, y = 0;
		for (size_t i = 0; i < b.size(); i++) {
			double t = double(i) / b.size();
			ph += TAU * lerpf(1500, 620, t) / HZ;
			y += .3 * (randf_range(-1, 1) - y);
			b[i] = float((std::sin(ph) * .4 + y) * t * t);
		}
	});
	yarat("radio", .22, [](Dalga &b) {
		kuy(b, b.size(), .5, 4, .5);
		modlar(b, { { 1180, .5, 22 } });
	});
	yarat("kuy", .8, [](Dalga &b) { kuy(b, b.size(), 1, 0, .7); });
	yarat("dron", 1.0, [](Dalga &b) {
		for (size_t i = 0; i < b.size(); i++) {
			double t = double(i) / HZ;
			b[i] = float(std::sin(TAU * 190 * t) + .7 * std::sin(TAU * 382 * t) + .5 * std::sin(TAU * 571 * t) + .3 * std::sin(TAU * 197 * t) + .15 * randf_range(-1, 1));
		}
	});
	yarat("cinqilti", 2.5, [](Dalga &b) {
		for (size_t i = 0; i < b.size(); i++) b[i] = float(std::sin(TAU * 5400.0 * i / HZ) * minf(1, i / 900.0) * std::exp(-1.2 * i / HZ));
	});
	Ref<AudioStreamWAV> d = s["dron"];
	d->set_loop_mode(AudioStreamWAV::LOOP_FORWARD);
	d->set_loop_end(HZ);
}

/// Sonu başlanğıcına qarışdırılır, təkrarlananda tikiş eşidilmir
void Ses::dongu(const String &ad, double uz, const std::function<void(Dalga &)> &f) {
	const int F = HZ / 2, n = int(uz * HZ);
	yarat(ad, uz, [&](Dalga &b) {
		Dalga x(size_t(n + F), 0.f);
		f(x);
		for (int i = 0; i < n; i++) {
			const double k = i < F ? double(i) / F : 1.0;
			b[size_t(i)] = float(x[size_t(i)] * std::sqrt(k) + (i < F ? x[size_t(n + i)] * std::sqrt(1.0 - k) : 0.0));
		}
	});
	Ref<AudioStreamWAV> d = s[ad];
	d->set_loop_mode(AudioStreamWAV::LOOP_FORWARD);
	d->set_loop_end(n);
}

void Ses::sintez_fon() {
	// sürətli küy: uzun səslər üçün
	struct Kuy { uint32_t x = 2463534242u; double operator()() { x ^= x << 13; x ^= x >> 17; x ^= x << 5; return double(x) / 2147483648.0 - 1.0; } };
	auto r = [](double a, double b) { return randf_range(a, b); };
	dongu("fon_kulek", 11, [](Dalga &b) { // ağac və ot xışıltısı, qasırğalar
		Kuy k;
		double a = 0, c = 0, d = 0;
		for (size_t i = 0; i < b.size(); i++) {
			const double t = double(i) / HZ, w = k(), g = .55 + .30 * std::sin(TAU * t / 11 * 2 + 1) + .22 * std::sin(TAU * t / 11 * 5);
			a += .012 * (w - a);
			c += .16 * (w - c);
			d += .05 * (w - d);
			b[i] = float(a * 5.0 * g + (c - d) * .55 * g * g);
		}
	});
	dongu("fon_yagis", 7, [r](Dalga &b) { // ümumi şırıltı + yaxın damcılar
		Kuy k;
		double a = 0, c = 0;
		for (float &x : b) {
			const double w = k();
			a += .55 * (w - a);
			c += .03 * (w - c);
			x = float((a - c) * .55 + c * .9);
		}
		for (int i = 0; i < 2600; i++) {
			const size_t j = size_t(r(0, double(b.size() - 900)));
			const double f = r(900, 4800), g = std::pow(r(0, 1), 3) * 1.3;
			for (int n = 0; n < 700; n++) b[j + size_t(n)] = float(b[j + size_t(n)] + g * std::sin(TAU * f * n / HZ) * std::exp(-n * .011));
		}
	});
	dongu("fon_gece", 9, [r](Dalga &b) { // cırcıramalar: hər birinin öz tonu və ritmi
		for (int c = 0; c < 7; c++) {
			const double f = r(3600, 4900), dov = 9.0 / roundi(r(9, 17)), g = r(.15, 1.0), faz = r(0, 1);
			const int vur = int(r(3, 6));
			for (size_t i = 0; i < b.size(); i++) {
				const double t = double(i) / HZ, u = fposmod(t / dov + faz, 1.0) * dov, q = u / .022;
				if (q >= vur) continue;
				b[i] = float(b[i] + g * std::sin(TAU * f * t) * std::pow(std::sin(PI * (q - std::floor(q))), 2));
			}
		}
		Kuy k;
		double a = 0;
		for (float &x : b) {
			a += .01 * (k() - a);
			x = float(x + a * 2.0);
		}
	});
	dongu("fon_qus", 19, [r](Dalga &b) { // seyrək quş səsləri
		for (int n = 0; n < 15; n++) {
			const double g = std::pow(r(.2, 1), 2), f0 = r(2400, 5200), t0 = r(0, 17.2), en = r(.05, .13), yay = r(-900, 1400);
			const int say = int(r(2, 7));
			for (int q = 0; q < say; q++) {
				double ph = 0;
				const int i0 = int((t0 + q * en * 1.7) * HZ), L = int(en * HZ);
				for (int i = 0; i < L && size_t(i0 + i) < b.size(); i++) {
					const double u = double(i) / L;
					ph += TAU * (f0 + yay * u + 260 * std::sin(u * TAU * 2.5 + q)) / HZ;
					b[size_t(i0 + i)] = float(b[size_t(i0 + i)] + g * std::sin(ph) * std::pow(std::sin(PI * u), 1.5));
				}
			}
		}
	});
	dongu("fon_yanma", 5, [r](Dalga &b) { // tonqal: gurultu və çırtıltı
		Kuy k;
		double a = 0, c = 0;
		for (size_t i = 0; i < b.size(); i++) {
			const double w = k();
			a += .02 * (w - a);
			c += .10 * (w - c);
			b[i] = float(a * 4.0 * (.8 + .2 * std::sin(TAU * i / HZ * 3.1)) + c * .5);
		}
		for (int i = 0; i < 90; i++) {
			const size_t j = size_t(r(0, double(b.size() - 1600)));
			const double g = std::pow(r(0, 1), 2) * 2.6;
			for (int n = 0; n < 1200; n++) b[j + size_t(n)] = float(b[j + size_t(n)] + g * k() * std::exp(-n * r(.008, .009)));
		}
	});
	yarat("goy", 7, [](Dalga &b) { // göy gurultusu
		Kuy k;
		double a = 0, c = 0;
		for (size_t i = 0; i < b.size(); i++) {
			const double t = double(i) / HZ, w = k();
			a += .010 * (w - a);
			c += .06 * (w - c);
			const double z = minf(1, t * 5) * std::exp(-t * .62) * (.6 + .4 * std::sin(t * 7.3 + 2 * std::sin(t * 2.1)));
			b[i] = float(a * 9.0 * z + c * 1.6 * std::exp(-t * 2.4) * minf(1, t * 9));
		}
	});
}

// ---------- səsləndirmə ----------
void Ses::fon(const String &ad, double db) {
	if (!o) return;
	AudioStreamPlayer **v = o->fonlar.getptr(ad);
	AudioStreamPlayer *p = v ? *v : nullptr;
	if (!p) {
		p = dugum_yarat<AudioStreamPlayer>(o);
		p->set_stream(o->s[ad]);
		p->set_bus(SN("fon"));
		o->fonlar[ad] = p;
	}
	p->set_volume_db(db);
	if (db < -60) p->stop();
	else if (!p->is_playing()) p->play(randf() * 4);
}

void Ses::fon_sus() {
	if (!o) return;
	for (const KeyValue<String, AudioStreamPlayer *> &k : o->fonlar) k.value->stop();
}

PackedStringArray Ses::calinan_fon() {
	PackedStringArray a;
	if (o)
		for (const KeyValue<String, AudioStreamPlayer *> &k : o->fonlar)
			if (k.value->is_playing()) a.push_back(k.key);
	return a;
}

Vector3 Ses::dinleyici() {
	Camera3D *c = o ? o->get_viewport()->get_camera_3d() : nullptr;
	return c ? c->get_global_position() : Vector3();
}

/// Dinləyici ilə mənbə arasında divar varsa səs boğulur
bool Ses::bagli(const Vector3 &p) const {
	if (!Engine::get_singleton()->is_in_physics_frame()) return false;
	Camera3D *c = get_viewport()->get_camera_3d();
	return c && sua_at(c->get_world_3d(), c->get_global_position(), p, 1);
}

void Ses::cal(const String &ad0, const Vector3 &p, double db, double olcu, double tz, bool bogul) {
	if (!o) return;
	String ad = o->sec(ad0);
	double d = dinleyici().distance_to(p);
	if (db + 20.0 * std::log10(olcu / maxf(d, .5)) < -52) return;
	o->novbe.push_back({ o->t + d / Balistika::ses_sureti(), ad, p, db, olcu, tz * randf_range(.95, 1.05), d, bogul });
}

void Ses::ates(const String &patron, const Vector3 &p, bool oz) {
	if (!o) return;
	String a = patron.trim_suffix(" AP").trim_prefix(".");
	if (oz) {
		AudioStreamPlayer *q = o->hovuz3[o->ix3];
		o->ix3 = (o->ix3 + 1) % o->hovuz3.size();
		q->set_stream(o->s[o->sec(a + String("_y"))]);
		q->set_volume_db(-5);
		q->set_pitch_scale(randf_range(.975, 1.025));
		q->set_bus(otaq > .5 ? SN("otaq") : SN("Master"));
		q->play();
		return;
	}
	const double d = dinleyici().distance_to(p);
	const bool b = o->bagli(p);
	const double y = 1.0 - smoothstep(18, 60, d), u = smoothstep(110, 330, d), orta = (1.0 - y) * (1.0 - u);
	if (y > .05) cal(a + String("_y"), p, 3 + linear_to_db(y), 17, 1, b);
	if (orta > .05) cal(a + String("_o"), p, 3 + linear_to_db(orta), 26, 1, b);
	if (u > .05) cal(a + String("_u"), p, 5 + linear_to_db(u), 60, 1, b);
}

void Ses::partlayis(const Vector3 &p, double db) {
	if (!o) return;
	double u = smoothstep(120, 500, dinleyici().distance_to(p));
	if (u < .95) cal("partlayis", p, 4 + db + linear_to_db(1.0 - u), 40, 1, o->bagli(p));
	if (u > .05) cal("partlayis_u", p, 7 + db + linear_to_db(u), 130);
}

void Ses::ui(const String &ad, double db, double tz) {
	if (!o) return;
	AudioStreamPlayer *p = o->hovuz2[o->ix2];
	o->ix2 = (o->ix2 + 1) % o->hovuz2.size();
	p->set_stream(o->s[o->sec(ad)]);
	p->set_volume_db(db);
	p->set_pitch_scale(tz);
	p->set_bus(otaq > .5 && ad.begins_with("addim") ? SN("otaq") : SN("Master"));
	p->play();
}

void Ses::_process(double dt) {
	t += dt;
	kf->set_cutoff(lerpf(kf->get_cutoff(), lerpf(20000, 650, clampf(kar, 0, 1)), clampf(dt * 6, 0, 1)));
	ff->set_cutoff(lerpf(ff->get_cutoff(), otaq > .5 ? 900 : 16000, clampf(dt * 4, 0, 1)));
	for (size_t i = novbe.size(); i-- > 0;) {
		if (novbe[i].t > t) continue;
		Novbe n = novbe[i];
		novbe.erase(novbe.begin() + i);
		AudioStreamPlayer3D *p = hovuz[ix];
		ix = (ix + 1) % hovuz.size();
		p->set_stream(s[n.ad]);
		p->set_global_position(n.p);
		p->set_volume_db(n.db - (n.b ? 5.0 : 0.0));
		p->set_unit_size(n.o);
		p->set_pitch_scale(n.tz);
		p->set_bus(otaq > .5 ? SN("otaq") : SN("Master"));
		p->set_attenuation_filter_cutoff_hz(clampf(17000.0 * std::exp(-n.d / 260.0) * (n.b ? .16 : 1.0), 420, 17000));
		p->play();
	}
}
