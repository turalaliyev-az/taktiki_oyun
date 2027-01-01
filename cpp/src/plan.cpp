#include "plan.h"

#include "ayar.h"
#include "deste_ekran.h"
#include "esas.h"
#include "hava.h"
#include "ses.h"
#include "silah_model.h"
#include "xerite_ekran.h"

#include <godot_cpp/classes/h_flow_container.hpp>
#include <godot_cpp/classes/viewport.hpp>

#include <algorithm>

PlanOtagi *PlanOtagi::yarat(Esas *oyun, Camera3D *kam) {
	PlanOtagi *p = memnew(PlanOtagi);
	p->oyun = oyun;
	p->kam = kam;
	return p;
}

void PlanOtagi::_ready() {
	set_anchors_and_offsets_preset(PRESET_FULL_RECT);
	fon = memnew(ColorRect);
	fon->set_color(R(.055, .065, .062));
	fon->set_anchors_and_offsets_preset(PRESET_FULL_RECT);
	add_child(fon);
	sag_fon = memnew(ColorRect);
	sag_fon->set_color(R(.045, .055, .052, .93));
	add_child(sag_fon);
	set_mouse_filter(MOUSE_FILTER_IGNORE);
	xe = XeriteEkran::yarat(oyun);
	xe->plan = true;
	add_child(xe);
	xe->secildi = [this](const Vector2 &p) { xeriteden(p); };
	deste = DesteEkran::yarat(oyun, kam);
	deste->set_visible(false);
	add_child(deste);
	deste->deyisdi = [this]() { yenile(); };
	for (int i = 0; i < 2; i++) {
		Button *b = memnew(Button);
		b->set_text(i == 0 ? "  XƏRİTƏ  "_s : "  DƏSTƏ VƏ SİLAH  "_s);
		b->set_toggle_mode(true);
		b->add_theme_font_size_override(SN("font_size"), 17);
		b->set_position(V2(14 + i * 118, 12));
		b->connect(SN("pressed"), lam(this, [this, i]() { goster(i == 1); }));
		add_child(b);
		rejim[i] = b;
	}
	sc = memnew(ScrollContainer);
	sc->set_horizontal_scroll_mode(ScrollContainer::SCROLL_MODE_DISABLED);
	add_child(sc);
	qutu = dugum_yarat<VBoxContainer>(sc);
	qutu->set_h_size_flags(SIZE_EXPAND_FILL);
	qutu->add_theme_constant_override(SN("separation"), 7);
	basla_d = memnew(Button); // sürüşən siyahıdan kənarda: kiçik ekranda da həmişə görünür
	basla_d->set_text("ƏMƏLİYYATA BAŞLA"_s);
	basla_d->add_theme_font_size_override(SN("font_size"), 19);
	basla_d->connect(SN("pressed"), lam(this, [this]() { oyun->basla(); }));
	add_child(basla_d);
	connect(SN("resized"), lam(this, [this]() { duz(); }));
	duz();
	goster(false);

	bas("ƏMƏLİYYAT: SAHİL BAZASI"_s, 24, R(.93, .92, .85));
	metn(vformat("Tapşırıq: bazanı düşməndən təmizləyin və REB (maneə) stansiyasını susdurun. İtki minimum olmalıdır. Külək %.0f m/s, %s."_s, Balistika::kulek.length(), Esas::kulek_adi()), 14, R(.78, .80, .76));
	bas("1. Kəşfiyyat (iki mənbə seçin)"_s, 16);
	sira_qur(KESF, {
		{ "Peyk", "Tikililər və açıqdakı əsgərlər. Şəkil köhnədir, xəta 15 m."_s },
		{ "Dron", "Dəqiq mövqelər, amma bazanı ayıq sala bilər."_s },
		{ "Radio", "Maneə stansiyasını və radiosu olanları pelenqləyir."_s },
	});
	bas("2. Dəstə"_s, 16);
	sira_qur(DESTE, {
		{ "Tək"_s, "Səssiz, amma kömək yoxdur."_s },
		{ "2 nəfər"_s, "Cütlük: biri atır, biri irəliləyir."_s },
		{ "3 nəfər"_s, "Kiçik qrup, gizli hərəkət üçün."_s },
		{ "4 nəfər"_s, "Tam manqa: hücum və dəstək."_s },
		{ "5 nəfər"_s, "Güclü atəş, amma daha tez görünür."_s },
	});
	bas("3. Silahınız"_s, 16);
	std::vector<Secenek> s, g;
	for (const String &a : SilahModel::esas()) {
		const Silah &x = SilahModel::S(a);
		s.push_back({ a, x.tesvir + String(" ") + Balistika::patron(x.patron).ad });
	}
	sira_qur(SILAH, s);
	bas("4. Sızma nöqtəsi (xəritədən də seçilir)"_s, 16);
	for (int i = 0; i < Esas::GIRIS_SAY; i++) g.push_back({ Esas::GIRIS(i).ad, Esas::GIRIS(i).tesvir });
	sira_qur(GIRIS, g);
	bas("5. Vaxt və hava"_s, 16);
	std::vector<Secenek> hv;
	for (int i = 0; i < Hava::SAY; i++) hv.push_back({ Hava::NOV(i).ad, Hava::NOV(i).tesvir });
	sira_qur(HAVA, hv);
	bas("6. Qrafika"_s, 16);
	sira_qur(QRAFIKA, {
		{ "Aşağı"_s, "Zəif kartlar üçün: kiçik ölçüdə çəkilir, FSR ilə böyüdülür."_s },
		{ "Orta"_s, "Kəskinliyin çoxu qalır, işıq əksi sönür."_s },
		{ "Yüksək"_s, "Tam ölçü və bütün effektlər."_s },
	});
	bas("Risk qiymətləndirməsi"_s, 16);
	risk = rich();
	bas("Müzakirə"_s, 16);
	muzakire = rich();
	yenile();
}

void PlanOtagi::duz() {
	const Vector2 e = get_size();
	const double w = clampf(e.x * .37, 470, 640);
	xe->set_position(V2(12, 54));
	xe->set_size(V2(e.x - w - 36, e.y - 66));
	xe->sigdir();
	deste->set_position(xe->get_position());
	deste->set_size(xe->get_size());
	sag_fon->set_position(V2(e.x - w - 20, 0));
	sag_fon->set_size(V2(w + 20, e.y));
	sc->set_position(V2(e.x - w - 12, 12));
	sc->set_size(V2(w, e.y - 86));
	basla_d->set_position(V2(e.x - w - 12, e.y - 62));
	basla_d->set_size(V2(w, 50));
}

void PlanOtagi::goster(bool d) {
	xe->set_visible(!d);
	fon->set_visible(!d);
	deste->set_visible(d);
	rejim[0]->set_pressed_no_signal(!d);
	rejim[1]->set_pressed_no_signal(d);
	get_viewport()->set_disable_3d(!d);
}
void PlanOtagi::_exit_tree() { get_viewport()->set_disable_3d(false); }

void PlanOtagi::bas(const String &t, int olcu, const Color &c) {
	Label *l = memnew(Label);
	l->set_text(t);
	l->add_theme_font_size_override(SN("font_size"), olcu);
	l->add_theme_color_override(SN("font_color"), c);
	qutu->add_child(l);
}
Label *PlanOtagi::metn(const String &t, int olcu, const Color &c) {
	Label *l = memnew(Label);
	l->set_text(t);
	l->set_autowrap_mode(TextServer::AUTOWRAP_WORD_SMART);
	l->add_theme_font_size_override(SN("font_size"), olcu);
	l->add_theme_color_override(SN("font_color"), c);
	qutu->add_child(l);
	return l;
}
RichTextLabel *PlanOtagi::rich() {
	RichTextLabel *r = memnew(RichTextLabel);
	r->set_use_bbcode(true);
	r->set_fit_content(true);
	r->set_scroll_active(false);
	r->add_theme_font_size_override(SN("normal_font_size"), 14);
	r->add_theme_font_size_override(SN("bold_font_size"), 14);
	qutu->add_child(r);
	return r;
}

int &PlanOtagi::secim(Bolme b) {
	Esas::Secim &s = oyun->secim;
	return b == DESTE ? s.deste : (b == SILAH ? s.silah : (b == HAVA ? s.hava : s.giris));
}
bool PlanOtagi::secilib(Bolme b, int i) const {
	const Esas::Secim &s = oyun->secim;
	if (b == KESF) return std::find(s.kesf.begin(), s.kesf.end(), i) != s.kesf.end();
	if (b == QRAFIKA) return Ayar::keyfiyyet() == i;
	return const_cast<PlanOtagi *>(this)->secim(b) == i;
}
void PlanOtagi::sec(Bolme b, int i) {
	if (b == KESF) { // ən çox iki mənbə: üçüncü seçiləndə ən köhnəsi çıxır
		std::vector<int> &k = oyun->secim.kesf;
		auto it = std::find(k.begin(), k.end(), i);
		if (it != k.end()) {
			k.erase(it);
		} else {
			k.push_back(i);
			if (k.size() > 2) k.erase(k.begin());
		}
		oyun->kesfiyyat();
	} else if (b == QRAFIKA) {
		Ayar::sec(i, oyun);
	} else {
		secim(b) = i;
	}
	goster(b == DESTE || b == SILAH);
	Ses::ui("klik", -16);
	yenile();
}

void PlanOtagi::sira_qur(Bolme b, const std::vector<Secenek> &v) {
	HFlowContainer *h = dugum_yarat<HFlowContainer>(qutu);
	Sira &s = sira[b];
	for (int i = 0; i < int(v.size()); i++) {
		Button *d = memnew(Button);
		d->set_text(v[size_t(i)].ad);
		d->set_toggle_mode(true);
		h->add_child(d);
		d->connect(SN("pressed"), lam(this, [this, b, i]() { sec(b, i); }));
		s.duyme.push_back(d);
		s.tesvir.push_back(v[size_t(i)].tesvir);
	}
	s.izah = metn(String(), 13, R(.62, .66, .62));
}

void PlanOtagi::xeriteden(const Vector2 &p) {
	for (int i = 0; i < Esas::GIRIS_SAY; i++) {
		if (xe->e2d(Esas::GIRIS(i).p).distance_to(xe->e2d(p)) >= 26) continue;
		oyun->secim.giris = i;
		yenile();
	}
}

void PlanOtagi::yenile() {
	for (int b = 0; b < BOLME_SAY; b++) {
		Sira &s = sira[b];
		String t;
		for (size_t i = 0; i < s.duyme.size(); i++) {
			const bool x = secilib(Bolme(b), int(i));
			s.duyme[i]->set_pressed_no_signal(x);
			if (x) t += (t.is_empty() ? String() : String("  ")) + s.tesvir[i];
		}
		s.izah->set_text(t);
	}
	deste->yenile();
	const Esas::Risk r = oyun->risk_hesabla();
	auto c = [](double x) { return String(x < .33 ? "#8fc98a" : (x < .6 ? "#e0c060" : "#e07a5f")); };
	risk->set_text(vformat("Yolun açıq hissəsi: [color=%s]%d%%[/color]   Yol: %d m\nMəlum düşmən: %d   Gözlənilən itki riski: [color=%s]%s[/color]"_s, c(r.aciq), r.aciq * 100, r.uz, r.say, c(r.risk), r.risk < .33 ? "aşağı"_s : (r.risk < .6 ? "orta"_s : "yüksək"_s)));
	muzakire->set_text(oyun->muzakire());
}
