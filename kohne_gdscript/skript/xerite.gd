class_name Xerite
extends Node3D
## 1 km² sahil ərazisi, düşmən bazası, yol tapma şəbəkəsi və dağıla bilən divarlar.

const YARIM := 512.0
const ADD := 4.0
const SAY := 257
const BAZA := Vector2(0, -40)
const BAZA_Y := 16.0
## Yol şəbəkəsi: baza ətrafı 0.5 m xanalar
const SX := -76.0
const SZ := -108.0
const SEN := 304
const SUZ := 272
const XANA := .5

var h := PackedFloat32Array()
var kuy := FastNoiseLite.new()
var astar := AStarGrid2D.new()
var parcalar: Array[Dictionary] = []   ## dağıla bilən parçalar {b, merkez, hedd, dam_qrupu}
var binalar := {}                      ## qrup -> {divar, dagilan, dam}
var materiallar := {}
var peyk: Texture2D
var agaclar: Array[Vector2] = []; var qayalar: Array[Vector3] = []
var duman_muhit: Environment
var xer_t: ImageTexture; var kuy_t: Texture2D; var mese_k := FastNoiseLite.new(); var muhit: Muhit; var gunes: DirectionalLight3D; var kiseler: Array = []; var son_parca: StaticBody3D
var rng := RandomNumberGenerator.new()

func qur() -> void:
	rng.seed = 20261231
	kuy.seed = 77
	kuy.frequency = .006
	kuy.fractal_octaves = 4
	mese_k.seed = 5; mese_k.frequency = .012; muhit = Muhit.new(); add_child(muhit); kuy_t = _kuy_sekli()
	_materiallar()
	_yer(); _ufuq()
	_su()
	_isiq()
	astar.region = Rect2i(0, 0, SEN, SUZ)
	astar.cell_size = Vector2(XANA, XANA)
	astar.diagonal_mode = AStarGrid2D.DIAGONAL_MODE_ONLY_IF_NO_OBSTACLES
	astar.update()
	_baza()
	_agaclar()
	_ot()

# ---------- yer ----------
func _hund_hesabla(x: float, z: float) -> float:
	var y := 14.0 + kuy.get_noise_2d(x, z) * 20.0 + kuy.get_noise_2d(x * 5.0 + 900, z * 5.0) * 2.2
	y += 44.0 * exp(-Vector2(x + 285, z + 215).length_squared() / 20000.0)
	y += 30.0 * exp(-Vector2(x - 320, z + 110).length_squared() / 16000.0)
	y += 34.0 * exp(-Vector2(x - 40, z + 440).length_squared() / 26000.0)
	y = maxf(y, 3.0)
	y = lerpf(BAZA_Y, y, smoothstep(76.0, 150.0, Vector2(x, z).distance_to(BAZA)))
	return lerpf(y, -7.0, smoothstep(215.0, 400.0, z + kuy.get_noise_2d(x * 1.5, 40) * 40.0))

func y(x: float, z: float) -> float:
	var fx := clampf((x + YARIM) / ADD, 0, SAY - 1.001)
	var fz := clampf((z + YARIM) / ADD, 0, SAY - 1.001)
	var i := int(fx); var j := int(fz)
	var u := fx - i; var w := fz - j
	var a := h[j * SAY + i]; var b := h[j * SAY + i + 1]
	var c := h[(j + 1) * SAY + i]; var d := h[(j + 1) * SAY + i + 1]
	if u + w <= 1.0: return a + (b - a) * u + (c - a) * w
	return d + (c - d) * (1.0 - u) + (b - d) * (1.0 - w)

func yerde(x: float, z: float, ust := 0.0) -> Vector3:
	return Vector3(x, y(x, z) + ust, z)

func _yer() -> void:
	h.resize(SAY * SAY)
	for j in SAY: for i in SAY:
		h[j * SAY + i] = _hund_hesabla(i * ADD - YARIM, j * ADD - YARIM)
	var im := Image.create(SAY, SAY, false, Image.FORMAT_RGF)
	for j in SAY: for i in SAY: im.set_pixel(i, j, Color(h[j * SAY + i], mese_k.get_noise_2d(i * ADD - YARIM, j * ADD - YARIM), 0))
	xer_t = ImageTexture.create_from_image(im)
	var v := PackedVector3Array(); var n := PackedVector3Array(); var ix := PackedInt32Array()
	v.resize(SAY * SAY); n.resize(SAY * SAY)
	for j in SAY: for i in SAY:
		var k := j * SAY + i
		v[k] = Vector3(i * ADD - YARIM, h[k], j * ADD - YARIM)
		var l := h[j * SAY + maxi(i - 1, 0)]; var r := h[j * SAY + mini(i + 1, SAY - 1)]
		var u := h[maxi(j - 1, 0) * SAY + i]; var d := h[mini(j + 1, SAY - 1) * SAY + i]
		n[k] = Vector3(l - r, 2.0 * ADD, u - d).normalized()
		if i < SAY - 1 and j < SAY - 1:
			ix.append_array([k, k + 1, k + SAY, k + 1, k + SAY + 1, k + SAY])
	var arr := []; arr.resize(Mesh.ARRAY_MAX)
	arr[Mesh.ARRAY_VERTEX] = v; arr[Mesh.ARRAY_NORMAL] = n; arr[Mesh.ARRAY_INDEX] = ix
	var m := ArrayMesh.new(); m.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, arr)
	var sb := StaticBody3D.new(); sb.set_meta("mat", "torpaq"); sb.collision_layer = 1; sb.collision_mask = 0
	var cs := CollisionShape3D.new(); cs.shape = m.create_trimesh_shape(); sb.add_child(cs)
	var mi := MeshInstance3D.new(); mi.mesh = m; mi.material_override = _yer_materiali(); sb.add_child(mi)
	add_child(sb)

## Şeyderlərin dərhal işlədə bildiyi küy (NoiseTexture2D ayrıca axında hazırlanır, burada gözləmək lazımdır)
func _kuy_sekli() -> ImageTexture:
	var f := FastNoiseLite.new(); f.frequency = .012; f.fractal_octaves = 5; f.seed = 3; var im := f.get_seamless_image(512, 512); im.generate_mipmaps(); return ImageTexture.create_from_image(im)

func _kuy_teksturu(tezlik: float, normal := false, gucu := 6.0) -> NoiseTexture2D:
	var t := NoiseTexture2D.new(); t.width = 512; t.height = 512; t.seamless = true; t.generate_mipmaps = true
	var f := FastNoiseLite.new(); f.frequency = tezlik; f.fractal_octaves = 5; t.noise = f
	t.as_normal_map = normal; t.bump_strength = gucu
	return t

func _yer_materiali(uzaq := false) -> ShaderMaterial:
	var p := {xer=xer_t, kuy=kuy_t, uzaq=uzaq}
	for q in [["ot", "grass_path_2"], ["me", "forrest_ground_01"], ["to", "dirt_floor"], ["qu", "coast_sand_01"], ["qa", "cliff_side"], ["yo", "gravel_road"]]: p[q[0] + "_d"] = Muhit.sek(q[1] + "_diff.jpg"); p[q[0] + "_n"] = Muhit.sek(q[1] + "_nor.jpg")
	return Muhit.seyder("yer", p)

func _su() -> void:
	var mi := MeshInstance3D.new(); var p := PlaneMesh.new(); p.size = Vector2(9000, 4600); mi.mesh = p; mi.position = Vector3(0, 0, 2500)
	mi.material_override = Muhit.seyder("su", {nm=_kuy_teksturu(.02, true, 12), kuy=kuy_t}); add_child(mi)

## Uzaq üfüq: xəritədən kənarda 3.5 km-ə qədər dağlar (yalnız görünüş)
func _ufuq() -> void:
	var v := PackedVector3Array(); var n := PackedVector3Array(); var ix := PackedInt32Array(); var N := 121; var A := 60.0; var y0 := PackedFloat32Array(); y0.resize(N * N)
	for j in N: for i in N:
		var x := (i - 60) * A; var z := (j - 60) * A; var r := maxf(absf(x), absf(z)); var yy := _hund_hesabla(x, z) if z < 460 else -9.0
		yy += smoothstep(560.0, 2600.0, r) * (1.0 - smoothstep(-100.0, 260.0, z)) * (70.0 + 210.0 * maxf(0, kuy.get_noise_2d(x * .28 + 400, z * .28) + .25)); y0[j * N + i] = yy - (2.5 if r < 560 else 0.0)
	for j in N: for i in N:
		v.append(Vector3((i - 60) * A, y0[j * N + i], (j - 60) * A)); n.append(Vector3(y0[j * N + maxi(i - 1, 0)] - y0[j * N + mini(i + 1, N - 1)], 2 * A, y0[maxi(j - 1, 0) * N + i] - y0[mini(j + 1, N - 1) * N + i]).normalized())
		if i < N - 1 and j < N - 1 and not (absf((i - 59.5) * A) < 480 and absf((j - 59.5) * A) < 480): var k := j * N + i; ix.append_array([k, k + 1, k + N, k + 1, k + N + 1, k + N])
	var arr := []; arr.resize(Mesh.ARRAY_MAX); arr[Mesh.ARRAY_VERTEX] = v; arr[Mesh.ARRAY_NORMAL] = n; arr[Mesh.ARRAY_INDEX] = ix; var m := ArrayMesh.new(); m.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, arr)
	var mi := MeshInstance3D.new(); mi.mesh = m; mi.material_override = _yer_materiali(true); mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; add_child(mi)

const GIRIS_P: Array[Vector2] = [Vector2(30, 292), Vector2(-262, -205), Vector2(285, -75), Vector2(20, -335)]   ## başlanğıc nöqtələri (esas.gd GIRIS): ətrafında ağac olmur
const GUNES := Vector3(-.374, .745, .552)   ## göy şəklindəki günəşin istiqaməti (hündürlük 48°)
func _isiq() -> void:
	var g := DirectionalLight3D.new(); g.basis = Basis.looking_at(-GUNES.normalized()); gunes = g
	g.light_color = Color(1.0, .94, .85); g.light_energy = 2.7; g.shadow_enabled = true; g.light_angular_distance = .5
	g.directional_shadow_max_distance = 230; g.directional_shadow_split_1 = .06; g.directional_shadow_split_2 = .18; g.directional_shadow_split_3 = .45; g.directional_shadow_blend_splits = true; g.shadow_bias = .03; g.shadow_normal_bias = 1.2; g.light_cull_mask = 0xFFFFF & ~2   # 2-ci qat (birinci şəxsin silahı) öz işığını alır: oyuncu.gd
	add_child(g)
	var e := Environment.new(); var sm := PanoramaSkyMaterial.new(); sm.panorama = load("res://model/sema.exr"); sm.energy_multiplier = 1.0
	var sky := Sky.new(); sky.sky_material = sm; sky.radiance_size = Sky.RADIANCE_SIZE_256; e.background_mode = Environment.BG_SKY; e.sky = sky
	e.ambient_light_source = Environment.AMBIENT_SOURCE_SKY; e.ambient_light_energy = 1.0; e.reflected_light_source = Environment.REFLECTION_SOURCE_SKY
	e.tonemap_mode = Environment.TONE_MAPPER_AGX; e.tonemap_exposure = 1.0; e.tonemap_agx_contrast = 1.35
	e.ssao_enabled = true; e.ssao_radius = 1.6; e.ssao_intensity = 2.6; e.ssao_light_affect = .12; e.ssil_enabled = true; e.ssil_radius = 4.0; e.ssil_intensity = .8
	e.glow_enabled = true; e.glow_intensity = .30; e.glow_bloom = .02; e.glow_hdr_threshold = 1.3
	e.fog_enabled = true; e.fog_light_color = Color(.50, .58, .70); e.fog_light_energy = 1.0; e.fog_density = .00055; e.fog_aerial_perspective = .55; e.fog_sky_affect = 0.0; e.fog_sun_scatter = .12
	e.adjustment_enabled = true; e.adjustment_contrast = 1.04; e.adjustment_saturation = 1.06
	var we := WorldEnvironment.new(); we.environment = e; add_child(we)
	duman_muhit = e

# ---------- tikinti ----------
func _materiallar() -> void:
	var M := materiallar
	M["beton"] = Muhit.pbr("concrete_wall_004", 3.0, Color(.92, .92, .90)); M["beton2"] = Muhit.pbr("concrete_wall_006", 3.0, Color(.80, .80, .78)); M["kerpic"] = Muhit.pbr("brick_wall_006", 2.4); M["agac"] = Muhit.pbr("old_planks_02", 2.2, Color(.95, .90, .84))
	M["polad"] = Muhit.pbr("green_metal_rust", 2.0, Color(.80, .86, .78), .6); M["anbar"] = Muhit.pbr("corrugated_iron_02", 2.4, Color(.86, .88, .86), .7); M["konteyner"] = Muhit.pbr("container_side", 2.6, Color(.55, .62, .52), .3); M["polad2"] = Muhit.pbr("container_side", 2.6, Color(.72, .30, .22), .3)
	M["qum"] = Muhit.pbr("hessian_230", .55, Color(.98, .90, .74), 0, 1.4); M["dam"] = Muhit.pbr("worn_corrugated_iron", 2.6, Color(.80, .80, .78), .6); M["doseme"] = Muhit.pbr("concrete_floor_02", 2.6); M["beton3"] = Muhit.pbr("concrete_floor_02", 2.0, Color(.78, .78, .76))
	var by := Muhit.pbr("green_metal_rust", 2.6, Color(.50, .56, .40), .15); by.uv1_world_triplanar = false; M["boya"] = by; var bz := Muhit.pbr("hessian_230", 1.1, Color(.40, .42, .28), 0, .9); bz.uv1_world_triplanar = false; M["brezent"] = bz
	var st := StandardMaterial3D.new(); st.albedo_color = Color(.03, .04, .045); st.roughness = .06; st.metallic = .5; M["suse_t"] = st
	var q := StandardMaterial3D.new(); q.albedo_color = Color(.035, .036, .038); q.roughness = .72; M["qara"] = q
	var tx := StandardMaterial3D.new(); tx.albedo_color = Color(.11, .105, .085); tx.roughness = .6; tx.metallic = .2; M["cerceve"] = tx
	var gm := StandardMaterial3D.new(); gm.albedo_color = Color(.21, .165, .125); gm.albedo_texture = _kuy_teksturu(.03); gm.normal_enabled = true; gm.normal_texture = _kuy_teksturu(.05, true, 14); gm.roughness = .95; gm.uv1_scale = Vector3(3, 8, 1); M["govde"] = gm
	var sm := StandardMaterial3D.new(); sm.albedo_color = Color(.50, .62, .62, .22); sm.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA; sm.roughness = .04; sm.metallic = .4; M["suse"] = sm

## Fiziki qutu. mat: güllə üçün material, gor: görünüş. hedd: dağılma təzyiqi (kPa), 0 = dağılmaz.
func qutu(c: Vector3, s: Vector3, mat: String, gor := "", hedd := 0.0, qrup := "", mane := true) -> StaticBody3D:
	var b := StaticBody3D.new(); b.collision_layer = 1; b.collision_mask = 0; b.set_meta("mat", mat); b.position = c
	var cs := CollisionShape3D.new(); var bs := BoxShape3D.new(); bs.size = s; cs.shape = bs; b.add_child(cs)
	var mi := MeshInstance3D.new(); var bm := BoxMesh.new(); bm.size = s; mi.mesh = bm; mi.material_override = materiallar[gor if gor else mat]; b.add_child(mi)
	add_child(b); son_parca = b
	if hedd > 0.0:
		parcalar.append({b=b, hedd=hedd, qrup=qrup, olcu=s, mat=mat})
		if qrup:
			if not binalar.has(qrup): binalar[qrup] = {say=0, dagilan=0, dam=[]}
			binalar[qrup].say += 1
	var alt := c.y - s.y * .5 - BAZA_Y
	if mane and alt < 1.5 and alt + s.y > .45: _xana(c, s, true)
	return b

func _xana(c: Vector3, s: Vector3, dolu: bool) -> void:
	var r := .28
	var i0 := int(ceil((c.x - s.x * .5 - r - SX) / XANA - .5)); var i1 := int(floor((c.x + s.x * .5 + r - SX) / XANA - .5))
	var j0 := int(ceil((c.z - s.z * .5 - r - SZ) / XANA - .5)); var j1 := int(floor((c.z + s.z * .5 + r - SZ) / XANA - .5))
	for i in range(maxi(i0, 0), mini(i1, SEN - 1) + 1): for j in range(maxi(j0, 0), mini(j1, SUZ - 1) + 1):
		astar.set_point_solid(Vector2i(i, j), dolu)

## Oxa paralel divar. ox: "x" və ya "z"; bosluq: [[başlanğıc, en, alt, üst, şüşə?]]
func divar(p: Vector3, uz: float, hun: float, qal: float, ox: String, mat: String, bosluq: Array, hedd: float, qrup: String, gor := "") -> void:
	var yarat := func(a: float, b: float, alt: float, ust: float) -> void:
		if b - a < .02 or ust - alt < .02: return
		var hisse := maxi(1, roundi((b - a) / 3.5))
		for i in hisse:
			var x0 := a + (b - a) * i / hisse; var x1 := a + (b - a) * (i + 1) / hisse
			var c := p + (Vector3((x0 + x1) * .5, 0, 0) if ox == "x" else Vector3(0, 0, (x0 + x1) * .5)) + Vector3(0, (alt + ust) * .5, 0)
			qutu(c, Vector3(x1 - x0, ust - alt, qal) if ox == "x" else Vector3(qal, ust - alt, x1 - x0), mat, gor, hedd, qrup)
	var x := 0.0
	for o in bosluq:
		yarat.call(x, o[0], 0.0, hun)
		var alt: float = o[2]; yarat.call(o[0], o[0] + o[1], 0.0, o[2])
		if alt > 0 and son_parca and mat != "polad": _cerceve(son_parca, o[1], o[2], o[3], qal, ox, mat)
		yarat.call(o[0], o[0] + o[1], o[3], hun)
		if o.size() > 4:
			var c := p + (Vector3(o[0] + o[1] * .5, 0, 0) if ox == "x" else Vector3(0, 0, o[0] + o[1] * .5)) + Vector3(0, (o[2] + o[3]) * .5, 0)
			qutu(c, Vector3(o[1], o[3] - o[2], .005) if ox == "x" else Vector3(.005, o[3] - o[2], o[1]), "suse", "suse", 4.0)
		x = o[0] + o[1]
	yarat.call(x, uz, 0.0, hun)

func _gor(v: Node3D, c: Vector3, s: Vector3, mat: String) -> MeshInstance3D:   ## yalnız görünüş
	var mi := MeshInstance3D.new(); var bm := BoxMesh.new(); bm.size = s; mi.mesh = bm; mi.material_override = materiallar[mat]; mi.position = c; v.add_child(mi); return mi
## Pəncərə çərçivəsi və altlığı, divar parçasına bağlıdır (onunla birlikdə dağılır)
func _cerceve(p: StaticBody3D, en: float, alt: float, ust: float, qal: float, ox: String, mat: String) -> void:
	var y0 := alt - alt * .5; var hh := ust - alt; var X := func(a: float, y_: float, b: float) -> Vector3: return Vector3(a, y_, b) if ox == "x" else Vector3(b, y_, a)
	var m := "agac" if mat == "agac" else "cerceve"
	for k in [-1, 1]: _gor(p, X.call(k * (en * .5 - .025), y0 + hh * .5, 0), X.call(.05, hh, minf(qal + .02, .09)), m)
	for k in [.025, hh - .025]: _gor(p, X.call(0, y0 + k, 0), X.call(en, .05, minf(qal + .02, .09)), m)
	_gor(p, X.call(0, y0 + hh * .5, 0), X.call(.035, hh, .05), m); _gor(p, X.call(0, y0 - .02, 0), X.call(en + .14, .05, qal + .12), "beton3" if mat != "agac" else "agac")

func bina(ad: String, x: float, z: float, en: float, der: float, hun: float, qal: float, mat: String, hedd: float, b: Dictionary, dam_mat := "beton", dam_qal := .16, gor := "") -> void:
	var p := Vector3(x, BAZA_Y, z)
	divar(p, en, hun, qal, "x", mat, b.get("n", []), hedd, ad, gor)
	divar(p + Vector3(0, 0, der), en, hun, qal, "x", mat, b.get("s", []), hedd, ad, gor)
	divar(p, der, hun, qal, "z", mat, b.get("w", []), hedd, ad, gor)
	divar(p + Vector3(en, 0, 0), der, hun, qal, "z", mat, b.get("e", []), hedd, ad, gor)
	_gor(self, p + Vector3(en * .5, .012, der * .5), Vector3(en, .03, der), "doseme" if mat != "agac" else "agac")
	if mat == "agac":   # taxta kazarma: künc dirəkləri və iki yamaclı dam
		for i in [0, 1]: for j in [0, 1]: _gor(self, p + Vector3(en * i, hun * .5, der * j), Vector3(.14, hun, .14), "agac")
	var d := qutu(p + Vector3(en * .5, hun + dam_qal * .5, der * .5), Vector3(en + .6, dam_qal, der + .6), dam_mat, "dam", 0.0, "", false)
	binalar[ad].dam.append(d)

func konteyner(x: float, z: float, ox: String, gor: String) -> void:
	var L := 6.06; var W := 2.44; var H := 2.59; var t := .002
	var p := Vector3(x, BAZA_Y, z); var bx := ox == "x"
	var s := func(a: float, b: float) -> Vector3: return Vector3(a, 0, b) if bx else Vector3(b, 0, a)
	for k in [-1, 1]:
		qutu(p + s.call(0, k * W * .5) + Vector3(0, H * .5, 0), s.call(L, t) + Vector3(0, H, 0), "polad", gor)
		qutu(p + s.call(k * L * .5, 0) + Vector3(0, H * .5, 0), s.call(t, W) + Vector3(0, H, 0), "polad", gor)
	qutu(p + Vector3(0, H, 0), s.call(L, W) + Vector3(0, t, 0), "polad", gor, 0, "", false)
	_xana(p + Vector3(0, 1, 0), s.call(L, W) + Vector3(0, 2, 0), true)
	var n := 22
	for i in n: for k in [-1, 1]:
		var mi := MeshInstance3D.new(); var bm := BoxMesh.new(); bm.size = s.call(.10, .03) + Vector3(0, H - .2, 0); mi.mesh = bm; mi.material_override = materiallar[gor]
		mi.position = p + s.call(-L * .5 + L * (i + .5) / n, k * (W * .5 + .012)) + Vector3(0, H * .5, 0); add_child(mi)

func qum_kisesi(x: float, z: float, uz: float, ox: String, sira := 5) -> void:
	for j in sira:
		var y0 := BAZA_Y + .10 + j * .19
		qutu(Vector3(x, y0, z), Vector3(uz - (j % 2) * .12, .19, .42) if ox == "x" else Vector3(.42, .19, uz - (j % 2) * .12), "qum", "qum")
		(get_child(-1).get_child(1) as Node3D).visible = false; var nk := roundi(uz / .60)
		for i in nk + 1 - j % 2:
			var a := (i - nk * .5 + (j % 2) * .5) * uz / (nk + .3); for k in [-1, 1]: kiseler.append(Transform3D(Basis(Vector3.UP, (0.0 if ox == "x" else PI * .5) + rng.randf_range(-.07, .07)) * Basis.from_scale(Vector3(1, rng.randf_range(.95, 1.1), 1)), Vector3(x, y0 + .005, z) + (Vector3(a, 0, k * .11) if ox == "x" else Vector3(k * .11, 0, a))))

func _model(ad: String, p: Vector3, yaw: float, b := 1.0) -> MeshInstance3D:
	var mi := MeshInstance3D.new(); mi.mesh = Muhit.modelden(ad); mi.transform = Transform3D(Basis(Vector3.UP, yaw).scaled(Vector3.ONE * b), p); add_child(mi); return mi

## Əşya: real model + ölçüsünə uyğun fiziki qutu
func esya(ad: String, x: float, z: float, yaw: float, mat: String, ust := 0.0, b := 1.0) -> void:
	var mi := _model(ad, Vector3(x, BAZA_Y + ust, z), yaw, b); var ab := mi.mesh.get_aabb(); var sb := StaticBody3D.new(); sb.collision_layer = 1; sb.collision_mask = 0; sb.set_meta("mat", mat); var cs := CollisionShape3D.new(); var bs := BoxShape3D.new(); bs.size = ab.size * b; cs.shape = bs; sb.add_child(cs); add_child(sb)
	sb.transform = Transform3D(Basis(Vector3.UP, yaw), mi.transform * ab.get_center()); if ust == 0 and ab.size.y * b > .4: var s := (Basis(Vector3.UP, yaw) * (ab.size * b)).abs(); _xana(Vector3(x, 0, z), Vector3(maxf(s.x, .5), 1, maxf(s.z, .5)), true)

func maşın(x: float, z: float, don: float) -> void:
	# 6x6 yük maşını: kabina və bort nazik polad, mühərrik və şassi qalındır (arxasında gizlənmək olar), brezent yalnız görüşü bağlayır
	var bx := don == 0.0; var p := Vector3(x, BAZA_Y, z); var t := .0012
	var s := func(a: float, y0: float, b: float) -> Vector3: return Vector3(a, y0, b) if bx else Vector3(b, y0, a)
	var n: Node3D = Govde.SilahModel_sehne("res://model/esya/masin.glb").instantiate(); add_child(n); n.position = p; n.rotation.y = PI * .5 if bx else 0.0
	for m in n.find_children("*", "MeshInstance3D", true, false):
		for i in m.mesh.get_surface_count():
			var a: String = m.mesh.surface_get_material(i).resource_name.get_slice(".", 0); var k: Material = {"boya": materiallar.boya, "suse": materiallar.suse_t, "teker": materiallar.qara, "sasi": materiallar.qara, "brezent": materiallar.brezent}.get(a)
			if k: m.set_surface_override_material(i, k)
	var q := func(c: Vector3, o: Vector3, mat: String, mane := true) -> void: var b := qutu(p + c, o, mat, "", 0, "", mane); b.get_child(1).visible = false
	q.call(s.call(-2.5, 1.0, 0), s.call(1.0, .60, .85), "polad"); q.call(s.call(.2, .83, 0), s.call(6.6, .20, .95), "polad")
	for k in [-1, 1]:
		q.call(s.call(-2.25, 1.55, k * 1.2), s.call(2.4, 1.7, t), "polad"); q.call(s.call(1.45, 1.5, k * 1.21), s.call(4.7, .62, t), "polad")
		for w in [-2.52, 1.65, 3.05]: q.call(s.call(w, .61, k * 1.01), s.call(1.05, 1.1, .02), "polad")   # təkər diski
	for w in [-3.42, -1.05]: q.call(s.call(w, 1.5, 0), s.call(t, 1.6, 2.4), "polad")
	q.call(s.call(-2.2, 2.79, 0), s.call(1.8, t, 2.4), "polad", false); q.call(s.call(1.45, 1.18, 0), s.call(4.7, .05, 2.4), "agac")
	for w in [-.9, 3.8]: q.call(s.call(w, 1.5, 0), s.call(t, .62, 2.4), "polad")
	var br := BoxShape3D.new(); br.size = s.call(4.6, 1.1, 2.3); _govde_cisim(p + s.call(1.45, 2.35, 0), br, "agac", 16)

func qulle(x: float, z: float) -> void:
	var p := Vector3(x, BAZA_Y, z)
	for i in [-1, 1]: for j in [-1, 1]: qutu(p + Vector3(i * 1.1, 2.25, j * 1.1), Vector3(.16, 4.5, .16), "agac")
	qutu(p + Vector3(0, 4.5, 0), Vector3(2.7, .08, 2.7), "agac", "", 0, "", false)
	for q in [[0, -1.3, 1], [0, 1.3, 1], [-1.3, 0, 0], [1.3, 0, 0]]:
		qutu(p + Vector3(q[0], 5.05, q[1]), Vector3(2.7, 1.0, .04) if q[2] else Vector3(.04, 1.0, 2.7), "agac", "", 0, "", false)
	for i in [-1, 1]: for j in [-1, 1]: qutu(p + Vector3(i * 1.25, 6.0, j * 1.25), Vector3(.08, 1.4, .08), "agac", "", 0, "", false)
	qutu(p + Vector3(0, 6.75, 0), Vector3(3.2, .05, 3.2), "polad", "dam", 0, "", false)
	# çarpaz dayaqlar, döşəmə tirləri, məhəccər taxtaları və nərdivan
	var t := []
	for k in 4:
		var a := Basis(Vector3.UP, k * PI * .5); for y0 in [.15, 2.25]: for s in [-1, 1]: t.append([a * Vector3(-1.1 * s, y0, 1.15), a * Vector3(1.1 * s, y0 + 2.05, 1.15), .075])
		t.append([a * Vector3(-1.2, 2.25, 1.12), a * Vector3(1.2, 2.25, 1.12), .10]); t.append([a * Vector3(-1.45, 4.40, 1.12), a * Vector3(1.45, 4.40, 1.12), .13]); t.append([a * Vector3(-1.38, 5.58, 1.32), a * Vector3(1.38, 5.58, 1.32), .09])
		for i in 9: t.append([a * Vector3(-1.2 + i * .30, 4.5, 1.335), a * Vector3(-1.2 + i * .30, 5.56, 1.335), .035])
		t.append([a * Vector3(-1.6, 6.70, 1.45), a * Vector3(1.6, 6.70, 1.45), .08])
	for s in [-.24, .24]: t.append([Vector3(1.95, 0, s), Vector3(1.42, 5.5, s), .06])
	for i in 15: var y0 := .3 + i * .34; t.append([Vector3(1.95 - .53 * y0 / 5.5, y0, -.24), Vector3(1.95 - .53 * y0 / 5.5, y0, .24), .04])
	var mi := MeshInstance3D.new(); mi.mesh = Muhit.tirler(t); mi.position = p; mi.material_override = materiallar.agac; add_child(mi)
	for i in 14: _gor(self, p + Vector3(-1.5 + i * .23, 6.79, 0), Vector3(.10, .035, 3.2), "polad")

func _baza() -> void:
	var Y := BAZA_Y; var q := "hasar"
	divar(Vector3(-50, Y, 0), 100, 2.4, .15, "x", "beton", [[46, 8, 0, 2.4]], 180, q)
	divar(Vector3(-50, Y, -80), 100, 2.4, .15, "x", "beton", [[14, 3, 0, 2.4]], 180, q)
	divar(Vector3(-50, Y, -80), 80, 2.4, .15, "z", "beton", [], 180, q)
	divar(Vector3(50, Y, -80), 80, 2.4, .15, "z", "beton", [[30, 6, 0, 2.4]], 180, q)
	for d in parcalar:   # hasar: dirək, üst daş və tikanlı məftil
		var X: bool = d.olcu.x > d.olcu.z; var L: float = maxf(d.olcu.x, d.olcu.z); var o := func(a: float, y_: float, b: float) -> Vector3: return Vector3(a, y_, b) if X else Vector3(b, y_, a)
		_gor(d.b, o.call(0, 1.23, 0), o.call(L, .08, .24), "beton3"); _gor(d.b, o.call(L * .5 - .10, 0, 0), o.call(.22, 2.42, .27), "beton3"); _gor(d.b, o.call(0, -1.05, 0), o.call(L, .32, .21), "beton3")
		for k in 3: _gor(d.b, o.call(0, 1.40 + k * .13, 0), o.call(L, .006, .006), "qara")
		_gor(d.b, o.call(L * .5 - .10, 1.45, 0), o.call(.03, .46, .03), "qara")
	# Qərargah: 25 sm kərpic
	bina("qərargah", -34, -66, 16, 11, 3.2, .25, "kerpic", 75, {s=[[2, 1.4, 1.0, 2.2, 1], [7, 1.6, 0, 2.2], [12, 1.4, 1.0, 2.2, 1]], n=[[4, 1.4, 1.0, 2.2, 1], [11, 1.4, 1.0, 2.2, 1]], e=[[4.5, 1.5, 0, 2.2]], w=[[4, 1.4, 1.0, 2.2, 1]]})
	divar(Vector3(-24, Y, -66), 11, 3.2, .12, "z", "kerpic", [[6, 1.5, 0, 2.2]], 60, "qərargah")
	# Kazarma: 4 sm taxta
	bina("kazarma", 14, -70, 18, 8, 2.8, .04, "agac", 25, {s=[[2, 1.2, .9, 2.0, 1], [6, 1.5, 0, 2.1], [10.5, 1.2, .9, 2.0, 1], [14.5, 1.2, .9, 2.0, 1]], n=[[3, 1.2, .9, 2.0, 1], [9, 1.2, .9, 2.0, 1]], w=[[3, 1.5, 0, 2.1]]}, "agac", .05)
	# Anbar: 1.5 mm dəmir
	bina("anbar", 16, -28, 15, 12, 4.4, .0015, "polad", 30, {w=[[4, 4, 0, 3.4]], n=[[10, 1.6, 0, 2.2]]}, "polad", .0015, "anbar")
	# Bunker: 40 sm beton (REB postu)
	bina("bunker", -38, -26, 8, 7, 2.6, .40, "beton", 600, {e=[[2.5, 1.5, 0, 2.1]], n=[[3, 1.6, 1.2, 1.55]], s=[[3, 1.6, 1.2, 1.55]]}, "beton", .5, "beton2")
	konteyner(-6, -52, "x", "konteyner"); konteyner(1, -52.0, "x", "polad2"); konteyner(-14, -14, "z", "polad2"); konteyner(38, -52, "z", "konteyner")
	maşın(3, -20, 0.0); maşın(-20, -42, 1.0); maşın(40, -10, 1.0)
	qum_kisesi(-7, -5, 4, "x"); qum_kisesi(8, -5, 4, "x"); qum_kisesi(42, -47, 4, "z"); qum_kisesi(-8, -34, 5, "x"); qum_kisesi(10, -44, 4, "z"); qum_kisesi(-28, -76, 4, "x")
	qulle(-45, -5); qulle(45, -75)
	# əşyalar: çəlləklər, hərbi qutular, kanistrlər, beton maneələr
	for a in [[24, -20, .1], [25.5, -20.3, .3], [24.2, -21.6, 1.5], [21, -24.5, .4], [-3, -66, .2], [-1.4, -66.8, 1.2], [6, -36, .7], [-37.5, -61, 0.05]]:
		esya("qutu_taxta", a[0], a[1], a[2], "agac"); esya("qutu_taxta", a[0] + .05, a[1] + .02, a[2] + .12, "agac", .465)
	for a in [[24.6, -18.8, .4], [22.4, -20.5, 1.3], [-30.6, -57.8, .1], [17, -64, .2], [-34.5, -24.8, 1.57]]: esya("qutu_herbi", a[0], a[1], a[2], "agac"); esya("patron_qutusu", a[0] + .15, a[1], a[2] + .5, "polad", .30)
	for a in [[28.6, -17.4], [29.25, -17.5], [28.9, -18.1], [-17.4, -36], [-16.8, -36.4], [12, -30], [12.6, -29.6], [45, -30], [45.6, -30.3], [-46, -60], [-45.4, -60.4]]: esya("celek", a[0], a[1], a[0] * 1.7, "polad")
	for a in [[27.9, -17.0, .3], [27.6, -17.3, 1.1], [-18, -35.6, .5], [2, -23.2, .2], [2.5, -23.3, .9]]: esya("kanistr", a[0], a[1], a[2], "polad")
	for a in [[-9.5, 4.5, .15], [-7.8, 4.8, .15], [6.5, 6.0, -.2], [8.2, 5.7, -.15], [55.5, -51, 1.5], [55.8, -43, 1.6]]: esya("beton_mane", a[0], a[1], a[2], "beton")
	esya("radio", -35.8, -20.5, 2.6, "polad", .74); qutu(Vector3(-35.8, Y + .70, -20.5), Vector3(1.4, .05, .7), "agac", "agac", 0, "", false)

# ---------- bitki ----------
func _govde_cisim(p: Vector3, forma: Shape3D, mat: String, qat := 1) -> StaticBody3D:
	var sb := StaticBody3D.new(); sb.collision_layer = qat; sb.collision_mask = 0; sb.set_meta("mat", mat); sb.position = p; var cs := CollisionShape3D.new(); cs.shape = forma; sb.add_child(cs); add_child(sb); return sb

## Minlərlə ağac üçün: 32 m-lik kvadratda bir cisim, içində çoxlu forma (düyün sayı az qalır)
var _hc := {}; var _hf := []
func _sekil(nov: String, p: Vector3, forma: int, b: float) -> void:
	if _hf.is_empty():
		var a := CylinderShape3D.new(); a.radius = .16; a.height = 7; var c := CylinderShape3D.new(); c.radius = 1.45; c.height = 6; var d := SphereShape3D.new(); d.radius = .55; _hf = [a, c, d]
	var k := "%s%d_%d" % [nov, floori(p.x / 32), floori(p.z / 32)]
	if not _hc.has(k): var sb := StaticBody3D.new(); sb.collision_layer = 1 if nov == "g" else 16; sb.collision_mask = 0; sb.set_meta("mat", "agac"); add_child(sb); _hc[k] = sb
	PhysicsServer3D.body_add_shape(_hc[k].get_rid(), _hf[forma].get_rid(), Transform3D(Basis.from_scale(Vector3(b, b if forma else 1.0, b)), p))

func _agaclar() -> void:
	var trs := [[], [], []]; var kol := [[], [], []]; var qiji := [[], []]; var das := {}; var cehd := 0; var say := 0; var f := mese_k
	while say < 4200 and cehd < 60000:
		cehd += 1
		var x := rng.randf_range(-505, 505); var z := rng.randf_range(-505, 260); var yy := y(x, z)
		if yy < 4.5 or Vector2(x, z).distance_to(BAZA) < 98 or f.get_noise_2d(x, z) < rng.randf_range(.0, .30) or absf(x) < 7 and z > 0 or GIRIS_P.any(func(q: Vector2) -> bool: return q.distance_to(Vector2(x, z)) < 18): continue
		var b := rng.randf_range(.75, 1.5); say += 1; trs[say % 3].append(Transform3D(Basis(Vector3.UP, rng.randf() * TAU).scaled(Vector3(b, b * rng.randf_range(.92, 1.2), b)), Vector3(x, yy - .12, z))); agaclar.append(Vector2(x, z))
		_sekil("g", Vector3(x, yy + 3, z), 0, b); _sekil("y", Vector3(x, yy + 4.5 * b, z), 1, b)   # yarpaq örtüyü (qat 16) görüşü bağlayır, gülləni yox
		if rng.randf() < .55: var a := rng.randf() * TAU; var m := rng.randf_range(1.2, 4.0); var q := Vector2(x + cos(a) * m, z + sin(a) * m); qiji[rng.randi() % 2].append(Transform3D(Basis(Vector3.UP, a).scaled(Vector3.ONE * rng.randf_range(1.0, 1.9)), yerde(q.x, q.y, -.02)))
	for i in 1500:
		var x := rng.randf_range(-505, 505); var z := rng.randf_range(-505, 250); var yy := y(x, z); var mm := f.get_noise_2d(x, z)
		if yy < 4.8 or Vector2(x, z).distance_to(BAZA) < 84 or mm < rng.randf_range(-.45, .25) or absf(x) < 8 and z > 0: continue
		var b := rng.randf_range(.7, 1.35); kol[i % 3].append(Transform3D(Basis(Vector3.UP, rng.randf() * TAU).scaled(Vector3.ONE * b), Vector3(x, yy - .05, z)))
		_sekil("y", Vector3(x, yy + .75 * b, z), 2, b)
	print("ağac: ", say) if OS.get_cmdline_user_args().size() else null
	var ol := [[1, 9.2, 2.35], [2, 7.6, 2.0], [3, 10.6, 2.5]]
	for i in 3: muhit.sep(muhit, Muhit.kuknar(ol[i][0], ol[i][1], ol[i][2]), [], trs[i], 64, 110); muhit.sep(muhit, Muhit.kuknar(ol[i][0], ol[i][1], ol[i][2], true), [], trs[i], 64, 0.0, true, 110)
	for n in muhit.get_children(): if n is MultiMeshInstance3D and n.material_override == null: n.multimesh.mesh.surface_set_material(0, materiallar["govde"]); n.multimesh.mesh.surface_set_material(1, _yarpaq(n.multimesh.mesh))
	var km := Muhit.seyder("yarpaq", {sek=Muhit.sek("kol_d.png"), kes=.4, reng=Vector3(.85, 1.02, .62)}); var qm := Muhit.seyder("yarpaq", {sek=Muhit.sek("qiji_d.png"), kes=.4, reng=Vector3(.95, 1.0, .8)})
	for i in 3: muhit.sep(muhit, _agrengli(Muhit.modelden("kol%d" % i)), [km], kol[i], 64, 130)
	for i in 2: muhit.sep(muhit, _agrengli(Muhit.modelden("qiji%d" % i)), [qm], qiji[i], 64, 70, false)
	# qayalar: təbii örtük
	for ad in ["das1", "das3", "das4"]: das[ad] = Muhit.modelden(ad)
	var qoyulan := 0; cehd = 0
	while qoyulan < 85 and cehd < 3000:
		cehd += 1; var x := rng.randf_range(-440, 440); var z := rng.randf_range(-460, 290); var yy := y(x, z)
		if yy < .5 or Vector2(x, z).distance_to(BAZA) < 88 or absf(x) < 8 and z > 0 or rng.randf() > .35 + f.get_noise_2d(x + 300, z): continue
		qoyulan += 1; var ad: String = ["das1", "das3", "das4"][qoyulan % 3]; var b := rng.randf_range(.6, 1.9); if b > .9: qayalar.append(Vector3(x, z, .75 * b))
		var sb := _govde_cisim(Vector3(x, yy - .22 * b, z), ConvexPolygonShape3D.new(), "beton"); sb.set_meta("yekpare", true)
		var t := Basis.from_euler(Vector3(rng.randf_range(-.2, .2), rng.randf() * TAU, rng.randf_range(-.2, .2))).scaled(Vector3.ONE * b); var mi := MeshInstance3D.new(); mi.mesh = das[ad]; mi.basis = t; sb.add_child(mi)
		var pts := PackedVector3Array(); var vv: PackedVector3Array = das[ad].surface_get_arrays(0)[Mesh.ARRAY_VERTEX]; for i in range(0, vv.size(), maxi(vv.size() / 90, 1)): pts.append(t * vv[i])
		(sb.get_child(0).shape as ConvexPolygonShape3D).points = pts
	if kiseler.size(): Muhit.sep(muhit, Muhit.kise(Vector3(.62, .205, .30)), [materiallar["qum"]], kiseler, 200)

var _ym: Array[ShaderMaterial] = []
func _yarpaq(_m: Mesh) -> ShaderMaterial:
	if _ym.size() < 3: _ym.append(Muhit.seyder("yarpaq", {sek=Muhit.sek("budaq%d.png" % (_ym.size() % 2)), reng=Vector3(.80, .95, .72), kes=.38}))
	return _ym[_ym.size() - 1]
## Model mesh-inə ağ vertex rəngi (şeyder COLOR.r-i kölgə kimi oxuyur)
func _agrengli(m: Mesh) -> ArrayMesh:
	var a := m.surface_get_arrays(0); var n: int = a[Mesh.ARRAY_VERTEX].size(); var c := PackedColorArray(); var u := PackedVector2Array(); var ab := m.get_aabb()
	for i in n: var h_: float = (a[Mesh.ARRAY_VERTEX][i].y - ab.position.y) / ab.size.y; c.append(Color(lerpf(.45, 1, h_), 0, 0)); u.append(Vector2(h_ * .6, 0))
	a[Mesh.ARRAY_COLOR] = c; a[Mesh.ARRAY_TEX_UV2] = u; var o := ArrayMesh.new(); o.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, a); return o

func _ot() -> void: muhit.ot_qur(xer_t, kuy_t)

# ---------- xidmətlər ----------
func sebekede(p: Vector3) -> bool:
	return p.x > SX and p.x < SX + SEN * XANA and p.z > SZ and p.z < SZ + SUZ * XANA

func _bos_xana(p: Vector3) -> Vector2i:
	var c := Vector2i(clampi(int((p.x - SX) / XANA), 0, SEN - 1), clampi(int((p.z - SZ) / XANA), 0, SUZ - 1))
	if not astar.is_point_solid(c): return c
	for r in range(1, 14):
		for i in range(-r, r + 1): for j in [-r, r]:
			for k in [Vector2i(i, j), Vector2i(j, i)]:
				var d: Vector2i = c + k
				if astar.is_in_boundsv(d) and not astar.is_point_solid(d): return d
	return c

func yol(a: Vector3, b: Vector3) -> PackedVector3Array:
	var out := PackedVector3Array()
	if not sebekede(a) and not sebekede(b):
		# baza ətrafından keçirsə şəbəkədən istifadə et
		var m := Geometry2D.get_closest_point_to_segment(BAZA, Vector2(a.x, a.z), Vector2(b.x, b.z))
		if m.distance_to(BAZA) > 78.0: out.append(b); return out
	var id := astar.get_id_path(_bos_xana(a), _bos_xana(b), true)
	var son := Vector2.ZERO
	for i in id.size():
		if i > 0 and i < id.size() - 1:
			var d := Vector2(id[i + 1] - id[i])
			if d == son: continue
			son = d
		var x := SX + (id[i].x + .5) * XANA; var z := SZ + (id[i].y + .5) * XANA
		out.append(yerde(x, z))
	# ip çəkmə: artıq dönüşlər atılır, insan düz xətlə gedir
	var duz := PackedVector3Array(); var c := a; var i := 0
	while i < out.size():
		var j := mini(i + 14, out.size() - 1)
		while j > i and not _xett_bos(c, out[j]): j -= 1
		duz.append(out[j]); c = out[j]; i = j + 1
	if not sebekede(b): duz.append(b)
	return duz

## Şəbəkədə düz xətt boşdurmu (yol düzləndirmə üçün)
func _xett_bos(a: Vector3, b: Vector3) -> bool:
	if not sebekede(a) or not sebekede(b): return false
	var v := Vector2(b.x - a.x, b.z - a.z); var n := int(v.length() / .22) + 1; var yan := Vector2(-v.y, v.x).normalized() * .22
	for i in n + 1:
		var p := Vector2(a.x, a.z) + v * (float(i) / n)
		for q in [p + yan, p - yan]: if astar.is_point_solid(Vector2i(int((q.x - SX) / XANA), int((q.y - SZ) / XANA))): return false
	return true
func bos(p: Vector3) -> bool: return not sebekede(p) or not astar.is_point_solid(Vector2i(int((p.x - SX) / XANA), int((p.z - SZ) / XANA)))

# ---------- örtük nöqtələri ----------
var ortuk_t := {}   ## 6 m-lik xana -> [{p, en}] : divar, konteyner, maneə kənarları, ağac və qayalar
func ortukleri_tap() -> void:
	var tut := {}
	for z in range(1, SUZ - 1): for x in range(1, SEN - 1):
		if astar.is_point_solid(Vector2i(x, z)): continue
		if not (astar.is_point_solid(Vector2i(x + 1, z)) or astar.is_point_solid(Vector2i(x - 1, z)) or astar.is_point_solid(Vector2i(x, z + 1)) or astar.is_point_solid(Vector2i(x, z - 1))): continue
		var h := Vector2i(x / 2, z / 2); if tut.has(h): continue
		tut[h] = true; _ortuk_qoy(yerde(SX + (x + .5) * XANA, SZ + (z + .5) * XANA), 0.0)
	for a in agaclar: _ortuk_qoy(yerde(a.x, a.y), .42)
	for q in qayalar: _ortuk_qoy(yerde(q.x, q.y), q.z)
func _ortuk_qoy(p: Vector3, en: float) -> void:
	var k := Vector2i(floori(p.x / 6), floori(p.z / 6)); if not ortuk_t.has(k): ortuk_t[k] = []
	ortuk_t[k].append({p=p, en=en})

## Təhlükəyə qarşı ən yaxşı mövqe. Şərt: çöməlib gizlənmək olur VƏ yana addımla və ya qalxmaqla atəş açmaq olur.
## f: (nöqtə) -> əlavə xal. Qaytarır {yer, pik, tip: "yan"/"ust"} və ya {}
func movqe(kim: Vector3, teh: Vector3, merkez: Vector3, r: float, f: Callable) -> Dictionary:
	var nam := []; var n := int(r / 6) + 1; var c := Vector2i(floori(merkez.x / 6), floori(merkez.z / 6))
	for i in range(-n, n + 1): for j in range(-n, n + 1):
		for o in ortuk_t.get(c + Vector2i(i, j), []):
			var p: Vector3 = o.p; if o.en > 0: var v := p - teh; v.y = 0; p = o.p + v.normalized() * (o.en + .28); p.y = y(p.x, p.z)
			if p.distance_to(merkez) > r: continue
			var x: float = f.call(p) - kim.distance_to(p) * .16 + randf() * 1.6 - (1.5 if o.en > 0 and o.en < .5 else 0.0); if x > -50: nam.append([x, p])
	nam.sort_custom(func(a, b): return a[0] > b[0]); var t := teh + Vector3(0, 1.5, 0); var en := {}; var ex := -INF; var eh := {}; var ehx := -INF
	for i in mini(nam.size(), 22):
		var p: Vector3 = nam[i][1]; if nam[i][0] < ex - 3: break
		var a0 := p + Vector3(0, .62, 0); var h := isin(a0, t); if h.is_empty(): continue
		var d := p - teh; d.y = 0; d = d.normalized(); var yan := d.cross(Vector3.UP); var x: float = nam[i][0] - maxf(a0.distance_to(h.position) - 1.6, 0) * 1.1; var m := {}; if x < ex: continue   # örtük bədənin yanında olmalıdır, uzaqdakı əşya qorumur
		if gorunur(t, p + Vector3(0, 1.52, 0)): m = {yer=p, pik=p, tip="ust"}; x += .6
		for s in ([1, -1] if randf() < .5 else [-1, 1]):
			if m: break
			for u in [.75, 1.15]:
				var q: Vector3 = p + yan * s * u - d * .05; q.y = y(q.x, q.z) if absf(y(q.x, q.z) - p.y) < 1 else p.y
				if bos(q) and gorunur(p + Vector3(0, .9, 0), q + Vector3(0, .9, 0)) and gorunur(t, q + Vector3(0, 1.45, 0)): m = {yer=p, pik=q, tip="yan"}; break
		if m.is_empty():
			if x > ehx and a0.distance_to(h.position) < 2.6: ehx = x; eh = {yer=p, pik=p, tip="gozle"}
			continue
		if x > ex: ex = x; en = m
	return en if en else eh

func isin(a: Vector3, b: Vector3, xaric: Array[RID] = []) -> Dictionary:
	return get_world_3d().direct_space_state.intersect_ray(PhysicsRayQueryParameters3D.create(a, b, 1, xaric))

func gorunur(a: Vector3, b: Vector3) -> bool:
	return isin(a, b).is_empty()
## Göz üçün görünüş: ağac yarpağı və kol da bağlayır (güllə isə onların içindən keçir)
func gorus(a: Vector3, b: Vector3) -> bool:
	return get_world_3d().direct_space_state.intersect_ray(PhysicsRayQueryParameters3D.create(a, b, 1 | 16)).is_empty()

## Partlayış təzyiqi ilə divarların dağılması -> dağılan parça sayı
func dagit(p: Vector3, tnt: float) -> int:
	var say := 0
	for i in range(parcalar.size() - 1, -1, -1):
		var d := parcalar[i]
		if not is_instance_valid(d.b): parcalar.remove_at(i); continue
		var c: Vector3 = d.b.position; var s: Vector3 = d.olcu
		var yax := Vector3(clampf(p.x, c.x - s.x * .5, c.x + s.x * .5), clampf(p.y, c.y - s.y * .5, c.y + s.y * .5), clampf(p.z, c.z - s.z * .5, c.z + s.z * .5))
		if Partlayis.tezyiq(tnt, maxf(p.distance_to(yax), .5)) < d.hedd: continue
		parcalar.remove_at(i); say += 1
		if d.mat != "suse": _xana(c, s, false)
		if d.qrup and binalar[d.qrup].dam.size():
			var g: Dictionary = binalar[d.qrup]; g.dagilan += 1
			if g.dagilan > g.say * .4:
				for r in g.dam: r.queue_free()
				g.dam.clear()
		if say < 40: _qiriq(d, p)
		d.b.queue_free()
	return say

func _qiriq(d: Dictionary, p: Vector3) -> void:
	for i in 3:
		var r := RigidBody3D.new(); r.collision_layer = 8; r.collision_mask = 1 | 8
		var s := Vector3(rng.randf_range(.2, .6), rng.randf_range(.15, .5), clampf(minf(d.olcu.x, d.olcu.z), .03, .3))
		r.mass = clampf(s.x * s.y * s.z * Maneler.M[d.mat].rho, 1, 200)
		var cs := CollisionShape3D.new(); var b := BoxShape3D.new(); b.size = s; cs.shape = b; r.add_child(cs)
		var mi := MeshInstance3D.new(); var m := BoxMesh.new(); m.size = s; mi.mesh = m; mi.material_override = materiallar[d.mat]; r.add_child(mi)
		r.position = d.b.position + Vector3(rng.randf_range(-.5, .5) * d.olcu.x, rng.randf_range(-.4, .4) * d.olcu.y, rng.randf_range(-.5, .5) * d.olcu.z)
		add_child(r)
		r.linear_velocity = (r.position - p).normalized() * rng.randf_range(4, 13) + Vector3(0, rng.randf_range(2, 6), 0)
		r.angular_velocity = Vector3(rng.randf_range(-6, 6), rng.randf_range(-6, 6), rng.randf_range(-6, 6))
		get_tree().create_timer(90).timeout.connect(r.queue_free)

## Üstdən ortoqrafik "peyk" şəkli
func peyk_cek() -> void:
	var sv := SubViewport.new(); sv.size = Vector2i(2048, 2048); sv.render_target_update_mode = SubViewport.UPDATE_ONCE
	var c := Camera3D.new(); c.projection = Camera3D.PROJECTION_ORTHOGONAL; c.size = YARIM * 2; c.position = Vector3(0, 400, 0); c.rotation_degrees = Vector3(-90, 0, 0); c.far = 600
	var e := duman_muhit.duplicate() as Environment; e.fog_enabled = false; e.ssao_enabled = false; e.glow_enabled = false; c.environment = e
	sv.add_child(c); add_child(sv); c.current = true
	for i in 3: await get_tree().process_frame
	await RenderingServer.frame_post_draw
	var im := sv.get_texture().get_image()
	if im: peyk = ImageTexture.create_from_image(im)
	sv.queue_free()

## 10 rəqəmli hərbi koordinat (1 m dəqiqlik): kvadrat 38T KL, şimal = -z
static func koordinat(p: Vector3) -> String:
	return "%05d %05d" % [int(round(42000 + p.x)), int(round(68000 - p.z))]
