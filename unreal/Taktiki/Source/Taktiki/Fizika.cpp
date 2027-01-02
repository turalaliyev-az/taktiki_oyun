#include "Fizika.h"

// Rəqəmlər Godot versiyasındakı ilə eynidir (cpp/src/balistika.cpp, maneler.cpp).
namespace Balistika {
double TemperaturC = 15.0;
double TezyiqPa = 101325.0;
FVector Kulek = FVector::ZeroVector;

namespace {
struct FNoqte { double Mach, Cd; };
constexpr FNoqte G7[] = {
	{ 0.0, .1198 }, { 0.5, .1194 }, { 0.6, .1194 }, { 0.7, .1202 }, { 0.75, .1215 }, { 0.8, .1242 }, { 0.825, .1266 }, { 0.85, .1306 }, { 0.875, .1368 },
	{ 0.9, .1464 }, { 0.925, .1660 }, { 0.95, .2054 }, { 0.975, .2993 }, { 1.0, .3803 }, { 1.025, .4015 }, { 1.05, .4043 }, { 1.075, .4034 }, { 1.1, .4014 },
	{ 1.15, .3955 }, { 1.2, .3884 }, { 1.3, .3732 }, { 1.4, .3580 }, { 1.5, .3440 }, { 1.6, .3315 }, { 1.7, .3209 }, { 1.8, .3117 }, { 1.9, .3042 }, { 2.0, .2980 },
	{ 2.2, .2864 }, { 2.4, .2752 }, { 2.6, .2643 }, { 2.8, .2533 }, { 3.0, .2424 }, { 3.2, .2313 }, { 3.4, .2205 }, { 3.6, .2106 }, { 4.0, .1935 }, { 5.0, .1618 }
};
constexpr FNoqte G1[] = {
	{ 0.0, .2629 }, { 0.2, .2344 }, { 0.4, .2104 }, { 0.6, .2034 }, { 0.7, .2165 }, { 0.8, .2546 }, { 0.85, .2901 }, { 0.9, .3415 }, { 0.95, .4084 }, { 1.0, .4805 },
	{ 1.05, .5427 }, { 1.1, .5883 }, { 1.15, .6191 }, { 1.2, .6393 }, { 1.3, .6589 }, { 1.4, .6621 }, { 1.5, .6573 }, { 1.6, .6474 }, { 1.8, .6210 }, { 2.0, .5934 },
	{ 2.2, .5695 }, { 2.5, .5397 }, { 3.0, .5133 }, { 3.5, .5040 }, { 4.0, .5006 }, { 5.0, .4988 }
};
constexpr FNoqte QELPE[] = { { 0.0, .80 }, { 0.7, .85 }, { 1.0, 1.15 }, { 1.4, 1.25 }, { 2.0, 1.15 }, { 5.0, 1.05 } };

template <SIZE_T N> double Oxu(const FNoqte (&T)[N], double Mach) {
	if (Mach >= T[N - 1].Mach) return T[N - 1].Cd;
	SIZE_T A = 0, B = N - 1;
	while (B - A > 1) {
		const SIZE_T O = (A + B) >> 1;
		if (T[O].Mach <= Mach) A = O;
		else B = O;
	}
	return FMath::Lerp(T[A].Cd, T[B].Cd, (Mach - T[A].Mach) / (T[B].Mach - T[A].Mach));
}

const TMap<FName, FPatron> &Patronlar() {
	static const TMap<FName, FPatron> T = [] {
		TMap<FName, FPatron> M;
		auto Elave = [&M](const TCHAR *Kod, const TCHAR *Ad, double Kutle, double Cap, double V0, double BC, EEyri E, double Barit, double KS, double KY, double NK = 0, double NC = 0) {
			FPatron P;
			P.Kod = Kod; P.Ad = Ad; P.Kutle = Kutle; P.Cap = Cap; P.KSert = KS; P.KYumsaq = KY; P.NuveKutle = NK; P.NuveCap = NC;
			P.V0 = V0; P.BC = BC; P.Eyri = E; P.Barit = Barit;
			M.Add(P.Kod, P);
		};
		Elave(TEXT("5.56"), TEXT("5.56×45 mm (SS109 tipli)"), .00402, .00570, 900, .151, EEyri::G7, .00170, 1.3, 2.6);
		Elave(TEXT("7.62x39"), TEXT("7.62×39 mm (polad nüvəli)"), .0079, .00792, 715, .138, EEyri::G7, .00160, 1.0, 1.5);
		Elave(TEXT("7.62x51"), TEXT("7.62×51 mm (M80 tipli)"), .0095, .00782, 838, .200, EEyri::G7, .00300, 2.0, 1.7);
		Elave(TEXT(".338"), TEXT(".338 LM 16.2 q (OTM)"), .0162, .00861, 905, .322, EEyri::G7, .00620, 2.0, 1.9);
		Elave(TEXT("7.62x54R"), TEXT("7.62×54R mm (LPS tipli)"), .0096, .00790, 845, .190, EEyri::G7, .00310, 1.6, 1.5);
		Elave(TEXT("9x19"), TEXT("9×19 mm"), .0080, .00902, 360, .150, EEyri::G1, .00040, 2.4, 1.3);
		Elave(TEXT("5.56 AP"), TEXT("5.56×45 mm zirehdeşən (M995 tipli)"), .0034, .00570, 1013, .148, EEyri::G7, .00175, 1.05, 1.2, .00235, .0045);
		Elave(TEXT("5.45x39"), TEXT("5.45×39 mm (7N6 tipli)"), .00343, .00560, 880, .168, EEyri::G7, .00145, 1.05, 2.1);
		Elave(TEXT("9x39"), TEXT("9×39 mm səsaltı (SP-5 tipli)"), .0162, .00925, 290, .310, EEyri::G1, .00060, 1.1, 1.25);
		Elave(TEXT(".45"), TEXT(".45 ACP"), .0149, .01148, 255, .195, EEyri::G1, .00035, 2.6, 1.5);
		Elave(TEXT(".50 AE"), TEXT(".50 AE"), .0194, .0127, 450, .140, EEyri::G1, .00190, 2.2, 1.6);
		Elave(TEXT("9x18"), TEXT("9×18 mm"), .0060, .00927, 315, .110, EEyri::G1, .00025, 2.2, 1.3);
		Elave(TEXT(".357"), TEXT(".357 Magnum"), .0102, .00907, 430, .200, EEyri::G1, .00095, 2.2, 1.6);
		Elave(TEXT("5.7x28"), TEXT("5.7×28 mm"), .0020, .00570, 715, .125, EEyri::G1, .00040, 1.1, 1.9);
		Elave(TEXT("4.6x30"), TEXT("4.6×30 mm"), .0020, .00465, 720, .140, EEyri::G1, .00040, 1.0, 1.6);
		Elave(TEXT("12/70"), TEXT("12/70 qırma (00)"), .0035, .0084, 400, .046, EEyri::G1, .00180, 2.8, 1.3);
		Elave(TEXT(".50 BMG"), TEXT("12.7×99 mm"), .0428, .01295, 890, .330, EEyri::G7, .01480, 1.15, 1.5);
		// partlayan mərmilər: uçuşu AMermi hesablayır
		Elave(TEXT("40x46"), TEXT("40×46 mm qəlpəli"), .230, .040, 76, .22, EEyri::G1, 0, 1, 1);
		Elave(TEXT("PG-7V"), TEXT("PG-7V kumulyativ"), 2.20, .085, 115, .30, EEyri::G1, 0, 1, 1);
		// texnikanın sursatı
		auto Top = [&](const TCHAR *Kod, const TCHAR *Ad, double Kutle, double Cap, double V0, double BC, double Tnt, double Polad, int32 Ql, double Ds) {
			Elave(Kod, Ad, Kutle, Cap, V0, BC, EEyri::G7, 0, 1, 1);
			FPatron &P = M[Kod];
			P.Tnt = Tnt, P.Polad = Polad, P.Qelpe = Ql, P.Desme = Ds;
		};
		Top(TEXT("125 BPS"), TEXT("125 mm altkalibrli"), 4.85, .032, 1715, 3.9, 0, 0, 0, 455);
		Top(TEXT("125 BK"), TEXT("125 mm kumulyativ"), 19, .125, 905, 1.05, 2.0, 5, 900, 490);
		Top(TEXT("125 OF"), TEXT("125 mm qəlpəli-fuqas"), 23, .125, 850, 1.75, 5.3, 16, 0, 48);
		Top(TEXT("122 OF"), TEXT("122 mm qəlpəli-fuqas"), 21.8, .122, 690, 1.8, 3.9, 15, 0, 42);
		Top(TEXT("30x165"), TEXT("30 mm"), .389, .030, 960, .48, .05, .2, 150, 34);
		Top(TEXT("S-8"), TEXT("80 mm idarə olunmayan raket"), 11.3, .080, 45, 1.1, 1.3, 3, 500, 320);
		M[TEXT("S-8")].MotorT0 = .03, M[TEXT("S-8")].MotorT1 = .72, M[TEXT("S-8")].MotorA = 820;
		Top(TEXT("FAB-250"), TEXT("250 kq-lıq bomba"), 250, .325, 0, 3.4, 99, 110, 0, 120);
		Top(TEXT("MAM"), TEXT("idarə olunan bomba"), 22, .160, 0, 1.6, 3.2, 6, 1200, 650);
		FPatron &Q = M[TEXT("12/70")];
		Q.Say = 9, Q.Yayilma = .0062;
		FPatron &R = M[TEXT("PG-7V")];
		R.MotorT0 = .10, R.MotorT1 = .60, R.MotorA = 365;
		return M;
	}();
	return T;
}
} // namespace

const FPatron &Patron(FName Kod) {
	const FPatron *P = Patronlar().Find(Kod);
	checkf(P, TEXT("Naməlum patron: %s"), *Kod.ToString());
	return *P;
}
bool Patronmu(FName Kod) { return Patronlar().Contains(Kod); }
double HavaSixligi() { return TezyiqPa / (287.05 * (TemperaturC + 273.15)); }
double SesSureti() { return 331.3 * FMath::Sqrt(1.0 + TemperaturC / 273.15); }
double Cd(EEyri E, double Mach) { return E == EEyri::G7 ? Oxu(G7, Mach) : (E == EEyri::G1 ? Oxu(G1, Mach) : Oxu(QELPE, Mach)); }

FVector Tecil(const FVector &V, double BcSi, EEyri E, double Rho, double Ses) {
	const FVector N = V - Kulek;
	const double S = N.Size();
	if (S < .01) return FVector(0, 0, -G);
	return N * (-Rho * S * Cd(E, S / Ses) * UE_DOUBLE_PI / (8.0 * BcSi)) + FVector(0, 0, -G);
}
FAddim Addim(const FVector &P, const FVector &V, double BcSi, EEyri E, double Dt) {
	const double Rho = HavaSixligi(), C = SesSureti();
	const FVector Vm = V + Tecil(V, BcSi, E, Rho, C) * Dt * .5;
	return { P + Vm * Dt, V + Tecil(Vm, BcSi, E, Rho, C) * Dt };
}
TArray<FSetir> Cedvel(FName Kod, const TArray<double> &Mes, double V0) {
	const FPatron &D = Patron(Kod);
	FVector P = FVector::ZeroVector, V(V0 > 0 ? V0 : D.V0, 0, 0);
	double T = 0;
	int32 I = 0;
	const double Dt = .002;
	TArray<FSetir> Out;
	while (I < Mes.Num() && T < 12.0) {
		if (Mes[I] <= 0) {
			Out.Add({ 0, V.Size(), 0, 0, 0 });
			I++;
			continue;
		}
		if (D.MotorA > 0 && T >= D.MotorT0 && T < D.MotorT1) V += V.GetSafeNormal() * D.MotorA * Dt;
		const FAddim R = Addim(P, V, D.BC * BC_SI, D.Eyri, Dt);
		while (I < Mes.Num() && R.P.X >= Mes[I]) {
			const double F = (Mes[I] - P.X) / (R.P.X - P.X);
			const FVector Q = FMath::Lerp(P, R.P, F);
			Out.Add({ Mes[I], FMath::Lerp(V, R.V, F).Size(), T + Dt * F, Q.Z, Q.Y });
			I++;
		}
		P = R.P;
		V = R.V;
		T += Dt;
	}
	return Out;
}
double SifirBucagi(FName Kod, double Mesafe, double NisanHund) {
	TGuardValue<FVector> Sakit(Kulek, FVector::ZeroVector);
	const TArray<FSetir> C = Cedvel(Kod, { Mesafe });
	return C.IsEmpty() ? 0.0 : FMath::Atan2(NisanHund - C[0].Dusme, Mesafe);
}
bool Tusla(FName Kod, const FVector &A, const FVector &T, const FVector &Vs, const FVector &Vh, FVector &Yon, double *Vaxt) {
	const FPatron &D = Patron(Kod);
	const double Bc = D.BC * BC_SI, Dt = D.V0 < 200 ? 1.0 / 120 : 1.0 / 240;
	double Tu = 0;
	Yon = (T - A).GetSafeNormal();
	for (int32 I = 0; I < 16; I++) {
		const FVector Hd = T + Vh * Tu, Ox = (Hd - A).GetSafeNormal();
		const double M = FVector::Dist(Hd, A);
		FVector P = A, V = Yon * D.V0 + Vs, C;
		double Tv = 0, S0 = 0;
		bool bCatdi = false;
		while (Tv < 14) {
			if (D.MotorA > 0 && Tv >= D.MotorT0 && Tv < D.MotorT1) V += V.GetSafeNormal() * D.MotorA * Dt;
			const FAddim R = Addim(P, V, Bc, D.Eyri, Dt);
			const double S1 = FVector::DotProduct(R.P - A, Ox);
			if (S1 >= M) {
				const double F = (M - S0) / (S1 - S0);
				C = FMath::Lerp(P, R.P, F);
				Tu = Tv + Dt * F;
				bCatdi = true;
				break;
			}
			if (S1 <= S0 || R.P.Z < FMath::Min(A.Z, Hd.Z) - M) break; // düşür
			P = R.P, V = R.V, S0 = S1, Tv += Dt;
		}
		if (!bCatdi) break;
		const FVector X = T + Vh * Tu - C;
		if (Vaxt) *Vaxt = Tu;
		if (X.SizeSquared() < 1e-4) return true;
		Yon = (Yon + X / M).GetSafeNormal();
		if (Yon.Z > .78) break;
	}
	const FVector Y2 = (T - A).GetSafeNormal2D(); // çatmır
	Yon = (Y2 * .77 + FVector(0, 0, .64)).GetSafeNormal();
	return false;
}
double TepmeImpulsu(FName Kod, double Qaz) {
	const FPatron &D = Patron(Kod);
	return D.MotorA > 0 ? 1.2 : D.Say * D.Kutle * D.V0 + D.Barit * 1.6 * D.V0 * Qaz; // raket: təpmə arxadan çıxan qazla tarazlanır
}
} // namespace Balistika

namespace Maneler {
static const FMaterial CEDVEL[] = {
	{ TEXT("polad"), 2.75e9, 7850, 17, true, TEXT("metal") },
	{ TEXT("beton"), 3.9e8, 2350, 13, true, TEXT("das") },
	{ TEXT("kerpic"), 1.4e8, 1900, 11, true, TEXT("das") },
	{ TEXT("agac"), 2.9e7, 500, 6, false, TEXT("agac") },
	{ TEXT("suse"), 1.0e8, 2500, 5, false, TEXT("suse") },
	{ TEXT("torpaq"), 3.0e7, 1600, 9, true, TEXT("torpaq") },
	{ TEXT("qum"), 3.0e7, 1600, 5, true, TEXT("torpaq") },
	{ TEXT("su"), 1.0e5, 1000, 6, false, TEXT("su") },
	{ TEXT("et"), 1.0e6, 1050, 2, false, TEXT("beden") },
	{ TEXT("sumuk"), 1.2e8, 1800, 5, false, TEXT("beden") },
	{ TEXT("zireh"), 1.95e9, 3000, 12, true, TEXT("metal") },
	{ TEXT("kevlar"), 6.5e8, 1400, 16, true, TEXT("metal") },
};
const FMaterial &M(EMat Mat) { return CEDVEL[int32(Mat)]; }
static double K(const FGulleFiz &P, EMat Mat) {
	if (M(Mat).bSert) return P.KSert;
	return Mat == EMat::Et || Mat == EMat::Su ? P.KYumsaq : 1.0;
}
static double Uzunluq(const FGulleFiz &P, EMat Mat) {
	const FMaterial &X = M(Mat);
	const bool N = P.Nuveli() && X.bSert;
	const double Ku = N ? P.NuveKutle : P.Kutle, C = N ? P.NuveCap : P.Cap;
	return Ku / (X.Rho * UE_DOUBLE_PI * C * C * .25 * K(P, Mat));
}
double Derinlik(const FGulleFiz &P, EMat Mat, double V) { return Uzunluq(P, Mat) * FMath::Loge(1.0 + .5 * M(Mat).Rho * V * V / M(Mat).A); }
double QaliqSuret(const FGulleFiz &P, EMat Mat, double V, double Qalinliq) {
	const double Ab = M(Mat).A / (.5 * M(Mat).Rho);
	const double V2 = (V * V + Ab) * FMath::Exp(-Qalinliq / Uzunluq(P, Mat)) - Ab;
	return V2 > 0 ? FMath::Sqrt(V2) : 0.0;
}
} // namespace Maneler
