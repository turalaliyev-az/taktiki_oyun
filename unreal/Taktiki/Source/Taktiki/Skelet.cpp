#include "Skelet.h"
namespace gd {

static const TCHAR *AD[S_SAY] = {
	TEXT("Pelvis"), TEXT("Spine"), TEXT("Spine1"), TEXT("Spine2"), TEXT("Neck"), TEXT("Head"),
	TEXT("L Clavicle"), TEXT("L UpperArm"), TEXT("L Forearm"), TEXT("L Hand"), TEXT("R Clavicle"), TEXT("R UpperArm"), TEXT("R Forearm"), TEXT("R Hand"),
	TEXT("L Thigh"), TEXT("L Calf"), TEXT("L Foot"), TEXT("L Toe0"), TEXT("R Thigh"), TEXT("R Calf"), TEXT("R Foot"), TEXT("R Toe0")
};
static const TCHAR *YAN[2] = { TEXT("L"), TEXT("R") };

void Skelet::qur(Skeleton3D *s) {
	sk = s;
	int n = s->get_bone_count();
	g.resize(n);
	r.resize(n);
	val.resize(n);
	for (int i = 0; i < n; i++) {
		r[i] = s->get_bone_global_rest(i);
		g[i] = r[i];
		val[i] = s->get_bone_parent(i);
	}
	for (int a = 0; a < S_SAY; a++) {
		ix[a] = s->find_bone(FString(TEXT("Bip01 ")) + AD[a]);
		if (ix[a] < 0) UE_LOG(LogTaktiki, Error, TEXT("Skeletdə sümük yoxdur: %s"), AD[a]);
	}
	for (int k = 0; k < 2; k++) {
		auto barmaq_yeri = [&](int no) { return r[s->find_bone(FString::Printf(TEXT("Bip01 %s Finger%d"), YAN[k], no))].origin; };
		Vector3 h = Rst(yanda(S_EL, k)).origin, f;
		for (int no = 1; no <= 3; no++) f += barmaq_yeri(no) - h;
		f = f.normalized();
		Vector3 t = barmaq_yeri(1) - barmaq_yeri(4);
		t = (t - f * t.dot(f)).normalized();
		Vector3 o = k == SAG ? t.cross(f) : f.cross(t);
		el[k] = Basis(f, o, f.cross(o));
	}
}

void Skelet::oxu() {
	for (int i : ix) g[i] = (val[i] >= 0 ? g[val[i]] : Transform3D()) * sk->get_bone_pose(i);
}

void Skelet::fir(Sumuk a, Basis b) {
	int i = ix[a], v = val[i];
	Transform3D p = v >= 0 ? g[v] : Transform3D();
	b = b.orthonormalized();
	sk->set_bone_pose_rotation(i, (p.basis.orthonormalized().inverse() * b).get_rotation_quaternion());
	g[i] = Transform3D(b, p * sk->get_bone_pose_position(i));
}

void Skelet::yer(Sumuk a) {
	int i = ix[a];
	g[i] = g[val[i]] * sk->get_bone_pose(i);
}

Basis Skelet::cerceve(Vector3 x, Vector3 y) {
	x = x.normalized();
	y = (y - x * y.dot(x)).normalized();
	return Basis(x, y, x.cross(y));
}

void Skelet::iki(Sumuk a, Sumuk b, Sumuk c, const Vector3 &h, const Vector3 &qutb, const Vector3 &menteshe) {
	Vector3 ra = Rst(a).origin, rb = Rst(b).origin, rc = Rst(c).origin;
	double l1 = ra.distance_to(rb), l2 = rb.distance_to(rc);
	Vector3 s = G(a).origin, d = h - s;
	double m = clampf(d.length(), absf(l1 - l2) + .02, (l1 + l2) * .998);
	d = d.normalized();
	double ca = clampf((l1 * l1 + m * m - l2 * l2) / (2 * l1 * m), -1, 1);
	Vector3 q = (qutb - d * qutb.dot(d)).normalized();
	Vector3 e = s + d * (l1 * ca) + q * (l1 * std::sqrt(1 - ca * ca)), w = s + d * m;
	Vector3 d1 = (e - s).normalized(), d2 = (w - e).normalized(), n = d1.cross(d2);
	n = n.length_squared() > 1e-6 ? n.normalized() : d.cross(-q).normalized();
	Vector3 rn = menteshe != Vector3() ? menteshe : (rb - ra).cross(rc - rb);
	fir(a, cerceve(d1, n) * cerceve(rb - ra, rn).transposed() * Rst(a).basis);
	yer(b);
	fir(b, cerceve(d2, n) * cerceve(rc - rb, rn).transposed() * Rst(b).basis);
	yer(c);
}

void Skelet::tut(Yan k, const Vector3 &p, const Vector3 &f0, const Vector3 &o0, const Vector3 &dirsek, double qalinliq) {
	const Sumuk BZ = yanda(S_BAZU, k), SD = yanda(S_SAID, k), EL = yanda(S_EL, k);
	Basis h = cerceve(f0, o0);
	Vector3 bilek = p - sutun(h, 0) * .082 - sutun(h, 1) * qalinliq;
	// çatmırsa kürək irəli gəlir (real çiyin 6-8 sm irəli çıxa bilir)
	int ua = ix[BZ];
	Vector3 yerli = sk->get_bone_rest(ua).origin;
	sk->set_bone_pose_position(ua, yerli);
	yer(BZ);
	Vector3 v = bilek - g[ua].origin;
	double art = v.length() - .553;
	if (art > 0) {
		sk->set_bone_pose_position(ua, yerli + g[val[ua]].basis.inverse() * (v.normalized() * minf(art + .004, .10)));
		yer(BZ);
	}
	iki(BZ, SD, EL, bilek, dirsek);
	Basis bh = h * el[k].transposed() * Rst(EL).basis;
	// said biləyin burulmasının yarısını götürür
	Vector3 ox = (G(EL).origin - G(SD).origin).normalized();
	Basis tb = bh * Rst(EL).basis.inverse() * Rst(SD).basis;
	Quaternion dq = (tb * G(SD).basis.inverse()).get_rotation_quaternion();
	double bur = wrapf(2.0 * std::atan2(double(Vector3(dq.x, dq.y, dq.z).dot(ox)), double(dq.w)), -PI_, PI_);
	fir(SD, Basis(ox, clampf(bur * .5, -1.2, 1.2)) * G(SD).basis);
	yer(EL);
	fir(EL, bh);
}

void Skelet::barmaq(Yan k, const Barmaqlar &q) {
	const Basis &h = el[k];
	Vector3 ox = sutun(h, 0).cross(sutun(h, 1));
	for (int n = 0; n < 5; n++) {
		Vector3 x = ox;
		if (n == 0) {
			Vector3 a = r[sk->find_bone(FString::Printf(TEXT("Bip01 %s Finger0"), YAN[k]))].origin, b = r[sk->find_bone(FString::Printf(TEXT("Bip01 %s Finger02"), YAN[k]))].origin;
			x = (b - a).normalized().cross((sutun(h, 1) + sutun(h, 0) * .8).normalized()).normalized();
		}
		for (int j = 0; j < 3; j++) {
			int i = sk->find_bone(FString::Printf(TEXT("Bip01 %s Finger%d%s"), YAN[k], n, j == 0 ? TEXT("") : (j == 1 ? TEXT("1") : TEXT("2"))));
			Quaternion sakit = sk->get_bone_rest(i).basis.get_rotation_quaternion();
			sk->set_bone_pose_rotation(i, sakit * Quaternion((r[i].basis.inverse() * x).normalized(), q[n] * (n == 0 || j > 0 ? 1.0 : .75)));
		}
	}
}
} // namespace gd
