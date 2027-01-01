class_name Reb
extends RefCounted
## Radioelektron mübarizə: sərbəst fəzada enerji balansı. Güclər dBm, qazanc spektr genişləndirmədən gələn dB.

static func dbm(w: float) -> float: return 10.0 * log(w * 1000.0) / log(10.0)
static func itki(m: float, mhz: float) -> float: return 20.0 * log(maxf(m, 1) / 1000.0) / log(10.0) + 20.0 * log(mhz) / log(10.0) + 32.44

## Rabitə keyfiyyəti 0..1: siqnal / (maneə + küy). d1: verici-qəbuledici, d2: maneə-qəbuledici
static func keyfiyyet(p_w: float, d1: float, m_w: float, d2: float, mhz: float, qazanc: float) -> float:
	var s := dbm(p_w) - itki(d1, mhz)
	var kuy := pow(10, -100.0 / 10.0)
	if m_w > 0: kuy += pow(10, (dbm(m_w) - itki(d2, mhz) - qazanc) / 10.0)
	var snr := s - 10.0 * log(kuy) / log(10.0)
	return clampf((snr - 2.0) / 14.0, 0, 1)

const MANEE_W := 60.0
static func radio(oyun: Node, p: Vector3) -> float:      ## qərargah retranslyatoru 50 W, 2.5 km -> bizim qəbuledici
	return keyfiyyet(50, 2500, MANEE_W if oyun.kecid and oyun.kecid.isleyir else 0.0, p.distance_to(oyun.kecid.global_position) if oyun.kecid else 1e4, 60, 28 + oyun.rabite_db(p))
static func dron(oyun: Node, op: Vector3, d: Vector3) -> float:   ## idarə 2 W, maneə dronun yanında daha güclüdür
	return keyfiyyet(2, op.distance_to(d), MANEE_W if oyun.kecid and oyun.kecid.isleyir else 0.0, d.distance_to(oyun.kecid.global_position) if oyun.kecid else 1e4, 2400, 24)
