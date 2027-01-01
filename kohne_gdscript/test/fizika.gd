extends SceneTree
var sehv := 0
func yoxla(ad: String, deyer: float, ist: float, tol: float) -> void:
	var f := absf(deyer - ist) / absf(ist)
	if f > tol: sehv += 1
	print("%s %-46s hesab %9.2f  istinad %9.2f  fərq %5.1f%%" % ["OK  " if f <= tol else "SƏHV", ad, deyer, ist, f * 100])

func _init() -> void:
	print("-- .338 Scenar 16.2 q, V0=905 (Lapua 2011 kataloqu)")
	var mes := [0, 100, 300, 600, 900, 1200, 1500]
	var v_ist := [905, 856, 762, 631, 513, 409, 328]
	var d_ist := [0, 0, -.336, -2.165, -6.238, -13.721, -26.585]
	var c := Balistika.cedvel(".338", mes)
	var h := .05
	var buc: float = (h - c[1].dusme) / 100.0
	for i in mes.size():
		if i > 0: yoxla("sürət %d m" % mes[i], c[i].v, v_ist[i], .04)
		if i > 1: yoxla("düşmə %d m (100 m sıfır)" % mes[i], c[i].dusme + buc * mes[i] - h, d_ist[i], .07)
	print("-- Deşmə")
	var P: Dictionary = Balistika.PATRON
	var vv := func(p: String, m: float) -> float: return Balistika.cedvel(p, [m])[0].v
	yoxla("M80 -> polad, 620 m (NATO 3.45 mm)", Maneler.derinlik(P["7.62x51"], "polad", vv.call("7.62x51", 620.0)) * 1000, 3.45, .2)
	yoxla("M993 zirehdeşən -> polad, 100 m (18 mm)", Maneler.derinlik(P["7.62x51 AP"], "polad", vv.call("7.62x51 AP", 100.0)) * 1000, 18.0, .25)
	yoxla("M995 zirehdeşən -> polad, 100 m (12 mm)", Maneler.derinlik(P["5.56 AP"], "polad", vv.call("5.56 AP", 100.0)) * 1000, 12.0, .25)
	for t in [["7.62x39 AP","polad",200.0,1000.0,"mm"],[".338 AP","polad",100.0,1000.0,"mm"],["7.62x39","polad",300.0,1000.0,"mm"],["5.56","polad",100.0,1000.0,"mm"],["7.62x39","kerpic",100.0,100.0,"sm"],["5.56","kerpic",100.0,100.0,"sm"],
			["7.62x51","agac",100.0,100.0,"sm"],["7.62x51","beton",50.0,100.0,"sm"],[".338","beton",50.0,100.0,"sm"],["7.62x51","qum",100.0,100.0,"sm"],["5.56","et",20.0,100.0,"sm"],["9x19","agac",20.0,100.0,"sm"]]:
		print("     %-8s -> %-7s %4d m: %6.1f %s" % [t[0], t[1], t[2], Maneler.derinlik(P[t[0]], t[1], vv.call(t[0], t[2])) * t[3], t[4]])
	for p in ["5.56", "7.62x51", ".338", "5.56 AP", "7.62x51 AP"]:
		print("     zireh 20 mm, %-8s 50 m: qalıq %d m/s" % [p, Maneler.qaliq_suret(P[p], "zireh", vv.call(p, 50.0), .02)])
	print("-- Külək 5 m/s yandan, .338, 1000 m")
	Balistika.kulek = Vector3(5, 0, 0)
	print("     sürüşmə %.2f m" % Balistika.cedvel(".338", [1000])[0].yan)
	Balistika.kulek = Vector3.ZERO
	print("SƏHV SAYI: ", sehv)
	quit(1 if sehv else 0)
