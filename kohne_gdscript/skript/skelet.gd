class_name Skelet
extends RefCounted
## İnsan skeleti üzərində hesab: düz kinematika, iki sümüklü qol/ayaq həlli, ovuc və barmaqlar.
## Skelet fəzası: üz +z, yuxarı +y, personajın solu +x.

const ESAS := ["Pelvis", "Spine", "Spine1", "Spine2", "Neck", "Head", "L Clavicle", "L UpperArm", "L Forearm", "L Hand", "R Clavicle", "R UpperArm", "R Forearm", "R Hand", "L Thigh", "L Calf", "L Foot", "L Toe0", "R Thigh", "R Calf", "R Foot", "R Toe0"]
var sk: Skeleton3D
var ix := {}                 ## qısa ad -> sümük nömrəsi
var sira: Array[int] = []; var val: Array[int] = []
var g: Array[Transform3D] = []; var r: Array[Transform3D] = []   ## cari və sakit qlobal vəziyyətlər
var el := {}                 ## "L"/"R" -> ovucun sakit bazası

func _init(s: Skeleton3D) -> void:
	sk = s; g.resize(s.get_bone_count()); r.resize(s.get_bone_count()); val.resize(s.get_bone_count())
	for i in s.get_bone_count(): r[i] = s.get_bone_global_rest(i); g[i] = r[i]; val[i] = s.get_bone_parent(i)
	for a in ESAS: var i := s.find_bone("Bip01 " + a); ix[a] = i; sira.append(i)
	for k in ["L", "R"]:
		var h := r[ix[k + " Hand"]].origin; var f := Vector3.ZERO
		for n in [1, 2, 3]: f += r[s.find_bone("Bip01 %s Finger%d" % [k, n])].origin - h
		f = f.normalized(); var t := r[s.find_bone("Bip01 %s Finger1" % k)].origin - r[s.find_bone("Bip01 %s Finger4" % k)].origin; t = (t - f * t.dot(f)).normalized()
		var o := t.cross(f) if k == "R" else f.cross(t); el[k] = Basis(f, o, f.cross(o))

func oxu() -> void:
	for i in sira: g[i] = (g[val[i]] if val[i] >= 0 else Transform3D()) * sk.get_bone_pose(i)

func ferq(a: String) -> Basis: return g[ix[a]].basis * r[ix[a]].basis.inverse()   ## sakit haldan qlobal fırlanma

## Sümüyün qlobal fırlanmasını qoy; uşaqların mövqeyi oxu() və ya yer() ilə yenilənir
func qur(a: String, b: Basis) -> void:
	var i: int = ix[a]; var v: int = val[i]; var p := g[v] if v >= 0 else Transform3D()
	b = b.orthonormalized(); sk.set_bone_pose_rotation(i, (p.basis.orthonormalized().inverse() * b).get_rotation_quaternion()); g[i] = Transform3D(b, p * sk.get_bone_pose_position(i))
func yer(a: String) -> void: var i: int = ix[a]; g[i] = g[val[i]] * sk.get_bone_pose(i)

static func _cerceve(x: Vector3, y: Vector3) -> Basis:
	x = x.normalized(); y = (y - x * y.dot(x)).normalized(); return Basis(x, y, x.cross(y))

## İki sümüklü həll. a,b,c: sümük adları, h: hədəf (skelet fəzası), qutb: dirsək/diz istiqaməti
func iki(a: String, b: String, c: String, h: Vector3, qutb: Vector3, menteshe := Vector3.ZERO) -> void:
	var ra := r[ix[a]].origin; var rb := r[ix[b]].origin; var rc := r[ix[c]].origin
	var l1 := ra.distance_to(rb); var l2 := rb.distance_to(rc); var s := g[ix[a]].origin; var d := h - s; var m := clampf(d.length(), absf(l1 - l2) + .02, (l1 + l2) * .998); d = d.normalized()
	var ca := clampf((l1 * l1 + m * m - l2 * l2) / (2 * l1 * m), -1, 1); var q := (qutb - d * qutb.dot(d)).normalized()
	var e := s + d * (l1 * ca) + q * (l1 * sqrt(1 - ca * ca)); var w := s + d * m
	var d1 := (e - s).normalized(); var d2 := (w - e).normalized(); var n := d1.cross(d2); n = n.normalized() if n.length_squared() > 1e-6 else d.cross(-q).normalized()
	var rn := menteshe if menteshe != Vector3.ZERO else (rb - ra).cross(rc - rb)
	qur(a, _cerceve(d1, n) * _cerceve(rb - ra, rn).transposed() * r[ix[a]].basis); yer(b)
	qur(b, _cerceve(d2, n) * _cerceve(rc - rb, rn).transposed() * r[ix[b]].basis); yer(c)

## Ovucu nöqtəyə qoy. p: tutulan nöqtə, f: barmaq istiqaməti, o: ovucun baxdığı tərəf (hamısı skelet fəzasında)
func tut(k: String, p: Vector3, f: Vector3, o: Vector3, dirsek: Vector3, qalinliq := .026) -> void:
	var h := _cerceve(f, o); f = h.x; o = h.y; var bilek := p - f * .082 - o * qalinliq
	# çatmırsa kürək irəli gəlir (real çiyin 6-8 sm irəli çıxa bilir)
	var ua: int = ix[k + " UpperArm"]; var uz := .553; var yerli := sk.get_bone_rest(ua).origin; sk.set_bone_pose_position(ua, yerli); yer(k + " UpperArm")
	var v := bilek - g[ua].origin; var art := v.length() - uz
	if art > 0: var c := g[val[ua]]; sk.set_bone_pose_position(ua, yerli + c.basis.inverse() * (v.normalized() * minf(art + .004, .10))); yer(k + " UpperArm")
	iki(k + " UpperArm", k + " Forearm", k + " Hand", bilek, dirsek)
	var bh := h * (el[k] as Basis).transposed() * r[ix[k + " Hand"]].basis
	# said biləyin burulmasının yarısını götürür
	var fi: int = ix[k + " Forearm"]; var ox := (g[ix[k + " Hand"]].origin - g[fi].origin).normalized(); var tb := bh * r[ix[k + " Hand"]].basis.inverse() * r[fi].basis; var dq := (tb * g[fi].basis.inverse()).get_rotation_quaternion()
	var bur := 2.0 * atan2(Vector3(dq.x, dq.y, dq.z).dot(ox), dq.w); bur = wrapf(bur, -PI, PI); qur(k + " Forearm", Basis(ox, clampf(bur * .5, -1.2, 1.2)) * g[fi].basis); yer(k + " Hand"); qur(k + " Hand", bh)

## Barmaqları bük. q: [baş, şəhadət, orta, adsız, çeçələ] hər oynağın radianı
func barmaq(k: String, q: Array) -> void:
	var h: Basis = el[k]; var ox := h.x.cross(h.y)
	for n in 5: for j in 3:
		var i := sk.find_bone("Bip01 %s Finger%d%s" % [k, n, "" if j == 0 else str(j)]); var x := ox
		if n == 0: var s := sk.find_bone("Bip01 %s Finger02" % k); x = (r[s].origin - r[sk.find_bone("Bip01 %s Finger0" % k)].origin).normalized().cross((h.y + h.x * .8).normalized()).normalized()
		sk.set_bone_pose_rotation(i, sk.get_bone_rest(i).basis.get_rotation_quaternion() * Quaternion((r[i].basis.inverse() * x).normalized(), q[n] * (1.0 if n == 0 or j > 0 else .75)))
