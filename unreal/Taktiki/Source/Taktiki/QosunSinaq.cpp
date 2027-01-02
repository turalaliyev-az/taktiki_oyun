// Texnika, aviasiya və desantın sınağı: -Sinaq=meydan -Ssenari=qarabag_0 [-Bolme=12345678]
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Canli.h"
#include "Dunya.h"
#include "Esger.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Hava.h"
#include "Framework/Application/SlateApplication.h"
#include "Menyu.h"
#include "Oyuncu.h"
#include "Partlayis.h"
#include "Planlama.h"
#include "Qosun.h"
#include "Sinaq.h"
#include "TaktikiOyun.h"
#include "Texnika.h"

/// Hər addım: əvvəlkindən neçə saniyə sonra nə edilir. Kamera hər kadrda ayrıca funksiyadan alınır
void ASinaq::Meydan(float Dt) {
	struct FAd { double T; TFunction<void()> F; };
	static TArray<FAd> A;
	static ACameraActor *K = nullptr;
	static TFunction<void()> Kam;
	static double Vx = 0;
	static int32 I = 0;
	static TWeakObjectPtr<ATexnika> Tx[4];
	static TWeakObjectPtr<AHava> Hv;
	static FVector2D Mk;
	AOyuncu *O = G->Oyuncu();
	ADunya *D = ADunya::Al(this);
	if (!O || !D || G->Hal != ATaktikiOyun::GEDIR) return;
	O->Beden = FBeden(), O->Beden.bOlmez = true;
	UWorld *W = GetWorld();
	APlayerController *Pc = W->GetFirstPlayerController();
	auto Yr = [D](const FVector2D &P, double H) { return FVector(P.X, P.Y, D->Hund(P.X, P.Y) + H) * METR; };
	auto Qoy = [](const FVector &P, const FVector &B, double Fov) {
		K->SetActorLocationAndRotation(P, (B - P).Rotation());
		K->GetCameraComponent()->SetFieldOfView(float(Fov));
	};
	if (No < 0) {
		No = 0;
		AEsger::bKor = true;
		FString Bl = TEXT("12345678");
		FParse::Value(FCommandLine::Get(), TEXT("Bolme="), Bl);
		K = W->SpawnActor<ACameraActor>();
		K->GetCameraComponent()->bConstrainAspectRatio = false;
		const FVector2D P0 = FVector2D(O->GetActorLocation()) / METR;
		Mk = Emeliyyat::EnisYeri(P0 + D->M0, 260) - D->M0;
		UE_LOG(LogTaktiki, Display, TEXT("MEYDAN: %.0f %.0f, oyunçu %.0f %.0f"), Mk.X, Mk.Y, P0.X, P0.Y);
		auto HudG = [Pc](bool b) { if (AHUD *H = Pc->GetHUD()) H->bShowHUD = b; };
		auto Serbest = [this, Pc, HudG](TFunction<void()> F) { Kam = MoveTemp(F); Pc->SetViewTarget(K); HudG(false); };
		auto Sk = [this](const TCHAR *Ad) { const FString S = FString(TEXT("my_")) + Ad; return [this, S] { Sekil(S); UE_LOG(LogTaktiki, Display, TEXT("ŞƏKİL %s"), *S); }; };
		auto Ad = [&](double T0, TFunction<void()> F) { A.Add({ T0, MoveTemp(F) }); };
		auto Var = [&Bl](TCHAR C) { int32 X; return Bl.FindChar(C, X); };
		Ad(1, [] {});
		if (Var('B')) { // binaların dağılması: kənd evi, çoxmərtəbəli, anbar
			for (const int32 Nv : { 0, 3, 2 }) {
				static Qarabag::FBinaX Ev[4];
				static bool bVar[4];
				auto Vr = [=](double Yux, double Tnt) { return [=] { // binanın damına mərmi
					if (!bVar[Nv]) return;
					const FVector2D P = FVector2D(Ev[Nv].P) - D->M0 + FVector2D(FMath::Cos(Ev[Nv].Yaw), FMath::Sin(Ev[Nv].Yaw)) * Ev[Nv].Uz * .28;
					FHitResult H;
					const FVector A = Yr(P, 60), B = Yr(P, -3);
					const FVector Q = W->LineTraceSingleByChannel(H, A, B, KANAL_GULLE) ? FVector(H.ImpactPoint) / METR : Yr(P, Yux) / METR;
					Partlayis::Partlat(W, Q + FVector(0, 0, .15), Tnt, 30, 0, nullptr);
					UE_LOG(LogTaktiki, Display, TEXT("BİNA SINAĞI %d: zədəli %d, uçan %d"), Nv, D->BinaSay(1), D->BinaSay(2));
				}; };
				Ad(.1, [=] {
					double M = 1e9;
					bVar[Nv] = false;
					ADunya::Evler_(FBox2D(D->Qb(FVector::ZeroVector) - FVector2D(550, 550), D->Qb(FVector::ZeroVector) + FVector2D(550, 550)), [&](const Qarabag::FBinaX &X) {
						const double S1 = FVector2D::Distance(FVector2D(X.P), D->Qb(FVector::ZeroVector));
						if (X.Nov == Nv && S1 < M) M = S1, Ev[Nv] = X, bVar[Nv] = true;
					});
					UE_LOG(LogTaktiki, Display, TEXT("BİNA SINAĞI %d: var %d, məsafə %.0f m, %.0fx%.0f"), Nv, bVar[Nv], M, bVar[Nv] ? Ev[Nv].Uz : 0, bVar[Nv] ? Ev[Nv].En : 0);
				});
				Ad(.1, [=] { Serbest([=] {
					if (!bVar[Nv]) return;
					const FVector2D P = FVector2D(Ev[Nv].P) - D->M0;
					const double R = Ev[Nv].Uz * (Nv == 3 ? .8 : 1.15) + 5, Bc = Ev[Nv].Yaw + .75;
					Qoy(Yr(P + FVector2D(FMath::Cos(Bc), FMath::Sin(Bc)) * R, R * .34 + 1.5), Yr(P, Nv == 3 ? 5 : 1.6), 62);
				}); });
				const FString Az = FString::Printf(TEXT("b%d_"), Nv);
				Ad(2.5, Sk(*(Az + TEXT("0"))));
				const double Tn = Nv == 3 ? 60 : Nv == 2 ? 22 : 7;
				Ad(.2, Vr(4, Tn));
				Ad(.3, Vr(4, Tn));
				Ad(.3, Vr(4, Nv == 0 ? 1 : 12));
				Ad(.35, Sk(*(Az + TEXT("1"))));
				Ad(13, Sk(*(Az + TEXT("2"))));
				Ad(.2, Vr(4, Tn));
				Ad(.3, Vr(4, Tn * (Nv ? 2 : 1)));
				Ad(.1, Vr(2, Nv ? 250 : 8));
				Ad(.25, Sk(*(Az + TEXT("3"))));
				Ad(.45, Sk(*(Az + TEXT("4"))));
				Ad(1.2, Sk(*(Az + TEXT("5"))));
				Ad(19, Sk(*(Az + TEXT("6"))));
				Ad(.1, [=] { UE_LOG(LogTaktiki, Display, TEXT("YOXLAMA bina %d uçdu: %s"), Nv, D->BinaSay(2) > 0 ? TEXT("yaxşı") : TEXT("SƏHV")); });
			}
		}
		if (Var('1') || Var('2') || Var('3') || Var('9')) {
			Ad(0, [=, this] {
				static const ETex Nv[4] = { ETex::TANK, ETex::PDM, ETex::OSA, ETex::TOP };
				for (int32 J = 0; J < 4; J++) {
					Tx[J] = ATexnika::Yarat(W, Nv[J], J < 2 ? 0 : 1, Mk + FVector2D((J - 1.5) * 9, 0), 90);
					if (Tx[J].IsValid()) Tx[J]->bSabit = true, Tx[J]->bAtes = false;
				}
			});
		}
		if (Var('1')) {
			Ad(0, [=] { Serbest([=] { Qoy(Yr(Mk + FVector2D(-17, 21), 3.2), Yr(Mk, 1.2), 62); }); });
			Ad(4, Sk(TEXT("1_sira")));
			Ad(.3, [=] { Serbest([=] { Qoy(Yr(Mk + FVector2D(17, -19), 5), Yr(Mk, 1.2), 62); }); });
			Ad(2, Sk(TEXT("1_arxa")));
			for (int32 J = 0; J < 4; J++) {
				Ad(.3, [=] { Serbest([=] { Qoy(Yr(Mk + FVector2D((J - 1.5) * 9 + 5.5, 8.5), 2.3), Yr(Mk + FVector2D((J - 1.5) * 9, 0), 1.3), 60); }); });
				Ad(1.6, Sk(*FString::Printf(TEXT("1_yaxin%d"), J)));
			}
		}
		if (Var('2')) { // sürüş, atəş
			Ad(.3, [=] {
				if (Tx[0].IsValid()) Tx[0]->Get({ Mk + FVector2D(-13, 30), Mk + FVector2D(-20, 90) });
				Serbest([=] { if (Tx[0].IsValid()) Qoy(Tx[0]->GetActorLocation() + FVector(900, 1100, 260), Tx[0]->GetActorLocation() + FVector(0, 0, 100), 62); });
			});
			Ad(4.5, Sk(TEXT("2_surus")));
			Ad(.3, [=] { Serbest([=] { if (Tx[0].IsValid()) Qoy(Tx[0]->GetActorLocation() + FVector(-700, -1300, 330), Tx[0]->GetActorLocation() + FVector(0, 0, 100), 62); }); });
			Ad(1.5, Sk(TEXT("2_surus_arxa")));
			Ad(.3, [=, this] { // oyunçu minir
				if (!Tx[0].IsValid()) return;
				O->Sn.bVar = true;
				Tx[0]->Min(O);
				Tx[0]->Dondur(0, .045);
				HudG(true);
				Kam = nullptr;
			});
			Ad(.1, [=, this] { G->bKomek = true; });
			Ad(3, Sk(TEXT("2_icinde")));
			Ad(.1, [=, this] { G->bKomek = false; });
			Ad(.2, [=] { O->Sn.Get = FVector2D(.2, 1); });
			Ad(4, Sk(TEXT("2_icinde_suret")));
			Ad(.1, [=] { O->Sn.Get = FVector2D(0, 0), O->Sn.bNisan = true; });
			Ad(4, Sk(TEXT("2_nisangah")));
			Ad(.3, [=] { O->Sn.bNisan = false, O->Sn.bAtes = true; });
			Ad(.06, Sk(TEXT("2_ates0")));
			Ad(.3, Sk(TEXT("2_ates1")));
			Ad(.1, [=] { O->Sn.bAtes = false; Serbest([=] { if (Tx[0].IsValid()) Qoy(Tx[0]->GetActorLocation() + FVector(1200, 700, 200), Tx[0]->GetActorLocation() + FVector(0, 0, 180), 62); }); });
			Ad(8, [=] { O->Sn.bAtes = true; });
			Ad(.07, Sk(TEXT("2_ates_yan")));
			Ad(.25, Sk(TEXT("2_ates_yan1")));
			Ad(.5, [=] { O->Sn.bAtes = false; if (Tx[0].IsValid()) Tx[0]->TustuAt(); });
			Ad(5, Sk(TEXT("2_tustu")));
			Ad(.2, [=] { if (Tx[0].IsValid()) Tx[0]->Dus(); });
		}
		if (Var('3')) { // zədə
			Ad(.3, [=] { Serbest([=] { if (Tx[1].IsValid()) Qoy(Tx[1]->GetActorLocation() + FVector(-1100, 1500, 330), Tx[1]->GetActorLocation() + FVector(0, 0, 200), 62); }); });
			Ad(1, [=] { for (int32 J = 0; J < 9 && Tx[1].IsValid() && Tx[1]->Sagdir(); J++) Tx[1]->Vur(700, Tx[1]->Merkez() / METR, FVector(1, 0, 0), nullptr, 1); });
			Ad(.12, Sk(TEXT("3_partlayis0")));
			Ad(.6, Sk(TEXT("3_partlayis1")));
			Ad(6, Sk(TEXT("3_yanir")));
			Ad(.2, [=] {
				ATexnika *T = ATexnika::Yarat(W, ETex::TANK, 1, Mk + FVector2D(-40, -10), 90);
				Tx[3] = T;
				if (T) T->bAtes = false;
				Serbest([=] { if (Tx[3].IsValid()) Qoy(Tx[3]->GetActorLocation() + FVector(-1500, 1500, 330), Tx[3]->GetActorLocation() + FVector(0, 0, 400), 66); });
			});
			Ad(2, [=] { for (int32 J = 0; J < 20 && Tx[3].IsValid() && Tx[3]->Sagdir(); J++) Tx[3]->Vur(700, Tx[3]->Merkez() / METR, FVector(1, 0, 0), nullptr, 0); });
			Ad(.5, Sk(TEXT("3_qulle")));
			Ad(5, Sk(TEXT("3_tank_yanir")));
		}
		if (Var('4')) { // helikopter desantı
			Ad(.3, [=, this] {
				TArray<AEsger *> L;
				for (int32 J = 0; J < 6; J++) {
					FEsgerQur Z;
					Z.Teref = 0, Z.bBot = true, Z.Silah = J % 2 ? TEXT("M4A1") : TEXT("HK416"), Z.Ad = TEXT("Desant"), Z.Model = J, Z.Sira = 60 + J;
					if (AEsger *E = AEsger::Yarat(W, G->YerTap(Mk.X - 60 + J, Mk.Y + 40), 0, Z)) L.Add(E);
				}
				AHava *H = AHava::Yarat(W, EHava::MI17, 0, Mk + FVector2D(0, 420), 60, -90);
				Hv = H;
				H->Mindir(nullptr, L);
				H->Enis({ Mk + FVector2D(0, 250), Mk + FVector2D(0, 26) });
				Serbest([=] { if (Hv.IsValid()) Qoy(Hv->GetActorLocation() + FVector(1500, -1900, 100), Hv->GetActorLocation(), 62); });
			});
			Ad(4, Sk(TEXT("4_ucus")));
			Ad(.1, [=] { Serbest([=] { if (Hv.IsValid()) Qoy(Yr(Mk + FVector2D(-24, 6), 2), Hv->GetActorLocation(), 70); }); });
			for (int32 J = 0; J < 9; J++) Ad(J ? 4 : 3, Sk(*FString::Printf(TEXT("4_enis%d"), J)));
		}
		if (Var('5')) { // paraşüt
			Ad(.3, [=, this] {
				TArray<AEsger *> L;
				for (int32 J = 0; J < 6; J++) {
					FEsgerQur Z;
					Z.Teref = 0, Z.bBot = true, Z.Silah = J % 2 ? TEXT("M4A1") : TEXT("HK416"), Z.Ad = TEXT("Desant"), Z.Model = J + 2, Z.Sira = 70 + J;
					if (AEsger *E = AEsger::Yarat(W, G->YerTap(Mk.X - 60 + J, Mk.Y + 50), 0, Z)) L.Add(E);
				}
				AHava *H = AHava::Yarat(W, EHava::MI17, 0, Mk + FVector2D(0, 700), 300, -90);
				Hv = H;
				O->Sn.bVar = false;
				H->Mindir(O, L);
				H->Atil({ Mk + FVector2D(0, 400), Mk });
				HudG(true);
				Kam = nullptr;
			});
			Ad(4, Sk(TEXT("5_kabin")));
			Ad(4, Sk(TEXT("5_kabin1")));
			Ad(0, [=] { Vx = 0; });
			Ad(5, [=] { if (Hv.IsValid() && O->Minik) Hv->OyuncuCix(); });
			Ad(1.2, Sk(TEXT("5_atildi")));
			Ad(4, Sk(TEXT("5_parasut")));
			Ad(1, [=] { Serbest([=] { Qoy(O->GetActorLocation() + FVector(1400, 1000, -300), O->GetActorLocation() + FVector(0, 0, 350), 70); }); });
			Ad(1, Sk(TEXT("5_yandan")));
			Ad(3, Sk(TEXT("5_yandan1")));
			Ad(.2, [=] { Kam = nullptr; Pc->SetViewTarget(O); HudG(true); });
			Ad(14, Sk(TEXT("5_yerde")));
		}
		if (Var('6')) { // Mi-24 zərbəsi
			Ad(.3, [=] {
				ATexnika *T = ATexnika::Yarat(W, ETex::PDM, 1, Mk + FVector2D(-30, -40), 90);
				Tx[2] = T;
				if (T) T->bSabit = true, T->bAtes = false;
				Hv = AHava::Yarat(W, EHava::MI24, 0, Mk + FVector2D(-30, 1900), 60, -90);
				Hv->Hucum(Mk + FVector2D(-30, -40), 2);
				Serbest([=] { if (Hv.IsValid()) Qoy(Hv->GetActorLocation() + Hv->GetActorRightVector() * 1500 + Hv->GetActorForwardVector() * 1100 + FVector(0, 0, 250), Hv->GetActorLocation(), 62); });
			});
			for (int32 J = 0; J < 5; J++) Ad(3.5, Sk(*FString::Printf(TEXT("6_mi24_%d"), J)));
			Ad(.1, [=] { Serbest([=] { Qoy(Yr(Mk + FVector2D(10, 10), 3), Yr(Mk + FVector2D(-30, -40), 3), 62); }); });
			for (int32 J = 0; J < 4; J++) Ad(2, Sk(*FString::Printf(TEXT("6_hedef_%d"), J)));
		}
		if (Var('7')) { // Su-25
			Ad(.3, [=] {
				Hv = AHava::Yarat(W, EHava::SU25, 0, Mk + FVector2D(0, 2600), 420, -90);
				Hv->Hucum(Mk + FVector2D(0, -150), 1);
				Serbest([=] { if (Hv.IsValid()) Qoy(Hv->GetActorLocation() + Hv->GetActorRightVector() * 1500 + Hv->GetActorForwardVector() * 1300 + FVector(0, 0, 300), Hv->GetActorLocation(), 62); });
			});
			for (int32 J = 0; J < 3; J++) Ad(2.5, Sk(*FString::Printf(TEXT("7_su25_%d"), J)));
			Ad(.1, [=] { Serbest([=] { Qoy(Yr(Mk + FVector2D(6, 4), 4), Yr(Mk + FVector2D(0, -150), 20), 75); }); });
			for (int32 J = 0; J < 8; J++) Ad(1.5, Sk(*FString::Printf(TEXT("7_bomba_%d"), J)));
		}
		if (Var('8')) { // PUA və xəritə
			Ad(.3, [=] {
				Hv = AHava::Yarat(W, EHava::PUA, 0, Mk + FVector2D(0, 900), 600, -90);
				Hv->Dovre(Mk, 700, 600);
				Serbest([=] { if (Hv.IsValid()) Qoy(Hv->GetActorLocation() + Hv->GetActorRightVector() * 900 + Hv->GetActorForwardVector() * 700 + FVector(0, 0, 250), Hv->GetActorLocation(), 62); });
			});
			Ad(4, Sk(TEXT("8_pua")));
			Ad(.3, [=] { Kam = nullptr; Pc->SetViewTarget(O); HudG(true); O->bXerite = true; });
			Ad(1.5, Sk(TEXT("8_xerite")));
			Ad(.3, [=] { O->bXerite = false; });
			Ad(.5, [=] { O->TopcuDuyme(); });
			Ad(.8, Sk(TEXT("8_destek")));
		}
		if (Var('9')) { // dayanan texnikanın hündürlüyü
			for (int32 J = 0; J < 3; J++)
				Ad(1, [=] {
					for (const ATexnika *T : ATexnika::Hami(W)) {
						const FVector P = T->GetActorLocation() / METR;
						UE_LOG(LogTaktiki, Display, TEXT("HÜNDÜRLÜK %s %d: z %.2f yer %.2f fərq %.2f toqquşma %d sürət %.1f"), *T->Ad, T->No, P.Z, D->Hund(P.X, P.Y), P.Z - D->Hund(P.X, P.Y), D->Toqqusur(P), T->V);
					}
				});
		}
		Ad(1, [this] { Bitir(); });
		Vx = 0;
		I = 0;
	}
	if (Kam) Kam();
	Vx += Dt;
	while (A.IsValidIndex(I) && Vx >= A[I].T) {
		Vx -= A[I].T;
		if (Vx > .2) Vx = 0;
		const TFunction<void()> F = A[I++].F;
		F();
		if (Kam) Kam();
	}
}

/// -Sinaq=hesab -Ssenari=qarabag_plan: bütün yerlər və üç güc üçün qərargah planının simulyasiyası (cədvəl)
void ASinaq::Hesab() {
	double Cm[3] = {};
	const int32 N = Emeliyyat::Kataloq().Num();
	for (int32 I = 0; I < N; I++) {
		FString S;
		const double T0 = FPlatformTime::Seconds();
		for (int32 Gc = 0; Gc < 3; Gc++) {
			const auto &Y = Emeliyyat::Kataloq()[I];
			const Qarabag::FYerAdi *A = Qarabag::FTorpaq::Al().Tap(Y.Yer);
			const FEmr E = Emeliyyat::Yeni((A ? A->P : FVector2D::ZeroVector) + FVector2D(Y.Dx, Y.Dz), Y.Gun, Gc);
			const Emeliyyat::FNetice X = Emeliyyat::Simulyasiya(E);
			FString Bi, Sh;
			for (int32 J = 0; J < E.Biz.Num(); J++) {
				Bi += FString::Printf(TEXT(" %s%.0f"), QuvveT(E.Biz[J].Nov).Qisa, X.BizItki[J] * 100);
				if (const FString Q = Emeliyyat::Yoxla(E, E.Biz[J]); !Q.IsEmpty()) Sh += TEXT(" SƏHV ") + Q;
			}
			for (int32 J = 0; J < E.Dus.Num(); J++)
				if (X.DusTehluke[J] > .12) Sh += FString::Printf(TEXT(" <%s%s %.0f%%, başlanğıcdan %.0f m, hədəfdən %.0f m, görür %d>"), DusmenT2(E.Dus[J].Nov).Qisa, E.Dus[J].bBelli ? TEXT("") : TEXT("(gizli)"), X.DusTehluke[J] * 100, FVector2D::Distance(E.Dus[J].P, E.Biz[0].Noqte[0]), FVector2D::Distance(E.Dus[J].P, E.H), Emeliyyat::Gorunur(E.Dus[J].P, 2, E.Biz[0].Noqte[0], 1.5));
			S += FString::Printf(TEXT("\n      güc %d: uğur %3.0f%%, itki %4.1f, texnika %.1f, düşmən %4.1f / mövqe %d, %4.0f s, xal %d |%s%s"), Gc, X.Ehtimal * 100, X.Itki, X.ItkiTex, X.DusmenItki, E.Dus.Num(), X.Vaxt, E.Xerc(), *Bi, *Sh);
			Cm[Gc] += X.Ehtimal / N;
		}
		UE_LOG(LogTaktiki, Display, TEXT("HESAB %d %s (%.1f s)%s"), I, Emeliyyat::Kataloq()[I].Ad, FPlatformTime::Seconds() - T0, *S);
	}
	UE_LOG(LogTaktiki, Display, TEXT("HESAB NƏTİCƏ: orta uğur zəif %.0f%%, orta %.0f%%, güclü %.0f%%"), Cm[0] * 100, Cm[1] * 100, Cm[2] * 100);
	Bitir();
}

/// -Sinaq=planla -Ssenari=qarabag_plan [-Yer=7]: planlama otağı əvvəldən axıra, sonra həmin planla döyüş
void ASinaq::PlanOtagi() {
	static int32 Ad = 0, Sh = 0;
	static double T0 = 0, Ev = 0;
	static FString Ilk;
	const double R = FPlatformTime::Seconds();
	auto Son = [&](double Gz) { return R - T0 > Gz; };
	auto Ireli = [&] { Ad++, T0 = R; };
	auto Yox = [&](bool b, const TCHAR *S) {
		if (!b) Sh++;
		UE_LOG(LogTaktiki, Display, TEXT("PLAN SINAĞI %s: %s"), b ? TEXT("düz") : TEXT("SƏHV"), S);
	};
	if (T0 == 0) T0 = R;
	static const bool bKs = FParse::Param(FCommandLine::Get(), TEXT("Kesf")); // kəşfiyyat əməliyyatının planı
	const FString Az = bKs ? TEXT("pk_") : TEXT("pl_");
	FString Yr = TEXT("7");
	FParse::Value(FCommandLine::Get(), TEXT("Yer="), Yr);
	auto Sican = [](const FVector2D &P, int32 Nv) { // 0 hərəkət, 1 bas, 2 burax: əsl siçan hadisələri
		static FVector2D Kh;
		FSlateApplication &A = FSlateApplication::Get();
		TSet<FKey> L;
		if (Nv != 2) L.Add(EKeys::LeftMouseButton);
		const FPointerEvent Ev_(0, FSlateApplication::CursorPointerIndex, P, Kh, L, EKeys::LeftMouseButton, 0, FModifierKeysState());
		if (Nv == 0) A.ProcessMouseMoveEvent(Ev_);
		else if (Nv == 1) A.ProcessMouseButtonDownEvent(nullptr, Ev_);
		else A.ProcessMouseButtonUpEvent(Ev_);
		Kh = P;
	};
	static FVector2D Ek;
	static FVector2D Evv;
	UTaktikiGi *Gi = GetGameInstance<UTaktikiGi>();
	switch (Ad) {
		case 0: if (Son(2.5)) Sekil(Az + TEXT("0_xerite")), Ireli(); break;
		case 1: if (Son(.5)) Planlama::Emr(TEXT("yer ") + Yr), Planlama::Emr(bKs ? TEXT("növ 1") : TEXT("növ 0")), Planlama::Emr(TEXT("yaxın 22")), Ireli(); break;
		case 2: if (Son(1)) Sekil(Az + TEXT("1_yaxin")), Ireli(); break;
		case 3: if (Son(.5)) Ev = FPlatformTime::Seconds(), Planlama::Emr(TEXT("planla")), Ireli(); break;
		case 4:
			if (Planlama::Emr(TEXT("hazır?")) == TEXT("1")) {
				Yox(true, *FString::Printf(TEXT("planlama otağı açıldı, %.1f s, uğur %s"), R - Ev, *Planlama::Emr(TEXT("uğur"))));
				Yox(Planlama::Emr(TEXT("səhv")).IsEmpty(), *(TEXT("qərargahın planı etibarlıdır ") + Planlama::Emr(TEXT("səhv"))));
				Ireli();
			} else if (Son(45)) Yox(false, TEXT("planlama otağı açılmadı")), Bitir();
			break;
		case 5: if (Son(1)) Sekil(Az + TEXT("2_plan")), Ireli(); break;
		case 6: if (Son(.5)) Planlama::Emr(TEXT("sec 1")), Planlama::Emr(TEXT("məsafə 700")), Planlama::Emr(TEXT("meyl -38")), Ireli(); break;
		case 7: if (Son(2.5)) Sekil(Az + TEXT("3_yaxin")), Ireli(); break;
		case 8: if (Son(.4)) Planlama::Emr(TEXT("sığdır")), Ireli(); break;
		case 9: // dəstənin başlanğıcını əsl siçanla sürüklə
			if (Son(2)) {
				FString A, B;
				Planlama::Emr(TEXT("ekran 0 0")).Split(TEXT(" "), &A, &B);
				Ek = FVector2D(FCString::Atod(*A), FCString::Atod(*B)), Evv = Gi->Emr.Biz[0].Noqte[0];
				Sican(Ek, 0), Sican(Ek, 1);
				Ireli();
			}
			break;
		case 10:
			if (const double U = FMath::Min((R - T0) / 1.0, 1.0); true) Sican(Ek + FVector2D(70, -30) * U, 0);
			if (Son(1.2)) Sican(Ek + FVector2D(70, -30), 2), Ireli();
			break;
		case 11:
			if (Son(3)) {
				const double M = FVector2D::Distance(Evv, Gi->Emr.Biz[0].Noqte[0]);
				Yox(M > 15 && M < 400, *FString::Printf(TEXT("sürükləmə: %.0f m, yeni uğur %s"), M, *Planlama::Emr(TEXT("uğur"))));
				Planlama::Emr(TEXT("göstər"));
				Ireli();
			}
			break;
		case 12: if (Son(4)) Sekil(Az + TEXT("4_oynat0")), Ireli(); break;
		case 13: if (Son(6)) Sekil(Az + TEXT("4_oynat1")), Ireli(); break;
		case 14: if (Son(8)) Sekil(Az + TEXT("4_oynat2")), Ireli(); break;
		case 15: if (Son(.5)) Planlama::Emr(TEXT("daxil 1")), Ireli(); break;
		case 16:
			if (Son(4)) {
				Yox(Planlama::Emr(TEXT("səhv")).IsEmpty(), *(TEXT("helikopter desantı ") + Planlama::Emr(TEXT("səhv"))));
				Sekil(Az + TEXT("5_heli"));
				Ireli();
			}
			break;
		case 17: if (Son(.5)) Ev = R, Ireli(), Planlama::Emr(TEXT("döyüş")); break;
		case 18:
			if (G && G->Hal == ATaktikiOyun::GEDIR && G->Oyuncu()) {
				if (!bSekil && T == 0) T = R;
				if (R - T > 5) {
					Yox(G->Oyuncu()->Minik != nullptr, *FString::Printf(TEXT("döyüş başladı (%.1f s), oyunçu helikopterdədir"), R - Ev - 5));
					Sekil(Az + TEXT("6_doyus"));
					Ireli();
				}
			} else if (Son(60)) Yox(false, TEXT("döyüş başlamadı")), Ad = 19;
			break;
		case 19: if (Son(1)) { UE_LOG(LogTaktiki, Display, TEXT("PLAN SINAĞI NƏTİCƏ: səhv %d"), Sh); Ad++; Bitir(); } break;
		default: break;
	}
}
