class_name Esger
extends CharacterBody3D
## Süni intellekt. Döyüş dövrü: diksinmə -> örtüyə qaçış -> gizlənmə -> çıxıb atəş -> geri çəkilmə -> yer dəyişmə / hücum / yandan dolanma / axtarış.
## teref: 0 = bizimkilər, 1 = düşmən. Hər iki tərəf eyni davranışdan, eyni ballistika və anatomiyadan istifadə edir.

var oyun: Node
var teref := 1
var ad := ""
var silah := "AKM"; var ehtiyat := 4
var beden := Beden.new()
var govde: Govde
var hal := "novbe"            ## novbe, subhe, doyus, teslim, yerde, izle, dur, get
var marsrut: Array[Vector3] = []
var mi := 0
var sabit := false
var baxis := 0.0              ## silahın (nişanın) istədiyi dünya bucağı, gövdə onun arxasınca dönür
var meyl := 0.0
var yolu := PackedVector3Array(); var yi := 0; var yol_hedef := Vector3.INF; var yon_ := Vector3.ZERO
var gorme := {}
var hedef: Node3D = null
var gorur := false
var son_yer := Vector3.INF; var son_vaxt := -99.0
var basqi := 0.0
var nisan_t := 0.0; var ates_t := 0.0; var salvo := 0; var salvo_m := 3; var daraq := 30; var doldur_t := 0.0
var bax_t := randf() * .25; var dus_t := randf()
var rol := "ortuk"
var durus := 0
var radio_t := randf_range(5, 40)
var emr_yer := Vector3.INF; var basdir_yer := Vector3.INF; var basdir_t := 0.0; var tut_yer := Vector3.INF
var sira := 0
var bildirildi := false
var vezife := -1; var yuk_say := 0; var mualice := 0.0   ## dəstədəki rol (esas.gd ROL)
var surunme := 0.0; var yerde_t := 0.0; var yer_min := 0.0
var cs := CollisionShape3D.new()
# döyüş fazası
var fe := ""; var fe_t := 0.0 ## "", diks, qac, gizli, pik, ates, qayit, aciq, axtar, at, qacq
var mvq := {}                 ## tutduğu və ya getdiyi mövqe {yer, pik, tip}
var pik_say := 0; var pik_maks := 3; var pik_d := 0; var goz_t := 0.0; var gz_say := 0
var axt := Vector3.INF; var temas_ := false; var dur_t := 0.0; var ev := Vector3.INF; var ev_y := 0.0
var qum := 0; var atilib := false; var qv := Vector3.ZERO; var nis := false; var don_ := false; var ayril := Vector3.ZERO; var son_hal := ""; var gedir := false; var ad_m := 0.0
static var cedveller := {}; static var _model_no := 0; static var son_q := -99.0

func _init(o: Node, t: int, a: String, s: String, md := -1) -> void:
	oyun = o; teref = t; ad = a; silah = s; qum = 1 if randf() < .6 else 0
	collision_layer = 2; collision_mask = 1; floor_max_angle = deg_to_rad(52); floor_snap_length = .4
	var c := CapsuleShape3D.new(); c.radius = .22; c.height = 1.7; cs.shape = c; cs.position.y = .87; add_child(cs)
	govde = Govde.new(self, t == 0, true, s, _model_no if md < 0 else md); _model_no += 1; add_child(govde); daraq = SilahModel.S[s].daraq
	if not cedveller.has(SilahModel.S[s].patron): _cedvel(SilahModel.S[s].patron)

static func _cedvel(p: String) -> void:
	var m := []; for i in 25: m.append(i * 50.0)
	var k := Balistika.kulek; Balistika.kulek = Vector3.ZERO; cedveller[p] = Balistika.cedvel(p, m); Balistika.kulek = k
static func ucus(p: String, d: float) -> Vector2:   ## (düşmə, vaxt)
	var c: Array = cedveller[p]; var x := clampf(d / 50.0, 0, c.size() - 1.001); var i := int(x)
	return Vector2(c[i].dusme, c[i].t).lerp(Vector2(c[i + 1].dusme, c[i + 1].t), x - i)

func canli() -> bool: return not beden.olu and hal != "teslim"
func doyuscu() -> bool: return canli() and not beden.huşsuz and hal != "yerde"
func goz() -> Vector3:
	if govde.cisim.has("bas"): return govde.cisim.bas.global_position
	return global_position + global_basis * govde.goz_y
func merkez() -> Vector3:
	if govde.cisim.has("sine"): return govde.cisim.sine.global_position
	return global_position + Vector3(0, lerpf(1.2, .75, clampf(govde.durus, 0, 1)) if govde.durus <= 1 else lerpf(.75, .2, govde.durus - 1), 0)
func sahe() -> float: return [.55, .32, .12][durus] if hal != "yerde" else .14

# ---------- zərbə, qorxu, yara ----------
func bastir(x: float) -> void:
	if x > .12 and basqi < 1.0: govde.diksin(clampf(x * 1.7, .2, .85))
	basqi = minf(basqi + x, 1.5)
func dalga(kpa: float, p: Vector3) -> void:
	beden.dalga(kpa); basqi = minf(basqi + kpa / 25.0, 1.8); xeber(p, 60); govde.diksin(minf(kpa / 12.0, 1))
	if beden.olu: _oldu((merkez() - p).normalized() * minf(kpa * .5, 260), "sine", merkez()); return
	if kpa > 45 and hal != "yerde": _yixil((merkez() - p).normalized() * minf(kpa * .5, 160), "sine", merkez())
func zirehe(e: float, b: Dictionary) -> void:
	beden.zirehe_deydi(e); govde.vurulma(b.v.normalized(), .75, "sine"); bastir(.8); _menbe(b)
	if beden.sok > randf_range(.8, 1.5) and hal != "yerde": _yixil(b.v.normalized() * 6, "sine", merkez())
func vuruldu(b: Dictionary, zona: String, hisse: String, _o: Array, imp: Vector3, p: Vector3, _m: float) -> void:
	basqi = minf(basqi + .9, 1.5); _menbe(b)
	if beden.olu: _oldu(imp, zona, p); return
	govde.vurulma(imp.normalized(), clampf(.45 + imp.length() * .08, .45, 1), zona)
	# ağrı şoku: yarası ağır olan yıxılır və döyüşdən çıxır
	if hal != "yerde" and (beden.iflic or beden.huşsuz or beden.ayaq < .2 or beden.sok > randf_range(.65, 1.5) or beden.agri > randf_range(.8, 1.5)): _yixil(imp, zona, p)
	elif hisse in ["bud", "baldir"]: durus = maxi(durus, 1)
	if fe in ["ates", "pik", "aciq"]: _kec("qayit" if mvq else "diks", .9 if mvq else .1)
func _menbe(b: Dictionary) -> void:
	if b.sahib and b.sahib.teref != teref: xeber(b.sahib.global_position, b.bas.distance_to(global_position) * .06)

## Yaralı fiziki olaraq yıxılır (reqdoll), sonra özünə gəlib yarasını tutur və örtüyə sürünür
func _yixil(imp := Vector3.ZERO, zona := "qarin", p := Vector3.INF) -> void:
	hal = "yerde"; nisan_t = 0; yerde_t = 0; fe = ""; nis = false; yer_min = randf_range(1.1, 2.6)
	var tn := .06 if beden.huşsuz or beden.iflic else randf_range(.30, .75)
	if govde.cisim.is_empty() and durus < 2 or beden.huşsuz: govde.reqdoll.call_deferred(velocity, imp, zona if zona in govde.zonalar else "sine", p if p != Vector3.INF else merkez(), tn, true)
	durus = 2; velocity = Vector3.ZERO
	if teref == 0: oyun.mesaj(ad, "Yaralandım! " + Beden.HISSE_AD.get(beden.yaralar[-1].hisse, "") if beden.yaralar else "Yıxıldım!")
	oyun.itki(self)
func _oldu(imp: Vector3, zona: String, p: Vector3) -> void:
	if not is_physics_processing(): return
	set_physics_process(false); cs.set_deferred("disabled", true); collision_layer = 0; mvq = {}; fe = ""
	var h := zona if zona in govde.zonalar else "sine"; var ani := h in ["bas", "boyun"] or beden.iflic or beden.huşsuz
	govde.reqdoll.call_deferred(velocity, imp, h, p, .04 if ani else randf_range(.25, .85)); oyun.itki(self)

func _yerde(dt: float) -> Vector3:
	yerde_t += dt; var y := beden.sarinacaq(); surunme += dt
	if govde.cisim.size():   # hələ yıxılır və ya huşsuzdur
		velocity = Vector3.ZERO
		if govde.rd_t > yer_min and (govde.sakitdir() or govde.rd_t > 4.5) and not beden.huşsuz:
			var c: Vector3 = govde.cisim.qarin.global_position; govde.reqdoll_bitir(); var h: Dictionary = oyun.xerite.isin(c + Vector3(0, .4, 0), c - Vector3(0, 3, 0)); global_position.y = h.position.y if h else oyun.xerite.y(c.x, c.z)
			baxis = rotation.y; govde.yara_tut = _yara_zona()
		return Vector3.ZERO
	durus = 2
	if y and surunme > 6 and not beden.huşsuz: beden.sari(y); surunme = 0; govde.yara_tut = _yara_zona()
	# yüngül yaralı və ya zirehinə dəymiş əsgər özünə gəlib döyüşə qayıda bilər
	if yerde_t > 8 and not y and not beden.iflic and not beden.huşsuz and beden.ayaq > .3 and beden.sok < .1 and beden.agri < .62 and beden.qan > 3.6:
		yerde_t = 0; hal = "izle" if teref == 0 else "doyus"; durus = 1; mvq = {}; fe = ""; govde.yara_tut = ""; if teref == 0: oyun.mesaj(ad, "Ayağa qalxıram, davam edirəm.")
		return Vector3.ZERO
	if beden.huşsuz or beden.iflic or beden.sok > .55 or son_yer == Vector3.INF: return Vector3.ZERO
	goz_t -= dt   # açıqdadırsa örtüyə sürünür
	if goz_t <= 0: goz_t = 3.0; mvq = oyun.xerite.movqe(global_position, son_yer, global_position, 9, _xal) if _acigam(.25) else {}
	if mvq and not _catdi(mvq.yer, .6): return _yeri(mvq.yer, .42)
	return Vector3.ZERO
func _yara_zona() -> String:
	var y := beden.sarinacaq(); if y.is_empty(): return ""
	for z in govde.zonalar: if z.begins_with(y.hisse) and not z.begins_with("bas") and z != "said-1" and z != "bazu-1": return z
	return ""

## Təhlükə xəbəri: mövqe + qeyri-müəyyənlik (m)
func xeber(p: Vector3, xeta_ := 0.0) -> void:
	if not doyuscu(): return
	if gorur and xeta_ > 3: return   # hədəfi özü görür, dolaşıq xəbər onu çaşdırmır
	son_yer = p + Vector3(randfn(0, 1), 0, randfn(0, 1)) * xeta_; son_vaxt = oyun.vaxt
	if teref == 1 and hal in ["novbe", "subhe"]:
		var y := "subhe" if xeta_ > 25 else "doyus"
		if hal != y and not (hal == "subhe" and y == "subhe"): hal = y; _kec("", 0); yol_hedef = Vector3.INF
func dusmenler() -> Array: return oyun.dusmen_hedefleri() if teref == 1 else oyun.dusmenler()
func yoldaslar() -> Array: return oyun.dusmenler() if teref == 1 else oyun.bizimkiler()

# ---------- əsas dövr ----------
func _physics_process(dt: float) -> void:
	beden.yenile(dt); basqi = maxf(basqi - dt * .35, 0)
	if beden.olu: _oldu(Vector3.ZERO, "qarin", merkez()); return
	if beden.huşsuz and (hal != "yerde" or govde.cisim.is_empty()): _yixil()
	if ev == Vector3.INF: ev = global_position; ev_y = baxis
	var ist := Vector3.ZERO; nis = false; govde.hazir = false; govde.baxilan = INF; govde.danis = 0
	if hal == "yerde": ist = _yerde(dt)
	elif hal != "teslim":
		bax_t -= dt
		if bax_t <= 0: bax_t = .2; _bax(.2); _yaxin()
		ist = _dusun(dt); _nisan(dt); _ates(dt); _radio(dt)
		var y := beden.sarinacaq()
		if y and basqi < .2 and not gorur and fe in ["", "gizli"]:
			surunme += dt; if surunme > 5: beden.sari(y); surunme = 0
	if govde.cisim.size(): return
	var h := Vector2(velocity.x, velocity.z); var i2 := Vector2(ist.x + ayril.x, ist.z + ayril.z) if ist.length_squared() > .01 or ayril.length_squared() > .04 else Vector2.ZERO
	h = h.move_toward(i2, dt * (6.5 if i2.length() > h.length() else 9.0)); velocity.x = h.x; velocity.z = h.y
	velocity.y = -1.0 if is_on_floor() else velocity.y - Balistika.G * dt
	if h.length_squared() > .002 or not is_on_floor(): move_and_slide()
	var hiz := h.length(); _don(dt, hiz); ad_m += hiz * dt
	if ad_m > (1.45 if hiz > 3.6 else .74) and hiz > .5: ad_m = 0; Ses.cal("addimb" if global_position.y > Xerite.BAZA_Y - .1 and oyun.xerite.sebekede(global_position) else "addim", global_position, -4 if hiz > 3.6 else -13, 2.2)
	govde.durus = move_toward(govde.durus, durus, dt * (2.4 if durus < 2 and govde.durus <= 1 else 1.5))
	if govde.surgu_u >= 0: govde.surgu_u += dt * SilahModel.S[silah].tempo / 60.0; if govde.surgu_u > 1: govde.surgu_u = -1
	govde.doldur_u = 1.0 - doldur_t / 3.4 if doldur_t > 0 else -1.0
	if hal == "teslim": govde.poza(0, 0, false, dt); return
	govde.poza(hiz, meyl, nis and hiz < 3.6, dt)

## Dayananda əvvəl göz, baş və silah dönür; fərq böyüyəndə ayaqlar yerini dəyişir
func _don(dt: float, hiz: float) -> void:
	var f := absf(angle_difference(rotation.y, baxis))
	if hiz > .5 or f > .62: don_ = true
	elif f < .07: don_ = false
	if don_: rotation.y = rotate_toward(rotation.y, baxis, dt * (6.0 if hiz > .5 or nis else 3.4) * clampf(f * 1.6, .25, 1.0))

func _bax(dt: float) -> void:
	var g := goz(); var yax: Node3D = null; var ym := INF; var by := rotation.y + govde.by_; var on := Vector3(-sin(by), 0, -cos(by))
	for d in dusmenler():
		if not d.canli(): gorme.erase(d); continue
		var q: Vector3 = d.merkez(); var v := q - g; var m := v.length(); if m > 650: continue
		var c := on.dot(Vector3(v.x, 0, v.z).normalized())
		var a: float = gorme.get(d, 0.0)
		if c < .1 and m > 4 or not (oyun.xerite.gorus(g, d.goz()) or oyun.xerite.gorus(g, q)): a = maxf(a - dt * .25, 0) if d != hedef else maxf(minf(a, .95) - dt * .12, 0)
		else:
			var hiz: float = Vector2(d.velocity.x, d.velocity.z).length()
			var r: float = 60.0 * sqrt(d.sahe()) / maxf(m, 3) * (1.0 + hiz * .45) * (.5 if hal == "novbe" else 1.3) * lerpf(.35, 1, c)
			a = minf(a + r * dt, 2.0)
			if a >= 1.0:
				if m < ym and (not (d is Esger) or d.hal != "yerde"): ym = m; yax = d
				if teref == 0: oyun.kesf_et(d, "dəstə")
			elif a > .45 and hal == "novbe": baxis = atan2(-v.x, -v.z); xeber(q, 30)
		gorme[d] = a
	gorur = yax != null
	if yax:
		if hedef != yax: nisan_t = 0
		var yeni: bool = oyun.vaxt - son_vaxt > 6
		hedef = yax; son_yer = yax.global_position; son_vaxt = oyun.vaxt
		if fe == "axtar": _kec("diks", randf_range(.1, .25))
		if teref == 1 and hal != "doyus": hal = "doyus"; _kec("", 0); mvq = {}
		if yeni: for k in yoldaslar(): if k is Esger and k != self and not k.gorur and k.global_position.distance_to(global_position) < 32: k.xeber(son_yer, 2.5)   # səslə xəbər verir
		if teref == 1 and not bildirildi and radio_t > 2.5: radio_t = randf_range(1.2, 2.5)
	for q in get_tree().get_nodes_in_group("qumbara"):   # yaxına düşən qumbaradan qaçır
		var v: Vector3 = global_position - q.global_position
		if v.length() < 7.5 and q.t < 3.3 and fe not in ["qacq", "at"] and q.linear_velocity.length() < 7 and oyun.xerite.gorunur(g, q.global_position + Vector3(0, .1, 0)):
			v.y = 0; axt = global_position + v.normalized().rotated(Vector3.UP, randfn(0, .4)) * 8; yolu.clear(); _kec("qacq", maxf(q.t + .3, 1.0)); govde.diksin(.7); if teref == 0: oyun.mesaj(ad, "Qumbara!")

## Yoldaşların içindən keçməmək üçün ayrılma
func _yaxin() -> void:
	ayril = Vector3.ZERO
	for k in yoldaslar():
		if k == self or k.beden.olu: continue
		var v: Vector3 = global_position - k.global_position; v.y = 0; var m := v.length(); if m < .95 and m > .01: ayril += v / m * (.95 - m) * 1.4

func _radio(dt: float) -> void:
	if teref == 0: return
	radio_t -= dt
	if radio_t > 0: return
	radio_t = randf_range(22, 50); oyun.sualanma(global_position, "radiostansiya", 4.0)
	if hal == "doyus" and son_yer != Vector3.INF:
		bildirildi = true; oyun.heyecan(son_yer, self)

func _kec(f: String, t: float) -> void: fe = f; fe_t = t
func _mes(p: Vector3) -> float: return Vector2(p.x - global_position.x, p.z - global_position.z).length()

func _dusun(dt: float) -> Vector3:
	dus_t -= dt; fe_t -= dt
	if fe == "qacq":
		if fe_t <= 0: _kec("", 0); return Vector3.ZERO
		if _catdi(axt, .8) or fe_t < .55: durus = 2; return Vector3.ZERO
		durus = 0; return _yeri(axt, 5.6)
	if teref == 0: return _dost(dt)
	match hal:
		"novbe": return _novbe()
		"subhe": return _subhe()
		"doyus":
			if oyun.vaxt - son_vaxt > 55: hal = "subhe"; _kec("yoxla", 14); return Vector3.ZERO
			return _doyus(dt)
	return Vector3.ZERO

# ---------- sakit növbə və şübhə ----------
func _novbe() -> Vector3:
	durus = 0
	var ys: Esger = null   # dayananda yaxındakı yoldaşla söhbət edir
	for k in yoldaslar(): if k != self and k is Esger and k.hal == "novbe" and k.velocity.length() < .3 and k.canli() and k.global_position.distance_to(global_position) < 3.4: ys = k; break
	if marsrut.size() < 2:
		if not _catdi(ev, 1.4) and not sabit: return _yeri(ev, 1.3)
		if ys and int(oyun.vaxt / 23.0 + mini(sira, ys.sira)) % 3 > 0: _sohbet(ys); return Vector3.ZERO
		if dus_t <= 0: dus_t = randf_range(6, 14); baxis = ev_y + randf_range(-1.1, 1.1)
		return Vector3.ZERO
	if dus_t > 0:
		if ys and dus_t > 1.0: _sohbet(ys)
		return Vector3.ZERO
	if _catdi(marsrut[mi], 1.2): mi = (mi + 1) % marsrut.size(); dus_t = randf_range(3, 11) if randf() < .7 else 0.0
	return _yeri(marsrut[mi], 1.32 + .05 * (sira % 3))
func _sohbet(k: Esger) -> void:
	baxis = _yaw(k.global_position); govde.danis = 1 if int(oyun.vaxt / 5.0 + (0 if sira < k.sira else 1)) % 2 == 0 else 2

func _subhe() -> Vector3:
	var yas: float = oyun.vaxt - son_vaxt; govde.hazir = true; durus = 0
	if son_yer == Vector3.INF: hal = "novbe"; return Vector3.ZERO
	match fe:
		"":
			baxis = _yaw(son_yer); durus = 1; _kec("diks", randf_range(.4, 1.1)); mvq = {}
			if not sabit: mvq = oyun.xerite.movqe(global_position, son_yer, global_position, 11, _xal)
		"diks":
			durus = 1; baxis = _yaw(son_yer); if fe_t <= 0: _kec("qac" if mvq else "gizli", 7 if mvq else randf_range(3, 6))
		"qac":
			if _catdi(mvq.yer, .6) or fe_t <= 0: _kec("gizli", randf_range(3, 9)); return Vector3.ZERO
			return _yeri(mvq.yer, 4.4)
		"gizli":   # örtükdən dinləyir, sonra yarısı yoxlamağa gedir
			durus = 1 if fmod(oyun.vaxt + sira, 5) < 2.5 else 0; baxis = _yaw(son_yer) + sin(oyun.vaxt * .5 + sira) * .5
			if fe_t <= 0: _kec("yoxla" if sira % 2 == 0 or rol == "dolan" else "gizli", 45.0 if sira % 2 == 0 else randf_range(4, 9)); axt = son_yer
			if yas > 34 and not (fe == "yoxla"): hal = "novbe"; _kec("", 0)
		"yoxla":
			if sabit or yas > 60 or fe_t <= 0: hal = "novbe"; _kec("", 0); return Vector3.ZERO
			if axt == Vector3.INF: axt = son_yer
			if dus_t > 0: baxis += sin(oyun.vaxt * 1.4 + sira) * .02; return Vector3.ZERO
			if _catdi(axt, 2.5): dus_t = randf_range(1.5, 3.5); axt = son_yer + Vector3(randf_range(-11, 11), 0, randf_range(-11, 11)); return Vector3.ZERO
			if randf() < .004: dus_t = randf_range(.8, 2.0)   # ara-sıra dayanıb dinləyir
			return _yeri(axt, 1.75)
		_: _kec("", 0)
	return Vector3.ZERO

# ---------- döyüş ----------
func _taktika() -> String:
	if teref == 0: return "ireli" if hal == "get" else "basdir"
	return "dolan" if rol == "dolan" else ["basdir", "ireli", "mudafie"][sira % 3]

func _doyus(dt: float) -> Vector3:
	var yas: float = oyun.vaxt - son_vaxt; var uz := _mes(son_yer); govde.hazir = fe != "qac"
	if fe not in ["qac", "axtar"] or gorur: baxis = _yaw(son_yer)
	if gorur and uz < 9 and fe in ["qac", "gizli", "pik", "axtar", "qayit"]: _kec("aciq", 1.6)   # burun-buruna: yerindəcə atır
	match fe:
		"": _kec("diks", randf_range(.10, .40)); govde.diksin(.6)
		"diks": durus = 1 if basqi > .4 else 0; if fe_t <= 0: _qerar()
		"qac":
			var d := _mes(mvq.yer); durus = 0
			if d < .6 and mvq.tip == "aciq": mvq = {}; _kec("aciq", randf_range(3, 6)); return Vector3.ZERO
			if d < .6: durus = 1; gz_say = 0; _kec("gizli", randf_range(.35, 1.2) + basqi * .8); return Vector3.ZERO
			if fe_t <= 0: _qerar(); return Vector3.ZERO
			if basqi > 1.25 and d > 7 and not gorur and randf() < dt * 1.5: _kec("aciq", randf_range(1.2, 2.4)); return Vector3.ZERO
			var ty := _yaw(son_yer); if absf(angle_difference(rotation.y, ty)) < 1.3: govde.baxilan = ty
			return _yeri(mvq.yer, 5.3 if d > 2.2 else 3.4)
		"gizli":
			durus = 1; goz_t -= dt
			if goz_t <= 0: goz_t = .6; if not sabit and _acigam(.6) and _hereketde() < 3: _qerar(); return Vector3.ZERO
			if daraq < SilahModel.S[silah].daraq * .45: _doldur()
			if fe_t <= 0 and doldur_t <= 0:
				if basqi > .8 and gz_say < 4: gz_say += 1; fe_t = randf_range(.4, .9); return Vector3.ZERO
				if _qumbara_hazir(uz, yas): return Vector3.ZERO
				var t := _taktika()
				if not sabit and yas > 11 and (t != "mudafie" or teref == 0) and _axtaran() < 3 and teref == 1: axt = son_yer; _kec("axtar", 30); return Vector3.ZERO
				if not sabit and (pik_say >= pik_maks or t in ["ireli", "dolan"] and yas > 4) and (_hereketde() < 2): pik_maks = randi_range(1, 3) if t != "basdir" else randi_range(2, 5); _qerar(); return Vector3.ZERO
				if mvq.is_empty(): _qerar(); return Vector3.ZERO
				if mvq.tip == "gozle": pik_say += 1; fe_t = randf_range(2, 5); if pik_say > 2 or _acigam(1.2): _qerar()
				if mvq.is_empty() or fe != "gizli" or mvq.tip == "gozle": return Vector3.ZERO
				gz_say = 0; pik_d = 1 if mvq.tip == "yan" and randf() < .6 and oyun.xerite.gorunur(son_yer + Vector3(0, 1.4, 0), mvq.pik + Vector3(0, .95, 0)) else 0; _kec("pik", 1.5)
			return _addimla(mvq.yer, 1.5) if mvq else Vector3.ZERO
		"pik":
			durus = pik_d; nis = true
			if _mes(mvq.pik) < .16 or fe_t <= 0: _kec("ates", randf_range(1.5, 3.2)); return Vector3.ZERO
			return _addimla(mvq.pik, 1.8)
		"ates":
			durus = pik_d; nis = true
			if gorur and basqi < .3 and fe_t < .3 and randf() < dt * 3: fe_t += .7
			if basqi > .85 or daraq <= 0 or (fe_t <= 0 and salvo == 0): pik_say += 1; _kec("qayit", 1.6)
		"qayit":
			durus = 1; if mvq.is_empty(): _qerar(); return Vector3.ZERO
			if _mes(mvq.yer) < .2 or fe_t <= 0: gz_say = 0; _kec("gizli", randf_range(.6, 2.0) + basqi * 1.2); return Vector3.ZERO
			return _addimla(mvq.yer, 2.3)
		"aciq":   # örtük yoxdur: diz üstə və ya uzanıb atır
			nis = true; durus = 0 if uz < 12 else (2 if uz > 55 or basqi > .45 else 1)
			if daraq <= 0: _doldur()
			if fe_t <= 0 and salvo == 0 and doldur_t <= 0: if _hereketde() < 3: _qerar()
			if fe_t < -4: _qerar()
		"axtar":
			durus = 0
			if fe_t <= 0 or axt == Vector3.INF: _kec("gizli" if mvq else "diks", .5); return Vector3.ZERO
			if dus_t > 0: baxis += sin(oyun.vaxt * 1.7 + sira) * .025; return Vector3.ZERO
			if _catdi(axt, 2.2): dus_t = randf_range(.9, 2.2); axt = son_yer + Vector3(randf_range(-10, 10), 0, randf_range(-10, 10)); return Vector3.ZERO
			if randf() < .006: dus_t = randf_range(.5, 1.1)
			return _yeri(axt, 1.8)
		"at":
			durus = 0; govde.hazir = false; var u := 1.35 - fe_t
			if u > .62 and not atilib:
				atilib = true; qum -= 1; Qumbara.at(oyun, self, goz() + Vector3(0, .25, 0) - global_basis.z * .35 + global_basis.x * .2, qv)
			if fe_t <= 0: _kec("qayit", .5)
		_: _kec("", 0)
	return Vector3.ZERO

## Növbəti mövqe: örtük + atəş imkanı + taktikaya uyğun istiqamət. Eyni anda ən çox iki nəfər yer dəyişir, qalanları örtür.
func _qerar() -> void:
	yolu.clear(); pik_say = 0; pik_maks = randi_range(1, 4)
	if sabit: mvq = {yer=global_position, pik=global_position, tip="ust"}; _kec("gizli", randf_range(.4, 1.2)); return
	var v := son_yer - global_position; v.y = 0; var uz := v.length(); var yn := v / maxf(uz, .1); var q := global_position; var r := 15.0; var t := _taktika(); var hc := t in ["ireli", "dolan"] and basqi < .9 and _hereketde() < 2 and uz > 14
	if teref == 0:
		var dy := _dayaq_yer(); r = 13.0
		if hal == "get": var w := emr_yer - global_position; w.y = 0; q += w.limit_length(14)
		elif _mes(dy) > 9: q = dy
	elif hc: q += (yn.rotated(Vector3.UP, (1.0 if sira % 2 else -1.0) * .95) if t == "dolan" else yn) * clampf(uz * .5, 6, 17); r = 16
	var kohne := mvq
	mvq = oyun.xerite.movqe(global_position, son_yer, q, r, _xal)
	if mvq.is_empty() or mvq.tip == "gozle" and not hc: var m2: Dictionary = oyun.xerite.movqe(global_position, son_yer, global_position, 24, _xal); if m2: mvq = m2
	if hal == "get" and mvq and mvq.yer.distance_to(emr_yer) > global_position.distance_to(emr_yer) + 6: mvq = {}
	if mvq.is_empty():
		if not _acigam(.6): mvq = kohne if kohne and _mes(kohne.yer) < 1 and kohne.tip != "aciq" else {yer=global_position, pik=global_position, tip="gozle"}; _kec("gizli", randf_range(1.5, 4)); return
		if (hal == "get" or hc) and basqi < .7 and fe != "diks":   # örtük yoxdur: qısa qaçışla növbəti yerə, sonra uzanıb atəş
			var w := (emr_yer - global_position) if hal == "get" else yn * 12.0; w.y = 0; var p := global_position + w.normalized().rotated(Vector3.UP, randf_range(-.4, .4)) * minf(randf_range(8, 14), w.length())
			if oyun.xerite.bos(p): p.y = oyun.xerite.y(p.x, p.z); mvq = {yer=p, pik=p, tip="aciq"}; _kec("qac", 5.5); return
		_kec("aciq", randf_range(2.2, 4.5)); return
	var d := _mes(mvq.yer); if d < .9: _kec("gizli", randf_range(.4, 1.3))
	else:   # real yol uzunluğu: divarın o tərəfindəki "yaxın" nöqtə bəzən 40 m dolanma deməkdir
		yolu = oyun.xerite.yol(global_position, mvq.yer); yol_hedef = mvq.yer; yi = 0; var L := 0.0; var c := global_position; for w in yolu: L += c.distance_to(w); c = w
		if L > d * 2.0 + 9 and not _acigam(.6): mvq = {yer=global_position, pik=global_position, tip="gozle"}; _kec("gizli", randf_range(1.5, 4)); return
		_kec("qac", L / 2.8 + 3.0)
func _xal(p: Vector3) -> float:
	for k in yoldaslar():
		if k == self or k.beden.olu: continue
		if k is Esger and k.mvq and k.mvq.yer.distance_to(p) < 1.7 or k.global_position.distance_to(p) < 1.3: return -99.0
	var d := p.distance_to(son_yer); var x := -maxf(11.0 - d, 0) * .9
	match _taktika():
		"ireli": x -= d * .09
		"dolan": var a := p - son_yer; var b := ev - son_yer; x += absf(Vector2(a.x, a.z).angle_to(Vector2(b.x, b.z))) * 3.0 - d * .04
		"mudafie": x -= p.distance_to(ev) * .12
	if teref == 0: x -= p.distance_to(emr_yer if hal == "get" else _dayaq_yer()) * .16
	if hal == "get": x -= maxf(p.distance_to(emr_yer) - global_position.distance_to(emr_yer) - 2.0, 0) * .7   # hücumda geriyə örtük axtarmır
	return x
func _hereketde() -> int:
	var n := 0; for k in yoldaslar(): if k != self and k is Esger and k.fe == "qac" and k.doyuscu() and k.global_position.distance_to(global_position) < 40: n += 1
	return n
func _axtaran() -> int:
	var n := 0; for k in yoldaslar(): if k is Esger and k.fe == "axtar" and k.doyuscu(): n += 1
	return n
## Təhlükə bu hündürlükdəki bədənimi görürmü
func _acigam(h: float) -> bool: return son_yer != Vector3.INF and oyun.xerite.gorunur(son_yer + Vector3(0, 1.5, 0), global_position + Vector3(0, h, 0))

## Qumbara: 38° bucaqla atış, sürət məsafədən hesablanır; yoldaş yaxındadırsa və ya tavan varsa atmır
func _qumbara_hazir(uz: float, yas: float) -> bool:
	if qum <= 0 or uz < 13 or uz > 33 or yas > 7 or oyun.vaxt - son_q < 11 or teref == 0 and not oyun.ates_icaze: return false
	for k in yoldaslar(): if k.canli() and k.global_position.distance_to(son_yer) < 11: return false
	var a := goz() + Vector3(0, .25, 0); var d := son_yer - a; var x := Vector2(d.x, d.z).length() * .93; var b := .663; var pay := 2.0 * cos(b) * cos(b) * (x * tan(b) - d.y); if pay <= 0: return false
	var v := sqrt(Balistika.G * x * x / pay); if v > 21: return false
	qv = Vector3(d.x, 0, d.z).normalized() * v * cos(b) + Vector3(0, v * sin(b), 0); qv += Vector3(randfn(0, .5), randfn(0, .3), randfn(0, .5))
	var o := a; var w := qv   # yolun ilk yarısı boşdurmu
	for i in 5: var n := o + w * .22; w.y -= Balistika.G * .22; if not oyun.xerite.gorunur(o, n): return false
	else: o = n
	son_q = oyun.vaxt; atilib = false; durus = 0; _kec("at", 1.35); govde.tek_hereket("at", 1.0, true); return true

# ---------- bizim dəstə ----------
func _dayaq_yer() -> Vector3:
	if hal == "izle": return oyun.oyuncu.global_position
	return tut_yer if tut_yer != Vector3.INF else global_position
func _dost(dt: float) -> Vector3:
	basdir_t -= dt; var o: Node3D = oyun.oyuncu; govde.hazir = true
	if hal != son_hal: son_hal = hal; mvq = {}; _kec("", 0); if hal == "dur": tut_yer = global_position
	if basdir_t > 0 and not gorur: son_yer = basdir_yer - Vector3(0, .4, 0); son_vaxt = oyun.vaxt
	if vezife == 3 and basqi < .6 and not (gorur and oyun.ates_icaze):
		var x := _yarali()
		if x: return _mualice(x, dt)
	var temas: bool = son_yer != Vector3.INF and (gorur and oyun.ates_icaze or basqi > .3 or oyun.ates_icaze and oyun.vaxt - son_vaxt < 7)
	if hal == "get" and _catdi(emr_yer, 4.0): hal = "dur"; son_hal = "dur"; tut_yer = emr_yer; oyun.mesaj(ad, "Mövqedəyəm.")
	if temas and (hal == "get" or _mes(_dayaq_yer()) < (34.0 if temas_ else 26.0)):
		if not temas_: temas_ = true; mvq = {}; _kec("", 0)
		return _doyus(dt)
	if temas_: temas_ = false; mvq = {}; _kec("", 0)
	if hal == "get":
		durus = 0; return _yeri(emr_yer, 3.4)
	if hal == "izle":
		var f := Basis(Vector3.UP, o.rotation.y) * Vector3([-4.0, 4.0, -7.5, 7.5][sira % 4], 0, [3.5, 4.5, 8.0, 9.0][sira % 4]); var q := o.global_position + f; var m := _mes(q)
		var os := Vector2(o.velocity.x, o.velocity.z).length(); gedir = m > (1.2 if gedir else 3.0)
		if gedir: dur_t = 0; durus = 0 if o.durus < 2 or m > 12 else 2; if o.durus == 1 and m < 12: durus = 1
		if gedir: return _yeri(q, clampf(os + (m - 1.5) * .45, 1.3, 5.3) if durus == 0 else (1.7 if durus == 1 else .55))
	elif not _catdi(tut_yer, 1.5): durus = 0; return _yeri(tut_yer, 2.0)
	# dayananda hərə öz sektoruna baxır, bir azdan diz üstə çökür
	dur_t += dt; durus = o.durus if hal == "izle" and o.durus else (1 if dur_t > 2.5 + sira else 0)
	if dus_t <= 0: dus_t = randf_range(4, 9); baxis = o.rotation.y + [.55, -.55, 2.3, -2.3][sira % 4] + randf_range(-.35, .35)
	return Vector3.ZERO

## Tibbçi: 60 m-dəki ən yaxın yaralı (komandir daxil)
func _yarali() -> Node3D:
	var en: Node3D = null; var m := 60.0
	for b in oyun.bizimkiler():
		if b == self or b.beden.olu or b.beden.iflic: continue
		if b.beden.sarinacaq().is_empty() and not (b is Esger and b.hal == "yerde"): continue
		var d: float = b.merkez().distance_to(global_position); if d < m: m = d; en = b
	return en
func _mualice(x: Node3D, dt: float) -> Vector3:
	var p: Vector3 = x.merkez(); p.y = x.global_position.y
	if not _catdi(p, 1.3): durus = 0; mualice = 0; return _yeri(p, 5.0 if not _catdi(p, 3) else 2.2)
	durus = 1; baxis = _yaw(p); mualice += dt; govde.hazir = false; govde.baxilan = baxis; if govde.tek.is_empty(): govde.tek_hereket("sarima", 1.0, true)
	if mualice > 3.5:
		mualice = 0; var b: Beden = x.beden; var y := b.sarinacaq()
		if y: b.sari(y); oyun.mesaj(ad, "%s: %s sarındı." % [x.ad, Beden.HISSE_AD[y.hisse]])
		else: b.agri *= .5; b.sok *= .3; if x is Esger: x.yerde_t += 6   # ağrıkəsici
	return Vector3.ZERO

# ---------- hərəkət ----------
func _yaw(p: Vector3) -> float: return atan2(global_position.x - p.x, global_position.z - p.z)
func _catdi(p: Vector3, r: float) -> bool: return _mes(p) < r
func _addimla(p: Vector3, hiz: float) -> Vector3:   ## qısa məsafədə dəqiq yerləşmə (yol axtarmadan)
	var d := p - global_position; d.y = 0; var m := d.length(); return Vector3.ZERO if m < .10 else d / m * minf(hiz, m * 5.0)

func _yeri(p: Vector3, hiz: float) -> Vector3:
	if yol_hedef.distance_to(p) > 1.2 or yolu.is_empty(): yol_hedef = p; yolu = oyun.xerite.yol(global_position, p); yi = 0
	while yi < yolu.size() - 1 and _catdi(yolu[yi], .45 + hiz * .05): yi += 1
	if yi >= yolu.size(): return Vector3.ZERO
	var d := yolu[yi] - global_position; d.y = 0; var m := d.length()
	if yi == yolu.size() - 1 and m < .3: yolu.clear(); return Vector3.ZERO
	d = d / maxf(m, .01)
	if is_on_wall() and not oyun.xerite.sebekede(global_position): d = d.rotated(Vector3.UP, .9 if sira % 2 else -.9)
	# insan yerindəcə 90° dönə bilmir: istiqamət tədricən dəyişir, döngədə yavaşıyır
	var h := Vector3(velocity.x, 0, velocity.z); var k := 1.0
	if h.length() > 1.2: var a := h.signed_angle_to(d, Vector3.UP); k = clampf(1.25 - absf(a) * .55, .35, 1); d = h.normalized().rotated(Vector3.UP, clampf(a, -.32, .32)) if m > 1.0 else d
	if not nis: baxis = atan2(-d.x, -d.z)
	if yi == yolu.size() - 1: k = minf(k, clampf(m * .8, .35, 1))
	return d * hiz * k * clampf(beden.ayaq, .2, 1) * lerpf(.6, 1, beden.gucu())

# ---------- atəş ----------
func _doldur() -> void:
	if doldur_t > 0 or daraq >= SilahModel.S[silah].daraq: return
	doldur_t = 3.4; ehtiyat = maxi(ehtiyat - 1, 0); salvo = 0; Ses.cal("daraq_cix", goz(), -4, 3); var y := goz(); get_tree().create_timer(2.4, false).timeout.connect(func() -> void: Ses.cal("daraq_otur", y, -4, 3))
func _nisan(dt: float) -> void:
	var m := 0.0
	if nis and son_yer != Vector3.INF:
		var q: Vector3 = hedef.merkez() if gorur and is_instance_valid(hedef) else (basdir_yer if basdir_t > 0 else son_yer + Vector3(0, 1.0, 0)); var d := q - goz(); baxis = atan2(-d.x, -d.z); m = atan2(d.y, Vector2(d.x, d.z).length())
	meyl = lerpf(meyl, m, clampf(dt * 9, 0, 1))

func _ates(dt: float) -> void:
	ates_t = maxf(ates_t - dt, -dt)
	var s: Dictionary = SilahModel.S[silah]
	if doldur_t > 0:
		doldur_t -= dt; if doldur_t <= 0: daraq = s.daraq
		return
	if daraq <= 0: _doldur(); return
	if not nis or fe == "pik" or teref == 0 and not oyun.ates_icaze: nisan_t = maxf(nisan_t - dt, 0) if not nis else nisan_t; salvo = 0; return
	var nokte: Vector3; var hiz := Vector3.ZERO; var genis := 0.0; var yas: float = oyun.vaxt - son_vaxt
	if gorur and is_instance_valid(hedef) and hedef.canli():
		nisan_t += dt; nokte = hedef.merkez(); hiz = hedef.velocity
		if not oyun.xerite.gorunur(goz(), nokte): nokte = hedef.goz() - Vector3(0, .06, 0)
	elif teref == 0 and basdir_t > 0: nokte = basdir_yer; genis = .012; nisan_t = 1
	elif son_yer != Vector3.INF and yas < 6: nokte = son_yer + Vector3(0, .9, 0); genis = .014; nisan_t += dt   # basdırma: son gördüyü yerə, divarın arxasına da vurur
	else: salvo = 0; return
	var g := goz() - Vector3(0, .08, 0); var d := nokte - g; var m := d.length()
	if teref == 1 and m > (230.0 if s.optik != "optika" else 600.0): return   # optikasız avtomatın effektiv məsafəsindən uzağa atmır
	var yaw := atan2(-d.x, -d.z)
	if absf(angle_difference(govde.lule_yaw(), yaw)) > .09 + .8 / maxf(m, 4) or govde.nk < .75 or ates_t > 0 or salvo == 0 and nisan_t < .30 + m / 260.0: return
	if salvo == 0:
		for k in yoldaslar():
			if k == self: continue
			var q := Geometry3D.get_closest_point_to_segment(k.merkez(), g, nokte)
			if q.distance_to(k.merkez()) < .8 and q.distance_to(nokte) > 1.5: ates_t = .4; return
		if genis > 0 and not oyun.xerite.gorunur(g, g + d.normalized() * minf(m, 3.0)): ates_t = .5; return   # burnunun qabağındakı divara atmır
		salvo_m = 1 if s.has("surgulu") or not s.avto else (randi_range(3, 6) if m < 45 else (randi_range(2, 4) if m < 130 else randi_range(1, 2)))
	var u := ucus(s.patron, m); var yon := (nokte + hiz * u.y - Vector3(0, u.x, 0) - g).normalized()
	var x: float = ((.0068 if teref else .0030) + (.020 if teref else .009) * exp(-nisan_t * .7) + .014 * basqi + genis) * lerpf(2.2, 1, beden.gucu()) * (2.0 - beden.qol) * (1.0 + .22 * salvo) * [1.0, .75, .5][durus]
	x += Vector2(velocity.x, velocity.z).length() * .004
	yon = (yon + global_basis.x * randfn(0, x) + Vector3.UP * (randfn(0, x * .8) + .0016 * salvo)).normalized()
	var agiz := g + yon * .55
	oyun.gulleler.at(agiz, yon * Balistika.PATRON[s.patron].v0 * randfn(1, .008), s.patron, self, daraq % 4 == 0)
	govde.atis(); if s.has("surgulu"): govde.surgu_u = 0.0
	var uc: Vector3 = govde.silah_n.global_transform * (govde.hisse.agiz as Vector3); oyun.gulleler.agiz_alovu(uc, yon, 1.0); oyun.gulleler.gilz_at(govde.silah_n.global_transform * (govde.hisse.gilz as Vector3), global_basis.x * randf_range(2.2, 3.4) + global_basis.z * randf_range(-.4, .8) + Vector3(0, randf_range(1.0, 1.9), 0), s.patron, govde.silah_n.global_basis)
	Ses.ates(s.patron, agiz, false); oyun.ates_sesi(agiz, self); daraq -= 1; salvo += 1
	if salvo >= salvo_m or daraq <= 0: salvo = 0; ates_t = maxf(randf_range(.35, .95) + m / 420.0, 60.0 / s.tempo + .4 if s.has("surgulu") else 0.0)
	else: ates_t += 60.0 / s.tempo

func teslim_ol() -> void:
	hal = "teslim"; durus = 1; collision_layer = 0; gorur = false; fe = ""; mvq = {}; govde.silah_at(); govde.teslim = true
