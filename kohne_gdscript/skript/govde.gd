class_name Govde
extends Node3D
## Real insan modeli (22 hərəkətli sümük + barmaqlar), motion-capture yeriş, silahı iki əllə tutma, zərbə zonaları və ölümdə fiziki reqdoll.
## Model Microsoft Rocketbox (MIT) kitabxanasındandır, zonalar və orqanlar sümüklərə bağlıdır.

const OL := {bas=Vector3(.165, .25, .20), boyun=Vector3(.12, .09, .12), sine=Vector3(.35, .33, .25), qarin=Vector3(.32, .30, .23), bazu=Vector3(.105, .28, .105), said=Vector3(.085, .27, .085), bud=Vector3(.165, .41, .175), baldir=Vector3(.12, .42, .125)}
const KUTLE := {bas=5.0, boyun=1.5, sine=24.0, qarin=17.0, bazu=2.2, said=1.8, bud=8.0, baldir=4.5}
const SURET := {yeri=1.40, qac=3.07, qac_tez=5.84, axsa=.71}
const R180 := Basis(Vector3(-1, 0, 0), Vector3(0, 1, 0), Vector3(0, 0, -1))

var sahib: Node3D
var zona_rid: Array[RID] = []
var zonalar := {}                 ## ad -> Area3D
var bagli := {}                   ## ad -> [sümük nömrəsi, zonanın sümüyə nisbətən yeri]
var silah_n := Node3D.new(); var hisse := {}; var silah := ""; var S := {}
var durus := 0.0                  ## 0 ayaq üstə, 1 çöməlmə, 2 uzanma
var gorunen := true; var model := 0; var dost := true
var kok := Node3D.new(); var sk: Skeleton3D; var s: Skelet; var mesh: MeshInstance3D
var goz_y := Vector3(0, 1.66, 0)
var doldur_u := -1.0; var surgu_u := -1.0; var teslim := false; var tepme := 0.0; var gec := -1.0; var gecikme := 0.0
# vəziyyət: 0..1 çəkilər
var hazir := false                ## silah çiyində, lülə aşağı (döyüş gərginliyi)
var baxilan := INF                ## başın baxdığı dünya bucağı (INF: özü seçir)
var danis := 0                    ## 0 yox, 1 danışır, 2 dinləyir
var yara_tut := ""                ## əl ilə tutulan yara zonası
var nk := 0.0; var hk := 0.0; var qk := 0.0; var dk := 0.0; var mv := 0.0
var ny := 0.0; var np := 0.0      ## silahın gövdəyə nisbətən bucağı (yaw, pitch)
var by_ := 0.0; var bp_ := 0.0; var bax_t := 0.0; var bax_y := 0.0; var bax_p := 0.0   ## baş
var donme := 0.0; var hz := 0.0; var faz := randf(); var hv0 := Vector2.ZERO; var meyl_i := Vector2.ZERO   ## ivmədən əyilmə
var sb := Vector3.ZERO; var sbv := Vector3.ZERO; var co := 0.0; var cov := 0.0; var cekil := 0.0           ## zərbə yayı, çanağın çökməsi, diksinmə
var ayaq := {}; var idl := "dur"; var idl_t := randf() * 4; var idl0 := ""; var idl0_t := 0.0; var idl_k := 1.0; var idl_son := randf_range(4, 9)
var tek := {}                     ## bir dəfəlik hərəkət {ad, t, uz, guc, tam}
var P: Array[Quaternion] = []; var Q: Array[Quaternion] = []; var pp := Vector3.ZERO; var nefes := randf() * 9
var cisim := {}; var rd_t := 0.0; var oynaqlar: Array[Joint3D] = []; var ton := []; var ton_T := .4; var muveqqeti := false; var kec := {}; var kec_k := 0.0; var silah_el := Transform3D(); var sol_el := Transform3D()
static var _mat := {}; static var _anim_ := {}; static var _klip_ := {}

static func reng(ad: String, c: Color, r_ := .95) -> StandardMaterial3D:
	if not _mat.has(ad): var m := StandardMaterial3D.new(); m.albedo_color = c; m.roughness = r_; _mat[ad] = m
	return _mat[ad]

static func parca(ad: String, forma: String) -> StandardMaterial3D:   ## m01_body + d/e
	var k := ad + forma
	if not _mat.has(k):
		var m := StandardMaterial3D.new(); var y := "res://model/esger/" + ad
		m.albedo_texture = load(y + ("_" + forma if forma else "") + ".jpg"); m.normal_enabled = true; m.normal_texture = load(y + "_n.jpg"); m.roughness_texture = load(y + "_r.jpg"); m.roughness = 1.0; m.metallic_specular = .35
		if ad.ends_with("head"): m.subsurf_scatter_enabled = true; m.subsurf_scatter_strength = .12; m.metallic_specular = .45
		_mat[k] = m
	return _mat[k]

func _init(sh: Node3D, d: bool, gor := true, silah_ad := "", model_no := 0) -> void:
	sahib = sh; gorunen = gor; dost = d; model = model_no % 3; add_child(kok); kok.basis = R180; add_child(silah_n)
	var f: String = ["m01", "m03", "m04"][model]; var n: Node3D = SilahModel_sehne("res://model/esger/%s.glb" % f).instantiate(); kok.add_child(n)
	sk = n.find_children("*", "Skeleton3D", true, false)[0]; mesh = sk.get_child(0); var ap: AnimationPlayer = n.find_children("*", "AnimationPlayer", true, false)[0]; s = Skelet.new(sk); P.resize(s.sira.size()); Q.resize(s.sira.size())
	if not _anim_.has(model): _anim_[model] = {}; for a in ap.get_animation_list(): _anim_[model][String(a)] = ap.get_animation(a)
	ap.free()
	var fr := "d" if d else "e"; var hs := ["body", "head", "helmet", "equipment"]
	for i in mesh.mesh.get_surface_count(): mesh.set_surface_override_material(i, parca(f + "_" + hs[i], "" if hs[i] == "head" else fr) if i < 4 else reng("qara", Color(.05, .05, .05), .6))
	if not gor: mesh.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_SHADOWS_ONLY
	_zonalar(); silah_ver(silah_ad)
	s.barmaq("R", [.35, .55, 1.25, 1.3, 1.3]); s.barmaq("L", [.25, .85, .9, .95, .95])

static var _sehne := {}
static func SilahModel_sehne(y: String) -> PackedScene:
	if not _sehne.has(y): _sehne[y] = load(y)
	return _sehne[y]

func silah_ver(ad: String) -> void:
	for c in silah_n.get_children(): c.queue_free()
	hisse = {}; silah = ad; S = SilahModel.S.get(ad, {}); if ad == "": return
	hisse = SilahModel.yarat(silah_n, ad)
	if not gorunen: for m in silah_n.find_children("*", "MeshInstance3D", true, false): m.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_SHADOWS_ONLY

func _ready() -> void: poza(0, 0, false, .02)

# ---------- zərbə zonaları ----------
func _zonalar() -> void:
	var p := func(a: String) -> Vector3: return s.r[s.ix[a]].origin
	var z := func(ad: String, sumuk: String, c: Vector3, ox: Vector3, on: Vector3, ek := "") -> void:
		var y := ox.normalized(); var zz := -(on - y * on.dot(y)).normalized(); var t := Transform3D(Basis(y.cross(zz), y, zz), c)
		_zona(ad, ek); bagli[ad + ek] = [s.ix[sumuk], s.r[s.ix[sumuk]].affine_inverse() * t]
	var on_ := Vector3(0, 0, 1); var ust := Vector3.UP
	z.call("bas", "Head", Vector3(0, 1.715, .025), ust, on_); z.call("boyun", "Neck", Vector3(0, 1.555, .0), ust, on_)
	z.call("sine", "Spine2", Vector3(0, 1.345, .005), ust, on_); z.call("qarin", "Spine", Vector3(0, 1.03, .0), ust, on_)
	for k in [["L", "-1"], ["R", "1"]]:
		var ua: Vector3 = p.call(k[0] + " UpperArm"); var fa: Vector3 = p.call(k[0] + " Forearm"); var ha: Vector3 = p.call(k[0] + " Hand"); var th: Vector3 = p.call(k[0] + " Thigh"); var ca: Vector3 = p.call(k[0] + " Calf"); var fo: Vector3 = p.call(k[0] + " Foot")
		z.call("bazu", k[0] + " UpperArm", (ua + fa) * .5, ua - fa, on_, k[1]); z.call("said", k[0] + " Forearm", (fa + ha) * .5, fa - ha, on_, k[1])
		z.call("bud", k[0] + " Thigh", (th + ca) * .5, th - ca, on_, k[1]); z.call("baldir", k[0] + " Calf", (ca + fo) * .5, ca - fo, on_, k[1])

func _zona(ad: String, ek: String) -> void:
	var a := Area3D.new(); a.collision_layer = 4; a.collision_mask = 0; a.monitoring = false; a.name = ad + ek
	a.set_meta("mat", "et"); a.set_meta("hisse", ad); a.set_meta("sahib", sahib)
	var c := CollisionShape3D.new(); var b := BoxShape3D.new(); b.size = OL[ad]; c.shape = b; a.add_child(c); add_child(a)
	zona_rid.append(a.get_rid()); zonalar[ad + ek] = a

# ---------- hərəkət yazıları ----------
## Yazı bir dəfə kadr-kadr oxunur. Dövri yerişlərdə faza sol dabanın irəli nöqtəsindən başlayır ki, yeriş-qaçış keçidində ayaqlar qarışmasın.
func _klip(ad: String) -> Dictionary:
	var ac := "%d/%s" % [model, ad]
	if _klip_.has(ac): return _klip_[ac]
	var a: Animation = _anim_[model][ad]; var n := maxi(int(round(a.length * 30)), 2); var m := s.sira.size(); var q: Array[Quaternion] = []; q.resize(n * m); var y := PackedVector3Array(); y.resize(n)
	for j in m:
		var i := s.sira[j]; var tr := -1; var tp := -1; var rq := sk.get_bone_rest(i).basis.get_rotation_quaternion(); var bn := sk.get_bone_name(i)
		for t in a.get_track_count():
			if String(a.track_get_path(t).get_concatenated_subnames()) != bn: continue
			if a.track_get_type(t) == Animation.TYPE_ROTATION_3D: tr = t
			elif a.track_get_type(t) == Animation.TYPE_POSITION_3D and j == 0: tp = t
		for f in n: q[f * m + j] = a.rotation_track_interpolate(tr, f / 30.0) if tr >= 0 else rq
		if j == 0: for f in n: y[f] = a.position_track_interpolate(tp, f / 30.0) if tp >= 0 else sk.get_bone_rest(i).origin
	var k := {ad=ad, n=n, q=q, y=y, uz=n / 30.0, bas=0, adim=0.0}
	var zl := PackedFloat32Array(); var eb := 0; var ek := 0
	for f in n:
		for j in m: var i := s.sira[j]; sk.set_bone_pose_rotation(i, q[f * m + j])
		sk.set_bone_pose_position(0, y[f]); s.oxu(); zl.append(s.g[s.ix["L Foot"]].origin.z - s.g[0].origin.z); if zl[f] > zl[eb]: eb = f
		if zl[f] < zl[ek]: ek = f
	k.bas = eb; k.adim = 2.0 * (zl[eb] - zl[ek]); _klip_[ac] = k; return k

func _oxu_klip(k: Dictionary, t: float, dovri: bool, o: Array[Quaternion]) -> Vector3:
	var n: int = k.n; var m := s.sira.size(); var x := t * 30.0; x = fposmod(x, n) if dovri else clampf(x, 0, n - 1.001); var i0 := int(x) % n; var i1 := (i0 + 1) % n if dovri else mini(i0 + 1, n - 1); var f := x - int(x); var q: Array[Quaternion] = k.q; var a := i0 * m; var b := i1 * m
	for j in m: o[j] = q[a + j].slerp(q[b + j], f)
	return (k.y[i0] as Vector3).lerp(k.y[i1], f)

func _qat(ad: String, t: float, w: float, dovri := true, ilk := false) -> void:   ## P-yə w çəkisi ilə qarışdır
	var k := _klip(ad)
	if ilk: pp = _oxu_klip(k, t, dovri, P); return
	if w < .01: return
	var y := _oxu_klip(k, t, dovri, Q); for j in P.size(): P[j] = P[j].slerp(Q[j], w)
	pp = pp.lerp(y, w)

const SAKIT := ["dur", "dur2", "dur3", "bax", "gozle", "bax2", "esebi", "dur3"]
func _bosdur(dt: float) -> void:   ## dayananda: ağırlığı ayaqdan ayağa keçirir, ətrafa baxır
	idl_t += dt; idl_son -= dt; idl_k = minf(idl_k + dt * 1.6, 1.0)
	var ist: String = ["", "danis" if fmod(idl_t, 16) < 8 else "danis2", "dinle"][danis] if danis else ("dur" if nk > .5 or hazir else "")
	if (ist and ist != idl) or (ist == "" and (idl_son <= 0 or idl.begins_with("dan") or idl == "dinle")): idl0 = idl; idl0_t = idl_t; idl = ist if ist else SAKIT[randi() % SAKIT.size()]; idl_t = randf() * 2; idl_k = 0; idl_son = randf_range(5, 11)

func tek_hereket(ad: String, guc := 1.0, tam := false) -> void:
	tek = {ad=ad, t=0.0, uz=_klip(ad).uz, guc=guc, tam=tam}

# ---------- vəziyyətin qurulması ----------
func _yer_y(p: Vector3) -> float:   ## ayağın altındakı səth: relyefdə xəritədən, tikilidə gövdənin səviyyəsi
	var x: Variant = sahib.get("xerite"); if x == null: x = sahib.get("oyun"); x = x.xerite if x else null
	if x == null: return global_position.y
	var h: float = x.y(p.x, p.z); return h if absf(h - global_position.y) < .45 else global_position.y

## Ayaq yerə bərkidilir, gövdə çox uzaqlaşanda və ya dönəndə addım atır
func _dayaq(k: String, ist: Vector3, yaw: float, dt: float, gy: float) -> void:
	var d: Dictionary = ayaq[k]; var o: Dictionary = ayaq["R" if k == "L" else "L"]
	if d.u < 0:
		var x := Vector2(ist.x - d.p.x, ist.z - d.p.z).length(); var a := absf(angle_difference(d.y, yaw)); d.xeta = x + a * .22
		if (x > .13 or a > .50) and o.u < 0 and d.xeta >= o.xeta - .02: d.u = 0.0; d.p0 = d.p; d.y0 = d.y; d.T = clampf(.34 - x * .22, .17, .34)
	if d.u >= 0:
		d.u += dt / d.T; var q := smoothstep(0, 1, d.u); var on := d.p0.lerp(ist, q) as Vector3; d.p = on; d.y = lerp_angle(d.y0, yaw, q); d.q = sin(clampf(d.u, 0, 1) * PI) * (.045 + .13 * minf(d.p0.distance_to(ist), .7))
		if d.u >= 1: d.u = -1.0; d.q = 0.0; d.xeta = 0.0
	d.gy = gy

## suret: m/s, meyl: nişan bucağı (rad), nisan: silah çiyində və hədəfdə
func poza(suret: float, meyl: float, nisan: bool, dt: float) -> void:
	if not is_inside_tree() or cisim.size(): return
	gecikme += dt; var km := get_viewport().get_camera_3d(); var uzaq := 0.0   # uzaqdakılar daha seyrək yenilənir
	if km: uzaq = km.global_position.distance_to(global_position)
	if gorunen and dt < .5 and uzaq > 90 and km.fov > 20: gec += 1; if int(gec) % 3 != 0: return
	dt = minf(gecikme, .1); gecikme = 0; nefes += dt; var esg: bool = sahib is CharacterBody3D; var gyaw := global_rotation.y if esg else rotation.y
	var com := clampf(durus, 0, 1); var uz := clampf(durus - 1, 0, 1); var hv := Vector2.ZERO
	if esg: var v: Vector3 = global_basis.inverse() * sahib.velocity; hv = Vector2(v.x, -v.z) if suret > .1 else Vector2.ZERO
	hz = lerpf(hz, suret, clampf(dt * 9, 0, 1)); mv = move_toward(mv, 1.0 if hz > .35 else 0.0, dt * (5.0 if hz > .35 else 3.6))
	var iv := (hv - hv0) / maxf(dt, .001); hv0 = hv; meyl_i = meyl_i.lerp(iv.limit_length(9) * .022, clampf(dt * 7, 0, 1))
	# --- çəkilər ---
	nk = move_toward(nk, 1.0 if nisan else 0.0, dt * (4.2 if nisan else 2.6)); hk = move_toward(hk, 1.0 if hazir else 0.0, dt * 3.0); dk = move_toward(dk, 1.0 if danis else 0.0, dt * 2)
	var qac := hz > 3.9 and not nisan; qk = move_toward(qk, 1.0 if qac else 0.0, dt * 4.5); var na := smoothstep(0, 1, nk); var ha_ := maxf(smoothstep(0, 1, hk) * (1 - qk), na); var tab := S.has("tapanca")
	cekil = maxf(cekil - dt * 1.9, 0); var ck := smoothstep(0, 1, cekil); tepme = maxf(tepme - dt * 11, 0)
	for i in 2: sbv += (-sb * 210.0 - sbv * 13.0) * dt * .5; sb += sbv * dt * .5; cov += (-co * 120.0 - cov * 15.0) * dt * .5; co += cov * dt * .5
	# --- göz → baş → silah → gövdə → ayaq ardıcıllığı ---
	var hed: float = sahib.baxis if esg and "baxis" in sahib else gyaw; var fy := clampf(angle_difference(gyaw, hed), -1.25, 1.25)
	ny = lerpf(ny, clampf(fy, -.95, .95) * maxf(ha_, .25), clampf(dt * 7.5, 0, 1)); np = lerpf(np, meyl, clampf(dt * 10, 0, 1))
	bax_t -= dt
	if bax_t <= 0: bax_t = randf_range(.5, 2.4); var gen := .22 if na > .5 else (.75 if hazir else .55); bax_y = randfn(0, gen) if randf() < .75 else 0.0; bax_p = randfn(0, .07)
	var hy := fy + (bax_y if baxilan == INF else 0.0) * (1 - na); if baxilan != INF: hy = angle_difference(gyaw, baxilan)
	by_ = lerpf(by_, clampf(hy, -1.2, 1.2), clampf(dt * 8, 0, 1)); bp_ = lerpf(bp_, bax_p * (1 - na) + meyl * .5, clampf(dt * 6, 0, 1))
	# --- yazıların qarışığı ---
	_bosdur(dt)
	if idl0 == "" or idl_k >= 1: _qat(idl, idl_t, 1, true, true)
	else: _qat(idl0, idl0_t + idl_t, 1, true, true); _qat(idl, idl_t, smoothstep(0, 1, idl_k))
	var geri := hv.y < -.2 and absf(hv.x) < 1.4 * absf(hv.y); var by := donme
	if hz > .25 and hv.length() > .1: by = atan2(hv.x, hv.y) if not geri else atan2(-hv.x, -hv.y)
	donme = lerp_angle(donme, clampf(by, -1.65, 1.65), clampf(dt * 9, 0, 1))
	if mv > .01 and uz < .9:
		var axs: bool = esg and sahib.get("beden") and sahib.beden.ayaq < .5; var kl: Array
		if axs: kl = [["axsa", 1.0, .76]]
		else:
			var g := clampf((hz - 1.6) / 1.4, 0, 1); var g2 := clampf((hz - 3.4) / 2.2, 0, 1); kl = [["yeri", 1.0, 1.50], ["qac", g, 2.36], ["qac_tez", g2, 3.50]]
		var ad_ := 0.0; var dv: float = kl[0][2]
		for x in kl: dv = lerpf(dv, x[2], x[1])
		if com > .3 and not axs: dv = lerpf(dv, 1.45 + .25 * clampf(hz - 1.4, 0, 2), com * (1 - clampf((hz - 1.9) / 1.4, 0, 1)))
		faz = fposmod(faz + dt * maxf(hz, .35) / dv * (-1.0 if geri else 1.0), 1.0); var mq := smoothstep(0, 1, mv)
		for x in kl: if x[1] > .01: var k := _klip(x[0]); _qat(x[0], (k.bas / float(k.n) + faz) * k.uz, x[1] * (mq if ad_ == 0.0 else 1.0)); ad_ += 1
		var cw := com * (1 - clampf((hz - 1.9) / 1.4, 0, 1)) * mq; if cw > .01 and not axs: var k := _klip("comel_yeri"); _qat("comel_yeri", (k.bas / float(k.n) + faz) * k.uz, cw)
	var ta := 0.0
	if tek:
		tek.t += dt; var w: float = smoothstep(0, .09, tek.t) * (1 - smoothstep(tek.uz - .22, tek.uz, tek.t)) * tek.guc; ta = w if tek.tam else 0.0; var y := _oxu_klip(_klip(tek.ad), tek.t, false, Q)
		for j in P.size(): var i := s.sira[j]; if tek.tam or i != 0 and not sk.get_bone_name(i).contains("Thigh") and not sk.get_bone_name(i).contains("Calf") and not sk.get_bone_name(i).contains("Foot") and not sk.get_bone_name(i).contains("Toe"): P[j] = P[j].slerp(Q[j], w)
		if tek.tam: pp = pp.lerp(y, w)
		if tek.t >= tek.uz: tek = {}
	for j in P.size(): sk.set_bone_pose_rotation(s.sira[j], P[j])
	sk.set_bone_pose_position(0, pp); s.oxu()
	# --- ayaqlar: yeriş yazısı və yerə bərkidilmiş dayaq ---
	var mov := smoothstep(0, 1, mv) * (1 - uz); mov = maxf(mov, ta); var kd := com * (1 - mov) * (1 - uz); var ay := {}; var ab := {}; var pd := donme * .42 * mov; var dq := Basis(Vector3.UP, -pd); var dt_ := Basis(Vector3.UP, -donme); var mw := global_transform * Transform3D(R180, Vector3.ZERO); var tersi := mw.affine_inverse(); var cok := 0.0
	var ist := {"L": [Vector3(.105, 0, .03).lerp(Vector3(.125, 0, .19), maxf(na, hk * .8)).lerp(Vector3(.13, 0, .27), com), .10], "R": [Vector3(-.105, 0, -.03).lerp(Vector3(-.15, 0, -.17), maxf(na, hk * .8)).lerp(Vector3(-.15, 0, -.40), com), -.22 - .38 * ha_ * (1 - com)]}
	for k in ["L", "R"]:
		var fg := s.g[s.ix[k + " Foot"]]; var nt := Vector3(.10 if k == "L" else -.10, 0, 0); var a: Vector3 = dq * nt + dt_ * (fg.origin - nt); var ba := Basis(Vector3.UP, -donme * .75) * fg.basis; var rf: Basis = s.r[s.ix[k + " Foot"]].basis
		if uz < .5:
			var dw := mw * Vector3(ist[k][0].x, 0, ist[k][0].z); var dy: float = gyaw + ist[k][1] + ny * .25
			if not ayaq.has(k): ayaq[k] = {p=dw, y=dy, u=-1.0, q=0.0, xeta=0.0, p0=dw, y0=dy, T=.3, gy=0.0}
			var d: Dictionary = ayaq[k]
			if mov > .85: var w := mw * a; d.p = w; d.y = gyaw - donme * .75; d.u = -1.0; d.q = 0.0
			elif ayaq.size() == 2: _dayaq(k, dw, dy, dt, 0)
			var pl: Vector3 = tersi * Vector3(d.p.x, global_position.y, d.p.z); pl.y = lerpf(.102, .13 if k == "R" else .102, kd) + d.q; var by2: float = angle_difference(gyaw, d.y); var pb := Basis(Vector3.UP, by2) * (Basis(Vector3.RIGHT, 1.05 * kd + d.q * 2.2) if k == "R" else Basis(Vector3.RIGHT, d.q * 2.2)) * rf
			ay[k] = pl.lerp(a, mov); ab[k] = pb.orthonormalized().slerp(ba.orthonormalized(), mov)
			if uzaq < 60: var yh := _yer_y(mw * ay[k]) - global_position.y; ay[k].y += yh; cok = minf(cok, yh)
		else: ay[k] = a; ab[k] = ba
	# --- çanaq ---
	var pg := s.g[0]; pg = Transform3D(dq * pg.basis, dq * pg.origin); var mq_ := smoothstep(0, 1, mv); pg.origin.y += -.36 * kd + cok * .8 - co - .13 * ck * (1 - com * .6) - .035 * maxf(na, hk) * (1 - com) * (1 - mq_) + sin(nefes * 1.6) * .002
	pg.origin.x -= sb.z * .10; pg.origin.z -= meyl_i.y * .10
	pg.basis = Basis(Vector3.RIGHT, (.07 * qk + .06 * mov * com) * (1 - uz)) * pg.basis; sk.set_bone_pose_position(0, pg.origin); s.g[0] = pg; s.qur("Pelvis", pg.basis); s.yer("Spine")
	if uz > 0:
		var sr := sin(faz * TAU); if uz > .5: faz = fposmod(faz + suret * dt * .9, 1.0)
		for k in ["L", "R"]:
			var i := 1.0 if k == "L" else -1.0; var c := maxf(sr * i, 0) * clampf(suret * 2, 0, 1); ay[k] = ay[k].lerp(Vector3(i * (.20 + .16 * c), .12 + .26 * c, -.02), uz); ab[k] = ab[k].slerp((Basis(Vector3.UP, i * .7) * Basis(Vector3.RIGHT, 1.1) * s.r[s.ix[k + " Foot"]].basis).orthonormalized(), uz)
	# --- gövdə: silah istiqaməti, ivmə, zərbə, nəfəs ---
	var yan := (-.42 if not tab else -.05) * ha_ * (1 - uz) + ny * .85; var eg := (.05 + .10 * ha_ + .10 * com * (1 - mov) + .22 * com * mov + .13 * qk + .30 * ck) * (1 - uz) + sin(nefes * 1.6) * .010
	var hd := Basis(Vector3.UP, yan + sb.y) * Basis(Vector3.RIGHT, eg - np * .55 * na * (1 - uz) - .16 * uz + sb.x + clampf(meyl_i.y, -.2, .2)) * Basis(Vector3.BACK, sb.z + clampf(meyl_i.x, -.16, .16))
	var hp := s.ferq("Pelvis"); var srb := {}; for a in ["Spine", "Spine1", "Spine2"]: srb[a] = s.ferq(a)
	var klp := lerpf(.88, .22, ha_) * (1 - uz) * (1 - .4 * ck); klp = maxf(klp, .30 * mov); var i3 := 0
	# yazının öz gövdə hərəkəti (yelləncək, nəfəs) saxlanır, üstünə döyüş duruşu qoyulur
	for a in ["Spine", "Spine1", "Spine2"]:
		i3 += 1; var kl2: Basis = Basis(Vector3.UP, yan * i3 / 3.0 * (1 - ha_)) * Basis(Vector3.RIGHT, (eg * .6 + sb.x) * i3 / 3.0) * Basis(Vector3.BACK, sb.z * i3 / 3.0) * (srb[a] as Basis); var hd2 := hp.orthonormalized().slerp(hd.orthonormalized(), i3 / 3.0); s.yer(a); s.qur(a, hd2.slerp(kl2.orthonormalized(), klp) * s.r[s.ix[a]].basis)
	for k in ["L", "R"]: s.yer(k + " Thigh")
	# --- baş ---
	var sf := _kok(com, uz); var si := sf.basis.inverse(); s.yer("Neck")
	var bb := si * Basis(Vector3.UP, lerpf(by_, ny, na)) * Basis(Vector3.RIGHT, lerpf(bp_, np, na) - .10 * na * (1 - uz) - .28 * ck + sb.x * .5) * Basis(Vector3.BACK, -.17 * na * float(not tab) + sb.z * .6) * R180
	var gs := s.ferq("Spine2"); s.qur("Neck", gs.orthonormalized().slerp(bb.orthonormalized(), .5) * s.r[s.ix.Neck].basis); s.yer("Head"); s.qur("Head", bb * s.r[s.ix.Head].basis)
	for k in ["L", "R"]: s.yer(k + " Clavicle"); s.yer(k + " UpperArm")
	for k in ["L", "R"]:
		var yn: Vector3 = (Basis(Vector3.UP, angle_difference(gyaw, ayaq[k].y) * .7 if ayaq.has(k) else 0.0) * Vector3(.06 if k == "L" else -.06, -.15, 1.0)).lerp(dq * Vector3(.05 if k == "L" else -.05, -.15, 1.0), mov) if uz < .5 else Vector3(.8 if k == "L" else -.8, 0, .35)
		s.iki(k + " Thigh", k + " Calf", k + " Foot", ay[k], yn, Vector3.RIGHT); s.qur(k + " Foot", ab[k])
	# --- silah və qollar ---
	var goz: Vector3 = sf * (s.g[s.ix.Head] * (s.r[s.ix.Head].affine_inverse() * Vector3(-.032, 1.686, .094))); goz_y = goz; kok.transform = sf
	var kc := kec_k > 0
	if teslim: _teslim()
	elif silah and ta < .5: _silah(sf, si, goz, na, uz); sol_el = (sf * s.g[s.ix["L Hand"]]).affine_inverse() * silah_n.transform
	elif silah and tek and tek.ad == "sarima": silah_n.transform = sf * s.g[s.ix.Spine2] * (s.r[s.ix.Spine2].affine_inverse() * Transform3D(Basis(Vector3.BACK, .55) * Basis(Vector3.RIGHT, -PI * .5) * Basis(Vector3.BACK, PI * .5), Vector3(.02, 1.30, -.24)))
	elif silah: silah_n.transform = sf * s.g[s.ix["L Hand"]] * sol_el
	if kc: _qarisdir(dt, sf)
	for ad in bagli: zonalar[ad].transform = sf * s.g[bagli[ad][0]] * bagli[ad][1]

## Reqdolldan canlı vəziyyətə yumşaq keçid
func _qarisdir(dt: float, sf: Transform3D) -> void:
	kec_k = maxf(kec_k - dt / 1.15, 0); var w := smoothstep(0, 1, kec_k); var T: Transform3D = (global_transform * sf).affine_inverse() * (kec.p as Transform3D)
	for j in s.sira.size():
		var i := s.sira[j]; var c := sk.get_bone_pose_rotation(i)
		if i == 0: sk.set_bone_pose_position(0, sk.get_bone_pose_position(0).lerp(T.origin, w)); c = c.slerp(T.basis.orthonormalized().get_rotation_quaternion(), w)
		else: c = c.slerp(kec.q[j], w)
		sk.set_bone_pose_rotation(i, c)
	s.oxu()

func _kok(_com: float, uz: float) -> Transform3D:
	var u := smoothstep(0, 1, uz); var b := Basis(Vector3.RIGHT, -u * (PI * .5 - .06)) * R180
	return Transform3D(b, Vector3(0, .075 * u + .25 * sin(u * PI), 1.30 * u))

func _silah(sf: Transform3D, si: Basis, goz: Vector3, na: float, uz: float) -> void:
	var nh: float = S.nh; var tt := sin(nefes * 1.6) * .004; var ty := sin(nefes * 1.1 + 1.0) * .003; var bn := Basis(Vector3.UP, ny + ty + sb.y * .7) * Basis(Vector3.RIGHT, np + tt + sb.x * -.5 + tepme * .030) * Basis(Vector3.BACK, sb.z * .5); var on := goz + bn * Vector3(0, -nh, -S.goz + tepme * .030)
	# sakit: lülə aşağı-sola; hazır: qundaq çiyində, lülə 30° aşağı; qaçışda silah sinədə
	var sal := sin(faz * TAU * 2) * .035 * mv; var ba := Basis(Vector3.UP, .62 + ny * .5) * Basis(Vector3.RIGHT, -.62 + sal * .6); var oa := goz + Vector3(-.01, -.40 + sal * .3, -.17)
	if S.has("tapanca"): ba = Basis(Vector3.RIGHT, -.75); oa = goz + Vector3(-.02, -.42, -.24)
	var hb := Basis(Vector3.UP, ny + .10) * Basis(Vector3.RIGHT, -.50 + np * .5 + sal * .5); var ho := goz + Basis(Vector3.UP, ny) * Vector3(.035, -.165, -S.goz + .015) + hb * Vector3(0, -nh, 0) * .5; var hw := smoothstep(0, 1, hk); ba = ba.slerp(hb, hw); oa = oa.lerp(ho, hw)
	if qk > 0: ba = ba.slerp(Basis(Vector3.UP, 1.0 + sin(faz * TAU) * .10) * Basis(Vector3.RIGHT, .45 + sal), qk); oa = oa.lerp(goz + Vector3(.02 + sin(faz * TAU) * .025, -.38 + sal * .5, -.18), qk)
	var k := maxf(na, uz); var eg := 0.0; var h := hisse; var d := {}; var cib := Vector3(-.12, -.32, .10)
	if doldur_u >= 0: d = Tutus.doldurma(h, S, clampf(doldur_u, 0, 1), true, cib); eg = d.egim
	var wb := ba.orthonormalized().slerp(bn.orthonormalized(), k); var wo := oa.lerp(on, k)
	if eg > 0: wb = wb * Basis(Vector3.RIGHT, .22 * eg) * Basis(Vector3.BACK, .25 * eg); wo += Vector3(.03, -.05, .02) * eg
	silah_n.transform = Transform3D(wb, wo); var ws := sf.affine_inverse() * silah_n.transform
	var L: Array = d.sol if d else Tutus.sol(h, S); var R: Array = d.sag if d else Tutus.sag(h, S); var sg: float = d.surgu if d else tepme * float(not S.has("surgulu")); var qx := 0.0
	if surgu_u >= 0: var c := Tutus.surgu_cek(h, S, surgu_u); R = c.sag; sg = c.surgu; qx = c.qalx
	Tutus.hisseler(h, S, sg, qx)
	if h.has("daraq"): h.daraq.transform = (d.daraq * h.daraq0) if d else h.daraq0; h.daraq.visible = d.gor if d else true
	var as_ := si * Vector3.DOWN; var sgv := si * Vector3.RIGHT
	s.tut("R", ws * R[0], ws.basis * R[1], ws.basis * R[2], as_ + sgv * .55)
	if yara_tut and bagli.has(yara_tut) and d.is_empty():   # sol əl yaranı sıxır
		var z: Transform3D = s.g[bagli[yara_tut][0]] * bagli[yara_tut][1]; var q := z * Vector3(.02, 0, -.09); s.tut("L", q, (si * Vector3(.8, -.4, 0)).normalized(), (z.origin - q).normalized(), as_ - sgv * .45)
	elif dk < .5: s.tut("L", ws * L[0], ws.basis * L[1], ws.basis * L[2], as_ - sgv * .45)

func _teslim() -> void:
	for k in ["L", "R"]:
		var i := 1.0 if k == "L" else -1.0; var b := s.g[s.ix.Head] * (s.r[s.ix.Head].affine_inverse() * Vector3(i * .10, 1.73, -.06)); s.tut(k, b, Vector3(-i * .6, .5, -.4), Vector3(-i * .4, 0, .9), Vector3(i, .1, -.1))

## Zərbə: əzələnin sarsılması. Güllənin impulsu kiçikdir (3-8 N·s), bədəni əsasən ağrı refleksi tərpədir.
func vurulma(yon: Vector3, guc: float, zona := "sine") -> void:
	var l := global_basis.inverse() * yon; var g := clampf(guc, .1, 1.0); var tr := signf(randf() - .5)
	var sag := 1.0 if zona.ends_with("1") and not zona.ends_with("-1") else (-1.0 if zona.ends_with("-1") else tr)
	if zona.begins_with("bud") or zona.begins_with("baldir"): cov += 2.6 * g; sbv += Vector3(3.0, 1.0 * sag, 3.4 * sag) * g
	elif zona.begins_with("bazu") or zona.begins_with("said"): sbv += Vector3(1.4, -6.5 * sag, 2.0 * sag) * g; cov += .7 * g
	elif zona == "bas": sbv += Vector3(-l.z * 7.0, l.x * 5.0, l.x * 4.0) * g
	else: sbv += Vector3(4.5 * g - l.z * 3.0, 2.0 * tr, l.x * 4.0) * g; cov += 1.6 * g
	cekil = maxf(cekil, .55 * g)
func diksin(x: float) -> void: cekil = clampf(maxf(cekil, x), 0, 1); sbv += Vector3(randf_range(.5, 1.6), randf_range(-1, 1), randf_range(-1, 1)) * x   ## yanından güllə keçdi
func atis() -> void: tepme = 1.0; sbv += Vector3(-.55, randf_range(-.15, .35), randf_range(-.2, .2))
func lule_yaw() -> float: return global_rotation.y + ny

# ---------- reqdoll ----------
## Hissələr oynaqlarla bağlı ayrı kütlələrdir: diz və dirsək yalnız bir istiqamətdə bükülür
## tonus: əzələ tonusunun qaldığı saniyələr (baş zədəsində 0: dərhal boşalır), muv: yaralı yıxılır, sonra özünə gəlir
func reqdoll(suret: Vector3, impuls: Vector3, zona: String, nokte: Vector3, tonus := .45, muv := false) -> void:
	if cisim.size():
		if not muv and muveqqeti: muveqqeti = false; _zona_sil(); if silah: silah_at(Vector3.ZERO)
		return
	silah_el = (sk.global_transform * s.g[s.ix["R Hand"]]).affine_inverse() * silah_n.global_transform; muveqqeti = muv; ton_T = maxf(tonus, .01); kec_k = 0; oynaqlar.clear(); ton.clear()
	var valideyn := {"bas": "sine", "sine": "qarin"}; var oynaq := {"bas": "Neck", "sine": "Spine1"}
	for k in [["-1", "L"], ["1", "R"]]:
		valideyn["bazu" + k[0]] = "sine"; valideyn["said" + k[0]] = "bazu" + k[0]; valideyn["bud" + k[0]] = "qarin"; valideyn["baldir" + k[0]] = "bud" + k[0]
		oynaq["bazu" + k[0]] = k[1] + " UpperArm"; oynaq["said" + k[0]] = k[1] + " Forearm"; oynaq["bud" + k[0]] = k[1] + " Thigh"; oynaq["baldir" + k[0]] = k[1] + " Calf"
	var dunya: Node = sahib.get_parent()
	for ad in zonalar:
		if ad == "boyun": continue
		var z: Area3D = zonalar[ad]; var temiz: String = z.get_meta("hisse"); var r := RigidBody3D.new(); r.mass = KUTLE[temiz]; r.collision_layer = 8; r.collision_mask = 1
		var o: Vector3 = OL[temiz]; var cs := CollisionShape3D.new(); var c := CapsuleShape3D.new(); c.radius = minf(o.x, o.z) * .5; c.height = maxf(o.y, c.radius * 2.02); cs.shape = c
		if temiz in ["sine", "qarin"]: c.radius = .125; c.height = .36; cs.rotation.z = PI * .5
		r.add_child(cs); r.linear_damp = .1; r.angular_damp = 2.0; r.continuous_cd = true
		var pm := PhysicsMaterial.new(); pm.friction = .95; r.physics_material_override = pm
		dunya.add_child(r); r.global_transform = z.global_transform.orthonormalized(); r.linear_velocity = suret; cisim[ad] = r
	for ad in cisim:
		if not valideyn.has(ad): continue
		var yer: Vector3 = sk.global_transform * s.g[s.ix[oynaq[ad]]].origin; var b: Basis = cisim[ad].global_basis; var j: Joint3D
		if ad.begins_with("said") or ad.begins_with("baldir"):
			var hj := HingeJoint3D.new(); j = hj; hj.set_flag(HingeJoint3D.FLAG_USE_LIMIT, true)
			dunya.add_child(j); j.global_transform = Transform3D(Basis(b.y, b.z, b.x), yer)   # z oxu = zonanın x oxu
			# cari bükülmədən başlayaraq qalan hərəkət həddi
			var pb: Basis = cisim[valideyn[ad]].global_basis; var cari := pb.y.signed_angle_to(b.y, pb.x)
			var hed := [-2.3, .05] if ad.begins_with("baldir") else [-.05, 2.3]
			hj.set_param(HingeJoint3D.PARAM_LIMIT_LOWER, minf(-(hed[1] - cari), -.02)); hj.set_param(HingeJoint3D.PARAM_LIMIT_UPPER, maxf(cari - hed[0], .02))
		else:
			var cj := ConeTwistJoint3D.new(); j = cj; dunya.add_child(j); j.global_transform = Transform3D(b * Basis(Vector3.BACK, PI * .5), yer)
			cj.set_param(ConeTwistJoint3D.PARAM_SWING_SPAN, .85 if ad.begins_with("bud") or ad.begins_with("bazu") else .4); cj.set_param(ConeTwistJoint3D.PARAM_TWIST_SPAN, .35)
		oynaqlar.append(j); var tm: String = zonalar[ad].get_meta("hisse"); ton.append([ad, valideyn[ad], (cisim[valideyn[ad]].global_basis.inverse() * b).orthonormalized(), {"bas": 30.0, "sine": 260.0, "bud": 230.0, "baldir": 190.0, "bazu": 22.0, "said": 12.0}[tm] * randf_range(.55, 1.0)])
		j.node_a = cisim[valideyn[ad]].get_path(); j.node_b = cisim[ad].get_path(); j.exclude_nodes_from_collision = true
	# bir ayağın dayağı birinci itir, gövdə o tərəfə aşır
	var zeif := "-1" if randf() < .5 else "1"; if zona.begins_with("bud") or zona.begins_with("baldir"): zeif = "-1" if zona.ends_with("-1") else "1"
	for x in ton: if x[0] in ["bud" + zeif, "baldir" + zeif]: x[3] *= .18
	var yn := Vector3(impuls.x, 0, impuls.z); yn = yn.normalized() if yn.length() > .5 else Vector3.ZERO; yn = yn * .55 + global_basis * Vector3(-.5 if zeif == "-1" else .5, 0, randf_range(-.7, .5)); if suret.length() > 1.5: yn = suret.normalized() * .6
	for ad in cisim: var k: float = {"bas": 1.25, "sine": 1.1, "bazu": 1.0, "said": .9, "qarin": .6}.get(zonalar[ad].get_meta("hisse"), .1); cisim[ad].linear_velocity += yn * k * (1.0 if tonus > .1 else .35); cisim[ad].angular_damp = 2.2
	if silah and not teslim and not muv: silah_at(suret + Vector3(0, .4, 0))
	var hc: RigidBody3D = cisim.get(zona, cisim["sine"]); hc.apply_impulse(impuls, nokte - hc.global_position)
	if not muv: _zona_sil()
	rd_t = 0; set_process(true); set_physics_process(true); s.barmaq("R", [.2, .4, .5, .55, .6]); s.barmaq("L", [.2, .4, .5, .55, .6])

func _zona_sil() -> void:
	for ad in zonalar: zonalar[ad].queue_free()
	zona_rid.clear()

## Əzələ tonusu: oynaqlar bir müddət duruşu saxlamağa çalışır, sonra boşalır
func _physics_process(dt: float) -> void:
	if cisim.is_empty() or cisim.has("bitdi"): set_physics_process(false); return
	rd_t += dt; var k := 1.0 - smoothstep(ton_T * .25, ton_T, rd_t); var sn := .035 if rd_t > ton_T else 1.0   # sonra yalnız passiv sərtlik qalır
	for x in ton:
		var c: RigidBody3D = cisim[x[0]]; var p: RigidBody3D = cisim[x[1]]; var q := (p.global_basis * (x[2] as Basis) * c.global_basis.inverse()).get_rotation_quaternion(); if q.w < 0: q = -q
		var t: Vector3 = Vector3(q.x, q.y, q.z) * 2.0 * x[3] * maxf(k, sn * .5) - (c.angular_velocity - p.angular_velocity) * (x[3] * .016 * maxf(k, .25)); c.apply_torque(t); p.apply_torque(-t)

func sakitdir() -> bool: return cisim.size() > 0 and cisim.has("sine") and cisim.sine.linear_velocity.length() < .35 and cisim.qarin.linear_velocity.length() < .35
## Yaralı yıxılandan sonra: gövdənin yeri və istiqaməti (sahibi ora köçür), poza yumşaq keçidlə davam edir
func reqdoll_bitir() -> void:
	_cisimden(); var pw := sk.global_transform * s.g[0]; kec = {p=pw, q=[]}; for i in s.sira: kec.q.append(sk.get_bone_pose_rotation(i))
	var v: Vector3 = cisim.sine.global_position - cisim.qarin.global_position; v.y = 0; if v.length() < .05: v = -global_basis.z
	v = v.normalized(); sahib.global_position = Vector3(pw.origin.x, sahib.global_position.y, pw.origin.z) + v * .35; sahib.rotation.y = atan2(-v.x, -v.z)
	for j in oynaqlar: if is_instance_valid(j): j.queue_free()
	for ad in cisim: cisim[ad].queue_free()
	cisim = {}; oynaqlar.clear(); ayaq = {}; kec_k = 1.0; durus = 2.0; set_process(false); set_physics_process(false); s.barmaq("R", [.35, .55, 1.25, 1.3, 1.3]); s.barmaq("L", [.25, .85, .9, .95, .95])

func silah_at(v := Vector3.ZERO) -> Node:
	if silah == "": return null
	var y := YerSilah.new(silah, sahib); sahib.get_parent().add_child(y); y.global_transform = silah_n.global_transform.orthonormalized(); y.linear_velocity = v; y.angular_velocity = Vector3(1, .5, 2)
	silah_ver(""); return y

func _cisimden() -> void:   ## sümükləri fiziki cisimlərdən oxu
	var t := sk.global_transform.affine_inverse(); var B := {}
	for ad in cisim: B[bagli[ad][0]] = t * cisim[ad].global_transform * bagli[ad][1].affine_inverse()
	for i in s.sira:
		if B.has(i):
			var v: int = s.val[i]; var p := s.g[v] if v >= 0 else Transform3D(); var y: Transform3D = p.affine_inverse() * B[i]
			sk.set_bone_pose_rotation(i, y.basis.orthonormalized().get_rotation_quaternion()); if i in [s.ix["Spine"]]: sk.set_bone_pose_position(i, y.origin)
			s.g[i] = p * sk.get_bone_pose(i)
		elif i == 0: var q: Transform3D = B[s.ix["Spine"]] * (s.r[s.ix["Spine"]].affine_inverse() * s.r[0]); sk.set_bone_pose_position(0, q.origin); sk.set_bone_pose_rotation(0, q.basis.orthonormalized().get_rotation_quaternion()); s.g[0] = q
		else: s.g[i] = s.g[s.val[i]] * sk.get_bone_pose(i)

func _process(_dt: float) -> void:
	if cisim.is_empty() or cisim.has("bitdi"): set_process(false); return
	_cisimden()
	if muveqqeti:
		for ad in cisim: zonalar[ad].global_transform = cisim[ad].global_transform
		if silah: silah_n.global_transform = sk.global_transform * s.g[s.ix["R Hand"]] * silah_el
	if rd_t > 14 and not muveqqeti:   # cisim yerdə qalır, fizikası dayanır
		for j in oynaqlar: if is_instance_valid(j): j.queue_free()
		for ad in cisim: cisim[ad].queue_free()
		cisim = {"bitdi": null}; set_process(false)
