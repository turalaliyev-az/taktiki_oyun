class_name Dron
extends Node3D
## Kvadrokopter: külək sürükləyir, batareya bitir, düşmən eşidir və vura bilir, REB rabitəni kəsir.
var oyun: Node
var v := Vector3.ZERO
var kam := Camera3D.new()
var meyl := -.5; var batareya := 480.0; var keyf := 1.0; var itki_t := 0.0
var aktiv := false; var can := 2; var ses := AudioStreamPlayer3D.new(); var tara_t := 0.0; var evde := false
var nisan_p := Vector3.INF
var teref := 0; var hal := ""; var velocity := Vector3.ZERO

func _init(o: Node) -> void:
	oyun = o; add_child(kam); kam.fov = 55; kam.far = 4000; kam.position.y = -.12
	var m := Govde.reng("silah", Color(.055, .058, .06), .45)
	for q in [[Vector3.ZERO, Vector3(.22, .07, .3)], [Vector3.ZERO, Vector3(.6, .02, .03)], [Vector3(0, 0, .1), Vector3(.6, .02, .03)]]:
		var mi := MeshInstance3D.new(); var b := BoxMesh.new(); b.size = q[1]; mi.mesh = b; mi.position = q[0]; mi.material_override = m; add_child(mi)
	var a := Area3D.new(); a.collision_layer = 4; a.collision_mask = 0; a.set_meta("mat", "agac"); a.set_meta("hedef", self); var cs := CollisionShape3D.new(); var s := BoxShape3D.new(); s.size = Vector3(.55, .16, .4); cs.shape = s; a.add_child(cs); add_child(a)
	add_child(ses); ses.unit_size = 5; ses.max_db = 0; ses.volume_db = -8

func canli() -> bool: return can > 0
func merkez() -> Vector3: return global_position
func goz() -> Vector3: return global_position
func sahe() -> float: return .03
func buraxildi() -> void: ses.stream = Ses.s["dron"]; ses.play(); v = Vector3(0, 4, 0)
func vuruldu(_b) -> void: can -= 1; if can <= 0: oyun.mesaj("Dron", "Siqnal kəsildi, aparat vuruldu."); oyun.dron_itdi()

func _unhandled_input(e: InputEvent) -> void:
	if aktiv and e is InputEventMouseMotion and Input.mouse_mode == Input.MOUSE_MODE_CAPTURED:
		rotation.y -= e.relative.x * .002; meyl = clampf(meyl - e.relative.y * .002, -1.55, .3)
	if aktiv and e is InputEventMouseButton and e.pressed and e.button_index in [MOUSE_BUTTON_WHEEL_UP, MOUSE_BUTTON_WHEEL_DOWN]: kam.fov = clampf(kam.fov * (.85 if e.button_index == MOUSE_BUTTON_WHEEL_UP else 1.18), 8, 60)

func _physics_process(dt: float) -> void:
	batareya -= dt; keyf = Reb.dron(oyun, oyun.oyuncu.goz(), global_position) * (1.0 if oyun.xerite.gorunur(oyun.oyuncu.goz() + Vector3(0, .4, 0), global_position) else .75)
	itki_t = itki_t + dt if keyf < .12 else maxf(itki_t - dt * 2, 0)
	if itki_t > 3 and not evde: evde = true; oyun.mesaj("Dron", "Rabitə itdi (maneə). Avtomatik qayıdış."); oyun.dron_rejimi(false)
	if batareya < 40 and not evde: evde = true; oyun.mesaj("Dron", "Batareya azdır, qayıdır.")
	var ist := Vector3.ZERO
	if evde:
		var q: Vector3 = oyun.oyuncu.global_position + Vector3(0, 25, 0) - global_position; ist = q.limit_length(12)
		if Vector2(q.x, q.z).length() < 4: ist = Vector3(0, -5, 0); if global_position.y < oyun.oyuncu.global_position.y + 2.5: oyun.dron_qayitdi(); return
	elif aktiv and keyf > .12:
		var k := func(a: int) -> float: return float(Input.is_physical_key_pressed(a))
		ist = Basis(Vector3.UP, rotation.y) * Vector3(k.call(KEY_D) - k.call(KEY_A), 0, k.call(KEY_S) - k.call(KEY_W)) * 14 + Vector3(0, k.call(KEY_SPACE) - k.call(KEY_CTRL), 0) * 6
	v = v.lerp(ist + Balistika.kulek * .12, clampf(dt * 1.6, 0, 1)); velocity = v
	var yeni := global_position + v * dt; var h: Dictionary = oyun.xerite.isin(global_position, yeni + v.normalized() * .3)
	if h: v = h.normal * 1.5; yeni = global_position + v * dt
	yeni.y = clampf(yeni.y, maxf(oyun.xerite.y(yeni.x, yeni.z), 0) + .5, 220); global_position = yeni; kam.rotation.x = meyl
	tara_t -= dt
	if tara_t <= 0: tara_t = .5; _tara()

func _tara() -> void:
	var a := kam.global_position; var h: Dictionary = oyun.xerite.isin(a, a - kam.global_basis.z * 2500); nisan_p = h.position if h else Vector3.INF
	for d in oyun.dusmenler():
		var m := a.distance_to(d.merkez())
		if d.canli() and m < 45: d.xeber(global_position, 26)   # vızıltını eşidir
		if aktiv and keyf > .3 and m < 260 and kam.is_position_in_frustum(d.merkez()) and oyun.xerite.gorus(a, d.merkez() + Vector3(0, .4, 0)): oyun.kesf_et(d, "dron")
