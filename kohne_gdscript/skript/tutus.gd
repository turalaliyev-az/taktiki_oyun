class_name Tutus
extends RefCounted
## Əllərin silah fəzasındakı yolları: tutma, daraq dəyişmə, sürgü çəkmə. Həm birinci şəxs, həm də əsgərlər üçün.
## Vəziyyət: [nöqtə, barmaq istiqaməti, ovuc istiqaməti]

static func sag(h: Dictionary, S: Dictionary) -> Array: return [h.sag_el + Vector3(.004, .012, .0), Vector3(-.10, .12, -1) if not S.has("tapanca") else Vector3(-.05, .05, -1), Vector3(-1, -.05, .10)]
static func sol(h: Dictionary, S: Dictionary) -> Array:
	if S.has("tapanca"): return [h.sol_el + Vector3(-.018, 0, -.012), Vector3(.45, -.15, -.88), Vector3(.88, .05, .45)]
	return [h.sol_el + Vector3(-.006, .002, 0), Vector3(.62, .22, -.75), Vector3(.42, .90, .10)]
static func daraq_t(h: Dictionary, asagi := 0.0) -> Array: return [h.daraq_yeri + Vector3(-.004, -.075 - asagi, -.005 + asagi * .15), Vector3(.25, .12, -.96), Vector3(.96, .02, .25)]
static func surgu_t(h: Dictionary, geri := 0.0, qalx := 0.0) -> Array: return [h.gilz + Vector3(.030 + .012 * qalx, .006 + .035 * qalx, .045 + geri), Vector3(-.55, -.1, -.8), Vector3(-.75, -.35, .5)]

static func qat(a: Array, b: Array, k: float) -> Array:
	k = smoothstep(0, 1, k); return [a[0].lerp(b[0], k), a[1].lerp(b[1], k).normalized(), a[2].lerp(b[2], k).normalized()]

static func yol(ac: Array, u: float) -> Array:   ## ac: [[vaxt, vəziyyət], ...]
	for i in range(1, ac.size()): if u <= ac[i][0]: return qat(ac[i - 1][1], ac[i][1], (u - ac[i - 1][0]) / maxf(ac[i][0] - ac[i - 1][0], .001))
	return ac[-1][1]

## Daraq dəyişmə. u: 0..1, bos: lülə boşdur, cib: sinədəki daraq cibinin silah fəzasındakı yeri
## -> {sol, sag, daraq: Transform3D (yerdəyişmə), gor: daraq görünür, surgu: 0..1, egim: 0..1}
static func doldurma(h: Dictionary, S: Dictionary, u: float, bos: bool, cib: Vector3) -> Dictionary:
	var L := sol(h, S); var R := sag(h, S); var d0 := daraq_t(h); var d1 := daraq_t(h, .16); var c := [cib, Vector3(.3, -.75, -.55), Vector3(.9, .3, .1)]
	var k := .70 if bos else .86   # daraq yerinə oturduğu an
	var ac := [[0.0, L], [k * .17, d0], [k * .30, d1], [k * .55, c], [k * .60, c], [k * .84, d1], [k, d0]]
	var o := {surgu=0.0, sag=R}
	if not bos: ac.append([1.0, L])
	elif S.has("surgulu") or S.fayl == "akm":
		ac.append([k + .12, L]); o.surgu = 1.0 if S.has("surgulu") and u < .82 else 0.0
		var s0 := surgu_t(h); var s1 := surgu_t(h, S.yol)
		if S.has("surgulu"): s1 = surgu_t(h, S.yol, 1); o.sag = yol([[0, R], [.70, R], [.78, s1], [.83, s1], [.90, surgu_t(h, 0, 1)], [.94, s0], [1, R]], u); o.surgu = 1.0 - clampf((u - .83) / .07, 0, 1); o.qalx = 1.0 - clampf((u - .90) / .04, 0, 1)
		else: o.sag = yol([[0, R], [.68, R], [.77, s0], [.84, s1], [.87, s1], [1, R]], u); o.surgu = clampf((u - .77) / .07, 0, 1) if u < .85 else clampf(1 - (u - .85) / .02, 0, 1)
	else:
		var sl := [Vector3(-.045, .004, .03) if not S.has("tapanca") else Vector3(-.03, .0, -.02), Vector3(.2, .35, -.9), Vector3(1, 0, .1)]; var sl2 := [sl[0] + Vector3(.018, 0, 0), sl[1], sl[2]]
		ac.append_array([[k + .09, sl], [k + .12, sl2], [k + .16, sl], [1.0, L]]); o.surgu = 1.0 - clampf((u - k - .12) / .02, 0, 1)
	o.sol = yol(ac, u); var elde := u > k * .17 and u < k; o.gor = not (u > k * .50 and u < k * .62); o.otur = k
	# daraq əldə olanda ovucla birlikdə hərəkət edir
	var t := Transform3D()
	if elde: var a := Skelet._cerceve(o.sol[1], o.sol[2]); var b := Skelet._cerceve(d0[1], d0[2]); var q := a * b.transposed(); t = Transform3D(q, o.sol[0] - q * d0[0])
	o.daraq = t; o.egim = smoothstep(0, .12, u) * (1 - smoothstep(k + .02, 1, u)); return o

## Sürgülü tüfəngdə atışdan sonrakı hərəkət. u: 0..1 -> {sag, surgu, qalx}
static func surgu_cek(h: Dictionary, S: Dictionary, u: float) -> Dictionary:
	var R := sag(h, S); var s := surgu_t(h); var q := surgu_t(h, 0, 1); var g := surgu_t(h, S.yol, 1)
	return {sag=yol([[0, R], [.12, R], [.28, s], [.38, q], [.54, g], [.60, g], [.76, q], [.84, s], [1, R]], u), qalx=smoothstep(.28, .38, u) * (1 - smoothstep(.76, .84, u)), surgu=smoothstep(.38, .54, u) * (1 - smoothstep(.60, .76, u))}

## Hissələri yerinə qoy
static func hisseler(h: Dictionary, S: Dictionary, surgu: float, qalx := 0.0, tetik := 0.0) -> void:
	if h.has("surgu"):
		var s0: Transform3D = h.surgu0; var t := s0; t.origin.z += S.yol * surgu
		if qalx > 0: t = Transform3D(Basis(Vector3.BACK, qalx * 1.15), Vector3.ZERO) * t
		h.surgu.transform = t
	if h.has("tetik"): h.tetik.transform = h.tetik0 * Transform3D(Basis(Vector3.RIGHT if S.fayl not in ["tapanca", "mosin"] else Vector3.BACK, -tetik * .22), Vector3.ZERO)
