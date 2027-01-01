class_name Balistika
extends RefCounted
## Xarici ballistika: G7/G1 standart müqavimət əyriləri, hava sıxlığı, külək, cazibə.
## Bütün vahidlər SI: metr, saniyə, kiloqram.

const G := 9.80665
## Ballistik əmsal (lb/in²) -> kg/m²
const BC_SI := 703.0696

const G7 := [
	0.0,.1198, 0.5,.1194, 0.6,.1194, 0.7,.1202, 0.75,.1215, 0.8,.1242, 0.825,.1266, 0.85,.1306, 0.875,.1368,
	0.9,.1464, 0.925,.1660, 0.95,.2054, 0.975,.2993, 1.0,.3803, 1.025,.4015, 1.05,.4043, 1.075,.4034, 1.1,.4014,
	1.15,.3955, 1.2,.3884, 1.3,.3732, 1.4,.3580, 1.5,.3440, 1.6,.3315, 1.7,.3209, 1.8,.3117, 1.9,.3042, 2.0,.2980,
	2.2,.2864, 2.4,.2752, 2.6,.2643, 2.8,.2533, 3.0,.2424, 3.2,.2313, 3.4,.2205, 3.6,.2106, 4.0,.1935, 5.0,.1618]

const G1 := [
	0.0,.2629, 0.2,.2344, 0.4,.2104, 0.6,.2034, 0.7,.2165, 0.8,.2546, 0.85,.2901, 0.9,.3415, 0.95,.4084, 1.0,.4805,
	1.05,.5427, 1.1,.5883, 1.15,.6191, 1.2,.6393, 1.3,.6589, 1.4,.6621, 1.5,.6573, 1.6,.6474, 1.8,.6210, 2.0,.5934,
	2.2,.5695, 2.5,.5397, 3.0,.5133, 3.5,.5040, 4.0,.5006, 5.0,.4988]

## Qəlpə: nizamsız forma, demək olar sabit yüksək müqavimət (faktiki Cd)
const QELPE := [0.0,.80, 0.7,.85, 1.0,1.15, 1.4,1.25, 2.0,1.15, 5.0,1.05]

## Patronlar. k_sert: sərt maneədə güllənin əzilməsi (nüvəyə görə), k_yumsaq: toxumada aşma/fraqmentasiya.
const PATRON := {
	"5.56": {ad="5.56×45 mm (SS109 tipli)", kutle=.00402, cap=.00570, v0=900.0, bc=.151, eyri="G7", barit=.00170, k_sert=1.3, k_yumsaq=2.6},
	"7.62x39": {ad="7.62×39 mm (polad nüvəli)", kutle=.0079, cap=.00792, v0=715.0, bc=.138, eyri="G7", barit=.00160, k_sert=1.0, k_yumsaq=1.5},
	"7.62x51": {ad="7.62×51 mm (M80 tipli)", kutle=.0095, cap=.00782, v0=838.0, bc=.200, eyri="G7", barit=.00300, k_sert=2.0, k_yumsaq=1.7},
	".338": {ad=".338 LM 16.2 q (OTM)", kutle=.0162, cap=.00861, v0=905.0, bc=.322, eyri="G7", barit=.00620, k_sert=2.0, k_yumsaq=1.9},
	"7.62x54R": {ad="7.62×54R mm (LPS tipli)", kutle=.0096, cap=.00790, v0=845.0, bc=.190, eyri="G7", barit=.00310, k_sert=1.6, k_yumsaq=1.5},
	# zirehdeşən: volfram/polad nüvə. nuve: nüvənin kütlə və diametri, sərt maneəni nüvə deşir
	"5.56 AP": {ad="5.56×45 mm zirehdeşən (M995 tipli)", kutle=.0034, cap=.00570, v0=1013.0, bc=.148, eyri="G7", barit=.00175, k_sert=1.05, k_yumsaq=1.2, nuve=[.00235, .0045]},
	"7.62x39 AP": {ad="7.62×39 mm zirehdeşən (BZ tipli)", kutle=.0077, cap=.00792, v0=735.0, bc=.142, eyri="G7", barit=.00160, k_sert=1.0, k_yumsaq=1.2, nuve=[.0045, .0060]},
	"7.62x51 AP": {ad="7.62×51 mm zirehdeşən (M993 tipli)", kutle=.0082, cap=.00782, v0=930.0, bc=.189, eyri="G7", barit=.00310, k_sert=1.05, k_yumsaq=1.2, nuve=[.0059, .0056]},
	".338 AP": {ad=".338 LM zirehdeşən", kutle=.0161, cap=.00861, v0=900.0, bc=.280, eyri="G7", barit=.00620, k_sert=1.05, k_yumsaq=1.2, nuve=[.0092, .0066]},
	"9x19": {ad="9×19 mm", kutle=.0080, cap=.00902, v0=360.0, bc=.150, eyri="G1", barit=.00040, k_sert=2.4, k_yumsaq=1.3},
}

static var temperatur_c := 15.0
static var tezyiq_pa := 101325.0
static var kulek := Vector3.ZERO  ## m/s, havanın hərəkəti

static func hava_sixligi() -> float:
	return tezyiq_pa / (287.05 * (temperatur_c + 273.15))

static func ses_sureti() -> float:
	return 331.3 * sqrt(1.0 + temperatur_c / 273.15)

static func cd(eyri: String, mach: float) -> float:
	var t: Array = G7 if eyri == "G7" else (G1 if eyri == "G1" else QELPE)
	var n := t.size() / 2
	if mach >= t[(n - 1) * 2]: return t[(n - 1) * 2 + 1]
	var a := 0
	var b := n - 1
	while b - a > 1:
		var o := (a + b) >> 1
		if t[o * 2] <= mach: a = o
		else: b = o
	return lerpf(t[a * 2 + 1], t[b * 2 + 1], (mach - t[a * 2]) / (t[b * 2] - t[a * 2]))

## Havadakı təcil. bc_si: kg/m²; Fd/m = ρ·v²·Cd·π / (8·BC)
static func tecil(v: Vector3, bc_si: float, eyri: String, rho: float, ses: float) -> Vector3:
	var n := v - kulek
	var s := n.length()
	if s < .01: return Vector3(0, -G, 0)
	return n * (-rho * s * cd(eyri, s / ses) * PI / (8.0 * bc_si)) + Vector3(0, -G, 0)

## Orta nöqtə (RK2) addımı -> [yeni mövqe, yeni sürət]
static func addim(p: Vector3, v: Vector3, bc_si: float, eyri: String, dt: float) -> Array:
	var rho := hava_sixligi()
	var c := ses_sureti()
	var vm := v + tecil(v, bc_si, eyri, rho, c) * dt * .5
	return [p + vm * dt, v + tecil(vm, bc_si, eyri, rho, c) * dt]

## Atəş cədvəli: -z istiqamətində atış. [{m, v, t, dusme, yan}] düşmə lülə oxuna görə (m).
static func cedvel(patron: String, mesafeler: Array, v0 := 0.0) -> Array:
	var d: Dictionary = PATRON[patron]
	var p := Vector3.ZERO
	var v := Vector3(0, 0, -(v0 if v0 > 0.0 else d.v0))
	var t := 0.0
	var i := 0
	var out := []
	var dt := .002
	while i < mesafeler.size() and t < 12.0:
		if mesafeler[i] <= 0.0:
			out.append({m=0.0, v=v.length(), t=0.0, dusme=0.0, yan=0.0}); i += 1; continue
		var r := addim(p, v, d.bc * BC_SI, d.eyri, dt)
		var pn: Vector3 = r[0]
		while i < mesafeler.size() and -pn.z >= mesafeler[i]:
			var f: float = (mesafeler[i] + p.z) / (p.z - pn.z)
			var q := p.lerp(pn, f)
			out.append({m=mesafeler[i], v=v.lerp(r[1], f).length(), t=t + dt * f, dusme=q.y, yan=q.x}); i += 1
		p = pn; v = r[1]; t += dt
	return out

## Nişangahın sıfırlanması üçün lülənin nişan xəttinə bucağı (radian)
static func sifir_bucagi(patron: String, mesafe: float, nisan_hund := .065) -> float:
	var saxla := kulek
	kulek = Vector3.ZERO
	var c := cedvel(patron, [mesafe])
	kulek = saxla
	if c.is_empty(): return 0.0
	return atan2(nisan_hund - c[0].dusme, mesafe)

## Atıcının azad geri təpmə impulsu (N·s): güllə + barıt qazları. qaz: susdurucu/kompensator < 1.
static func tepme_impulsu(patron: String, qaz := 1.0) -> float:
	var d: Dictionary = PATRON[patron]
	return d.kutle * d.v0 + d.barit * 1.6 * d.v0 * qaz
