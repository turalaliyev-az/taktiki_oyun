// Tüstü və partlayış bişirici: 3B maye simulyasiyası (MacCormack advek., burulğan gücləndirmə, təzyiq üçün qırmızı-qara SOR)
// və altı tərəfdən işıqlandırma. Nəticə hər effekt üçün iki şəkildir (8x8 kadr):
//   <ad>_a.png  rgb: sağdan, soldan, yuxarıdan düşən işıq, a: örtmə
//   <ad>_b.png  rgb: aşağıdan, arxadan, öndən düşən işıq, a: istilik (alovun parlaqlığı)
// Qurmaq və işlətmək: ./tustu.sh   Oyun bunu çağırmır, yalnız hazır şəkilləri oxuyur.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
#include <vector>
#include <zlib.h>

using Sahe = std::vector<float>;

static uint32_t xash(int x, int y, int z) {
	uint32_t h = uint32_t(x) * 374761393u + uint32_t(y) * 668265263u + uint32_t(z) * 2147483647u;
	h = (h ^ (h >> 13)) * 1274126177u;
	return h ^ (h >> 16);
}
static float r01(int x, int y, int z) { return float(xash(x, y, z) & 0xFFFFFF) / 16777215.f; }
static float yum(float t) { return t * t * (3 - 2 * t); }
/// Hamar küy, -1..1
static float kuy(float x, float y, float z) {
	const int i = int(std::floor(x)), j = int(std::floor(y)), k = int(std::floor(z));
	const float u = yum(x - i), v = yum(y - j), w = yum(z - k);
	float s = 0;
	for (int c = 0; c < 8; c++) s += r01(i + (c & 1), j + ((c >> 1) & 1), k + (c >> 2)) * ((c & 1) ? u : 1 - u) * ((c & 2) ? v : 1 - v) * ((c & 4) ? w : 1 - w);
	return s * 2 - 1;
}
static float fbm(float x, float y, float z, int n) {
	float s = 0, g = .5f;
	for (int i = 0; i < n; i++, g *= .5f, x *= 2.03f, y *= 2.03f, z *= 2.03f) s += g * kuy(x + i * 17.3f, y - i * 9.1f, z + i * 4.7f);
	return s;
}
static float kec(float a, float b, float x) { x = std::clamp((x - a) / (b - a), 0.f, 1.f); return yum(x); }

struct Maye {
	int N, H;            ///< en və dərinlik N, hündürlük H xana
	Sahe u, v, w, d, t;  ///< sürət (xana/addım), tüstü, istilik
	Sahe a1, a2, p, dv, wx, wy, wz, wm;
	Sahe kx, ky, kz;     ///< hər hissənin ilk yeri: detal küyü axınla birlikdə daşınır
	bool yer = true;     ///< altında torpaq var
	float qaldirma = .1f, agirliq = .02f, soyuma = .985f, itme = 1.f, burulgan = .25f, surtunme = 1.f, genis = 0.f; ///< genis: isti qazın genişlənməsi

	Maye(int n, int h) : N(n), H(h) {
		for (Sahe *s : { &u, &v, &w, &d, &t, &a1, &a2, &p, &dv, &wx, &wy, &wz, &wm, &kx, &ky, &kz }) s->assign(size_t(N) * N * H, 0.f);
		her([&](int x, int y, int z, size_t i) { kx[i] = float(x); ky[i] = float(y); kz[i] = float(z); });
	}
	size_t ix(int x, int y, int z) const { return (size_t(y) * N + z) * N + x; }
	float oxu(const Sahe &s, float x, float y, float z) const {
		x = std::clamp(x, 0.f, N - 1.001f);
		y = std::clamp(y, 0.f, H - 1.001f);
		z = std::clamp(z, 0.f, N - 1.001f);
		const int i = int(x), j = int(y), k = int(z);
		const float a = x - i, b = y - j, c = z - k;
		const size_t q = ix(i, j, k), Y = size_t(N) * N, Z = size_t(N);
		const float e0 = (s[q] * (1 - a) + s[q + 1] * a) * (1 - c) + (s[q + Z] * (1 - a) + s[q + Z + 1] * a) * c;
		const float e1 = (s[q + Y] * (1 - a) + s[q + Y + 1] * a) * (1 - c) + (s[q + Y + Z] * (1 - a) + s[q + Y + Z + 1] * a) * c;
		return e0 * (1 - b) + e1 * b;
	}
	template <class F> void her(F f) {
#pragma omp parallel for schedule(static)
		for (int y = 0; y < H; y++)
			for (int z = 0; z < N; z++)
				for (int x = 0; x < N; x++) f(x, y, z, ix(x, y, z));
	}
	/// MacCormack: kiçik burulğanlar itmir, nəticə qonşu qiymətlərlə hüdudlanır
	void dasi(Sahe &s, Sahe &c) {
		her([&](int x, int y, int z, size_t i) { a1[i] = oxu(s, x - u[i], y - v[i], z - w[i]); });
		her([&](int x, int y, int z, size_t i) { a2[i] = oxu(a1, x + u[i], y + v[i], z + w[i]); });
		her([&](int x, int y, int z, size_t i) {
			const float X = std::clamp(x - u[i], 0.f, N - 1.001f), Y = std::clamp(y - v[i], 0.f, H - 1.001f), Z = std::clamp(z - w[i], 0.f, N - 1.001f);
			const size_t q = ix(int(X), int(Y), int(Z)), yy = size_t(N) * N, zz = size_t(N);
			float mn = 1e9f, mx = -1e9f;
			for (size_t o : { size_t(0), size_t(1), zz, zz + 1, yy, yy + 1, yy + zz, yy + zz + 1 }) {
				mn = std::min(mn, s[q + o]);
				mx = std::max(mx, s[q + o]);
			}
			c[i] = std::clamp(a1[i] + .5f * (s[i] - a2[i]), mn, mx);
		});
	}
	void kenar() {
		her([&](int x, int y, int z, size_t i) {
			if (y == 0 && yer) v[i] = std::max(v[i], 0.f);
			const float k = float(std::min({ x, z, N - 1 - x, N - 1 - z, H - 1 - y })); // açıq kənarda sürət yumşaq sönür
			if (k < 6) {
				const float g = .80f + .20f * k / 6;
				u[i] *= g; v[i] *= g; w[i] *= g; d[i] *= .90f + .1f * k / 6;
			}
		});
	}
	void addim(int no) {
		const size_t Y = size_t(N) * N, Z = size_t(N);
		// burulğan gücləndirmə
		her([&](int x, int y, int z, size_t i) {
			if (x < 1 || y < 1 || z < 1 || x > N - 2 || y > H - 2 || z > N - 2) { wm[i] = 0; return; }
			wx[i] = .5f * (w[i + Y] - w[i - Y] - v[i + Z] + v[i - Z]);
			wy[i] = .5f * (u[i + Z] - u[i - Z] - w[i + 1] + w[i - 1]);
			wz[i] = .5f * (v[i + 1] - v[i - 1] - u[i + Y] + u[i - Y]);
			wm[i] = std::sqrt(wx[i] * wx[i] + wy[i] * wy[i] + wz[i] * wz[i]);
		});
		her([&](int x, int y, int z, size_t i) {
			v[i] += qaldirma * t[i] - agirliq * d[i];
			if (x < 2 || y < 2 || z < 2 || x > N - 3 || y > H - 3 || z > N - 3) return;
			float gx = wm[i + 1] - wm[i - 1], gy = wm[i + Y] - wm[i - Y], gz = wm[i + Z] - wm[i - Z];
			const float m = 1.f / (std::sqrt(gx * gx + gy * gy + gz * gz) + 1e-4f), e = burulgan * std::min(d[i] + t[i], 1.f);
			gx *= m; gy *= m; gz *= m;
			u[i] += e * (gy * wz[i] - gz * wy[i]);
			v[i] += e * (gz * wx[i] - gx * wz[i]);
			w[i] += e * (gx * wy[i] - gy * wx[i]);
		});
		kenar();
		// təzyiq: ∇·v = 0
		her([&](int x, int y, int z, size_t i) {
			const float l = x > 0 ? u[i - 1] : u[i], r = x < N - 1 ? u[i + 1] : u[i], b = y > 0 ? v[i - Y] : (yer ? -v[i] : v[i]), q = y < H - 1 ? v[i + Y] : v[i], f = z > 0 ? w[i - Z] : w[i], n = z < N - 1 ? w[i + Z] : w[i];
			dv[i] = .5f * (r - l + q - b + n - f) - genis * t[i];
		});
		for (int k = 0; k < 44; k++)
			for (int c = 0; c < 2; c++) {
#pragma omp parallel for schedule(static)
				for (int y = 0; y < H; y++)
					for (int z = 0; z < N; z++)
						for (int x = (y + z + c) & 1; x < N; x += 2) {
							const size_t i = ix(x, y, z);
							const float s = (x > 0 ? p[i - 1] : 0) + (x < N - 1 ? p[i + 1] : 0) + (y > 0 ? p[i - Y] : (yer ? p[i] : 0)) + (y < H - 1 ? p[i + Y] : 0) + (z > 0 ? p[i - Z] : 0) + (z < N - 1 ? p[i + Z] : 0);
							p[i] += 1.75f * ((s - dv[i]) / 6.f - p[i]);
						}
			}
		her([&](int x, int y, int z, size_t i) {
			u[i] -= .5f * ((x < N - 1 ? p[i + 1] : 0) - (x > 0 ? p[i - 1] : 0));
			v[i] -= .5f * ((y < H - 1 ? p[i + Y] : 0) - (y > 0 ? p[i - Y] : (yer ? p[i] : 0)));
			w[i] -= .5f * ((z < N - 1 ? p[i + Z] : 0) - (z > 0 ? p[i - Z] : 0));
		});
		// daşınma
		static Sahe b1, b2, b3, b4, b5, b6, b7, b8;
		for (Sahe *s : { &b1, &b2, &b3, &b4, &b5, &b6, &b7, &b8 }) s->resize(u.size());
		dasi(u, b1); dasi(v, b2); dasi(w, b3); dasi(d, b4); dasi(t, b5);
		her([&](int x, int y, int z, size_t i) {
			const float X = x - u[i], Y = y - v[i], Z = z - w[i];
			b6[i] = oxu(kx, X, Y, Z); b7[i] = oxu(ky, X, Y, Z); b8[i] = oxu(kz, X, Y, Z);
		});
		u.swap(b1); v.swap(b2); w.swap(b3); d.swap(b4); t.swap(b5); kx.swap(b6); ky.swap(b7); kz.swap(b8);
		her([&](int, int, int, size_t i) { d[i] *= itme; t[i] *= soyuma; t[i] = std::max(t[i] - .0012f, 0.f); u[i] *= surtunme; v[i] *= surtunme; w[i] *= surtunme; });
		(void)no;
	}
};

// ---------- çəkmə ----------
struct Kadr { std::vector<float> c; }; ///< 8 kanal: sağ, sol, yuxarı, alfa, aşağı, arxa, ön, istilik

/// kes: detal küyünün gücü, six: optik sıxlıq
static bool tez = false; ///< TEZ=1: yalnız önizləmə kadrları
static const int ONIZ[] = { 0, 1, 2, 4, 7, 11, 16, 24, 32, 42, 52, 62 };
static Kadr cek(const Maye &m, int S, float six, float kes, int f, float al_six) {
	if (tez && std::find(std::begin(ONIZ), std::end(ONIZ), f % 64) == std::end(ONIZ)) return { std::vector<float>(size_t(S) * S * 8, 0.f) };
	const int N = m.N, H = m.H;
	const size_t Y = size_t(N) * N;
	Sahe r(m.d.size()), is(m.d.size());
	// toru aşan incə detal: kənarlar axınla daşınan küylə yeyilir
#pragma omp parallel for schedule(static)
	for (int y = 0; y < H; y++)
		for (int z = 0; z < N; z++)
			for (int x = 0; x < N; x++) {
				const size_t i = m.ix(x, y, z);
				float q = m.d[i];
				if (q > .001f) {
					const float n = .75f * fbm(m.kx[i] * .15f, m.ky[i] * .15f, m.kz[i] * .15f, 3) + .45f * fbm(x * .07f, y * .07f, z * .07f, 2);
					q = std::max(q - kes * (.35f + n) * std::exp(-q * 1.6f), 0.f);
				}
				r[i] = q * six;
				is[i] = m.t[i];
			}
	// altı tərəfdən udulma: oxlar boyu yığılan sıxlıq. Səpələnmə çoxdur, ona görə işıq bir az dərinə işləyir
	Sahe isq[6];
	for (Sahe &s : isq) s.assign(r.size(), 0.f);
	const float k = .62f;
	auto sup = [&](int no, int say, auto idx, int A, int B) {
#pragma omp parallel for collapse(2) schedule(static)
		for (int a = 0; a < A; a++)
			for (int b = 0; b < B; b++) {
				float yig = 0;
				for (int s = 0; s < say; s++) {
					const size_t i = idx(a, b, s);
					yig += r[i] * .5f;
					isq[no][i] = .80f * std::exp(-yig * k) + .20f * std::exp(-yig * k * .2f);
					yig += r[i] * .5f;
				}
			}
	};
	sup(0, N, [&](int y, int z, int s) { return m.ix(N - 1 - s, y, z); }, H, N); // sağdan gələn işıq
	sup(1, N, [&](int y, int z, int s) { return m.ix(s, y, z); }, H, N);
	sup(2, H, [&](int z, int x, int s) { return m.ix(x, H - 1 - s, z); }, N, N);
	sup(3, H, [&](int z, int x, int s) { return m.ix(x, s, z); }, N, N);
	sup(4, N, [&](int y, int x, int s) { return m.ix(x, y, s); }, H, N);         // arxadan (z = 0)
	sup(5, N, [&](int y, int x, int s) { return m.ix(x, y, N - 1 - s); }, H, N); // öndən
	for (Sahe &s : isq) { // işığın yayılması: kölgə kənarı yumşalır
		Sahe q = s;
#pragma omp parallel for schedule(static)
		for (int y = 1; y < H - 1; y++)
			for (int z = 1; z < N - 1; z++)
				for (int x = 1; x < N - 1; x++) {
					const size_t i = m.ix(x, y, z);
					s[i] = q[i] * .4f + .1f * (q[i - 1] + q[i + 1] + q[i - Y] + q[i + Y] + q[i - N] + q[i + N]);
				}
	}
	Kadr o;
	o.c.assign(size_t(S) * S * 8, 0.f);
#pragma omp parallel for schedule(dynamic, 4)
	for (int py = 0; py < S; py++)
		for (int px = 0; px < S; px++) {
			const float x = (px + .5f) / S * N - .5f, y = (1.f - (py + .5f) / S) * H - .5f;
			float T = 1, c[8] = {};
			for (float z = N - 1.f; z >= 0; z -= .5f) {
				const float q = m.oxu(r, x, y, z), h = m.oxu(is, x, y, z);
				if (q < 1e-4f && h < 1e-3f) continue;
				const float a = 1 - std::exp(-q * .5f);
				static const int YER[6] = { 0, 1, 2, 4, 5, 6 };
				for (int i = 0; i < 6; i++) c[YER[i]] += T * a * m.oxu(isq[i], x, y, z);
				c[7] += T * h * h * al_six * .5f;
				T *= 1 - a;
				if (T < .004f) break;
			}
			c[3] = 1 - T;
			const float bx = std::abs((px + .5f) / S * 2 - 1), by = std::abs((py + .5f) / S * 2 - 1);
			const float kn = 1.f - kec(.88f, .99f, std::max(bx, m.yer && py > S / 2 ? 0.f : by)); // kadrın kənarı sıfıra enir
			for (int i = 0; i < 8; i++) o.c[(size_t(py) * S + px) * 8 + i] = c[i] * kn;
		}
	return o;
}

static void png(const std::string &yol, int S, const std::vector<uint8_t> &p) {
	std::vector<uint8_t> xam;
	for (int y = 0; y < S; y++) { // süzgəc 2 (yuxarıdan fərq): hamar şəkil yaxşı sıxılır
		xam.push_back(2);
		for (int x = 0; x < S * 4; x++) xam.push_back(uint8_t(p[size_t(y) * S * 4 + x] - (y ? p[size_t(y - 1) * S * 4 + x] : 0)));
	}
	uLongf n = compressBound(xam.size());
	std::vector<uint8_t> s(n);
	compress2(s.data(), &n, xam.data(), xam.size(), 9);
	FILE *f = std::fopen(yol.c_str(), "wb");
	if (!f) { std::perror(yol.c_str()); std::exit(1); }
	const uint8_t bas[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
	std::fwrite(bas, 1, 8, f);
	auto parca = [&](const char *ad, const uint8_t *v, size_t uz) {
		uint8_t b[8] = { uint8_t(uz >> 24), uint8_t(uz >> 16), uint8_t(uz >> 8), uint8_t(uz) };
		std::memcpy(b + 4, ad, 4);
		uLong c = crc32(crc32(0, b + 4, 4), v, uInt(uz));
		const uint8_t e[4] = { uint8_t(c >> 24), uint8_t(c >> 16), uint8_t(c >> 8), uint8_t(c) };
		std::fwrite(b, 1, 8, f);
		std::fwrite(v, 1, uz, f);
		std::fwrite(e, 1, 4, f);
	};
	const uint8_t ih[13] = { 0, 0, uint8_t(S >> 8), uint8_t(S), 0, 0, uint8_t(S >> 8), uint8_t(S), 8, 6, 0, 0, 0 };
	parca("IHDR", ih, 13);
	parca("IDAT", s.data(), n);
	const uint8_t bos = 0;
	parca("IEND", &bos, 0);
	std::fclose(f);
}

/// Kadrları 8x8 vərəqə yaz. Rənglər örtməyə bölünür (düz alfa), qaranlıq kənar qalmır
static void vereq(const std::string &yol, const std::vector<Kadr> &k, int S) {
	const int W = S * 8;
	std::vector<uint8_t> A(size_t(W) * W * 4), B(size_t(W) * W * 4);
	float mx = 1e-6f;
	for (const Kadr &q : k)
		for (size_t i = 7; i < q.c.size(); i += 8) mx = std::max(mx, q.c[i]);
	auto b = [](float x) { return uint8_t(std::clamp(x, 0.f, 1.f) * 255.f + .5f); };
#pragma omp parallel for
	for (int f = 0; f < 64; f++)
		for (int y = 0; y < S; y++)
			for (int x = 0; x < S; x++) {
				const float *c = &k[size_t(f)].c[(size_t(y) * S + x) * 8];
				const size_t o = (size_t((f / 8) * S + y) * W + (f % 8) * S + x) * 4;
				const float a = std::max(c[3], .004f);
				A[o] = b(c[0] / a); A[o + 1] = b(c[1] / a); A[o + 2] = b(c[2] / a); A[o + 3] = b(c[3]);
				B[o] = b(c[4] / a); B[o + 1] = b(c[5] / a); B[o + 2] = b(c[6] / a); B[o + 3] = b(std::sqrt(c[7] / mx));
			}
	png(yol + "_a.png", W, A);
	png(yol + "_b.png", W, B);
	std::printf("%s: istilik maks %.2f\n", yol.c_str(), mx);
}

int main(int n, char **a) {
	const std::string q = n > 1 ? a[1] : ".", ne = n > 2 ? a[2] : "hamisi";
	const int S = 256;
	tez = std::getenv("TEZ") != nullptr;
	auto lazim = [&](const char *x) { return ne == "hamisi" || ne == x; };
	auto r = [](int i, int k) { return r01(i, k, 77) * 2 - 1; };

	if (lazim("partlayis")) { // yerdə partlayış: od kürəsi, göbələk kimi qalxan tünd tüstü
		Maye m(112, 112);
		m.qaldirma = .055f; m.agirliq = .0045f; m.soyuma = .958f; m.itme = .9965f; m.burulgan = .34f; m.surtunme = .982f; m.genis = .30f;
		const float c = 55.5f;
		m.her([&](int x, int y, int z, size_t i) {
			const float X = x - c, Y = y - 8.f, Z = z - c, l = std::sqrt(X * X + Y * Y + Z * Z), nn = fbm(x * .11f, y * .11f, z * .11f, 4), R = 14.f * (1 + .75f * nn), g = 1 - kec(R * .75f, R, l);
			if (g <= 0) return;
			const float s = 7.0f * g * (1 + 1.1f * fbm(x * .2f + 9, y * .2f, z * .2f, 3));
			m.d[i] = 2.3f * g; m.t[i] = 1.7f * g;
			m.u[i] = s * X / (l + 1); m.v[i] = s * (.55f + std::max(Y, 0.f) / (l + 1)); m.w[i] = s * Z / (l + 1);
		});
		std::vector<Kadr> k;
		for (int f = 0; f < 64; f++) {
			k.push_back(cek(m, S, .42f, .34f, f, .03f));
			for (int i = 0, e = f < 12 ? 1 : (f < 30 ? 2 : 3); i < e; i++) {
				m.addim(f);
				m.genis *= .86f;
			}
			const float son = f > 46 ? .95f : 1.f; // axırda seyrəlib itir
			for (float &x : m.d) x *= son;
		}
		vereq(q + "/partlayis", k, S);
	}
	if (lazim("torpaq")) { // mərminin qaldırdığı torpaq: maye deyil, ballistik uçan şırnaqlar. 400 min dənə, hava müqaviməti ölçüdən asılıdır
		Maye m(112, 112);
		struct Dene { float x, y, z, u, v, w, k, g; };
		std::vector<Dene> dn;
		const int SIRNAQ = 47, SAY = 400000;
		for (int i = 0; i < SAY; i++) {
			const int j = i % SIRNAQ;
			const float en = std::pow(r01(j, 1, 7), .75f) * .72f, az = (j + .7f * r01(j, 2, 7)) * 2.399963f, guc = (.45f + .55f * r01(j, 3, 7)) * (1.15f - .55f * en);
			const float q = std::pow(r01(i, 4, 7), .62f), yan = .016f + .045f * r01(j, 5, 7), a = r(i, 6), b = r(i, 7), c = r(i, 8);
			const float V = 6.1f * guc * (.10f + .90f * q);
			Dene d;
			d.x = 55.5f + r(i, 9) * 4; d.y = 1 + 3 * r01(i, 10, 7); d.z = 55.5f + r(i, 11) * 4;
			d.u = V * (std::sin(en) * std::cos(az) + yan * a); d.v = V * (std::cos(en) + yan * b); d.w = V * (std::sin(en) * std::sin(az) + yan * c);
			d.k = .026f + .075f * std::pow(r01(i, 12, 7), 2.f); // kiçik dənə tez dayanır
			d.g = .05f + .10f * r01(i, 13, 7);
			dn.push_back(d);
		}
		std::vector<Kadr> k;
		for (int f = 0; f < 64; f++) {
			for (int t = 0, e = f < 20 ? 1 : 2; t < e; t++)
#pragma omp parallel for
				for (int i = 0; i < SAY; i++) {
					Dene &d = dn[size_t(i)];
					const float n = .10f; // narın toz burulur
					d.u += -d.u * d.k + n * d.k * 9 * kuy(d.x * .09f, d.y * .09f, d.z * .09f);
					d.v += -d.v * d.k - d.g * .62f;
					d.w += -d.w * d.k + n * d.k * 9 * kuy(d.x * .09f + 30, d.y * .09f, d.z * .09f);
					d.x += d.u; d.y += d.v; d.z += d.w;
				}
			std::fill(m.d.begin(), m.d.end(), 0.f);
			const float sey = f > 30 ? std::max(1.f - (f - 30) / 34.f, 0.f) : 1.f;
			for (const Dene &d : dn) {
				if (d.y < 0 || d.y > 109 || d.x < 1 || d.z < 1 || d.x > 109 || d.z > 109) continue;
				const int x = int(d.x), y = int(d.y), z = int(d.z);
				const float a = d.x - x, b = d.y - y, c = d.z - z;
				for (int q = 0; q < 8; q++) m.d[m.ix(x + (q & 1), y + ((q >> 1) & 1), z + (q >> 2))] += .115f * sey * ((q & 1) ? a : 1 - a) * ((q & 2) ? b : 1 - b) * ((q & 4) ? c : 1 - c);
			}
			k.push_back(cek(m, S, .55f, .05f, f, 0));
		}
		vereq(q + "/torpaq", k, S);
	}
	if (lazim("bulud")) { // sərbəst tüstü yumağı: toz, barıt tüstüsü, uzunömürlü duman
		Maye m(96, 96);
		m.yer = false; m.qaldirma = .012f; m.agirliq = 0; m.soyuma = .985f; m.itme = .9985f; m.burulgan = .30f; m.surtunme = .975f; m.genis = .10f;
		m.her([&](int x, int y, int z, size_t i) {
			const float X = x - 47.5f, Y = y - 44.f, Z = z - 47.5f, l = std::sqrt(X * X + Y * Y + Z * Z), nn = fbm(x * .09f + 5, y * .09f, z * .09f + 3, 4), R = 15.f * (1 + 1.0f * nn), g = 1 - kec(R * .55f, R, l);
			m.d[i] = 1.3f * g; m.t[i] = .6f * g;
			m.u[i] = 1.9f * g * X / (l + 2) + .9f * g * kuy(x * .15f, y * .15f, z * .15f);
			m.v[i] = 1.9f * g * Y / (l + 2) + .9f * g * kuy(x * .15f + 40, y * .15f, z * .15f);
			m.w[i] = 1.9f * g * Z / (l + 2) + .9f * g * kuy(x * .15f, y * .15f + 40, z * .15f);
		});
		std::vector<Kadr> k;
		for (int f = 0; f < 64; f++) {
			k.push_back(cek(m, S, .30f, .26f, f, 0));
			for (int i = 0; i < 2; i++) {
				m.addim(f);
				m.genis *= .93f;
			}
			if (f > 34) for (float &x : m.d) x *= .955f;
		}
		vereq(q + "/bulud", k, S);
	}
	if (lazim("yanma")) { // davamlı yanğın: təkrarlanır (son 16 kadr başlanğıca qarışır)
		Maye m(96, 128);
		m.qaldirma = .085f; m.agirliq = .001f; m.soyuma = .935f; m.itme = .982f; m.burulgan = .30f; m.surtunme = .985f;
		auto menbe = [&](int f) {
			for (int y = 0; y < 5; y++)
				for (int z = 26; z < 70; z++)
					for (int x = 26; x < 70; x++) {
						const float l = std::hypot(x - 47.5f, z - 47.5f), nn = kuy(x * .16f, f * .16f, z * .16f), g = (1 - kec(5.f, 14.f, l + 6 * nn)) * (1 - y * .12f);
						if (g <= 0) continue;
						const size_t i = m.ix(x, y, z);
						m.t[i] = std::max(m.t[i], 1.5f * g); m.d[i] = std::max(m.d[i], .8f * g); m.v[i] = std::max(m.v[i], .7f * g);
					}
		};
		for (int f = 0; f < 90; f++) { menbe(f); m.addim(f); }
		std::vector<Kadr> k, s;
		for (int f = 0; f < 80; f++) {
			Kadr c = cek(m, S, .20f, .22f, f, .05f);
			(f < 64 ? k : s).push_back(c);
			for (int i = 0; i < 1; i++) { menbe(90 + f); m.addim(f); }
		}
		for (int f = 0; f < 16; f++) {
			const float g = f / 16.f;
			for (size_t i = 0; i < k[size_t(f)].c.size(); i++) k[size_t(f)].c[i] = k[size_t(f)].c[i] * g + s[size_t(f)].c[i] * (1 - g);
		}
		vereq(q + "/yanma", k, S);
	}
}
