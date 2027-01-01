class_name PlanOtagi
extends Control
## Missiyadan əvvəl müzakirə: kəşfiyyat mənbəyi, dəstə, silah, sızma nöqtəsi, dəstək və hesablanan risk.
var oyun: Node
var xe: XeriteEkran
var qutu := VBoxContainer.new(); var muzakire := RichTextLabel.new(); var risk := RichTextLabel.new()
var dugme := {}
var deste: DesteEkran; var fon := ColorRect.new(); var sag_fon := ColorRect.new(); var rejim := []

func _init(o: Node) -> void: oyun = o

func _ready() -> void:
	set_anchors_and_offsets_preset(PRESET_FULL_RECT)
	fon.color = Color(.055, .065, .062); fon.set_anchors_and_offsets_preset(PRESET_FULL_RECT); add_child(fon); sag_fon.color = Color(.045, .055, .052, .93); add_child(sag_fon); mouse_filter = MOUSE_FILTER_IGNORE
	xe = XeriteEkran.new(oyun); xe.plan = true; add_child(xe); xe.secildi.connect(_xeriteden)
	deste = DesteEkran.new(oyun, oyun.get_node("plan_kam")); deste.visible = false; add_child(deste); deste.deyisdi.connect(yenile)
	for i in 2: var b := Button.new(); b.text = ["  XƏRİTƏ  ", "  DƏSTƏ VƏ SİLAH  "][i]; b.toggle_mode = true; b.add_theme_font_size_override("font_size", 17); b.position = Vector2(14 + i * 118, 12); b.pressed.connect(goster.bind(i == 1)); add_child(b); rejim.append(b)
	var sc := ScrollContainer.new(); sc.name = "sc"; sc.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED; add_child(sc); sc.add_child(qutu); qutu.size_flags_horizontal = SIZE_EXPAND_FILL; qutu.add_theme_constant_override("separation", 7)
	resized.connect(_duz); _duz(); goster(false)
	_bas("ƏMƏLİYYAT: SAHİL BAZASI", 24, Color(.93, .92, .85))
	_metn("Tapşırıq: bazanı düşməndən təmizləyin və REB (maneə) stansiyasını susdurun. İtki minimum olmalıdır. Külək %.0f m/s, %s." % [Balistika.kulek.length(), oyun.kulek_adi()])
	_bas("1. Kəşfiyyat (iki mənbə seçin)", 16)
	_sira("kesf", [["Peyk", "Tikililər və açıqdakı əsgərlər. Şəkil köhnədir, xəta 15 m."], ["Dron", "Dəqiq mövqelər, amma bazanı ayıq sala bilər."], ["Radio", "Maneə stansiyasını və radiosu olanları pelenqləyir."]], true)
	_bas("2. Dəstə", 16)
	_sira("deste", [["Tək", "Səssiz, amma kömək yoxdur."], ["2 nəfər", "Cütlük: biri atır, biri irəliləyir."], ["3 nəfər", "Kiçik qrup, gizli hərəkət üçün."], ["4 nəfər", "Tam manqa: hücum və dəstək."], ["5 nəfər", "Güclü atəş, amma daha tez görünür."]])
	_bas("3. Silahınız", 16)
	var s := []; for a in SilahModel.ESAS: s.append([a, SilahModel.S[a].tesvir + " " + Balistika.PATRON[SilahModel.S[a].patron].ad])
	_sira("silah", s)
	_bas("4. Sızma nöqtəsi (xəritədən də seçilir)", 16)
	var g := []; for x in oyun.GIRIS: g.append([x.ad, x.tesvir])
	_sira("giris", g)
	_bas("Risk qiymətləndirməsi", 16); _rich(risk)
	_bas("Müzakirə", 16); _rich(muzakire)
	var b := Button.new(); b.text = "ƏMƏLİYYATA BAŞLA"; b.custom_minimum_size.y = 50; b.add_theme_font_size_override("font_size", 19); b.pressed.connect(oyun.basla); qutu.add_child(b)
	yenile()

func _duz() -> void:
	var w := clampf(size.x * .37, 470, 640); xe.position = Vector2(12, 54); xe.size = Vector2(size.x - w - 36, size.y - 66); xe.sigdir(); deste.position = xe.position; deste.size = xe.size; sag_fon.position = Vector2(size.x - w - 20, 0); sag_fon.size = Vector2(w + 20, size.y)
	var sc: Control = get_node("sc"); sc.position = Vector2(size.x - w - 12, 12); sc.size = Vector2(w, size.y - 24)

## Sol hissə: xəritə və ya canlı dəstə
func goster(d: bool) -> void:
	xe.visible = not d; fon.visible = not d; deste.visible = d; rejim[0].set_pressed_no_signal(not d); rejim[1].set_pressed_no_signal(d); get_viewport().disable_3d = not d

func _exit_tree() -> void: get_viewport().disable_3d = false

func _bas(t: String, o: int, c := Color(.80, .72, .45)) -> void: var l := Label.new(); l.text = t; l.add_theme_font_size_override("font_size", o); l.add_theme_color_override("font_color", c); qutu.add_child(l)
func _metn(t: String) -> void: var l := Label.new(); l.text = t; l.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART; l.add_theme_font_size_override("font_size", 14); l.add_theme_color_override("font_color", Color(.78, .80, .76)); qutu.add_child(l)
func _rich(r: RichTextLabel) -> void: r.bbcode_enabled = true; r.fit_content = true; r.scroll_active = false; r.add_theme_font_size_override("normal_font_size", 14); r.add_theme_font_size_override("bold_font_size", 14); qutu.add_child(r)

func _sira(ad: String, v: Array, coxlu := false) -> void:
	var h := HFlowContainer.new(); qutu.add_child(h); dugme[ad] = []; var ac := Label.new(); ac.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART; ac.add_theme_font_size_override("font_size", 13); ac.add_theme_color_override("font_color", Color(.62, .66, .62))
	for i in v.size():
		var b := Button.new(); b.text = v[i][0]; b.toggle_mode = true; b.set_meta("t", v[i][1]); h.add_child(b); dugme[ad].append(b)
		b.pressed.connect(func() -> void:
			if coxlu:
				var k: Array = oyun.secim.kesf
				if i in k: k.erase(i)
				else:
					k.append(i)
					if k.size() > 2: k.pop_front()
				oyun.kesfiyyat()
			else: oyun.secim[ad] = i
			goster(ad in ["deste", "silah"])
			Ses.ui("klik", -16); yenile())
	ac.name = "ac_" + ad; qutu.add_child(ac)

func _xeriteden(p: Vector2) -> void:
	for i in oyun.GIRIS.size(): if xe.e2d(oyun.GIRIS[i].p).distance_to(xe.e2d(p)) < 26: oyun.secim.giris = i; yenile()

func yenile() -> void:
	for ad in dugme:
		var t := ""
		for i in dugme[ad].size():
			var s: bool = i in oyun.secim.kesf if ad == "kesf" else oyun.secim[ad] == i
			dugme[ad][i].set_pressed_no_signal(s); if s: t += ("  " if t else "") + dugme[ad][i].get_meta("t")
		qutu.get_node("ac_" + ad).text = t
	deste.yenile(); var r: Dictionary = oyun.risk_hesabla()
	var c := func(x: float) -> String: return "#8fc98a" if x < .33 else ("#e0c060" if x < .6 else "#e07a5f")
	risk.text = "Yolun açıq hissəsi: [color=%s]%d%%[/color]   Yol: %d m\nMəlum düşmən: %d   Gözlənilən itki riski: [color=%s]%s[/color]" % [c.call(r.aciq), r.aciq * 100, r.uz, r.say, c.call(r.risk), "aşağı" if r.risk < .33 else ("orta" if r.risk < .6 else "yüksək")]
	muzakire.text = oyun.muzakire(r)
