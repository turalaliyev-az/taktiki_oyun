// Hərbi baza, ətrafı meşəli təpələr. Plan Godot versiyasındakı ilə eynidir (cpp/src/xerite.cpp, hava.cpp, manee.cpp).
#include "XeriteQur.h"

namespace Hazirliq::Xr {
namespace {
/// Bazanın düz sahəsindən kənara məsafə (m)
double BKenar(double X, double Z) { return FMath::Sqrt(FMath::Square(FMath::Max(FMath::Abs(X) - 62.0, 0.0)) + FMath::Square(FMath::Max3(Z - 14.0, -94.0 - Z, 0.0))); }
/// Yerin hündürlüyü (m). Baza düzdür, ətraf təpəli, uzaqda dağlıqdır
double BYer(double X, double Z) {
	const double D = BKenar(X, Z);
	if (D <= 0) return 0;
	const double K = Hamar(0, 48, D);
	double H = K * (Kuy(X, Z, 95, 3) * 9.5 + Kuy(X, Z, 26, 2, 40) * 1.5 + Kuy(X, Z, 7, 2, 80) * .22);
	if (Z > 0) H = FMath::Lerp(H, K * Kuy(0, Z, 95, 1) * 5.0, 1 - Hamar(3.2, 13, FMath::Abs(X))); // darvazaya gələn yol
	return H + Hamar(95, 270, D) * (24 + 16 * Kuy(X, Z, 120, 2, 11));
}
double BEhtimal(double X, double Z, int32 Nov) {
	const double D = BKenar(X, Z);
	auto Yolda = [&](double M) { return Z > 0 && FMath::Abs(X) < M; };
	const double Kn = FMath::Min(50 - FMath::Abs(X), FMath::Min(-Z, Z + 80)); // hasara məsafə: içəridə müsbət
	switch (Nov) {
		case 0: return D < 16 || Yolda(7) || FVector2D(X + 3, Z - 46).Size() < 5 ? 0 : Mese(X, Z) * FMath::GetMappedRangeValueClamped(FVector2D(60, 220), FVector2D(1, .45), D); // uzaqda seyrək
		case 1: return D < 9 || Yolda(8) ? 0 : FMath::Clamp((Kuy(X, Z, 46, 2, 200) + .45) / .70, 0.0, 1.0);
		case 2:
			if (Yolda(3.6) || (Z > -8 && FMath::Abs(X) < 4.5 && Z < 14)) return 0;
			if (Kn > -.4) return Kn < .25 || Kn > 1.6 ? 0 : .5;
			return FMath::Clamp((Kuy(X, Z, 19, 2, 300) + .5) / .8, 0.0, 1.0) * (D < 4 ? .5 : 1);
		case 3:
			if (Yolda(3.4)) return 0;
			if (Kn > -.6) return Kn < .15 || (Kn > 1.4 && FMath::Abs(X) < 14 && Z > -40) ? 0 : (Kn < 1.4 ? .75 : (Kuy(X, Z, 9, 2, 500) > .30 ? .25 : 0));
			if (FMath::Abs(X) < 9 && Z > -1 && Z < 9) return .2;
			return FMath::Clamp((Kuy(X, Z, 11, 2, 300) + .55) / .83, 0.0, 1.0) * FMath::GetMappedRangeValueClamped(FVector2D(20, 85), FVector2D(1, .35), D);
		default: return D < 12 || Yolda(8) ? 0 : 1;
	}
}

struct FBaza : FQur {
	void Mebel() {
		MebelQur();
		for (const FVector &P : { FVector(-31.5, 0, -63.6), FVector(-28.2, 1.57, -63.9), FVector(-20.6, 0, -64.6), FVector(-32.8, 1.57, -57.5), FVector(-35.8, 0, -20.4) }) Qoy(Msm, GV(P.X, .03, P.Z), P.Y, TEXT("Esya"));
		for (double X : { 19.3, 21.2, 25.4, 27.4, 31.0 }) Qoy(Crm, GV(X, .03, -68.8), 0, TEXT("Esya"));
		for (double X : { 23.0, 26.9, 31.0 }) Qoy(Crm, GV(X, .03, -63.2), UE_DOUBLE_PI, TEXT("Esya"));
		for (double Z : { -26.0, -23.6, -21.2, -18.8 }) {
			Qoy(Rfm, GV(30.5, .03, Z), 0, TEXT("Esya"));
			Esya(TEXT("qutu_herbi"), 30.5, Z - .4, 1.57, .80, .62);
			Esya(TEXT("patron_qutusu"), 30.5, Z + .5, .1, .80);
			Esya(TEXT("patron_qutusu"), 30.45, Z + .2, 1.4, 1.40);
			Esya(TEXT("patron_qutusu"), 30.5, Z - .5, .3, 1.40);
		}
	}


	void Baza() {
		FRandomStream R(41);
		Hasar(-50, 0, 100, true, { { 46, 8 } });
		Hasar(-50, -80, 100, true, { { 14, 3 } });
		Hasar(-50, -80, 80, false, {});
		Hasar(50, -80, 80, false, { { 30, 6 } });
		{ // açıq darvaza qanadları
			FMeshQur Q;
			Dalgali(Q, FVector2D(.08, 0), FVector2D(3.86, 0), .16, 2.24, .20, .025, .0015, TEXT("polad"));
			for (double Y : { .14, 1.2, 2.26 }) Q3(Q, 1.97, Y, 0, 3.9, .06, .05, TEXT("cerceve"));
			for (double X : { .04, 1.97, 3.9 }) Q3(Q, X, 1.2, 0, .06, 2.16, .06, TEXT("cerceve"));
			UStaticMesh *D = M(TEXT("darvaza"), Q);
			Qoy(D, GV(-4, 0, -.2), 1.75);
			Qoy(D, GV(4, 0, -.2), UE_DOUBLE_PI - 1.62);
		}
		// Qərargah: 25 sm kərpic
		Bina(TEXT("qerargah"), -34, -66, 16, 11, 3.2, .25, TEXT("kerpic"),
				{ { { 4, 1.4, 1.0, 2.2, true }, { 11, 1.4, 1.0, 2.2, true } }, { { 2, 1.4, 1.0, 2.2, true }, { 7, 1.6, 0, 2.2 }, { 12, 1.4, 1.0, 2.2, true } }, { { 4, 1.4, 1.0, 2.2, true } }, { { 4.5, 1.5, 0, 2.2 } } }, TEXT("beton3"), .16, false);
		Divar(TEXT("qerargah_ara"), GV(-24, 0, -66), FVector::ZeroVector, 11, 3.2, .12, false, TEXT("kerpic"), { { 6, 1.5, 0, 2.2 } }, -.125);
		// Kazarma: 4 sm taxta
		Bina(TEXT("kazarma"), 14, -70, 18, 8, 2.8, .04, TEXT("agac"),
				{ { { 3, 1.2, .9, 2.0, true }, { 9, 1.2, .9, 2.0, true } }, { { 2, 1.2, .9, 2.0, true }, { 6, 1.5, 0, 2.1 }, { 10.5, 1.2, .9, 2.0, true }, { 14.5, 1.2, .9, 2.0, true } }, { { 3, 1.5, 0, 2.1 } }, {} }, TEXT("agac"), .05, true);
		// Anbar: 1.5 mm dəmir
		Bina(TEXT("anbar"), 16, -28, 15, 12, 4.4, .0015, TEXT("anbar"), { { { 10, 1.6, 0, 2.2 } }, {}, { { 4, 4, 0, 3.4 } }, {} }, TEXT("dam"), 0, true);
		// Bunker: 40 sm beton
		Bina(TEXT("bunker"), -38, -26, 8, 7, 2.6, .40, TEXT("beton2"), { { { 3, 1.6, 1.2, 1.55 } }, { { 3, 1.6, 1.2, 1.55 } }, {}, { { 2.5, 1.5, 0, 2.1 } } }, TEXT("beton2"), .5, false);
		Konteyner(-6, -52, true, TEXT("konteyner"));
		Konteyner(1, -52, true, TEXT("polad2"));
		Konteyner(-14, -14, false, TEXT("polad2"));
		Konteyner(38, -52, false, TEXT("konteyner"));
		Masin(3, -20, true);
		Masin(-20, -42, false);
		Masin(40, -10, false);
		QumKisesi(-7, -5, 4, true, R);
		QumKisesi(8, -5, 4, true, R);
		QumKisesi(42, -47, 4, false, R);
		QumKisesi(-8, -34, 5, true, R);
		QumKisesi(10, -44, 4, false, R);
		QumKisesi(-28, -76, 4, true, R);
		QumKisesi(-28.2, -23, 3, false, R, 6);
		Qulle(-45, -5);
		Qulle(45, -75);
		for (const FVector &A : { FVector(24, -20, .1), FVector(25.5, -20.3, .3), FVector(24.2, -21.6, 1.5), FVector(21, -24.5, .4), FVector(-3, -66, .2), FVector(-1.4, -66.8, 1.2), FVector(6, -36, .7), FVector(-37.5, -61, .05) }) {
			Esya(TEXT("qutu_taxta"), A.X, A.Y, A.Z);
			Esya(TEXT("qutu_taxta"), A.X + .05, A.Y + .02, A.Z + .12, .465);
		}
		for (const FVector &A : { FVector(24.6, -18.8, .4), FVector(22.4, -20.5, 1.3), FVector(-30.6, -57.8, .1), FVector(17, -64, .2), FVector(-34.5, -24.8, 1.57) }) {
			Esya(TEXT("qutu_herbi"), A.X, A.Y, A.Z);
			Esya(TEXT("patron_qutusu"), A.X + .15, A.Y, A.Z + .5, .30);
		}
		for (const FVector2D &A : { FVector2D(28.6, -17.4), FVector2D(29.25, -17.5), FVector2D(28.9, -18.1), FVector2D(-17.4, -36), FVector2D(-16.8, -36.4), FVector2D(12, -30), FVector2D(12.6, -29.6), FVector2D(45, -30), FVector2D(45.6, -30.3), FVector2D(-46, -60), FVector2D(-45.4, -60.4) }) Esya(TEXT("celek"), A.X, A.Y, A.X * 1.7);
		for (const FVector &A : { FVector(27.9, -17.0, .3), FVector(27.6, -17.3, 1.1), FVector(-18, -35.6, .5), FVector(2, -23.2, .2), FVector(2.5, -23.3, .9) }) Esya(TEXT("kanistr"), A.X, A.Y, A.Z);
		for (const FVector &A : { FVector(-9.5, 4.5, .15), FVector(-7.8, 4.8, .15), FVector(6.5, 6.0, -.2), FVector(8.2, 5.7, -.15), FVector(55.5, -51, 1.5), FVector(55.8, -43, 1.6) }) Esya(TEXT("beton_mane"), A.X, A.Y, A.Z);
		Mebel();
	}

	void Stansiya() {
		FMeshQur Q;
		Q3(Q, 0, .75, 0, 1.1, 1.5, .8, TEXT("polad"), 1.5);
		const FVector Ku(0, 0, -.95);
		const double H = 10;
		FVector K[3];
		for (int32 I = 0; I < 3; I++) {
			K[I] = Ku + FVector(FMath::Cos(PI2 * I / 3), 0, FMath::Sin(PI2 * I / 3)) * .20;
			T3(Q, K[I], K[I] + FVector(0, H, 0), .035, TEXT("cerceve"));
			const double A = PI2 * I / 3 + .5;
			for (double Hh : { 5.0, 9.4 }) T3(Q, Ku + FVector(FMath::Cos(A), 0, FMath::Sin(A)) * 3.0, Ku + FVector(0, Hh, 0), .010, TEXT("qara"));
		}
		for (int32 J = 0; J < 25; J++)
			for (int32 I = 0; I < 3; I++) {
				T3(Q, K[I] + FVector(0, J * .4, 0), K[(I + 1) % 3] + FVector(0, (J + 1) * .4, 0), .012, TEXT("cerceve"));
				T3(Q, K[I] + FVector(0, J * .4, 0), K[(I + 1) % 3] + FVector(0, J * .4, 0), .012, TEXT("cerceve"));
			}
		for (int32 I = 0; I < 3; I++) { // loqoperiodik antenalar
			const double A = PI2 * I / 3 + .2;
			const FVector O(FMath::Cos(A), 0, FMath::Sin(A)), Y = Ku + FVector(0, 9.7 - I * .75, 0);
			T3(Q, Y, Y + O * 1.7, .035, TEXT("polad"));
			for (int32 J = 0; J < 11; J++) {
				const double L = .62 * FMath::Pow(.86, J);
				const FVector Mr = Y + O * (.25 + 1.4 * (1 - FMath::Pow(.86, J)) / .81);
				T3(Q, Mr - FVector(0, L, 0), Mr + FVector(0, L, 0), .010, TEXT("polad"));
			}
		}
		for (int32 I = 0; I < 4; I++) {
			const double A = PI2 * I / 4;
			T3(Q, FVector(FMath::Cos(A) * .45, 1.5, FMath::Sin(A) * .30), FVector(FMath::Cos(A) * .47, 3.4, FMath::Sin(A) * .32), .014, TEXT("polad"));
			T3(Q, FVector(-.48, .38 + I * .32, .405), FVector(.48, .38 + I * .32, .405), .025, TEXT("qara"));
			for (double X : { -.33, -.11, .11, .33 }) T3(Q, FVector(X, .46 + I * .32, .40), FVector(X, .46 + I * .32, .43), .05, I == 3 ? TEXT("gosterici") : TEXT("qara"));
		}
		T3(Q, Ku + FVector(0, H, 0), Ku + FVector(0, H + 2.4, 0), .022, TEXT("polad"));
		for (int32 S = -1; S <= 1; S += 2) T3(Q, FVector(S * .50, .1, .41), FVector(S * .50, 1.45, .41), .035, TEXT("qara"));
		T3(Q, FVector(.2, .05, -.4), Ku + FVector(0, .05, 0), .05, TEXT("qara"));
		T3(Q, FVector(.56, .5, 0), FVector(1.5, .03, .4), .04, TEXT("qara"));
		Q3(Q, 1.75, .45, .45, 1.1, .75, .65, TEXT("polad2")); // generator
		Q3(Q, 1.75, .05, .45, 1.3, .10, .75, TEXT("qara"));
		Q3(Q, 2.05, .98, .30, .07, .45, .07, TEXT("qara"));
		AStansiya *S = W->SpawnActor<AStansiya>(GV(-26, 0, -20), FRotator::ZeroRotator);
		S->Mesh->SetStaticMesh(M(TEXT("stansiya"), Q));
		S->SetActorLabel(TEXT("Stansiya"));
	}

	void Lampalar() {
		// həyət: dirəklər divarın yanında, işıq içəri və qapının qabağına düşür
		L(-5.6, 5.2, .9, FVector(.25, -1, .35), 19, 68, Isti, true, 260);
		L(5.6, 5.2, -1.0, FVector(-.25, -1, -.35), 19, 68, Isti, true, 260);
		L(49.0, 5.0, -42.6, FVector(-.35, -1, -.10), 18, 66, Isti, true, 240);
		L(-31.4, 5.0, -79.0, FVector(-.10, -1, .35), 17, 66, Isti, true, 240);
		L(4.0, 5.6, -39.0, FVector(-.30, -1, -.10), 21, 70, Soyuq, true, 300);
		L(-46.6, 5.2, -44.0, FVector(.35, -1, .05), 18, 66, Isti, true, 240);
		// qapı üstü
		L(-26.2, 2.9, -54.60, FVector(0, -1, .45), 12, 64, Isti, false, 70);
		L(20.8, 2.55, -61.60, FVector(0, -1, .45), 11, 64, Isti, false, 60);
		L(15.65, 3.9, -22.0, FVector(-.45, -1, 0), 13, 64, Soyuq, false, 90);
		L(-29.6, 2.45, -22.7, FVector(.45, -1, 0), 10, 64, Isti, false, 60);
		// otaqlar
		L(-29.0, 3.10, -60.5, FVector(0, -1, 0), 9, 76, Otaq, false, 85);
		L(-21.0, 3.10, -60.5, FVector(0, -1, 0), 9, 76, Otaq, false, 85);
		L(19.0, 2.70, -66.0, FVector(0, -1, 0), 9, 76, Otaq, false, 70);
		L(27.5, 2.70, -66.0, FVector(0, -1, 0), 9, 76, Otaq, false, 70);
		L(23.0, 4.25, -22.0, FVector(0, -1, 0), 11, 74, Soyuq, false, 130);
		L(-34.0, 2.50, -22.5, FVector(0, -1, 0), 8, 76, Otaq, false, 60);
		// yol dirəkləri: cənubdan gələni göstərir
		for (double Z : { 24.0, 80.0 }) L(4.6, Yer(4.6, Z) + 5.4, Z, FVector(-.45, -1, 0), 18, 66, Isti, true, 240);
	}
};
} // namespace

void BazaQur(FQur &Q) {
	Rl = FRelyef();
	Rl.Yer = BYer;
	Rl.Kenar = BKenar;
	Rl.Ehtimal = BEhtimal;
	Rl.Qisa = [](double X, double Z) { return FMath::Abs(X) < 50.6 && Z < -1 && Z > -80.6; };
	Rl.Zemin = TEXT("M_Zemin");
	FBaza B;
	B.W = Q.W;
	B.XrAd = Q.XrAd;
	B.Yerler();
	B.Daglar(560, 5);
	B.Baza();
	B.Stansiya();
	B.Lampalar();
	B.Bitki(FQur::FBitki());
	Q.Say = B.Say;
	Q.Anbar = MoveTemp(B.Anbar);
}
} // namespace Hazirliq::Xr
