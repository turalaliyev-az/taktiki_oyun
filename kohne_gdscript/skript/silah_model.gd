class_name SilahModel
extends RefCounted
## Silahların göstəriciləri və real ölçülü modelləri. Lülə -z, lülə oxu y = 0.
## J: silah+qol+gövdənin effektiv ətalət momenti (kq·m²), qol: lülə oxunun çiyin dayağından hündürlüyü (m)
## nh: nişan xəttinin lülədən hündürlüyü, goz: gözün silah üzrə z yeri, but: qundağın sonu, yol: sürgünün gedişi

const S := {
	"M4A1": {fayl="m4", patron="5.56", kutle=3.4, tempo=720, daraq=30, daraq_say=6, moa=2.0, optik="kolimator", boyut=1.0, J=.34, qol=.040, qaz=.9, avto=true, sifir=100, nh=.068, goz=.135, but=.34, yol=.068, doldur=2.3, bos=2.8, tesvir="Avtomat, kollimator nişangah. Yüngül və dəqiq, zəif təpmə."},
	"AKM": {fayl="akm", patron="7.62x39", kutle=3.7, tempo=600, daraq=30, daraq_say=6, moa=3.2, optik="mexaniki", boyut=1.0, J=.34, qol=.057, qaz=.8, avto=true, sifir=100, nh=.0475, goz=.23, but=.42, yol=.075, doldur=2.6, bos=3.3, tesvir="Avtomat, mexaniki nişangah. Güclü təpmə, taxta və kərpici yaxşı deşir."},
	"M110": {fayl="m110", patron="7.62x51", kutle=4.9, tempo=600, daraq=20, daraq_say=5, moa=1.0, optik="optika", boyut=6.0, J=.46, qol=.045, qaz=.8, avto=false, sifir=200, nh=.076, goz=.17, but=.38, yol=.075, doldur=2.5, bos=3.0, tesvir="Yarımavtomat, 6x optika. 800 m-ə qədər dəqiq."},
	"AWM": {fayl="awm", patron=".338", kutle=6.9, tempo=40, daraq=5, daraq_say=6, moa=.5, optik="optika", boyut=12.0, J=.75, qol=.04, qaz=.45, avto=false, surgulu=true, sifir=300, nh=.082, goz=.24, but=.44, yol=.095, doldur=3.0, bos=4.2, tesvir="Snayper, sürgülü, 12x optika. 1200 m və daha uzaq."},
	"Mosin": {fayl="mosin", patron="7.62x54R", kutle=4.3, tempo=34, daraq=5, daraq_say=5, moa=1.6, optik="optika", boyut=3.5, J=.55, qol=.05, qaz=1.0, avto=false, surgulu=true, sifir=200, nh=.034, goz=.20, but=.44, yol=.08, doldur=3.2, bos=4.4, tesvir="Köhnə sürgülü tüfəng, 3.5x optika."},
	"P38": {fayl="tapanca", patron="9x19", kutle=.96, tempo=420, daraq=8, daraq_say=3, moa=5.0, optik="mexaniki", boyut=1.0, J=.062, qol=.05, qaz=1.0, avto=false, tapanca=true, sifir=50, nh=.0155, goz=.43, but=.05, yol=.035, doldur=1.7, bos=2.1, tesvir="Tapança, 8 patron."},
}
const ESAS := ["M4A1", "AKM", "M110", "AWM"]
const NOKTE := {   # modeldə nöqtəsi olmayan silahlar üçün
	"tapanca": {agiz=Vector3(0, 0, -.176), sag_el=Vector3(0, -.068, .012), sol_el=Vector3(0, -.082, .002), gilz=Vector3(.012, .012, -.03), daraq_yeri=Vector3(0, -.10, .005)},
	"mosin": {agiz=Vector3(0, 0, -.79), sag_el=Vector3(0, -.05, .175), sol_el=Vector3(0, -.035, -.20), gilz=Vector3(.02, .012, .0), daraq_yeri=Vector3(0, -.075, .01)}}
static var _sehne := {}

static func sehne(f: String) -> PackedScene:
	if not _sehne.has(f): _sehne[f] = load("res://model/silah/%s.glb" % f)
	return _sehne[f]

## Modeli v düyünü altında yaradır -> {hissə adı: Node3D, nöqtə adı: Vector3}
static func yarat(v: Node3D, ad: String) -> Dictionary:
	var d: Dictionary = S[ad]; var s: Node3D = sehne(d.fayl).instantiate(); v.add_child(s); var h := {kok=s}
	for n in s.find_children("*", "Node3D", true, false):
		var a := String(n.name)
		if n is MeshInstance3D: h[a] = n; _materialla(n)
		elif a in ["agiz", "nisan", "sag_el", "sol_el", "gilz", "daraq_yeri"]: h[a] = n.position
	if NOKTE.has(d.fayl): h.merge(NOKTE[d.fayl])
	if d.fayl == "tapanca": h.daraq.position += Vector3(0, -.002, -.10)
	h.sol_el = Vector3(h.sol_el.x, h.sol_el.y, maxf(h.sol_el.z, -.17))
	for a in ["surgu", "cekme", "daraq", "tetik"]: if h.has(a): h[a + "0"] = h[a].transform
	return h
## Silah səthləri: rəng (sRGB), metallik, kobudluq, dənəvərlik, kənar sürtünməsi, taxta damarı, sürtünən yerin rəngi
const SETH := {
	"metal": [Color(.235, .235, .240), .45, .42, .15, .75, 0.0, Color(.62, .62, .63)], "metal_k": [Color(.44, .44, .45), .85, .34, .1, .5, 0.0, Color(.72, .72, .72)],
	"alum": [Color(.212, .214, .219), .15, .50, .25, .62, 0.0, Color(.60, .60, .61)], "alum_k": [Color(.36, .36, .37), .5, .42, .2, .5, 0.0, Color(.68, .68, .68)],
	"polimer": [Color(.200, .200, .196), 0.0, .66, .9, .10, 0.0, Color(.34, .34, .33)], "polimer_k": [Color(.255, .255, .25), 0.0, .56, .7, .1, 0.0, Color(.36, .36, .35)], "rezin": [Color(.15, .15, .15), 0.0, .85, .8, 0.0, 0.0, Color(.3, .3, .3)],
	"tan": [Color(.55, .475, .37), .05, .60, .6, .28, 0.0, Color(.64, .60, .53)], "tan_k": [Color(.62, .55, .44), .1, .52, .4, .3, 0.0, Color(.66, .62, .56)],
	"taxta": [Color(.46, .245, .125), 0.0, .38, .1, .30, 1.0, Color(.60, .40, .24)], "taxta_k": [Color(.52, .32, .18), 0.0, .38, .1, .3, 1.0, Color(.62, .44, .28)]}
static var _duz := {}; static var _kuy: NoiseTexture2D
static func _materialla(m: MeshInstance3D) -> void:
	for i in m.mesh.get_surface_count():
		var k: Material = m.mesh.surface_get_material(i); if not k is StandardMaterial3D: continue
		var a := k.resource_name.get_slice(".", 0)
		if a == "suse":   # nişangah şüşəsi şəffafdır
			if _duz.has(k): continue
			_duz[k] = true; k.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA; k.albedo_color = Color(.10, .14, .16, .10); k.metallic = 0; k.roughness = .08; k.metallic_specular = .3
		elif SETH.has(a):
			if not _duz.has(a):
				if _kuy == null: _kuy = NoiseTexture2D.new(); _kuy.width = 512; _kuy.height = 512; _kuy.seamless = true; _kuy.generate_mipmaps = true; var f := FastNoiseLite.new(); f.frequency = .022; f.fractal_octaves = 5; _kuy.noise = f
				var q: Array = SETH[a]; var s := ShaderMaterial.new(); s.shader = load("res://seyder/silah.gdshader"); s.set_shader_parameter("kuy", _kuy)
				for x in [["reng", q[0]], ["metal", q[1]], ["kobud", q[2]], ["dene", q[3]], ["asinma", q[4]], ["damar", q[5]], ["alt_reng", q[6]], ["alt_metal", .85 if q[1] > 0.0 else 0.0], ["kenar", 1.0 if a.ends_with("_k") else 0.0]]: s.set_shader_parameter(x[0], x[1])
				_duz[a] = s
			m.set_surface_override_material(i, _duz[a])

## Gilz modeli
static var _gilz := {}
static func gilz(patron: String) -> Mesh:
	var f: String = {"5.56": "p556", "7.62x39": "p762x39", "7.62x51": "p762x51", "7.62x54R": "p762x51", ".338": "p338", "9x19": "p9"}[patron.trim_suffix(" AP")]
	if not _gilz.has(f): var s: Node = sehne(f).instantiate(); _gilz[f] = s.find_children("*", "MeshInstance3D", true, false)[0].mesh; s.free()
	return _gilz[f]

static func patronlar(ad: String) -> Array:   ## mümkün güllə növləri
	var p: String = S[ad].patron; return [p, p + " AP"] if Balistika.PATRON.has(p + " AP") else [p]
