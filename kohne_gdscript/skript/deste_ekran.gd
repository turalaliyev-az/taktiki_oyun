class_name DesteEkran
extends Control
## Dəstə bölməsi: döyüşçülər çöldə, real işıqda dayanır. Hər birinin rolu və silahı seçilir, göstəricilər oyunun öz fizikasından hesablanır.
signal deyisdi
var oyun: Node; var kam: Camera3D
var yer := Vector3.INF; var on := Vector3.FORWARD      ## düzülüşün mərkəzi və üzünün istiqaməti
var dostlar: Array[Dictionary] = []                    ## {g: Govde, silah, x, kart}
var secili := 0; var seh := {}; var melumat := RichTextLabel.new(); var alt := PanelContainer.new()
static var _enerji := {}

func _init(o: Node, k: Camera3D) -> void: oyun = o; kam = k; mouse_filter = MOUSE_FILTER_STOP

func _ready() -> void:
	_yer_tap(); alt.add_theme_stylebox_override("panel", _qab(Color(.04, .05, .05, .78), 14)); add_child(alt)
	melumat.bbcode_enabled = true; melumat.fit_content = true; melumat.scroll_active = false; melumat.add_theme_font_size_override("normal_font_size", 14); melumat.add_theme_font_size_override("bold_font_size", 16); alt.add_child(melumat)
	for i in 5:
		var k := PanelContainer.new(); k.mouse_filter = MOUSE_FILTER_PASS; add_child(k); var v := VBoxContainer.new(); v.add_theme_constant_override("separation", 1); k.add_child(v)
		var a := Label.new(); a.add_theme_font_size_override("font_size", 16); a.clip_text = true; v.add_child(a); var s := HBoxContainer.new(); v.add_child(s); var d := []
		for w in ["‹", "", "›"]:
			if w: var b := Button.new(); b.text = w; b.custom_minimum_size = Vector2(26, 26); b.add_theme_font_size_override("font_size", 17); b.pressed.connect(_dovr.bind(i, -1 if w == "‹" else 1)); s.add_child(b); d.append(b)
			else: var l := Label.new(); l.size_flags_horizontal = SIZE_EXPAND_FILL; l.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER; l.clip_text = true; l.add_theme_font_size_override("font_size", 14); s.add_child(l); d.append(l)
		var q := Label.new(); q.clip_text = true; q.add_theme_font_size_override("font_size", 11); q.add_theme_color_override("font_color", Color(.70, .74, .70)); v.add_child(q)
		k.gui_input.connect(func(e: InputEvent) -> void: if e is InputEventMouseButton and e.pressed: _klik(i))
		dostlar.append({g=null, silah="", x=0.0, kart=k, ad=a, rol=d[1], alt=q, duyme=[d[0], d[2]]})
	resized.connect(_duz); visibility_changed.connect(func() -> void: _duz(); yenile()); yenile()

static func _qab(c: Color, b := 8, xett := Color(0, 0, 0, 0)) -> StyleBoxFlat:
	var s := StyleBoxFlat.new(); s.bg_color = c; s.set_corner_radius_all(3); s.set_content_margin_all(b); s.set_border_width_all(1 if xett.a > 0 else 0); s.border_color = xett; if xett.a > 0: s.border_width_top = 3
	return s

## Düz və açıq yer: üz günəşə tərəf, kamera ilə dəstə arasında ağac yoxdur
func _yer_tap() -> void:
	var f := Vector3(Xerite.GUNES.x, 0, Xerite.GUNES.z).normalized().rotated(Vector3.UP, .55); on = f; var yan := f.cross(Vector3.UP); var r := RandomNumberGenerator.new(); r.seed = 7; var en := INF
	for i in 500:
		var p := Vector2(r.randf_range(-330, 330), r.randf_range(-330, 200)); if p.distance_to(Xerite.BAZA) < 120: continue
		var a: Vector3 = oyun.xerite.yerde(p.x, p.y); if a.y < 6: continue
		var s := 0.0
		for q in [yan * 2.2, -yan * 2.2, f * 3, f * 6, yan * 1.1, -yan * 1.1, f * 1.5, f * 8, f * 9.5, f * 4.5]: s = maxf(s, absf(oyun.xerite.y(a.x + q.x, a.z + q.z) - a.y))
		if s > .45: continue
		s += absf(oyun.xerite.y(a.x + yan.x * 1.8, a.z + yan.z * 1.8) - oyun.xerite.y(a.x - yan.x * 1.8, a.z - yan.z * 1.8)) * 3.0
		var uz := 0.0   # arxada hündür mənzərə olsun
		for d in [60.0, 130.0, 220.0]: uz = maxf(uz, (oyun.xerite.y(a.x - f.x * d, a.z - f.z * d) - a.y) / d)
		s -= clampf(uz, 0, .16) * 2.5
		if s > en: continue
		var temiz := true; var c := a + f * 7.5 + Vector3(0, 1.4, 0)
		for k in range(-5, 6): if not oyun.xerite.gorus(c, a + yan * k * .75 + Vector3(0, 1.0, 0)) or not oyun.xerite.gorus(a + yan * k * .8 + f * 1.5 + Vector3(0, 1, 0), a + yan * k * .8 - f * 9 + Vector3(0, 1.8, 0)): temiz = false; break
		if temiz: en = s; yer = a
	if yer == Vector3.INF: yer = oyun.xerite.yerde(0, 60)

func say() -> int: return oyun.secim.deste + 1
func silah_ad(i: int) -> String: return SilahModel.ESAS[oyun.secim.silah] if i == 0 else oyun.ROL[oyun.rollar[i - 1]].silah
func _klik(i: int) -> void:
	if i >= say(): oyun.secim.deste = i; deyisdi.emit()
	secili = i; Ses.ui("klik", -16); yenile()
func _dovr(i: int, d: int) -> void:
	if i == 0: oyun.secim.silah = posmod(oyun.secim.silah + d, SilahModel.ESAS.size())
	else: oyun.rollar[i - 1] = posmod(oyun.rollar[i - 1] + d, oyun.ROL.size())
	secili = i; Ses.ui("daraq_otur", -14); deyisdi.emit(); yenile()

func yenile() -> void:
	if not is_visible_in_tree(): return
	var n := say(); if secili >= n: secili = 0
	for i in 5:
		var d := dostlar[i]; var var_ := i < n; var w := silah_ad(i) if var_ else ""
		if d.silah != w or (var_ and d.g == null):
			if d.g == null and var_: d.g = Govde.new(oyun, true, true, w, i); oyun.add_child(d.g)
			elif d.g: d.g.silah_ver(w)
			d.silah = w
		if d.g: d.g.visible = var_
		d.duyme[0].visible = var_; d.duyme[1].visible = var_; d.kart.add_theme_stylebox_override("panel", _qab(Color(.05, .06, .055, .82 if var_ else .45), 8, Color(.88, .72, .36) if i == secili and var_ else Color(.4, .45, .4, .5)))
		if var_:
			d.ad.text = "Siz (komandir)" if i == 0 else oyun.DESTE[i - 1]; d.rol.text = w if i == 0 else oyun.ROL[oyun.rollar[i - 1]].ad
			var S: Dictionary = SilahModel.S[w]; d.alt.text = ("" if i == 0 else w + ", ") + "%d + %d×%d güllə" % [S.daraq, S.daraq_say, S.daraq]
		else: d.ad.text = "+ Döyüşçü"; d.rol.text = "əlavə et"; d.alt.text = " "
	_yaz(); _duz()

## Güllənin məsafədəki enerjisi oyunun ballistika modelindən alınır
static func _cedvel(p: String) -> Array:
	if not _enerji.has(p): var k := Balistika.kulek; Balistika.kulek = Vector3.ZERO; _enerji[p] = Balistika.cedvel(p, [0, 100, 300, 600]); Balistika.kulek = k
	return _enerji[p]

func _yaz() -> void:
	var w := silah_ad(secili); var S: Dictionary = SilahModel.S[w]; var P: Dictionary = Balistika.PATRON[S.patron]; var c := _cedvel(S.patron); var e := func(x: Dictionary) -> int: return roundi(.5 * P.kutle * x.v * x.v)
	var t := ""
	if secili > 0: var r: Dictionary = oyun.ROL[oyun.rollar[secili - 1]]; t = "[b]%s: %s[/b]  %s\n" % [oyun.DESTE[secili - 1], r.ad, r.tesvir]
	t += "[b]%s[/b]  %s\n[color=#a9b3a8]%s   %.1f kq   səpələnmə 300 m-də %d sm\n" % [w, S.tesvir, P.ad, S.kutle, roundi(S.moa * 2.91 * 3)]
	t += "Güllə enerjisi: lülədə %d C, 300 m-də %d C, 600 m-də %d C   uçuş 600 m: %.2f s, düşmə %.1f m[/color]" % [e.call(c[0]), e.call(c[2]), e.call(c[3]), c[3].t, -c[3].dusme]
	melumat.text = t

func _duz() -> void:
	if size.x < 50 or yer == Vector3.INF or not is_visible_in_tree(): return
	var W := get_viewport_rect().size; var n := 5; var ara := .80
	# beş nəfər sol hissəyə sığsın: kameranın məsafəsi enə görə hesablanır
	kam.fov = 26; var tn := tan(deg_to_rad(13.0)); var en := ara * n + .25; var d := maxf(en / size.x * W.y / (2 * tn), 2.75 / (2 * tn)); var wpp := 2 * tn * d / W.y
	var yan := on.cross(Vector3.UP); var bx := yer + Vector3(0, .72, 0)   # aşağıda kartlar üçün yer qalır
	kam.global_position = bx + on * d + Vector3(0, .62, 0); kam.near = 2.6; kam.look_at(bx); kam.h_offset = (W.x * .5 - (global_position.x + size.x * .5)) * wpp; kam.v_offset = 0
	var sira_ := [0, -1, 1, -2, 2]; var ky := minf(kam.unproject_position(yer - Vector3(0, .12, 0)).y - global_position.y + 8, size.y - 215)
	for i in 5:
		var q := dostlar[i]; q.x = sira_[i] * ara; var p: Vector3 = yer + yan * -q.x + on * (.30 if i == 0 else -.12 * absi(sira_[i])); p.y = oyun.xerite.y(p.x, p.z)
		if q.g: q.g.global_position = p; q.g.rotation.y = atan2(-on.x, -on.z) + [.12, -.25, .30, -.45, .42][i]
		q.kart.size = Vector2(minf(ara / wpp - 8, 196), 0); q.kart.position = Vector2(size.x * .5 + sira_[i] * ara / wpp - q.kart.size.x * .5, ky)
	melumat.custom_minimum_size.x = size.x - 46; alt.size = Vector2(size.x - 16, 0); _alt.call_deferred()

func _alt() -> void: alt.size.y = 0; alt.position = Vector2(8, size.y - alt.size.y - 4)

func _process(dt: float) -> void:
	if not is_visible_in_tree(): return
	if alt.position.y + alt.size.y > size.y or alt.size.y > 170: _alt()
	for d in dostlar: if d.g and d.g.visible: d.g.poza(0, 0, false, dt)

func _exit_tree() -> void:
	for d in dostlar: if is_instance_valid(d.g): d.g.queue_free()
