class_name XeriteEkran
extends Control
## Taktiki xəritə: peyk şəkli, koordinat toru, kəşfiyyat işarələri, pelenq xətləri, hədəf seçimi.
var oyun: Node
var merkez := Vector2(0, 0); var olcek := 1.0      ## piksel / metr
var plan := false
var siçan := Vector2.ZERO
signal secildi(p: Vector2)
var _sur := false; var _yol := 0.0

func _init(o: Node) -> void: oyun = o; clip_contents = true; mouse_filter = Control.MOUSE_FILTER_STOP
func e2d(p: Vector2) -> Vector2: return size * .5 + (p - merkez) * olcek
func d2e(p: Vector2) -> Vector2: return (p - size * .5) / olcek + merkez
func sigdir() -> void: olcek = minf(size.x, size.y) / 1024.0; merkez = Vector2.ZERO

func _gui_input(e: InputEvent) -> void:
	if e is InputEventMouseMotion:
		siçan = e.position
		if _sur: merkez -= e.relative / olcek; _yol += e.relative.length()
	elif e is InputEventMouseButton:
		if e.button_index == MOUSE_BUTTON_LEFT:
			if e.pressed: _sur = true; _yol = 0
			else:
				_sur = false
				if _yol < 6: secildi.emit(d2e(e.position))
		elif e.pressed and e.button_index in [MOUSE_BUTTON_WHEEL_UP, MOUSE_BUTTON_WHEEL_DOWN]:
			var a := d2e(e.position); olcek = clampf(olcek * (1.2 if e.button_index == MOUSE_BUTTON_WHEEL_UP else .833), minf(size.x, size.y) / 1100.0, 8); merkez += a - d2e(e.position)
	merkez = merkez.clamp(Vector2(-512, -512), Vector2(512, 512))

func _process(_d: float) -> void: if is_visible_in_tree(): queue_redraw()

func _yazi(p: Vector2, s: String, c: Color, o := 13) -> void:
	var f := get_theme_default_font(); draw_string_outline(f, p, s, HORIZONTAL_ALIGNMENT_LEFT, -1, o, 4, Color(0, 0, 0, .8)); draw_string(f, p, s, HORIZONTAL_ALIGNMENT_LEFT, -1, o, c)

func _draw() -> void:
	draw_rect(Rect2(Vector2.ZERO, size), Color(.05, .07, .08))
	var a := e2d(Vector2(-512, -512)); var b := e2d(Vector2(512, 512))
	if oyun.xerite.peyk: draw_texture_rect(oyun.xerite.peyk, Rect2(a, b - a), false, Color(.92, .95, .92))
	for i in range(-5, 6):
		var c := Color(0, 0, 0, .38); draw_line(e2d(Vector2(i * 100, -512)), e2d(Vector2(i * 100, 512)), c); draw_line(e2d(Vector2(-512, i * 100)), e2d(Vector2(512, i * 100)), c)
		_yazi(Vector2(e2d(Vector2(i * 100, 0)).x + 3, 14), "%03d" % (420 + i), Color(1, 1, 1, .75), 11); _yazi(Vector2(3, e2d(Vector2(0, i * 100)).y - 3), "%03d" % (680 - i), Color(1, 1, 1, .75), 11)
	for x in oyun.pelenq:
		var q := e2d(x.p); draw_line(q, q + Vector2(sin(x.a), -cos(x.a)) * 900 * olcek, Color(1, .85, .2, clampf(1.0 - (oyun.vaxt - x.t) / 240.0, .15, .8)), 1.5); draw_circle(q, 3, Color(1, .85, .2))
	for k in oyun.kesf.values():
		var q := e2d(Vector2(k.p.x, k.p.z)); var kohne: float = 1.0 if plan else clampf(1.0 - (oyun.vaxt - k.t) / 180.0, .25, 1.0); var c := Color(1, .25, .18, kohne)
		if k.r > 3: draw_arc(q, k.r * olcek, 0, TAU, 40, c, 1.5); draw_circle(q, k.r * olcek, Color(1, .2, .15, .10))
		draw_colored_polygon(PackedVector2Array([q + Vector2(0, -7), q + Vector2(7, 0), q + Vector2(0, 7), q + Vector2(-7, 0)]), c)
		if k.has("ad") and olcek > 1.1: _yazi(q + Vector2(10, 4), k.ad, c, 11)
	if plan:
		for i in oyun.GIRIS.size():
			var g: Dictionary = oyun.GIRIS[i]; var q := e2d(g.p); var s: bool = i == oyun.secim.giris; var c := Color(.35, .75, 1) if s else Color(.75, .85, .95, .75)
			if s:
				var y: PackedVector2Array = oyun.plan_yolu(i)
				for j in y.size() - 1: draw_dashed_line(e2d(y[j]), e2d(y[j + 1]), Color(1, .4, .25) if oyun.yol_aciq.size() > j and oyun.yol_aciq[j] else Color(.4, .85, 1), 3, 9)
			draw_circle(q, 10 if s else 7, c); _yazi(q + Vector2(14, 5), "%d. %s" % [i + 1, g.ad], c, 14)
	else:
		for d in oyun.bizimkiler():
			var q := e2d(Vector2(d.global_position.x, d.global_position.z)); var f := Vector2(-sin(d.rotation.y), -cos(d.rotation.y)); var c := Color(.35, .8, 1) if d == oyun.oyuncu else Color(.4, .9, .5)
			draw_colored_polygon(PackedVector2Array([q + f * 11, q + f.orthogonal() * 6 - f * 6, q - f.orthogonal() * 6 - f * 6]), c)
		if oyun.dron: var q := e2d(Vector2(oyun.dron.global_position.x, oyun.dron.global_position.z)); draw_arc(q, 7, 0, TAU, 12, Color(.5, 1, 1), 2); _yazi(q + Vector2(10, 4), "dron", Color(.5, 1, 1), 12)
	if oyun.isare != Vector3.INF:
		var q := e2d(Vector2(oyun.isare.x, oyun.isare.z)); draw_arc(q, 11, 0, TAU, 24, Color(1, .5, .1), 2)
		for r in 4: var v := Vector2.from_angle(r * PI * .5); draw_line(q + v * 6, q + v * 18, Color(1, .5, .1), 2)
		_yazi(q + Vector2(16, -10), Xerite.koordinat(oyun.isare), Color(1, .7, .3), 14)
	var m := d2e(siçan)
	if absf(m.x) < 512 and absf(m.y) < 512: _yazi(Vector2(44, size.y - 14), "38T KL %s   hündürlük %d m" % [Xerite.koordinat(Vector3(m.x, 0, m.y)), oyun.xerite.y(m.x, m.y)], Color.WHITE, 15)
