class_name Oyuncu
extends CharacterBody3D
## Birinci şəxs: kütlədən asılı hərəkət, yorğunluq, nəfəs, impulsdan hesablanan geri təpmə, real sıfırlama.

var oyun: Node
var teref := 0
var ad := "Komandir"
var beden := Beden.new()
var govde: Govde
var bas := Node3D.new(); var kam := Camera3D.new(); var model := Node3D.new()
var cs := CollisionShape3D.new()
var silah := "M4A1"; var S: Dictionary
var slotlar: Array[Dictionary] = []; var sl := 0   ## {ad, lule: güllə növü və ya "", daraq: {n, nov}, ehtiyat: [{n, nov}], avto, sifir}
var hisse := {}; var dol := {}; var surgu_t := -1.0; var surgu_g := 0.0; var dey_t := 0.0; var dey_hedef := -1
var qol_k := Node3D.new(); var qs: Skelet; var qumbara := 3; var at_t := -1.0; var atildi := false
var nisan_qal := false; var nisan_bas := -1.0; var gecik := Vector2.ZERO; var teti_k := 0.0
var avto := true; var sifir := 100; var sifir_b := 0.0
var durus := 0; var hund := 1.66; var meyl := 0.0; var egil := 0.0
var nisan := false; var nisan_k := 0.0
var tepme := Vector2.ZERO; var tepme_v := Vector2.ZERO; var geri := 0.0; var geri_v := 0.0
var sirg := Vector2.ZERO; var yorgun := 0.0; var nefes_t := 0.0; var nefes_borc := 0.0
var basqi := 0.0; var ates_t := 0.0; var sari_t := 0.0; var addim := 0.0
var tetik := false; var yuk := 0.0; var yuk_say := 2
var lazer := false; var lazer_p := Vector3.INF; var lazer_m := 0.0
var idare := true; var t := 0.0
var zrb: Array = []                ## gözləyən mexaniki zərbələr [qalan vaxt, bucaq impulsu, geri impulsu]
var burul := 0.0; var burul_v := 0.0; var yer_ := Vector2.ZERO; var yer_v := Vector2.ZERO   ## silahın lülə oxu ətrafında burulması və yana-yuxarı yerdəyişməsi
var sars := 0.0; var salvo := 0; var son_at := -9.0; var yigi := 0.0; var dus_v := 0.0; var otaq_t := 0.0; var yan_e := 0.0; var gun: DirectionalLight3D; var gun_h := 1.0
var kuy := FastNoiseLite.new()
const FOV := 58.0

func _init(o: Node, w: String) -> void:
	oyun = o
	collision_layer = 2; collision_mask = 1; floor_max_angle = deg_to_rad(50); floor_snap_length = .35
	var c := CapsuleShape3D.new(); c.radius = .24; c.height = 1.72; cs.shape = c; cs.position.y = .88; add_child(cs)
	govde = Govde.new(self, true, false); add_child(govde)
	add_child(bas); bas.add_child(kam); kam.add_child(model); kam.near = .02; kam.far = 4500; kam.fov = FOV
	# Silahın günəşi: oyunçunun öz bədəni silaha kölgə salmasın. Kölgədə olub-olmamağımız şüa ilə yoxlanır.
	gun = DirectionalLight3D.new(); gun.top_level = true; gun.light_cull_mask = 2; gun.sky_mode = DirectionalLight3D.SKY_MODE_LIGHT_ONLY; gun.light_color = Color(1.0, .94, .85); gun.light_energy = 2.4; gun.basis = Basis.looking_at(-Xerite.GUNES.normalized()); add_child(gun)
	kuy.frequency = .35; _qollar(); slotlar = [yeni_slot(w), yeni_slot("P38")]; sec(0)

static func yeni_slot(w: String) -> Dictionary:
	var d: Dictionary = SilahModel.S[w]; var nov := SilahModel.patronlar(w); var e := []
	for i in d.daraq_say: e.append({n=d.daraq, nov=nov[1] if nov.size() > 1 and i < d.daraq_say / 3 else nov[0]})
	return {ad=w, lule=d.patron, daraq={n=d.daraq, nov=d.patron}, ehtiyat=e, avto=d.avto, sifir=d.sifir}

## Birinci şəxs qolları: əsgərin öz modelindən kəsilib, silahı skelet həlli ilə tutur
func _qollar() -> void:
	var n: Node3D = Govde.SilahModel_sehne("res://model/esger/qollar.glb").instantiate(); kam.add_child(qol_k); qol_k.add_child(n)
	var sk: Skeleton3D = n.find_children("*", "Skeleton3D", true, false)[0]; qs = Skelet.new(sk); var m: MeshInstance3D = sk.get_child(0)
	m.layers = 2; m.set_surface_override_material(0, Govde.parca("m01_body", "d")); m.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; m.extra_cull_margin = 2.0
	var b := Basis(Vector3.UP, -.42) * Govde.R180; qol_k.transform = Transform3D(b, -(b * Vector3(0, 1.70, .10)))
	qs.barmaq("R", [.35, .55, 1.25, 1.3, 1.3]); qs.barmaq("L", [.25, .85, .9, .95, .95])

func sec(i: int) -> void:   ## silahı ələ al
	sl = i; var w: Dictionary = slotlar[i]; silah = w.ad; S = SilahModel.S[silah]; avto = w.avto; dol = {}; surgu_t = -1; surgu_g = 0; at_t = -1
	for c in model.get_children(): c.queue_free()
	hisse = SilahModel.yarat(model, silah)
	for m in model.find_children("*", "MeshInstance3D", true, false): m.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; m.layers = 2
	govde.silah_ver(silah); sifirla(w.sifir); yuk = 20.0 + yuk_say * 1.5 + qumbara * .4
	for q in slotlar:
		var d: Dictionary = SilahModel.S[q.ad]; var p: Dictionary = Balistika.PATRON[d.patron]; yuk += d.kutle + .12 * (q.ehtiyat.size() + 1)
		for e in q.ehtiyat + [q.daraq]: yuk += e.n * (p.kutle + p.barit) * 1.9

func sifirla(m: int) -> void:
	sifir = clampi(m, 50 if S.has("tapanca") else 100, 1200 if S.optik == "optika" else 500); slotlar[sl].sifir = sifir; sifir_b = Balistika.sifir_bucagi(S.patron, sifir, S.nh)

func deyis(i: int) -> void:
	if i == sl and dey_hedef < 0 or i >= slotlar.size() or dey_t > 0: return
	dey_hedef = i; dey_t = .75; dol = {}; tetik = false; Ses.ui("toxunma", -18)

func canli() -> bool: return not beden.olu
func goz() -> Vector3: return global_position + Vector3(0, hund, 0)
func merkez() -> Vector3: return global_position + Vector3(0, hund * .7, 0)
func sahe() -> float: return [.55, .32, .12][durus]
func bastir(x: float) -> void: basqi = minf(basqi + x, 1.5)
func zirehe(e: float, _b: Dictionary) -> void: beden.zirehe_deydi(e); bastir(1.2); oyun.hud.zerbe(.5)
func vuruldu(_b, _z, _h, _o, _i, _p, _m) -> void: bastir(1.4); oyun.hud.zerbe(1.0); tepme_v += Vector2(randfn(0, 2), 2); sars = 1.2; burul_v += randfn(0, 1.5); yer_v += Vector2(randfn(0, .3), -.5)
func dalga(kpa: float, _p: Vector3) -> void:
	beden.dalga(kpa); basqi = minf(basqi + kpa / 15.0, 1.5); sars = minf(sars + kpa / 14.0, 1.8); tepme_v += Vector2(randfn(0, 1), 1) * minf(kpa / 12.0, 3)
	if kpa > 35: Ses.ui("cinqilti", -14)

func _unhandled_input(e: InputEvent) -> void:
	if not idare or beden.huşsuz: return
	if e is InputEventMouseMotion and Input.mouse_mode == Input.MOUSE_MODE_CAPTURED:
		var h := .0021 * tan(deg_to_rad(kam.fov * .5)) / tan(deg_to_rad(FOV * .5)) * (.8 if nisan else 1.0)
		if e.relative.y > 0: yigi = maxf(yigi - e.relative.y * h, 0)   # oyunçu lüləni özü aşağı çəkir
		gecik += Vector2(-e.relative.x, -e.relative.y) * h * .10; gecik = gecik.limit_length(.09); rotation.y -= e.relative.x * h; meyl = clampf(meyl - e.relative.y * h, -1.45, 1.45)
	elif e is InputEventMouseButton:
		match e.button_index:
			MOUSE_BUTTON_LEFT:
				tetik = e.pressed
				if e.pressed: _atis_cehdi(true)
			MOUSE_BUTTON_RIGHT: _nisan_dugme(e.pressed)
			MOUSE_BUTTON_WHEEL_UP, MOUSE_BUTTON_WHEEL_DOWN:
				var y := 1 if e.button_index == MOUSE_BUTTON_WHEEL_UP else -1
				if e.pressed: if nisan: sifirla(sifir + y * (100 if sifir + y > 100 else 50)); Ses.ui("klik", -20)
				if e.pressed and not nisan: deyis((sl + 1) % slotlar.size())
	elif e is InputEventKey and e.pressed and not e.echo:
		match e.physical_keycode:
			KEY_C: durus = 0 if durus == 1 else 1
			KEY_Z: durus = 0 if durus == 2 else 2
			KEY_R: doldur()
			KEY_X: nov_deyis()
			KEY_F: gotur()
			KEY_G: if at_t < 0 and dol.is_empty() and qumbara > 0: at_t = 0; atildi = false
			KEY_1: deyis(0)
			KEY_2: deyis(1)
			KEY_B: if S.avto: avto = not avto; slotlar[sl].avto = avto; Ses.ui("klik", -12)
			KEY_L: lazer = not lazer; Ses.ui("klik", -14)

## Sağ düymə: basılı saxla = nişan, qısa bas = nişanda qal, təkrar bas = çıx
func _nisan_dugme(basildi: bool) -> void:
	if basildi:
		if nisan_qal: nisan_qal = false; nisan = false; nisan_bas = -1.0
		else: nisan = true; nisan_bas = t
	elif nisan_bas >= 0:
		if t - nisan_bas < .22: nisan_qal = true
		else: nisan = false
		nisan_bas = -1.0

# ---------- daraq, güllə növü, silah götürmə ----------
func say_nov(nov: String) -> int: return slotlar[sl].ehtiyat.filter(func(e): return e.nov == nov).size()
func doldur(nov := "") -> void:
	var w := slotlar[sl]
	if dol or dey_t > 0 or at_t >= 0 or surgu_t >= 0: return
	if nov == "" and w.daraq.n >= S.daraq and w.lule != "": return
	var ist: String = nov if nov else w.daraq.nov; var en := -1
	for i in w.ehtiyat.size(): if w.ehtiyat[i].nov == ist and (en < 0 or w.ehtiyat[i].n > w.ehtiyat[en].n): en = i
	if en < 0 and nov == "": for i in w.ehtiyat.size(): if en < 0 or w.ehtiyat[i].n > w.ehtiyat[en].n: en = i
	if en < 0: oyun.mesaj(ad, "Bu növ daraq qalmayıb." if w.ehtiyat else "Daraq bitdi! Yerdən silah götürün (F)."); return
	if w.ehtiyat[en].n <= w.daraq.n and nov == "" and w.lule != "": return
	var bos: bool = w.lule == ""; dol = {u=0.0, T=(S.bos if bos else S.doldur) * (2.0 - beden.qol), bos=bos, yeni=w.ehtiyat[en], cixdi=false, oturdu=false, bagla=false}; w.ehtiyat.remove_at(en); Ses.ui("toxunma", -14)

func nov_deyis() -> void:   ## X: adi / zirehdeşən
	var n := SilahModel.patronlar(silah); if n.size() < 2: oyun.mesaj(ad, "Bu silah üçün bir növ patron var."); return
	var c: String = slotlar[sl].daraq.nov; doldur(n[1] if c == n[0] else n[0])

func yaxin_silah() -> YerSilah:
	var en: YerSilah = null; var em := INF; var on := -kam.global_basis.z
	for y in get_tree().get_nodes_in_group("yer_silah"):
		var v: Vector3 = y.global_position - kam.global_position; var m := v.length() * (1.6 - v.normalized().dot(on)); if v.length() < 2.7 and v.dot(on) > 0 and m < em: em = m; en = y
	return en

func gotur() -> void:
	var y := yaxin_silah(); if y == null or dey_t > 0 or dol: return
	for w in slotlar: if w.ad == y.ad:   # eyni silah: yalnız daraqlar
		var n: int = y.ehtiyat.size() + (1 if y.daraq.n > 0 else 0); if n == 0: oyun.mesaj(ad, "Silahda patron yoxdur."); return
		w.ehtiyat.append_array(y.ehtiyat); if y.daraq.n > 0: w.ehtiyat.append(y.daraq)
		oyun.mesaj(ad, "%d daraq götürüldü (%s)." % [n, y.ad]); Ses.ui("daraq", -10); y.queue_free(); return
	var i := 1 if SilahModel.S[y.ad].has("tapanca") else 0; var k := slotlar[i]
	var at := YerSilah.new(k.ad); at.daraq = k.daraq.duplicate(); at.daraq.n += 1 if k.lule != "" else 0; at.ehtiyat = k.ehtiyat; oyun.add_child(at); at.process_mode = Node.PROCESS_MODE_PAUSABLE
	at.global_transform = Transform3D(Basis(Vector3.UP, rotation.y + 1.3) * Basis(Vector3.BACK, 1.4), global_position + Vector3(0, .8, 0) - global_basis.z * .5); at.linear_velocity = -global_basis.z * .6
	slotlar[i] = {ad=y.ad, lule=y.daraq.nov if y.daraq.n > 0 else "", daraq={n=maxi(y.daraq.n - 1, 0), nov=y.daraq.nov}, ehtiyat=y.ehtiyat, avto=SilahModel.S[y.ad].avto, sifir=SilahModel.S[y.ad].sifir}
	oyun.mesaj(ad, "%s götürüldü." % y.ad); y.queue_free(); sec(i); dey_t = .38; dey_hedef = -1; Ses.ui("daraq", -8)

func _atis_cehdi(ilk: bool) -> void:
	if dol or ates_t > 0 or sari_t > 0 or surgu_t >= 0 or dey_t > 0 or at_t >= 0 or not idare or beden.huşsuz: return
	var w := slotlar[sl]
	if w.lule == "":
		if ilk: Ses.ui("klik", -10); if w.ehtiyat.size(): doldur()
		return
	if not (ilk or avto): return
	var nov: String = w.lule; ates_t = (0.0 if t - son_at > .3 else ates_t) + 60.0 / S.tempo; salvo = salvo + 1 if t - son_at < .25 else 1; son_at = t; teti_k = 1.0; w.lule = ""
	if S.has("surgulu"): surgu_t = 0.0
	else:
		if w.daraq.n > 0: w.daraq.n -= 1; w.lule = w.daraq.nov
		surgu_g = 1.0; _gilz_at(nov)
	var yon := istiqamet(); var sigma: float = S.moa * .000291 / 3.0; var ag: Vector3 = model.global_transform * (hisse.agiz as Vector3)
	var agiz: Vector3 = kam.global_position - kam.global_basis.y * S.nh + yon * .6
	if nisan_k < .8: agiz = ag; yon = (kam.global_position + yon * 40.0 - agiz).normalized()   # beldən atəş: lülə 40 m-də nişan xətti ilə kəsişir
	yon = (yon + kam.global_basis.x * randfn(0, sigma) + kam.global_basis.y * randfn(0, sigma)).normalized()
	if not oyun.xerite.gorunur(kam.global_position, agiz): agiz = kam.global_position + yon * .1
	oyun.gulleler.at(agiz, yon * Balistika.PATRON[nov].v0 * randfn(1, .004) + Vector3(velocity.x, 0.0 if is_on_floor() else velocity.y, velocity.z), nov, self, w.daraq.n % 5 == 0)
	oyun.gulleler.agiz_alovu(ag, -model.global_basis.z, .8 if S.has("tapanca") else 1.0)
	Ses.ates(S.patron, agiz, true); oyun.ates_sesi(agiz, self)
	# Geri təpmə: bucaq sürəti ω = I·h/J ; duruş gövdənin nə qədər möhkəm dayaq olduğunu müəyyən edir.
	# Avtomatik silahda impuls iki hissədə gəlir: güllə + qaz dərhal, sürgü çərçivəsi isə arxaya çatanda. Sürgü qabağa bağlananda lülə bir az enir.
	var I := Balistika.tepme_impulsu(nov, S.qaz); var om: float = I * S.qol / S.J * [1.05, .95, .84][durus] * (1.0 if nisan else 1.25) * (1.6 - .6 * beden.qol); var T: float = 60.0 / S.tempo; var g: float = I / (S.kutle + 2.5)
	var p1 := 1.0 if S.has("surgulu") else .66; var ct := signf(randf() - .42)
	tepme_v += Vector2(om * randfn(.10, .26), om) * p1; geri_v += g * 1.55 * p1; burul_v += ct * om * randf_range(.55, 1.25); yer_v += Vector2(randfn(.02, .05), randf_range(.03, .10)) * g; sars = minf(sars + .30 + g * .28, 1.25)
	if not S.has("surgulu"): zrb.append([minf(T * .40, .034), om * (1 - p1) * 1.15, g * 1.55 * (1 - p1)]); zrb.append([minf(T * .86, .075), -om * .16, -g * .30])
	# atıcının tutmadığı qalxma: ilk atəşlərdə böyükdür, sonra bədən ona uyğunlaşır
	var qx := om * .0068 / (1.0 + .16 * (salvo - 1)) * randf_range(.7, 1.3); meyl = minf(meyl + qx, 1.45); yigi += qx * .55; rotation.y += om * randfn(-.0006, .0030)

func _gilz_at(nov: String) -> void:
	var b := model.global_basis; oyun.gulleler.gilz_at(model.global_transform * (hisse.gilz as Vector3), (b.x * randf_range(3.0, 4.6) + b.y * randf_range(.9, 1.9) - b.z * randf_range(.1, 1.5)) + velocity, nov, b)

## Güllənin çıxma istiqaməti: kamera + silahın kameraya nisbətən yayınması + sıfırlama bucağı
func silah_ferqi() -> Vector2: return (tepme + sirg) * (1.0 - _kam_payi())
func _kam_payi() -> float: return 1.0 if S.optik == "optika" and nisan_k > .9 else .45
func istiqamet() -> Vector3:
	var f := silah_ferqi(); var b := kam.global_basis
	if nisan_k < .5: f += Vector2(-.004, .002)
	return (b * Basis.from_euler(Vector3(f.y + sifir_b, f.x, 0)) * Vector3.FORWARD).normalized()

func _physics_process(dt: float) -> void:
	t += dt; beden.yenile(dt); basqi = maxf(basqi - dt * .45, 0); ates_t = maxf(ates_t - dt, -dt)
	_mexanizm(dt)
	if tetik and avto: _atis_cehdi(false)
	if beden.huşsuz: durus = 2; nisan = false; nisan_qal = false
	var k := func(a: int) -> bool: return idare and not beden.huşsuz and Input.is_physical_key_pressed(a)
	var g := Vector2(float(k.call(KEY_D)) - float(k.call(KEY_A)), float(k.call(KEY_S)) - float(k.call(KEY_W))).limit_length()
	var qac: bool = k.call(KEY_SHIFT) and g.y < -.5 and durus == 0 and not nisan and yorgun < .95 and beden.ayaq > .5
	var maks: float = [2.9, 1.5, .55][durus] * (1.95 if qac else 1.0) * (.55 if nisan else 1.0) * clampf(1.28 - yuk / 100.0, .6, 1.05) * beden.ayaq * lerpf(.6, 1, beden.gucu())
	if sari_t > 0: maks *= .15
	var w := (Basis(Vector3.UP, rotation.y) * Vector3(g.x, 0, g.y)) * maks; var ivme := 9.0 if is_on_floor() else 1.0
	velocity.x = move_toward(velocity.x, w.x, ivme * dt); velocity.z = move_toward(velocity.z, w.z, ivme * dt)
	if is_on_floor():
		if k.call(KEY_SPACE) and durus == 0 and yorgun < .9 and beden.ayaq > .7: velocity.y = 3.0; yorgun += .06
		elif velocity.y < 0: velocity.y = -.5
	velocity.y -= Balistika.G * dt; var vy := velocity.y; move_and_slide(); if is_on_floor() and vy < -2.2: yer_v.y += vy * .13; tepme_v.y += vy * .10; sars = minf(sars - vy * .06, 1); Ses.ui(_addim_sesi(), -12, .8)
	var hiz := Vector2(velocity.x, velocity.z).length()
	yorgun = clampf(yorgun + (dt * .045 * yuk / 28.0 if qac and hiz > 2 else -dt * .05 * beden.nefes), 0, 1)
	addim += hiz * dt
	if addim > (1.1 if qac else .8) and is_on_floor(): addim = 0; Ses.ui(_addim_sesi(), -12 if qac else (-20 if durus == 0 else -29), randf_range(.9, 1.1)); if qac: yer_v += Vector2(.05 * signf(sin(t * 7)), -.10); oyun.sesi_yay(global_position, [22.0 if qac else 9.0, 3.5, 1.5][durus], self)
	var hh: float = [1.66, 1.10, .38][durus]; hund = move_toward(hund, hh, dt * 2.2)
	(cs.shape as CapsuleShape3D).height = clampf(hund + .1, .5, 1.75); cs.position.y = (cs.shape as CapsuleShape3D).height * .5 + .02
	govde.durus = clampf((1.66 - hund) / .56, 0, 1) + clampf((1.10 - hund) / .78, 0, 1); govde.poza(hiz, meyl, not qac, dt)
	egil = move_toward(egil, float(k.call(KEY_E)) - float(k.call(KEY_Q)), dt * 4)
	_akustika(dt); _sari(dt, k.call(KEY_H)); _silah(dt, k.call(KEY_SHIFT), hiz, qac); _lazer()

## Ayaq altındakı səthə görə addım səsi; tavan altında otaq akustikası
func _addim_sesi() -> String:
	var h: Dictionary = oyun.xerite.isin(global_position + Vector3(0, .3, 0), global_position - Vector3(0, .5, 0)); var m: String = h.collider.get_meta("mat", "torpaq") if h else "torpaq"
	return "addimt" if m == "agac" else ("addim" if m in ["torpaq", "qum"] else "addimb")
func _akustika(dt: float) -> void:
	gun.light_energy = move_toward(gun.light_energy, 2.4 * gun_h, dt * 9); gun.visible = kam.current; otaq_t -= dt; if otaq_t > 0: return
	otaq_t = .12; gun_h = 1.0 if oyun.xerite.gorus(kam.global_position - kam.global_basis.y * .15 - kam.global_basis.z * .3, kam.global_position + Xerite.GUNES.normalized() * 120) else 0.0; Ses.otaq = 0.0 if oyun.xerite.isin(kam.global_position, kam.global_position + Vector3(0, 9, 0)).is_empty() else 1.0; Ses.kar = clampf(beden.qulaq / 9.0, 0, 1)

func _sari(dt: float, basili: bool) -> void:
	var y := beden.sarinacaq()
	if basili and y:
		sari_t += dt
		if sari_t > 3.5: beden.sari(y); sari_t = 0
	else: sari_t = 0

func _silah(dt: float, tut: bool, hiz: float, qac: bool) -> void:
	nisan_k = move_toward(nisan_k, 1.0 if nisan and not dol and dey_t <= 0 and at_t < 0 and not qac else 0.0, dt * (4.4 - S.kutle * .32))
	# yay-amortizator: çiyin və əzələ reaksiyası. Silahın öz tezliyi gövdəninkindən yüksəkdir.
	for i in range(zrb.size() - 1, -1, -1):
		zrb[i][0] -= dt; if zrb[i][0] <= 0: tepme_v += Vector2(zrb[i][1] * randfn(.08, .22), zrb[i][1]); geri_v += zrb[i][2]; burul_v -= zrb[i][1] * randf_range(.2, .7) * signf(burul_v + .001); zrb.remove_at(i)
	# Çiyinə sıxılmış avtomat 4-5 Hs ilə geri qayıdır (gövdənin yavaş yırğalanması deyil); beldən atəşdə dayaq zəifdir.
	var w0: float = [27.0, 29.0, 31.0][durus] * lerpf(.62, 1.0, nisan_k) * lerpf(.6, 1, beden.qol) * (.62 if S.has("tapanca") else 1.0); var z := .8
	for _i in 4:
		var h := dt * .25; tepme_v += (-tepme * w0 * w0 - tepme_v * 2 * z * w0) * h; tepme += tepme_v * h
		geri_v += (-geri * 520 - geri_v * 27) * h; geri = clampf(geri + geri_v * h, -.03, .06); burul_v += (-burul * 620 - burul_v * 24) * h; burul += burul_v * h; yer_v += (-yer_ * 420 - yer_v * 26) * h; yer_ += yer_v * h
	sars = maxf(sars - dt * 8.5, 0)
	if yigi > 0 and t - son_at > .09: var q := yigi * minf(1.0, dt * 6.5); meyl -= q; yigi -= q
	# nəfəs və əl titrəməsi (rad)
	var nef := 1.0
	if nisan and tut and nefes_borc < .9:
		nefes_t += dt; nef = .22 if nefes_t < 5 else 1.8
		if nefes_t > 6: nefes_borc = 1.0
	else: nefes_t = maxf(nefes_t - dt * 1.5, 0); nefes_borc = maxf(nefes_borc - dt * .25, 0)
	var amp: float = [.0036, .0021, .00065][durus] * (1 + yorgun * 3.2 + basqi * 1.6 + hiz * .8 + nefes_borc) * nef * (2.6 - beden.gucu() - .6 * beden.qol)
	sirg = Vector2(kuy.get_noise_2d(t * 2.2, 0) * 1.6, sin(t * TAU * (.24 + yorgun * .35)) * .6 + kuy.get_noise_2d(0, t * 2.2) * 1.2) * amp
	var kp := _kam_payi(); var tit := Vector2(kuy.get_noise_2d(t * 40, 9), kuy.get_noise_2d(9, t * 40)) * basqi * .02
	bas.position = Vector3(egil * .32, hund - absf(egil) * .05 + sin(addim * 3.5) * .012 * minf(hiz, 1), 0); bas.rotation.z = -egil * .22
	var sk := sars * sars * (.0052 if not nisan else .0036); var sr := Vector3(kuy.get_noise_2d(t * 95, 31), kuy.get_noise_2d(31, t * 95), kuy.get_noise_2d(t * 80, 77)) * sk
	kam.rotation = Vector3(meyl + (tepme.y + sirg.y) * kp + tit.y + sr.x, (tepme.x + sirg.x) * kp + tit.x + sr.y, sr.z * 1.6 + burul * .10); kam.position = Vector3(0, yer_.y * .35, geri * .28)
	var opt: bool = S.optik == "optika"; var b: float = S.boyut if opt else 1.22
	kam.fov = rad_to_deg(2 * atan(tan(deg_to_rad(FOV * .5)) / lerpf(1.0, b, smoothstep(.6 if opt else 0.0, 1.0, nisan_k))))
	_model(dt, hiz, qac); model.visible = not (opt and nisan_k > .85) and idare and kam.current; qol_k.visible = model.visible

## Birinci şəxsdə silah və qollar
var _mp := Vector3(.11, -.5, -.2); var _mr := Vector3.ZERO; var _qk := 0.0
func _model(dt: float, hiz: float, qac: bool) -> void:
	var f := silah_ferqi(); var e := smoothstep(0, 1, nisan_k); gecik = gecik.lerp(Vector2.ZERO, clampf(dt * 9, 0, 1)); _qk = move_toward(_qk, 1.0 if qac else 0.0, dt * 4.5); var q := smoothstep(0, 1, _qk)
	var tab := S.has("tapanca"); var bel := Vector3(.118, -.132, -.315) if not tab else Vector3(.085, -.150, -.40); var ads := Vector3(0, -S.nh, -S.goz)
	var add := Vector3(sin(addim * 3.9) * .010, -absf(cos(addim * 3.9)) * .012, 0) * clampf(hiz / 2.5, 0, 1.6) * (1.0 - .85 * e)
	var yv := (global_basis.inverse() * velocity).x; yan_e = lerpf(yan_e, clampf(yv * .012, -.05, .05), clampf(dt * 6, 0, 1)); var nf := Vector3(kuy.get_noise_2d(t * 1.6, 50) * .004, sin(t * 1.5) * .0022, 0) * (1.0 - .92 * e)
	var hp := bel.lerp(ads, e) + add + nf; var rr := Vector3(0, 0, -yan_e * (1.0 - .6 * e)) + Vector3(.018 * (1 - e), .055 * (1 - e), -.03 * (1 - e)) + Vector3(gecik.y, gecik.x, -gecik.x * .5) * (1.0 - .9 * e)
	hp += Vector3(-.03, -.06, .05) * q; rr += Vector3(-.10, .75, .28) * q
	var d := {}; var R: Array = Tutus.sag(hisse, S); var L: Array = Tutus.sol(hisse, S); var sg := surgu_g; var qx := 0.0; var cib := Vector3(-.16, -.36, .06)
	if dol: d = Tutus.doldurma(hisse, S, dol.u, dol.bos, cib); R = d.sag; L = d.sol; hp += Vector3(-.045, .095, -.095) * d.egim; rr += Vector3(.42, .16, -.62 if not tab else -.35) * d.egim; if dol.bos: sg = d.surgu; qx = d.get("qalx", 0.0)
	elif slotlar[sl].lule == "" and not S.has("surgulu") and S.fayl != "akm": sg = 1.0
	if surgu_t >= 0: var c := Tutus.surgu_cek(hisse, S, surgu_t); R = c.sag; sg = c.surgu; qx = c.qalx; rr += Vector3(.02, 0, .10) * c.surgu * (1.0 - .6 * e)
	if dey_t > 0: var k := sin(clampf(dey_t / .75, 0, 1) * PI); hp.y -= .42 * k; rr.x -= .9 * k
	if at_t >= 0:   # qumbara: sol əl atır, silah aşağı enir
		var k := sin(clampf(at_t / .95, 0, 1) * PI); hp += Vector3(.06, -.10, .04) * k; rr.x -= .25 * k; var tm := model.transform.affine_inverse()
		var a0 := Vector3(-.30, -.38, -.05); var a1 := Vector3(-.26, .06, -.05); var a2 := Vector3(-.06, .02, -.60); var p := a0.lerp(a1, smoothstep(.1, .45, at_t)).lerp(a2, smoothstep(.45, .62, at_t)).lerp(a0, smoothstep(.7, .95, at_t))
		L = [tm * p, tm.basis * Vector3(.1, .75, -.65), tm.basis * Vector3(.3, -.5, -.8)]
	_mp = _mp.lerp(hp, clampf(dt * 16, 0, 1)); _mr = _mr.lerp(rr, clampf(dt * 14, 0, 1)); if e > .98 and not dol and surgu_t < 0: _mp = hp; _mr = rr
	model.position = _mp + Vector3(yer_.x * (1.0 - .8 * e), yer_.y * (1.0 - .85 * e), geri * (1.0 - .28 * e)); model.basis = Basis.from_euler(_mr) * Basis.from_euler(Vector3(f.y + geri * .35 * (1 - e), f.x, 0)) * Basis(Vector3.BACK, burul)
	teti_k = maxf(teti_k - dt * 7, 0); Tutus.hisseler(hisse, S, sg, qx, 1.0 if tetik else teti_k)
	if hisse.has("cekme"): hisse.cekme.transform = hisse.cekme0
	if hisse.has("daraq"): hisse.daraq.transform = (d.daraq * hisse.daraq0) if d else hisse.daraq0; hisse.daraq.visible = d.gor if d else true
	var w := qol_k.transform.affine_inverse() * model.transform; var qi := qol_k.transform.basis.inverse()
	qs.tut("R", w * R[0], w.basis * R[1], w.basis * R[2], qi * Vector3(.65, -1, .15)); qs.tut("L", w * L[0], w.basis * L[1], w.basis * L[2], qi * Vector3(-.60, -1, .10))

## Daraq, sürgü, silah dəyişmə və qumbaranın vaxt xətti
func _mexanizm(dt: float) -> void:
	var w := slotlar[sl]; surgu_g = maxf(surgu_g - dt * (S.tempo / 60.0) * 1.5, 0)
	if dol:
		dol.u += dt / dol.T; var k := .70 if dol.bos else .86
		if not dol.cixdi and dol.u > k * .24:
			dol.cixdi = true; Ses.ui("daraq_cix", -9)
			if w.daraq.n > 0: w.ehtiyat.append(w.daraq)
			elif hisse.has("daraq"): oyun.gulleler.bos_daraq(hisse.daraq, velocity)   # boş daraq yerə düşür
			w.daraq = {n=0, nov=dol.yeni.nov}
		if not dol.oturdu and dol.u >= k: dol.oturdu = true; w.daraq = dol.yeni; Ses.ui("daraq_otur", -6); geri_v -= .25; tepme_v.y += .10
		if dol.bos and not dol.bagla and dol.u > (.86 if S.fayl == "akm" else (.88 if S.has("surgulu") else k + .13)): dol.bagla = true; Ses.ui("surgu", -5); w.daraq.n -= 1; w.lule = w.daraq.nov
		if dol.u >= 1: dol = {}
	if surgu_t >= 0:
		var u0 := surgu_t; surgu_t += dt * S.tempo / 60.0
		if u0 < .30 and surgu_t >= .30: Ses.ui("surgu_ac", -7)
		if u0 < .50 and surgu_t >= .50: _gilz_at(S.patron)
		if u0 < .72 and surgu_t >= .72: Ses.ui("surgu", -7); if w.daraq.n > 0: w.daraq.n -= 1; w.lule = w.daraq.nov
		if surgu_t >= 1: surgu_t = -1
	if dey_t > 0:
		dey_t -= dt; if dey_hedef >= 0 and dey_t < .38: var h := dey_hedef; dey_hedef = -1; sec(h); Ses.ui("daraq_otur", -16)
	if at_t >= 0:
		at_t += dt; if at_t > .56 and not atildi: atildi = true; qumbara -= 1; Qumbara.at(oyun, self, kam.global_position - kam.global_basis.z * .55 - kam.global_basis.x * .12, -kam.global_basis.z * 15.5 + kam.global_basis.y * 3.4 + velocity * .6)
		if at_t > .95: at_t = -1

func _lazer() -> void:
	if not lazer: lazer_p = Vector3.INF; return
	var a := kam.global_position; var h: Dictionary = oyun.xerite.isin(a, a - kam.global_basis.z * 3500)
	if h.is_empty(): lazer_p = Vector3.INF; lazer_m = 0; return
	# lazer məsafəölçəni ±1 m, istiqamət ±0.7 mil
	lazer_m = a.distance_to(h.position); lazer_p = h.position
