class_name Beden
extends RefCounted
## İnsan anatomiyası: orqanlar bədən zonasının daxilində həndəsi olaraq yerləşir (seqment + radius, metr).
## Güllə kanalı ilə orqan arasındakı məsafə real hesablanır, yara da ona görə yaranır.
## Qan itkisi l/dəq; -z ön, +x sağ tərəf.

const ORQAN := {
	"bas": [
		{ad="beyin", a=Vector3(0,.03,-.03), b=Vector3(0,.03,.04), r=.062, el=.7, qan=.6, t="beyin"},
		{ad="beyin kötüyü", a=Vector3(0,-.05,.03), b=Vector3(0,-.01,.03), r=.018, el=.6, qan=.3, t="ani"},
		{ad="üz sümükləri", a=Vector3(0,-.05,-.06), b=Vector3(0,-.02,-.07), r=.045, el=.1, qan=.25, t="agri"}],
	"boyun": [
		{ad="yuxu arteriyası", a=Vector3(-.035,-.05,-.015), b=Vector3(-.035,.05,-.015), r=.006, el=.25, qan=1.4, t="arteriya"},
		{ad="yuxu arteriyası", a=Vector3(.035,-.05,-.015), b=Vector3(.035,.05,-.015), r=.006, el=.25, qan=1.4, t="arteriya"},
		{ad="boyun fəqərələri", a=Vector3(0,-.05,.025), b=Vector3(0,.05,.025), r=.018, el=.15, qan=.1, t="ani"},
		{ad="nəfəs borusu", a=Vector3(0,-.05,-.035), b=Vector3(0,.05,-.035), r=.011, el=.1, qan=.1, t="nefes"}],
	"sine": [
		{ad="ürək", a=Vector3(-.015,.01,-.03), b=Vector3(-.045,-.05,-.045), r=.040, el=.45, qan=3.5, t="urek"},
		{ad="aorta", a=Vector3(-.005,.10,.02), b=Vector3(-.01,-.16,.045), r=.013, el=.3, qan=4.0, t="arteriya"},
		{ad="sağ ağciyər", a=Vector3(.085,.08,0), b=Vector3(.09,-.09,.01), r=.062, el=.12, qan=.40, t="nefes"},
		{ad="sol ağciyər", a=Vector3(-.09,.08,.01), b=Vector3(-.10,-.09,.02), r=.056, el=.12, qan=.38, t="nefes"},
		{ad="onurğa", a=Vector3(0,-.17,.078), b=Vector3(0,.17,.07), r=.019, el=.12, qan=.15, t="onurga"}],
	"qarin": [
		{ad="qaraciyər", a=Vector3(.09,.09,-.02), b=Vector3(.02,.08,-.045), r=.052, el=.6, qan=1.0, t="agri"},
		{ad="dalaq", a=Vector3(-.10,.08,.03), b=Vector3(-.09,.05,.03), r=.030, el=.6, qan=.7, t="agri"},
		{ad="böyrək", a=Vector3(.065,.05,.05), b=Vector3(.065,-.02,.05), r=.028, el=.5, qan=.5, t="agri"},
		{ad="qarın aortası", a=Vector3(0,.13,.04), b=Vector3(0,-.05,.045), r=.011, el=.3, qan=3.5, t="arteriya"},
		{ad="bağırsaq", a=Vector3(-.05,-.03,-.03), b=Vector3(.05,-.03,-.03), r=.065, el=.15, qan=.18, t="agri"},
		{ad="onurğa", a=Vector3(0,.14,.07), b=Vector3(0,-.12,.07), r=.021, el=.12, qan=.15, t="onurga"},
		{ad="çanaq sümüyü", a=Vector3(-.11,-.08,.02), b=Vector3(.11,-.08,.02), r=.030, el=.1, qan=.45, t="ayaq"}],
	"bazu": [
		{ad="bazu arteriyası", a=Vector3(.012,.13,.01), b=Vector3(.012,-.13,.0), r=.004, el=.2, qan=.45, t="arteriya"},
		{ad="bazu sümüyü", a=Vector3(0,.14,0), b=Vector3(0,-.14,0), r=.012, el=.12, qan=.08, t="qol"}],
	"said": [{ad="said sümükləri", a=Vector3(0,.12,0), b=Vector3(0,-.12,0), r=.015, el=.12, qan=.10, t="qol"}],
	"bud": [
		{ad="bud arteriyası", a=Vector3(.02,.20,-.035), b=Vector3(.02,-.18,.03), r=.0055, el=.25, qan=1.3, t="arteriya"},
		{ad="bud sümüyü", a=Vector3(0,.20,0), b=Vector3(0,-.20,0), r=.015, el=.12, qan=.25, t="ayaq"}],
	"baldir": [{ad="baldır sümüyü", a=Vector3(0,.18,-.01), b=Vector3(0,-.18,-.01), r=.018, el=.12, qan=.12, t="ayaq"}],
}
const HISSE_AD := {bas="baş", boyun="boyun", sine="sinə", qarin="qarın", bazu="bazu", said="said", bud="bud", baldir="baldır"}

var qan := 5.0
var yaralar: Array[Dictionary] = []
var agri := 0.0
var sok := 0.0             ## kəskin zərbə, tez keçir
var urek_t := -1.0         ## ürək zədəsindən sonra huşun qaldığı saniyələr
var olu := false
var huşsuz := false
var iflic := false
var ayaq := 1.0
var qol := 1.0
var nefes := 1.0
var sebeb := ""
var qulaq := 0.0           ## müvəqqəti karlıq (s)

## Lokal kanal a->b, verilən enerji (J) -> zədələnmiş orqanların adları
func yarala(hisse: String, a: Vector3, b: Vector3, enerji: float, cap: float, ksert := 1.0) -> Array[String]:
	var uz := maxf(a.distance_to(b), .02)
	# Müvəqqəti boşluğun radiusu: π·r²·P = dE/dx, P ≈ 1 MPa
	var bosluq := sqrt(enerji / uz / (PI * 1.0e6))
	var adlar: Array[String] = []
	var axin := .03 + .00006 * enerji
	for o in ORQAN[hisse]:
		var q := Geometry3D.get_closest_points_between_segments(a, b, o.a, o.b)
		if q[0].distance_to(q[1]) > o.r + cap * .5 * ksert + bosluq * o.el: continue
		if not adlar.has(o.ad): adlar.append(o.ad)
		axin += o.qan
		match o.t:
			"ani": _ol(o.ad)
			"beyin":
				if enerji > 60: _ol("beyin")
				else: huşsuz = true
			"urek": if urek_t < 0: urek_t = randf_range(5, 11)
			"onurga": iflic = true; ayaq = 0.0; agri += .3
			"ayaq": ayaq = minf(ayaq, .15) if hisse != "qarin" else minf(ayaq, .3); agri += .3
			"qol": qol *= .35; agri += .25
			"nefes": nefes *= .55; agri += .15
			"agri": agri += .3
	if hisse in ["bud", "baldir"]: ayaq = minf(ayaq, .6)
	if hisse in ["bazu", "said"]: qol = minf(qol, .65)
	yaralar.append({hisse=hisse, organ=adlar, axin=axin, sarildi=false})
	agri = minf(agri + .15 + enerji / 4000.0, 1.2)
	sok = minf(sok + .2 + enerji / 1100.0, 1.5)
	return adlar

func zirehe_deydi(enerji: float) -> void:
	agri = minf(agri + enerji / 14000.0, 1.0); sok = minf(sok + enerji / 3500.0, 1.2)

## Zərbə dalğası (kPa). Hədlər: qulaq 35, ağciyər 100, ölümcül ~400
func dalga(kpa: float) -> void:
	if kpa > 20: qulaq = maxf(qulaq, minf(kpa / 6.0, 40.0)); sok = minf(sok + kpa / 120.0, 1.5)
	if kpa > 100: nefes *= .5; yaralar.append({hisse="sine", organ=["ağciyər barotravması"], axin=.5, sarildi=false}); agri = 1.0
	if kpa > 200 and randf() < (kpa - 200) / 250.0: _ol("zərbə dalğası")

func _ol(s: String) -> void:
	if not olu: olu = true; sebeb = s

func axin() -> float:
	var s := 0.0
	for y in yaralar: s += y.axin
	return s

func yenile(dt: float) -> void:
	if olu: return
	qan -= axin() * pow(qan / 5.0, 2) * dt / 60.0
	agri = maxf(agri - dt * .006, minf(.12 * yaralar.size(), .6))
	sok = maxf(sok - dt * .22, 0)
	qulaq = maxf(qulaq - dt, 0)
	if urek_t >= 0:
		urek_t -= dt
		if urek_t < 0: huşsuz = true; _ol("ürək")
	if qan < 2.9: huşsuz = true
	if qan < 2.4: _ol("qan itkisi")

## Döyüş qabiliyyəti 0..1
func gucu() -> float:
	if olu or huşsuz: return 0.0
	return clampf(1.0 - agri * .45, .2, 1) * clampf((qan - 2.6) / 1.6, .1, 1) * lerpf(.6, 1, nefes)

## Ən çox qanaxan sarınmamış yara
func sarinacaq() -> Dictionary:
	var e := {}
	for y in yaralar: if not y.sarildi and (e.is_empty() or y.axin > e.axin): e = y
	return e

func sari(y: Dictionary) -> void:
	y.sarildi = true
	y.axin *= .04 if y.hisse in ["bazu", "said", "bud", "baldir"] else .4  # turniket / basma sarğısı
