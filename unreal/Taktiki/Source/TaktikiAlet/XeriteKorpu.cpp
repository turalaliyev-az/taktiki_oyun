// Körpü: dağ çayı üzərində beton körpü, şərq sahildə yoxlama məntəqəsi, qərbdə pusqu yamacı, cənub-qərbdə snayper zirvəsi.
#include "XeriteQur.h"

namespace Hazirliq::Xr {
namespace {
constexpr double SU_Y = -2.55;
const FVector SNAYPER(-190, 0, 165);
double Cay(double Z) { return 5.5 * FMath::Sin((Z + 40) / 38) + 3 * FMath::Sin((Z + 40) / 17); }
double YolY(double X) { return Hamar(45, 210, FMath::Abs(X)) * 11; }
/// Yoxlama məntəqəsinin düz sahəsindən kənara məsafə
double PKenar(double X, double Z) { return FMath::Sqrt(FMath::Square(FMath::Max3(25.0 - X, X - 64.0, 0.0)) + FMath::Square(FMath::Max3(-72.0 - Z, Z + 24.0, 0.0))); }
double Xam(double X, double Z) {
	const double D = FMath::Abs(X - Cay(Z)), Rd = Rl.Yol(X, Z);
	double H = (25 + 11 * Kuy(X, Z, 110, 3, 61)) * Hamar(24, 150, D) * Hamar(4, 95, Rd) * (X < 0 ? 1.15 : 1) + YolY(X) * (1 - Hamar(4, 95, Rd));
	H += (Kuy(X, Z, 28, 2, 71) * 1.6 + Kuy(X, Z, 7, 2, 83) * .25) * Hamar(5, 22, Rd) * Hamar(14, 30, D);
	H += 5.0 * FMath::Exp(-FVector2D(X + 70, Z + 7).SizeSquared() / (2 * 15 * 15));                               // pusqu təpəciyi
	H += 15 * FMath::Exp(-FVector2D(X - SNAYPER.X, Z - SNAYPER.Z).SizeSquared() / (2 * 32 * 32));                   // zirvə
	H += Hamar(150, 300, FVector2D(X, Z + 40).Size()) * (20 + 18 * Kuy(X, Z, 120, 2, 37));
	H *= Hamar(0, 16, PKenar(X, Z));                                                                                // məntəqə düzdür
	H = FMath::Lerp(H, YolY(X), 1 - Hamar(4.2, 13, Rd));
	const double Dib = -3.5 + Kuy(X, Z, 9, 2, 91) * .5;
	return FMath::Lerp(Dib, H, Hamar(7.5, 20, D + Kuy(X, Z, 12, 2, 13) * 1.5 * Hamar(6, 14, FMath::Abs(Z + 40))));
}
/// Snayperin baxış xətti: məntəqəyə açılan dəhlizdə yer və ağaclar xətdən aşağı qalır. Yan: xəttdən kənara (m)
double Xett(double X, double Z, double &Yan) {
	const FVector2D A(SNAYPER.X, SNAYPER.Z), B(42, -42), V = B - A, P = FVector2D(X, Z) - A;
	const double T = FVector2D::DotProduct(P, V) / V.SizeSquared();
	Yan = FMath::Abs(FVector2D::CrossProduct(P, V)) / V.Size() - 20 * FMath::Clamp(T, 0.0, 1.0); // hədəfə tərəf genişlənir
	return T;
}
double ZirveY() {
	static const double Y = Xam(SNAYPER.X, SNAYPER.Z) + .4;
	return Y;
}
double OYer(double X, double Z) {
	double H = Xam(X, Z), Yn;
	const double T = Xett(X, Z, Yn);
	if (T > .015 && T < .98 && Yn < 30) H = FMath::Min(H, FMath::Lerp(ZirveY(), 1.0, T) - 1.2 - 2.5 * Hamar(.02, .2, T) + Hamar(3, 30, Yn) * 24);
	return H;
}
FVector4f OReng(double X, double Z) {
	double E = 3;
	const double Y = Rl.Yol(X, Z, &E), D = FMath::Abs(X - Cay(Z)), B = Rl.Bina(X, Z);
	const bool bK = FMath::Abs(X) < 19 && FMath::Abs(Z + 40) < 6; // körpünün altı
	double G = bK ? 0 : 1 - Hamar(E - .8, E + .9, Y);
	G = FMath::Max(G, 1 - Hamar(13, 18.5, D)); // çay daşı
	double R = FMath::Max3(1 - Hamar(.6, 4, B), (1 - Hamar(E, E + 3, Y)) * .85, (1 - Hamar(-3, 4, PKenar(X, Z))) * .75);
	R = FMath::Max(R, (1 - Hamar(16, 24, D)) * .8);
	return FVector4f(float(R), float(G), D < 18 ? 1.f : float(FMath::Clamp(Y / 8, 0.0, 1.0)), 1);
}
double OEhtimal(double X, double Z, int32 Nov) {
	double E = 3, Yn;
	const double Y = Rl.Yol(X, Z, &E) - E, D = FMath::Abs(X - Cay(Z)), P = PKenar(X, Z);
	if (Rl.Bina(X, Z) < .4) return 0;
	const double T = Xett(X, Z, Yn), Sn = FVector2D(X - SNAYPER.X, Z - SNAYPER.Z).Size();
	switch (Nov) {
		case 0:
			if (D < 25 || Y < 6 || P < 9 || Sn < 11 || FVector2D(X + 66, Z + 14).Size() < 6 || FVector2D(X + 104, Z - 18).Size() < 6) return 0;
			if (T > 0 && T < 1 && Yn < 5 && Yer(X, Z) + 13 > FMath::Lerp(ZirveY(), 1.0, T)) return 0;
			return Mese(X, Z) * (X < 0 && X > -110 && FMath::Abs(Z + 20) < 60 ? .55 : .95) * FMath::GetMappedRangeValueClamped(FVector2D(120, 260), FVector2D(1, .55), FVector2D(X, Z + 40).Size());
		case 1:
			if (D < 19 || Y < 1.6 || P < 2 || Sn < 3.5 || (T > 0 && T < .12 && Yn < 2)) return 0;
			return FMath::Clamp((Kuy(X, Z, 46, 2, 200) + .55) / .70, 0.0, 1.0);
		case 2:
			if (D < 14.5 || Y < .6 || Sn < 1.6) return 0;
			if (D < 20) return .9; // sahil qamışlığı
			return P <= 0 ? .12 : FMath::Clamp((Kuy(X, Z, 19, 2, 300) + .5) / .8, 0.0, 1.0);
		case 3:
			if (D < 16.5 || Y < -.1) return 0;
			if (P <= 0) return Kuy(X, Z, 9, 2, 500) > .1 ? .45 : .06;
			return FMath::Clamp((Kuy(X, Z, 11, 2, 300) + .55) / .83, 0.0, 1.0);
		default: return D < 8 || Y < 3 || P < 3 ? 0 : 1;
	}
}

struct FKorpu : FQur {
	void Su() {
		FMeshQur Q;
		const FVector N[3] = { FVector::UpVector, FVector::UpVector, FVector::UpVector };
		for (double Z = -360; Z < 300; Z += 10) {
			const double A = Cay(Z), B = Cay(Z + 10), En = 19;
			for (int32 I = 0; I < 4; I++) { // eninə dörd zolaq
				const double T0 = -1 + I * .5, T1 = T0 + .5;
				const FVector P[4] = { GV(A + T0 * En, 0, Z), GV(A + T1 * En, 0, Z), GV(B + T1 * En, 0, Z + 10), GV(B + T0 * En, 0, Z + 10) };
				Q.Ucbucaq({ P[0], P[1], P[2] }, N, { { 0, 0 }, { 1, 0 }, { 1, 1 } }, TEXT("M_Su"));
				Q.Ucbucaq({ P[0], P[2], P[3] }, N, { { 0, 0 }, { 1, 1 }, { 0, 1 } }, TEXT("M_Su"));
			}
		}
		FMeshQur::FSecim S;
		S.bNanite = false;
		AStaticMeshActor *A = Qoy(Q.Yaz(TEXT("/Game/Xerite/Mesh/su_korpu"), Ozu, S), GV(0, SU_Y, 0), 0, TEXT("Su"));
		UStaticMeshComponent *C = A->GetStaticMeshComponent(); // yalnız güllə dəyir, adam içinə girir
		C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		C->SetCollisionResponseToAllChannels(ECR_Ignore);
		C->SetCollisionResponseToChannel(KANAL_GULLE, ECR_Block);
		C->SetCanEverAffectNavigation(false);
		C->SetCastShadow(false);
	}
	void Korpu() {
		const double Z0 = -40, Yr = 4.2, L = 19.5;
		FMeshQur Q;
		Q3(Q, 0, -.18, Z0, L * 2, .36, Yr * 2, TEXT("beton3"), 1.5);                                            // döşəmə
		for (int32 I = -1; I <= 1; I++) Q3(Q, 0, -.78, Z0 + I * 2.9, L * 2 - 1, .85, .55, TEXT("beton2"), 2);   // tirlər
		for (int32 I = -1; I <= 1; I += 2) {
			Q3(Q, 0, .10, Z0 + I * (Yr - .22), L * 2, .24, .44, TEXT("beton2"), 2);                             // səki
			for (double X = -L + .4; X <= L - .3; X += 2.12) Q3(Q, X, .62, Z0 + I * (Yr - .2), .24, .84, .24, TEXT("beton2"), 1.5);
			for (double Y : { .58, .98 }) Q3(Q, 0, Y, Z0 + I * (Yr - .2), L * 2 - .6, .10, .07, TEXT("cerceve"));
			for (double Xp : { -7.2, 7.2 }) { // dayaqlar
				Q.Silindr(GV(Xp, -5.2, Z0 + I * 2.4), GV(Xp, -1.3, Z0 + I * 2.4), 52, 46, 20, TEXT("beton2"));
				Q3(Q, Xp, -4.1, Z0 + I * 2.4, 1.9, .9, 1.9, TEXT("beton2"), 4);
			}
			Q3(Q, I * (L - .7), -2.6, Z0, 1.6, 5.0, Yr * 2 + 1.4, TEXT("beton"), 3);                             // sahil divarı
			for (int32 J = -1; J <= 1; J += 2) Q.Qutu(GV(I * (L + 1.5), -1.9, Z0 + J * (Yr + 1.6)), GV(5.4, 3.6, .5), TEXT("beton"), 3, FQuat(FVector::UpVector, -I * J * .55));
		}
		for (double Xp : { -7.2, 7.2 }) Q3(Q, Xp, -1.15, Z0, 1.15, .5, Yr * 2 - .9, TEXT("beton2"), 2);
		Qoy(M(TEXT("korpu"), Q), FVector::ZeroVector, 0, TEXT("Korpu"));
	}
	/// Yoxlama məntəqəsi
	void Menteqe() {
		FRandomStream R(19);
		Bina(TEXT("post"), 36, -55, 6, 5, 2.7, .25, TEXT("kerpic"), { { { 2.2, 1.4, 1.0, 2.0, true } }, { { .8, 1.1, 0, 2.1 }, { 3.3, 1.6, .95, 2.0, true } }, { { 1.6, 1.5, .95, 2.0, true } }, { { 2, 1.2, 1.0, 2.0, true } } }, TEXT("beton3"), .16, false);
		Bina(TEXT("qisla"), 45, -69.5, 11, 6.5, 2.6, .04, TEXT("agac"), { { { 2, 1.1, .9, 1.9, true }, { 7.5, 1.1, .9, 1.9, true } }, { { 1.4, 1.1, .9, 1.9, true }, { 4.9, 1.2, 0, 2.05 }, { 8.4, 1.1, .9, 1.9, true } }, { { 2.6, 1.1, .9, 1.9, true } }, {} }, TEXT("agac"), .05, true);
		MebelQur();
		Qoy(Msm, GV(40.2, .03, -53.2), UE_DOUBLE_HALF_PI), Qoy(Rfm, GV(36.6, .03, -52.8), 0);
		for (double X : { 46.4, 48.3, 52.2, 54.1 }) Qoy(Crm, GV(X, .03, -68.0), 0);
		Qulle(57, -29);
		Konteyner(50, -56, true, TEXT("konteyner"));
		Masin(60, -52, false);
		Masin(34, -28, true);
		QumKisesi(27.5, -46.5, 4, false, R), QumKisesi(27.5, -33.5, 4, false, R), QumKisesi(31, -49.4, 4, true, R), QumKisesi(46, -35.2, 4, true, R), QumKisesi(55, -45.6, 4, true, R), QumKisesi(-24, -35, 3, true, R), QumKisesi(-24, -46, 3, true, R);
		for (const FVector &A : { FVector(26, -41.8, 1.45), FVector(30.5, -38.4, 1.7), FVector(53, -43.6, 1.5), FVector(56.5, -38.6, 1.62), FVector(-26, -42.2, 1.5), FVector(-29.5, -38.2, 1.65) }) Esya(TEXT("beton_mane"), A.X, A.Y, A.Z);
		{ // qaldırılan şlaqbaum
			FMeshQur Q;
			Q3(Q, 0, .55, 0, .34, 1.1, .34, TEXT("beton3"));
			for (int32 I = 0; I < 8; I++) Q.Qutu(GV(.35 + I * .32, 1.15 + I * .44, 0), GV(.56, .09, .07), I & 1 ? TEXT("dam_q") : TEXT("suvaq"), .5, FQuat(FVector(0, 1, 0), -.94));
			Qoy(M(TEXT("slaqbaum"), Q), GV(33, 0, -44.6), UE_DOUBLE_HALF_PI, TEXT("Korpu"));
		}
		for (const FVector &A : { FVector(43.5, -50.5, .2), FVector(44.6, -50.8, 1.1), FVector(47, -61.5, .5), FVector(38.5, -47.5, .8), FVector(59, -60, .3) }) {
			Esya(TEXT("qutu_herbi"), A.X, A.Y, A.Z);
			if (R.FRand() < .6) Esya(TEXT("patron_qutusu"), A.X + .1, A.Y, A.Z + .4, .30);
		}
		for (const FVector2D &A : { FVector2D(45.5, -58.6), FVector2D(46.1, -58.3), FVector2D(54.6, -52.4), FVector2D(42.5, -33.5) }) Esya(TEXT("celek"), A.X, A.Y, A.X * 2.3);
		L(35.6, 5.2, -47.0, FVector(-.2, -1, .4), 18, 68, Isti, true, 240);
		L(56.5, 5.2, -47.6, FVector(-.3, -1, .3), 18, 68, Isti, true, 240);
		L(51, 2.9, -62.4, FVector(0, -1, .45), 11, 64, Isti, false, 60);
		L(39, 2.6, -52.5, FVector(0, -1, 0), 8, 76, Otaq, false, 60);
		L(50.5, 2.5, -66.2, FVector(0, -1, 0), 9, 76, Otaq, false, 65);
	}
	/// Dağılmış daş ev: divarların qalığı
	void Xaraba(double X, double Z, double En, double Der, int32 Tx, double Yaw) {
		FRandomStream R(Tx);
		FMeshQur Q;
		auto Dv = [&](FVector2D A, FVector2D B) {
			const double U = (B - A).Size();
			double H = R.FRandRange(1.2f, 2.6f);
			const bool bX = FMath::Abs(B.X - A.X) > FMath::Abs(B.Y - A.Y);
			TArray<double> Hd; // divarın sınıq üst xətti
			for (double a = 0; a <= U + .5; a += .5) Hd.Add(H = FMath::Clamp(H + R.FRandRange(-.5f, .46f), .3, 2.7));
			for (double Y = -.4; Y < 2.7;) { // daş cərgələri
				const double Sh = R.FRandRange(.20f, .32f);
				for (double a = R.FRandRange(-.3f, 0.f); a < U;) {
					const double Sw = R.FRandRange(.32f, .68f), A0 = FMath::Max(a, 0.0), A1 = FMath::Min(a + Sw, U), Or = (A0 + A1) * .5;
					a += Sw;
					if (A1 - A0 < .08 || Y + Sh * .4 > FMath::Lerp(Hd[int32(Or / .5)], Hd[int32(Or / .5) + 1], FMath::Frac(Or / .5))) continue;
					const FVector2D P = A + (B - A) * (Or / U);
					const double Ql = .46 + R.FRandRange(-.035f, .035f), Lx = A1 - A0 + .012;
					Q3(Q, P.X, Y + Sh * .5, P.Y, bX ? Lx : Ql, Sh + .012, bX ? Ql : Lx, TEXT("das"), 2.2);
				}
				Y += Sh;
			}
		};
		Dv({ 0, 0 }, { En, 0 }), Dv({ 0, 0 }, { 0, Der }), Dv({ En, 0 }, { En, Der * .7 }), Dv({ 0, Der }, { En * .35, Der }), Dv({ En * .62, Der }, { En, Der }), Dv({ En * .55, 0 }, { En * .55, Der * .5 });
		for (int32 I = 0; I < 26; I++) { // uçqun
			const double S = R.FRandRange(.18f, .5f);
			Q.Qutu(GV(R.FRandRange(-.8f, float(En) + .8f), S * .2, R.FRandRange(-.8f, float(Der) + .8f)), GV(S, S * .7, S * .8), TEXT("das"), 3, FQuat(FRotator(R.FRandRange(-25, 25), R.FRandRange(0, 360), R.FRandRange(-25, 25))));
		}
		for (int32 I = 0; I < 4; I++) Q.Tir(GV(R.FRandRange(0, float(En)), .2, R.FRandRange(0, float(Der))), GV(R.FRandRange(0, float(En)), R.FRandRange(.5f, 2.2f), R.FRandRange(0, float(Der))), 14, TEXT("agac"));
		Qoy(M(FString::Printf(TEXT("xaraba_%d"), Tx), Q), GV(X, Yer(X + En * .5, Z + Der * .5) - .05, Z), Yaw, TEXT("Xaraba"));
	}
	void Das(double X, double Z, double B, FRandomStream &R, double Bat = .25) {
		Qaya.Add(FTransform(FRotator(R.FRandRange(-16, 16), R.FRandRange(0, 360), R.FRandRange(-16, 16)), GV(X, Yer(X, Z) - Bat * B, Z), FVector(B * R.FRandRange(.85f, 1.2f), B * R.FRandRange(.85f, 1.2f), B * R.FRandRange(.8f, 1.15f))));
	}
	void Daslar() {
		FRandomStream R(303);
		for (const FVector &A : { FVector(-178, 158, 1.1), FVector(-205, 172, 1.6) }) Das(A.X, A.Y, A.Z, R);
		for (double Z = -130; Z < 100; Z += 2.6) // çayın içi və sahili
			for (int32 K = -1; K <= 1; K += 2) {
				if (FMath::Abs(Z + 40) < 6 || R.FRand() < .35) continue;
				Das(Cay(Z) + K * R.FRandRange(5.5f, 17.f), Z + R.FRandRange(-1.3f, 1.3f), R.FRandRange(.35f, 1.35f), R, .3);
			}
		// pusqu yamacındakı örtüklər
		for (const FVector &A : { FVector(-63, -16.5, 1.5), FVector(-60.5, -14.8, 1.1), FVector(-69, -17, 1.7), FVector(-73.5, -15, 1.3), FVector(-55, -18, 1.4), FVector(-79, -19, 1.8), FVector(-49, -22, 1.5), FVector(-84, -24, 1.5), FVector(-43, -24, 1.2), FVector(-90, -30, 1.7), FVector(-50, -56, 1.6), FVector(-64, -54, 1.4) }) Das(A.X, A.Y, A.Z, R);
		// snayper mövqeyi: qabaqda alçaq daşlar, yanlarda iri
		for (const FVector &A : { FVector(-188.6, 161.5, .55), FVector(-186.2, 163.4, .7), FVector(-191.5, 160.6, 1.2), FVector(-184.6, 166.5, 1.5), FVector(-194.6, 162.8, 1.7), FVector(-196, 167, 1.3), FVector(-199, 158, 2.0), FVector(-181, 172, 1.8) }) Das(A.X, A.Y, A.Z, R);
	}
};
} // namespace

void KorpuQur(FQur &Q) {
	Rl = FRelyef();
	TArray<FVector2D> Y = { { 420, -130 } };
	Y.Append(Ssenariler::KorpuYolu());
	Y.Add({ -420, -150 });
	Rl.Yollar = { { Y, 3.3 } };
	Rl.Binalar = { FBox2D({ 36, -55 }, { 42, -50 }), FBox2D({ 45, -69.5 }, { 56, -63 }) };
	Rl.Yer = OYer;
	Rl.Kenar = PKenar;
	Rl.Reng = OReng;
	Rl.Ehtimal = OEhtimal;
	Rl.Qisa = [](double X, double Z) { return PKenar(X, Z) <= 1; };
	FKorpu K;
	K.W = Q.W;
	K.XrAd = Q.XrAd;
	K.Yerler();
	K.Su();
	Q.SuY = SU_Y;
	ASesDovr *Cs = K.W->SpawnActor<ASesDovr>(GV(0, SU_Y, -40), FRotator::ZeroRotator);
	Cs->Ses = TEXT("cay");
	Cs->Vahid = 11;
	Cs->Guc = .5f;
	for (double Z = -240; Z < 240; Z += 12) Cs->Noqte.Add(GV(Cay(Z), SU_Y, Z));
	K.Korpu();
	K.Menteqe();
	K.Xaraba(-62, -70, 9, 7, 5, .2);
	K.Xaraba(-38, -66, 6, 5, 9, -.35);
	K.Daslar();
	FQur::FBitki B;
	B.Agac = 2500;
	B.Kol = 2100;
	B.Ot = 9500;
	B.Cemen = 270000;
	B.Das = 110;
	B.AgacS = { { -285, -250 }, { 220, 260 } };
	B.KolS = { { -215, -140 }, { 130, 195 } };
	B.OtS = { { -125, -115 }, { 85, 60 } };
	B.CemenS = { { -130, -115 }, { 90, 62 } };
	K.Bitki(B);
	Q.Say = K.Say;
	Q.Anbar = MoveTemp(K.Anbar);
}
} // namespace Hazirliq::Xr
