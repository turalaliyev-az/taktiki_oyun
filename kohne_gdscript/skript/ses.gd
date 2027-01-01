extends Node
## Atəş, zərbə, addım və mexanizm səsləri real yazılardan hazırlanıb (CC0, mənbələr OXU.md-də), qalanları proqramda sintez olunur.
## Uzaq səslər 340 m/s ilə gecikir, hava yüksək tezlikləri udur, divar arxasından gələn səs boğulur, tavan altında otaq əks-sədası olur.

const HZ := 32000
const COX := {"metal": 5, "das": 5, "agac": 4, "suse": 4, "torpaq": 4, "beden": 4, "addim": 4, "addimb": 4, "addimt": 3, "saqqilti": 4, "fit": 3}
const TEK := ["daraq_cix", "daraq_otur", "surgu", "surgu_ac", "toxunma", "klik", "daraq_dus", "partlayis", "partlayis_u", "top_uzaq"]
const PAT := ["5.56", "7.62x39", "7.62x51", "7.62x54R", "338", "9x19"]
var s := {}; var say := {}; var son := {}
var hovuz: Array[AudioStreamPlayer3D] = []
var hovuz2: Array[AudioStreamPlayer] = []
var hovuz3: Array[AudioStreamPlayer] = []   ## öz silahımız: quyruqlar bir-birini kəsmir
var ix := 0; var ix2 := 0; var ix3 := 0
var novbe: Array[Dictionary] = []
var vizilti: AudioStreamPlayer
var _t := 0.0; var otaq := 0.0; var kar := 0.0; var _kf: AudioEffectLowPassFilter

func _ready() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	# şinlər: Master (məhdudlaşdırıcı + karlıq süzgəci), otaq (tavan altında əks-səda)
	_kf = AudioEffectLowPassFilter.new(); _kf.cutoff_hz = 20000; AudioServer.add_bus_effect(0, _kf); var hl := AudioEffectHardLimiter.new(); hl.ceiling_db = -.5; hl.pre_gain_db = 2.0; AudioServer.add_bus_effect(0, hl)
	AudioServer.add_bus(); AudioServer.set_bus_name(1, "otaq"); AudioServer.set_bus_send(1, "Master"); var rv := AudioEffectReverb.new(); rv.room_size = .55; rv.damping = .35; rv.wet = .34; rv.dry = .9; rv.predelay_msec = 12; AudioServer.add_bus_effect(1, rv)
	for i in 72:
		var p := AudioStreamPlayer3D.new(); p.attenuation_model = AudioStreamPlayer3D.ATTENUATION_INVERSE_DISTANCE; p.max_db = 3; p.panning_strength = 1.3; add_child(p); hovuz.append(p)
	for i in 14:
		var p := AudioStreamPlayer.new(); add_child(p); hovuz2.append(p)
	for i in 24:
		var p := AudioStreamPlayer.new(); add_child(p); hovuz3.append(p)
	for a in COX: for i in COX[a]: _yukle("%s%d" % [a, i])
	for a in COX: say[a] = COX[a]
	for a in TEK: _yukle(a)
	for p in PAT: for x in [["_y", 4], ["_o", 3], ["_u", 3]]: say[p + x[0]] = x[1]; for i in x[1]: _yukle("%s%s%d" % [p, x[0], i])
	for v in 3: _yarat("su%d" % v, .5, _su.bind(v)); _yarat("rikoset%d" % v, .7, _rikoset.bind(v)); _yarat("gilz%d" % v, .4, _gilz.bind(v))
	_yarat("vizilti", 1.6, _fit); _yarat("radio", .22, _radio); _yarat("kuy", .8, _kuy); _yarat("dron", 1.0, _dron); _yarat("cinqilti", 2.5, _cin)
	s["dron"].loop_mode = AudioStreamWAV.LOOP_FORWARD; s["dron"].loop_end = HZ; s["daraq"] = s["daraq_otur"]

func _yukle(a: String) -> void: s[a] = load("res://ses/%s.wav" % a)
func _sec(ad: String) -> String:   ## variantlardan biri, ardıcıl təkrar olmadan
	if s.has(ad): return ad
	var n: int = say.get(ad, 3); var i := randi() % n; if n > 1 and son.get(ad, -1) == i: i = (i + 1) % n
	son[ad] = i; return ad + str(i)

func _yarat(ad: String, uz: float, f: Callable) -> void:
	var n := int(uz * HZ); var b := PackedFloat32Array(); b.resize(n)
	seed(hash(ad)); f.call(b, n)
	var m := .001
	for x in b: m = maxf(m, absf(x))
	var by := PackedByteArray(); by.resize(n * 2)
	for i in n: by.encode_s16(i * 2, int(b[i] / m * 30000.0 * minf(1.0, float(n - i) / 400.0)))
	var w := AudioStreamWAV.new(); w.format = AudioStreamWAV.FORMAT_16_BITS; w.mix_rate = HZ; w.data = by; s[ad] = w

# --- sintez ---
func _modlar(b: PackedFloat32Array, n: int, modl: Array) -> void:   # [tezlik, gücü, sönmə]
	for m in modl:
		var w: float = TAU * m[0] / HZ; var r := exp(-m[2] / HZ); var a: float = m[1]
		# rezonator rekursiyası: y[n] = 2r·cos(w)·y[n-1] - r²·y[n-2]
		var y1 := 0.0; var y2 := -a * sin(w); var c := 2.0 * r * cos(w); var r2 := r * r
		for i in n:
			var y := c * y1 - r2 * y2; y2 = y1; y1 = y; b[i] += y
func _sesk(b: PackedFloat32Array, bas: int, uz: int, guc: float, son: float, alc: float) -> void:   # süzülmüş küy, alc: 0..1 kəsmə
	var y := 0.0; var e := guc; var r := exp(-son / HZ)
	for i in range(bas, mini(b.size(), bas + uz)): y += alc * (randf_range(-1, 1) - y); b[i] += y * e; e *= r
func _su(b: PackedFloat32Array, n: int, v: int) -> void: _sesk(b, 0, n, 2.0, 16, .35); _modlar(b, n, [[380 + v * 90, .8, 25]])
func _rikoset(b: PackedFloat32Array, n: int, v: int) -> void:
	var f0 := 3300.0 - v * 500; var ph := 0.0
	for i in n:
		var t := float(i) / HZ; ph += TAU * (f0 * exp(-t * 1.9) + 60 * sin(t * 95)) / HZ; b[i] = (sin(ph) + .35 * sin(ph * 2.02)) * exp(-t * 5.5) * minf(1, t * 90)
	_sesk(b, 0, 400, 1.4, 260, .95)
func _fit(b: PackedFloat32Array, n: int) -> void:
	var ph := 0.0; var y := 0.0
	for i in n:
		var t := float(i) / n; ph += TAU * lerpf(1500, 620, t) / HZ; y += .3 * (randf_range(-1, 1) - y); b[i] = (sin(ph) * .4 + y) * t * t
func _gilz(b: PackedFloat32Array, n: int, v: int) -> void:
	for q in [[0.0, 1.0], [.085 + v * .02, .5], [.15 + v * .03, .3]]:
		var i0 := int(q[0] * HZ)
		for f in [3900.0 + v * 450, 6700.0 + v * 300, 9100.0]: for i in range(i0, mini(n, i0 + 4000)): b[i] += sin(TAU * f * (i - i0) / HZ) * q[1] * exp(-(i - i0) * .0021) * (4200.0 / f)
func _radio(b: PackedFloat32Array, n: int) -> void: _sesk(b, 0, n, .5, 4, .5); _modlar(b, n, [[1180, .5, 22]])
func _kuy(b: PackedFloat32Array, n: int) -> void: _sesk(b, 0, n, 1, 0, .7)
func _dron(b: PackedFloat32Array, n: int) -> void:
	for i in n:
		var t := float(i) / HZ; b[i] = sin(TAU * 190 * t) + .7 * sin(TAU * 382 * t) + .5 * sin(TAU * 571 * t) + .3 * sin(TAU * 197 * t) + .15 * randf_range(-1, 1)
func _cin(b: PackedFloat32Array, n: int) -> void:
	for i in n: b[i] = sin(TAU * 5400.0 * i / HZ) * minf(1, i / 900.0) * exp(-1.2 * i / HZ)

# --- səsləndirmə ---
func dinleyici() -> Vector3:
	var c := get_viewport().get_camera_3d()
	return c.global_position if c else Vector3.ZERO

## Dinləyici ilə mənbə arasında divar varsa səs boğulur
func _bagli(p: Vector3) -> bool:
	if not Engine.is_in_physics_frame(): return false
	var c := get_viewport().get_camera_3d(); if c == null: return false
	return not c.get_world_3d().direct_space_state.intersect_ray(PhysicsRayQueryParameters3D.create(c.global_position, p, 1)).is_empty()

func cal(ad: String, p: Vector3, db := 0.0, olcu := 6.0, tz := 1.0, bogul := false) -> void:
	ad = _sec(ad); var d := dinleyici().distance_to(p)
	if db + 20.0 * log(olcu / maxf(d, .5)) / log(10.0) < -52: return
	novbe.append({t=_t + d / Balistika.ses_sureti(), ad=ad, p=p, db=db, o=olcu, tz=tz * randf_range(.95, 1.05), d=d, b=bogul})

## Atəş: yaxında kəskin zərbə, orta məsafədə sahə əks-sədası, uzaqda yalnız alçaq gurultu
func ates(patron: String, p: Vector3, oz: bool) -> void:
	var a := patron.trim_suffix(" AP").trim_prefix(".")
	if oz:
		var q := hovuz3[ix3]; ix3 = (ix3 + 1) % hovuz3.size(); q.stream = s[_sec(a + "_y")]; q.volume_db = -5; q.pitch_scale = randf_range(.975, 1.025); q.bus = &"otaq" if otaq > .5 else &"Master"; q.play(); return
	var d := dinleyici().distance_to(p); var b := _bagli(p); var y := 1.0 - smoothstep(18, 60, d); var u := smoothstep(110, 330, d); var o := (1.0 - y) * (1.0 - u)
	if y > .05: cal(a + "_y", p, 3 + linear_to_db(y), 17, 1, b)
	if o > .05: cal(a + "_o", p, 3 + linear_to_db(o), 26, 1, b)
	if u > .05: cal(a + "_u", p, 5 + linear_to_db(u), 60, 1, b)

func partlayis(p: Vector3, db := 0.0) -> void:
	var d := dinleyici().distance_to(p); var u := smoothstep(120, 500, d)
	if u < .95: cal("partlayis", p, 4 + db + linear_to_db(1.0 - u), 40, 1, _bagli(p))
	if u > .05: cal("partlayis_u", p, 7 + db + linear_to_db(u), 130)

func ui(ad: String, db := -8.0, tz := 1.0) -> void:
	var p := hovuz2[ix2]; ix2 = (ix2 + 1) % hovuz2.size(); p.stream = s[_sec(ad)]; p.volume_db = db; p.pitch_scale = tz; p.bus = &"otaq" if otaq > .5 and ad.begins_with("addim") else &"Master"; p.play()

func _process(dt: float) -> void:
	_t += dt; _kf.cutoff_hz = lerpf(_kf.cutoff_hz, lerpf(20000, 650, clampf(kar, 0, 1)), clampf(dt * 6, 0, 1))
	for i in range(novbe.size() - 1, -1, -1):
		var n := novbe[i]
		if n.t > _t: continue
		novbe.remove_at(i)
		var p := hovuz[ix]; ix = (ix + 1) % hovuz.size()
		p.stream = s[n.ad]; p.global_position = n.p; p.volume_db = n.db - (5.0 if n.b else 0.0); p.unit_size = n.o; p.pitch_scale = n.tz; p.bus = &"otaq" if otaq > .5 else &"Master"
		p.attenuation_filter_cutoff_hz = clampf(17000.0 * exp(-n.d / 260.0) * (.16 if n.b else 1.0), 420, 17000); p.play()
