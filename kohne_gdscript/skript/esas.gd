extends Node3D
## Oyunun axını: plan -> əməliyyat -> hesabat.

const GIRIS := [
	{ad="Sahil (qayıqla)", p=Vector2(30, 292), tesvir="Cənubdan gecə qayığı ilə. Yol açıqdır, amma darvazaya ən qısa xətt."},
	{ad="Qərb təpəsi", p=Vector2(-262, -205), tesvir="Hündürlük, bazanın içi görünür. Snayper və müşahidə üçün."},
	{ad="Şərq meşəsi", p=Vector2(285, -75), tesvir="Ağacların arxasından şərq darvazasına."},
	{ad="Şimal yamacı", p=Vector2(20, -335), tesvir="Kiçik şimal keçidinə, kazarmanın arxasına."}]
const DESTE := ["Rəşad", "Elvin", "Murad", "Kənan"]
const ROL := [
	{ad="Hücumçu", silah="M4A1", tesvir="Yaxın döyüş və sürətli irəliləyiş."},
	{ad="Nişançı", silah="M110", tesvir="Dəstəni 300-600 m-dən dəqiq atəşlə qoruyur."},
	{ad="Snayper", silah="AWM", tesvir="Uzaq qüllələri götürür. Ağır və yavaşdır, yaxın döyüşə yaramır."},
	{ad="Tibbçi", silah="M4A1", tesvir="Yaralıların yanına gedir, qanaxmanı saxlayır və onları ayağa qaldırır."},
	{ad="Rabitəçi", silah="M4A1", tesvir="İstiqamətli antenası maneəni 10 dB zəiflədir. 15 m yaxınında olanda topçu çağırışı daha etibarlıdır."},
	{ad="İstehkamçı", silah="AKM", tesvir="Üç əlavə partlayıcı yük daşıyır. 15 m yaxınında olanda ondan istifadə edirsiniz."}]
var rollar := [0, 1, 3, 4]

var hal := "plan"; var vaxt := 0.0
var xerite: Xerite; var gulleler: GulleSistemi; var topcu: Topcu; var kecid: ManeeStansiyasi; var oyuncu: Oyuncu; var dron: Dron
var esgerler: Array[Esger] = []
var secim := {kesf=[0, 2], deste=3, silah=0, giris=1}
var kesf := {}; var pelenq: Array[Dictionary] = []; var olculer: Array[Dictionary] = []; var isare := Vector3.INF
var yol_aciq: Array[bool] = []
var ui := CanvasLayer.new(); var hud: Hud; var plan: PlanOtagi; var xe: XeriteEkran; var son: Control; var fasile: Label
var ates_icaze := false; var top_qalan := 3; var dron_say := 1; var dron_baxis := false; var pelenq_rejim := false
var meqsed := ""; var itkiler := 0; var yaralilar := 0; var basladi := 0.0; var ilk_say := 0; var son_atis := 0.0
var son_yer_t := -99.0; var pelenq_t := 0.0; var yoxla_t := 0.0; var ayiq := false; var bizi_tapdi := 0

func _ready() -> void:
	randomize()
	Balistika.kulek = Vector3.RIGHT.rotated(Vector3.UP, randf() * TAU) * randf_range(1.5, 6.0)
	Balistika.temperatur_c = 18
	xerite = Xerite.new(); add_child(xerite); xerite.qur()
	gulleler = GulleSistemi.new(); gulleler.oyun = self; add_child(gulleler); topcu = Topcu.new(); topcu.oyun = self; add_child(topcu)
	kecid = ManeeStansiyasi.new(); kecid.oyun = self; kecid.position = Vector3(-26, Xerite.BAZA_Y, -20); add_child(kecid)
	kecid.sondu.connect(func() -> void: mesaj("Qərargah", "Maneə kəsildi, rabitə bərpa olundu."); _yoxla())
	gulleler.deydi.connect(func(s, k, _h, _o, m) -> void: if s and s.teref == 0 and s != oyuncu and k.teref == 1 and k.beden.olu: mesaj(s.ad, "Hədəf vuruldu, %d m." % m))
	add_child(ui)
	_dusmen_yarat()
	for i in 2: await get_tree().physics_frame
	xerite.ortukleri_tap()
	if DisplayServer.get_name() != "headless": await xerite.peyk_cek()
	kesfiyyat()
	var c := Camera3D.new(); c.name = "plan_kam"; c.position = Vector3(0, 60, 80); c.rotation_degrees.x = -30; add_child(c); c.current = true
	plan = PlanOtagi.new(self); ui.add_child(plan)
	if OS.get_cmdline_user_args().size(): 
		var b = load("res://test/bot.gd")
		if b == null or not b.can_instantiate(): get_tree().quit(1); return
		var t = b.new(); t.oyun = self; add_child(t)

func kulek_adi() -> String:
	var a := fposmod(rad_to_deg(atan2(-Balistika.kulek.x, Balistika.kulek.z)), 360); return ["şimaldan", "şimal-şərqdən", "şərqdən", "cənub-şərqdən", "cənubdan", "cənub-qərbdən", "qərbdən", "şimal-qərbdən"][int(round(a / 45)) % 8]

# ---------- qüvvələr ----------
func _dusmen(p: Vector3, yaw: float, m: Array = [], sabit := false, rol := "ortuk", s := "AKM") -> void:
	var e := Esger.new(self, 1, "Düşmən %d" % (esgerler.size() + 1), s); e.sira = esgerler.size(); e.baxis = yaw; e.sabit = sabit; e.rol = rol
	for x in m: e.marsrut.append(xerite.yerde(x[0], x[1]))
	add_child(e); e.global_position = p; e.rotation.y = yaw; e.set_physics_process(false); esgerler.append(e)

func _dusmen_yarat() -> void:
	var y := func(x: float, z: float) -> Vector3: return xerite.yerde(x, z, .05)
	_dusmen(Vector3(-45, Xerite.BAZA_Y + 4.6, -5), 2.6, [], true, "ortuk", "Mosin"); _dusmen(Vector3(45, Xerite.BAZA_Y + 4.6, -75), -.8, [], true, "ortuk", "Mosin")
	_dusmen(y.call(-7, -7), PI); _dusmen(y.call(8, -7), PI); _dusmen(y.call(40, -47), -PI * .5)
	_dusmen(y.call(-30, -10), 0, [[-30, -10], [30, -6], [34, -34], [-4, -38]]); _dusmen(y.call(-28, -12), 0, [[-28, -12], [28, -8], [36, -36], [-6, -40]])
	_dusmen(y.call(60, 10), 0, [[60, 10], [-60, 10], [-60, -92], [60, -92]], false, "dolan"); _dusmen(y.call(62, 12), 0, [[62, 12], [-62, 12], [-62, -94], [62, -94]], false, "dolan")
	_dusmen(y.call(-31, -60), PI); _dusmen(y.call(-21, -62), PI * .5, [], false, "dolan"); _dusmen(y.call(-20, -57), 0)
	_dusmen(y.call(18, -66), PI); _dusmen(y.call(24, -65), PI, [], false, "dolan"); _dusmen(y.call(29, -67), 0, [], false, "dolan"); _dusmen(y.call(-34, -22), -PI * .5)
	ilk_say = esgerler.size()

func dusmenler() -> Array: return esgerler.filter(func(e): return e.teref == 1)
func bizimkiler() -> Array:
	var a := []
	if oyuncu: a.append(oyuncu)
	for e in esgerler: if e.teref == 0: a.append(e)
	return a
func dusmen_hedefleri() -> Array: return bizimkiler() + ([dron] if dron else [])
func canlilar() -> Array:
	var a := []
	for e in esgerler: if not e.beden.olu: a.append(e)
	if oyuncu and not oyuncu.beden.olu: a.append(oyuncu)
	return a

# ---------- plan ----------
func kesfiyyat() -> void:
	kesf.clear(); var r := RandomNumberGenerator.new(); r.seed = 41; ayiq = false
	for e in dusmenler():
		var a := r.randf(); var x := Vector2(r.randfn(), r.randfn()); var icerde: bool = not xerite.isin(e.global_position + Vector3(0, 2.0, 0), e.global_position + Vector3(0, 30, 0)).is_empty()
		if 1 in secim.kesf and not icerde and a < .85: kesf[e] = {p=e.global_position, r=2.0, t=0.0}
		elif 0 in secim.kesf and not icerde and a < .55: kesf[e] = {p=e.global_position + Vector3(x.x, 0, x.y) * 8, r=15.0, t=0.0}
		elif 2 in secim.kesf and e.sira % 3 == 0: kesf[e] = {p=e.global_position + Vector3(x.x, 0, x.y) * 13, r=26.0, t=0.0, ad="radio"}
	if 2 in secim.kesf: kesf[kecid] = {p=kecid.global_position + Vector3(4, 0, -3), r=9.0, t=0.0, ad="REB"}

func plan_yolu(i: int) -> PackedVector2Array:
	var son_: Vector2 = [Vector2(0, 6), Vector2(-56, -40), Vector2(56, -47), Vector2(-34, -86)][i]; var a: Vector2 = GIRIS[i].p; var out := PackedVector2Array(); var n := int(a.distance_to(son_) / 12)
	for j in n + 1: out.append(a.lerp(son_, float(j) / n))
	return out

## Risk: yolun hər 12 m-i məlum düşmən mövqelərindən görünürmü (real görünüş xətti)
func risk_hesabla(i := -1) -> Dictionary:
	if i < 0: i = secim.giris
	var y := plan_yolu(i); var ac := 0.0; var ag := 0.0; yol_aciq.clear()
	for p in y:
		var q := xerite.yerde(p.x, p.y, 1.2); var g := 0
		for k in kesf: if k is Esger and kesf[k].p.distance_to(q) < 330 and xerite.gorunur(kesf[k].p + Vector3(0, 1.7, 0), q): g += 1
		yol_aciq.append(g > 0); ac += 1.0 if g else 0.0; ag += minf(g, 3) / 3.0
	var say := 0; for k in kesf: if k is Esger: say += 1
	var bilinmeyen := 1.0 - float(say) / ilk_say; var a := ac / y.size()
	return {aciq=a, uz=GIRIS[i].p.distance_to(y[-1]), say=say, risk=clampf(ag / y.size() * .55 + bilinmeyen * .35 + .28 - secim.deste * .06, 0, 1), i=i}

func muzakire(r: Dictionary) -> String:
	var t := "[b]Kəşfiyyatçı:[/b] "; var en := 0; var er := 9.0
	for i in GIRIS.size(): var x := risk_hesabla(i); if x.aciq < er: er = x.aciq; en = i
	risk_hesabla()
	t += "Ən az görünən yol: %s (%d%% açıq). " % [GIRIS[en].ad, er * 100] if en != secim.giris else "Seçdiyiniz yol ən az görünəndir. "
	if 1 in secim.kesf: t += "Dron uçuşundan sonra baza ayıq ola bilər. "
	t += "\n[b]Rabitəçi:[/b] " + ("REB stansiyası bunkerin yanındadır. " if 2 in secim.kesf else "REB stansiyasının yerini bilmirik, radio kəşfiyyat lazımdır. ")
	var d := 0; while d < 1200 and Reb.radio(self, kecid.global_position + Vector3(d, 0, 0)) < .5: d += 25
	t += "O işlədikcə %d m-dən yaxında topçu çağırmaq alınmaya bilər, atəşi uzaqdan verin." % d
	var s: String = SilahModel.ESAS[secim.silah]
	t += "\n[b]Atıcı:[/b] " + ("Snayperlə yaxın döyüşə girməyin, 300-600 m-dən qüllələri götürün." if s == "AWM" else ("M110 qüllələrə yaxşıdır, içəridə çətin olacaq." if s == "M110" else "Kazarma taxtadır, güllə divardan keçir. Qərargahın 25 sm kərpicindən isə heç bir gülləmiz keçmir, pəncərə, qapı və ya partlayıcı yük lazımdır."))
	return t

# ---------- əməliyyat ----------
func basla() -> void:
	if hal != "plan": return
	hal = "oyun"; plan.queue_free(); basladi = vaxt; kesf.erase(null)
	var g: Dictionary = GIRIS[secim.giris]; var p := xerite.yerde(g.p.x, g.p.y, .1)
	oyuncu = Oyuncu.new(self, SilahModel.ESAS[secim.silah]); add_child(oyuncu); oyuncu.global_position = p; oyuncu.rotation.y = atan2(p.x - Xerite.BAZA.x, p.z - Xerite.BAZA.y)
	for i in secim.deste:
		var e := Esger.new(self, 0, DESTE[i], ROL[rollar[i]].silah, i + 1); e.vezife = rollar[i]; e.yuk_say = 3 if rollar[i] == 5 else 0; e.sira = i; e.hal = "izle"; add_child(e)
		var f := Basis(Vector3.UP, oyuncu.rotation.y) * Vector3([-4, 4, -7, 7][i], 0, 4 + i); e.global_position = xerite.yerde(p.x + f.x, p.z + f.z, .1); e.baxis = oyuncu.rotation.y; esgerler.append(e)
	for e in dusmenler():
		e.set_physics_process(true)
		if 1 in secim.kesf and e.hal == "novbe" and randf() < .3: e.gorme[oyuncu] = .4
	hud = Hud.new(self); ui.add_child(hud)
	xe = XeriteEkran.new(self); ui.add_child(xe); xe.visible = false
	xe.secildi.connect(func(q: Vector2) -> void: isare = xerite.yerde(q.x, q.y); Ses.ui("klik", -14))
	fasile = Label.new(); fasile.text = "FASİLƏ\nEsc davam, Q çıxış, Y yenidən plan"; fasile.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER; fasile.vertical_alignment = VERTICAL_ALIGNMENT_CENTER; fasile.add_theme_font_size_override("font_size", 26); fasile.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT); fasile.visible = false; ui.add_child(fasile)
	process_mode = Node.PROCESS_MODE_ALWAYS; for n in [xerite, gulleler, topcu, kecid, oyuncu] + esgerler: n.process_mode = Node.PROCESS_MODE_PAUSABLE
	oyuncu.kam.current = true; Input.mouse_mode = Input.MOUSE_MODE_CAPTURED
	mesaj("Qərargah", "Əməliyyat başladı. Atəş açana qədər dəstə susur (9: icazə ver)."); _yoxla()

func mesaj(k: String, m: String) -> void: if hud: hud.mesaj(k, m); Ses.ui("radio", -22)

func _physics_process(dt: float) -> void:
	if get_tree().paused: return
	vaxt += dt
	if hal != "oyun": return
	yoxla_t -= dt; if yoxla_t <= 0: yoxla_t = 1.0; _yoxla()
	pelenq_t -= dt
	if pelenq_t <= 0:
		pelenq_t = 2.5
		for i in range(olculer.size() - 1, -1, -1): if vaxt - olculer[i].t > 5: olculer.remove_at(i)
		if kecid.isleyir and pelenq_rejim: _olc(kecid.global_position, "maneə")
	if oyuncu.beden.olu and hal == "oyun": _evez()

func _unhandled_input(e: InputEvent) -> void:
	if not (e is InputEventKey) or not e.pressed or e.echo: return
	var k: int = e.physical_keycode
	if k == KEY_F11: DisplayServer.window_set_mode(DisplayServer.WINDOW_MODE_WINDOWED if DisplayServer.window_get_mode() == DisplayServer.WINDOW_MODE_FULLSCREEN else DisplayServer.WINDOW_MODE_FULLSCREEN)
	if hal == "bitdi": if k in [KEY_ENTER, KEY_SPACE]: yeniden()
	if hal != "oyun": return
	if get_tree().paused:
		if k == KEY_ESCAPE: _fasile(false)
		elif k == KEY_Q: get_tree().quit()
		elif k == KEY_Y: yeniden()
		return
	match k:
		KEY_ESCAPE:
			if xe.visible: _xerite(false)
			else: _fasile(true)
		KEY_M, KEY_TAB: _xerite(not xe.visible)
		KEY_F1: hud.komek = not hud.komek
		KEY_T: topcu_cagir()
		KEY_V: dron_rejimi(not dron_baxis)
		KEY_G: if dron and dron_baxis: dron.evde = true; dron_rejimi(false)
		KEY_N: pelenq_rejim = not pelenq_rejim; pelenq_t = 0
		KEY_4: if not dron_baxis: _yuk_qoy()
		KEY_5: _emr("izle")
		KEY_6: _emr("dur")
		KEY_7: _emr("get")
		KEY_8: _emr("basdir")
		KEY_9: ates_icaze = not ates_icaze; mesaj("Komandir", "Atəş sərbəstdir." if ates_icaze else "Atəşi saxla.")

func _fasile(x: bool) -> void: get_tree().paused = x; fasile.visible = x; Input.mouse_mode = Input.MOUSE_MODE_VISIBLE if x else Input.MOUSE_MODE_CAPTURED
func yeniden() -> void: get_tree().paused = false; Input.mouse_mode = Input.MOUSE_MODE_VISIBLE; get_tree().reload_current_scene()
func _xerite(x: bool) -> void:
	xe.visible = x; oyuncu.idare = not x and not dron_baxis; oyuncu.nisan = false; oyuncu.nisan_qal = false; oyuncu.tetik = false; Input.mouse_mode = Input.MOUSE_MODE_VISIBLE if x else Input.MOUSE_MODE_CAPTURED
	if x: xe.size = Vector2(minf(get_viewport().get_visible_rect().size.x - 60, 1100), get_viewport().get_visible_rect().size.y - 50); xe.position = (get_viewport().get_visible_rect().size - xe.size) * .5; xe.olcek = xe.size.y / 620.0; xe.merkez = Vector2(oyuncu.global_position.x, oyuncu.global_position.z).lerp(Xerite.BAZA, .5)

## Verilmiş yerin 15 m yaxınında bu rolda sağ döyüşçü
func yaxin_rol(r: int, p: Vector3) -> Esger:
	for e in esgerler: if e.teref == 0 and e.vezife == r and e.doyuscu() and e.global_position.distance_to(p) < 15: return e
	return null
func rabite_db(p: Vector3) -> float:
	if hal == "plan": return 10.0 if 4 in rollar.slice(0, secim.deste) else 0.0
	return 10.0 if yaxin_rol(4, p) else 0.0

func _baxilan() -> Vector3:
	var c := oyuncu.kam; var h := xerite.isin(c.global_position, c.global_position - c.global_basis.z * 2500); return h.position if h else Vector3.INF

func _emr(x: String) -> void:
	var p := _baxilan(); var d := bizimkiler().filter(func(e): return e is Esger and e.doyuscu()); if d.is_empty(): return
	if x in ["get", "basdir"] and p == Vector3.INF: return
	for i in d.size():
		var e: Esger = d[i]
		match x:
			"izle", "dur": e.hal = x; e.basdir_t = 0
			"get": e.hal = "get"; e.emr_yer = p + Vector3((i % 2) * 2.4 - 1.2, 0, (i / 2) * 2.4 - 1.2); e.yol_hedef = Vector3.INF
			"basdir": e.basdir_yer = p + Vector3(0, .4, 0); e.basdir_t = 8; ates_icaze = true
	mesaj("Komandir", {izle="Arxamca!", dur="Mövqe tut!", get="Göstərdiyim yerə!", basdir="Ora basdırma atəşi!"}[x]); mesaj(d[0].ad, "Oldu.")

func _yuk_qoy() -> void:
	var ist := yaxin_rol(5, oyuncu.global_position); if ist and ist.yuk_say <= 0: ist = null
	if oyuncu.yuk_say <= 0 and ist == null: mesaj("Komandir", "Partlayıcı yük qalmayıb."); return
	var c := oyuncu.kam; var h := xerite.isin(c.global_position, c.global_position - c.global_basis.z * 2.6)
	if h.is_empty(): mesaj("Komandir", "Yük üçün divara və ya aparata yaxınlaşın."); return
	if ist: ist.yuk_say -= 1
	else: oyuncu.yuk_say -= 1
	mesaj("Komandir", "Yük qoyuldu, 8 saniyə!"); Ses.ui("klik", -6)
	var m := MeshInstance3D.new(); var b := BoxMesh.new(); b.size = Vector3(.2, .12, .08); m.mesh = b; m.material_override = xerite.materiallar["qum"]; add_child(m); m.global_position = h.position + h.normal * .05; var p: Vector3 = h.position + h.normal * .25
	get_tree().create_timer(8, false).timeout.connect(func() -> void: m.queue_free(); topcu.partlat(p, 1.2, 0))

# ---------- topçu, dron, radio ----------
func topcu_cagir() -> void:
	var p := isare; var menbe := "xəritə"
	if dron_baxis and dron and dron.keyf > .15: p = dron.nisan_p; menbe = "dron"
	elif oyuncu.lazer_p != Vector3.INF: p = oyuncu.lazer_p; menbe = "lazer"
	if p == Vector3.INF: mesaj("Batareya", "Koordinat yoxdur. Lazer (L), dron və ya xəritə (M) ilə hədəf verin."); return
	if top_qalan <= 0: mesaj("Batareya", "Mərmi limiti bitib."); return
	if topcu.ucusda.size(): mesaj("Batareya", "Mərmilər yoldadır, gözləyin."); return
	_bizi_esit()
	if randf() > Reb.radio(self, oyuncu.goz()) * 1.6: mesaj("Qərargah", "...kh... təkrar edin... kh..."); Ses.ui("kuy", -12); return
	for d in bizimkiler(): if d.global_position.distance_to(p) < 130: mesaj("Batareya", "RƏDD: hədəf bizimkilərə %d m-dir. Ən az 130 m." % d.global_position.distance_to(p)); return
	if menbe != "xəritə": p += Vector3(randfn(0, 1.5), 0, randfn(0, 1.5))
	isare = p; top_qalan -= 1; var t := topcu.ates_ac(p, 6)
	mesaj("Batareya", "%s, 6 mərmi, uçuş %d saniyə. (%s)" % [Xerite.koordinat(p), t, menbe])
	get_tree().create_timer(t - 5, false).timeout.connect(func() -> void: mesaj("Batareya", "5 saniyə, sığının!"))
	get_tree().create_timer(t + 10, false).timeout.connect(func() -> void:
		var g := xerite.gorunur(oyuncu.goz(), p + Vector3(0, 6, 0)) or (dron != null and dron.keyf > .2 and xerite.gorunur(dron.global_position, p + Vector3(0, 3, 0)))
		if g and hal == "oyun": topcu.duzelis(); mesaj("Batareya", "Düşmələri gördünüz, düzəliş edildi. Növbəti atəş dəqiq olacaq."))

func dron_rejimi(x: bool) -> void:
	if xe.visible: _xerite(false)
	if x and not dron:
		if dron_say <= 0: mesaj("Dron", "Aparat qalmayıb."); return
		dron_say -= 1; dron = Dron.new(self); dron.process_mode = Node.PROCESS_MODE_PAUSABLE; add_child(dron); dron.global_position = oyuncu.goz() + Vector3(0, 1.2, 0) - oyuncu.global_basis.z; dron.rotation.y = oyuncu.rotation.y; dron.buraxildi()
	if not x and not dron_baxis: return
	dron_baxis = x and dron != null; oyuncu.idare = not dron_baxis; oyuncu.nisan = false; oyuncu.nisan_qal = false; oyuncu.tetik = false
	if dron: dron.aktiv = dron_baxis; if dron_baxis: dron.evde = false
	(dron.kam if dron_baxis else oyuncu.kam).current = true
func dron_itdi() -> void: dron_rejimi(false); if dron: dron.queue_free(); dron = null
func dron_qayitdi() -> void: dron_itdi(); dron_say = 1; mesaj("Dron", "Aparat qayıtdı, batareya dəyişildi.")

func sualanma(p: Vector3, tip: String, _uz: float) -> void: if pelenq_rejim: _olc(p, tip)
func _olc(p: Vector3, tip: String) -> void:
	var o := oyuncu.global_position; var a := atan2(p.x - o.x, -(p.z - o.z)) + randfn(0, deg_to_rad(2.0)); olculer.append({a=a, t=vaxt, tip=tip})
	if pelenq.is_empty() or pelenq[-1].p.distance_to(Vector2(o.x, o.z)) > 25 or absf(angle_difference(pelenq[-1].a, a)) > .12: pelenq.append({p=Vector2(o.x, o.z), a=a, t=vaxt}); if pelenq.size() > 14: pelenq.pop_front()

## Bizim hər radio çağırışımızı düşmənin REB postu da pelenqləyə bilər
func _bizi_esit() -> void:
	if not kecid.isleyir or randf() > .4: return
	bizi_tapdi += 1; var n := 0
	for e in dusmenler(): if e.doyuscu() and e.rol == "dolan" and e.hal == "novbe" and n < 2: e.xeber(oyuncu.global_position, 45); e.hal = "subhe"; n += 1
	if n: mesaj("Rabitəçi", "Efirimizi pelenqləyiblər, yerinizi dəyişin!")

# ---------- hadisələr ----------
func gulle_kecdi(a: Vector3, b: Vector3, s: Node) -> void:
	for e in esgerler:
		if e == s or not e.doyuscu(): continue
		var m := e.merkez(); var q := Geometry3D.get_closest_point_to_segment(m, a, b); var u := q.distance_squared_to(m)
		if u < 9 and q != a:
			e.bastir(.34 / (1.0 + sqrt(u) * .5)); if s and s.teref != e.teref and is_instance_valid(s): e.xeber(s.global_position, 12)
func ates_sesi(p: Vector3, s: Node) -> void:
	if s == oyuncu and not ates_icaze: ates_icaze = true
	if vaxt - son_atis < .25 and s != oyuncu: return
	son_atis = vaxt
	for e in dusmenler(): if s.teref == 0: var m: float = e.global_position.distance_to(p); if m < 520: e.xeber(p, m * .13)
func sesi_yay(p: Vector3, r: float, _s: Node) -> void: for e in dusmenler(): if e.global_position.distance_to(p) < r: e.xeber(p, 26)
func partlayis_oldu(p: Vector3) -> void: for e in dusmenler(): if e.hal == "novbe" and e.global_position.distance_to(p) < 400: e.hal = "subhe"; e.son_yer = p + Vector3(randfn(0, 25), 0, randfn(0, 25)); e.son_vaxt = vaxt
func heyecan(p: Vector3, m: Esger) -> void: for e in dusmenler(): if e != m: e.xeber(p, 14)
func kesf_et(e: Node, _k: String) -> void: kesf[e] = {p=e.global_position, r=1.0, t=vaxt}
func itki(e: Esger) -> void:
	if e.teref == 1 and e.beden.olu: kesf.erase(e)
	_yoxla.call_deferred()

func _yoxla() -> void:
	if hal != "oyun": return
	var d := dusmenler().filter(func(e): return e.doyuscu())
	if d.size() <= 3 and ayiq_mi(): for e in d: if not e.gorur and e.basqi > .3 or d.size() == 1 and e.basqi > .5: e.teslim_ol(); mesaj("Kəşfiyyatçı", "Biri təslim olur, atəş açmayın!")
	if d.size() <= 3 and d.size() > 0 and ayiq_mi():
		# son qalanlar: kəşfiyyat təxmini yerlərini verir, ümidsiz qalanlar isə təslim ola bilər
		if vaxt - son_yer_t > 20:
			son_yer_t = vaxt; mesaj("Kəşfiyyatçı", "Qalan düşmənin təxmini yeri xəritədədir (M).")
			for e in d: kesf[e] = {p=e.global_position + Vector3(randfn(0, 4), 0, randfn(0, 4)), r=12.0, t=vaxt}
		for e in d:
			var yaxin := bizimkiler().any(func(b): return b.canli() and b.global_position.distance_to(e.global_position) < 30)
			if not e.sabit and not e.gorur and randf() < (.10 if yaxin else .012): e.teslim_ol(); mesaj("Kəşfiyyatçı", "Biri təslim olur, atəş açmayın!")
	d = d.filter(func(e): return e.doyuscu()); meqsed = "Döyüşən düşmən: %s    REB stansiyası: %s" % [("təxminən %d" % (int(ceil(d.size() / 4.0)) * 4)) if d.size() > 4 else str(d.size()), "işləyir" if kecid.isleyir else "susdurulub"]
	if d.is_empty() and not kecid.isleyir: _bitir(true)
func ayiq_mi() -> bool: return dusmenler().any(func(e): return e.beden.olu)

## Komandir həlak olsa idarə növbəti döyüşçüyə keçir
func _evez() -> void:
	itkiler += 1; dron_rejimi(false)
	var d := bizimkiler().filter(func(e): return e is Esger and e.doyuscu())
	if d.is_empty(): _bitir(false); return
	var e: Esger = d[0]; var kohne := oyuncu; var yeni := Oyuncu.new(self, e.silah); add_child(yeni); kohne.govde.mesh.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_ON; yeni.process_mode = Node.PROCESS_MODE_PAUSABLE; yeni.ad = e.ad; yeni.global_position = e.global_position; yeni.rotation.y = e.rotation.y; yeni.beden = e.beden
	esgerler.erase(e); e.queue_free(); oyuncu = yeni; kohne.queue_free(); yeni.kam.current = true; mesaj(yeni.ad, "Komandir həlak oldu (%s). Komandanlığı mən götürürəm." % kohne.beden.sebeb)

func _bitir(q: bool) -> void:
	hal = "bitdi"; Input.mouse_mode = Input.MOUSE_MODE_VISIBLE; oyuncu.idare = false; if xe.visible: xe.visible = false
	var olu := itkiler; var yar := 0; var s := gulleler.stat; var t := vaxt - basladi; var do_ := 0; var tes := 0; var dy := 0
	for e in esgerler:
		if e.teref == 0:
			if e.beden.olu: olu += 1
			elif e.beden.yaralar.size(): yar += 1
		elif e.beden.olu: do_ += 1
		elif e.hal == "teslim": tes += 1
		elif e.hal == "yerde": dy += 1
	son = ColorRect.new(); son.color = Color(.03, .04, .04, .86); son.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT); ui.add_child(son); var l := RichTextLabel.new(); l.bbcode_enabled = true; l.size = Vector2(760, 520); son.add_child(l); l.position = (get_viewport().get_visible_rect().size - l.size) * .5; l.add_theme_font_size_override("normal_font_size", 18); l.add_theme_font_size_override("bold_font_size", 32)
	var org := []; for x in s.orqan: org.append("%s %d" % [x, s.orqan[x]])
	l.text = "[b]%s[/b]\n\nMüddət: %d:%02d\nBizim itki: %d həlak, %d yaralı\nDüşmən: %d həlak, %d təslim, %d yaralı\n\nAtışlarınız: %d, dəyən: %d (%d%%)\nƏn uzaq dəymə: %d m\nDeşilən maneə (hamı): %d, rikoşet: %d\nZədələdiyiniz orqanlar: %s\nDüşmən bizi pelenqləyib: %d dəfə\n\n[color=#e0c060]Enter: yeni plan[/color]" % ["BAZA TƏMİZLƏNDİ" if q else "ƏMƏLİYYAT UĞURSUZ", int(t) / 60, int(t) % 60, olu, yar, do_, tes, dy, s.atis, s.deyen, 100.0 * s.deyen / maxi(s.atis, 1), s.uzaq, s.desme, s.rikoset, ", ".join(org) if org else "yoxdur", bizi_tapdi]
