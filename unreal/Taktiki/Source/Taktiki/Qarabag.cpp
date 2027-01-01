#include "Qarabag.h"

#include "Async/Async.h"
#include "HAL/Event.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"

namespace Qarabag {
namespace {
struct FOxu { ///< vektor.bin oxuyucusu
	const uint8 *P, *Son;
	template <class T> T Al() {
		T X;
		FMemory::Memcpy(&X, P, sizeof(T));
		P += sizeof(T);
		return X;
	}
	FString Yazi() {
		const int32 L = Al<uint8>();
		const FUTF8ToTCHAR C(reinterpret_cast<const ANSICHAR *>(P), L);
		P += L;
		return FString::ConstructFromPtrSize(C.Get(), C.Length());
	}
	TArray<FVector2f> Xy() {
		const int32 L = Al<int32>();
		TArray<FVector2f> V;
		V.SetNumUninitialized(L);
		FMemory::Memcpy(V.GetData(), P, L * 8);
		P += L * 8;
		return V;
	}
	void Xyz(TArray<FVector3f> &H, int32 &Bas, int32 &Say) {
		Say = Al<int32>();
		Bas = H.Num();
		H.AddUninitialized(Say);
		FMemory::Memcpy(H.GetData() + Bas, P, Say * 12);
		P += Say * 12;
	}
};
double Kuy(double X, double Z, double Olcu, int32 Oktava, double Yan) {
	double S = 0, A = 1, T = 0, F = 1 / Olcu;
	for (int32 I = 0; I < Oktava; I++, A *= .5, F *= 2.03) {
		S += A * FMath::PerlinNoise2D(FVector2D(X * F + 17.3 + Yan + I * 5.1, Z * F - 9.7 + I * 3.7));
		T += A;
	}
	return S / T;
}
FTorpaq *Tek = nullptr;
std::atomic<int32> Hal{ 0 }; ///< 0 yox, 1 yüklənir, 2 hazır
FEvent *Gozle() {
	static FEvent *E = FPlatformProcess::GetSynchEventFromPool(true);
	return E;
}
constexpr double TESIR = 20; ///< yolun yamacı düzəltdiyi ən böyük məsafə (m)
} // namespace

void FTorpaq::Hazirla() {
	Gozle();
	if (int32 B = 0; !Hal.compare_exchange_strong(B, 1)) return;
	Async(EAsyncExecution::Thread, [] {
		auto *T = new FTorpaq;
		T->Yukle();
		Tek = T;
		Hal = 2;
		Gozle()->Trigger();
	});
}
bool FTorpaq::Hazirdir() { return Hal == 2; }
const FTorpaq &FTorpaq::Al() {
	if (Hal != 2) {
		Hazirla();
		Gozle()->Wait();
	}
	return *Tek;
}

void FTorpaq::FTor::Qur(const TArray<TPair<FBox2f, int32>> &P) {
	Bas.SetNumZeroed(T * T + 1);
	auto Her = [&](auto F) {
		for (const auto &Q : P)
			for (int32 J = X(Q.Key.Min.Y); J <= X(Q.Key.Max.Y); J++)
				for (int32 I = X(Q.Key.Min.X); I <= X(Q.Key.Max.X); I++) F(J * T + I, Q.Value);
	};
	Her([&](int32 C, int32) { Bas[C + 1]++; });
	for (int32 C = 0; C < T * T; C++) Bas[C + 1] += Bas[C];
	L.SetNumUninitialized(Bas.Last());
	TArray<int32> K(Bas);
	Her([&](int32 C, int32 V) { L[K[C]++] = V; });
}

void FTorpaq::Yukle() {
	const double T0 = FPlatformTime::Seconds();
	const FString Q = FPaths::ProjectContentDir() / TEXT("Qarabag/");
	TArray64<uint8> A;
	TArray<uint8> V;
	Rl.SetNumZeroed((TOR_N + 1) * (TOR_N + 1));
	Or.SetNumZeroed(TOR_N * TOR_N);
	if (FFileHelper::LoadFileToArray(A, *(Q + TEXT("relyef.bin"))) && A.Num() == int64(Rl.Num()) * 2) FMemory::Memcpy(Rl.GetData(), A.GetData(), A.Num());
	else UE_LOG(LogTaktiki, Error, TEXT("Qarabağ: relyef.bin oxunmadı (%lld)"), A.Num());
	A.Reset();
	if (FFileHelper::LoadFileToArray(A, *(Q + TEXT("ortuk.bin"))) && A.Num() == Or.Num()) FMemory::Memcpy(Or.GetData(), A.GetData(), A.Num());
	else UE_LOG(LogTaktiki, Error, TEXT("Qarabağ: ortuk.bin oxunmadı"));
	A.Reset();
	Sm.SetNumZeroed((TOR_N + 1) * (TOR_N + 1));
	if (FFileHelper::LoadFileToArray(A, *(Q + TEXT("su.bin"))) && A.Num() == Sm.Num()) FMemory::Memcpy(Sm.GetData(), A.GetData(), A.Num());
	else UE_LOG(LogTaktiki, Error, TEXT("Qarabağ: su.bin oxunmadı"));
	if (!FFileHelper::LoadFileToArray(V, *(Q + TEXT("vektor.bin"))) || V.Num() < 32 || FMemory::Memcmp(V.GetData(), "QRB1", 4)) {
		UE_LOG(LogTaktiki, Error, TEXT("Qarabağ: vektor.bin oxunmadı"));
		V.Reset();
		V.SetNumZeroed(64);
	}
	FOxu O{ V.GetData() + 4, V.GetData() + V.Num() };
	for (int32 I = O.Al<int32>(); I > 0; I--) {
		FYol &Y = Yol.AddDefaulted_GetRef();
		Y.Nov = O.Al<uint8>();
		Y.En = O.Al<float>();
		Y.bKorpu = O.Al<uint8>() != 0;
		Y.Ad = O.Yazi();
		O.Xyz(Nq, Y.Bas, Y.Say);
	}
	const int32 YolNq = Nq.Num();
	for (int32 I = O.Al<int32>(); I > 0; I--) {
		FSu &Y = Su.AddDefaulted_GetRef();
		Y.Nov = O.Al<uint8>();
		Y.En = O.Al<float>();
		Y.Ad = O.Yazi();
		O.Xyz(Nq, Y.Bas, Y.Say);
	}
	const int32 SuNq = Nq.Num();
	for (int32 I = O.Al<int32>(); I > 0; I--) {
		FGol &G = Gol.AddDefaulted_GetRef();
		G.bCay = O.Al<uint8>() != 0;
		G.Y = O.Al<float>();
		G.Ad = O.Yazi();
		G.N = O.Xy();
		G.B = FBox2f(G.N);
	}
	for (int32 I = O.Al<int32>(); I > 0; I--) {
		FYerAdi &Y = Ad.AddDefaulted_GetRef();
		Y.Nov = EYer(O.Al<uint8>());
		Y.P.X = O.Al<float>();
		Y.P.Y = O.Al<float>();
		Y.Y = O.Al<float>();
		Y.Ad = O.Yazi();
	}
	for (int32 I = O.Al<int32>(); I > 0; I--) {
		FBinaX &B = Bina.AddDefaulted_GetRef();
		B.Nov = O.Al<uint8>();
		B.Kat = O.Al<uint8>();
		B.P = O.Al<FVector2f>();
		B.Uz = O.Al<float>();
		B.En = O.Al<float>();
		B.Yaw = O.Al<float>();
		B.Dolu = O.Al<float>();
	}
	for (int32 I = O.Al<int32>(); I > 0; I--) {
		FSaheX &B = Sahe.AddDefaulted_GetRef();
		B.Nov = ESahe(O.Al<uint8>());
		B.N = O.Xy();
		B.B = FBox2f(B.N);
	}
	for (int32 I = O.Al<int32>(); I > 0; I--) {
		FXett &X = Xett.AddDefaulted_GetRef();
		X.Nov = O.Al<uint8>();
		O.Xyz(Nq, X.Bas, X.Say);
	}
	// axtarış şəbəkələri
	YolSahib.SetNumUninitialized(SuNq);
	TArray<TPair<FBox2f, int32>> P;
	auto Parca = [&](int32 Bas, int32 Say, int32 Sahib, float E) {
		for (int32 I = Bas; I + 1 < Bas + Say; I++) {
			YolSahib[I] = Sahib;
			FBox2f B(ForceInit);
			B += FVector2f(Nq[I].X, Nq[I].Y);
			B += FVector2f(Nq[I + 1].X, Nq[I + 1].Y);
			P.Emplace(B.ExpandBy(E), I);
		}
	};
	for (int32 I = 0; I < Yol.Num(); I++) Parca(Yol[I].Bas, Yol[I].Say, I, Yol[I].En + float(TESIR));
	YolT.Qur(P);
	P.Reset();
	for (int32 I = 0; I < Su.Num(); I++) Parca(Su[I].Bas, Su[I].Say, I, Su[I].En + 24);
	SuT.Qur(P);
	P.Reset();
	for (int32 I = 0; I < Bina.Num(); I++) P.Emplace(FBox2f(Bina[I].P, Bina[I].P), I);
	BinaT.Qur(P);
	P.Reset();
	for (int32 I = 0; I < Gol.Num(); I++) P.Emplace(Gol[I].B, I);
	GolT.Qur(P);
	UE_LOG(LogTaktiki, Display, TEXT("Qarabağ: %d yol (%d düyün), %d çay, %d göl, %d ad, %d bina: %.2f s"), Yol.Num(), YolNq, Su.Num(), Gol.Num(), Ad.Num(), Bina.Num(), FPlatformTime::Seconds() - T0);
}

double FTorpaq::Xam(double X, double Z) const {
	const double U = (X + YARIM) / XANA, V = (Z + YARIM) / XANA;
	const int32 I = FMath::FloorToInt32(U), J = FMath::FloorToInt32(V);
	auto Cek = [](double T, double *W) {
		const double T2 = T * T, T3 = T2 * T;
		W[0] = (1 - 3 * T + 3 * T2 - T3) / 6, W[1] = (4 - 6 * T2 + 3 * T3) / 6, W[2] = (1 + 3 * T + 3 * T2 - 3 * T3) / 6, W[3] = T3 / 6;
	};
	double A[4], B[4], S = 0;
	Cek(U - I, A);
	Cek(V - J, B);
	for (int32 K = 0; K < 4; K++) S += B[K] * (A[0] * D(I - 1, J - 1 + K) + A[1] * D(I, J - 1 + K) + A[2] * D(I + 1, J - 1 + K) + A[3] * D(I + 2, J - 1 + K));
	return S;
}
double FTorpaq::SuPay(double X, double Z) const {
	const double U = (X + YARIM) / XANA, V = (Z + YARIM) / XANA;
	const int32 I = FMath::Clamp(FMath::FloorToInt32(U), 0, TOR_N - 1), J = FMath::Clamp(FMath::FloorToInt32(V), 0, TOR_N - 1);
	const uint8 *P = &Sm[J * (TOR_N + 1) + I];
	if (!(P[0] | P[1] | P[TOR_N + 1] | P[TOR_N + 2])) return 0;
	return FMath::BiLerp(P[0] / 255.0, P[1] / 255.0, P[TOR_N + 1] / 255.0, P[TOR_N + 2] / 255.0, U - I, V - J);
}
uint8 FTorpaq::Xana(double X, double Z) const { return Or[FMath::Clamp(FMath::FloorToInt32((Z + YARIM) / XANA), 0, TOR_N - 1) * TOR_N + FMath::Clamp(FMath::FloorToInt32((X + YARIM) / XANA), 0, TOR_N - 1)]; }
double FTorpaq::Mese(double X, double Z) const {
	const double U = X / XANA - .5, V = Z / XANA - .5, Fu = U - FMath::FloorToDouble(U), Fv = V - FMath::FloorToDouble(V), X0 = (FMath::FloorToDouble(U) + .5) * XANA, Z0 = (FMath::FloorToDouble(V) + .5) * XANA;
	auto M = [&](double A, double B) { return (Xana(A, B) >> 4) / 15.0; };
	return FMath::BiLerp(M(X0, Z0), M(X0 + XANA, Z0), M(X0, Z0 + XANA), M(X0 + XANA, Z0 + XANA), Fu, Fv);
}
double FTorpaq::Pay(EOrtuk O, double X, double Z) const {
	const double U = X / XANA - .5, V = Z / XANA - .5, Fu = U - FMath::FloorToDouble(U), Fv = V - FMath::FloorToDouble(V), X0 = (FMath::FloorToDouble(U) + .5) * XANA, Z0 = (FMath::FloorToDouble(V) + .5) * XANA;
	auto M = [&](double A, double B) { return Ortuk(A, B) == O ? 1.0 : 0.0; };
	return FMath::BiLerp(M(X0, Z0), M(X0 + XANA, Z0), M(X0, Z0 + XANA), M(X0 + XANA, Z0 + XANA), Fu, Fv);
}
bool FTorpaq::Icinde(const TArray<FVector2f> &L, double X, double Z) {
	bool b = false;
	for (int32 I = 0, J = L.Num() - 1; I < L.Num(); J = I++)
		if ((L[I].Y > Z) != (L[J].Y > Z) && X < double(L[J].X - L[I].X) * (Z - L[I].Y) / double(L[J].Y - L[I].Y) + L[I].X) b = !b;
	return b;
}

double FTorpaq::Yer(double X, double Z, double Addim, FNoqte *C) const {
	double H = Xam(X, Z);
	const double Sp = Addim < 14 ? SuPay(X, Z) : 0;
	if (Addim > 26 && !C) return H;
	constexpr double E = 15;
	const double Gx = (Xam(X + E, Z) - H) / E, Gz = (Xam(X, Z + E) - H) / E, Ml = FMath::Sqrt(Gx * Gx + Gz * Gz);
	// xırda relyef: peyk ölçməsi 30 m-likdir, arasını maillikdən asılı qabarıqlar doldurur
	double Kn = 0;
	if (Addim < 26) {
		const double Dik = Hamar(.35, .95, Ml), Orta = Hamar(.05, .35, Ml);
		Kn = (.10 + 1.5 * Orta + 3.2 * Dik) * (Addim < 13 ? Kuy(X, Z, 46, 2, 3) : Kuy(X, Z, 46, 1, 3) * .67);
		Kn += (1.4 * Orta + 2.2 * Dik) * (.35 - FMath::Abs(Kuy(X, Z, 84, 1, 40))) * 2; // yağışın yardığı qobular
		if (Addim < 7) Kn += (.05 + .22 * Orta) * Kuy(X, Z, 9, 2, 9);
		if (Dik > .01 && Addim < 10) Kn += Dik * (1.9 * FMath::Abs(Kuy(X, Z, 17, 2, 21)) - .5); // qayalı yamac
		const double Ek = Pay(EOrtuk::Ekin, X, Z) * (1 - Orta);
		Kn *= (1 - .75 * Ek) * (1 - Hamar(.02, .25, Sp) * .9);
	}
	// yol: en kəsikdə düz, kənarı yamaca birləşir
	const int32 Cl = FTor::X(Z) * FTor::T + FTor::X(X);
	double W = 0, Yw = 0, Td = 1e9, To = 1e9, Kes = 0;
	uint8 Tn = 255;
	for (int32 K = YolT.Bas[Cl]; K < YolT.Bas[Cl + 1]; K++) {
		const int32 I = YolT.L[K];
		const FVector3f &A = Nq[I], &B = Nq[I + 1];
		const double Dx = B.X - A.X, Dz = B.Y - A.Y, L2 = Dx * Dx + Dz * Dz, T = L2 > 1e-6 ? FMath::Clamp(((X - A.X) * Dx + (Z - A.Y) * Dz) / L2, 0.0, 1.0) : 0.0;
		const FYol &Y = Yol[YolSahib[I]];
		const double Ox = FMath::Sqrt(FMath::Square(X - A.X - Dx * T) + FMath::Square(Z - A.Y - Dz * T)), D = Ox - Y.En;
		if (D < Td) Td = D, To = Ox, Tn = Y.Nov;
		if (D > TESIR || Y.bKorpu || Y.Nov > 3) continue;
		const double Ds = FMath::Max(D, 0.0), w = FMath::Square(1 - Ds / TESIR) / FMath::Square(.25 + Ds);
		W += w;
		Yw += w * (A.Z + (B.Z - A.Z) * T);
		if (Y.Nov < 2) Kes = FMath::Max(Kes, 1 - Hamar(-.3, .6, D));
	}
	if (W > 0) {
		Yw /= W;
		const double Ds = FMath::Max(Td - .6, 0.0), Gen = FMath::Clamp(2.5 + 1.7 * FMath::Abs(Yw - H), 3.0, TESIR - 1.5), U = Hamar(0, Gen, Ds);
		H = FMath::Lerp(Yw, H, U);
		Kn *= Tn == 3 ? FMath::Lerp(.35, 1.0, U) : U;
		if (C == nullptr || Addim < 8) H -= .03 * Kes * (Addim < 8 ? 1 : 0); // asfalt lenti üstündən çəkilir
	}
	H += Kn;
	// çay yatağı
	double Ts = 1e9, Sy = -1e9;
	const bool bEnli = Sp > .003;
	if (bEnli) Ts = (.26 - Sp) * 55, Sy = Xam(X, Z) + 2.2 * Sp - .62; // enli çay
	for (int32 K = SuT.Bas[Cl]; K < SuT.Bas[Cl + 1] && !bEnli; K++) {
		const int32 I = SuT.L[K];
		const FVector3f &A = Nq[I], &B = Nq[I + 1];
		const double Dx = B.X - A.X, Dz = B.Y - A.Y, L2 = Dx * Dx + Dz * Dz, T = L2 > 1e-6 ? FMath::Clamp(((X - A.X) * Dx + (Z - A.Y) * Dz) / L2, 0.0, 1.0) : 0.0;
		const FSu &Y = Su[YolSahib[I]];
		const double D = FMath::Sqrt(FMath::Square(X - A.X - Dx * T) + FMath::Square(Z - A.Y - Dz * T)) + 1.6 * Kuy(X, Z, 12, 1, 77) * FMath::Min(1.0, Y.En / 4) - Y.En;
		if (D < Ts) Ts = D, Sy = A.Z + (B.Z - A.Z) * T - .35;
	}
	if (Ts < 24 && Td > .5 && !bEnli) { // yolun altında çay borudan keçir
		const double Db = .5 + FMath::Min(1.4, -FMath::Min(Ts, 0.0) * .25);
		if (Ts < 0) H = FMath::Min(H, Sy - Db * Hamar(0, 2.5, -Ts));
		else H = FMath::Lerp(FMath::Min(H, Sy + .05 + Ts * .10), H, Hamar(1.5, 22, Ts) * .999);
		if (Ts >= 0) H = FMath::Max(H, Sy + .04 + FMath::Min(Ts * .06, .5));
	}
	for (int32 K = GolT.Bas[Cl]; K < GolT.Bas[Cl + 1]; K++) {
		const FGol &G = Gol[GolT.L[K]];
		if (G.bCay || !G.B.IsInside(FVector2f(float(X), float(Z)))) continue;
		if (!Icinde(G.N, X, Z)) continue;
		Ts = -3, Sy = G.Y, H = FMath::Min(H, G.Y - 1.2);
	}
	if (C) C->Y = H, C->Yol = Td, C->Ox = To, C->YolNov = Tn, C->Su = Ts, C->SuY = Sy, C->Meyl = Ml, C->bEnli = bEnli;
	return H;
}
FVector2D FTorpaq::Meyl(double X, double Z, double E) const { return FVector2D(Yer(X + E, Z) - Yer(X - E, Z), Yer(X, Z + E) - Yer(X, Z - E)) / (2 * E); }

bool FTorpaq::Gorunur(const FVector2D &A, double Ha, const FVector2D &B, double Hb, double Addim) const {
	const double L = FVector2D::Distance(A, B), Ya = Xam(A.X, A.Y) + Ha, Yb = Xam(B.X, B.Y) + Hb;
	const int32 S = FMath::Clamp(int32(L / Addim), 1, 600);
	for (int32 I = 1; I < S; I++) {
		const double T = double(I) / S;
		const FVector2D P = FMath::Lerp(A, B, T);
		if (Xam(P.X, P.Y) + Mese(P.X, P.Y) * 5 * FMath::Min(1.0, FMath::Min(T, 1 - T) * L / 60) > FMath::Lerp(Ya, Yb, T)) return false;
	}
	return true;
}
bool FTorpaq::Sua(const FVector &P, const FVector &D, double Uz, FVector &Cix) const {
	double T = 0, Ev = 0;
	for (int32 I = 0; I < 900 && T < Uz; I++) {
		const FVector Q = P + D * T;
		const double F = Q.Z - Xam(Q.X, Q.Y);
		if (F <= 0) { // ikiyə bölmə
			double A = Ev, B = T;
			for (int32 K = 0; K < 20; K++) {
				const double M = (A + B) * .5;
				const FVector R = P + D * M;
				(R.Z - Xam(R.X, R.Y) > 0 ? A : B) = M;
			}
			Cix = P + D * B;
			return true;
		}
		Ev = T;
		T += FMath::Max(F * .45, 2.0);
	}
	return false;
}
const FYerAdi *FTorpaq::Yaxin(const FVector2D &P, double R, EYer Son) const {
	const FYerAdi *E = nullptr;
	double M = R * R;
	for (const FYerAdi &Y : Ad)
		if (const double X = FVector2D::DistSquared(Y.P, P); Y.Nov <= Son && X < M) M = X, E = &Y;
	return E;
}
const FYerAdi *FTorpaq::Tap(const FString &A) const {
	const FYerAdi *E = nullptr;
	for (const FYerAdi &Y : Ad)
		if (Y.Ad == A && (!E || Y.Nov < E->Nov)) E = &Y;
	return E;
}
namespace {
template <class TT, class FF> void Gez(const TT &T, const FBox2D &B, const FF &F) {
	for (int32 J = TT::X(B.Min.Y); J <= TT::X(B.Max.Y); J++)
		for (int32 I = TT::X(B.Min.X); I <= TT::X(B.Max.X); I++)
			for (int32 K = T.Bas[J * TT::T + I]; K < T.Bas[J * TT::T + I + 1]; K++) F(T.L[K], I, J);
}
} // namespace
void FTorpaq::Yollar_(const FBox2D &B, TFunctionRef<void(int32, int32)> F) const {
	TSet<int32> Gorulen;
	Gez(YolT, B, [&](int32 I, int32, int32) {
		bool b = false;
		Gorulen.Add(I, &b);
		if (!b) F(YolSahib[I], I);
	});
}
void FTorpaq::Sular_(const FBox2D &B, TFunctionRef<void(int32, int32)> F) const {
	TSet<int32> Gorulen;
	Gez(SuT, B, [&](int32 I, int32, int32) {
		bool b = false;
		Gorulen.Add(I, &b);
		if (!b) F(YolSahib[I], I);
	});
}
void FTorpaq::Binalar_(const FBox2D &B, TFunctionRef<void(const FBinaX &)> F) const {
	Gez(BinaT, B, [&](int32 I, int32, int32) {
		if (B.IsInside(FVector2D(Bina[I].P))) F(Bina[I]);
	});
}
} // namespace Qarabag
