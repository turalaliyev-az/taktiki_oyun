class_name GulleSistemi
extends Node3D
## Uçuşda olan hər güllə ayrıca cisimdir: hava müqaviməti, düşmə, külək, deşmə, rikoşet, anatomik yara.

const MASKA := 1 | 4
var oyun: Node
var g: Array[Dictionary] = []
var toz: Array[GPUParticles3D] = []; var ti := 0        ## toz buludu
var qir: Array[GPUParticles3D] = []; var qi := 0        ## qırıqlar
var qig: Array[GPUParticles3D] = []; var qgi := 0       ## qığılcım
var qan: Array[GPUParticles3D] = []; var qni := 0       ## qan dumanı
var desik: Array[Decal] = []; var di := 0; var qan_d: Array[Decal] = []; var qdi := 0
var iz: Array[MeshInstance3D] = []
var alov: OmniLight3D
var stat := {atis=0, deyen=0, uzaq=0.0, orqan={}, desme=0, rikoset=0}
signal deydi(sahib, kim, hisse, orqanlar, mesafe)

const FX := "res://tekstur/fx/"
## Materiala görə zərbə: toz rəngi, tozun gücü, qırıq rəngi, qırıq sayı payı, qırıq ölçüsü
const ZERBE := {
	"beton": [Color(.60, .585, .555), 1.0, Color(.62, .60, .57), 1.0, .020], "kerpic": [Color(.70, .47, .37), 1.0, Color(.55, .30, .22), 1.0, .022],
	"torpaq": [Color(.58, .50, .39), 1.45, Color(.30, .24, .17), 1.0, .020], "qum": [Color(.74, .65, .49), 1.3, Color(.52, .43, .30), .7, .018],
	"agac": [Color(.60, .50, .38), .55, Color(.70, .54, .34), 1.0, .026], "polad": [Color(.50, .49, .47), .40, Color(.30, .30, .30), .25, .010],
	"suse": [Color(.85, .90, .92), .35, Color(.82, .92, .95), 1.0, .016], "su": [Color(.80, .86, .88), 1.1, Color(.88, .93, .95), 1.0, .030], "et": [Color(.42, .37, .30), .45, Color(.25, .02, .02), 0.0, .01]}

func _ready() -> void:
	for i in 56: toz.append(_zerre("duman", 12, 1.9, .62, false, .85))
	for i in 48: qir.append(_zerre("parca", 14, 1.1, 1.0, true, .92))
	for i in 20: qan.append(_zerre("qan", 7, .55, .30, false, .95))
	for i in 20:   # qığılcım: uçuş istiqamətinə uzanan işıqlı xətlər
		var p := _zerre("", 12, .38, 1.0, false, .95); var m: ParticleProcessMaterial = p.process_material; m.gravity = Vector3(0, -9.8, 0); m.damping_min = 2; m.damping_max = 5; m.initial_velocity_min = 4; m.initial_velocity_max = 15; m.spread = 48; m.particle_flag_align_y = true; m.angle_min = 0; m.angle_max = 0
		var g2 := Gradient.new(); g2.set_color(0, Color(1, .92, .7)); g2.set_color(1, Color(.9, .25, .03, 0)); var gt := GradientTexture1D.new(); gt.gradient = g2; m.color_ramp = gt; m.scale_curve = null
		var b := BoxMesh.new(); b.size = Vector3(.0035, .075, .0035); var sm := StandardMaterial3D.new(); sm.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED; sm.blend_mode = BaseMaterial3D.BLEND_MODE_ADD; sm.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA; sm.vertex_color_use_as_albedo = true; sm.albedo_color = Color(4, 3.2, 2.4); b.material = sm; p.draw_pass_1 = b; qig.append(p)
	for i in 260: desik.append(_decal(70))
	var qt := load(FX + "qan_iz.png")
	for i in 40: var d := _decal(50); d.texture_albedo = qt; qan_d.append(d)
	var im := StandardMaterial3D.new(); im.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED; im.albedo_color = Color(1, .62, .25); im.emission_enabled = true; im.emission = Color(1, .5, .15); im.emission_energy_multiplier = 5
	for i in 24:
		var mi := MeshInstance3D.new(); var b := BoxMesh.new(); b.size = Vector3(.025, .025, 1); mi.mesh = b; mi.material_override = im; mi.visible = false; mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; add_child(mi); iz.append(mi)
	alov = OmniLight3D.new(); alov.light_color = Color(1, .75, .4); alov.omni_range = 6; alov.light_energy = 0; alov.light_cull_mask = 0xFFFFF & ~2; add_child(alov)   # 2-ci qat: birinci şəxsin silahı (alov onun qabağındadır, içini işıqlandırmır)
	_effektler()

func _decal(uz: float) -> Decal:
	var d := Decal.new(); d.size = Vector3(.12, .10, .12); d.visible = false; d.distance_fade_enabled = true; d.distance_fade_begin = uz; d.cull_mask = 0xFFFFF & ~2; add_child(d); return d

## Hissəcik mənbəyi: toz və duman yumşaq, qırıqlar isə ağırlıqla düşür və fırlanır
func _zerre(tx: String, say: int, omur: float, kv: float, agir: bool, part: float) -> GPUParticles3D:
	var p := GPUParticles3D.new(); p.one_shot = true; p.emitting = false; p.explosiveness = part; p.amount = say; p.lifetime = omur; p.local_coords = false; p.randomness = .4; p.visibility_aabb = AABB(Vector3(-4, -4, -4), Vector3(8, 8, 8)); p.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	var m := ParticleProcessMaterial.new(); m.direction = Vector3(0, 0, -1); m.angle_min = -180; m.angle_max = 180; m.anim_offset_max = 1.0; m.lifetime_randomness = .45
	if agir: m.gravity = Vector3(0, -9.8, 0); m.damping_min = .5; m.damping_max = 1.5; m.angular_velocity_min = -700; m.angular_velocity_max = 700; m.spread = 38; m.initial_velocity_min = 1.5; m.initial_velocity_max = 6
	else: m.gravity = Vector3(Balistika.kulek.x * .5, .10, Balistika.kulek.z * .5); m.damping_min = 5; m.damping_max = 9; m.angular_velocity_min = -40; m.angular_velocity_max = 40; m.spread = 24; m.initial_velocity_min = .6; m.initial_velocity_max = 6
	var gr := Gradient.new(); gr.set_color(0, Color(1, 1, 1, 1)); gr.set_color(1, Color(1, 1, 1, 0)); if not agir: gr.add_point(.30, Color(1, 1, 1, .60))
	else: gr.add_point(.8, Color(1, 1, 1, 1))
	var gt := GradientTexture1D.new(); gt.gradient = gr; m.color_ramp = gt
	if not agir: var c := Curve.new(); c.add_point(Vector2(0, .22)); c.add_point(Vector2(.18, .62)); c.add_point(Vector2(1, 1)); var ct := CurveTexture.new(); ct.curve = c; m.scale_curve = ct
	p.process_material = m; add_child(p)
	if tx:
		var q := QuadMesh.new(); q.size = Vector2(kv, kv); var sm := StandardMaterial3D.new(); sm.billboard_mode = BaseMaterial3D.BILLBOARD_PARTICLES; sm.billboard_keep_scale = true; sm.particles_anim_h_frames = 2; sm.particles_anim_v_frames = 2; sm.particles_anim_loop = false; sm.vertex_color_use_as_albedo = true; sm.albedo_texture = load(FX + tx + ".png"); sm.roughness = 1; sm.metallic_specular = 0
		sm.backlight_enabled = true; sm.backlight = Color(.55, .55, .55)   # toz və qırıq gün işığını buraxır, arxadan işıqlananda qaralmır
		if agir: sm.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA_SCISSOR; sm.alpha_scissor_threshold = .5
		else: sm.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA; sm.proximity_fade_enabled = true; sm.proximity_fade_distance = .12; sm.distance_fade_mode = BaseMaterial3D.DISTANCE_FADE_PIXEL_ALPHA; sm.distance_fade_min_distance = .25; sm.distance_fade_max_distance = .9
		q.material = sm; p.draw_pass_1 = q
	return p

# ---------- lülə alovu, gilz, boş daraq ----------
var alovlar: Array[Node3D] = []; var al_t: Array[int] = []; var ali := 0; var tustu: Array[GPUParticles3D] = []; var gilzler: Array[RigidBody3D] = []; var gi := 0
func _effektler() -> void:
	var on := []; var yn := []
	for i in 4: on.append(_alov_m("alov", Vector2(.5, .5), Vector2(i % 2, i / 2) * .5))
	for i in 2: yn.append(_alov_m("alov_yan", Vector2(1, .5), Vector2(0, i * .5)))
	for i in 12:
		var kok := Node3D.new(); kok.visible = false; add_child(kok); var q := MeshInstance3D.new(); var qm := QuadMesh.new(); qm.size = Vector2(.24, .24); qm.material = on[i % 4]; q.mesh = qm; q.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; kok.add_child(q)
		for b in 2:   # iki kəsişən yan müstəvi: alov yandan da görünür
			var u := MeshInstance3D.new(); var m2 := QuadMesh.new(); m2.size = Vector2(.34, .12); m2.material = yn[i % 2]; u.mesh = m2; u.basis = Basis(Vector3.BACK, b * PI * .5) * Basis(Vector3.UP, PI * .5); u.position.z = -.16; u.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; kok.add_child(u)
		alovlar.append(kok); al_t.append(0)
		var p := _zerre("duman", 5, .85, .34, false, .8); var pm: ParticleProcessMaterial = p.process_material; pm.spread = 16; pm.initial_velocity_min = 2.0; pm.initial_velocity_max = 9.0; pm.damping_min = 9; pm.damping_max = 16; pm.color = Color(.80, .80, .80, .055); tustu.append(p)
func _alov_m(tx: String, ol: Vector2, yer: Vector2) -> StandardMaterial3D:
	var m := StandardMaterial3D.new(); m.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED; m.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA; m.blend_mode = BaseMaterial3D.BLEND_MODE_ADD; m.cull_mode = BaseMaterial3D.CULL_DISABLED; m.albedo_texture = load(FX + tx + ".png"); m.albedo_color = Color(1.9, 1.7, 1.45); m.uv1_scale = Vector3(ol.x, ol.y, 1); m.uv1_offset = Vector3(yer.x, yer.y, 0); return m

## Gündüz alov yalnız bir kadr görünür və hər atəşdə fərqlidir. Barıt qazı nazikdir, küləklə dağılır.
func agiz_alovu(p: Vector3, yon: Vector3, olcu := 1.0) -> void:
	var ust := Vector3.UP if absf(yon.y) < .95 else Vector3.RIGHT; var b := Basis.looking_at(yon, ust)
	if randf() < .82: var a := alovlar[ali]; a.visible = true; a.global_transform = Transform3D(b * Basis(Vector3.BACK, randf() * TAU), p).scaled_local(Vector3.ONE * olcu * randf_range(.45, 1.10)); al_t[ali] = 2
	var t := tustu[ali]; t.global_transform = Transform3D(b, p + yon * .10); t.restart(); ali = (ali + 1) % alovlar.size(); alov.global_position = p + yon * .35; alov.light_energy = 1.7 * olcu

func _process(_dt: float) -> void:
	for i in alovlar.size(): if alovlar[i].visible: al_t[i] -= 1; alovlar[i].visible = al_t[i] > 0

func gilz_at(p: Vector3, v: Vector3, patron: String, b := Basis()) -> void:
	if p.distance_to(Ses.dinleyici()) > 30: return
	var r: RigidBody3D
	if gilzler.size() < 60:
		r = RigidBody3D.new(); r.mass = .012; r.collision_layer = 0; r.collision_mask = 1; r.contact_monitor = true; r.max_contacts_reported = 1; r.process_mode = Node.PROCESS_MODE_PAUSABLE; var c := CollisionShape3D.new(); var cs := CapsuleShape3D.new(); cs.radius = .006; cs.height = .04; c.shape = cs; c.rotation.x = PI * .5; r.add_child(c)
		var m := MeshInstance3D.new(); m.name = "m"; r.add_child(m); var pm := PhysicsMaterial.new(); pm.bounce = .35; pm.friction = .5; r.physics_material_override = pm; r.angular_damp = 2; oyun.add_child(r); gilzler.append(r)
		r.body_entered.connect(func(_x) -> void: if not r.get_meta("ses", false): r.set_meta("ses", true); Ses.cal("gilz", r.global_position, -12, 1.2))
	else: r = gilzler[gi]; gi = (gi + 1) % gilzler.size()
	r.set_meta("ses", false); r.get_node("m").mesh = SilahModel.gilz(patron); r.global_transform = Transform3D(b, p); r.linear_velocity = v; r.angular_velocity = b * Vector3(randf_range(-12, 12), randf_range(25, 60), randf_range(-12, 12)); r.sleeping = false

func bos_daraq(m: Node3D, v: Vector3) -> void:   ## boş daraq əldən yerə düşür
	var r := RigidBody3D.new(); r.mass = .12; r.collision_layer = 8; r.collision_mask = 1; var k: MeshInstance3D = m.duplicate(); r.add_child(k); var ab := k.get_aabb(); var c := CollisionShape3D.new(); var b := BoxShape3D.new(); b.size = ab.size.max(Vector3.ONE * .02); c.shape = b
	oyun.add_child(r); r.process_mode = Node.PROCESS_MODE_PAUSABLE; r.global_transform = m.global_transform; k.transform = Transform3D(); c.position = ab.get_center(); r.add_child(c); r.linear_velocity = v + Vector3(0, -.8, 0); r.angular_velocity = Vector3(randf_range(-3, 3), 0, randf_range(-3, 3)); r.body_entered.connect(func(_x) -> void: pass)
	get_tree().create_timer(.45, false).timeout.connect(func() -> void: if is_instance_valid(r): Ses.cal("daraq_dus", r.global_position, -8, 1.5))
	get_tree().create_timer(90, false).timeout.connect(r.queue_free)

static var _dt: GradientTexture2D
static func duman_teksturu() -> GradientTexture2D:
	if not _dt:
		_dt = GradientTexture2D.new(); _dt.width = 64; _dt.height = 64; _dt.fill = GradientTexture2D.FILL_RADIAL; _dt.fill_from = Vector2(.5, .5); _dt.fill_to = Vector2(.5, 0)
		var g_ := Gradient.new(); g_.set_color(0, Color(1, 1, 1, .85)); g_.set_color(1, Color(1, 1, 1, 0)); _dt.gradient = g_
	return _dt

func at(p: Vector3, v: Vector3, patron: String, sahib: Node, izli := false) -> void:
	var d: Dictionary = Balistika.PATRON[patron]
	g.append({p=p, v=v, d=d, bc=d.bc * Balistika.BC_SI, eyri=d.eyri, sahib=sahib, bas=p, yas=0.0, izli=izli, xaric=(sahib.govde.zona_rid.duplicate() if sahib and "govde" in sahib else ([] as Array[RID])), cat=false, suret0=v.length()})
	if sahib == oyun.oyuncu: stat.atis += 1

## Mərmi qəlpəsi: real qəlpə kimi uçur
func qelpe(p: Vector3, v: Vector3, kutle: float, sahib: Node) -> void:
	var cap := pow(kutle / 7850.0, 1.0 / 3.0) * 1.15
	var sd := kutle / (cap * cap)
	g.append({p=p, v=v, d={kutle=kutle, cap=cap, k_sert=1.6, k_yumsaq=1.3}, bc=sd, eyri="qelpe", sahib=sahib, bas=p, yas=0.0, izli=false, xaric=[] as Array[RID], cat=true, suret0=v.length()})

func _physics_process(dt: float) -> void:
	alov.light_energy = maxf(0, alov.light_energy - dt * 70)
	var ses := Balistika.ses_sureti(); var din := Ses.dinleyici(); var ii := 0
	for i in range(g.size() - 1, -1, -1):
		var b := g[i]; b.yas += dt
		if not is_instance_valid(b.sahib): b.sahib = null
		var r := Balistika.addim(b.p, b.v, b.bc, b.eyri, dt)
		var p0: Vector3 = b.p; var yasa := _ucur(b, r[0], r[1])
		if not b.cat and b.v.length() > 0:
			# yanından keçən səsüstü güllə: şaqqıltı
			var q := Geometry3D.get_closest_point_to_segment(din, p0, b.p); var m := q.distance_to(din)
			if m < 14 and b.v.length() > ses and q != p0 and q != b.p and b.sahib != oyun.oyuncu:
				Ses.cal("saqqilti", q, 3.0 - m * .5, 7); oyun.oyuncu.bastir(1.2 / (1.0 + m)); if m < 3.5: Ses.cal("fit", q, -4, 4)
		if b.izli and ii < iz.size() and yasa and b.yas > .03:
			var mi := iz[ii]; ii += 1; mi.visible = true; var u := minf(p0.distance_to(b.p), 9.0)
			mi.global_position = b.p; if absf(b.v.normalized().y) < .99: mi.look_at(b.p + b.v)
			var kal := clampf(din.distance_to(b.p) / 60.0, .5, 4.0); mi.scale = Vector3(kal, kal, u)
		if not yasa or b.yas > 6 or b.v.length() < 45 or b.p.y < -8: g.remove_at(i)
	for j in range(ii, iz.size()): iz[j].visible = false

func _ucur(b: Dictionary, p1: Vector3, v1: Vector3) -> bool:
	var a: Vector3 = b.p; var uz := a.distance_to(p1); var yon: Vector3 = (p1 - a).normalized(); var qaldi := uz
	b.v = v1
	var ds := get_world_3d().direct_space_state
	for _k in 12:
		var son := a + yon * qaldi
		var h := ds.intersect_ray(_sorgu(a, son, b.xaric))
		# su səthi (y = 0)
		if a.y > 0 and son.y <= 0 and (h.is_empty() or h.position.y < 0):
			var w := a.lerp(son, a.y / (a.y - son.y)); toz_at(w, Vector3.UP, "su", 1.5); Ses.cal("su", w)
			if rad_to_deg(asin(-yon.y)) < 6 and randf() < .8:
				b.v = Vector3(b.v.x, -b.v.y * .5, b.v.z) * .75; b.p = w + Vector3(0, .02, 0); stat.rikoset += 1; return true
			return false
		oyun.gulle_kecdi(a, son if h.is_empty() else h.position, b.sahib)
		if h.is_empty(): b.p = son; return true
		var kat: Object = h.collider; var p: Vector3 = h.position; var n: Vector3 = h.normal; var mat: String = kat.get_meta("mat", "torpaq"); var v: float = b.v.length()
		qaldi -= a.distance_to(p)
		if kat.has_meta("hisse"):
			if not _bedene(b, kat, p, n, yon): return false
			a = b.p; yon = b.v.normalized(); qaldi = maxf(qaldi, .01); continue
		if kat.has_meta("hedef"): kat.get_meta("hedef").vuruldu(b)
		var buc := rad_to_deg(asin(clampf(absf(yon.dot(n)), 0, 1)))
		if buc < Maneler.M[mat].rikoset + randfn(0, 2.0):
			var vn: Vector3 = n * b.v.dot(n); var vt: Vector3 = b.v - vn
			var yeni := vt * randf_range(.72, .9) - vn * randf_range(.15, .4)
			yeni = yeni.rotated(n, randfn(0, .05)); b.v = yeni; b.bc *= .4; b.p = p + n * .02; b.xaric = [] as Array[RID]
			toz_at(p, n, mat, .8); if mat == "polad" or randf() < .35: qigilcim(p, n)
			Ses.cal(Maneler.M[mat].ses, p, 0, 5)
			if v > 200: Ses.cal("rikoset", p, -2, 7)
			stat.rikoset += 1; return true
		var maks := Maneler.derinlik(b.d, mat, v)
		var c := _cixis(ds, kat, p, yon, maks) if not kat.has_meta("yekpare") else Vector3.INF
		izi(p, n, mat, b.d.cap); toz_at(p, n, mat, clampf(b.d.kutle * v * v / 3000.0, .5, 2.2)); Ses.cal(Maneler.M[mat].ses, p, 0 if not b.cat else -6, 5)
		if mat == "polad": qigilcim(p, n)
		if c == Vector3.INF: return false
		var vq := Maneler.qaliq_suret(b.d, mat, v, p.distance_to(c))
		if vq < 40: return false
		var itki := 1.0 - vq / v
		yon = (yon + Vector3(randfn(0, 1), randfn(0, 1), randfn(0, 1)) * .07 * itki).normalized()
		b.v = yon * vq; if itki > .03: b.bc *= lerpf(1.0, .35, minf(itki * 2, 1))
		b.xaric.append(h.rid); stat.desme += 1; toz_at(c, yon, mat, 1.0); izi(c, yon, mat, b.d.cap * 1.6); a = c + yon * .002; qaldi = maxf(qaldi * vq / v, .01)
	b.p = a; return true

func _sorgu(a: Vector3, b: Vector3, x: Array[RID]) -> PhysicsRayQueryParameters3D:
	var q := PhysicsRayQueryParameters3D.create(a, b, MASKA, x); q.collide_with_areas = true; q.hit_from_inside = false; q.hit_back_faces = false; return q

## Eyni cismin arxa üzünü geriyə şüa ilə tap
func _cixis(ds: PhysicsDirectSpaceState3D, kat: Object, p: Vector3, yon: Vector3, maks: float) -> Vector3:
	var x: Array[RID] = []
	for _i in 8:
		var h := ds.intersect_ray(_sorgu(p + yon * maks, p + yon * .0002, x))
		if h.is_empty(): return Vector3.INF
		if h.collider == kat: return h.position
		x.append(h.rid)
	return Vector3.INF

func _bedene(b: Dictionary, z: Area3D, p: Vector3, _n: Vector3, yon: Vector3) -> bool:
	var kim: Node = z.get_meta("sahib"); var hisse: String = z.get_meta("hisse"); var v: float = b.v.length(); var m: float = b.d.kutle
	b.xaric.append(z.get_rid())
	var ds := get_world_3d().direct_space_state; var c := _cixis(ds, z, p, yon, .8)
	if c == Vector3.INF: c = p + yon * .15
	var lp := z.to_local(p); var lc := z.to_local(c); var lyon := (lc - lp).normalized()
	# zireh: sinədə ön/arxa 25×30 sm lövhə, başda dəbilqə
	if hisse == "sine" and absf(lyon.z) > .45 and absf(lp.x) < .13 and absf(lp.y) < .155:
		var vz := Maneler.qaliq_suret(b.d, "zireh", v, .02 / absf(lyon.z))
		Ses.cal("metal", p, -7, 4)
		if vz < 50: kim.zirehe(.5 * m * v * v, b); toz_at(p, -yon, "beton", .6); return false
		v = vz
	elif hisse == "bas" and lp.y > .0:
		var vz := Maneler.qaliq_suret(b.d, "kevlar", v, .009)
		Ses.cal("metal", p, -5, 4)
		if vz < 50: kim.zirehe(.5 * m * v * v * 1.6, b); return false
		v = vz
	var yol := lp.distance_to(lc); var v2 := Maneler.qaliq_suret(b.d, "et", v, yol)
	var uc := lc
	if v2 <= 0: uc = lp + lyon * minf(Maneler.derinlik(b.d, "et", v), yol)
	var e := .5 * m * (v * v - v2 * v2); var canli: bool = not kim.beden.olu
	var o: Array[String] = kim.beden.yarala(hisse, lp, uc, e, b.d.cap, b.d.k_yumsaq)
	toz_at(p, -yon, "et", .55); Ses.cal("beden", p, 1, 6); if v2 > 60: toz_at(c, yon, "et", .7); qan_izi(c, yon)
	var mes: float = b.bas.distance_to(p); kim.vuruldu(b, String(z.name), hisse, o, b.v.normalized() * m * (v - v2), p, mes)
	if canli: deydi.emit(b.sahib, kim, hisse, o, mes)
	if canli and b.sahib == oyun.oyuncu:
		stat.deyen += 1; stat.uzaq = maxf(stat.uzaq, mes)
		for x in o: stat.orqan[x] = stat.orqan.get(x, 0) + 1
	b.v = yon * v2; b.p = c + yon * .003; b.bc *= .5
	return v2 > 45

## Zərbə yeri: toz, qırıq, qığılcım, palçıq fontanı, qan
func toz_at(p: Vector3, n: Vector3, mat: String, olcu := 1.0) -> void:
	var m := p.distance_to(Ses.dinleyici()); if m > 900: return
	var z: Array = ZERBE.get(mat, ZERBE.beton); var ust := Vector3.UP if absf(n.y) < .95 else Vector3.RIGHT; var b := Basis.looking_at(n, ust)
	var t := toz[ti]; ti = (ti + 1) % toz.size(); t.global_transform = Transform3D(b, p + n * .03); var k: ParticleProcessMaterial = t.process_material; var yer := mat in ["torpaq", "qum", "su"]
	var c: Color = z[0]; c.a = .85 if mat != "et" else .34; k.color = c; k.initial_velocity_max = (8.5 if yer else 6.0) * olcu; k.spread = 15 if yer else 30; k.scale_max = z[1] * olcu * 1.25; k.scale_min = z[1] * olcu * .5; k.gravity = Vector3(Balistika.kulek.x * .5, -1.6 if yer else -.15, Balistika.kulek.z * .5); t.restart()
	if z[3] > 0 and m < 160:
		var q := qir[qi]; qi = (qi + 1) % qir.size(); q.global_transform = Transform3D(b, p + n * .02); k = q.process_material; k.color = z[2]; k.scale_min = z[4] * .8 * olcu; k.scale_max = z[4] * 2.6 * olcu; k.initial_velocity_max = (7.5 if yer else 5.5) * minf(olcu, 1.5); k.spread = 22 if yer else 46; q.amount_ratio = clampf(z[3] * olcu * .7, .2, 1); q.restart()
	if mat == "et" and m < 120:
		var q := qan[qni]; qni = (qni + 1) % qan.size(); q.global_transform = Transform3D(b, p + n * .04); k = q.process_material; k.color = Color(.30, .025, .02, .85); k.initial_velocity_max = 3.5; k.scale_min = .35; k.scale_max = .9; q.restart()

func qigilcim(p: Vector3, n: Vector3) -> void:
	if p.distance_to(Ses.dinleyici()) > 250: return
	var q := qig[qgi]; qgi = (qgi + 1) % qig.size(); q.global_transform = Transform3D(Basis.looking_at(n, Vector3.UP if absf(n.y) < .95 else Vector3.RIGHT), p + n * .02); q.amount_ratio = randf_range(.35, 1); q.restart()
	if randf() < .4: alov.global_position = p + n * .15; alov.light_energy = maxf(alov.light_energy, .7)

static var _izt := {}
func izi(p: Vector3, n: Vector3, mat: String, cap: float) -> void:
	if mat in ["suse", "et", "su"]: return
	var f: String = {"polad": "metal", "agac": "agac", "kerpic": "kerpic", "torpaq": "torpaq", "qum": "torpaq"}.get(mat, "beton")
	if not _izt.has(f): _izt[f] = [load(FX + "iz_%s.png" % f), load(FX + "iz_%s_n.png" % f)]
	var d := desik[di]; di = (di + 1) % desik.size(); d.texture_albedo = _izt[f][0]; d.texture_normal = _izt[f][1]
	# betonda krater güllənin diametrindən 8-12 dəfə, metalda dəlik 1.2 dəfə böyükdür
	var o: float = cap * {"beton": 17.0, "kerpic": 18.0, "metal": 4.2, "agac": 7.0, "torpaq": 14.0}[f] * randf_range(.8, 1.25); _qoy(d, p, n, clampf(o, .024, .26))
func _qoy(d: Decal, p: Vector3, n: Vector3, o: float) -> void:
	d.size = Vector3(o, .10, o); d.visible = true; d.global_position = p; var y := n.normalized(); var x := y.cross(Vector3.UP if absf(y.y) < .9 else Vector3.RIGHT).normalized(); d.global_basis = Basis(x, y, x.cross(y)) * Basis(Vector3.UP, randf() * TAU)
## Bədəndən çıxan güllənin arxasındakı divara və ya yerə düşən qan
func qan_izi(p: Vector3, yon: Vector3) -> void:
	var h: Dictionary = oyun.xerite.isin(p, p + (yon + Vector3(randfn(0, .12), -.35, randfn(0, .12))).normalized() * 3.2); if h.is_empty(): return
	var d := qan_d[qdi]; qdi = (qdi + 1) % qan_d.size(); _qoy(d, h.position, h.normal, randf_range(.25, .75)); d.size.y = .25
