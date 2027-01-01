class_name ManeeStansiyasi
extends Node3D
## Düşmənin REB stansiyası (maneə generatoru). Aparat blokunu güllə, partlayış və ya yerləşdirilən yük dağıdır.
var isleyir := true
var can := 3
var oyun: Node
signal sondu

func _ready() -> void:
	var m: Dictionary = oyun.xerite.materiallar
	var b: StaticBody3D = oyun.xerite.qutu(global_position + Vector3(0, .75, 0), Vector3(1.1, 1.5, .8), "polad", "polad"); b.set_meta("hedef", self); b.set_meta("yekpare", true)
	var gor := func(tir: Array, mat: String) -> void: var mi := MeshInstance3D.new(); mi.mesh = Muhit.tirler(tir); mi.material_override = m[mat]; add_child(mi)
	# üçbucaqlı qəfəs dirək (10 m) və dartma trosları
	var d := []; var k := []; var ku := Vector3(0, 0, -.95); var H := 10.0
	for i in 3: k.append(ku + Vector3(cos(TAU * i / 3), 0, sin(TAU * i / 3)) * .20); d.append([k[i], k[i] + Vector3(0, H, 0), .035])
	for j in 25: for i in 3: d.append([k[i] + Vector3(0, j * .4, 0), k[(i + 1) % 3] + Vector3(0, (j + 1) * .4, 0), .012]); d.append([k[i] + Vector3(0, j * .4, 0), k[(i + 1) % 3] + Vector3(0, j * .4, 0), .012])
	gor.call(d, "cerceve"); var tr := []
	for i in 3: var a := TAU * i / 3 + .5; for h in [5.0, 9.4]: tr.append([ku + Vector3(cos(a), 0, sin(a)) * 3.0, ku + Vector3(0, h, 0), .010])
	# loqoperiodik antenalar (müxtəlif diapazonlar) və şaquli antenalar
	var an := []
	for i in 3:
		var a := TAU * i / 3 + .2; var o := Vector3(cos(a), 0, sin(a)); var y := Vector3(0, 9.7 - i * .75, 0) + ku; an.append([y, y + o * 1.7, .035])
		for j in 11: var L := .62 * pow(.86, j); an.append([y + o * (.25 + 1.4 * (1 - pow(.86, j)) / .81) - Vector3(0, L, 0), y + o * (.25 + 1.4 * (1 - pow(.86, j)) / .81) + Vector3(0, L, 0), .010])
	for i in 4: var a := TAU * i / 4; an.append([Vector3(cos(a) * .45, 1.5, sin(a) * .30), Vector3(cos(a) * .47, 3.4, sin(a) * .32), .014])
	an.append([ku + Vector3(0, H, 0), ku + Vector3(0, H + 2.4, 0), .022]); gor.call(an, "polad"); gor.call(tr, "qara")
	# aparat bloku: üz paneli, ventilyasiya, kabellər
	var p := []
	for i in 4: p.append([Vector3(-.48, .38 + i * .32, .405), Vector3(.48, .38 + i * .32, .405), .025]); for x in [-.33, -.11, .11, .33]: p.append([Vector3(x, .46 + i * .32, .40), Vector3(x, .46 + i * .32, .43), .05])
	for s in [-1, 1]: p.append([Vector3(s * .50, .1, .41), Vector3(s * .50, 1.45, .41), .035])
	p.append([Vector3(.2, .05, -.4), ku + Vector3(0, .05, 0), .05]); p.append([Vector3(.56, .5, 0), Vector3(1.5, .03, .4), .04]); gor.call(p, "qara")
	var g := func(c: Vector3, s: Vector3, mat: String) -> void: oyun.xerite._gor(self, c, s, mat)
	g.call(Vector3(1.75, .45, .45), Vector3(1.1, .75, .65), "polad2"); g.call(Vector3(1.75, .05, .45), Vector3(1.3, .10, .75), "qara"); g.call(Vector3(2.05, .98, .30), Vector3(.07, .45, .07), "qara")   # generator

func vuruldu(b: Dictionary) -> void:
	if Maneler.derinlik(b.d, "polad", b.v.length()) > .003: can -= 1; if can <= 0: son()
func dalga(kpa: float) -> void: if kpa > 90: son()
func son() -> void:
	if not isleyir: return
	isleyir = false; oyun.gulleler.toz_at(global_position + Vector3(0, 1.5, 0), Vector3.UP, "polad", 3); sondu.emit()
