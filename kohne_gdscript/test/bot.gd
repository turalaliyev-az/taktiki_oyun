extends Node
## Avtomatik sınaqlar:  -- hucum | fizika | foto <qovluq>
var oyun: Node
func _ready() -> void:
	if DisplayServer.get_name() != "headless": get_window().set_flag(Window.FLAG_NO_FOCUS, true); get_window().set_flag(Window.FLAG_MOUSE_PASSTHROUGH, true)   # sınaq istifadəçinin siçanını tutmasın
	var a := OS.get_cmdline_user_args(); process_mode = Node.PROCESS_MODE_ALWAYS
	match a[0]:
		"yoxla": get_tree().quit()
		"hucum": _hucum()
		"gorunus": _gorunus(a[1], a[2])
		"fizika": _fizika()
		"foto": _foto(a[1])
		"oyuncu": _oyuncu()
		"silah": _silah()
		"nisangah": _nisangah()
		"seri": _seri(OS.get_cmdline_user_args()[1])
		"plan": _plan()
		"deste": _deste(a[1])
		"rol": _rol()
		"kino": _kino(a[1])
		"diger": _diger()
		"beyin": _beyin(int(a[1]), a[2])
		"nisan": _nisan()

func gozle(s: float) -> void:
	for i in int(s * 60):
		await get_tree().physics_frame
		if Time.get_ticks_msec() > 85000: print("VAXT BİTDİ"); get_tree().quit()

func _hucum() -> void:
	oyun.secim = {kesf=[0, 2], deste=4, silah=0, giris=int(OS.get_cmdline_user_args()[1])}; await gozle(.2); oyun.basla()
	var o: Oyuncu = oyun.oyuncu; var kec := Time.get_ticks_msec(); var enpis := 0.0
	oyun.ates_icaze = true
	var q := oyun.plan_yolu(oyun.secim.giris) as PackedVector2Array
	for e in oyun.bizimkiler(): if e is Esger: e.hal = "get"; e.emr_yer = oyun.xerite.yerde(q[-1].x + e.sira * 1.5, q[-1].y)
	for s in 110:
		await gozle(1)
		var t := Time.get_ticks_msec(); enpis = maxf(enpis, t - kec); kec = t
		if s == 70: for e in oyun.bizimkiler(): if e is Esger: e.hal = "get"; e.emr_yer = oyun.xerite.yerde(0, -30)
		if s % 30 == 29:
			var h := {}; for e in oyun.dusmenler(): var k: String = "olu" if e.beden.olu else e.hal; h[k] = h.get(k, 0) + 1
			var b := []; for e in oyun.esgerler: if e.teref == 0: b.append("%s:%s(%.0f,%.0f)" % [e.ad, "olu" if e.beden.olu else e.hal, e.global_position.x, e.global_position.z])
			print("%3d s düşmən %s | biz %s | deşmə %d rikoşet %d" % [s + 1, h, b, oyun.gulleler.stat.desme, oyun.gulleler.stat.rikoset])
		if oyun.hal != "oyun": print("BİTDİ: ", oyun.hal); break
	for e in oyun.dusmenler(): if e.beden.olu: print("  ", e.ad, ": ", e.beden.sebeb, " yara=", e.beden.yaralar.size())
	print("ən ağır 1 s simulyasiya: %d ms" % enpis); get_tree().quit()

## Davranış izi: hər əsgərin fazaları (kim nə vaxt nə edir)
func _beyin(g: int, kim: String) -> void:
	oyun.secim = {kesf=[0, 2], deste=4, silah=0, giris=g}; await gozle(.2); oyun.basla(); oyun.ates_icaze = true; var q := oyun.plan_yolu(g) as PackedVector2Array; var iz := {}; var son := {}; var fz := {}
	for e in oyun.bizimkiler(): if e is Esger: e.hal = "get"; e.emr_yer = oyun.xerite.yerde(q[-1].x + e.sira * 1.5, q[-1].y)
	for i in 60 * 45:
		await get_tree().physics_frame
		for e in oyun.esgerler:
			var k: String = e.hal + ":" + e.fe if not e.beden.olu else "olu"; fz[k] = fz.get(k, 0) + 1
			if son.get(e, "") != k: son[e] = k; iz[e] = iz.get(e, "") + " %.1f%s%s(%.0f,%.0f)" % [i / 60.0, k.replace("doyus:", "").replace("get:", ""), "*" if e.gorur else "", e.global_position.x, e.global_position.z]
	for e in iz: if e.teref == (0 if kim == "biz" else 1): print(e.ad, " ", e.silah, " ", e._taktika(), " |", iz[e].right(900))
	var n := 0; for k in fz: n += fz[k]
	var l := fz.keys(); l.sort_custom(func(a, b): return fz[a] > fz[b]); for k in l: print("   %-16s %4.1f%%" % [k, 100.0 * fz[k] / n])
	get_tree().quit()

func _fizika() -> void:
	await gozle(.2)
	print("-- 155 mm: V0=565, 45° maksimal məsafə %.0f m (istinad 14600)" % Topcu.trayektoriya(PI / 4, 565, 0, 0).x)
	var h := Vector3(0, 16, -40); var t0 := Time.get_ticks_usec(); oyun.topcu.ates_ac(h, 40); print("   40 mərmi həlli %.1f ms" % ((Time.get_ticks_usec() - t0) / 1000.0))
	var s := Vector2.ZERO; var n := 0; for m in oyun.topcu.ucusda: s += Vector2(m.p.x - h.x, m.p.z - h.z); n += 1
	s /= n; var d := 0.0; for m in oyun.topcu.ucusda: d += (Vector2(m.p.x - h.x, m.p.z - h.z) - s).length_squared()
	print("   orta xəta %s m, səpələnmə σ %.1f m, ilk uçuş %.1f s" % [s, sqrt(d / n), oyun.topcu.ucusda[0].t]); oyun.topcu.ucusda.clear()
	print("-- Partlayış 7 kq: 5 m %.0f kPa, 10 m %.0f, 30 m %.1f" % [Partlayis.tezyiq(7, 5), Partlayis.tezyiq(7, 10), Partlayis.tezyiq(7, 30)])
	oyun.basla(); await gozle(.1); Balistika.kulek = Vector3.ZERO
	for e in oyun.esgerler: e.set_physics_process(false); e.global_position = Vector3(400 + e.sira * 3, 80, -400)
	# hədəf əsgər divarların arxasında: hansı patron kimi keçir?
	for v in [["kazarma taxta 4 sm", Vector3(28, 17.25, -52), Vector3(28, 16, -64)], ["qərargah kərpic 25 sm", Vector3(-30.2, 17.25, -45), Vector3(-30.2, 16, -57)], ["hasar beton 15 sm", Vector3(20, 17.25, 20), Vector3(20, 16, -4)], ["anbar dəmir 1.5 mm", Vector3(20, 17.25, -6), Vector3(20, 16, -18)], ["açıq", Vector3(-2, 17.25, 40), Vector3(-2, 16, 10)]]:
		for p in ["5.56", "7.62x39", "7.62x51", ".338"]:
			var deydi := 0; var olu := 0; var org := {}
			for i in 8:
				var e := Esger.new(oyun, 1, "h", "AKM"); oyun.add_child(e); e.global_position = v[2]; e.baxis = PI; e.rotation.y = PI; oyun.esgerler.append(e); e.set_physics_process(false); await get_tree().physics_frame; await get_tree().physics_frame
				var a: Vector3 = v[1]; var b: Vector3 = v[2] + Vector3(randfn(0, .07), 1.25 + randfn(0, .12), 0)
				oyun.gulleler.at(a, (b - a).normalized() * Balistika.PATRON[p].v0, p, oyun.oyuncu); await get_tree().physics_frame; await get_tree().physics_frame; await get_tree().physics_frame
				if e.beden.sok > 0: deydi += 1
				if e.beden.olu or e.beden.urek_t > 0: olu += 1
				for y in e.beden.yaralar: for o in y.organ: org[o] = org.get(o, 0) + 1
				oyun.esgerler.erase(e); e.queue_free()
			print("   %-24s %-8s dəymə %2d/8  dərhal ölümcül %2d  %s" % [v[0], p, deydi, olu, org])
	var o: Oyuncu = oyun.oyuncu; o.set_physics_process(true)
	for w in SilahModel.S:
		ver(o, w); dolu(o); o.nisan = true; o._atis_cehdi(true); var mx := 0.0
		for i in 40: await get_tree().physics_frame; mx = maxf(mx, o.tepme.y)
		print("-- Təpmə %-10s impuls %.1f N·s, lülənin qalxması %.2f°" % [w, Balistika.tepme_impulsu(o.S.patron, o.S.qaz), rad_to_deg(mx)])
	var x := oyun.topcu.partlat as Callable; var say0: int = oyun.xerite.parcalar.size(); x.call(Vector3(23, 16.3, -66), 7.0, 36.6); print("-- Kazarmaya birbaşa 155 mm: %d divar parçası dağıldı, dam %s" % [say0 - oyun.xerite.parcalar.size(), "uçdu" if oyun.xerite.binalar["kazarma"].dam.is_empty() else "durur"]); await gozle(1)
	for q in [100, 300, 700, 1200]: print("-- REB %4d m: qərargah radiosu %d%%, dron %d%%" % [q, Reb.radio(oyun, oyun.kecid.global_position + Vector3(q, 0, 0)) * 100, Reb.dron(oyun, oyun.kecid.global_position + Vector3(400, 0, 0), oyun.kecid.global_position + Vector3(q * .5, 40, 0)) * 100])
	get_tree().quit()

## Oyunçuya silah ver (yalnız sınaq üçün)
func ver(o: Oyuncu, w: String) -> void: o.slotlar[0] = Oyuncu.yeni_slot(w); o.sec(0); o.dey_t = 0
func dolu(o: Oyuncu) -> void: var w := o.slotlar[o.sl]; w.lule = o.S.patron; w.daraq = {n=9, nov=o.S.patron}; o.ates_t = 0; o.surgu_t = -1; o.dol = {}; o.tepme = Vector2.ZERO; o.tepme_v = Vector2.ZERO

func _cek(q: String, ad: String) -> void:
	for i in 4: await get_tree().process_frame
	await RenderingServer.frame_post_draw; get_viewport().get_texture().get_image().save_png(q + "/" + ad + ".png")

var yuk := 0
## Hərəkətli yoxlama (--write-movie ilə): atəş və ya düşmənin davranışı
func _kino(ne: String) -> void:
	oyun.secim = {kesf=[0, 2], deste=0, silah=0, giris=0}; await gozle(.3); oyun.basla(); Input.mouse_mode = Input.MOUSE_MODE_VISIBLE; var o: Oyuncu = oyun.oyuncu; oyun.hud.komek = false
	o.global_position = Vector3(-4, 16.1, 14); o.rotation.y = 0
	if ne == "ates":
		for e in oyun.dusmenler(): e.set_physics_process(false)
		o.global_position = Vector3(20, 16.1, 8.5); o.rotation.y = 0; await gozle(.5); print("KADR ", Engine.get_frames_drawn()); o.tetik = true; await gozle(.45); o.tetik = false; await gozle(.5); o.nisan = true; await gozle(.6); print("KADR ", Engine.get_frames_drawn()); o.tetik = true; await gozle(.55); o.tetik = false; await gozle(.6); o.nisan = false
		ver(o, "AKM"); o.global_position = Vector3(-26, 16.1, 12); o.rotation.y = .3; o.meyl = -.32; await gozle(.5); print("KADR ", Engine.get_frames_drawn()); o.tetik = true; await gozle(.5); o.tetik = false; await gozle(.4)
	elif ne == "doyus":   # oyunçunun gözü ilə yaxın döyüş: bot ən yaxın görünən düşmənə nişan alır
		oyun.ates_icaze = true; o.global_position = Vector3(-3, 16.1, 9); o.rotation.y = -.1; ver(o, "M4A1"); var h: Esger = null; var tn := 0.0; var at0 := 0
		for i in 3: var e := Esger.new(oyun, 0, "D%d" % i, "M4A1", i + 1); e.sira = i; e.hal = "izle"; oyun.add_child(e); e.global_position = Vector3(-6 + i * 4, 16.1, 13); oyun.esgerler.append(e)
		for i in int(13 * 60):
			o.beden = Beden.new(); if o.slotlar[0].daraq.n < 2: dolu(o); o.slotlar[0].daraq.n = 28
			if h == null or not h.doyuscu() or not oyun.xerite.gorunur(o.goz(), h.merkez()):
				h = null; var ym := 90.0
				for e in oyun.dusmenler(): var m: float = e.global_position.distance_to(o.global_position); if e.doyuscu() and m < ym and oyun.xerite.gorunur(o.goz(), e.merkez()): ym = m; h = e
			if h:
				tn += 1.0 / 60; var v := h.merkez() - o.goz(); var y := atan2(-v.x, -v.z); var fy := angle_difference(o.rotation.y, y); o.rotation.y += clampf(fy, -.05, .05); o.meyl = lerpf(o.meyl, atan2(v.y, Vector2(v.x, v.z).length()), .12); o.nisan = true; var ms := v.length(); var ust := o.istiqamet().angle_to(v) * ms < .28; o.tetik = o.nisan_k > .95 and (ust or o.tetik) and fmod(tn, .9) < .30
			else: tn = 0; o.tetik = false; o.nisan = false; o.rotation.y += sin(i * .02) * .004; o.meyl = lerpf(o.meyl, 0, .05)
			if i % 60 == 0: print("%d s hədəf=%s %d m dəyən=%d atış=%d" % [i / 60, h.ad if h else "-", h.global_position.distance_to(o.global_position) if h else 0.0, oyun.gulleler.stat.deyen, oyun.gulleler.stat.atis])
			await get_tree().physics_frame
	elif ne == "deste":   # dəstənin hücumu arxadan
		oyun.ates_icaze = true; oyun.hud.visible = false; o.idare = false; var k := Camera3D.new(); oyun.add_child(k); k.fov = 50; k.current = true; o.global_position = Vector3(6, 16.1, 90); var kim := []
		for i in 4: var e := Esger.new(oyun, 0, "D%d" % i, "M4A1", i + 1); e.sira = i; e.hal = "get"; e.vezife = [0, 0, 3, 0][i]; e.emr_yer = Vector3(-2 + i * 2, 16, 6); oyun.add_child(e); e.global_position = oyun.xerite.yerde(-6 + i * 4, 62, .1); oyun.esgerler.append(e); kim.append(e)
		for i in int(16 * 60):
			o.beden = Beden.new(); var c := Vector3.ZERO; for e in kim: c += e.global_position / 4.0
			k.global_position = k.global_position.lerp(c + Vector3(7, 3.0, 9), .04 if i else 1.0); k.look_at(c + Vector3(0, 1, -6))
			if i % 60 == 0: print("%d s " % (i / 60), kim.map(func(e): return "%s:%s(%.0f,%.0f)" % [e.hal, e.fe, e.global_position.x, e.global_position.z]))
			await get_tree().physics_frame
	else:
		var k := Camera3D.new(); oyun.add_child(k); k.fov = 42; k.current = true; oyun.hud.visible = false; o.idare = false
		var e: Esger = oyun.esgerler[int(OS.get_cmdline_user_args()[2])]; o.global_position = Vector3(-4, 16.1, 34); var tt := 0.0
		for i in int(13 * 60):
			o.beden = Beden.new(); tt += 1.0 / 60; var c := e.merkez() - Vector3(0, .1, 0); var f := Vector3(2.6, .5, 3.4) if int(tt / 3.5) % 2 == 0 else Vector3(-3.4, .5, 2.4); k.global_position = k.global_position.lerp(c + f, .08 if i else 1.0); k.look_at(c)
			if i == 120: oyun.ates_sesi(o.goz(), o); e.xeber(o.global_position, 1)
			if i > 200 and i % 50 == 0 and not e.beden.olu: oyun.gulleler.at(o.goz() + Vector3(0, 1.5, 0), (e.merkez() + Vector3(.8, .3, 0) - o.goz() - Vector3(0, 1.5, 0)).normalized() * 850, "5.56", o)
			if i == 540: oyun.gulleler.at(e.merkez() + Vector3(0, -.15, 6), Vector3(0, 0, -800), "5.56", o)
			if i % 30 == 0: print("%.1f s hal=%s:%s durus=%d gorur=%s sürət=%.1f basqi=%.2f daraq=%d yer=%s mvq=%s" % [tt, e.hal, e.fe, e.durus, e.gorur, Vector2(e.velocity.x, e.velocity.z).length(), e.basqi, e.daraq, e.global_position.round(), e.mvq.get("tip", "")])
			await get_tree().physics_frame
	get_tree().quit()

## Rolların real təsiri: tibbçi, rabitəçi, istehkamçı
func _rol() -> void:
	oyun.secim.deste = 4; oyun.rollar.assign([3, 4, 5, 0]); await gozle(.2); oyun.basla(); var o: Oyuncu = oyun.oyuncu; for e in oyun.dusmenler(): e.set_physics_process(false); e.global_position.y = 200
	await gozle(.5); var t: Esger = null; var r: Esger = null; var i: Esger = null; var h: Esger = null
	for e in oyun.esgerler:
		if e.teref == 0: match e.vezife:
			3: t = e
			4: r = e
			5: i = e
			0: h = e
	yoxla("rollar və silahlar", t != null and r != null and i != null and h != null and i.silah == "AKM", "%s %s %s" % [t.silah, i.silah, h.silah])
	h.global_position = oyun.xerite.yerde(o.global_position.x + 14, o.global_position.z + 6, .1); h.hal = "dur"; h.beden.yarala("bud", Vector3(0, .1, -.1), Vector3(0, .1, .1), 900, .0057); h._yixil(); var y: Dictionary = h.beden.sarinacaq(); var ax := h.beden.axin()
	for k in 24: await gozle(.5); if h.beden.sarinacaq().is_empty(): break
	yoxla("tibbçi yaralını tapıb sarıyır", y.size() > 0 and h.beden.sarinacaq().is_empty() and t.global_position.distance_to(h.global_position) < 2.5, "qanaxma %.2f -> %.2f l/dəq" % [ax, h.beden.axin()])
	o.global_position = oyun.xerite.yerde(oyun.kecid.global_position.x - 330, oyun.kecid.global_position.z, .1); r.global_position = oyun.xerite.yerde(o.global_position.x + 3, o.global_position.z, .1); r.hal = "dur"; await gozle(.1); var q1 := Reb.radio(oyun, o.goz()); r.global_position.x -= 60; var q0 := Reb.radio(oyun, o.goz())
	yoxla("rabitəçi yaxında radio güclənir", q1 > q0 + .1, "%d%% -> %d%%" % [q0 * 100, q1 * 100])
	i.set_physics_process(false); o.set_physics_process(false); o.yuk_say = 0; o.global_position = Vector3(20, 16.05, 1.6); o.rotation.y = 0; o.meyl = 0; o.kam.rotation = Vector3.ZERO; i.global_position = Vector3(26, 16.1, 4); await gozle(.2); var n: int = oyun.xerite.parcalar.size(); oyun._yuk_qoy(); o.global_position.z = 30; await gozle(8.6)
	yoxla("istehkamçının yükü hasarı deşir", i.yuk_say == 2 and oyun.xerite.parcalar.size() < n, "qalan yük %d, dağılan parça %d" % [i.yuk_say, n - oyun.xerite.parcalar.size()]); print("SƏHV SAYI: ", sehv); get_tree().quit()

## Plan otağının dəstə bölməsi və əməliyyatda dəstə siyahısı
func _deste(q: String) -> void:
	await gozle(.4); await _cek(q, "d1"); oyun.secim.deste = 3; oyun.plan.goster(true); oyun.plan.yenile(); await gozle(.8); await _cek(q, "d2")
	oyun.plan.deste._klik(4); oyun.plan.deste._dovr(2, 1); oyun.plan.deste._dovr(4, 1); await gozle(.6); await _cek(q, "d3")
	oyun.secim.giris = 1; oyun.basla(); Input.mouse_mode = Input.MOUSE_MODE_VISIBLE; await gozle(1.2); oyun.oyuncu.meyl = -.08; oyun.oyuncu.rotation.y += PI; await gozle(.4); await _cek(q, "d4"); var o: Oyuncu = oyun.oyuncu; oyun.hud.komek = false; for e in oyun.dusmenler(): e.set_physics_process(false)
	o.global_position = Vector3(-4, 16.1, 14); o.rotation.y = -.2; o.meyl = 0; o.nisan = true; await gozle(1); await _cek(q, "d5"); o.nisan = false; o.deyis(1); await gozle(1.2); await _cek(q, "d6"); o.nisan = true; await gozle(.8); await _cek(q, "d7"); get_tree().quit()

func _foto(q: String) -> void:
	yuk = Time.get_ticks_msec(); DisplayServer.window_set_vsync_mode(DisplayServer.VSYNC_DISABLED)
	await gozle(1.5); await _cek(q, "1_plan"); oyun.secim.giris = 1; oyun.basla(); Input.mouse_mode = Input.MOUSE_MODE_VISIBLE; await gozle(2); var o: Oyuncu = oyun.oyuncu; o.meyl = -.10; await gozle(.5); await _cek(q, "2_tepe")
	for e in oyun.dusmenler(): e.set_physics_process(false)
	o.global_position = Vector3(-4, 16.1, 22); o.rotation.y = 0; o.meyl = 0; await gozle(1); o.nisan = true; await gozle(1); await _cek(q, "3_nisan"); o.nisan = false
	var e: Esger = oyun.esgerler[2]; e.global_position = Vector3(-3, 16.05, 14); e.rotation.y = 2.8; e.baxis = 2.8; e.hal = "doyus"; for i in 30: e.govde.poza(0, 0, true, .05)
	o.global_position = Vector3(-4, 16.1, 17.5); o.meyl = -.08; await gozle(.7); await _cek(q, "4_esger")
	oyun.gulleler.at(o.goz() + Vector3(0, -.05, -.5), (e.merkez() + Vector3(0, .15, 0) - o.goz()).normalized() * 900, "7.62x51", o); e.beden._ol("sınaq"); e.set_physics_process(true); await gozle(1.8); o.meyl = -.3; await gozle(.3); await _cek(q, "5_reqdoll")
	o.meyl = 0; o.global_position = Vector3(8, 16.1, -30); o.rotation.y = -.35; await gozle(.5); await _cek(q, "6_baza"); oyun.topcu.partlat(Vector3(23, 16.3, -66), 7, 36); await gozle(.35); await _cek(q, "7_partlayis"); await gozle(5); await _cek(q, "8_dagilma")
	oyun.dron_rejimi(true); oyun.dron.global_position = Vector3(-20, 60, 30); oyun.dron.rotation.y = 0; oyun.dron.meyl = -.8; oyun.kecid.isleyir = false; await gozle(.6); oyun.dron.global_position = Vector3(-10, 62, 20); await gozle(.3); await _cek(q, "9_dron"); oyun.dron_rejimi(false)
	oyun._xerite(true); await gozle(.3); await _cek(q, "10_xerite"); oyun._xerite(false)
	oyun.pelenq_rejim = true; oyun.kecid.isleyir = true; ver(o, "AWM"); o.durus = 2; var hq: Vector3 = oyun.esgerler[0].merkez(); oyun.dron_itdi()
	for i in 400:
		var a := randf() * TAU; var r := randf_range(180, 300); var w: Vector3 = oyun.xerite.yerde(hq.x + cos(a) * r, hq.z + sin(a) * r, .1)
		if w.y > 5 and oyun.xerite.gorunur(w + Vector3(0, .35, 0), hq): o.global_position = w; break
	oyun.hud.komek = false; o.lazer = true; await gozle(1.5); o.rotation.y = atan2(o.global_position.x - hq.x, o.global_position.z - hq.z); o.meyl = atan2(hq.y - o.goz().y, Vector2(hq.x - o.goz().x, hq.z - o.goz().z).length()); o.nisan = true; await gozle(1.6); print("nişan ", o.kam.unproject_position(hq), " meyl ", o.meyl, " kam ", o.kam.rotation, " mənim ", o.goz(), " hədəf ", hq, " tut ", Input.mouse_mode); await _cek(q, "11_snayper"); o.nisan = false
	var n := 0; var t := Time.get_ticks_msec(); while Time.get_ticks_msec() - t < 2000: await get_tree().process_frame; n += 1
	print("FPS (vsync daxil): ", n / 2.0, "  başlanğıc yükləmə bitdi: ", yuk, " ms"); oyun._bitir(true); await gozle(.3); await _cek(q, "12_hesabat"); get_tree().quit()

var sehv := 0
func yoxla(ad: String, ok: bool, elave = "") -> void:
	if not ok: sehv += 1
	print("OK   " if ok else "SƏHV ", ad, "  ", elave)
func bas(k: int, s := 0.0) -> void:
	var e := InputEventKey.new(); e.physical_keycode = k; e.keycode = k; e.pressed = true; Input.parse_input_event(e); await gozle(maxf(s, .05))
	e = e.duplicate(); e.pressed = false; Input.parse_input_event(e); await gozle(.05)
func siç(d: int, s := .05) -> void:
	var e := InputEventMouseButton.new(); e.button_index = d; e.pressed = true; Input.parse_input_event(e); await gozle(s); e = e.duplicate(); e.pressed = false; Input.parse_input_event(e); await gozle(.05)

func _oyuncu() -> void:
	oyun.secim = {kesf=[1, 2], deste=2, silah=0, giris=3}; await gozle(.2); oyun.basla(); var o: Oyuncu = oyun.oyuncu
	for e in oyun.dusmenler(): e.set_physics_process(false)
	await gozle(.5); var p := o.global_position; await bas(KEY_W, 1.5); yoxla("W ilə yeriş", p.distance_to(o.global_position) > 2.0, "%.1f m" % p.distance_to(o.global_position))
	await bas(KEY_Z); await gozle(.8); yoxla("uzanma", o.durus == 2 and o.hund < .5); await bas(KEY_C); await gozle(.8); yoxla("çöməlmə", o.durus == 1 and absf(o.hund - 1.1) < .1); await bas(KEY_C); await gozle(.5)
	await siç(MOUSE_BUTTON_LEFT, .5); var n: int = oyun.gulleler.stat.atis; yoxla("avto salvo 0.5 s", n >= 6 and n <= 8, "%d güllə" % n)
	await bas(KEY_B); await siç(MOUSE_BUTTON_LEFT, .5); yoxla("tək atış", oyun.gulleler.stat.atis == n + 1)
	o.beden.yarala("bud", Vector3(.02, 0, -.08), Vector3(.02, 0, .08), 900, .0057); var a := o.beden.axin(); await bas(KEY_H, 4.0); yoxla("turniket", o.beden.axin() < a * .2, "%.2f -> %.2f l/dəq, orqan %s" % [a, o.beden.axin(), o.beden.yaralar[0].organ]); o.beden = Beden.new()
	for k in [KEY_5, KEY_6, KEY_7, KEY_8]: await bas(k)
	await bas(KEY_5); yoxla("dəstə əmrləri", oyun.bizimkiler()[1].hal == "izle")
	await bas(KEY_M); yoxla("xəritə açılır, idarə dayanır", oyun.xe.visible and not o.idare); oyun.xe.secildi.emit(Vector2(22, -66)); await bas(KEY_M); yoxla("işarə qoyuldu", oyun.isare != Vector3.INF, Xerite.koordinat(oyun.isare))
	await bas(KEY_V, .1); await bas(KEY_SPACE, 1.5); yoxla("dron qalxır", oyun.dron != null and oyun.dron.global_position.y > o.goz().y + 2); await bas(KEY_V); yoxla("oyunçuya qayıdış", o.kam.current and o.idare); await bas(KEY_N); await gozle(3); yoxla("pelenq REB-i tapır", oyun.olculer.size() > 0 and oyun.pelenq.size() > 0)
	oyun.kecid.isleyir = false
	for e in oyun.dusmenler(): e.set_physics_process(true)
	var dd := func() -> int: return oyun.dusmenler().filter(func(e): return e.doyuscu()).size()
	var d0: int = dd.call(); await bas(KEY_T); yoxla("topçu çağırışı", oyun.topcu.ucusda.size() == 6, "%d mərmi yolda" % oyun.topcu.ucusda.size()); await gozle(40); yoxla("155 mm atəşi baza daxilində itki verdi", dd.call() < d0, "döyüşən %d -> %d" % [d0, dd.call()]); oyun.kecid.isleyir = true
	for e in oyun.dusmenler(): e.set_physics_process(false)
	o.global_position = Vector3(-20, 16.1, -81.3); o.rotation.y = PI; o.meyl = 0; await gozle(.3); var w: int = oyun.xerite.parcalar.size(); await bas(KEY_4); o.global_position = Vector3(-20, 16.1, -110); await gozle(9); yoxla("partlayıcı yük hasarı deşir", oyun.xerite.parcalar.size() < w, "%d parça" % (w - oyun.xerite.parcalar.size()))
	o.beden._ol("sınaq"); await gozle(.5); yoxla("komandir həlak olanda idarə keçir", oyun.oyuncu != o and oyun.hal == "oyun" and oyun.oyuncu.kam.current, oyun.oyuncu.ad)
	oyun.kecid.son(); for e in oyun.dusmenler(): if not e.beden.olu: e.set_physics_process(true); e.beden._ol("sınaq")
	await gozle(2); yoxla("qələbə və hesabat", oyun.hal == "bitdi" and oyun.son != null); print("SƏHV SAYI: ", sehv); get_tree().quit()

func _silah() -> void:
	oyun.secim = {kesf=[1, 2], deste=0, silah=0, giris=3}; await gozle(.2); oyun.basla(); var o: Oyuncu = oyun.oyuncu; var n := 0
	for e in oyun.dusmenler(): e.set_physics_process(false)
	await gozle(.5); await siç(MOUSE_BUTTON_LEFT, .3)
	# --- nişan: real siçan hadisələri ilə ---
	var sag := func(d: bool) -> void: var e := InputEventMouseButton.new(); e.button_index = MOUSE_BUTTON_RIGHT; e.pressed = d; Input.parse_input_event(e)
	sag.call(true); await gozle(.8); yoxla("sağ düymə saxlananda nişan alır", o.nisan and o.nisan_k > .99, "nisan_k %.2f, görüş %.1f°" % [o.nisan_k, o.kam.fov]); var sf := o.sifir; await siç(MOUSE_BUTTON_WHEEL_UP); yoxla("nişanda təkər sıfırlama", o.sifir == sf + 100, "%d m" % o.sifir); await siç(MOUSE_BUTTON_WHEEL_DOWN)
	sag.call(false); await gozle(.6); yoxla("buraxanda nişandan çıxır", not o.nisan and o.nisan_k < .01)
	sag.call(true); await gozle(.08); sag.call(false); await gozle(.8); yoxla("qısa basanda nişanda qalır", o.nisan and o.nisan_k > .99); await siç(MOUSE_BUTTON_RIGHT, .08); await gozle(.6); yoxla("təkrar basanda çıxır", not o.nisan)
	# --- daraq, güllə növü, silahlar ---
	var w: Dictionary = o.slotlar[0]; var q0: int = w.daraq.n; await bas(KEY_R); await gozle(.9); yoxla("daraq çıxıb, lülədə bir patron qalıb", w.daraq.n == 0 and w.lule != ""); await gozle(2); yoxla("daraq dəyişdi, yarımçıq daraq saxlandı", w.daraq.n == 30 and w.ehtiyat.size() == 6 and w.ehtiyat.any(func(x): return x.n == q0), "30+1, ehtiyat %d daraq" % w.ehtiyat.size())
	await bas(KEY_X); await gozle(3); yoxla("X zirehdeşən daraq taxır", w.daraq.nov == "5.56 AP" and w.lule == "5.56", "lülədə hələ %s" % w.lule); await siç(MOUSE_BUTTON_LEFT); yoxla("birinci atışdan sonra lüləyə zirehdeşən keçir", w.lule == "5.56 AP")
	w.daraq.n = 0; w.lule = "5.56"; await siç(MOUSE_BUTTON_LEFT); await gozle(.2); yoxla("boşalanda sürgü geridə qalır", w.lule == ""); await siç(MOUSE_BUTTON_LEFT); await gozle(3.2); yoxla("boş silahda atəş düyməsi daraq dəyişir", w.daraq.n == 29 and w.lule != "", "%d+1" % w.daraq.n)
	await bas(KEY_2); await gozle(1); yoxla("2 tapançaya keçir", o.silah == "P38"); n = oyun.gulleler.stat.atis; await siç(MOUSE_BUTTON_LEFT); yoxla("tapança atır", oyun.gulleler.stat.atis == n + 1); await bas(KEY_1); await gozle(1); yoxla("1 tüfəngə qayıdır", o.silah == "M4A1")
	var ys := YerSilah.new("AKM"); ys.ehtiyat = [{n=30, nov="7.62x39"}]; oyun.add_child(ys); ys.global_position = o.global_position - o.global_basis.z * .9 + Vector3(0, .6, 0); await gozle(1); await bas(KEY_F); await gozle(.8); yoxla("F yerdən AKM götürür, M4A1 yerə düşür", o.silah == "AKM" and get_tree().get_nodes_in_group("yer_silah").any(func(x): return x.ad == "M4A1"), "AKM %d+1, ehtiyat %d" % [o.slotlar[0].daraq.n, o.slotlar[0].ehtiyat.size()])
	o.meyl = .2; await bas(KEY_G); await gozle(1); var qb := oyun.get_children().filter(func(x): return x is Qumbara); yoxla("qumbara atıldı", qb.size() == 1 and o.qumbara == 2, "%.0f m uçdu" % (qb[0].global_position.distance_to(o.global_position) if qb else 0.0)); await gozle(4); yoxla("qumbara partladı", oyun.get_children().filter(func(x): return x is Qumbara).is_empty()); o.beden = Beden.new(); o.meyl = 0
	print("SƏHV SAYI: ", sehv); get_tree().quit()

## Nişan alınan nöqtə ilə güllənin düşdüyü nöqtə: sıfırlama fizika ilə uzlaşırmı?
func _nisangah() -> void:
	await gozle(.2); oyun.basla(); await gozle(.1); var o: Oyuncu = oyun.oyuncu; o.set_physics_process(false); o.velocity = Vector3.ZERO; Balistika.kulek = Vector3.ZERO
	for e in oyun.esgerler: e.set_physics_process(false)
	for w in [["M4A1", 100], ["M4A1", 300], ["M110", 500], ["AWM", 300], ["AWM", 600], ["AWM", 900], ["AWM", 1200], ["AKM", 200], ["P38", 50], ["Mosin", 300]]:
		ver(o, w[0]); o.sifirla(w[1]); o.nisan_k = 1.0; o.global_position = Vector3(300, 300, 600); o.rotation = Vector3.ZERO; o.bas.rotation = Vector3.ZERO; o.bas.position = Vector3(0, 1.66, 0); o.kam.rotation = Vector3.ZERO
		var lv := StaticBody3D.new(); var cs := CollisionShape3D.new(); var b := BoxShape3D.new(); b.size = Vector3(20, 20, 1); cs.shape = b; lv.add_child(cs); lv.set_meta("mat", "torpaq"); lv.set_meta("yekpare", true); lv.collision_layer = 1; oyun.add_child(lv); var hz: float = 600.0 - w[1]; lv.global_position = Vector3(300, 301.66, hz - .5)
		await gozle(.1); var n := 10; oyun.gulleler.di = 0
		for i in n: dolu(o); o.sirg = Vector2.ZERO; o.meyl = 0; o.rotation = Vector3.ZERO; o.kam.rotation = Vector3.ZERO; o._atis_cehdi(true)
		await gozle(3.0); var x := []; var y := []; for i in n: var p: Vector3 = oyun.gulleler.desik[i].global_position; x.append(p.x - 300); y.append(p.y - 301.66)
		var my: float = y.reduce(func(a, c): return a + c) / n; var mx: float = x.reduce(func(a, c): return a + c) / n
		yoxla("%-10s %4d m" % w, absf(my) < .0004 * w[1] and absf(mx) < .0004 * w[1], "orta nöqtə %+.1f / %+.1f sm, topluluq %.1f sm" % [mx * 100, my * 100, (y.max() - y.min()) * 100]); lv.queue_free()
	print("SƏHV SAYI: ", sehv); get_tree().quit()

## Avtomatik atəşdə yayılma: atıcı heç nə etmir / 0.2 s gecikmə ilə lüləni geri çəkir. Nişan xəttindən yayınma və sinə hədəfinə (45x60 sm) dəymə faizi.
func _seri(sil: String) -> void:
	await gozle(.2); oyun.basla(); await gozle(.1); var o: Oyuncu = oyun.oyuncu; Balistika.kulek = Vector3.ZERO
	for e in oyun.esgerler: e.queue_free()
	oyun.esgerler.clear()
	for w in [sil]:
		for du in [0, 2]:
			for komp in [false, true]:
				var yol := []; var dey := {10: 0, 25: 0, 50: 0, 100: 0}; var say := 0; var uc := {10: 0, 25: 0, 50: 0, 100: 0}; var ucs := 0; var yy := 0.0
				for tk in 12:
					ver(o, w); o.global_position = Vector3(-3, 16.2, 9); o.velocity = Vector3.ZERO; o.durus = du; o.rotation = Vector3.ZERO; o.meyl = 0; o.yigi = 0; o.nisan = true; o.tetik = false; o.beden = Beden.new(); o.basqi = 0
					for i in 50: o.meyl = 0; o.rotation.y = 0; await get_tree().physics_frame
					var gec := []; var n0: int = o.slotlar[0].daraq.n; var nn := n0; var k := 0
					o.tetik = true
					for i in 90:
						# insan: gözün 0.2 s əvvəl gördüyü yayınmanı düzəldir
						gec.append(Vector2(o.rotation.y, o.meyl)); if komp and gec.size() > 12: var g: Vector2 = gec[gec.size() - 13]; o.meyl -= clampf(g.y * .16, -.012, .012); o.rotation.y -= clampf(g.x * .16, -.012, .012); if g.y > 0: o.yigi = maxf(o.yigi - g.y * .16, 0)
						var d := o.istiqamet(); var ey: float = d.y - o.sifir_b; var ex: float = -d.x; await get_tree().physics_frame
						if o.slotlar[0].daraq.n < nn:
							nn = o.slotlar[0].daraq.n; if yol.size() <= k: yol.append([])
							yol[k].append(Vector2(ex, ey) * 1000); say += 1; if k < 3: ucs += 1
							for m in dey: if absf(ex * m) < .225 and absf(ey * m) < .30: dey[m] += 1; if k < 3: uc[m] += 1
							k += 1; if k >= 10: break
					o.tetik = false; yy += maxf((yol[0][-1] - yol[1][-1]).length(), maxf((yol[1][-1] - yol[2][-1]).length(), (yol[0][-1] - yol[2][-1]).length())) / 12; await gozle(.4)
				var c := ""; for a in yol: var orta: Vector2 = a.reduce(func(x, y): return x + y) / a.size(); c += "%+.0f/%+.0f " % [orta.y, orta.x]
				var f := ""; for m in dey: f += " %dm:%d%%(ilk3 %d%%)" % [m, 100 * dey[m] / maxi(say, 1), 100 * uc[m] / maxi(ucs, 1)]
				print("%-5s %s %s | 3 güllənin yayılması %.1f mrad | %s|%s" % [w, ["ayaq", "", "uzan"][du], "komp" if komp else "yox ", yy, c, f])
	get_tree().quit()

## Yaxşı plan: uzaqdan müşahidə, topçu, snayper, sonra təmizləmə. Missiya udula bilirmi?
func _plan() -> void:
	oyun.secim = {kesf=[1, 2], deste=4, silah=3, giris=1}; await gozle(.2); oyun.basla(); var o: Oyuncu = oyun.oyuncu; o.durus = 2; Esger._cedvel(".338")
	for e in oyun.bizimkiler(): if e is Esger: e.hal = "dur"
	var hdf := [Vector3(22, 16, -66), Vector3(-26, 16, -60), Vector3(-26, 16, -20)]; var hi := 0; var son := -9.0; var hucum := false
	# mövqe: bazanı görən yer
	for i in 600:
		var q := Vector2(randf_range(-330, -200), randf_range(-280, -120)); var w: Vector3 = oyun.xerite.yerde(q.x, q.y, .1); var gg := 0
		for h in hdf: if oyun.xerite.gorunur(w + Vector3(0, .4, 0), h + Vector3(0, 6, 0)): gg += 1
		if gg == 3: o.global_position = w; for e in oyun.bizimkiler(): if e is Esger: e.global_position = oyun.xerite.yerde(w.x + e.sira * 3 - 5, w.z + 4, .1)
		if gg == 3: break
	for s in 560:
		await gozle(.5)
		if oyun.hal != "oyun": break
		o = oyun.oyuncu
		if hi < 3 and oyun.topcu.ucusda.is_empty() and s % 8 == 0 and s > 6: oyun.isare = hdf[hi]; var k: int = oyun.top_qalan; oyun.topcu_cagir(); if oyun.top_qalan < k: hi += 1
		var h: Esger = null
		for e in oyun.dusmenler(): if e.doyuscu() and oyun.xerite.gorunur(o.goz(), e.goz()) and (h == null or e.global_position.distance_to(o.goz()) < h.global_position.distance_to(o.goz())): h = e
		if h and oyun.vaxt - son > 2.5 and s > 20 and not o.beden.huşsuz:
			son = oyun.vaxt; var a := o.goz() + Vector3(0, .1, 0); var q := h.merkez(); var u := Esger.ucus(o.S.patron, a.distance_to(q)); var d := (q + h.velocity * u.y - Vector3(0, u.x, 0) - a).normalized()
			d = (d + Vector3(randfn(0, .0012), randfn(0, .0012), randfn(0, .0012))).normalized(); oyun.gulleler.at(a + d * .6, d * Balistika.PATRON[o.S.patron].v0, o.S.patron, o); oyun.ates_sesi(a, o)
		if o.beden.sarinacaq(): o.beden.sari(o.beden.sarinacaq())
		var qalan: int = oyun.dusmenler().filter(func(e): return e.doyuscu()).size()
		if not hucum and hi >= 3 and oyun.topcu.ucusda.is_empty() and s > 170: hucum = true; print("HÜCUM %d s, düşmən qalıb %d" % [s / 2, qalan]); for e in oyun.bizimkiler(): if e is Esger and e.doyuscu(): e.hal = "get"; e.emr_yer = oyun.xerite.yerde(-36.5 + e.sira * 2, -84)
		if hucum and s % 90 == 89: o.global_position = oyun.xerite.yerde(-40, -90, .1); var hh: Array = oyun.dusmenler().filter(func(e): return e.doyuscu()); for e in oyun.bizimkiler(): if e is Esger and e.doyuscu() and hh.size(): e.hal = "get"; e.emr_yer = hh[e.sira % hh.size()].global_position
		if hucum and s % 90 == 60 and oyun.kecid.isleyir: oyun.kecid.son()
		if s % 80 == 79: print("%3d s: düşmən %d, biz %d, topçu qalıb %d" % [(s + 1) / 2, qalan, oyun.bizimkiler().filter(func(e): return e.canli() and not e.beden.huşsuz).size(), oyun.top_qalan])
	print("NƏTİCƏ: ", oyun.hal, "  ", oyun.son.get_child(0).text.replace("\n", " | ") if oyun.son else ""); get_tree().quit()

func _diger() -> void:
	var pis := []
	for ad in Ses.s:
		var d: PackedByteArray = Ses.s[ad].data; var e := 0.0; var pk := 0; for i in range(0, d.size(), 2): var x := d.decode_s16(i); e += float(x) * x; pk = maxi(pk, absi(x))
		var rms := sqrt(e / (d.size() / 2)); if pk < 20000 or rms < 150 or rms > 26000: pis.append("%s pik %d rms %d" % [ad, pk, rms])
	yoxla("%d səs sintez olunub, səviyyələri normaldır" % Ses.s.size(), pis.is_empty(), str(pis))
	oyun.secim.deste = 0; await gozle(.2); oyun.basla(); var o: Oyuncu = oyun.oyuncu; for e in oyun.esgerler: e.set_physics_process(false)
	var en := 0.0
	for du in 3:
		for i in 12:
			var x := randf_range(-300, 300); var z := randf_range(-400, 200); if Vector2(x, z).distance_to(Xerite.BAZA) < 85: continue
			o.durus = du; o.velocity = Vector3.ZERO; o.global_position = oyun.xerite.yerde(x, z, .15); await gozle(.7); var p := o.global_position; await gozle(.8); en = maxf(en, p.distance_to(o.global_position))
	yoxla("yamacda dayananda sürüşmür", en < .05, "ən çox %.2f m" % en); print("SƏHV SAYI: ", sehv); get_tree().quit()

func _nisan() -> void:
	await gozle(.2); oyun.basla(); var o: Oyuncu = oyun.oyuncu; for e in oyun.dusmenler(): e.set_physics_process(false)
	await gozle(1); var e := InputEventMouseButton.new(); e.button_index = MOUSE_BUTTON_RIGHT; e.pressed = true; Input.parse_input_event(e); await gozle(1.0); print("basılı: nisan=", o.nisan, " k=", o.nisan_k, " fov=", o.kam.fov, " tut=", Input.mouse_mode)
	var m := InputEventMouseMotion.new(); m.relative = Vector2(100, 0); var r0 := o.rotation.y; Input.parse_input_event(m); await gozle(.1); print("siçan 100 px: ", rad_to_deg(o.rotation.y - r0), " dərəcə")
	e = e.duplicate(); e.pressed = false; Input.parse_input_event(e); await gozle(.6); print("buraxıldı: k=", o.nisan_k); get_tree().quit()

## Görünüş vərəqləri: qol (birinci şəxs), esger (duruşlar), olum (reqdoll)
var kadr: Array[Image] = []
func _al(e := .5) -> void:
	for i in 2: await get_tree().process_frame
	await RenderingServer.frame_post_draw; var im := get_viewport().get_texture().get_image(); im.resize(int(im.get_width() * e), int(im.get_height() * e), Image.INTERPOLATE_LANCZOS); kadr.append(im)
func _vereq(q: String, sutun: int) -> void:
	var w := kadr[0].get_width(); var h := kadr[0].get_height(); var o := Image.create(w * sutun, h * int(ceil(float(kadr.size()) / sutun)), false, kadr[0].get_format())
	for i in kadr.size(): o.blit_rect(kadr[i], Rect2i(0, 0, w, h), Vector2i((i % sutun) * w, (i / sutun) * h))
	o.save_png(q); kadr.clear()
func _gorunus(q: String, ne: String) -> void:
	oyun.secim = {kesf=[0, 2], deste=0, silah=0, giris=0}; await gozle(.3); oyun.basla(); Input.mouse_mode = Input.MOUSE_MODE_VISIBLE; var o: Oyuncu = oyun.oyuncu; oyun.hud.komek = false
	for e in oyun.dusmenler(): e.set_physics_process(false)
	o.global_position = Vector3(-4, 16.1, 22); o.rotation.y = 0; await gozle(1)
	if ne == "qol":
		o.global_position = Vector3(-4, 16.1, 14); oyun.hud.visible = true
		var dl := func(us: Array, bos: bool) -> void:   # daraq dəyişmənin verilmiş anlarını çək
			var w: Dictionary = o.slotlar[o.sl]; w.daraq.n = 0 if bos else 2; if bos: w.lule = ""
			o.dol = {}; o.doldur(); o.set_physics_process(false); var son := 0.0
			for u in us:
				o.dol.u = u - .001; for i in 25: o._mp = o._mp.lerp(o._mp, 1); o._model(.03, 0, false)
				await _al(.42); son = u
			o.dol = {}; w.daraq.n = o.S.daraq; w.lule = o.S.patron; o.set_physics_process(true); await gozle(.3)
		await _al(.42); o.nisan = true; await gozle(.8); await _al(.42); o.nisan = false; await gozle(.4); await dl.call([.14, .30, .72, .86], false); await dl.call([.84], true)
		for w in ["AKM", "AWM", "M110"]:
			ver(o, w); await gozle(.5); await _al(.42); if w == "AKM": o.nisan = true; await gozle(.8); await _al(.42); o.nisan = false; await gozle(.4)
			if w != "M110": await dl.call([.25], false); await dl.call([.84], true)
			if w == "AWM": o._atis_cehdi(true); await gozle(.72); await _al(.42); await gozle(1.2)
		o.deyis(1); await gozle(1.2); await _al(.42); o.nisan = true; await gozle(.7); await _al(.42); o.nisan = false; await gozle(.3); await dl.call([.45], false); await _vereq(q + "/qol.png", 4)
	elif ne == "esger":
		var k := Camera3D.new(); oyun.add_child(k); k.fov = 40; k.current = true; o.idare = false; o.visible = false; oyun.hud.visible = false; o.global_position = Vector3(-4, 16.1, 60)
		var hal := [["M4A1", 0, 0.0, true, 0.0], ["M4A1", 0, 0.0, false, 0.0], ["AKM", 1, 0.0, true, .1], ["AKM", 2, 0.0, true, 0.0], ["M4A1", 0, 1.4, false, 0.0], ["AKM", 0, 3.4, true, 0.0], ["M4A1", 0, 5.6, false, 0.0], ["Mosin", 0, 0.0, true, -.3], ["AKM", 1, 1.4, true, 0.0], ["M4A1", 9, 0.0, false, 0.0], ["AKM", 8, 0.0, true, 0.0], ["M110", 2, .6, true, 0.0]]
		for h in hal:
			var e := Esger.new(oyun, 0 if h[0] in ["M4A1", "M110"] else 1, "x", h[0]); oyun.add_child(e); e.set_physics_process(false); e.global_position = Vector3(-4, 16.0, 22); var g := e.govde; g.durus = h[1] if h[1] < 8 else (1.0 if h[1] == 9 else 0.0); e.velocity = Vector3(0, 0, -h[2]); if h[1] == 9: g.teslim = true
			if h[1] == 8: g.doldur_u = .3
			for i in 45: g.poza(h[2], h[4], h[3], .03)
			var c := Vector3(-4, 16.0 + (.95 if g.durus < .5 else (.65 if g.durus < 1.5 else .3)), 22); k.global_position = c + Vector3(-2.2, .35, -2.3); k.look_at(c); await _al(.42); k.global_position = c + Vector3(2.6, .25, .9); k.look_at(c); await _al(.42); e.queue_free()
		await _vereq(q + "/esger.png", 6)
	elif ne == "olum":
		var k := Camera3D.new(); oyun.add_child(k); k.fov = 45; k.current = true; o.idare = false; oyun.hud.visible = false; o.global_position = Vector3(-4, 16.1, 60)
		for j in 3:
			var e := Esger.new(oyun, 1, "x", "AKM"); oyun.add_child(e); oyun.esgerler.append(e); e.global_position = Vector3(-4, 16.05, 20); e.set_physics_process(false); for i in 30: e.govde.poza(0, 0, true, .03)
			await gozle(.2); k.global_position = Vector3(-6.4, 17.2, 17.0); k.look_at(Vector3(-4, 16.5, 20)); e.beden._ol("sınaq"); e.velocity = Vector3(0, 0, [-2.5, 0, 1][j]); e.set_physics_process(true); e._oldu(Vector3([0, 6, -5][j], 0, [6, 0, 4][j]), ["sine", "bas", "bud1"][j], e.merkez())
			for x in [.15, .3, .5, 1.8]: await gozle(x); await _al(.42)
			var gv := e.govde; var dz := []; for a in ["-1", "1"]: var u: Basis = gv.cisim["bud" + a].global_basis; var b: Basis = gv.cisim["baldir" + a].global_basis; dz.append(snappedf(rad_to_deg(u.y.signed_angle_to(b.y, u.x)), 1)); u = gv.cisim["bazu" + a].global_basis; b = gv.cisim["said" + a].global_basis; dz.append(snappedf(rad_to_deg(u.y.signed_angle_to(b.y, u.x)), 1))
			print("diz/dirsək bucaqları: ", dz); e.global_position.y -= 0; e.visible = false
		await _vereq(q + "/olum.png", 4)
	elif ne == "muhit":
		DisplayServer.window_set_vsync_mode(DisplayServer.VSYNC_DISABLED); oyun.hud.visible = false; var gg := []
		for v in [[Vector3(30, 0, 60), .15, -.25], [Vector3(-9.5, 0, -14), -2.2, -.12], [Vector3(24, 0, -14), .2, -.12], [Vector3(-190, 0, -150), -1.6, -.12], [Vector3(-4, 0, 14), 0.0, .02], [Vector3(10, 0, -30), .9, -.03], [Vector3(26, 0, 262), 1.2, -.06], [Vector3(-150, 0, -215), 2.6, -.05], [Vector3(-4, 0, -12), -.75, -.08], [Vector3(200, 0, -170), 1.0, -.05]]:
			o.global_position = oyun.xerite.yerde(v[0].x, v[0].z, .1); o.rotation.y = v[1]; o.meyl = v[2]; await gozle(.6); await _al()
			var t := Time.get_ticks_usec(); for i in 90: await get_tree().process_frame
			gg.append(roundi(90e6 / (Time.get_ticks_usec() - t)))
		print("FPS 1600x900: ", gg, "  çəkilən üçbucaq %d, çağırış %d, VRAM %d MB" % [RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_PRIMITIVES_IN_FRAME), RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_DRAW_CALLS_IN_FRAME), RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_VIDEO_MEM_USED) / 1048576]); await _vereq(q + "/muhit.png", 2)
	get_tree().quit()
