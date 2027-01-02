// Dairəvi xəritə, zərbə xəbərdarlığı və bölmələrin sınağı: -Sinaq=bolme -Ssenari=qarabag_0 [-Bolme=1234567]
#include "Bolme.h"
#include "Camera/CameraComponent.h"
#include "Dunya.h"
#include "Engine/World.h"
#include "Esger.h"
#include "GameFramework/PlayerController.h"
#include "Hava.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Menyu.h"
#include "Oyuncu.h"
#include "Qosun.h"
#include "Sinaq.h"
#include "TaktikiOyun.h"
#include "Texnika.h"
#include "Zerbe.h"

void ASinaq::Bolmeler(float Dt) {
	struct FAd { double T; TFunction<void()> F; };
	static TArray<FAd> A;
	static TFunction<void()> Hk; // hər kadrda
	static double Vx = 0, Db = 0;
	static int32 I = 0, D0 = 0, Sehv = 0;
	static TWeakObjectPtr<AActor> HdA;
	AOyuncu *O = G->Oyuncu();
	ADunya *D = ADunya::Al(this);
	AQosun *Q = AQosun::Al(this);
	ABolme *B = ABolme::Al(this);
	if (!O || !D || !Q || !B || G->Hal != ATaktikiOyun::GEDIR) {
		if (No >= 0 && G->Hal != ATaktikiOyun::GEDIR) {
			UE_LOG(LogTaktiki, Display, TEXT("BÖLMƏ SINAĞI: döyüş bitdi (%d), səhv %d"), int32(G->Hal), Sehv);
			Bitir();
		}
		return;
	}
	O->Beden = FBeden(), O->Beden.bOlmez = true;
	UWorld *W = GetWorld();
	// nişanı verilən yerə çevirir (sm)
	auto Cevir = [B](const FVector &P) {
		const FRotator R = (P - B->Kam->GetComponentLocation()).Rotation();
		B->BaxYaw = R.Yaw, B->BaxPit = R.Pitch;
	};
	auto DusmenTap = [=, this](double Min) -> AActor * { // dostlardan uzaq düşmən: əvvəl texnika
		for (ATexnika *Tx : ATexnika::Hami(W))
			if (Tx->Teref == 1 && Tx->Sagdir() && !UZerbeSistemi::YaxinDost(W, 0, Tx->GetActorLocation() / METR, Min)) return Tx;
		for (ACanli *C : ACanli::Hami(W))
			if (const AEsger *E = Cast<AEsger>(C); E && E->Teref == 1 && E->Doyuscu() && !E->bIcerde && !UZerbeSistemi::YaxinDost(W, 0, C->GetActorLocation() / METR, Min)) return C;
		return nullptr;
	};
	auto DusmenSay = [W] {
		int32 N = 0;
		for (const ACanli *C : ACanli::Hami(W))
			if (const AEsger *E = Cast<AEsger>(C)) N += E->Teref == 1 && E->Doyuscu();
		for (const ATexnika *Tx : ATexnika::Hami(W)) N += Tx->Teref == 1 && Tx->Sagdir();
		return N;
	};
	if (No < 0) {
		No = 0;
		FString Bl = TEXT("1234567");
		FParse::Value(FCommandLine::Get(), TEXT("Bolme="), Bl);
		G->bKomek = false;
		auto Sk = [this](const TCHAR *Ad) { const FString S = FString(TEXT("bl_")) + Ad; return [this, S] { Sekil(S); UE_LOG(LogTaktiki, Display, TEXT("ŞƏKİL %s"), *S); }; };
		auto Ad = [&](double T0, TFunction<void()> F) { A.Add({ T0, MoveTemp(F) }); };
		auto Var = [&Bl](TCHAR C) { int32 X; return Bl.FindChar(C, X); };
		auto Yox = [](const TCHAR *Ad, bool b) { UE_LOG(LogTaktiki, Display, TEXT("YOXLAMA %s: %s"), Ad, b ? TEXT("yaxşı") : TEXT("SƏHV")); Sehv += !b; };
		auto Kec = [=](ERol R) { return [=] {
			FString Ny;
			const bool b = B->Olar(R, &Ny);
			UE_LOG(LogTaktiki, Display, TEXT("KEÇİD %s: %d %s"), RolT(R).Ad, b, *Ny);
			Yox(RolT(R).Ad, B->Sec(R) && B->Rol == R);
			Hk = nullptr;
			D0 = DusmenSay();
		}; };
		auto Ates = [=](bool b) { return [=] { O->Sn.bAtes = b; }; };
		auto Nisan = [=](double Min) { return [=] {
			HdA = DusmenTap(Min);
			UE_LOG(LogTaktiki, Display, TEXT("HƏDƏF: %s"), HdA.IsValid() ? *HdA->GetName() : TEXT("yoxdur"));
			Hk = [=] { if (HdA.IsValid()) Cevir(HdA->GetActorLocation() + FVector(0, 0, 60)); };
		}; };
		auto Netice = [=](const TCHAR *Ad) { return [=] { UE_LOG(LogTaktiki, Display, TEXT("NƏTİCƏ %s: düşmən %d -> %d"), Ad, D0, DusmenSay()); }; };
		Ad(4, [] {});
		if (FParse::Param(FCommandLine::Get(), TEXT("Xeritesekli"))) Ad(.1, [=, this] {
			UKismetRenderingLibrary::ExportRenderTarget(W, G->GenisRt, Qovluq, TEXT("bl_genis.png"));
			UKismetRenderingLibrary::ExportRenderTarget(W, G->PlanRt, Qovluq, TEXT("bl_plan.png"));
			const FVector2D P = FVector2D(O->GetActorLocation()) / METR;
			UE_LOG(LogTaktiki, Display, TEXT("XƏRİTƏ: oyunçu %.0f %.0f, H0 %.1f"), P.X, P.Y, D->H0);
			for (int32 J = -4; J <= 4; J++) {
				FString S;
				for (int32 L = -4; L <= 4; L++) S += FString::Printf(TEXT("%7.1f"), D->Hund(L * 900, J * 900));
				UE_LOG(LogTaktiki, Display, TEXT("XƏRİTƏ %5d: %s"), J * 900, *S);
			}
		});
		if (Var('1')) { // piyada: dairəvi xəritə, xəbərdarlıq
			Ad(.1, Sk(TEXT("1_piyada")));
			Ad(.2, [=, this] { G->bKomek = true; });
			Ad(.5, Sk(TEXT("1_komek")));
			Ad(.1, [=, this] { G->bKomek = false; });
			Ad(.2, [=, this] { // zonanın içində: öz artilleriyamız yaxına vurur
				const FVector P = O->GetActorLocation() / METR;
				UZerbeSistemi::Al(W)->Elan(TEXT("Artilleriya"), 0, P + FVector(40, 20, 0), 95, 14, 6);
				UZerbeSistemi::Al(W)->Elan(TEXT("Su-25"), 0, P + FVector(-420, 200, 0), 130, 25, 3);
				D0 = 0;
				for (const AEsger *E : G->Deste) D0 += E && FVector::Dist2D(E->GetActorLocation() / METR, P + FVector(40, 20, 0)) < 95;
			});
			Ad(1, Sk(TEXT("1_zona")));
			Ad(7, [=, this] { // bu vaxta dəstə zonadan çıxmalıdır
				int32 N = 0;
				const FVector Z = UZerbeSistemi::Al(W)->Hami().Num() ? UZerbeSistemi::Al(W)->Hami()[0].P : FVector::ZeroVector;
				for (const AEsger *E : G->Deste) N += E && E->Doyuscu() && FVector::Dist2D(E->GetActorLocation() / METR, Z) < 92;
				UE_LOG(LogTaktiki, Display, TEXT("DƏSTƏ zonada: əvvəl %d, indi %d"), D0, N);
			});
			Ad(.5, Sk(TEXT("1_zona_gec")));
			Ad(14, [=, this] { O->SetActorLocation(G->YerTap(O->GetActorLocation().X / METR, O->GetActorLocation().Y / METR) + FVector(0, 0, 100)); Yox(TEXT("keçmiş zona silinir"), !UZerbeSistemi::Al(W)->Hami().ContainsByPredicate([](const FZerbe &Z) { return Z.No == 2 && Z.Ad == TEXT("Artilleriya"); })); });
			Ad(.2, [=] { const FVector P = O->GetActorLocation() / METR; UZerbeSistemi::Al(W)->Elan(TEXT("Mi-24"), 0, P + FVector(150, 60, 0), 70, 9, 4); });
			Ad(.6, Sk(TEXT("1_yaxin")));
			Ad(.1, [=] { O->TopcuP = O->GetActorLocation() + FVector(8000, 3000, 0); Q->Secilen = 0; O->TopcuT = 8; });
			Ad(.3, Sk(TEXT("1_destek")));
			Ad(.1, [=] { O->TopcuDuyme(); Yox(TEXT("yaxın atəş ikinci təsdiq istəyir"), O->bYaxinT && O->TopcuT > 0); });
			Ad(.3, Sk(TEXT("1_destek_yaxin")));
			Ad(.1, [=] { O->TopcuT = 0, O->bYaxinT = false; B->bPanel = true; });
			Ad(.4, Sk(TEXT("1_secim")));
			Ad(.1, [=] { B->bPanel = false; O->bXerite = true; });
			Ad(.6, Sk(TEXT("1_xerite")));
			Ad(.1, [=] { O->bXerite = false; });
			Ad(.2, [=, this] { // döyüşdə silah dəyişmə
				UTaktikiGi *Gi = G->GetGameInstance<UTaktikiGi>();
				Gi->SilahxanaAc(EMenyu::YOX);
			});
			Ad(1.2, Sk(TEXT("1_silahxana")));
			Ad(.1, [=, this] {
				UTaktikiGi *Gi = G->GetGameInstance<UTaktikiGi>();
				Gi->Silah = TEXT("SCAR-L");
				Gi->Ac(EMenyu::YOX);
				Yox(TEXT("silah dəyişdi"), FString(O->Silah.Ad) == TEXT("SCAR-L"));
			});
			Ad(1, Sk(TEXT("1_yeni_silah")));
		}
		auto Topcu = [&](ERol R, const TCHAR *Oz, double Min, double Uc) {
			Ad(.2, Kec(R));
			Ad(1.5, Nisan(Min));
			Ad(5, Sk(*FString::Printf(TEXT("%s_nisan"), Oz)));
			Ad(.1, [=] { UE_LOG(LogTaktiki, Display, TEXT("TUŞ %d, doldurma %.1f, dost %.0f m, nişan %.0f m"), B->Tuslanib(), B->DolT, B->DostM, B->NisanM); Yox(TEXT("lülələr hədəfə dönür"), B->Tuslanib()); });
			Ad(.1, [=] { B->bMovqe = true, B->Bat()->Dol = 0; });
			Ad(.5, Sk(*FString::Printf(TEXT("%s_movqe"), Oz)));
			Ad(.1, Ates(true));
			Ad(.35, Sk(*FString::Printf(TEXT("%s_ates0"), Oz)));
			Ad(.1, Ates(false));
			Ad(1.2, Sk(*FString::Printf(TEXT("%s_ates1"), Oz)));
			Ad(.1, [=] { Yox(TEXT("yaylım getdi"), B->Ucan.Num() > 0); });
			Ad(2, [=] { B->bMovqe = false; Db = B->Ucan.Num() ? B->Ucan[0].T : 0; UE_LOG(LogTaktiki, Display, TEXT("UÇUŞ %.1f s"), Db); });
			Ad(FMath::Max(Uc - 4, 1.0), Sk(*FString::Printf(TEXT("%s_ucus"), Oz)));
			for (int32 J = 0; J < 4; J++) Ad(1.5, Sk(*FString::Printf(TEXT("%s_dusme%d"), Oz, J)));
			Ad(3, Netice(Oz));
		};
		auto Bt = [=](ETop T) { return [=] { B->BatSec(int32(T)); }; };
		if (Var('2')) {
			Topcu(ERol::TOPCU, TEXT("2"), 120, 12);
			for (const ETop Tn : { ETop::MINA, ETop::D30, ETop::S1, ETop::S3 }) { // hər sistem: mövqe və atəş
				const FString Az = FString::Printf(TEXT("2_%s"), TopNov(Tn).Qisa).Replace(TEXT("-"), TEXT(""));
				Ad(.3, Bt(Tn));
				Ad(.1, [=] { B->bMovqe = true; });
				Ad(5.5, Sk(*(Az + TEXT("_movqe"))));
				Ad(.1, [=] { UE_LOG(LogTaktiki, Display, TEXT("HƏLL %s: var %d, doldurma %d, bucaq %.0f, uçuş %.1f, tuş %d"), B->Bat()->N().Qisa, B->Hell.bVar, B->Hell.Dol + 1, FMath::RadiansToDegrees(B->Hell.Buc), B->Hell.T, B->Tuslanib()); });
				Ad(.1, Ates(true));
				Ad(.5, Sk(*(Az + TEXT("_ates"))));
				Ad(.1, Ates(false));
			}
			Ad(.1, [=] { B->bMovqe = false; });
		}
		if (Var('3')) {
			Topcu(ERol::RSZO, TEXT("3"), 200, 14);
			for (const ETop Tn : { ETop::TOS, ETop::SMERC }) {
				const FString Az = FString::Printf(TEXT("3_%s"), Tn == ETop::TOS ? TEXT("tos") : TEXT("smerc"));
				Ad(.3, Bt(Tn));
				Ad(.1, [=] { B->bMovqe = true; });
				Ad(7, Sk(*(Az + TEXT("_movqe"))));
				Ad(.1, [=] { B->Sc = 1; UE_LOG(LogTaktiki, Display, TEXT("HƏLL %s: var %d, doldurma %d, bucaq %.0f, uçuş %.1f, tuş %d"), B->Bat()->N().Qisa, B->Hell.bVar, B->Hell.Dol + 1, FMath::RadiansToDegrees(B->Hell.Buc), B->Hell.T, B->Tuslanib()); });
				Ad(.1, Ates(true));
				Ad(1.2, Sk(*(Az + TEXT("_ates"))));
				Ad(.1, [=] { O->Sn.bAtes = false; B->bMovqe = false; });
				for (int32 J = 0; J < 6; J++) Ad(2.5, Sk(*FString::Printf(TEXT("%s_dusme%d"), *Az, J)));
			}
		}
		if (Var('9')) { // düzəliş, mərmi kamerası, eyni anda düşmə, yerdəyişmə
			static int32 Tp0 = 0;
			static double Sh0 = 0;
			Ad(.2, Kec(ERol::TOPCU));
			Ad(.3, Bt(ETop::S3));
			Ad(.1, [=, this] { // hədəfin yaxınlığında kimsə olmayan yer
				const FVector2D P = Q->Yerli(Q->Emr().H) - FVector2D(FMath::Cos(FMath::DegreesToRadians(Q->Emr().Yon)), FMath::Sin(FMath::DegreesToRadians(Q->Emr().Yon))) * 60;
				Hk = [=] { Cevir(FVector(P.X, P.Y, D->Hund(P.X, P.Y)) * METR); };
			});
			Ad(5, [=] { B->Bat()->Iz = B->Bat()->Dol = 0; FString N; const double T = B->Art()->Atis(B->Bi, FVector2D(B->NisanP) / METR, 1, AArtilleriya::FUQAS, AArtilleriya::SINAQ, O, &N); UE_LOG(LogTaktiki, Display, TEXT("SINAQ MƏRMİSİ: %.1f s %s"), T, *N); Yox(TEXT("sınaq mərmisi"), T > 0); Sh0 = B->Bat()->Xt.Size(); B->bMerKam = true; });
			for (int32 J = 0; J < 5; J++) Ad(J ? 2.2 : .8, Sk(*FString::Printf(TEXT("9_kamera%d"), J)));
			Ad(13, [=] { UE_LOG(LogTaktiki, Display, TEXT("DÜZƏLİŞ: %d, səhv %.0f -> %.0f m"), B->Bat()->Duz, Sh0, B->Bat()->Xt.Size()); Yox(TEXT("düzəliş verildi"), B->Bat()->Duz > 0 && B->Bat()->Xt.Size() < FMath::Max(Sh0 * .6, 12.0)); B->bMerKam = false; });
			Ad(.1, Sk(TEXT("9_duzelis")));
			Ad(3, [=] { B->Bat()->Dol = 0; FString N; const double T = B->Art()->Atis(B->Bi, FVector2D(B->NisanP) / METR, 6, AArtilleriya::FUQAS, AArtilleriya::ANI, O, &N); UE_LOG(LogTaktiki, Display, TEXT("EYNİ ANDA: %.1f s %s"), T, *N); Yox(TEXT("eyni anda düşmə"), T > 0); });
			for (int32 J = 0; J < 9; J++) Ad(3.5, Sk(*FString::Printf(TEXT("9_ani%d"), J)));
			Ad(.1, [=] { B->bMovqe = true; Yox(TEXT("özüyeriyən köçür"), B->Art()->YerDeyis(B->Bi)); });
			for (int32 J = 0; J < 4; J++) Ad(5, Sk(*FString::Printf(TEXT("9_s3_yol%d"), J)));
			Ad(.1, Bt(ETop::D30));
			Ad(.3, [=] { Yox(TEXT("qoşqulu köçür"), B->Art()->YerDeyis(B->Bi)); });
			for (int32 J = 0; J < 8; J++) Ad(5, Sk(*FString::Printf(TEXT("9_d30_yol%d"), J)));
			Ad(50, [=, this] {
				const auto &Z = B->Art()->Bat[int32(ETop::S3)], &Y = B->Art()->Bat[int32(ETop::D30)];
				UE_LOG(LogTaktiki, Display, TEXT("KÖÇMƏ: 2S3 %s mövqe %d, D-30 %s mövqe %d"), *B->Art()->HalYaz(Z), Z.Mi, *B->Art()->HalYaz(Y), Y.Mi);
				Yox(TEXT("yeni mövqedə hazırdır"), Z.Hal == AArtilleriya::HAZIR && Y.Hal == AArtilleriya::HAZIR && Z.Mi == 1 && Y.Mi == 1);
				Tp0 = B->Art()->TapBitdi;
				Sekil(TEXT("bl_9_yeni_movqe"));
			});
		}
		if (Var('4')) { // Mi-24
			Ad(.2, Kec(ERol::MI24));
			Ad(.5, Nisan(60));
			Ad(.1, [=] { O->Sn.Get = FVector2D(0, 1); });
			Ad(3, Sk(TEXT("4_ucus")));
			Ad(5, Sk(TEXT("4_yaxinlasir"))); // idarə olunan raket uzaqdan atılır: yaxında 30 mm toplar var
			Ad(.1, [=] { O->Sn.Get = FVector2D(0, 0); O->Sn.bNisan = true; B->Sc = 2; });
			Ad(1.5, Sk(TEXT("4_nisangah")));
			Ad(.1, Ates(true));
			Ad(.6, Sk(TEXT("4_raket")));
			Ad(.1, Ates(false));
			Ad(4, Sk(TEXT("4_raket1")));
			Ad(4, [=] { Netice(TEXT("Mi-24 idarə olunan raket"))(); O->Sn.bNisan = false; B->Sc = 1; });
			Ad(.5, Nisan(60));
			Ad(3, Ates(true));
			Ad(.5, Sk(TEXT("4_s8")));
			Ad(1.5, [=] { O->Sn.bAtes = false; });
			Ad(1, [=] { B->Sc = 0; O->Sn.bAtes = true; });
			Ad(.5, Sk(TEXT("4_top")));
			Ad(3, [=] { O->Sn.bAtes = false; Netice(TEXT("Mi-24 cəmi"))(); });
			Ad(.1, [=] { if (AHava *H = B->Gemi()) UE_LOG(LogTaktiki, Display, TEXT("Mi-24 can %.2f, hündürlük %.0f, sursat %d/%d/%d"), H->Can, H->YerdenHund(), B->Sursat[0].Say, B->Sursat[1].Say, B->Sursat[2].Say); });
		}
		if (Var('5')) { // Su-25
			Ad(.2, Kec(ERol::SU25));
			Ad(.5, Nisan(200));
			Ad(.1, [=] { B->Sc = 2; });
			Ad(3, Sk(TEXT("5_ucus")));
			for (int32 J = 0; J < 5; J++) Ad(3, Sk(*FString::Printf(TEXT("5_dalis%d"), J)));
			Ad(0, [=] { Hk = [=] { // bombanın düşəcəyi yer hədəfin üstünə gələndə atılır
				if (!HdA.IsValid() || !B->Gemi()) return;
				FVector P; double Sn;
				const FVector H = HdA->GetActorLocation();
				Cevir(H + FVector(0, 0, 60));
				if (B->Gemi()->BombaYeri(P, Sn) && FVector::Dist2D(P, H) < 4500 && B->Sursat[2].Say > 2) {
					O->Sn.bAtes = true;
					UE_LOG(LogTaktiki, Display, TEXT("BOMBA atılır: xəta %.0f m, %.1f s"), FVector::Dist2D(P, H) / METR, Sn);
				} else {
					O->Sn.bAtes = false;
				}
			}; });
			for (int32 J = 0; J < 8; J++) Ad(2, Sk(*FString::Printf(TEXT("5_bomba%d"), J)));
			Ad(.1, [=] { O->Sn.bAtes = false; Hk = nullptr; B->BaxPit = 12; if (AHava *H = B->Gemi()) UE_LOG(LogTaktiki, Display, TEXT("Su-25 can %.2f, hündürlük %.0f, sürət %.0f, bomba %d"), H->Can, H->YerdenHund(), H->V.Size() * 3.6, B->Sursat[2].Say); });
			Ad(6, Netice(TEXT("Su-25")));
			Ad(4, Sk(TEXT("5_donus")));
			Ad(.1, [=] { if (const AHava *H = B->Gemi()) Yox(TEXT("Su-25 havadadır"), H->Sagdir() && H->YerdenHund() > 40); });
		}
		if (Var('6')) { // PUA
			Ad(.2, Kec(ERol::PUA));
			Ad(1, Nisan(40));
			Ad(.1, [=] { B->Boyutme = 8; });
			Ad(2, Sk(TEXT("6_pua")));
			Ad(.1, Ates(true));
			Ad(.3, Ates(false));
			for (int32 J = 0; J < 6; J++) Ad(2, Sk(*FString::Printf(TEXT("6_bomba%d"), J)));
			Ad(2, Netice(TEXT("PUA")));
		}
		if (Var('7')) { // geri qayıdış, dəstənin vəziyyəti
			Ad(.2, [=, this] {
				int32 N = 0;
				for (const AEsger *E : G->Deste) N += E && E->Doyuscu();
				UE_LOG(LogTaktiki, Display, TEXT("DƏSTƏ: %d döyüşçü, vaxt %.0f"), N, G->Vaxt);
				if (B->Aktiv()) Kec(ERol::KOMANDIR)();
			});
			Ad(1.5, Sk(TEXT("7_qayidis")));
			Ad(.1, [=] { Yox(TEXT("komandir yerdədir"), !O->Minik && O->Sagdir() && W->GetFirstPlayerController()->GetViewTarget() == O); });
		}
		if (Var('8')) { // bütün döyüş artilleriyadan (-Rol=3: PUA-dan və s.): dəstə özü irəliləyib yeri tutmalıdır
			int32 R = 1;
			FParse::Value(FCommandLine::Get(), TEXT("Rol="), R);
			AEsger::bKor = false; // əsl döyüş: hamı görür və atışır
			Ad(.2, Kec(ERol(R)));
			Ad(1, [=, this] { Hk = [=, this] {
				static double At = 0, Yz = 0;
				if ((Yz -= W->GetDeltaSeconds()) < 0) {
					Yz = 30;
					int32 N = 0;
					for (const AEsger *E : G->Deste) N += E && E->Doyuscu();
					UE_LOG(LogTaktiki, Display, TEXT("DƏSTƏ özü: vaxt %.0f, %d döyüşçü, düşmən %d, mərhələ %d, rol %s"), G->Vaxt, N, DusmenSay(), G->Merhele, RolT(B->Rol).Ad);
					FString L;
					for (const ACanli *C : ACanli::Hami(W))
						if (const AEsger *E = Cast<AEsger>(C); E && E->Doyuscu() && !E->bIcerde) L += FString::Printf(TEXT(" %s[%.0f %.0f h%d f%d%s]"), E->Teref ? TEXT("D") : TEXT("B"), E->GetActorLocation().X / METR, E->GetActorLocation().Y / METR, int32(E->Hal()), int32(E->Faza()), E->Gorur() ? TEXT(" görür") : TEXT(""));
					if (DusmenSay() < 9) UE_LOG(LogTaktiki, Display, TEXT("KİM HARADA:%s"), *L);
				}
				At -= W->GetDeltaSeconds();
				O->Sn.bAtes = false;
				if (!B->Artilleriya() && B->Rol != ERol::PUA) return;
				if (HdA.IsValid()) Cevir(HdA->GetActorLocation() + FVector(0, 0, 60));
				if (At < 0) At = 9, HdA = DusmenTap(B->Rol == ERol::RSZO ? 200 : 110);
				else if (At < 3 && HdA.IsValid()) O->Sn.bAtes = true;
			}; });
			Ad(1000, [] {});
		}
		Ad(1, [this] { UE_LOG(LogTaktiki, Display, TEXT("BÖLMƏ SINAĞI: bitdi, səhv %d"), Sehv); Bitir(); });
	}
	if (Hk) Hk();
	static double Tl = 0;
	if (AHava *H = B->Gemi(); H && (Tl -= Dt) < 0 && H->RaketT > 0 && H->RaketM < 1100 && B->Tele > 0) Tl = 3, B->Tele--, H->Tele(); // pilot tələ buraxır
	Vx += Dt;
	while (A.IsValidIndex(I) && Vx >= A[I].T) {
		Vx -= A[I].T;
		if (Vx > .2) Vx = 0;
		const TFunction<void()> F = A[I++].F;
		F();
	}
}
