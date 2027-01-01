#include "Govde.h"

#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Engine/SkeletalMesh.h"
#include "Misc/PackageName.h"

#include <algorithm>
#include <memory>
#include <numeric>

namespace gd {
const Basis Govde::R180(Vector3{ -1, 0, 0 }, Vector3{ 0, 1, 0 }, Vector3{ 0, 0, -1 });

namespace {
const TCHAR *KLIP_AD[K_SAY] = { TEXT("dur"), TEXT("dur2"), TEXT("dur3"), TEXT("bax"), TEXT("gozle"), TEXT("bax2"), TEXT("esebi"), TEXT("danis"), TEXT("danis2"), TEXT("dinle"), TEXT("yeri"), TEXT("qac"), TEXT("qac_tez"), TEXT("axsa"), TEXT("comel_yeri"), TEXT("at"), TEXT("sarima"),
	TEXT("y0"), TEXT("y1"), TEXT("y2"), TEXT("y3"), TEXT("y4"), TEXT("y5"), TEXT("y6"), TEXT("y7"), TEXT("q0"), TEXT("q1"), TEXT("q2"), TEXT("q3"), TEXT("q4"), TEXT("q5"), TEXT("q6"), TEXT("q7"),
	TEXT("c0"), TEXT("c2"), TEXT("c4"), TEXT("c6"), TEXT("z0"), TEXT("z1"), TEXT("z2"), TEXT("z3"), TEXT("z4"), TEXT("z5"), TEXT("z6"), TEXT("z7"), TEXT("t1") };
/// Yazının hərəkət istiqaməti, skelet fəzasında (üz +z, sol +x)
Vector3 klip_yon(int k) {
	const int i = k >= K_Y0 && k <= K_Y7 ? k - K_Y0 : (k >= K_Q0 && k <= K_Q7 ? k - K_Q0 : (k >= K_C0 && k <= K_C6 ? (k - K_C0) * 2 : 0));
	return V(-std::sin(i * PI_ * .25), 0, std::cos(i * PI_ * .25));
}
/// Yazılar hazırlanmayıbsa (hazirla.sh mocap) köhnə, yalnız irəli yeriş işləyir
bool mocap_var() {
	static const bool b = FPackageName::DoesPackageExist(TEXT("/Game/Mocap/y0"));
	return b;
}
constexpr Klip SAKIT[] = { K_DUR, K_DUR2, K_DUR3, K_BAX, K_GOZLE, K_BAX2, K_ESEBI, K_DUR3 };
Basis fy(double a) { return Basis(V_UST, a); }
Basis fx(double a) { return Basis(V_SAG, a); }
Basis fz(double a) { return Basis(V_ARXA, a); }
} // namespace

bool Govde::qur(USkeletalMesh *m) {
	if (!m) return false;
	iskelet.qur(m->GetRefSkeleton());
	sk = &iskelet;
	s.qur(sk);
	if (s.ix[S_CANAQ] != 0) {
		UE_LOG(LogTaktiki, Error, TEXT("Skeletin kökü çanaq deyil: %d"), s.ix[S_CANAQ]);
		return false;
	}
	auto z = [this](int no, Sumuk sumuk, const Vector3 &c, const Vector3 &ox) {
		const Vector3 on = V(0, 0, 1), y = ox.normalized(), zz = -(on - y * on.dot(y)).normalized();
		bag_s[no] = s.ix[sumuk];
		bag_t[no] = s.Rst(sumuk).affine_inverse() * Transform3D(Basis(y.cross(zz), y, zz), c);
	};
	z(0, S_BAS, V(0, 1.715, .025), V_UST);
	z(1, S_BOYUN, V(0, 1.555, .0), V_UST);
	z(2, S_BEL2, V(0, 1.345, .005), V_UST);
	z(3, S_CANAQ, V(0, 1.03, .0), V_UST);
	for (int k = 0; k < 2; k++) {
		auto p = [&](Sumuk a) { return s.Rst(yanda(a, k)).origin; };
		auto uzuv = [&](int no, Sumuk a, Sumuk b) { z(no + 4 * k, yanda(a, k), (p(a) + p(b)) * .5, p(a) - p(b)); };
		uzuv(4, S_BAZU, S_SAID);
		uzuv(5, S_SAID, S_EL);
		uzuv(6, S_BUD, S_BALDIR);
		uzuv(7, S_BALDIR, S_AYAQ);
	}
	if (static bool bHazir = false; !bHazir) { // yazılar əvvəlcədən oxunur ki, döyüşün ortasında ilk istifadə kadrı ləngitməsin
		bHazir = true;
		for (int i = 0; i < (mocap_var() ? int(K_SAY) : int(K_Y0)); i++) yazi(Klip(i));
	}
	return true;
}

// ---------- hərəkət yazıları ----------
/// Yazı bir dəfə kadr-kadr oxunur və ölçülür: neçə addım var, hansı sürətlə yeriyir, hər kadrda hansı ayaq yerdədir.
/// Bütün yerişlərin fazası sol ayağın ən irəli olduğu andan başlayır ki, istiqamət və sürət dəyişəndə ayaqlar qarışmasın.
const Govde::Yazi &Govde::yazi(Klip ad) {
	static std::unique_ptr<Yazi> T[K_SAY];
	std::unique_ptr<Yazi> &k = T[ad];
	if (k) return *k;
	k = std::make_unique<Yazi>();
	UAnimSequence *a = LoadObject<UAnimSequence>(nullptr, *(ad >= K_Y0 ? FString::Printf(TEXT("/Game/Mocap/%s.%s"), KLIP_AD[ad], KLIP_AD[ad]) : FString::Printf(TEXT("/Game/Esger/m01%s.m01%s"), KLIP_AD[ad], KLIP_AD[ad])));
	if (!a) UE_LOG(LogTaktiki, Error, TEXT("Animasiya yoxdur: %s"), KLIP_AD[ad]);
	const int n = a ? FMath::Max(FMath::RoundToInt(a->GetPlayLength() * 30), 2) : 2;
	k->n = n;
	k->uz = n / 30.0;
	k->q.resize(size_t(n) * S_SAY);
	k->y.resize(size_t(n));
	for (int j = 0; j < S_SAY; j++) {
		const int i = s.ix[j];
		const Transform3D r = sk->get_bone_rest(i);
		const int32 si = a ? a->GetSkeleton()->GetReferenceSkeleton().FindBoneIndex(sk->bone_name(i)) : INDEX_NONE;
		for (int f = 0; f < n; f++) {
			Transform3D t = r;
			if (si != INDEX_NONE) {
				FTransform x;
				a->GetBoneTransform(x, FSkeletonPoseBoneIndex(si), FAnimExtractContext(FMath::Min(f / 30.0, double(a->GetPlayLength()))), false);
				t = GdT(x);
			}
			k->q[size_t(f) * S_SAY + j] = t.basis.get_rotation_quaternion();
			if (j == 0) k->y[size_t(f)] = t.origin;
		}
	}
	// ayaqların yolu
	const Vector3 yn = klip_yon(ad);
	Vector3 yr;
	std::vector<Vector3> b[2], ay[2];
	double al[2] = { 1e9, 1e9 };
	double cy = 0, dy[2] = { 0, 0 }, gy = 0;
	for (int f = 0; f < n; f++) {
		for (int j = 0; j < S_SAY; j++) sk->set_bone_pose_rotation(s.ix[j], k->q[size_t(f) * S_SAY + j]);
		sk->set_bone_pose_position(0, k->y[size_t(f)]);
		s.oxu();
		auto yaw = [&](Sumuk j) { const Basis q = s.ferq(j); return std::atan2(q.c[2].x, q.c[2].z) * 57.3 / n; };
		cy += yaw(S_CANAQ);
		gy += yaw(S_BEL2);
		for (int t = 0; t < 2; t++) {
			dy[t] += yaw(yanda(S_AYAQ, t));
			b[t].push_back(s.G(yanda(S_BARMAQ, t)).origin);
			ay[t].push_back(s.G(yanda(S_AYAQ, t)).origin);
			al[t] = minf(al[t], b[t].back().y);
		}
	}
	// ayaqların bir-birinə nisbətən yerinin əsas tezliyi: addım cütlərinin sayı və fazası
	double en = 0;
	for (int m = 1; m <= 6 && m * 8 <= n; m++) {
		double c = 0, d = 0;
		for (int f = 0; f < n; f++) {
			const double x = (ay[0][size_t(f)] - ay[1][size_t(f)]).dot(yn), q = TAU * m * f / n;
			c += x * std::cos(q);
			d += x * std::sin(q);
		}
		if (const double g = std::hypot(c, d); g > en * 1.15) {
			en = g;
			k->dovr = m;
			k->bas = fposmod(std::atan2(d, c) / (TAU * m), 1.0 / m);
		}
	}
	// yerdəki barmaq yazıda geriyə gedir: onun sürəti yerişin sürətidir
	std::vector<double> v;
	auto sur = [&](int t, int f) { return -(b[t][size_t((f + 1) % n)] - b[t][size_t((f + n - 1) % n)]).dot(yn) * 15.0; };
	for (int t = 0; t < 2; t++)
		for (int f = 0; f < n; f++)
			if (b[t][size_t(f)].y < al[t] + .012) v.push_back(sur(t, f));
	std::sort(v.begin(), v.end());
	k->sur = maxf(v.empty() ? 1.0 : v[v.size() / 2], .2);
	for (int t = 0; t < 2; t++)
		for (int f = 0; f < n; f++)
			if (b[t][size_t(f)].y < al[t] + .012) yr -= b[t][size_t((f + 1) % n)] - b[t][size_t((f + n - 1) % n)];
	k->addim = k->sur * k->uz / k->dovr;
	for (int t = 0; t < 2; t++) {
		k->dyq[t].resize(size_t(n));
		for (int f = 0; f < n; f++) k->dyq[t][size_t(f)] = b[t][size_t(f)].y < al[t] + .030 && absf(sur(t, f) - k->sur) < k->sur * .45 + .15 ? 1.f : 0.f;
	}
	if ((ad >= K_YERI && ad <= K_COMEL_YERI) || (ad >= K_Y0 && ad <= K_C6)) UE_LOG(LogTaktiki, Verbose, TEXT("yazı %s: %.2f s, %d addım cütü, sürət %.2f m/s, addım %.2f m, faza %.2f, yerdə %.0f faiz; çanaq %.0f°, sinə %.0f°, ayaqlar %.0f° %.0f°, yol %.0f°/%.0f°"), KLIP_AD[ad], k->uz, k->dovr, k->sur, k->addim, k->bas * k->dovr, 100 * std::accumulate(k->dyq[0].begin(), k->dyq[0].end(), 0.f) / n, cy, gy, dy[0], dy[1], std::atan2(-yr.x, yr.z) * 57.3, std::atan2(-yn.x, yn.z) * 57.3);
	return *k;
}

Vector3 Govde::yazi_oxu(const Yazi &k, double t, bool dovri, Poza &o) const {
	const int n = k.n;
	double x = t * 30.0;
	x = dovri ? fposmod(x, n) : clampf(x, 0, n - 1.001);
	int i0 = int(x) % n, i1 = dovri ? (i0 + 1) % n : int(FMath::Min(i0 + 1, n - 1));
	double f = x - int(x);
	const Quaternion *a = &k.q[size_t(i0) * S_SAY], *b = &k.q[size_t(i1) * S_SAY];
	for (int j = 0; j < S_SAY; j++) o[j] = a[j].slerp(b[j], f);
	return k.y[i0].lerp(k.y[i1], f);
}

/// P pozasına w çəkisi ilə qarışdır
void Govde::qat(Klip ad, double t, double w, bool dovri, bool ilk) {
	const Yazi &k = yazi(ad);
	if (ilk) {
		pp = yazi_oxu(k, t, dovri, P);
		return;
	}
	if (w < .01) return;
	Vector3 y = yazi_oxu(k, t, dovri, Q);
	for (int j = 0; j < S_SAY; j++) P[j] = P[j].slerp(Q[j], w);
	pp = pp.lerp(y, w);
}

/// Dayananda: ağırlığı ayaqdan ayağa keçirir, ətrafa baxır
void Govde::bosdur(double dt) {
	idl_t += dt;
	idl_son -= dt;
	idl_k = minf(idl_k + dt * 1.6, 1.0);
	Klip ist = K_YOX;
	if (danis == DANISIR) ist = std::fmod(idl_t, 16) < 8 ? K_DANIS : K_DANIS2;
	else if (danis == DINLEYIR) ist = K_DINLE;
	else if (nk > .5 || hazir) ist = K_DUR;
	bool sohbet = idl == K_DANIS || idl == K_DANIS2 || idl == K_DINLE;
	if ((ist != K_YOX && ist != idl) || (ist == K_YOX && (idl_son <= 0 || sohbet))) {
		idl0 = idl;
		idl0_t = idl_t;
		idl = ist != K_YOX ? ist : SAKIT[FMath::RandHelper(int32(std::size(SAKIT)))];
		idl_t = randf() * 2;
		idl_k = 0;
		idl_son = randf_range(5, 11);
	}
}

/// Zərbədən səksənmə: aktyorun yazısının ilk kadrdan fərqi gövdəyə əlavə olunur, ayaqlar yerində qalır
void Govde::zerbe(double dt) {
	for (Basis &b : zrb_d) b = Basis();
	zrb_y = Vector3();
	if (zrb.ad == K_YOX) return;
	zrb.t += dt;
	const double w = zrb.guc * smoothstep(0, .04, zrb.t) * (1 - smoothstep(zrb.uz * .55, zrb.uz, zrb.t));
	if (zrb.t >= zrb.uz) {
		zrb = Tek();
		return;
	}
	const Yazi &k = yazi(zrb.ad);
	const Vector3 y0 = yazi_oxu(k, 0, false, Q);
	Quaternion a[6], b[6];
	for (int i = 0; i < 6; i++) a[i] = i ? a[i - 1] * Q[i] : Q[i];
	const Vector3 y1 = yazi_oxu(k, zrb.t, false, Q);
	for (int i = 0; i < 6; i++) {
		b[i] = i ? b[i - 1] * Q[i] : Q[i];
		zrb_d[i] = Basis(Quaternion().slerp((b[i] * a[i].inverse()).normalized(), w));
	}
	zrb_y = (y1 - y0) * w;
}

/// Yeriş: istiqamətə görə iki qonşu yazı, sürətə görə yeriş, qaçış və sakit yeriş qarışır. Hamısı eyni fazadadır.
void Govde::addimla(double dt, double com) {
	dyq[0] = dyq[1] = 0;
	const double ac = hvs.length() > .05 ? std::atan2(hvs.x, hvs.y) : 0.0; // sağa müsbət
	struct Pay { Klip k; double w; };
	Pay l[12];
	int n = 0;
	double tek_yon = 0; // yalnız irəli yazısı olan hissə: qalan bucağı ayaqların burulması verir
	auto elave = [&](Klip k, double w) {
		if (w > .004) l[n++] = { k, w };
	};
	auto dairevi = [&](Klip bas, int say, double w) {
		const double x = fposmod(ac / TAU * say, say);
		const int i = int(x) % say;
		const double f = x - std::floor(x);
		elave(Klip(bas + i), w * (1 - f));
		elave(Klip(bas + (i + 1) % say), w * f);
	};
	const bool mc = mocap_var();
	if (ayaq_saglam < .5) {
		elave(K_AXSA, 1);
		tek_yon = 1;
	} else if (!mc) {
		const double q = clampf((hz - 1.6) / 1.4, 0, 1), t = clampf((hz - 3.4) / 2.2, 0, 1), c = com * (1 - clampf((hz - 1.9) / 1.4, 0, 1));
		elave(K_COMEL_YERI, c);
		elave(K_YERI, (1 - c) * (1 - q));
		elave(K_QAC, (1 - c) * q * (1 - t));
		elave(K_QAC_TEZ, (1 - c) * q * t);
		tek_yon = 1;
	} else {
		const double c = smoothstep(.15, .85, com) * (1 - smoothstep(2.8, 4.0, hz));
		const double irl = clampf(1 - absf(ac) / .85, 0, 1);                       // irəli sektor
		const double skt = (1 - smoothstep(1.5, 2.5, hz)) * irl * (1 - .55 * nk);  // adi yeriş
		const double qc = smoothstep(2.7, 4.6, hz);
		dairevi(K_C0, 4, c);
		elave(K_YERI, (1 - c) * skt);
		dairevi(K_Y0, 8, (1 - c) * (1 - skt) * (1 - qc));
		const double t = smoothstep(4.9, 6.0, hz) * irl * .22;
		elave(K_QAC_TEZ, (1 - c) * (1 - skt) * qc * t);
		dairevi(K_Q0, 8, (1 - c) * (1 - skt) * qc * (1 - t));
		tek_yon = (1 - c) * skt;
	}
	donme = lerp_angle(donme, clampf(wrapf(ac, -PI_, PI_), -1.65, 1.65) * tek_yon, clampf(dt * 9, 0, 1));
	double tw = 0, sr = 0, ad = 0;
	for (int i = 0; i < n; i++) {
		const Yazi &k = yazi(l[i].k);
		tw += l[i].w;
		sr += l[i].w * k.sur;
		ad += l[i].w * k.addim;
	}
	if (tw <= 0) return;
	sr /= tw;
	ad /= tw;
	// sürət yazınınkından azdırsa həm addım qısalır, həm tempi düşür
	const double geri = tek_yon > .5 && std::cos(ac) < -.3 ? -1.0 : 1.0;
	uzat = lerpf(uzat, clampf(std::pow(maxf(hz, .2) / sr, .58), .34, 1.22), clampf(dt * 10, 0, 1));
	if (mv < .02 && hz > .2) { // yerindən tərpənir: hazırda yerdə duran ayaqlara ən yaxın faza
		double en = 1e9, f0 = 0;
		const Yazi &k = yazi(l[n - 1].k);
		const Transform3D tersi = (dunya * Transform3D(R180, Vector3())).affine_inverse();
		const Poza ehtiyat = P;
		for (int i = 0; i < 12 && ayaq[0].var; i++) {
			yazi_oxu(k, (k.bas + i / 12.0 / k.dovr) * k.uz, true, Q);
			for (int j = 0; j < S_SAY; j++) sk->set_bone_pose_rotation(s.ix[j], Q[j]);
			s.oxu();
			double x = 0;
			for (int t = 0; t < 2; t++) {
				const Vector3 a = s.G(yanda(S_AYAQ, t)).origin, b = tersi * ayaq[t].p;
				x += V2(a.x - b.x, a.z - b.z).length_squared();
			}
			if (x < en) en = x, f0 = i / 12.0;
		}
		P = ehtiyat;
		faz = f0;
	}
	addim_m = ad * uzat * .5;
	faz = faz_ver >= 0 ? fposmod(faz_ver * .5 + .5, 60.0) : fposmod(faz + dt * maxf(hz, .25) / maxf(ad * uzat, .2) * geri, 60.0);
	// addım yazıları öz aralarında, sonra duruşla qarışır
	Vector3 wp;
	double yig = 0;
	for (int i = 0; i < n; i++) {
		const Yazi &k = yazi(l[i].k);
		const double t = (k.bas + faz / k.dovr) * k.uz;
		const Vector3 y = yazi_oxu(k, t, true, Q);
		yig += l[i].w;
		const double w = l[i].w / yig;
		if (i == 0) {
			W = Q;
			wp = y;
		} else {
			for (int j = 0; j < S_SAY; j++) W[j] = W[j].slerp(Q[j], w);
			wp = wp.lerp(y, w);
		}
		const size_t f = size_t(fposmod(t * 30.0, k.n)) % size_t(k.n);
		for (int a = 0; a < 2; a++) dyq[a] += l[i].w / tw * k.dyq[a][f];
	}
	const double mq = smoothstep(0, 1, mv);
	if (mq < .005) return;
	for (int j = 0; j < S_SAY; j++) P[j] = P[j].slerp(W[j], mq);
	pp = pp.lerp(wp, mq);
}

void Govde::tek_hereket(Klip k, double guc, bool tam) { tek = { k, 0.0, yazi(k).uz, guc, tam }; }

/// Ayağın altındakı səth: böyük fərq (pillə, uçurum) nəzərə alınmır
// ---------- vəziyyətin qurulması ----------
/// Ayaq yerə bərkidilir, gövdə çox uzaqlaşanda və ya dönəndə addım atır
void Govde::dayaq(int k, const Vector3 &ist, double yaw, double dt) {
	Dayaq &d = ayaq[k], &o = ayaq[1 - k];
	if (d.u < 0) {
		double x = V2(ist.x - d.p.x, ist.z - d.p.z).length(), a = absf(angle_difference(d.y, yaw));
		d.xeta = x + a * .22;
		if ((x > .13 || a > .50) && o.u < 0 && d.xeta >= o.xeta - .02) {
			d.u = 0;
			d.p0 = d.p;
			d.y0 = d.y;
			d.T = clampf(.34 - x * .22, .17, .34);
		}
	}
	if (d.u >= 0) {
		d.u += dt / d.T;
		double q = smoothstep(0, 1, d.u);
		d.p = d.p0.lerp(ist, q);
		d.y = lerp_angle(d.y0, yaw, q);
		d.q = std::sin(clampf(d.u, 0, 1) * PI_) * (.045 + .13 * minf(d.p0.distance_to(ist), .7));
		if (d.u >= 1) {
			d.u = -1;
			d.q = 0;
			d.xeta = 0;
		}
	}
}

void Govde::poza(double suret, double meyl, bool nisan, double dt) {
	gecikme += dt;
	const Vector3 gp = dunya.origin;
	if (dt < .5 && uzaq > 90) { // uzaqdakılar daha seyrək yenilənir
		gec++;
		if (gec % 3 != 0) return;
	}
	dt = minf(gecikme, .1);
	gecikme = 0;
	nefes += dt;
	const double gyaw = std::atan2(dunya.basis.c[2].x, dunya.basis.c[2].z);
	const double com = clampf(durus, 0, 1), uz = clampf(durus - 1, 0, 1);
	Vector2 hv;
	if (suret > .1) {
		Vector3 v = dunya.basis.inverse() * suret_v;
		hv = V2(v.x, -v.z);
	}
	hz = lerpf(hz, suret, clampf(dt * 9, 0, 1));
	hvs = hvs.lerp(hv, clampf(dt * 11, 0, 1));
	tez = move_toward(tez, smoothstep(4.6, 6.0, hz) * (nisan ? 0.0 : 1.0), dt * 3);
	Vector2 iv = (hv - hv0) / maxf(dt, .001);
	hv0 = hv;
	meyl_i = meyl_i.lerp(iv.limit_length(9) * .022, clampf(dt * 7, 0, 1));

	// --- çəkilər ---
	const bool yerir = hz > .35;
	nk = move_toward(nk, nisan ? 1.0 : 0.0, dt * (nisan ? 4.2 : 2.6));
	hk = move_toward(hk, hazir ? 1.0 : 0.0, dt * 3.0);
	dk = move_toward(dk, danis ? 1.0 : 0.0, dt * 2);
	qk = move_toward(qk, hz > 3.9 && !nisan ? 1.0 : 0.0, dt * 4.5);
	const double na = smoothstep(0, 1, nk), ha = maxf(smoothstep(0, 1, hk) * (1 - qk), na);
	const bool tab = S && S->tapanca;
	cekil = maxf(cekil - dt * 1.9, 0);
	const double ck = smoothstep(0, 1, cekil);
	tepme = maxf(tepme - dt * 11, 0);
	for (int i = 0; i < 2; i++) {
		sbv += (-sb * 210.0 - sbv * 13.0) * dt * .5;
		sb += sbv * dt * .5;
		cov += (-co * 120.0 - cov * 15.0) * dt * .5;
		co += cov * dt * .5;
	}

	// --- göz → baş → silah → gövdə → ayaq ardıcıllığı ---
	const double hed = hedef_yaw;
	const double ferq = clampf(angle_difference(gyaw, hed), -1.25, 1.25);
	ny = lerpf(ny, clampf(ferq, -.95, .95) * maxf(ha, .25), clampf(dt * 7.5, 0, 1));
	np = lerpf(np, meyl, clampf(dt * 10, 0, 1));
	bax_t -= dt;
	if (bax_t <= 0) {
		bax_t = randf_range(.5, 2.4);
		double gen = (na > .5 ? .16 : (hazir ? .42 : .50)) * (hz > 2.5 ? .5 : 1.0);
		bax_y = randf() < .75 ? randfn(0, gen) : 0.0;
		bax_p = randfn(0, .07);
	}
	const bool ozu = !std::isfinite(baxilan);
	double hy = ozu ? ferq + bax_y * (1 - na) : angle_difference(gyaw, baxilan);
	by = lerpf(by, clampf(hy, -1.2, 1.2), clampf(dt * 8, 0, 1));
	bp = lerpf(bp, bax_p * (1 - na) + meyl * .5, clampf(dt * 6, 0, 1));

	// --- yazıların qarışığı ---
	bosdur(dt);
	const double mv0 = mv;
	if (idl0 == K_YOX || idl_k >= 1) {
		qat(idl, idl_t, 1, true, true);
	} else {
		qat(idl0, idl0_t + idl_t, 1, true, true);
		qat(idl, idl_t, smoothstep(0, 1, idl_k));
	}
	if (uz < .9) addimla(dt, com);
	mv = move_toward(mv0, yerir ? 1.0 : 0.0, dt * (yerir ? 5.0 : 3.6));
	if (havada) {
		dusme = suret_v.y;
	} else if (dusme < -1) {
		cov += clampf(-dusme * .55, 0, 4);
		dusme = 0;
	}
	hvk = move_toward(hvk, havada && uz < .5 ? 1.0 : 0.0, dt * (havada ? 5.5 : 9.0));
	if (hvk > .01) { // havada: dizlər yığılır
		const Vector3 y = yazi_oxu(yazi(mocap_var() ? K_T1 : K_DUR), nefes, true, Q);
		const double w = smoothstep(0, 1, hvk) * .85;
		for (int k = 0; k < S_SAY; k++) P[k] = P[k].slerp(Q[k], w);
		pp = pp.lerp(y, w);
	}
	double ta = 0;
	if (tek_var()) {
		tek.t += dt;
		double w = smoothstep(0, .09, tek.t) * (1 - smoothstep(tek.uz - .22, tek.uz, tek.t)) * tek.guc;
		ta = tek.tam ? w : 0.0;
		Vector3 y = yazi_oxu(yazi(tek.ad), tek.t, false, Q);
		for (int j = 0; j < S_SAY; j++)
			if (tek.tam || (j > S_CANAQ && j < S_BUD)) P[j] = P[j].slerp(Q[j], w);
		if (tek.tam) pp = pp.lerp(y, w);
		if (tek.t >= tek.uz) tek = Tek();
	}
	for (int j = 0; j < S_SAY; j++) sk->set_bone_pose_rotation(s.ix[j], P[j]);
	sk->set_bone_pose_position(0, pp);
	s.oxu();

	// --- ayaqlar: yeriş yazısı və yerə bərkidilmiş dayaq ---
	const double mov = maxf(smoothstep(0, 1, mv) * (1 - uz), ta), kd = com * (1 - mov) * (1 - uz), pd = donme * .42 * mov;
	Vector3 ay[2];
	Basis ab[2];
	const Basis dq = fy(-pd), dt_ = fy(-donme);
	const Transform3D mw = dunya * Transform3D(R180, Vector3()), tersi = mw.affine_inverse();
	double cok = 0;
	const double gen = maxf(na, hk * .8);
	const Vector3 ist_p[2] = { V(.105, 0, .03).lerp(V(.125, 0, .19), gen).lerp(V(.13, 0, .27), com), V(-.105, 0, -.03).lerp(V(-.15, 0, -.17), gen).lerp(V(-.15, 0, -.40), com) };
	const double ist_y[2] = { .10, -.22 - .38 * ha * (1 - com) };
	for (int k = 0; k < 2; k++) {
		const Sumuk AY = yanda(S_AYAQ, k);
		const Transform3D fg = s.G(AY);
		const Vector3 nt = V(k == SOL ? .10 : -.10, 0, 0);
		Vector3 a = dq * nt + dt_ * (fg.origin - nt);
		Basis ba = fy(-donme * .75) * fg.basis;
		const Basis rf = s.Rst(AY).basis;
		if (mov > .01 && uz < .5 && ta < .5) { // addımın uzunluğu sürətə uyğun
			const double hl = maxf(hvs.length(), .01);
			const Vector3 m = V(-hvs.x / hl, 0, hvs.y / hl);
			a += m * (a.dot(m) * (uzat - 1) * (1 - hvk));
			a.y = lerpf(a.y, .102 + (a.y - .102) * lerpf(.55, 1.0, minf(uzat, 1.0)), 1 - hvk);
			qlx[k] = move_toward(qlx[k], dyq[k] < .35 ? 1.0 : 0.0, dt * (dyq[k] < .35 ? 7.0 : 14.0)); // havadakı ayaq yeri sıyırmır
			a.y += .022 * smoothstep(0, 1, qlx[k]) * (1 - hvk);
			// kilid: yerə basan barmaq dünyada tərpənmir, daban onun ətrafında qalxır
			Kilid &c = kil[k];
			const Vector3 bw = mw * (a + ba.orthonormalized() * (s.Rst(AY).basis.orthonormalized().inverse() * (s.Rst(yanda(S_BARMAQ, k)).origin - s.Rst(AY).origin)));
			const double yw = gyaw;
			if (dyq[k] > .5 && hvk < .2 && mov > .5) {
				if (!c.var) {
					c.var = true;
					c.yer = bw + c.e;
					c.yaw = yw + c.ey;
				}
				c.e = V(c.yer.x - bw.x, 0, c.yer.z - bw.z);
				c.ey = angle_difference(yw, c.yaw);
				if (const double x = c.e.length(); x > 1.0) { // daşınma, doğulma
					c = Kilid();
				} else if (x > .22) { // ayaq bundan uzağa çatmır: artığı sürüşür
					c.e *= .22 / x;
					c.yer = bw + c.e;
				}
				if (absf(c.ey) > .7) {
					c.ey = c.ey > 0 ? .7 : -.7;
					c.yaw = yw + c.ey;
				}
			} else {
				c.var = false;
			}
			if (!c.var) {
				const double x = std::exp(-dt * 13);
				c.e *= x;
				c.ey *= x;
			}
			const Vector3 ey = tersi.basis * c.e;
			a += ey * mov;
			ba = fy(c.ey * mov) * ba;
		} else {
			kil[k] = Kilid();
		}
		if (uz >= .5) {
			ay[k] = a;
			ab[k] = ba;
			continue;
		}
		Vector3 dw = mw * V(ist_p[k].x, 0, ist_p[k].z);
		double dy = gyaw + ist_y[k] + ny * .25;
		Dayaq &d = ayaq[k];
		if (!d.var) {
			d = Dayaq();
			d.var = true;
			d.p = d.p0 = dw;
			d.y = d.y0 = dy;
		}
		if (mov > .85) {
			d.p = mw * a;
			d.y = gyaw - donme * .75;
			d.u = -1;
			d.q = 0;
		} else if (ayaq[0].var && ayaq[1].var) {
			dayaq(k, dw, dy, dt);
		}
		Vector3 pl = tersi * V(d.p.x, gp.y, d.p.z);
		pl.y = lerpf(.102, k == SAG ? .13 : .102, kd) + d.q;
		Basis pb = fy(angle_difference(gyaw, d.y)) * fx((k == SAG ? 1.05 * kd : 0.0) + d.q * 2.2) * rf;
		ay[k] = pl.lerp(a, mov);
		ab[k] = pb.orthonormalized().slerp(ba.orthonormalized(), mov);
		if (uzaq < 60) {
			double yh = yer_y(mw * ay[k]) - gp.y;
			if (absf(yh) > .45) yh = 0;
			ay[k].y += yh;
			cok = minf(cok, yh);
		}
	}

	// --- çanaq ---
	Transform3D pg = s.g[0];
	pg = Transform3D(dq * pg.basis, dq * pg.origin);
	pg.origin.y += -.05 * com * mov * (1 - uz) - .36 * kd + cok * .8 - co - .13 * ck * (1 - com * .6) - .035 * maxf(na, hk) * (1 - com) * (1 - smoothstep(0, 1, mv)) + std::sin(nefes * 1.6) * .002;
	pg.origin.x -= sb.z * .10;
	pg.origin.z -= meyl_i.y * .10;
	pg.basis = fx((.07 * qk + .08 * tez + .06 * mov * com) * (1 - uz)) * pg.basis;
	if (uz < .5) {
		zerbe(dt);
		pg = Transform3D(zrb_d[0] * pg.basis, pg.origin + V(zrb_y.x, minf(zrb_y.y, .02), zrb_y.z));
		// yerə bərkidilmiş ayaq uzaqdadırsa çanaq enir, diz düzəlib "dartılmır"
		double en = 0;
		for (int k = 0; k < 2; k++) {
			const Sumuk B = yanda(S_BUD, k);
			const Vector3 kl = pg * (s.Rst(S_CANAQ).affine_inverse() * s.Rst(B).origin);
			const double l = (s.Rst(B).origin.distance_to(s.Rst(yanda(S_BALDIR, k)).origin) + s.Rst(yanda(S_BALDIR, k)).origin.distance_to(s.Rst(yanda(S_AYAQ, k)).origin)) * .990;
			const double h = V2(kl.x - ay[k].x, kl.z - ay[k].z).length(), g = kl.y - ay[k].y;
			if (mov > .5 && dyq[k] < .5) continue;
			en = maxf(en, g - std::sqrt(maxf(l * l - h * h, .04)));
		}
		cokd = lerpf(cokd, minf(en, .14), clampf(dt * (en > cokd ? 22 : 9), 0, 1));
		pg.origin.y -= cokd;
	}
	const double srn = uz * clampf(suret * 2, 0, 1) * std::sin(faz * TAU); // sürünəndə çanaq yanlara dönür, çiyin onun əksinə
	if (uz > 0) pg.basis = fy(.20 * srn) * fz(.13 * srn) * pg.basis;
	sk->set_bone_pose_position(0, pg.origin);
	s.g[0] = pg;
	s.fir(S_CANAQ, pg.basis);
	s.yer(S_BEL);
	if (uz > 0) { // sürünmə
		double sr = std::sin(faz * TAU);
		if (uz > .5) faz = fposmod(faz + suret * dt * .9, 1.0);
		for (int k = 0; k < 2; k++) {
			double i = k == SOL ? 1.0 : -1.0, c = maxf(sr * i, 0) * clampf(suret * 2, 0, 1);
			ay[k] = ay[k].lerp(V(i * (.20 + .16 * c), .12 + .26 * c, -.02), uz);
			ab[k] = ab[k].orthonormalized().slerp((fy(i * .7) * fx(1.1) * s.Rst(yanda(S_AYAQ, k)).basis).orthonormalized(), uz);
		}
	}

	// --- gövdə: silah istiqaməti, ivmə, zərbə, nəfəs ---
	const double yan = (tab ? -.05 : -.42) * ha * (1 - uz) + ny * .85 - .12 * srn;
	const double eg = (.05 + .10 * ha + .10 * com * (1 - mov) + .22 * com * mov + .13 * qk + .17 * tez + .30 * ck) * (1 - uz) + std::sin(nefes * 1.6) * .010;
	const Basis hd = (fy(yan + sb.y) * fx(eg - np * .55 * na * (1 - uz) - .16 * uz + sb.x + clampf(meyl_i.y, -.2, .2)) * fz(sb.z + clampf(meyl_i.x, -.16, .16))).orthonormalized();
	const Basis hp = s.ferq(S_CANAQ).orthonormalized();
	const Sumuk bel[3] = { S_BEL, S_BEL1, S_BEL2 };
	Basis srb[3];
	for (int i = 0; i < 3; i++) srb[i] = s.ferq(bel[i]);
	const double klp = maxf(lerpf(.88, .22, ha) * (1 - uz) * (1 - .4 * ck), .30 * mov);
	for (int i = 0; i < 3; i++) { // yazının öz gövdə hərəkəti (yelləncək, nəfəs) saxlanır, üstünə döyüş duruşu qoyulur
		double p = (i + 1) / 3.0;
		Basis kl2 = fy(yan * p * (1 - ha)) * fx((eg * .6 + sb.x) * p) * fz(sb.z * p) * srb[i];
		Basis hd2 = hp.slerp(hd, p);
		s.yer(bel[i]);
		s.fir(bel[i], zrb_d[i + 1] * hd2.orthonormalized().slerp(kl2.orthonormalized(), klp) * s.Rst(bel[i]).basis);
	}
	for (int k = 0; k < 2; k++) s.yer(yanda(S_BUD, k));

	// --- baş ---
	const Transform3D sf = kok_yeri(uz);
	const Basis si = sf.basis.inverse();
	s.yer(S_BOYUN);
	const Basis bb = si * fy(lerpf(by, ny, na)) * fx(lerpf(bp, np, na) - .10 * na * (1 - uz) - .28 * ck + sb.x * .5) * fz(-.17 * na * (tab ? 0.0 : 1.0) + sb.z * .6) * R180;
	s.fir(S_BOYUN, s.ferq(S_BEL2).orthonormalized().slerp(bb.orthonormalized(), .5) * s.Rst(S_BOYUN).basis);
	s.yer(S_BAS);
	s.fir(S_BAS, Basis(Quaternion().slerp(zrb_d[5].get_rotation_quaternion(), .6)) * bb * s.Rst(S_BAS).basis);
	for (int k = 0; k < 2; k++) {
		s.yer(yanda(S_KUREK, k));
		s.yer(yanda(S_BAZU, k));
	}
	for (int k = 0; k < 2; k++) {
		const double i = k == SOL ? 1.0 : -1.0;
		Vector3 yn = V(.8 * i, 0, .35);
		if (uz < .5) yn = (fy(ayaq[k].var ? angle_difference(gyaw, ayaq[k].y) * .7 : 0.0) * V(.06 * i, -.15, 1.0)).lerp(dq * V(.05 * i, -.15, 1.0), mov);
		s.iki(yanda(S_BUD, k), yanda(S_BALDIR, k), yanda(S_AYAQ, k), ay[k], yn, V_SAG);
		s.fir(yanda(S_AYAQ, k), ab[k]);
	}

	// --- silah və qollar ---
	const Vector3 goz = sf * (s.G(S_BAS) * (s.Rst(S_BAS).affine_inverse() * V(-.032, 1.686, .094)));
	goz_y = goz;
	kok = sf;
	if (S && ta < .5) {
		silah_tut(sf, si, goz, na, uz);
		sol_el = (sf * s.G(S_EL)).affine_inverse() * silah_n;
	} else if (S && tek.ad == K_SARIMA) {
		silah_n = sf * s.G(S_BEL2) * (s.Rst(S_BEL2).affine_inverse() * Transform3D(fz(.55) * fx(-PI_ * .5) * fz(PI_ * .5), V(.02, 1.30, -.24)));
	} else if (S) {
		silah_n = sf * s.G(S_EL) * sol_el;
	}
}

Transform3D Govde::kok_yeri(double uz) const {
	double u = smoothstep(0, 1, uz);
	return Transform3D(fx(-u * (PI_ * .5 - .06)) * R180, V(0, .075 * u + .25 * std::sin(u * PI_), 1.30 * u));
}

void Govde::silah_tut(const Transform3D &sf, const Basis &si, const Vector3 &goz, double na, double uz) {
	const Silah &w = *S;
	const double tt = std::sin(nefes * 1.6) * .004, ty = std::sin(nefes * 1.1 + 1.0) * .003;
	const Basis bn = fy(ny + ty + sb.y * .7) * fx(np + tt + sb.x * -.5 + tepme * .030) * fz(sb.z * .5);
	const Vector3 on = goz + bn * V(0, -w.nh, -w.goz + tepme * .030);
	// sakit: lülə aşağı-sola; hazır: qundaq çiyində, lülə 30° aşağı; qaçışda silah sinədə
	const double sal = std::sin(faz * TAU * 2) * .035 * mv;
	Basis ba = w.tapanca ? fx(-.75) : fy(.62 + ny * .5) * fx(-.62 + sal * .6);
	Vector3 oa = goz + (w.tapanca ? V(-.02, -.42, -.24) : V(-.01, -.40 + sal * .3, -.17));
	const Basis hb = fy(ny + .10) * fx(-.50 + np * .5 + sal * .5);
	const Vector3 ho = goz + fy(ny) * V(.035, -.165, -w.goz + .015) + hb * V(0, -w.nh, 0) * .5;
	const double hw = smoothstep(0, 1, hk);
	ba = ba.orthonormalized().slerp(hb.orthonormalized(), hw);
	oa = oa.lerp(ho, hw);
	if (qk > 0) {
		ba = ba.orthonormalized().slerp((fy(1.0 + std::sin(faz * TAU) * .10) * fx(.45 + sal)).orthonormalized(), qk);
		oa = oa.lerp(goz + V(.02 + std::sin(faz * TAU) * .025, -.38 + sal * .5, -.18), qk);
	}
	const double k = maxf(na, uz);
	Tutus::Doldurma d;
	if (doldur_u >= 0) {
		const double u = clampf(doldur_u, 0, 1) * 6;
		if (w.Tek()) d = Tutus::tek_doldurma(hisse, w, u < .5 ? 0 : (u > 5.5 ? 2 : 1), u < .5 ? u * 2 : (u > 5.5 ? (u - 5.5) * 2 : u - .5 - std::floor(u - .5)), V(-.12, -.32, .10));
		else d = Tutus::doldurma(hisse, w, clampf(doldur_u, 0, 1), true, V(-.12, -.32, .10));
	}
	const Basis sil = sf.basis * Basis(Quaternion().slerp(zrb_d[3].get_rotation_quaternion(), .7)) * si; // zərbədə silah da yerindən oynayır
	Basis wb = sil * ba.orthonormalized().slerp(bn.orthonormalized(), k);
	Vector3 wo = oa.lerp(on, k);
	if (d.egim > 0) {
		wb = wb * fx(.22 * d.egim) * fz(.25 * d.egim);
		wo += V(.03, -.05, .02) * d.egim;
	}
	silah_n = Transform3D(wb, wo);
	const Transform3D ws = sf.affine_inverse() * silah_n;
	Tutus::El L = d.var ? d.sol : Tutus::sol(hisse, w);
	Tutus::El Rr = d.var ? d.sag : Tutus::sag(hisse, w);
	double sg = d.var ? d.surgu : (w.surgulu ? 0.0 : tepme), qx = 0;
	if (w.Dq == EDaraq::Baraban || w.Dq == EDaraq::Raket || w.bPompa) sg = 0;
	if (surgu_u >= 0 && w.bPompa) {
		const Tutus::Pompa c = Tutus::pompa_cek(hisse, w, surgu_u);
		L = c.sol;
		sg = c.surgu;
	} else if (surgu_u >= 0) {
		Tutus::Surgu c = Tutus::surgu_cek(hisse, w, surgu_u);
		Rr = c.sag;
		sg = c.surgu;
		qx = c.qalx;
	}
	Tutus::hisseler(hisse, w, sg, qx, 0, d.cekme);
	if (hisse.daraq) {
		hisse.daraq->set_transform(d.var ? d.daraq * hisse.daraq0 : hisse.daraq0);
		hisse.daraq->set_visible(d.var ? d.gor : !w.Tek() && !boru_bos);
	}
	const Vector3 as = si * V_ALT, sgv = si * V_SAG;
	s.tut(SAG, ws * Rr.p, ws.basis * Rr.f, ws.basis * Rr.o, as + sgv * .55);
	if (yara_tut != Zona::YOX && !d.var) { // sol əl yaranı sıxır
		Transform3D z = s.g[bag_s[yara_tut]] * bag_t[yara_tut];
		Vector3 q = z * V(.02, 0, -.09);
		s.tut(SOL, q, (si * V(.8, -.4, 0)).normalized(), (z.origin - q).normalized(), as - sgv * .45);
	} else if (dk < .5) {
		s.tut(SOL, ws * L.p, ws.basis * L.f, ws.basis * L.o, as - sgv * .45);
	}
}

void Govde::vurulma(const Vector3 &yon, double guc, int zona) {
	Vector3 l = dunya.basis.inverse() * yon;
	const double g = clampf(guc, .1, 1.0), tr = randf() < .5 ? -1.0 : 1.0;
	double sag = Zona::Teref(zona) ? double(Zona::Teref(zona)) : tr;
	switch (Zona::Hisse(zona)) {
		case EHisse::Bud:
		case EHisse::Baldir:
			cov += 2.6 * g;
			sbv += V(3.0, 1.0 * sag, 3.4 * sag) * g;
			break;
		case EHisse::Bazu:
		case EHisse::Said:
			sbv += V(1.4, -6.5 * sag, 2.0 * sag) * g;
			cov += .7 * g;
			break;
		case EHisse::Bas: sbv += V(-l.z * 7.0, l.x * 5.0, l.x * 4.0) * g; break;
		default:
			sbv += V(4.5 * g - l.z * 3.0, 2.0 * tr, l.x * 4.0) * g;
			cov += 1.6 * g;
	}
	cekil = maxf(cekil, .35 * g);
	if (mocap_var()) {
		const EHisse h = Zona::Hisse(zona);
		const bool govde = h == EHisse::Sine || h == EHisse::Qarin || h == EHisse::Bas || h == EHisse::Boyun;
		zrb = Tek();
		zrb.ad = l.z < -.3 ? K_Z7 : (govde && g > .75 ? K_Z6 : (g > .5 ? Klip(K_Z4 + (randf() < .5)) : Klip(K_Z0 + FMath::RandHelper(4))));
		zrb.uz = yazi(zrb.ad).uz;
		zrb.guc = .55 + .45 * g;
	}
}
void Govde::diksin(double x) {
	cekil = clampf(maxf(cekil, x), 0, 1);
	sbv += V(randf_range(.5, 1.6), randf_range(-1, 1), randf_range(-1, 1)) * x;
}
void Govde::atis() {
	tepme = 1.0;
	sbv += V(-.55, randf_range(-.15, .35), randf_range(-.2, .2));
}

} // namespace gd
