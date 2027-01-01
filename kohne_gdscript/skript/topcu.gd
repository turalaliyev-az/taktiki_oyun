class_name Topcu
extends Node3D
## 155 mm batareya, 8.4 km uzaqda. Atəş həlli mərminin real trayektoriyasını inteqrasiya edir, səpələnmə
## başlanğıc sürət (σ 1.1 m/s) və bucaq xətalarından yaranır, əl ilə qoyulmur.

const KUTLE := 43.2
const BC := 2.5 * 703.07       ## G7, V0=565 ilə 14.6 km maksimal məsafəyə görə uyğunlaşdırılıb
const V0 := 565.0
const TNT := 7.0                ## 6.6 kq TNT/B tərkibi
var batareya := Vector3(-3100, 60, -7800)
var oyun: Node
var xeta := Vector2(randfn(0, 1.0), randfn(0, 1.0)) * Vector2(26, 14)   ## meteo xətası (m): düzəlişlə azalır
var ucusda: Array[Dictionary] = []
var cagiris := {}

static func trayektoriya(yuks: float, v0: float, y0: float, y1: float, dt := .1) -> Vector3:   ## -> (məsafə, yan, vaxt)
	var p := Vector3(0, y0, 0); var v := Vector3(cos(yuks), sin(yuks), 0) * v0; var t := 0.0
	var tc := 288.15; var son := p
	while t < 120:
		var hava := 1.225 * exp(-p.y / 9100.0); var ses := 20.047 * sqrt(tc - .0065 * p.y)
		var a := Balistika.tecil(v, BC, "G7", hava, ses); var vm := v + a * dt * .5; son = p
		p += vm * dt; v += Balistika.tecil(vm, BC, "G7", hava, ses) * dt; t += dt
		if v.y < 0 and p.y <= y1:
			var f := (son.y - y1) / (son.y - p.y); var q := son.lerp(p, f); return Vector3(q.x, q.z, t - dt * (1.0 - f))
	return Vector3(p.x, p.z, t)

## Verilmiş məsafə üçün lülə bucağı (kəsən üsulu)
static func hell(mesafe: float, y0: float, y1: float) -> float:
	var a := .2; var b := .35; var fa := trayektoriya(a, V0, y0, y1).x - mesafe; var fb := trayektoriya(b, V0, y0, y1).x - mesafe
	for _i in 9:
		if absf(fb - fa) < .01: break
		var c := clampf(b - fb * (b - a) / (fb - fa), .02, .78); a = b; fa = fb; b = c; fb = trayektoriya(b, V0, y0, y1).x - mesafe
		if absf(fb) < .5: break
	return b

func ates_ac(hedef: Vector3, say: int, yayli := 7.0) -> float:
	var kul := Balistika.kulek; Balistika.kulek = Vector3.ZERO
	var d := Vector2(hedef.x - batareya.x, hedef.z - batareya.z); var mes := d.length(); var yon := d / mes; var yan := Vector2(-yon.y, yon.x)
	var bucaq := hell(mes, batareya.y, hedef.y); var ilk := 0.0
	for i in say:
		var r := trayektoriya(bucaq + randfn(0, .00025), V0 + randfn(0, 1.1), batareya.y, hedef.y)
		var q := Vector2(batareya.x, batareya.z) + yon * (r.x + xeta.x) + yan * (xeta.y + mes * randfn(0, .0004))
		var gec := 2.0 + (i / 4) * yayli + randf() * .7
		ucusda.append({t=gec + r.z, p=Vector3(q.x, hedef.y, q.y), fit=false, yon=Vector3(yon.x * .82, -.57, yon.y * .82), v=330.0, cix=gec})
		if i == 0: ilk = gec + r.z
	Balistika.kulek = kul
	return ilk

func duzelis() -> void: xeta *= .2

func _physics_process(dt: float) -> void:
	for i in range(ucusda.size() - 1, -1, -1):
		var m := ucusda[i]; m.t -= dt
		if not m.fit and m.t < 1.6: m.fit = true; Ses.cal("vizilti", m.p + Vector3(0, 25, 0), 6, 45)
		if m.t <= 0:
			ucusda.remove_at(i)
			# son hissə: real düşmə bucağı ilə dünyaya şüa
			var a: Vector3 = m.p - m.yon * 130.0; var h: Dictionary = oyun.xerite.isin(a, m.p + m.yon * 60.0)
			var y0: float = oyun.xerite.y(m.p.x, m.p.z)
			partlat(h.position + h.normal * .15 if h else Vector3(m.p.x, maxf(y0, 0) + .1, m.p.z), TNT, 43.2 - 6.6)

## say: qəlpə sayı (0 = 155 mm üçün polad kütləsindən hesablanır)
func partlat(p: Vector3, tnt: float, polad: float, sayi := 0) -> void:
	oyun.partlayis_oldu(p)
	Ses.partlayis(p, 6.7 * log(tnt / 7.0) / log(10.0) + 7.0)
	_gorunus(p, clampf(pow(tnt, .33), .6, 2.2))
	for k in oyun.canlilar():
		var q: Vector3 = k.merkez(); var r := p.distance_to(q); if r > 160: continue
		var aciq: bool = oyun.xerite.gorunur(p + Vector3(0, .6, 0), q)
		k.dalga(Partlayis.tezyiq(tnt, r) * (1.0 if aciq else .45), p)
	if oyun.kecid: oyun.kecid.dalga(Partlayis.tezyiq(tnt, p.distance_to(oyun.kecid.global_position)))
	oyun.xerite.dagit(p, tnt)
	# Qəlpələr. Gurney sürəti ≈ 1030 m/s. Hər canlıya düşən gözlənilən say N·A/(4πr²)·yan dəstə əmsalı; dəyənlər real qəlpə kimi atılır.
	if polad <= 0: return
	var n := polad * 190.0 if sayi == 0 else float(sayi); var mn := .0015 if sayi == 0 else .00008; var mx := .012 if sayi == 0 else .0004; var uzq := 130.0 if sayi == 0 else 25.0
	for k in oyun.canlilar():
		var q: Vector3 = k.merkez(); var r := maxf(p.distance_to(q), 1.0); if r > uzq: continue
		var goz: float = n * k.sahe() / (4 * PI * r * r) * 1.6
		var say := mini(int(goz) + (1 if randf() < goz - int(goz) else 0), 9)
		for _i in say:
			var hed := q + Vector3(randfn(0, .16), randfn(0, .3) * k.sahe() * 2, randfn(0, .16))
			oyun.gulleler.qelpe(p + Vector3(0, .5, 0), (hed - p - Vector3(0, .5, 0)).normalized() * randf_range(750, 1150), randf_range(mn, mx), null)
	for _i in (34 if sayi == 0 else 12):
		var y := Vector3(randfn(0, 1), absf(randfn(0, .45)), randfn(0, 1)).normalized(); oyun.gulleler.qelpe(p + Vector3(0, .4, 0), y * randf_range(700, 1100), randf_range(mn, mx) * 1.5, null)

func _gorunus(p: Vector3, o: float) -> void:
	var kok := Node3D.new(); add_child(kok); kok.global_position = p
	var isiq := OmniLight3D.new(); isiq.light_color = Color(1, .7, .35); isiq.light_energy = 40; isiq.omni_range = 45 * o; isiq.position.y = 1.5; kok.add_child(isiq)
	create_tween().tween_property(isiq, "light_energy", 0.0, .22)
	for q in [[70, 2.6, Color(.19, .15, .11, .95), 26.0, 38.0, 2.4 * o, 24.0, -5.0], [46, 6.5, Color(.23, .21, .19, .75), 5.0, 11.0, 5.5 * o, 75.0, .5], [26, .28, Color(1, .62, .2, 1), 9.0, 20.0, 2.6 * o, 90.0, 0.0]]:
		var g := GPUParticles3D.new(); g.one_shot = true; g.explosiveness = .97; g.amount = q[0]; g.lifetime = q[1]
		var m := ParticleProcessMaterial.new(); m.direction = Vector3.UP; m.spread = q[6]; m.initial_velocity_min = q[3] * .35 * o; m.initial_velocity_max = q[4] * o * .8; m.damping_min = q[3] * .5; m.damping_max = q[3]
		m.gravity = Vector3(Balistika.kulek.x * .4, q[7], Balistika.kulek.z * .4); m.color = q[2]; m.scale_min = .5; m.scale_max = 1.3; m.angle_max = 180; m.emission_shape = ParticleProcessMaterial.EMISSION_SHAPE_SPHERE; m.emission_sphere_radius = .6
		var gr := Gradient.new(); gr.set_color(0, Color.WHITE); gr.set_color(1, Color(1, 1, 1, 0)); var gt := GradientTexture1D.new(); gt.gradient = gr; m.color_ramp = gt
		var c := Curve.new(); c.add_point(Vector2(0, .35)); c.add_point(Vector2(1, 1)); var ct := CurveTexture.new(); ct.curve = c; m.scale_curve = ct
		g.process_material = m; var qm := QuadMesh.new(); qm.size = Vector2.ONE * q[5]; var sm := StandardMaterial3D.new(); sm.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA; sm.billboard_mode = BaseMaterial3D.BILLBOARD_PARTICLES
		sm.vertex_color_use_as_albedo = true; sm.albedo_texture = load(GulleSistemi.FX + "duman.png"); sm.particles_anim_h_frames = 2; sm.particles_anim_v_frames = 2; m.anim_offset_max = 1.0; m.angle_min = -180; m.angular_velocity_min = -12; m.angular_velocity_max = 12; sm.proximity_fade_enabled = true; sm.proximity_fade_distance = .6; sm.roughness = 1; if q[1] < 1: sm.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
		qm.material = sm; g.draw_pass_1 = qm; kok.add_child(g); g.emitting = true
	var d := Decal.new(); d.texture_albedo = GulleSistemi.duman_teksturu(); d.modulate = Color(.05, .04, .03); d.size = Vector3(7, 3, 7) * o; add_child(d); d.global_position = p
	get_tree().create_timer(8).timeout.connect(kok.queue_free)
