class_name Muhit
extends Node3D
## Görünən mühit: PBR materiallar, HDRI göy, ot, küknar, kol, qaya, qum kisələri. Şəkillər Poly Haven (CC0).

const TEX := "res://model/tex/"
static func sek(ad: String) -> Texture2D: return load(TEX + ad)

static func pbr(ad: String, metr: float, reng := Color.WHITE, met := 0.0, normal := 1.0) -> StandardMaterial3D:
	var m := StandardMaterial3D.new(); m.albedo_texture = sek(ad + "_diff.jpg"); m.albedo_color = reng; m.normal_enabled = true; m.normal_texture = sek(ad + "_nor.jpg"); m.normal_scale = normal
	var a := sek(ad + "_arm.jpg"); m.roughness_texture = a; m.roughness_texture_channel = BaseMaterial3D.TEXTURE_CHANNEL_GREEN; m.roughness = 1.0; m.ao_enabled = true; m.ao_texture = a; m.ao_texture_channel = BaseMaterial3D.TEXTURE_CHANNEL_RED
	if met > 0: m.metallic = met; m.metallic_texture = a; m.metallic_texture_channel = BaseMaterial3D.TEXTURE_CHANNEL_BLUE
	m.uv1_triplanar = true; m.uv1_world_triplanar = true; m.uv1_triplanar_sharpness = 8.0; m.uv1_scale = Vector3.ONE / metr; return m

static func seyder(ad: String, p := {}) -> ShaderMaterial:
	var m := ShaderMaterial.new(); m.shader = load("res://seyder/%s.gdshader" % ad); for k in p: m.set_shader_parameter(k, p[k])
	return m

static func modelden(ad: String) -> Mesh:   ## glb-dən tək mesh
	var s: Node = Govde.SilahModel_sehne("res://model/esya/%s.glb" % ad).instantiate(); var m: Mesh = s.find_children("*", "MeshInstance3D", true, false)[0].mesh; s.free(); return m

# ---------- küknar ----------
## Gövdə + pillələrlə düzülmüş budaq kartları. Budaq şəkli real küknarın yuxarıdan görünüşüdür.
static func kuknar(toxum: int, hh: float, en: float, sade := false) -> ArrayMesh:
	var r := RandomNumberGenerator.new(); r.seed = toxum; var st := SurfaceTool.new(); st.begin(Mesh.PRIMITIVE_TRIANGLES)
	var g := CylinderMesh.new(); g.top_radius = .025; g.bottom_radius = .17; g.height = hh; g.radial_segments = 9; g.rings = 5; st.append_from(g, 0, Transform3D(Basis(), Vector3(0, hh * .5, 0))); var out := st.commit()
	var v := PackedVector3Array(); var n := PackedVector3Array(); var u := PackedVector2Array(); var u2 := PackedVector2Array(); var c := PackedColorArray(); var ix := PackedInt32Array(); var y := 1.1 + r.randf() * .3
	while y < hh - .15:
		var t := y / hh; var say := (7 if t < .75 else 5) if not sade else 4; var a0 := r.randf() * TAU
		for i in say:
			var a := a0 + TAU * i / say + r.randf_range(-.25, .25); var L := lerpf(en, .30, pow(t, .85)) * r.randf_range(.80, 1.18); var o := Vector3(cos(a), 0, sin(a)); var yan := Vector3(-sin(a), 0, cos(a)); var meyl := lerpf(-.10, .55, t) + r.randf_range(-.10, .10)
			var yy := y + r.randf_range(-.15, .15)
			for k in ([r.randf_range(-.25, .25), r.randf_range(.9, 1.2) * (1 if i % 2 else -1)] if not sade else [r.randf_range(.35, .7) * (1 if i % 2 else -1)]):   # iki kart: yastı və əyilmiş
				var e: Vector3 = yan * cos(k) + Vector3.UP * sin(k); var w := L * (.52 if absf(k) < .5 else .42) * (1.0 if not sade else 1.5); var b0 := v.size()
				for j in 3:
					var s := j * .5; var p := Vector3(0, yy + L * (meyl * s - .30 * s * s), 0) + o * L * s; var x0 := .10 if absf(k) < .5 else .20
					for q in [-1, 1]:
						v.append(p + e * w * q); u.append(Vector2(lerpf(x0, 1 - x0, (q + 1) * .5), lerpf(.97, .04, s))); n.append((o * (.35 + .4 * s) + Vector3.UP * .75 + e * q * .25).normalized()); u2.append(Vector2(s * L * .5, 0)); c.append(Color(lerpf(.38, 1.0, smoothstep(0.0, .75, s)) * lerpf(.82, 1.0, t), 0, 0))
				for j in 2: var q := b0 + j * 2; ix.append_array([q, q + 1, q + 2, q + 1, q + 3, q + 2])
		y += lerpf(.52, .34, t) * (1.0 if not sade else 1.35)
	var arr := []; arr.resize(Mesh.ARRAY_MAX); arr[Mesh.ARRAY_VERTEX] = v; arr[Mesh.ARRAY_NORMAL] = n; arr[Mesh.ARRAY_TEX_UV] = u; arr[Mesh.ARRAY_TEX_UV2] = u2; arr[Mesh.ARRAY_COLOR] = c; arr[Mesh.ARRAY_INDEX] = ix
	out.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, arr); return out

## Eyni mesh-in çoxlu nüsxəsi, hissələrə bölünmüş (görünməyən hissə çəkilmir)
static func sep(v: Node3D, mesh: Mesh, mat: Array, trs: Array, parca: float, uzaq := 0.0, kolge := true, basla := 0.0) -> void:
	var q := {}
	for t in trs: var a := Vector2i(floori(t.origin.x / parca), floori(t.origin.z / parca)); if not q.has(a): q[a] = []; q[a].append(t)
	for a in q:
		var mm := MultiMesh.new(); mm.transform_format = MultiMesh.TRANSFORM_3D; mm.mesh = mesh; mm.instance_count = q[a].size(); var o := Vector3((a.x + .5) * parca, 0, (a.y + .5) * parca)
		for i in q[a].size(): var t: Transform3D = q[a][i]; t.origin -= o; mm.set_instance_transform(i, t)
		var n := MultiMeshInstance3D.new(); n.multimesh = mm; n.position = o; if mat.size() == 1: n.material_override = mat[0]
		if uzaq > 0: n.visibility_range_end = uzaq + parca * .7; n.visibility_range_end_margin = 6
		if basla > 0: n.visibility_range_begin = basla + parca * .7; n.visibility_range_begin_margin = 6
		if not kolge: n.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		v.add_child(n)

## Yumşaq qum kisəsi forması
static func kise(s: Vector3) -> ArrayMesh:
	var v := PackedVector3Array(); var n := PackedVector3Array(); var ix := PackedInt32Array(); var A := 20; var B := 12; var us := func(x: float, k: float) -> float: return signf(x) * pow(absf(x), k)
	for j in B + 1: for i in A:
		var f := -PI * .5 + PI * j / B; var a := TAU * i / A; var p := Vector3(us.call(cos(f), .55) * us.call(cos(a), .45) * s.x * .5, us.call(sin(f), .75) * s.y * .5, us.call(cos(f), .55) * us.call(sin(a), .5) * s.z * .5)
		p.y *= 1.0 - .35 * pow(absf(p.x) / (s.x * .5), 4); p.y += .006 * sin(p.x * 40) * cos(p.z * 33); v.append(p); n.append((p / s / s).normalized())
	for j in B: for i in A: var a := j * A + i; var b := j * A + (i + 1) % A; ix.append_array([a, a + A, b, b, a + A, b + A])
	var arr := []; arr.resize(Mesh.ARRAY_MAX); arr[Mesh.ARRAY_VERTEX] = v; arr[Mesh.ARRAY_NORMAL] = n; arr[Mesh.ARRAY_INDEX] = ix; var m := ArrayMesh.new(); m.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, arr); return m

## Nöqtədən nöqtəyə tirlər (qəfəs dirək, dayaq, nərdivan) bir mesh-də. Hər tir: [a, b, qalınlıq]
static func tirler(s: Array) -> ArrayMesh:
	var st := SurfaceTool.new(); st.begin(Mesh.PRIMITIVE_TRIANGLES); var b := BoxMesh.new()
	for t in s:
		var v: Vector3 = t[1] - t[0]; var y := v.normalized(); var x := y.cross(Vector3.FORWARD if absf(y.z) < .9 else Vector3.RIGHT).normalized()
		st.append_from(b, 0, Transform3D(Basis(x * t[2], v, x.cross(y) * t[2]), (t[0] + t[1]) * .5))
	return st.commit()

# ---------- ot: kamera ilə gedən tor, hündürlük şeyderdə hesablanır ----------
var qatlar: Array[Dictionary] = []
func ot_qur(xer: Texture2D, kuy: Texture2D) -> void:
	var r := RandomNumberGenerator.new(); r.seed = 9; var kl := Vector2(Balistika.kulek.x, Balistika.kulek.z) * .05
	var kart := func(en: float, hh: float) -> ArrayMesh:
		var st := SurfaceTool.new(); st.begin(Mesh.PRIMITIVE_TRIANGLES)
		# dəstə: müxtəlif yerlərdən çıxan və kənara əyilən dar yarpaq topaları (kəsişən böyük lövhələr yuxarıdan ulduz kimi görünürdü)
		for k in 5:
			var a := TAU * k / 5.0 + r.randf_range(-.5, .5); var d := Vector3(cos(a), 0, sin(a)); var e := en * r.randf_range(.19, .27); var m := Vector3(-d.z, 0, d.x) * r.randf_range(.03, .20) * (1 if k % 2 else -1) + d * r.randf_range(-.12, .12); var u0 := r.randf_range(0, .52); var by := hh * r.randf_range(.75, 1.1); var ey := (m.normalized() * r.randf_range(.05, .16)) + Vector3(0, by, 0)
			for q in [[-1, 0], [1, 0], [1, 1], [-1, 0], [1, 1], [-1, 1]]: st.set_normal(Vector3(0, 1, 0)); st.set_uv(Vector2(u0 + (q[0] + 1) * .24, 1 - q[1])); st.add_vertex(m + d * e * q[0] + ey * q[1])
		return st.commit()
	_qat(r, kart.call(1.05, .39), seyder("ot", {sek=sek("ot_kart0.png"), xer=xer, kuy=kuy, yaxin=1.0, uzaq=95.0, kulek=kl}), 16.0, 6, 2.6)
	_qat(r, kart.call(1.0, .38), seyder("ot", {sek=sek("ot_kart1.png"), xer=xer, kuy=kuy, yaxin=1.0, uzaq=70.0, kulek=kl}), 16.0, 5, 2.4)
	for q in [["ot0", 2.2], ["ot2", 2.6], ["ot3", 3.4], ["ot4", 5.0]]: _qat(r, modelden(q[0]), seyder("ot", {sek=sek("ot_d.png"), xer=xer, kuy=kuy, uzaq=11.0, kulek=kl, kes=.35}), 6.0, 2, q[1])

func _qat(r: RandomNumberGenerator, mesh: Mesh, mat: Material, T: float, nr: int, six: float) -> void:
	var mms := []
	for v in 3:
		var mm := MultiMesh.new(); mm.transform_format = MultiMesh.TRANSFORM_3D; mm.mesh = mesh; mm.instance_count = int(T * T * six)
		for i in mm.instance_count: var b := r.randf_range(.75, 1.25); mm.set_instance_transform(i, Transform3D(Basis(Vector3.UP, r.randf() * TAU).scaled(Vector3(b, b * r.randf_range(.8, 1.25), b)), Vector3(r.randf_range(-.5, .5) * T, 0, r.randf_range(-.5, .5) * T)))
		mm.custom_aabb = AABB(Vector3(-T * .55, -15, -T * .55), Vector3(T * 1.1, 110, T * 1.1)); mms.append(mm)
	var d := []
	for i in range(-nr, nr + 1): for j in range(-nr, nr + 1):
		if Vector2(i, j).length() > nr + .3: continue
		var n := MultiMeshInstance3D.new(); n.material_override = mat; n.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; add_child(n); d.append([n, i, j])
	qatlar.append({T=T, mms=mms, d=d, son=Vector2i(99999, 0)})

func _process(_dt: float) -> void:
	var c := get_viewport().get_camera_3d(); if c == null: return
	for q in qatlar:
		var a := Vector2i(roundi(c.global_position.x / q.T), roundi(c.global_position.z / q.T)); if a == q.son: continue
		q.son = a
		for x in q.d: var i: int = a.x + x[1]; var j: int = a.y + x[2]; x[0].multimesh = q.mms[posmod(i * 7 + j * 13, 3)]; x[0].position = Vector3(i * q.T, 0, j * q.T)
