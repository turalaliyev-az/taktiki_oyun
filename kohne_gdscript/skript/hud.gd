class_name Hud
extends Control
var oyun: Node
var mesajlar: Array[Dictionary] = []
var z := 0.0; var komek := true; var kuy_t: NoiseTexture2D
var dope := []; var dope_s := ""

func _init(o: Node) -> void:
	oyun = o; mouse_filter = MOUSE_FILTER_IGNORE
	kuy_t = NoiseTexture2D.new(); kuy_t.width = 256; kuy_t.height = 256; var f := FastNoiseLite.new(); f.noise_type = FastNoiseLite.TYPE_VALUE; f.frequency = .8; kuy_t.noise = f
func _ready() -> void: set_anchors_and_offsets_preset(PRESET_FULL_RECT)
func zerbe(x: float) -> void: z = maxf(z, x)
func mesaj(k: String, m: String) -> void: mesajlar.append({k=k, m=m, t=9.0}); if mesajlar.size() > 6: mesajlar.pop_front()
func _process(d: float) -> void:
	z = maxf(z - d * 1.2, 0)
	for i in range(mesajlar.size() - 1, -1, -1): mesajlar[i].t -= d; if mesajlar[i].t < 0: mesajlar.remove_at(i)
	queue_redraw()

func _y(p: Vector2, s: String, o := 15, c := Color(.92, .94, .90), h := HORIZONTAL_ALIGNMENT_LEFT, w := -1.0) -> void:
	var f := get_theme_default_font(); draw_string_outline(f, p, s, h, w, o, 4, Color(0, 0, 0, .6)); draw_string(f, p, s, h, w, o, c)

func _draw() -> void:
	if oyun.hal != "oyun" or not is_instance_valid(oyun.oyuncu): return
	var o: Oyuncu = oyun.oyuncu; var W := size.x; var H := size.y; var m := size * .5; var b: Beden = o.beden
	if oyun.dron_baxis and oyun.dron: _dron(W, H, m); _mesaj(H); return
	var kam := o.kam; var ppr := H * .5 / tan(deg_to_rad(kam.fov * .5))   # piksel / tan
	var f := o.silah_ferqi(); var nq := m + Vector2(-tan(f.x), -tan(f.y)) * ppr
	if o.S.optik == "optika" and o.nisan_k > .9: _optika(m, H, ppr, o)
	elif o.nisan_k > .75 and o.S.optik == "kolimator": draw_circle(nq, 2.4, Color(1, .12, .08, .95)); draw_circle(nq, 6, Color(1, .1, .05, .18))
	elif o.nisan_k < .3 and not o.dol and o._qk < .2:   # beldən atəş: lülənin baxdığı yer
		var ac := 9.0 + Vector2(o.velocity.x, o.velocity.z).length() * 5.0 + o.tepme.length() * 400.0
		for v in [Vector2.UP, Vector2.DOWN, Vector2.LEFT, Vector2.RIGHT]: draw_line(nq + v * ac, nq + v * (ac + 7), Color(0, 0, 0, .35), 3); draw_line(nq + v * ac, nq + v * (ac + 7), Color(1, 1, 1, .7), 1.4)
	# kompas
	var yaw := fposmod(-rad_to_deg(o.rotation.y), 360); draw_rect(Rect2(m.x - 210, 14, 420, 26), Color(0, 0, 0, .28))
	for d in range(0, 360, 5):
		var a := wrapf(d - yaw, -180, 180); if absf(a) > 38: continue
		var x := m.x + a * 5.4; draw_line(Vector2(x, 33 if d % 15 else 28), Vector2(x, 40), Color(1, 1, 1, .7))
		if d % 15 == 0: _y(Vector2(x - 20, 26), {0: "Şm", 90: "Şrq", 180: "Cn", 270: "Qrb"}.get(d, str(d)), 12, Color.WHITE, HORIZONTAL_ALIGNMENT_CENTER, 40)
	draw_colored_polygon(PackedVector2Array([Vector2(m.x, 41), Vector2(m.x - 5, 49), Vector2(m.x + 5, 49)]), Color(1, .8, .3))
	# silah
	var w: Dictionary = o.slotlar[o.sl]; var az: bool = w.daraq.n <= o.S.daraq / 4; var ap: bool = w.daraq.nov.ends_with("AP")
	_y(Vector2(W - 330, H - 54), "%s  %s  %s" % [o.silah, "avto" if o.avto else "tək", "zirehdeşən" if ap else "adi güllə"], 15, Color(.95, .75, .4) if ap else Color(.8, .82, .78), HORIZONTAL_ALIGNMENT_RIGHT, 310)
	_y(Vector2(W - 330, H - 22), "%d%s / %d" % [w.daraq.n, "+1" if w.lule else "", o.S.daraq], 26, Color(1, .5, .4) if az else Color.WHITE, HORIZONTAL_ALIGNMENT_RIGHT, 310)
	for i in w.ehtiyat.size():   # ehtiyat daraqlar: dolu hissəsi görünür
		var x: float = W - 30 - i * 13; var e: Dictionary = w.ehtiyat[i]; draw_rect(Rect2(x, H - 104, 9, 24), Color(0, 0, 0, .5)); draw_rect(Rect2(x + 1, H - 81 - 22.0 * e.n / o.S.daraq, 7, 22.0 * e.n / o.S.daraq), Color(.95, .7, .35) if e.nov.ends_with("AP") else Color(.8, .85, .8))
	_y(Vector2(W - 330, H - 112), "sıfır %d m   qumbara %d" % [o.sifir, o.qumbara], 14, Color(.85, .78, .5), HORIZONTAL_ALIGNMENT_RIGHT, 310)
	if o.dol: _y(Vector2(0, H * .74), "Daraq dəyişilir", 15, Color(.9, .9, .8), HORIZONTAL_ALIGNMENT_CENTER, W)
	var ys := o.yaxin_silah()
	if ys: _y(Vector2(0, H * .66), "F  %s götür  (%d patron, +%d daraq)" % [ys.ad, ys.daraq.n, ys.ehtiyat.size()], 17, Color(1, .9, .6), HORIZONTAL_ALIGNMENT_CENTER, W)
	_beden(Vector2(62, H - 104), b, o)
	# rabitə
	var _ist: Esger = oyun.yaxin_rol(5, o.global_position); var q := Reb.radio(oyun, o.goz()); _y(Vector2(120, H - 24), "Radio %d%%" % (q * 100), 14, Color(.55, .9, .55) if q > .5 else Color(1, .55, .35)); _y(Vector2(120, H - 46), "Topçu %d  Yük %d  Dron %s" % [oyun.top_qalan, o.yuk_say + (_ist.yuk_say if _ist else 0), "yox" if oyun.dron_say == 0 and not oyun.dron else "var"], 14)
	if o.lazer:
		if o.lazer_m > 0: _y(m + Vector2(30, 40), "%d m\n" % roundi(o.lazer_m), 18, Color(1, .4, .35)); _y(m + Vector2(30, 60), Xerite.koordinat(o.lazer_p), 13, Color(1, .6, .5)); draw_rect(Rect2(m - Vector2(9, 9), Vector2(18, 18)), Color(1, .3, .25, .8), false, 1)
		else: _y(m + Vector2(30, 40), "---- m", 18, Color(1, .4, .35))
	for d in oyun.bizimkiler():
		if d == o or not d.canli(): continue
		var p: Vector3 = d.goz() + Vector3(0, .45, 0); var ms := p.distance_to(o.goz()); if ms < 90 and not kam.is_position_behind(p): var e := kam.unproject_position(p); draw_circle(e, 3, Color(.4, .9, .5, .8)); _y(e + Vector2(-60, -8), d.ad, 11, Color(.6, .95, .65, .85), HORIZONTAL_ALIGNMENT_CENTER, 120)
	if oyun.pelenq_rejim: _pelenq(Vector2(W - 120, 150))
	if oyun.xerite.y(o.global_position.x, o.global_position.z) < -1.2: _y(Vector2(0, H * .3), "Dərin su, sahilə qayıdın", 18, Color(1, .7, .4), HORIZONTAL_ALIGNMENT_CENTER, W)
	_mesaj(H); _deste(o)
	if komek: _komek(W)
	if oyun.meqsed: _y(Vector2(20, 32), oyun.meqsed, 14, Color(.9, .85, .65))
	# qan itkisi və zərbə
	var qan := clampf((4.2 - b.qan) / 1.4, 0, 1); if qan > 0: draw_rect(Rect2(Vector2.ZERO, size), Color(.02, .01, .01, qan * .75))
	if z > 0: draw_rect(Rect2(Vector2.ZERO, size), Color(.35, .02, .0, z * .35))
	if b.huşsuz: draw_rect(Rect2(Vector2.ZERO, size), Color(0, 0, 0, .9)); _y(Vector2(0, m.y), "Huşunuzu itirdiniz", 22, Color(.8, .8, .8), HORIZONTAL_ALIGNMENT_CENTER, W)

func _optika(m: Vector2, H: float, ppr: float, o: Oyuncu) -> void:
	var r := H * .46; var q := Color(0, 0, 0, .95)
	var n := 72; var k := m.length() * 1.2
	for i in n:
		var a := Vector2.from_angle(TAU * i / n); var b := Vector2.from_angle(TAU * (i + 1) / n); draw_colored_polygon(PackedVector2Array([m + a * r, m + b * r, m + b * k, m + a * k]), Color.BLACK)
	draw_arc(m, r, 0, TAU, 96, Color.BLACK, 7, true)
	draw_line(m - Vector2(r, 0), m + Vector2(r, 0), q, 1.2); draw_line(m - Vector2(0, r), m + Vector2(0, r), q, 1.2)
	var mil := ppr * .001; var ad := 1 if mil * 1 > 9 else 5   # 1 mil = 1 m / 1000 m
	for i in range(-60, 61):
		if i == 0 or i % ad or absf(i * mil) > r: continue
		var u := 7.0 if i % 5 == 0 else 3.5; draw_line(m + Vector2(i * mil, -u), m + Vector2(i * mil, u), q, 1.2); draw_line(m + Vector2(-u, i * mil), m + Vector2(u, i * mil), q, 1.2)
		if i % 5 == 0 and mil > 5: _y(m + Vector2(12, i * mil + 5), str(absi(i)), 11, Color(.1, .1, .1))
	draw_circle(m, 1.6, Color(.9, .1, .05))
	# atəş kartı: oyunun öz fizikası ilə hesablanır
	if dope_s != o.silah + w_nov(o): dope_s = o.silah + w_nov(o); var kk := Balistika.kulek; Balistika.kulek = Vector3(5, 0, 0); dope = Balistika.cedvel(w_nov(o), [100, 200, 300, 400, 500, 600, 700, 800, 900, 1000]); Balistika.kulek = kk
	var x := m.x - r - 175; if x < 4: return
	_y(Vector2(x, m.y - 130), "m    düzəliş   külək 5 m/s", 12, Color(.8, .75, .5))
	for i in dope.size():
		var d: Dictionary = dope[i]; var e: float = ((o.S.nh - d.dusme) / d.m - o.sifir_b) * 1000; _y(Vector2(x, m.y - 110 + i * 19), "%d" % d.m, 13); _y(Vector2(x + 48, m.y - 110 + i * 19), "%+.1f mil" % e, 13); _y(Vector2(x + 118, m.y - 110 + i * 19), "%.1f" % (d.yan / d.m * 1000), 13)
	_y(Vector2(x, m.y + 92), "Külək %.0f m/s %s" % [Balistika.kulek.length(), oyun.kulek_adi()], 12, Color(.7, .8, .9))

func w_nov(o: Oyuncu) -> String: return o.slotlar[o.sl].daraq.nov

func _beden(p: Vector2, b: Beden, o: Oyuncu) -> void:
	var r := func(h: Array) -> Color:
		var k := 0.0; for y in b.yaralar: if y.hisse in h: k = maxf(k, .5 if y.sarildi else 1.0)
		return Color(.75, .8, .75, .75) if k == 0 else (Color(.95, .7, .3) if k < 1 else Color(.95, .25, .2))
	draw_circle(p + Vector2(0, -34), 9, r.call(["bas", "boyun"])); draw_rect(Rect2(p + Vector2(-12, -23), Vector2(24, 20)), r.call(["sine"])); draw_rect(Rect2(p + Vector2(-11, -2), Vector2(22, 16)), r.call(["qarin"]))
	for k in [-1, 1]: draw_rect(Rect2(p + Vector2(k * 18 - 3, -22), Vector2(6, 34)), r.call(["bazu", "said"])); draw_rect(Rect2(p + Vector2(k * 6 - 4, 15), Vector2(8, 38)), r.call(["bud", "baldir"]))
	_y(p + Vector2(-42, 74), "Qan %.1f l" % b.qan, 13, Color.WHITE if b.qan > 4 else Color(1, .5, .4))
	var y := b.sarinacaq()
	if y: _y(Vector2(0, size.y * .78), ("Sarınır: " if o.sari_t > 0 else "Qanaxma %.1f l/dəq, H saxlayın: " % b.axin()) + Beden.HISSE_AD[y.hisse], 17, Color(1, .6, .45), HORIZONTAL_ALIGNMENT_CENTER, size.x)
	if o.sari_t > 0: draw_rect(Rect2(size.x * .5 - 90, size.y * .8, 180 * o.sari_t / 3.5, 5), Color(.9, .8, .5))
	if o.yorgun > .3: draw_rect(Rect2(p + Vector2(38, 50), Vector2(4, -80 * o.yorgun)).abs(), Color(.9, .75, .4, .7))

func _pelenq(p: Vector2) -> void:
	draw_circle(p, 82, Color(0, .05, .02, .6)); draw_arc(p, 82, 0, TAU, 48, Color(.4, .9, .5, .8), 2); _y(p + Vector2(-80, -92), "PELENQ", 13, Color(.5, .95, .6))
	var yw := -oyun.oyuncu.rotation.y as float; _y(p + Vector2(sin(-yw), -cos(yw)) * 70 + Vector2(-8, 5), "Şm", 11, Color(.7, .9, .7))
	for x in oyun.olculer:
		var a: float = x.a - yw; var c := Color(1, .5, .3) if x.tip == "maneə" else Color(1, .9, .4); var v := Vector2(sin(a), -cos(a)); draw_line(p + v * 14, p + v * 76, c, 2); _y(p + v * 58 + Vector2(-14, 0), "%03d°" % roundi(fposmod(rad_to_deg(x.a), 360)), 11, c)

func _dron(W: float, H: float, m: Vector2) -> void:
	var d: Dron = oyun.dron; var k := 1.0 - clampf(d.keyf * 1.35, 0, 1); var g := Color(.7, 1, .8)
	if k > .02: draw_texture_rect(kuy_t, Rect2(Vector2(-randf() * 256, -randf() * 256), size + Vector2(300, 300)), true, Color(1, 1, 1, k * .95))
	draw_line(m - Vector2(24, 0), m - Vector2(6, 0), g, 1.5); draw_line(m + Vector2(24, 0), m + Vector2(6, 0), g, 1.5); draw_line(m - Vector2(0, 24), m - Vector2(0, 6), g, 1.5); draw_line(m + Vector2(0, 24), m + Vector2(0, 6), g, 1.5)
	_y(Vector2(24, 40), "DRON   siqnal %d%%   batareya %d:%02d" % [d.keyf * 100, int(d.batareya) / 60, int(d.batareya) % 60], 17, g if d.keyf > .4 else Color(1, .5, .4)); _y(Vector2(24, 64), "hündürlük %d m   operatora %d m" % [d.global_position.y - oyun.xerite.y(d.global_position.x, d.global_position.z), d.global_position.distance_to(oyun.oyuncu.global_position)], 14, g)
	if d.nisan_p != Vector3.INF: _y(m + Vector2(30, 34), Xerite.koordinat(d.nisan_p), 15, g)
	for x in oyun.dusmenler():
		if oyun.kesf.has(x) and oyun.vaxt - oyun.kesf[x].t < .8 and not d.kam.is_position_behind(x.merkez()): var e := d.kam.unproject_position(x.merkez()); draw_rect(Rect2(e - Vector2(11, 15), Vector2(22, 30)), Color(1, .35, .25), false, 1.5)
	_y(Vector2(0, H - 24), "WASD uçuş   Space/Ctrl hündürlük   Təkər zum   T topçu   V geri   G dronu qaytar", 14, g, HORIZONTAL_ALIGNMENT_CENTER, W)

## Dəstə siyahısı: ad, rol, vəziyyət, məsafə
func _deste(o: Oyuncu) -> void:
	var y := 62.0
	for e in oyun.esgerler:
		if e.teref != 0: continue
		var b: Beden = e.beden; var c := Color(.55, .9, .6); var h := {"izle": "arxanızca", "dur": "mövqedə", "get": "irəliləyir"}.get(e.hal, "") as String
		if b.olu: c = Color(.5, .5, .5); h = "həlak olub"
		elif e.hal == "yerde": c = Color(1, .4, .3); h = "yaralı, yerdədir"
		elif b.yaralar.size(): c = Color(1, .75, .35)
		if e.doyuscu() and e.doldur_t > 0: h = "daraq dəyişir"
		elif e.doyuscu() and e.gorur: h = "düşməni görür"
		draw_rect(Rect2(20, y - 15, 268, 40), Color(0, 0, 0, .38)); draw_rect(Rect2(20, y - 15, 4, 40), c)
		_y(Vector2(32, y), e.ad, 14); _y(Vector2(92, y), "%s, %s" % [oyun.ROL[e.vezife].ad if e.vezife >= 0 else "", e.silah], 12, Color(.78, .8, .76)); _y(Vector2(32, y + 17), h, 12, c)
		if not b.olu: _y(Vector2(210, y + 17), "%d m" % e.global_position.distance_to(o.global_position), 12, Color(.75, .78, .75), HORIZONTAL_ALIGNMENT_RIGHT, 70); draw_rect(Rect2(170, y + 12, 52 * clampf((b.qan - 2.5) / 2.5, 0, 1), 3), c)
		y += 44

func _mesaj(H: float) -> void:
	var y := H - 190.0 - mesajlar.size() * 22
	for x in mesajlar: y += 22; _y(Vector2(20, y), x.k + ": " + x.m, 15, Color(.85, .95, .85, clampf(x.t, 0, 1)))

func _komek(W: float) -> void:
	var s := ["WASD hərəkət, Shift qaçış, C çöməl, Z uzan, Q/E əyil", "Sağ düymə: nişan (saxla, və ya bir dəfə bas və qalsın)", "Nişanda: təkər sıfırlama, Shift nəfəsi saxla", "R daraq, X güllə növü (adi / zirehdeşən), B avto / tək", "1 tüfəng, 2 tapança, F yerdən silah və daraq götür", "G qumbara, 4 partlayıcı yük, H yaranı sar", "M xəritə, L lazer məsafəölçən, T topçu, V dron, N pelenq", "Əmrlər: 5 arxamca, 6 dur, 7 ora get, 8 basdır, 9 atəş icazəsi", "F1 bu siyahını gizlət, F11 tam ekran, Esc fasilə"]
	draw_rect(Rect2(W - 470, 60, 455, s.size() * 21 + 16), Color(0, 0, 0, .42)); for i in s.size(): _y(Vector2(W - 458, 82 + i * 21), s[i], 14)
