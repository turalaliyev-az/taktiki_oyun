// Kəşfiyyat dəstəsinin sızmasının sınağı: -Sinaq=sizma -Ssenari=qarabag_kesf_0
#include "Artilleriya.h"
#include "Dunya.h"
#include "Esger.h"
#include "GameFramework/PlayerController.h"
#include "Hava.h"
#include "Muhit.h"
#include "Obyekt.h"
#include "Oyuncu.h"
#include "Qosun.h"
#include "Sinaq.h"
#include "Sizma.h"
#include "TaktikiOyun.h"
#include "Texnika.h"

/// Növbə ilə: F doğru qaytarana və ya vaxt bitənə qədər gözləyir
void ASinaq::SizmaYoxla(float Dt) {
	struct FAd { const TCHAR *Ad; double Mx; TFunction<bool(double)> F; };
	static TArray<FAd> A;
	static int32 I = 0, Sehv = 0;
	static double At = 0;
	static TWeakObjectPtr<AEsger> Dn;
	static bool bSk = false;
	AOyuncu *O = G->Oyuncu();
	ADunya *D = ADunya::Al(this);
	ASizma *S = G->Sizma;
	if (static bool bYer = FParse::Param(FCommandLine::Get(), TEXT("Yerler")); bYer) { // bütün kəndlərdə yerləşdirmə: yalnız hesab
		for (int32 N = 0; N < Emeliyyat::Kataloq().Num(); N++) {
			const double T0 = FPlatformTime::Seconds();
			const FEmr E = Emeliyyat::Yeni(N, true);
			UE_LOG(LogTaktiki, Display, TEXT("SIZMA YERİ %d %s: %.1f s, düşmən %d"), N, *E.Ad, FPlatformTime::Seconds() - T0, E.Dus.Num());
		}
		bYer = false;
		return FPlatformMisc::RequestExit(false);
	}
	if (!O || !D || (G->Hal == ATaktikiOyun::GEDIR && !S)) return;
	O->Beden = FBeden(), O->Beden.bOlmez = true;
	UWorld *W = GetWorld();
	auto Yr = [D](const FVector2D &P, double H) { return FVector(P.X, P.Y, D->Hund(P.X, P.Y) + H) * METR; };
	auto Kec = [O, Yr](const FVector2D &P) { O->SetActorLocation(Yr(P, 1.0), false, nullptr, ETeleportType::TeleportPhysics); };
	auto Bx = [O](const FVector &P) { const FRotator R = (P - O->Goz()).Rotation(); O->Bax(R.Yaw, FMath::DegreesToRadians(R.Pitch)); };
	auto Yer = [](const AActor *X) { return FVector2D(X->GetActorLocation()) / METR; };
	auto Yox = [](const TCHAR *Ad, bool b) { Sehv += !b; UE_LOG(LogTaktiki, Display, TEXT("YOXLAMA %s: %s"), Ad, b ? TEXT("yaxşı") : TEXT("SƏHV")); };
	if (No < 0) {
		No = 0;
		AEsger::bKor = true;
		const FEmr &E = G->Qosun->Emr();
		const FVector2D Mus = E.Mus - E.Mk, Cx = E.Cix - E.Mk;
		auto Ad = [&](const TCHAR *Nm, double Mx, TFunction<bool(double)> F) { A.Add({ Nm, Mx, MoveTemp(F) }); };
		auto Sk = [this, Ad](const TCHAR *Nm, double Gz = .6) { Ad(TEXT(""), 30, [this, Nm, Gz](double X) { if (X > Gz && !bSk) bSk = true, Sekil(Nm); return X > Gz + .5; }); };
		// görünən yer axtarır: qurğudan M0..M1 m aralı
		auto GorYer = [=](const ATexnika *X, double M0, double M1, FVector2D &Cix) {
			for (int32 K = FMath::RandHelper(60), K1 = K + 240; K < K1; K++) {
				const double B = K * 37 * PI / 180, M = FMath::Lerp(M0, M1, (K % 12) / 11.0);
				const FVector2D P = Yer(X) + FVector2D(FMath::Cos(B), FMath::Sin(B)) * M;
				if (W->OverlapAnyTestByChannel(Yr(P, 1.2), FQuat::Identity, KANAL_BAXIS, FCollisionShape::MakeSphere(70)) || !ATexnika::Gorunur(W, Yr(P, 1.0), X->Merkez(), O, X)) continue;
				Cix = P;
				return true;
			}
			return false;
		};
		Ad(TEXT("qurulma"), 6, [=, this](double X) {
			if (X < 4) return false;
			int32 Ds = 0, Ss = 0;
			for (const AEsger *Q : G->Deste) Ds++, Ss += Q->Silah.bSusqun;
			UE_LOG(LogTaktiki, Display, TEXT("SIZMA SINAĞI: dəstə %d, səssiz %d, qurğu %d, düşmən %d, başlanğıcdan kəndə %.0f m"), Ds, Ss, S->Nis.Num(), G->Dusmen, FVector2D::Distance(Yer(O), E.H - E.Mk));
			Yox(TEXT("dəstə və qurğular"), Ds == 3 && Ss >= 2 && S->Nis.Num() == 3 && !AEsger::bAtesIcaze && S->Sev == ASizma::SAKIT);
			return true;
		});
		Sk(TEXT("sz_0_bas"));
		Ad(TEXT("xəritə"), 3, [=, this](double X) { O->bXerite = true; return X > .8; });
		Sk(TEXT("sz_0_xerite"));
		Ad(TEXT("müşahidə nöqtəsi"), 8, [=, this](double X) {
			O->bXerite = false;
			if (X <= 0) Kec(Mus);
			O->Sn.Durus = 1;
			return G->Merhele == 1;
		});
		for (int32 N = 0; N < 3; N++) { // hər qurğu: əvvəl müşahidə nöqtəsindən, görünmürsə açıq yerdən
			Ad(TEXT("durbinlə nişanlama"), 14, [=, this](double X) {
				const auto &Z = S->Nis[N];
				if (!Z.T.IsValid()) return true;
				if (X <= 0) {
					FVector2D P = Mus;
					if (!ATexnika::Gorunur(W, Yr(Mus, 1.1), Z.T->Merkez(), O, Z.T.Get()) && GorYer(Z.T.Get(), 120, 330, P)) UE_LOG(LogTaktiki, Display, TEXT("SIZMA SINAĞI: %s müşahidə nöqtəsindən görünmür"), *Z.Ad);
					Kec(P);
					O->DurbinQoy(true);
				}
				if (static double Yn = 0; X <= 0) Yn = 2.5;
				else if (X > Yn) { // ağaclar və evlər yüklənəndən sonra yer pisdirsə, başqasına keçir (oyunçu da belə edərdi)
					Yn = X + 2.5;
					FVector2D P;
					if (!Z.bNis && Z.K <= 0 && GorYer(Z.T.Get(), 110, 330, P)) Kec(P);
				}
				if (X < 1.2) Bx(Z.T->Merkez() + FVector(0, 0, 900));
				else Bx(Z.T->Merkez());
				if (X > 1.9 && !bSk) bSk = true, Sekil(FString::Printf(TEXT("sz_1_durbin%d"), N));
				if (static double Jr = 0; X <= 0 || X - Jr > 3) {
					Jr = X;
					const auto *Pk = W->GetFirstPlayerController()->PlayerCameraManager.Get();
					const FVector V = Z.T->Merkez() - Pk->GetCameraLocation();
					UE_LOG(LogTaktiki, Display, TEXT("SIZMA SINAĞI: %s %.0f m, bucaq %.2f, baxış %.1f, görünür %d, ölçü %.2f"), *Z.Ad, V.Size() / METR, FMath::RadiansToDegrees(FMath::Acos(FVector::DotProduct(V.GetSafeNormal(), Pk->GetCameraRotation().Vector()))), Pk->GetFOVAngle(), ATexnika::Gorunur(W, Pk->GetCameraLocation(), Z.T->Merkez(), O, Z.T.Get()), Z.K);
				}
				return Z.bNis && X > 3;
			});
		}
		Ad(TEXT("üç qurğu nişanlandı"), 3, [=, this](double X) { O->DurbinQoy(false); return G->Merhele == 2; });
		Sk(TEXT("sz_1_nisanli"), 1);
		// görünmə: tək qarovulun qabağına çıxırıq, radio, susdurma
		Ad(TEXT("radio ilə xəbər"), 25, [=, this](double X) {
			if (X <= 0) {
				double M = -1;
				for (ACanli *C : ACanli::Hami(W)) { // ən təkdə duran düşmən
					AEsger *Q = Cast<AEsger>(C);
					if (!Q || Q->Teref != 1 || !Q->Doyuscu()) continue;
					double Yx = 1e9;
					for (const ACanli *C2 : ACanli::Hami(W)) if (C2 != C && C2->Teref == 1) Yx = FMath::Min(Yx, double(FVector::Dist2D(C2->GetActorLocation(), C->GetActorLocation())));
					if (Yx > M) M = Yx, Dn = Q;
				}
				if (!Dn.IsValid()) return true;
				const FVector2D P = Yer(Dn.Get()) + FVector2D(Dn->GetActorForwardVector()) * 9;
				Kec(P);
				AEsger::bKor = false;
				UE_LOG(LogTaktiki, Display, TEXT("SIZMA SINAĞI: qarovulun qabağında, ən yaxın yoldaşı %.0f m"), M / METR);
			}
			O->Sn.Durus = 0;
			if (Dn.IsValid()) Bx(Dn->Merkez());
			if (S->Gor > .35 && !bSk) bSk = true, Sekil(TEXT("sz_2_gorur"));
			return S->Sev == ASizma::RADIO;
		});
		Sk(TEXT("sz_2_radio"), .4);
		Ad(TEXT("susduruldu, xəbər getmədi"), 5, [=, this](double X) {
			for (ACanli *C : ACanli::Hami(W))
				if (AEsger *Q = Cast<AEsger>(C); Q && Q->Teref == 1 && Q->Doyuscu() && Q->Hal() == AEsger::DOYUS) Q->Beden.Qan = .5, Q->Yixil(FVector(0, 0, 10), 0, Q->Merkez() / METR);
			AEsger::bKor = X > .3;
			return X > .6 && S->Sev < ASizma::RADIO && !S->HeySay && G->bElave;
		});
		Sk(TEXT("sz_2_susdu"), 1);
		// dəstənin eyni anda atəşi: komandir atanda hərə öz hədəfinə
		Ad(TEXT("dəstə eyni anda atdı"), 22, [=, this](double X) {
			static FVector2D HdY;
			static int32 Ev = 0;
			static double Atd = -1;
			auto Say = [=] { int32 N = 0; for (const ACanli *C : ACanli::Hami(W)) if (const AEsger *Q = Cast<AEsger>(C); Q && Q->Teref == 1 && Q->Doyuscu()) N++; return N; };
			if (X <= 0) { // iki-üç nəfərlik növbə, yaxınında başqası olmayan
				Atd = -1;
				double M = -1e9;
				const AEsger *EnQ = nullptr;
				for (const ACanli *C : ACanli::Hami(W)) {
					const AEsger *Q = Cast<AEsger>(C);
					if (!Q || Q->Teref != 1 || !Q->Doyuscu()) continue;
					double B = 0;
					for (const ACanli *C2 : ACanli::Hami(W)) if (C2 != C && C2->Teref == 1) { const double Ms = FVector::Dist2D(C2->GetActorLocation(), C->GetActorLocation()) / METR; B += Ms < 14 ? 3 : Ms < 60 ? -1 : 0; }
					if (B > M) M = B, EnQ = Q;
				}
				if (!EnQ) return true;
				HdY = Yer(EnQ);
				Ev = Say();
				for (int32 J = 0; J < 200; J++) { // 32 m aralı, arada maneə olmayan yer
					const FVector2D P = HdY + FVector2D(FMath::Cos(J * .7), FMath::Sin(J * .7)) * (30 + J % 7);
					FHitResult H;
					if (W->OverlapAnyTestByChannel(Yr(P, 1.2), FQuat::Identity, KANAL_BAXIS, FCollisionShape::MakeSphere(90)) || W->LineTraceSingleByChannel(H, Yr(P, 1.5), EnQ->Merkez(), KANAL_BAXIS)) continue;
					Kec(P);
					int32 K = 0;
					for (AEsger *Q : G->Deste) Q->SetActorLocation(Yr(P + FVector2D(1.8 * K - 1.8, K + 1), 1), false, nullptr, ETeleportType::TeleportPhysics), K++;
					break;
				}
				AEsger::bKor = false;
			}
			O->Sn.Durus = 1;
			const AEsger *Nq = nullptr;
			for (const ACanli *C : ACanli::Hami(W)) if (const AEsger *Q = Cast<AEsger>(C); Q && Q->Teref == 1 && Q->Doyuscu() && FVector2D::Distance(Yer(Q), HdY) < 16) Nq = Q;
			if (Nq) Bx(Nq->Goz());
			O->Sn.bNisan = true;
			if (Atd < 0 && X > 2 && (S->Nisanda >= 2 || X > 9)) {
				Atd = X;
				UE_LOG(LogTaktiki, Display, TEXT("SIZMA SINAĞI: nişanda %d, mərhələ %d, atəş"), S->Nisanda, int32(S->Sev));
			}
			if (Atd > 0 && !bSk) bSk = true, Sekil(TEXT("sz_2_birlikde"));
			O->Sn.bAtes = Atd > 0 && X - Atd < 1.5 && FMath::Fmod(X, .4) < .1;
			if (Atd < 0 || X - Atd < 4) return false;
			O->Sn.bAtes = O->Sn.bNisan = false;
			AEsger::bKor = true;
			UE_LOG(LogTaktiki, Display, TEXT("SIZMA SINAĞI: birlikdə atəş, düşmən %d -> %d"), Ev, Say());
			const bool bOk = Ev - Say() >= 2;
			for (ACanli *C : ACanli::Hami(W)) // qalan şahidlər də susur ki, sonrakı yoxlamalar eyni yerdən başlasın
				if (AEsger *Q = Cast<AEsger>(C); Q && Q->Teref == 1 && Q->Doyuscu() && Q->Hal() == AEsger::DOYUS) Q->Beden.Qan = .5, Q->Yixil(FVector(0, 0, 10), 0, Q->Merkez() / METR);
			return bOk;
		});
		// yük: birinci qurğu
		auto Yuk = [=, this](int32 N) {
			Ad(TEXT("yük qoyuldu"), 9, [=, this](double X) {
				ATexnika *Z = S->Nis[N].T.Get();
				if (!Z) return true;
				const FVector2D Yn = FVector2D(Z->GetActorRightVector());
				if (X <= 0) Kec(Yer(Z) + Yn * (Z->N().En + 1.1));
				Bx(Z->GetActorLocation() + FVector(0, 0, 90));
				if (X > .6 && !O->Qoyulan()) O->YukQoy();
				return O->Qoyulan() > 0 && X > 2;
			});
			Sk(*FString::Printf(TEXT("sz_3_yuk%d"), 0), .2);
			Ad(TEXT("yük qurğunu dağıtdı"), 8, [=, this](double X) {
				ATexnika *Z = S->Nis[N].T.Get();
				if (X <= 0 && Z) { FVector2D P; if (GorYer(Z, 38, 60, P)) Kec(P); }
				if (Z) Bx(Z->Merkez());
				if (X > 1.2 && O->Qoyulan()) O->YukPartlat();
				if (X > 1.6 && !bSk) bSk = true, Sekil(TEXT("sz_3_partladi"));
				return S->Nis[N].bVur && X > 2.2;
			});
		};
		Yuk(0);
		Ad(TEXT("həyəcan qalxdı, ulduz qaldı"), 5, [=, this](double X) { return S->Heyecan() && S->HeySay == 1 && G->bElave; });
		Ad(TEXT("axtarış dəstəsi"), 25, [=, this](double X) { static int32 N0 = 0; if (X <= 0) N0 = G->DusmenSay; return G->DusmenSay >= N0 + 4 || X > 24; });
		Sk(TEXT("sz_4_heyecan"), 6);
		// artilleriya: nişanlanmış hədəfə sınaqsız atəş
		Ad(TEXT("artilleriya nişanlanan hədəfi vurdu"), 110, [=, this](double X) {
			static double Cg = -99;
			ATexnika *Z = S->Nis[1].T.Get();
			if (X <= 0) { Cg = -99; FVector2D P; if (Z && GorYer(Z, 190, 320, P)) Kec(P); O->DurbinQoy(true); }
			if (Z) Bx(Z->Merkez());
			if (X - Cg > 32 && Z && !S->Nis[1].bVur && X > 1) {
				Cg = X;
				AQosun *Q = G->Qosun;
				Q->Secilen = Q->Say(AQosun::D_TOPCU) > 0 ? AQosun::D_TOPCU : AQosun::D_MINA;
				UE_LOG(LogTaktiki, Display, TEXT("SIZMA SINAĞI: atəş çağırılır, %s, qəbul %d"), AQosun::DestekAd(Q->Secilen), Q->Cagir(O, Z->GetActorLocation()));
				bSk = false;
			}
			if (X - Cg > 16.5 && !bSk) bSk = true, Sekil(TEXT("sz_5_top"));
			return S->Nis[1].bVur;
		});
		Ad(TEXT(""), 2, [=, this](double X) { O->DurbinQoy(false); return X > .5; });
		Yuk(2);
		Ad(TEXT("sənədlər götürüldü"), 6, [=, this](double X) {
			if (X <= 0) Kec(Yer(G->Sened) + FVector2D(1.2, 0));
			Bx(G->Sened->GetActorLocation() + FVector(0, 0, 20));
			if (X > 1 && !bSk) bSk = true, Sekil(TEXT("sz_6_sened"));
			if (X > 1.8 && !G->Sened->bGoturuldu) G->Sened->Et(O);
			return G->Merhele == 3;
		});
		Ad(TEXT("helikopter endi"), 130, [=, this](double X) {
			const FVector2D P = Cx + (E.H - E.Mk - Cx).GetSafeNormal() * 34;
			if (X <= 0) {
				Kec(P);
				for (AEsger *Q : G->Deste) Q->SetActorLocation(Yr(P + FVector2D(2, 2), 1), false, nullptr, ETeleportType::TeleportPhysics);
			}
			const AHava *H = S->Helikopter();
			if (H) Bx(H->GetActorLocation());
			if (H && !bSk && FVector::Dist(H->GetActorLocation(), O->GetActorLocation()) < 120 * METR) bSk = true, Sekil(TEXT("sz_7_gelir"));
			return H && H->bYerde;
		});
		Sk(TEXT("sz_7_yerde"), 1.5);
		Ad(TEXT("dəstə mindi, qələbə"), 12, [=, this](double X) { if (X <= 0) Kec(Cx + (E.H - E.Mk - Cx).GetSafeNormal() * 11); return G->Hal == ATaktikiOyun::QELEBE; });
		Sk(TEXT("sz_8_netice"), 1);
		I = 0, At = 0;
	}
	At += Dt;
	if (!A.IsValidIndex(I)) return;
	const FAd &X = A[I];
	static bool bBas = true;
	const bool b = X.F(bBas ? 0 : At);
	if (bBas) At = 0, bBas = false;
	if (!b && At < X.Mx) return;
	if (*X.Ad && FCString::Strcmp(X.Ad, TEXT("qurulma"))) Yox(X.Ad, b);
	I++, At = 0, bSk = false, bBas = true;
	if (I >= A.Num()) {
		UE_LOG(LogTaktiki, Display, TEXT("SIZMA SINAĞI: bitdi, səhv %d, hal %d, ulduz %d"), Sehv, int32(G->Hal), G->Ulduz);
		Bitir();
	}
}
