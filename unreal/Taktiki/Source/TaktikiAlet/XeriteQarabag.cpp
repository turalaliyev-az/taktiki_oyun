// Açıq dünya: burada yalnız dünya aktoru və ev modelləri hazırlanır, torpağın özü oyunda qurulur (Taktiki/Dunya.cpp)
#include "Dagilma.h"
#include "Dunya.h"
#include "XeriteQur.h"

namespace Hazirliq::Xr {
namespace {
struct FQrb : FQur {
	/// Evi bir model kimi yığır: mərkəz sıfırda, altında yamac üçün özül
	void Ev(const TCHAR *Ad, double En, double Der, TFunctionRef<void()> F, bool bOzul = true) {
		FMeshQur::bQeyd = true;
		FMeshQur Xam, Q;
		Top = &Xam;
		F();
		Top = nullptr;
		BinaY = 0;
		CatiMt = TEXT("dam");
		if (bOzul) Q3(Xam, En * .5, -1.2, Der * .5, En + .25, 2.44, Der + .25, TEXT("beton3"), 1);
		Q.Elave(Xam, FTransform(GV(-En * .5, 0, -Der * .5)));
		FMeshQur::bQeyd = false;
		for (int32 I = bOzul ? 0 : 2; I < 3; I++) { // zədəli (sağ və sol tərəfi) və uçmuş halları
			FMeshQur Z;
			Dagit(Q, Z, I, GetTypeHash(FString(Ad)) % 9973 + I);
			M(FString(Ad) + (I == 0 ? TEXT("_a") : I == 1 ? TEXT("_b") : TEXT("_c")), Z);
			UE_LOG(LogTaktiki, Display, TEXT("%s dağıntı %d: %d üçbucaq"), Ad, I, Z.Say());
		}
		M(Ad, Q);
		UE_LOG(LogTaktiki, Display, TEXT("%s: %d üçbucaq"), Ad, Q.Say());
	}
	void Baca(double X, double Y, double Z) {
		FMeshQur Q;
		Q3(Q, X, Y, Z, .55, 1.6, .55, TEXT("kerpic"));
		Q3(Q, X, Y + .85, Z, .70, .12, .70, TEXT("beton3"));
		Qoy(M(TEXT("baca"), Q), FVector::ZeroVector);
	}
	/// Çoxmərtəbəli beton ev: pəncərə cərgələri, eyvanlar, yastı dam
	void Mertebeli(double En, double Der, int32 Kat, const TCHAR *Mt, double Addim, bool bEyvan) {
		constexpr double H = 3;
		for (int32 K = 0; K < Kat; K++) {
			auto Sira = [&](double Uz, bool bQapi) {
				FBosluqlar B;
				const int32 N = FMath::Max(1, int32((Uz - 1) / Addim));
				for (int32 I = 0; I < N; I++) {
					const double X = (Uz - N * Addim) * .5 + I * Addim + Addim * .5;
					if (!K && bQapi && I % 4 == 2) B.Add({ X - .6, 1.2, 0, 2.2 });
					else B.Add({ X - .7, 1.4, .9, 2.3, true });
				}
				return B;
			};
			const FVector Kc = GV(0, K * H, 0);
			const FString A = TEXT("kat");
			Divar(A, Kc, FVector(0, 0, 0), En, H, .30, true, Mt, Sira(En, true), .15);
			Divar(A, Kc, FVector(0, 0, Der), En, H, .30, true, Mt, Sira(En, true), .15);
			Divar(A, Kc, FVector(0, 0, 0), Der, H, .30, false, Mt, Sira(Der, false), -.15);
			Divar(A, Kc, FVector(En, 0, 0), Der, H, .30, false, Mt, Sira(Der, false), -.15);
			FMeshQur Q;
			Q3(Q, En * .5, K * H + H - .09, Der * .5, En - .1, .18, Der - .1, TEXT("beton2"), 0);
			for (double X = Addim * 4; X < En - 2; X += Addim * 4) Q3(Q, X, K * H + H * .5, Der * .5, .14, H, Der - .3, TEXT("suvaq2"), 0);
			if (!K) Q3(Q, En * .5, .0, Der * .5, En - .3, .06, Der - .3, TEXT("doseme"), 0);
			if (bEyvan && K)
				for (double X = Addim * 1.5; X < En - 2; X += Addim * 3) {
					Q3(Q, X, K * H - .05, Der + .75, 2.6, .14, 1.2, TEXT("beton2"));
					Q3(Q, X, K * H + .50, Der + 1.32, 2.6, .95, .06, TEXT("beton3"));
					for (int32 S = -1; S <= 1; S += 2) Q3(Q, X + S * 1.27, K * H + .50, Der + .75, .06, .95, 1.1, TEXT("beton3"));
				}
			Qoy(M(TEXT("doseme"), Q), FVector::ZeroVector);
		}
		FMeshQur Q;
		Q3(Q, En * .5, Kat * H + .08, Der * .5, En + .5, .16, Der + .5, TEXT("beton3"), 1);
		for (int32 S = -1; S <= 1; S += 2) {
			Q3(Q, En * .5, Kat * H + .40, Der * .5 + S * (Der * .5 + .12), En + .5, .55, .18, TEXT("beton3"));
			Q3(Q, En * .5 + S * (En * .5 + .12), Kat * H + .40, Der * .5, .18, .55, Der + .1, TEXT("beton3"));
		}
		for (double X = Addim * 3; X < En - 3; X += Addim * 5) Q3(Q, X, Kat * H + .9, Der * .5, 2.2, 1.6, 1.8, TEXT("suvaq2"));
		Qoy(M(TEXT("dam"), Q), FVector::ZeroVector);
	}
	void Evler() {
		Rl.Yer = [](double, double) { return 0.05; };
		Rl.Kenar = [](double, double) { return 1.0; };
		Ev(TEXT("q_ev0"), 11, 8, [&] {
			Bina(TEXT("q0"), 0, 0, 11, 8, 2.9, .25, TEXT("kerpic"), { { { 2, 1.2, .9, 2.1, true }, { 7.6, 1.2, .9, 2.1, true } }, { { 1.4, 1.3, .9, 2.1, true }, { 4.1, 1.1, 0, 2.15 }, { 8, 1.4, .9, 2.1, true } }, { { 3.2, 1.2, .9, 2.1, true } }, { { 3.4, 1.2, .9, 2.1, true } } }, TEXT("agac"), .05, true);
			Divar(TEXT("q0_ara"), FVector::ZeroVector, FVector(6.4, 0, 0), 8, 2.9, .12, false, TEXT("suvaq2"), { { 4.9, 1.1, 0, 2.1 } }, -.125);
			Baca(8.8, 4.2, 2.6);
		});
		Ev(TEXT("q_ev1"), 10, 8, [&] {
			CatiMt = TEXT("dam_q");
			Bina(TEXT("q1"), 0, 0, 10, 8, 2.8, .30, TEXT("suvaq"), { { { 1.6, 1.2, .9, 2.0, true }, { 6.6, 1.2, .9, 2.0, true } }, { { 1.2, 1.2, .9, 2.0, true }, { 4.3, 1.1, 0, 2.1 }, { 7.3, 1.2, .9, 2.0, true } }, { { 3, 1.2, .9, 2.0, true } }, { { 4.9, 1.1, 0, 2.1 } } }, TEXT("agac"), .05, true);
			Baca(2.2, 4.1, 2.6);
		});
		Ev(TEXT("q_ev2"), 12, 9, [&] { IkiMertebe(TEXT("q2"), 12, 9, TEXT("ev_das"), TEXT("ev_das2"), TEXT("kiremit")), Baca(9.5, 7.1, 3); });
		Ev(TEXT("q_ev3"), 12, 9, [&] { IkiMertebe(TEXT("q3"), 12, 9, TEXT("das"), TEXT("suvaq3"), TEXT("dam")), Baca(2.6, 7.1, 3); });
		Ev(TEXT("q_ev4"), 11, 7.5, [&] {
			CatiMt = TEXT("kiremit");
			Bina(TEXT("q4"), 0, 0, 11, 7.5, 3.1, .45, TEXT("ev_das2"), { { { 2, 1.1, .95, 2.25, true }, { 7.8, 1.1, .95, 2.25, true } }, { { 1.5, 1.1, .95, 2.25, true }, { 4.9, 1.2, 0, 2.3 }, { 8.3, 1.1, .95, 2.25, true } }, { { 3.0, 1.1, .95, 2.25, true } }, { { 2.8, 1.2, 0, 2.3 } } }, TEXT("agac"), .05, true);
			Baca(2.2, 4.4, 2.6);
		});
		Ev(TEXT("q_ev5"), 16, 10, [&] {
			CatiMt = TEXT("dam_q");
			Bina(TEXT("q5"), 0, 0, 16, 10, 3.1, .35, TEXT("suvaq3"), { { { 2, 1.4, .9, 2.2, true }, { 7, 1.4, .9, 2.2, true }, { 12, 1.4, .9, 2.2, true } }, { { 2, 1.4, .9, 2.2, true }, { 5.2, 1.2, 0, 2.2 }, { 8.5, 1.4, .9, 2.2, true }, { 12.3, 1.2, 0, 2.2 } }, { { 4.2, 1.4, .9, 2.2, true } }, { { 4.2, 1.4, .9, 2.2, true } } }, TEXT("agac"), .05, true);
			Divar(TEXT("q5_ara"), FVector::ZeroVector, FVector(7.6, 0, 0), 10, 3.1, .15, false, TEXT("suvaq2"), { { 6.4, 1.1, 0, 2.1 } }, -.175);
			Baca(11, 4.6, 3.4);
		});
		Ev(TEXT("q_xaraba0"), 11, 8, [&] { Xaraba(0, 0, 11, 8, 21, 0, TEXT("das")); }, false);
		Ev(TEXT("q_xaraba1"), 9, 7, [&] { Xaraba(0, 0, 9, 7, 22, 0, TEXT("ev_das")); }, false);
		Ev(TEXT("q_xaraba2"), 14, 9, [&] { Xaraba(0, 0, 14, 9, 23, 0, TEXT("ev_das3")); }, false);
		Ev(TEXT("q_anbar"), 24, 11, [&] {
			Bina(TEXT("q9"), 0, 0, 24, 11, 4.4, .30, TEXT("beton"), { { { 3, 1.6, 2.6, 3.5, true }, { 9, 1.6, 2.6, 3.5, true }, { 15, 1.6, 2.6, 3.5, true } }, { { 3, 1.6, 2.6, 3.5, true }, { 9.8, 4.2, 0, 3.8 }, { 18, 1.6, 2.6, 3.5, true } }, {}, { { 4.8, 1.2, 0, 2.2 } } }, TEXT("agac"), 0, true);
		});
		Ev(TEXT("q_dam"), 8, 5, [&] { Bina(TEXT("q10"), 0, 0, 8, 5, 2.3, .04, TEXT("agac"), { {}, { { 1.8, 2.4, 0, 2.1 } }, {}, { { 1.6, .9, 1.2, 1.8 } } }, TEXT("agac"), 0, true); });
		Ev(TEXT("q_kat5"), 42, 12, [&] { Mertebeli(42, 12, 5, TEXT("beton"), 3.0, true); });
		Ev(TEXT("q_kat2"), 30, 13, [&] { Mertebeli(30, 13, 2, TEXT("ev_das2"), 3.2, false); });
		Ev(TEXT("q_kat3"), 20, 13, [&] { Mertebeli(20, 13, 3, TEXT("suvaq"), 3.0, true); });
	}
};
} // namespace
void QarabagQur(FQur &Q) {
	FQrb K;
	K.W = Q.W;
	K.XrAd = Q.XrAd;
	K.Evler();
	Rl.Yer = [](double, double) { return 0.0; };
	Q.W->SpawnActor<ADunya>()->SetActorLabel(TEXT("Dunya"));
}
} // namespace Hazirliq::Xr
