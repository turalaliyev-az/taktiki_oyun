class_name Maneler
extends RefCounted
## Terminal ballistika. Ponsele tənliyi: m·dv/dt = -A·k·(a + ½ρv²)
## a: materialın möhkəmliyi (Pa), ρ: sıxlığı. Rikoşet bucağı səthlə güllə arasındakı kritik bucaqdır (dərəcə).

const M := {
	"polad": {ad="polad", a=2.75e9, rho=7850.0, rikoset=17.0, sert=true, ses="metal", rem=Color(.32,.33,.35)},
	"beton": {ad="beton", a=3.9e8, rho=2350.0, rikoset=13.0, sert=true, ses="das", rem=Color(.60,.59,.56)},
	"kerpic": {ad="kərpic", a=1.4e8, rho=1900.0, rikoset=11.0, sert=true, ses="das", rem=Color(.62,.42,.33)},
	"agac": {ad="taxta", a=2.9e7, rho=500.0, rikoset=6.0, sert=false, ses="agac", rem=Color(.45,.33,.21)},
	"suse": {ad="şüşə", a=1.0e8, rho=2500.0, rikoset=5.0, sert=false, ses="suse", rem=Color(.7,.85,.85)},
	"torpaq": {ad="torpaq", a=3.0e7, rho=1600.0, rikoset=9.0, sert=true, ses="torpaq", rem=Color(.42,.35,.25)},
	"qum": {ad="qum kisəsi", a=3.0e7, rho=1600.0, rikoset=5.0, sert=true, ses="torpaq", rem=Color(.60,.53,.38)},
	"su": {ad="su", a=1.0e5, rho=1000.0, rikoset=6.0, sert=false, ses="su", rem=Color(.7,.8,.85)},
	"et": {ad="toxuma", a=1.0e6, rho=1050.0, rikoset=2.0, sert=false, ses="beden", rem=Color(.35,.10,.09)},
	"sumuk": {ad="sümük", a=1.2e8, rho=1800.0, rikoset=5.0, sert=false, ses="beden", rem=Color(.35,.10,.09)},
	"zireh": {ad="zireh lövhəsi", a=1.95e9, rho=3000.0, rikoset=12.0, sert=true, ses="metal", rem=Color(.3,.3,.3)},
	"kevlar": {ad="dəbilqə", a=6.5e8, rho=1400.0, rikoset=16.0, sert=true, ses="metal", rem=Color(.3,.3,.3)},
}

static func k(patron: Dictionary, mat: String) -> float:
	if M[mat].sert: return patron.k_sert
	if mat == "et" or mat == "su": return patron.k_yumsaq
	return 1.0

static func _uzunluq(p: Dictionary, mat: String) -> float:
	if p.has("nuve") and M[mat].sert: return p.nuve[0] / (M[mat].rho * PI * p.nuve[1] * p.nuve[1] * .25 * k(p, mat))
	var sahe: float = PI * p.cap * p.cap * .25
	return p.kutle / (M[mat].rho * sahe * k(p, mat))

## v sürətində maksimal deşmə dərinliyi (m)
static func derinlik(p: Dictionary, mat: String, v: float) -> float:
	return _uzunluq(p, mat) * log(1.0 + .5 * M[mat].rho * v * v / M[mat].a)

## Qalınlığı keçdikdən sonra qalan sürət; 0 = ilişib qaldı
static func qaliq_suret(p: Dictionary, mat: String, v: float, qalinliq: float) -> float:
	var ab: float = M[mat].a / (.5 * M[mat].rho)
	var v2 := (v * v + ab) * exp(-qalinliq / _uzunluq(p, mat)) - ab
	return sqrt(v2) if v2 > 0.0 else 0.0
