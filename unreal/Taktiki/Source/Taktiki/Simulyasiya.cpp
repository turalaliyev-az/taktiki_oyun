// Planın simulyasiyası: iki saniyəlik addımlarla irəliləmə, görünmə və atəş. Yüzlərlə təsadüfi gedişdən uğur ehtimalı çıxır
#include "Algo/MaxElement.h"
#include "Async/ParallelFor.h"
#include "Emeliyyat.h"

using namespace Qarabag;

namespace {
constexpr double DT = 2, ADDIM = 15, MUDDET = 1000;
enum ENv : uint8 { PY, PK, RP, SN, TN, PD, TP, OS, RZ };
bool Arxada(ENv N) { return N == TP || N == RZ; }
struct FEl {
	ENv Nov = PY;
	double Say = 1, T0 = 0, Suret = 1.7;
	int32 Bas = 0;             ///< plandakı sırası
	TArray<FVector2D> Yol;     ///< ADDIM metrdən bir nöqtə
	double Gec = 0;            ///< helikopter və ya paraşütlə gəlmə vaxtı
	EDaxil Daxil = EDaxil::PIYADA;
	bool bRpg = false;
	bool Zireh() const { return Nov >= TN; }
};
struct FHv { EQuvve Nov; FVector2D H; double T0; int32 Bas; };
struct FHal { double Say, S; double Bsq = 0; bool bVar = true; };
double Poisson(FRandomStream &R, double L) {
	if (L <= 0) return 0;
	const double E = FMath::Exp(-L);
	int32 K = 0;
	for (double P = R.FRand(); P > E && K < 12; P *= R.FRand()) K++;
	return K;
}
/// Bir saniyədə gözlənilən itki (adam) və ya zirehli hədəfi vurma ehtimalı
double Zerer(ENv A, double Say, bool bRpg, ENv B, double M) {
	if (B < TN) {
		switch (A) {
			case PY: return Say * .0062 * FMath::Exp(-M / 120) * (M < 420);
			case PK: return (.034 + .004 * Say) * FMath::Exp(-M / 230) * (M < 620);
			case RP: return .012 * FMath::Exp(-M / 110) * (M < 300);
			case SN: return .020 * FMath::Exp(-M / 420) * (M < 800);
			case TN: return .055 * FMath::Exp(-M / 800) * (M < 2000);
			case PD: return .060 * FMath::Exp(-M / 600) * (M < 1500);
			case TP: return .016 * (M < 2600);
			case RZ: return .019 * (M < 3600);
			default: return 0;
		}
	}
	const double Z = B == TN ? 1 : B == PD ? 1.9 : 2.6;
	switch (A) {
		case PY: return bRpg ? .007 * Z * (M < 240) : .0035 * Z * (M < 70);
		case PK: return B == TN ? 0 : .0006 * Z * (M < 200);
		case RP: return .017 * Z * FMath::Exp(-M / 260) * (M < 310);
		case TN: return .030 * Z * FMath::Exp(-M / 1800) * (M < 2300);
		case PD: return .014 * Z * FMath::Exp(-M / 1500) * (M < 2000);
		case TP: return .004 * Z * (M < 1500);
		case RZ: return .0015 * Z * (M < 3600);
		default: return 0;
	}
}
struct FSim {
	const FEmr &E;
	TArray<FEl> B, D;
	TArray<FHv> H;
	TArray<TBitArray<>> Gr; ///< [biz * düşmən]: yolun hər addımında görünmə
	TArray<float> Ms;       ///< [biz] yolun addımında meşə
	TArray<TArray<float>> Mese;
	double Gorme_D = 1, Gorme_B = 1;
	explicit FSim(const FEmr &X) : E(X) {}

	void Qur() {
		for (int32 I = 0; I < E.Biz.Num(); I++) {
			const FQuvve &Q = E.Biz[I];
			if (!Q.Noqte.Num()) continue;
			if (QuvveT(Q.Nov).bHava) {
				H.Add({ Q.Nov, Q.Noqte.Last(), Q.T0, I });
				continue;
			}
			FEl X;
			X.Bas = I;
			X.Nov = Q.Nov == EQuvve::TANK ? TN : Q.Nov == EQuvve::PDM ? PD : PY;
			X.Say = Q.Nov == EQuvve::DESTE ? 6.5 : Q.Nov == EQuvve::MANQA ? 6 : 1; // oyunçunun dəstəsi təcrübəlidir
			X.bRpg = Q.Nov == EQuvve::MANQA;
			X.T0 = Q.T0;
			X.Suret = QuvveT(Q.Nov).Suret;
			X.Daxil = Q.Daxil;
			if (Q.Daxil == EDaxil::HELI) X.Gec = 62;
			if (Q.Daxil == EDaxil::PARASUT) X.Gec = 75;
			const TArray<FVector2D> &L = Q.Yol.Num() ? Q.Yol : Q.Noqte;
			X.Yol.Add(L[0]);
			for (int32 K = 1; K < L.Num(); K++) {
				const double M = FVector2D::Distance(L[K - 1], L[K]);
				for (double U = ADDIM; U < M + ADDIM * .5; U += ADDIM) X.Yol.Add(FMath::Lerp(L[K - 1], L[K], FMath::Min(U / M, 1.0)));
			}
			B.Add(X);
		}
		for (int32 I = 0; I < E.Dus.Num(); I++) {
			const FDusmenQ &Q = E.Dus[I];
			FEl X;
			X.Bas = I;
			X.Nov = ENv(Q.Nov);
			X.Say = Q.Say;
			X.Yol.Add(Q.P);
			D.Add(X);
		}
		Gr.SetNum(B.Num() * D.Num());
		ParallelFor(Gr.Num(), [&](int32 K) {
			const FEl &X = B[K / D.Num()], &Y = D[K % D.Num()];
			Gr[K].Init(false, X.Yol.Num());
			for (int32 I = 0; I < X.Yol.Num(); I++) Gr[K][I] = FVector2D::Distance(X.Yol[I], Y.Yol[0]) < 2300 && Emeliyyat::Gorunur(Y.Yol[0], Y.Zireh() ? 2.4 : 1.5, X.Yol[I], X.Zireh() ? 2.2 : 1.2);
		});
		Mese.SetNum(B.Num());
		for (int32 I = 0; I < B.Num(); I++)
			for (const FVector2D &P : B[I].Yol) Mese[I].Add(float(FTorpaq::Al().Mese(P.X, P.Y)));
		const bool bG = E.Gun == EGun::Gece, bY = E.Gun == EGun::Yagis;
		Gorme_D = bG ? .42 : bY ? .75 : 1;
		Gorme_B = bG ? .75 : bY ? .8 : 1;
	}
	FVector2D Yer(const FEl &X, double S) const {
		const double U = FMath::Clamp(S / ADDIM, 0.0, X.Yol.Num() - 1.0);
		const int32 I = FMath::Min(int32(U), FMath::Max(X.Yol.Num() - 2, 0));
		return X.Yol.Num() < 2 ? X.Yol[0] : FMath::Lerp(X.Yol[I], X.Yol[I + 1], U - I);
	}
	struct FNt { bool bUgur = false; double Itki = 0, Tex = 0, Dus = 0, Vaxt = 0; TArray<double> Bi, Dt; double PiyadaT = -1, TexT = -1, Acig = 0; };
	FNt Oyna(int32 Toxum, Emeliyyat::FNetice *Yaz) const {
		FRandomStream R(Toxum * 7919 + 17);
		FNt N;
		TArray<FHal> Bh, Dh;
		for (const FEl &X : B) Bh.Add({ X.Say, 0 });
		for (const FEl &X : D) Dh.Add({ X.Say, 0 });
		N.Bi.SetNumZeroed(E.Biz.Num());
		N.Dt.SetNumZeroed(E.Dus.Num());
		TArray<int32> Gedis;
		Gedis.SetNumZeroed(H.Num());
		TArray<uint8> Hyox;
		Hyox.SetNumZeroed(H.Num());
		auto Hds = [&](double T, uint8 Nv, const FVector2D &P0, const FVector2D &P1, const FString &S = FString()) {
			if (Yaz) Yaz->Hadise.Add({ float(T), Nv, FVector2f(P0), FVector2f(P1), S });
		};
		auto Zenit = [&](double Risk, double Agir) { // işləyən zenit uçuşu vura bilər
			for (int32 J = 0; J < D.Num(); J++)
				if (D[J].Nov == OS && Dh[J].Say > 0 && R.FRand() < Risk) {
					N.Dt[D[J].Bas] += Agir;
					return J;
				}
			return -1;
		};
		auto Bomba = [&](double T, const FVector2D &P, double Rd, double Ol, double Zr, double Bsq) { // partlayış: ətrafdakılara
			Hds(T, 1, P, P);
			for (int32 J = 0; J < D.Num(); J++) {
				const double M = FVector2D::Distance(D[J].Yol[0], P);
				if (Dh[J].Say <= 0 || M > Rd * 3) continue;
				Dh[J].Bsq = FMath::Max(Dh[J].Bsq, Bsq * (1 - M / (Rd * 3.2)));
				const double K = FMath::Exp(-FMath::Square(M / Rd));
				if (D[J].Zireh()) Dh[J].Say -= R.FRand() < Zr * K;
				else Dh[J].Say = FMath::Max(Dh[J].Say - Poisson(R, Ol * K * Dh[J].Say), 0.0);
			}
		};
		auto Hedef = [&](const FVector2D &P, double Rd, bool bZ) {
			int32 En = -1;
			double Ex = 0;
			for (int32 J = 0; J < D.Num(); J++) {
				if (Dh[J].Say <= 0) continue;
				const double M = FVector2D::Distance(D[J].Yol[0], P);
				const double X = M > Rd ? 0 : (1.3 - M / Rd) * (D[J].Nov == OS ? 5 : D[J].Nov == TN ? 4 : Arxada(D[J].Nov) ? 4 : D[J].Nov == PD ? 3 : bZ ? 0 : 1);
				if (X > Ex) Ex = X, En = J;
			}
			return En;
		};
		double Tut = -1, T = 0;
		for (; T < MUDDET; T += DT) {
			if (Yaz) {
				Emeliyyat::FKadr &K = Yaz->Kadr.AddDefaulted_GetRef();
				for (int32 I = 0; I < B.Num(); I++) K.P.Add(FVector2f(Yer(B[I], Bh[I].S))), K.Guc.Add(float(T < B[I].T0 + B[I].Gec ? -1 : Bh[I].Say / B[I].Say));
				for (int32 J = 0; J < D.Num(); J++) K.P.Add(FVector2f(D[J].Yol[0])), K.Guc.Add(float(Dh[J].Say / D[J].Say));
			}
			// hava və topçu
			for (int32 I = 0; I < H.Num(); I++) {
				const FHv &X = H[I];
				if (Hyox[I]) continue;
				const double Tx = T - X.T0;
				auto Vaxt = [&](double V) { return Tx >= V && Tx < V + DT; };
				const FVector2D Gl = X.H + FVector2D(FMath::Cos(FMath::DegreesToRadians(E.Yon)), FMath::Sin(FMath::DegreesToRadians(E.Yon))) * 1500;
				auto Vuruldu = [&](double Rs, const TCHAR *Ad) {
					if (Zenit(Rs, 3) < 0) return false;
					Hyox[I] = 1, N.Bi[X.Bas] = 1, N.Tex++;
					Hds(T, 1, FMath::Lerp(Gl, X.H, .5), X.H), Hds(T, 3, X.H, X.H, FString::Printf(TEXT("%s vuruldu"), Ad));
					return true;
				};
				if (X.Nov == EQuvve::TOPCU && Vaxt(23)) {
					for (int32 K = 0; K < 6; K++) Bomba(T + K * .3, X.H + FVector2D(R.FRandRange(-22, 22), R.FRandRange(-22, 22)), 15, .42, .07, 1);
				} else if (X.Nov == EQuvve::RSZO && Vaxt(20)) {
					for (int32 K = 0; K < 20; K++) Bomba(T + K * .35, X.H + FVector2D(R.FRandRange(-62, 62), R.FRandRange(-62, 62)), 13, .36, .06, 1);
				} else if (X.Nov == EQuvve::SU25 && (Vaxt(26) || Vaxt(58))) {
					Hds(T, 2, Gl, X.H, TEXT("Su-25"));
					if (Vuruldu(.26, TEXT("Su-25"))) continue;
					const int32 J = Hedef(X.H, 380, false);
					Bomba(T, (J >= 0 ? D[J].Yol[0] : X.H) + FVector2D(R.FRandRange(-14, 14), R.FRandRange(-14, 14)), 26, .75, .62, 1);
				} else if (X.Nov == EQuvve::MI24 && (Vaxt(48) || Vaxt(98) || Vaxt(148))) {
					Hds(T, 2, Gl, X.H, TEXT("Mi-24"));
					if (Vuruldu(.24, TEXT("Mi-24"))) continue;
					if (const int32 J = Hedef(X.H, 420, false); J >= 0) Bomba(T, D[J].Yol[0], 20, .42, .42, .9);
				} else if (X.Nov == EQuvve::PUA && Tx >= 30 && Gedis[I] < 4 && Vaxt(34 + Gedis[I] * 24)) {
					Gedis[I]++;
					if (Vuruldu(.10, TEXT("PUA"))) continue;
					if (const int32 J = Hedef(X.H, 700, true); J >= 0) Bomba(T, D[J].Yol[0], 8, .6, .80, .8);
					else if (const int32 J2 = Hedef(X.H, 500, false); J2 >= 0) Bomba(T, D[J2].Yol[0], 8, .7, .8, .8);
				}
			}
			// hərəkət
			TArray<uint8> Od;
			Od.SetNumZeroed(B.Num());
			for (int32 I = 0; I < B.Num(); I++) {
				FHal &X = Bh[I];
				const FEl &Q = B[I];
				if (X.Say <= 0 || T < Q.T0) continue;
				if (T < Q.T0 + Q.Gec) {
					if (Q.Gec > 0 && T < Q.T0 + DT) {
						if (Q.Bas >= 0) Hds(T, 2, Q.Yol[0] + FVector2D(1400, 0).GetRotated(E.Yon), Q.Yol[0], Q.Daxil == EDaxil::HELI ? TEXT("Mi-17, desant") : TEXT("Paraşüt desantı"));
						if (Zenit(Q.Daxil == EDaxil::HELI ? .15 : .22, 8) >= 0) X.Say = 0, N.Bi[Q.Bas] = 1, Hds(T + 20, 3, Q.Yol[0], Q.Yol[0], TEXT("Desant helikopteri vuruldu"));
					}
					continue;
				}
				bool bG = false;
				const int32 K = FMath::Min(int32(X.S / ADDIM), Q.Yol.Num() - 1);
				for (int32 J = 0; J < D.Num(); J++) bG |= Dh[J].Say > 0 && D[J].Nov != OS && Gr[I * D.Num() + J][K] && FVector2D::Distance(Q.Yol[K], D[J].Yol[0]) < (Q.Zireh() ? 900 : 380);
				Od[I] = bG;
				X.S = FMath::Min(X.S + Q.Suret * DT * (bG ? (Q.Zireh() ? .22 : .42) : 1) * (X.Bsq > .3 ? .5 : 1), (Q.Yol.Num() - 1) * ADDIM);
				X.Bsq = FMath::Max(X.Bsq - DT * .12, 0.0);
				if (bG && !Q.Zireh()) N.Acig += Q.Suret * DT * .42 / B.Num();
				const bool bS = FVector2D::Distance(Yer(Q, X.S), E.H) < (Q.Zireh() ? 330 : E.R + 25) || X.S >= (Q.Yol.Num() - 1) * ADDIM - 1;
				if (bS && Q.Zireh() && N.TexT < 0) N.TexT = T;
				if (bS && !Q.Zireh() && N.PiyadaT < 0) N.PiyadaT = T;
			}
			bool bGoren = false;
			for (int32 I = 0; I < B.Num(); I++) bGoren |= Od[I] != 0 && Bh[I].Say > 0;
			// atəş
			for (int32 I = 0; I < B.Num(); I++) {
				if (Bh[I].Say <= 0 || T < B[I].T0 + B[I].Gec) continue;
				const int32 K = FMath::Min(int32(Bh[I].S / ADDIM), B[I].Yol.Num() - 1);
				int32 Hn = 0;
				const bool bCat = !B[I].Zireh() && Bh[I].S >= (B[I].Yol.Num() - 1) * ADDIM - 1; // yerə çatıb: ətrafı yoxlayır, gizlənəni tapır
				for (int32 J = 0; J < D.Num(); J++) Hn += Dh[J].Say > 0 && Gr[I * D.Num() + J][K];
				for (int32 J = 0; J < D.Num(); J++) {
					if (Dh[J].Say <= 0) continue;
					const double M = FVector2D::Distance(B[I].Yol[K], D[J].Yol[0]);
					const bool bGr = Gr[I * D.Num() + J][K] || (bCat && M < 125);
					if (!bGr && !(Arxada(D[J].Nov) && bGoren)) continue;
					// bizim atəş
					if (bGr) {
						const double L = Zerer(B[I].Nov, Bh[I].Say, B[I].bRpg, D[J].Nov, M) * Gorme_B * (1 - .6 * Bh[I].Bsq) / FMath::Max(Hn * .55, 1.0) * DT;
						if (L > 0) {
							double V;
							if (D[J].Zireh()) V = R.FRand() < L ? 1 : 0;
							else V = Poisson(R, L * .50);
							if (V > 0) Dh[J].Say = FMath::Max(Dh[J].Say - V, 0.0);
							if (L > .004) Dh[J].Bsq = FMath::Max(Dh[J].Bsq, B[I].Zireh() ? .55 : .35);
							if (Yaz && R.FRand() < .22 && L > .004) Hds(T + R.FRand() * DT, B[I].Zireh() && R.FRand() < .4 ? 1 : 0, B[I].Zireh() ? D[J].Yol[0] : Yer(B[I], Bh[I].S), D[J].Yol[0]);
							if (Yaz && V > 0 && D[J].Zireh()) Hds(T, 1, D[J].Yol[0], D[J].Yol[0]), Hds(T, 3, D[J].Yol[0], D[J].Yol[0], FString::Printf(TEXT("Düşmənin %s məhv edildi"), DusmenT2(EDusmen(D[J].Nov)).Qisa));
						}
					}
					// düşmənin atəşi
					if (D[J].Nov == OS) continue;
					const double L = Zerer(D[J].Nov, Dh[J].Say, false, B[I].Nov, M) * Gorme_D * (1 - .7 * Dh[J].Bsq) * DT * (bGr ? 1 : .7);
					if (L <= 0) continue;
					if (B[I].Zireh()) {
						if (R.FRand() < L) {
							Bh[I].Say = 0, N.Tex++, N.Bi[B[I].Bas] = 1, N.Dt[D[J].Bas] += 4;
							Hds(T, 1, Yer(B[I], Bh[I].S), Yer(B[I], Bh[I].S)), Hds(T, 3, Yer(B[I], Bh[I].S), D[J].Yol[0], FString::Printf(TEXT("%s itirdik"), QuvveT(E.Biz[B[I].Bas].Nov).Ad));
							break;
						}
					} else {
						const double V = FMath::Min(Poisson(R, L * (Od[I] ? .52 : .7) * (1 - .55 * Mese[I][K])), Bh[I].Say);
						if (V > 0) Bh[I].Say -= V, N.Itki += V, N.Bi[B[I].Bas] += V / B[I].Say, N.Dt[D[J].Bas] += V;
						Bh[I].Bsq = FMath::Min(Bh[I].Bsq + L * 2, 1.0);
					}
					if (Yaz && R.FRand() < .22 && L > .003) Hds(T + R.FRand() * DT, Arxada(D[J].Nov) ? 1 : 0, Arxada(D[J].Nov) ? Yer(B[I], Bh[I].S) : D[J].Yol[0], Yer(B[I], Bh[I].S));
				}
			}
			for (FHal &X : Dh) X.Bsq = FMath::Max(X.Bsq - DT * .035, 0.0);
			// nəticə
			bool bPy = false, bDes = true, bYer = false, bDus = false, bHami = true;
			for (int32 I = 0; I < B.Num(); I++) {
				if (B[I].Zireh()) continue;
				if (E.Biz[B[I].Bas].Nov == EQuvve::DESTE) bDes = Bh[I].Say > 0;
				if (Bh[I].Say <= 0) continue;
				bPy = true;
				bYer |= FVector2D::Distance(Yer(B[I], Bh[I].S), E.H) < E.R + 5;
				bHami &= Bh[I].S >= (B[I].Yol.Num() - 1) * ADDIM - 1;
			}
			for (int32 J = 0; J < D.Num(); J++) bDus |= Dh[J].Say > 0 && D[J].Nov != OS && !Arxada(D[J].Nov) && FVector2D::Distance(D[J].Yol[0], E.H) < E.R + 45;
			if (!bPy || !bDes) break;
			if (bYer && !bDus) {
				Tut = T;
				break;
			}
		}
		N.Vaxt = T;
		for (int32 J = 0; J < D.Num(); J++) N.Dus += D[J].Say - Dh[J].Say;
		if (Tut < 0) {
			Hds(T, 3, E.H, E.H, TEXT("Hücum dayandı"));
			return N;
		}
		Hds(T, 3, E.H, E.H, TEXT("Məntəqə tutuldu"));
		double Gc = 0;
		for (int32 I = 0; I < B.Num(); I++) Gc += Bh[I].Say * (B[I].Nov == TN ? 5 : B[I].Nov == PD ? 4 : 1);
		const double Ks = (8 + 2.5 * E.Guc) * (E.Guc > 0 ? 1.5 : 1) * .55, P = Gc / (Gc + Ks * .45);
		N.bUgur = R.FRand() < P; // əks-hücum
		Hds(T + 10, 3, E.H, E.H, N.bUgur ? TEXT("Əks-hücum dəf edildi") : TEXT("Əks-hücum bizi geri atdı"));
		N.Vaxt = T + 150;
		return N;
	}
};
} // namespace

namespace Emeliyyat {
FNetice Simulyasiya(const FEmr &E, int32 Say) {
	FNetice N;
	N.Sinaq = Say;
	FSim S(E);
	S.Qur();
	TArray<FSim::FNt> L;
	L.SetNum(Say);
	ParallelFor(Say, [&](int32 I) { L[I] = S.Oyna(I + 1, nullptr); });
	N.BizItki.SetNumZeroed(E.Biz.Num());
	N.DusTehluke.SetNumZeroed(E.Dus.Num());
	double Pt = 0, Tt = 0, Ac = 0;
	int32 Pn = 0, Tn = 0;
	for (const FSim::FNt &X : L) {
		N.Ehtimal += X.bUgur, N.Itki += X.Itki, N.ItkiTex += X.Tex, N.DusmenItki += X.Dus, N.Vaxt += X.Vaxt, Ac += X.Acig;
		for (int32 I = 0; I < X.Bi.Num(); I++) N.BizItki[I] += FMath::Min(X.Bi[I], 1.0) / Say;
		for (int32 I = 0; I < X.Dt.Num(); I++) N.DusTehluke[I] += X.Dt[I];
		if (X.PiyadaT > 0) Pt += X.PiyadaT, Pn++;
		if (X.TexT > 0) Tt += X.TexT, Tn++;
	}
	N.Ehtimal /= Say, N.Itki /= Say, N.ItkiTex /= Say, N.DusmenItki /= Say, N.Vaxt /= Say, Ac /= Say;
	double Cem = 0;
	for (const double X : N.DusTehluke) Cem += X;
	for (double &X : N.DusTehluke) X /= FMath::Max(Cem, .01);
	// nümunə: nəticəsi çoxluqla eyni, itkisi ortaya ən yaxın gediş
	int32 En = 0;
	double Ex = 1e9;
	for (int32 I = 0; I < Say; I++) {
		const double X = FMath::Abs(L[I].Itki - N.Itki) + FMath::Abs(L[I].Tex - N.ItkiTex) * 2 + (L[I].bUgur != (N.Ehtimal >= .5)) * 50;
		if (X < Ex) Ex = X, En = I;
	}
	S.Oyna(En + 1, &N);
	// qeydlər
	static const TCHAR *Is[8] = { TEXT("şərqdə"), TEXT("cənub-şərqdə"), TEXT("cənubda"), TEXT("cənub-qərbdə"), TEXT("qərbdə"), TEXT("şimal-qərbdə"), TEXT("şimalda"), TEXT("şimal-şərqdə") };
	auto Teref = [&](const FVector2D &P) { const FVector2D V = P - E.H; return Is[FMath::FloorToInt32(FMath::Fmod(FMath::RadiansToDegrees(FMath::Atan2(V.Y, V.X)) + 360 + 22.5, 360.0) / 45) % 8]; };
	N.Rey.Add(N.Ehtimal > .72 ? TEXT("Plan etibarlıdır.") : N.Ehtimal > .42 ? TEXT("Plan işləyə bilər, amma risk var.") : TEXT("Bu planla hücum çox risklidir."));
	if (N.DusTehluke.Num() && Cem / Say > .7) {
		const int32 J = int32(Algo::MaxElement(N.DusTehluke) - N.DusTehluke.GetData());
		if (N.DusTehluke[J] > .16) N.Rey.Add(FString::Printf(TEXT("Ən çox itkini %s verir (hədəfdən %s, %.0f m). Onu əvvəlcədən vur."), DusmenT2(E.Dus[J].Nov).Ad, Teref(E.Dus[J].P), FVector2D::Distance(E.Dus[J].P, E.H)));
	}
	if (Pn && Tn && Tt / Tn + 70 < Pt / Pn) N.Rey.Add(FString::Printf(TEXT("Texnika piyadadan %.0f s tez çatır və tək qalır: başlama vaxtını gecikdir."), Pt / Pn - Tt / Tn));
	if (Ac > 110) N.Rey.Add(FString::Printf(TEXT("Piyada təxminən %.0f m atəş altında gedir: yamac və meşə ilə yan keç."), Ac));
	bool bOsa = false, bHv = false, bOsaV = false;
	for (const FDusmenQ &D : E.Dus)
		if (D.Nov == EDusmen::OSA && D.bBelli) {
			bOsa = true;
			for (const FQuvve &Q : E.Biz) bOsaV |= (Q.Nov == EQuvve::PUA && FVector2D::Distance(Q.Noqte.Last(), D.P) < 700) || (Q.Nov == EQuvve::TOPCU && FVector2D::Distance(Q.Noqte.Last(), D.P) < 50) || (Q.Nov == EQuvve::RSZO && FVector2D::Distance(Q.Noqte.Last(), D.P) < 60);
		}
	for (const FQuvve &Q : E.Biz) bHv |= Q.Nov == EQuvve::SU25 || Q.Nov == EQuvve::MI24 || Q.Daxil != EDaxil::PIYADA;
	if (bOsa && bHv && !bOsaV) N.Rey.Add(TEXT("Osa zenit kompleksi işləyir: aviasiya və desant vurula bilər. Əvvəl onu PUA və ya topçu ilə susdur."));
	for (int32 I = 0; I < N.BizItki.Num(); I++)
		if (N.BizItki[I] > .5) N.Rey.Add(FString::Printf(TEXT("%s çox vaxt itirilir: yolunu və ya vaxtını dəyiş."), QuvveT(E.Biz[I].Nov).Ad));
	if (const int32 Q = E.Xal() - E.Xerc(); Q >= 2) N.Rey.Add(FString::Printf(TEXT("Ehtiyatda %d xal var."), Q));
	return N;
}
}
