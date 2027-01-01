class_name Partlayis
extends RefCounted
## Sadovski düsturu: zərbə dalğasının artıq təzyiqi (kPa). W: TNT ekvivalenti (kq), yerüstü partlayışda ×2.

static func tezyiq(w: float, r: float) -> float:
	var z := pow(w * 2.0, 1.0 / 3.0) / maxf(r, .3)
	return 1000.0 * (.084 * z + .27 * z * z + .7 * z * z * z)
