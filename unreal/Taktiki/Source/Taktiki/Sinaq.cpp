#include "Sinaq.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "RenderTimer.h"
#include "DynamicRHI.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Esger.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMeshSocket.h"
#include "GameFramework/HUD.h"
#include "Gulle.h"
#include "HAL/PlatformMisc.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Dron.h"
#include "Effekt.h"
#include "Menyu.h"
#include "Planlama.h"
#include "Muhit.h"
#include "Partlayis.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "NavMesh/RecastNavMesh.h"
#include "Obyekt.h"
#include "Oyuncu.h"
#include "Sebeke.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"
#include "Qosun.h"
#include "Sizma.h"
#include "Texnika.h"
#include "TaktikiOyun.h"
#include "UnrealClient.h"

ASinaq::ASinaq() { PrimaryActorTick.bCanEverTick = PrimaryActorTick.bTickEvenWhenPaused = true; }
void ASinaq::Basla(const FString &N, ATaktikiOyun *Oy) {
	Nov = N;
	G = Oy;
	Seans++;
	if (!FParse::Value(FCommandLine::Get(), TEXT("Qovluq="), Qovluq)) Qovluq = FPaths::ProjectSavedDir() / TEXT("Sinaq");
	FParse::Value(FCommandLine::Get(), TEXT("Muddet="), Muddet);
	if (G->Oyuncu()) G->Oyuncu()->Sn.bVar = Nov != TEXT("giris") && Nov != TEXT("axin") && Nov != TEXT("cihaz") && Nov != TEXT("dronatesi") && Nov != TEXT("hereket") && Nov != TEXT("zerbe") && Nov != TEXT("zerbeq");
	AEsger::bKor = Nov != TEXT("doyus") && Nov != TEXT("dronatesi");
	if (const auto *Ys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld())) UE_LOG(LogTaktiki, Display, TEXT("yol şəbəkəsi: %s"), *GetNameSafe(Ys->GetDefaultNavDataInstance()));
	bOlmez = FParse::Param(FCommandLine::Get(), TEXT("Olmez"));
	AddTickPrerequisiteActor(G);
}
void ASinaq::Sekil(const FString &Ad) {
	if (static const bool bYox = FParse::Param(FCommandLine::Get(), TEXT("Sekilsiz")); bYox) return; // kadr sürəti ölçüləndə şəkil çəkmək gecikmə yaradır
	FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(Qovluq / Ad + TEXT(".png")), true, false);
}
void ASinaq::Hesabat(const TCHAR *Ad) {
	if (!Vaxtlar.Num()) return;
	Vaxtlar.Sort();
	double S = 0;
	for (double V : Vaxtlar) S += V;
	UE_LOG(LogTaktiki, Display, TEXT("SINAQ %s: orta %.1f FPS, 99%% %.1f ms, ən pis %.1f ms, kadr %d"), Ad, Vaxtlar.Num() / S, Vaxtlar[int32(Vaxtlar.Num() * .99)] * 1000, Vaxtlar.Last() * 1000, Vaxtlar.Num());
	Vaxtlar.Reset();
}
void ASinaq::Bitir() {
	UE_LOG(LogTaktiki, Display, TEXT("SINAQ BİTDİ"));
	FPlatformMisc::RequestExit(false);
	SetActorTickEnabled(false);
}
void ASinaq::Tick(float Dt) {
	Super::Tick(Dt);
	if (Nov == TEXT("axin")) return Axin(Dt);
	if (Nov == TEXT("dunya")) return Dunya(Dt);
	if (Nov == TEXT("meydan")) return Meydan(Dt);
	if (Nov == TEXT("bolme")) return Bolmeler(Dt);
	if (Nov == TEXT("sizma")) return SizmaYoxla(Dt);
	if (Nov == TEXT("planla")) return PlanOtagi();
	if (Nov == TEXT("hesab")) {
		if (!bHesab) bHesab = true, Hesab();
		return;
	}
	if (Nov != TEXT("menyu") && !G->Oyuncu()) return; // müştəridə oyunçu bir az sonra gəlir
	if (GetWorld()->IsPaused() && G->Hal == ATaktikiOyun::GEDIR) return; // başlanğıc hazırlığı
	T += Dt;
	if (G->Hal == ATaktikiOyun::QELEBE || G->Hal == ATaktikiOyun::MEGLUB) NtT += Dt;
	if (Nov == TEXT("doyus")) Doyus(Dt);
	else if (Nov == TEXT("olum")) Olum(Dt);
	else if (Nov == TEXT("gez")) Gez(Dt);
	else if (Nov == TEXT("plan")) Plan();
	else if (Nov == TEXT("yol")) Yol();
	else if (Nov == TEXT("menyu")) Menyu();
	else if (Nov == TEXT("vitrin")) Vitrin();
	else if (Nov == TEXT("giris")) Giris();
	else if (Nov == TEXT("cihaz")) Cihazlar(Dt);
	else if (Nov == TEXT("nisan")) Nisanlar(Dt);
	else if (Nov == TEXT("derinlik")) Derinlikler(Dt);
	else if (Nov == TEXT("dronatesi")) DronAtesi();
	else if (Nov == TEXT("hereket")) Hereketler(Dt);
	else if (Nov == TEXT("zerbe")) Zerbeler(Dt);
	else if (Nov == TEXT("yeris")) Yerisler(Dt);
	else if (Nov == TEXT("ozum")) Ozum(Dt);
	else if (Nov == TEXT("dur")) { // otağı saxlayır, qoşulan oyunçunun sınağına qarışmır
		for (ACanli *K : ACanli::Hami(GetWorld()))
			if (K->bOyuncu && K->Sagdir()) K->Beden = FBeden(), K->Beden.bOlmez = true;
		if (T > Muddet) Bitir();
	}
	else if (Nov == TEXT("zerbeev")) { // otaq: qoşulan oyunçunu yaralayır (əvvəl onurğa, sonra qan itkisi), "zerbeq" isə qonaqda düymələri basır
		static double Ql = -1;
		static int32 Hl = 0;
		for (ACanli *K : ACanli::Hami(GetWorld())) {
			if (!K->bOyuncu || !K->Sagdir()) continue;
			if (K->IsLocallyControlled()) {
				K->Beden = FBeden(), K->Beden.bOlmez = true;
				continue;
			}
			if (Ql < 0) Ql = T;
			if (Hl == 0 && T - Ql > 10) Hl = 1, K->Beden.Yarala(EHisse::Qarin, FVector(0, -.10, -.11), FVector(0, -.10, .11), 900, .0079);
			if (Hl == 1 && T - Ql > 20) Hl = 2, K->Beden.Yaralar.Add({ EHisse::Bud, {}, 1.5, false }), K->Beden.Qan = 2.9003;
		}
		if (T > Muddet) Bitir();
	}
	else if (Nov == TEXT("zerbeq")) {
		AOyuncu *O = G->Oyuncu();
		static double Yz = 0;
		GetWorld()->GetFirstPlayerController()->InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport() ? GetWorld()->GetGameViewport()->Viewport : nullptr, FInputDeviceId::CreateFromInternalId(0), int32(T / 3) % 2 ? EKeys::S : EKeys::W, int32(T * 10) % 30 < 28 ? IE_Pressed : IE_Released, int32(T * 10) % 30 < 28 ? 1.f : 0.f, false, FPlatformTime::Cycles64()));
		if (T > Yz) {
			Yz = T + 1;
			UE_LOG(LogTaktiki, Display, TEXT("QONAQ %.0f s: sürət %.2f ayaq %.2f qan %.2f yara %d huşsuz %d kömək %d ayılma %.1f duruş %d"), T, O->GetVelocity().Size2D() / METR, O->Beden.Ayaq, O->Beden.Qan, O->Beden.Yaralar.Num(), O->Beden.bHussuz, O->Beden.bKomek, O->Beden.AyilT, O->Durus);
			if (O->Durus && !O->Beden.bHussuz) O->Durus = 0;
		}
		if (T > Muddet) Bitir();
	}
	else if (Nov == TEXT("silah")) Silahlar(Dt);
	else Foto(Dt);
}

/// Düymə və siçan yoxlaması: basılmalar mühərrikin öz giriş yolundan (PlayerController::InputKey) keçir, sonra oyunçunun halı yoxlanır
static TSharedPtr<SWidget> VidTap(const TSharedRef<SWidget> &W, TFunctionRef<bool(SWidget &)> F) {
	if (F(*W)) return W;
	FChildren *C = W->GetChildren();
	for (int32 I = 0; C && I < C->Num(); I++)
		if (TSharedPtr<SWidget> X = VidTap(C->GetChildAt(I), F)) return X;
	return nullptr;
}
void ASinaq::Axin(float Dt) {
	static int32 Ad = 0, Em = 0, Xeta = 0;
	static double Son = 0;
	static FVector Bas0;
	static bool bYeni = false;
	static int32 KohneSeans = 0;
	const double Sm = FPlatformTime::Seconds();
	UTaktikiGi *Gi = GetGameInstance<UTaktikiGi>();
	FSlateApplication &A = FSlateApplication::Get();
	const TSharedPtr<SWindow> Pn = GetWorld()->GetGameViewport()->GetWindow();
	if (!Pn || !Gi) return;
	if (!Son) Son = Sm, FParse::Value(FCommandLine::Get(), TEXT("AxinBas="), Em); // hansı əməliyyatdan başlasın
	const double K = Sm - Son;
	auto Yaz = [](const TSharedRef<SWidget> &W) { return StaticCastSharedRef<STextBlock>(W)->GetText().ToString(); };
	auto Tap = [&](const FString &M) { return VidTap(Pn.ToSharedRef(), [&](SWidget &W) { return W.GetType() == TEXT("STextBlock") && W.GetVisibility().IsVisible() && Yaz(W.AsShared()) == M; }); };
	auto Sehife = [&] { return VidTap(Pn.ToSharedRef(), [](SWidget &W) { return W.GetType() == TEXT("SMenyu"); }).IsValid(); };
	auto Bax = [&](const TCHAR *M, bool b) {
		Xeta += !b;
		UE_LOG(LogTaktiki, Display, TEXT("AXIN %s, %s: %s"), G->S ? G->S->Ad : TEXT("menyu"), M, b ? TEXT("düzgün") : TEXT("SƏHV"));
	};
	auto Kecdi = [&] { Ad++; Son = Sm; };
	auto KlikP = [&](const FString &M, const FVector2f &P) {
		const TSet<FKey> Yox;
		const TSet<FKey> Var = { EKeys::LeftMouseButton };
		A.ProcessMouseMoveEvent(FPointerEvent(0, FSlateApplication::CursorPointerIndex, P, P - FVector2f(3, 3), Yox, EKeys::Invalid, 0, FModifierKeysState()), true);
		A.ProcessMouseButtonDownEvent(nullptr, FPointerEvent(0, FSlateApplication::CursorPointerIndex, P, P, Var, EKeys::LeftMouseButton, 0, FModifierKeysState()));
		A.ProcessMouseButtonUpEvent(FPointerEvent(0, FSlateApplication::CursorPointerIndex, P, P, Yox, EKeys::LeftMouseButton, 0, FModifierKeysState()));
		UE_LOG(LogTaktiki, Display, TEXT("AXIN klik: %s (%.0f, %.0f)"), *M, P.X, P.Y);
	};
	auto Klik = [&](const FString &M) { // düymənin üstünə gəl, bas, burax
		const TSharedPtr<SWidget> W = Tap(M);
		if (!W) return Bax(*(M + TEXT(" düyməsi tapılır")), false);
		const FGeometry &Gm = W->GetTickSpaceGeometry();
		KlikP(M, Gm.LocalToAbsolute(Gm.GetLocalSize() / 2));
	};
	auto Duyme = [&](const FKey &Q, bool b) {
		const FKeyEvent E(Q, FModifierKeysState(), 0, false, 0, 0);
		b ? A.ProcessKeyDownEvent(E) : A.ProcessKeyUpEvent(E);
	};
	const TArray<FSsenari> &H = Ssenariler::Hami();
	const AOyuncu *O = G->Oyuncu();
	if (K > 25) { // heç bir addım bu qədər çəkə bilməz
		Bax(*FString::Printf(TEXT("addım %d ilişib, səhifə %d"), Ad, int32(Gi->Sehife())), false);
		Sekil(FString::Printf(TEXT("axin_ilisdi_%d"), Em));
		Em = H.Num(), Ad = 100, Son = Sm;
	}
	switch (Ad) {
		case 0: // əsas menyu
			if (Gi->Sehife() == EMenyu::ANA && K > 2.5) Sekil(FString::Printf(TEXT("axin_%d_menyu"), Em)), Klik(TEXT("Hazır əməliyyatlar")), Kecdi();
			break;
		case 1:
			if (K > .6) Bax(TEXT("əməliyyat siyahısı"), Gi->Sehife() == EMenyu::SECIM), Klik(H[Em].Ad), Kecdi();
			break;
		case 2:
			if (K > .6) Bax(TEXT("seçim"), Gi->Secilen == Em), Klik(TEXT("Əməliyyata başla")), Kecdi();
			break;
		case 3: // oyun açılıb və başlanğıc hazırlığı bitib
			if (G->S && O && !GetWorld()->IsPaused() && G->Vaxt > 1.5) {
				Bax(TEXT("səhifə ekrandan getdi"), !Sehife() && Gi->Sehife() == EMenyu::YOX);
				Sekil(FString::Printf(TEXT("axin_%d_oyun"), Em));
				Bas0 = O->GetActorLocation();
				Duyme(EKeys::W, true);
				Kecdi();
			}
			break;
		case 4:
			if (K > 1.2) {
				Duyme(EKeys::W, false);
				Bax(*FString::Printf(TEXT("W ilə yerimə (%.0f sm)"), O ? FVector::Dist2D(Bas0, O->GetActorLocation()) : -1.), O && FVector::Dist2D(Bas0, O->GetActorLocation()) > 80);
				if (O) {
					FHitResult Hr;
					FCollisionQueryParams Qp(NAME_None, false, O);
					const FVector B = O->GetActorLocation();
					GetWorld()->SweepSingleByChannel(Hr, B, B + O->GetActorForwardVector() * 300, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(30), Qp);
					UE_LOG(LogTaktiki, Display, TEXT("AXIN yer %s, sürət %.0f, qabaqda %s %s %.0f sm"), *B.ToCompactString(), O->GetVelocity().Size(), *GetNameSafe(Hr.GetActor()), Hr.GetComponent() ? *Cast<UStaticMeshComponent>(Hr.GetComponent())->GetStaticMesh()->GetName() : TEXT("yox"), Hr.Distance);
				}
				Duyme(EKeys::Escape, true), Duyme(EKeys::Escape, false);
				Kecdi();
			}
			break;
		case 5:
			if (K > .7) Bax(TEXT("Esc fasilə"), Gi->Sehife() == EMenyu::FASILE && GetWorld()->IsPaused()), Klik(TEXT("Davam et")), Kecdi();
			break;
		case 6:
			if (K > .5) {
				Bax(TEXT("davam"), !Sehife() && !GetWorld()->IsPaused());
				Duyme(EKeys::Escape, true), Duyme(EKeys::Escape, false);
				Kecdi();
			}
			break;
		case 7:
			if (K > .7) {
				KohneSeans = Seans; // xəritə dəyişəndə artır
				bYeni = Em == 0; // birinci əməliyyat bir dəfə də yenidən başladılır
				Klik(bYeni ? TEXT("Yenidən başla") : TEXT("Əsas menyu"));
				Kecdi();
			}
			break;
		case 8:
			if (Seans != KohneSeans && (bYeni ? G->S && O && !GetWorld()->IsPaused() && G->Vaxt > 1 : !G->S && Gi->Sehife() == EMenyu::ANA)) {
				if (bYeni) {
					Bax(TEXT("yenidən başladı"), !Sehife());
					Duyme(EKeys::Escape, true), Duyme(EKeys::Escape, false);
					bYeni = false;
					Ad = 9, Son = Sm;
					break;
				}
				Em++;
				Ad = Em < H.Num() ? 0 : 20;
				Son = Sm;
			}
			break;
		case 9:
			if (K > .7) KohneSeans = Seans, Klik(TEXT("Əsas menyu")), Ad = 8, Son = Sm;
			break;
		case 20: // otaq açmaq
			if (K > 2) Klik(TEXT("Onlayn oyun")), Kecdi();
			break;
		case 21:
			if (K > .8) Bax(TEXT("onlayn səhifəsi"), Gi->Sehife() == EMenyu::ONLAYN), Sekil(TEXT("axin_onlayn")), Klik(TEXT("Otağı aç və başla")), Kecdi();
			break;
		case 22:
			if (G->S && O && GetNetMode() == NM_ListenServer && G->Vaxt > 1.5) {
				Bax(TEXT("otaqda səhifə ekrandan getdi"), !Sehife() && Gi->Sehife() == EMenyu::YOX);
				Sekil(TEXT("axin_otaq"));
				Bas0 = O->GetActorLocation();
				Duyme(EKeys::W, true);
				Kecdi();
			}
			break;
		case 23:
			if (K > 1.2) {
				Duyme(EKeys::W, false);
				Bax(TEXT("otaqda W ilə yerimə"), O && FVector::Dist2D(Bas0, O->GetActorLocation()) > 80);
				Duyme(EKeys::Escape, true), Duyme(EKeys::Escape, false);
				Kecdi();
			}
			break;
		case 24:
			if (K > .7) Klik(TEXT("Otaqdan çıx")), Kecdi();
			else if (K < .1) Sekil(TEXT("axin_otaq2"));
			break;
		case 25:
			if (!G->S && Gi->Sehife() == EMenyu::ANA) Bax(TEXT("otaqdan menyuya qayıtdı"), true), Ad = 30, Son = Sm;
			break;
		case 30: // Qarabağ: xəritə, planlama, döyüş, plana qayıdış
			if (K > 2) Klik(TEXT("Qarabağ: planla və döyüş")), Kecdi();
			break;
		case 31:
			if (K > 2 && Gi->Sehife() == EMenyu::PLAN && Planlama::Emr(TEXT("hal")) == TEXT("0")) {
				FString X, Y;
				Planlama::Emr(TEXT("nişan 3")).Split(TEXT(" "), &X, &Y);
				KlikP(TEXT("xəritədə Zəngilan"), FVector2f(FCString::Atof(*X), FCString::Atof(*Y)));
				Kecdi();
			}
			break;
		case 32:
			if (K > .6) Sekil(TEXT("axin_qarabag")), Klik(TEXT("Planlamaya keç")), Kecdi();
			break;
		case 33:
			if (Planlama::Emr(TEXT("hazır?")) == TEXT("1")) Bax(TEXT("planlama otağı"), Gi->Emr.No == 3), Sekil(TEXT("axin_plan")), Kecdi();
			break;
		case 34: // planlamadan silahxanaya: kamera və plan yerində qalmalıdır
			if (K > .8) Klik(TEXT("Silah seç")), Ad = 340, Son = Sm;
			break;
		case 340:
			if (K > 1) Bax(TEXT("planlamadan silahxana"), Gi->Sehife() == EMenyu::SILAHXANA), Klik(TEXT("Avtomat")), Ad = 345, Son = Sm; // əldəki silah başqa bölmədə ola bilər
			break;
		case 345:
			if (K > .5) Klik(TEXT("AK-74")), Ad = 341, Son = Sm;
			break;
		case 341:
			if (K > .8) Bax(TEXT("silah seçildi"), Gi->Silah == TEXT("AK-74")), Sekil(TEXT("axin_plan_silah")), Kecdi();
			break;
		case 342:
			if (K > .6) Klik(TEXT("Hazırdır")), Kecdi();
			break;
		case 343:
			if (K > 1) Bax(TEXT("silahxanadan plana qayıtdı"), Gi->Sehife() == EMenyu::PLAN && Gi->Emr.No == 3 && Planlama::Emr(TEXT("hal")) == TEXT("2") && Tap(TEXT("AK-74")).IsValid()), Sekil(TEXT("axin_plan_qayit")), Kecdi();
			break;
		case 344:
			if (K > .6) Klik(TEXT("Döyüşə başla")), Ad = 35, Son = Sm;
			break;
		case 35:
			if (G->S && O && !GetWorld()->IsPaused() && G->Vaxt > 1.5) {
				Bax(TEXT("döyüşdə səhifə ekrandan getdi"), Gi->Sehife() == EMenyu::YOX && G->SNo == Ssenariler::QARABAG);
				Bax(TEXT("seçilən silah əldədir"), FString(O->Silah.Ad) == TEXT("AK-74"));
				Sekil(TEXT("axin_doyus"));
				Bas0 = O->GetActorLocation();
				Duyme(EKeys::W, true);
				Kecdi();
			}
			break;
		case 36:
			if (K > 1.2) {
				Duyme(EKeys::W, false);
				Bax(TEXT("Qarabağda W ilə yerimə"), O && FVector::Dist2D(Bas0, O->GetActorLocation()) > 80);
				Duyme(EKeys::Escape, true), Duyme(EKeys::Escape, false);
				Kecdi();
			}
			break;
		case 37:
			if (K > .7) Klik(TEXT("Silahı dəyiş")), Ad = 370, Son = Sm;
			break;
		case 370: // döyüşün içində, fasilədən
			if (K > .8) Bax(TEXT("döyüşdə silahxana"), Gi->Sehife() == EMenyu::SILAHXANA && GetWorld()->IsPaused()), Klik(TEXT("HK416")), Kecdi();
			break;
		case 371:
			if (K > .6) Klik(TEXT("Hazırdır")), Kecdi();
			break;
		case 372:
			if (K > .6) Bax(TEXT("döyüşdə silah dəyişdi"), Gi->Sehife() == EMenyu::FASILE && O && FString(O->Silah.Ad) == TEXT("HK416")), Klik(TEXT("Planı dəyiş")), Ad = 38, Son = Sm;
			break;
		case 38:
			if (K > 2 && Planlama::Emr(TEXT("hazır?")) == TEXT("1")) Bax(TEXT("plana qayıtdı, plan qalıb"), Gi->Emr.No == 3 && Gi->Emr.Biz.Num() > 1), Klik(TEXT("Xəritəyə qayıt")), Kecdi();
			break;
		case 39:
			if (K > 2 && Gi->Sehife() == EMenyu::PLAN && Planlama::Emr(TEXT("hal")) == TEXT("0")) Klik(TEXT("Əsas menyu")), Kecdi();
			break;
		case 40:
			if (K > 1 && !G->S && Gi->Sehife() == EMenyu::ANA) Bax(TEXT("planlamadan menyuya qayıtdı"), true), Kecdi();
			break;
		case 41: // kəşfiyyat: menyudan birbaşa sızmanın planına
			if (K > 2) Sekil(TEXT("axin_menyu")), Ad = 410, Son = Sm;
			break;
		case 410:
			if (K > .4) Klik(TEXT("Kəşfiyyat: gizli sızma")), Ad = 42, Son = Sm;
			break;
		case 42:
			if (K > 2 && Gi->Sehife() == EMenyu::PLAN && Planlama::Emr(TEXT("hal")) == TEXT("0")) {
				FString X, Y;
				Planlama::Emr(TEXT("nişan 3")).Split(TEXT(" "), &X, &Y);
				KlikP(TEXT("xəritədə Zəngilan"), FVector2f(FCString::Atof(*X), FCString::Atof(*Y)));
				Kecdi();
			}
			break;
		case 43:
			if (K > .6) Sekil(TEXT("axin_kesf")), Klik(TEXT("Planlamaya keç")), Kecdi();
			break;
		case 44:
			if (Planlama::Emr(TEXT("hazır?")) == TEXT("1")) Bax(TEXT("kəşfiyyat planı"), Gi->Emr.No == 3 && Gi->Emr.bSizma), Sekil(TEXT("axin_kesf_plan")), Kecdi();
			break;
		case 45:
			if (K > .8) Klik(TEXT("Döyüşə başla")), Kecdi();
			break;
		case 46:
			if (K > 14 && G->Hal == ATaktikiOyun::GEDIR && O) Bax(TEXT("kəşfiyyat başladı"), G->Sizma && G->Deste.Num() == 3), Sekil(TEXT("axin_kesf_doyus")), Ad = 100, Son = Sm;
			break;
		default:
			if (Ad > 0 && K > 1) {
				UE_LOG(LogTaktiki, Display, TEXT("AXIN NƏTİCƏ: %s, səhv %d"), Xeta ? TEXT("PİS") : TEXT("YAXŞI"), Xeta);
				Ad = -1;
				Bitir();
			}
	}
}
void ASinaq::Giris() {
	AOyuncu *O = G->Oyuncu();
	auto *C = GetWorld()->GetFirstPlayerController();
	FViewport *Vp = GetWorld()->GetGameViewport() ? GetWorld()->GetGameViewport()->Viewport : nullptr;
	auto Bas = [&](const FKey &K, EInputEvent E, float M = 1) { C->InputKey(FInputKeyEventArgs(Vp, FInputDeviceId::CreateFromInternalId(0), K, E, M, false, FPlatformTime::Cycles64())); };
	auto Yox = [&](const TCHAR *Ad, bool b) {
		Pis += !b;
		UE_LOG(LogTaktiki, Display, TEXT("GİRİŞ %s: %s"), Ad, b ? TEXT("işləyir") : TEXT("İŞLƏMİR"));
	};
	const int32 K = int32(T / .5); // hər addım yarım saniyədir
	if (T > 3 && T < 3.5) Bas(EKeys::MouseX, IE_Axis, 6);
	if (K == No) return;
	No = K;
	const double Yw = O->GetActorRotation().Yaw, Hz = O->GetVelocity().Size2D();
	switch (K) {
	case 5: OnYaw = Yw; break;
	case 7: Yox(TEXT("siçanla dönmə"), FMath::Abs(FMath::FindDeltaAngleDegrees(OnYaw, Yw)) > 5); OnYer = O->GetActorLocation(); Bas(EKeys::W, IE_Pressed); break;
	case 9: Yox(TEXT("W yerimə"), Hz > 100 && FVector::Dist2D(OnYer, O->GetActorLocation()) > 50); OnYaw = Hz; Bas(EKeys::LeftShift, IE_Pressed); break;
	case 11: Yox(TEXT("Shift qaçış"), Hz > OnYaw * 1.3); Bas(EKeys::LeftShift, IE_Released); Bas(EKeys::W, IE_Released); Bas(EKeys::C, IE_Pressed); break;
	case 12: Bas(EKeys::C, IE_Released); break;
	case 14: Yox(TEXT("C çömbəlmə"), O->Durus == 1); Bas(EKeys::Z, IE_Pressed); break;
	case 15: Bas(EKeys::Z, IE_Released); break;
	case 17: Yox(TEXT("Z uzanma"), O->Durus == 2); Bas(EKeys::Z, IE_Pressed); break;
	case 18: Bas(EKeys::Z, IE_Released); OnYaw = O->Cihaz(); Bas(EKeys::K, IE_Pressed); break;
	case 19: Yox(TEXT("K gecə görmə"), O->Cihaz() != (OnYaw > 0)); Bas(EKeys::K, IE_Released); OnYaw = O->Lazer(); Bas(EKeys::U, IE_Pressed); break;
	case 20: Yox(TEXT("U lazer"), O->Lazer() != (OnYaw > 0)); Bas(EKeys::U, IE_Released); OnYaw = (O->Rejim() == 2); Bas(EKeys::X, IE_Pressed); break;
	case 21: Yox(TEXT("X atəş rejimi"), (O->Rejim() == 2) != (OnYaw > 0)); Bas(EKeys::X, IE_Released); Bas(EKeys::RightMouseButton, IE_Pressed); break;
	case 23: Yox(TEXT("sağ düymə nişan"), O->NisanK() > .9); OnYaw = O->Patronda(); Bas(EKeys::LeftMouseButton, IE_Pressed); break;
	case 24: Bas(EKeys::LeftMouseButton, IE_Released); Yox(TEXT("sol düymə atəş"), O->Patronda() < OnYaw); Bas(EKeys::RightMouseButton, IE_Released); Bas(EKeys::R, IE_Pressed); break;
	case 25: Bas(EKeys::R, IE_Released); break;
	case 34: Yox(TEXT("R daraq"), O->Patronda() >= OnYaw);
		UE_LOG(LogTaktiki, Display, TEXT("GİRİŞ nəticə: %d səhv"), Pis);
		Bitir();
		break;
	default: break;
	}
}

void ASinaq::Zerbeler(float Dt) {
	struct FHal { const TCHAR *Ad; int32 Zona; FVector L; double MinS; }; // L: zona fəzasında nişan nöqtəsi (x sağ, y yuxarı, z arxa); MinS: yaradan dərhal sonra ən az sürət
	static const FHal HL[] = {
		{ TEXT("bud sümüyü"), 6, FVector::ZeroVector, 1.1 }, { TEXT("baldır sümüyü"), 11, FVector::ZeroVector, 1.1 }, { TEXT("onurğa"), 3, FVector(0, -.10, .0), 1.1 },
		{ TEXT("bazu"), 8, FVector::ZeroVector, 2 }, { TEXT("zireh lövhəsi"), 2, FVector(.05, .05, 0), 3 }, { TEXT("ağciyər"), 2, FVector(.15, 0, 0), 1.8 },
		{ TEXT("başa zəif qəlpə"), -1, FVector::ZeroVector, 1.1 }, { TEXT("qan itkisi"), -2, FVector::ZeroVector, 1.1 }, { TEXT("dronda ikən"), 6, FVector(.05, 0, 0), 1.1 },
		{ TEXT("köməksiz qan itkisi"), -2, FVector::ZeroVector, 1.1 }, // gözləyib ölməlidir, sonsuz donmamalıdır
	};
	AOyuncu *O = G->Oyuncu();
	static FVector Yer, Ev;
	static int32 Fz = -1, Pt0 = 0;
	static double Hus = 0, T0 = 0;
	static bool bOlub = false;
	static int32 Hd2 = 0;
	auto Bas = [this](const FKey &K, bool b) {
		FViewport *Vp = GetWorld()->GetGameViewport() ? GetWorld()->GetGameViewport()->Viewport : nullptr;
		GetWorld()->GetFirstPlayerController()->InputKey(FInputKeyEventArgs(Vp, FInputDeviceId::CreateFromInternalId(0), K, b ? IE_Pressed : IE_Released, b ? 1.f : 0.f, false, FPlatformTime::Cycles64()));
	};
	static int32 Son = int32(UE_ARRAY_COUNT(HL)) - 1;
	if (No < 0) { // -Ilk=, -Son=: halların bir hissəsi, paralel işləmək üçün
		No = 0;
		FParse::Value(FCommandLine::Get(), TEXT("Ilk="), No);
		FParse::Value(FCommandLine::Get(), TEXT("Son="), Son);
	}
	if (No > Son) return;
	const FHal &X = HL[No];
	auto Yox = [&](const TCHAR *Ad, bool b, double Q) {
		Pis += !b;
		UE_LOG(LogTaktiki, Display, TEXT("ZƏRBƏ %s, %s: %s (%.2f)"), X.Ad, Ad, b ? TEXT("yaxşı") : TEXT("SƏHV"), Q);
	};
	auto Kec = [&](int32 F) { Fz = F, T0 = T; };
	const double Dv = T - T0;
	if (!O->Sagdir()) {
		if (!bOlub && No == 9) Yox(*(TEXT("bitir: ") + O->Beden.Sebeb), Hus > 3 && Hus < 7, Hus);
		else if (!bOlub) Yox(*(TEXT("sağ qalır: ") + O->Beden.Sebeb), false, 0);
		bOlub = true;
		UE_LOG(LogTaktiki, Display, TEXT("ZƏRBƏ nəticə: %d səhv"), Pis);
		Bitir();
		return;
	}
	if (Fz >= 2 && O->Beden.bHussuz) Hus += Dt;
	switch (Fz) {
	case -1: { // göydəki meydança, dəstə yaxında qalır
		Yer = O->GetActorLocation() + FVector(0, 0, 3500);
		auto *Q = GetWorld()->SpawnActor<AStaticMeshActor>(Yer - FVector(0, 0, 50), FRotator::ZeroRotator);
		Q->SetMobility(EComponentMobility::Movable);
		Q->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		Q->GetStaticMeshComponent()->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Material/beton.beton")));
		Q->SetActorScale3D(FVector(80, 80, 1));
		Kec(0);
		break;
	}
	case 0:
		O->Beden = FBeden();
		O->Yorgun = 0, O->Durus = 0, Hus = 0;
		O->GetCharacterMovement()->StopMovementImmediately();
		O->SetActorLocation(Yer + FVector(-3000, 0, 92), false, nullptr, ETeleportType::TeleportPhysics);
		O->Bax(0, -.05);
		Kec(1);
		break;
	case 1: {
		const bool bDr = No == 8;
		if (bDr && Dv < 4.5) { // V: buraxır, yenə V: görüntüsünə keçir
			static int32 Dn = 0;
			if (Dn == 0 && Dv > .8) Dn = 1, Bas(EKeys::V, true);
			else if (Dn == 1 && Dv > 1) Dn = 2, Bas(EKeys::V, false);
			else if (Dn == 2 && Dv > 2.5) Dn = 3, O->Dronda() ? void() : Bas(EKeys::V, true);
			else if (Dn == 3 && Dv > 2.7) Dn = 4, Bas(EKeys::V, false);
			break;
		}
		if (Dv < .9) break;
		if (bDr) Yox(TEXT("dron görüntüsü açıqdır"), O->Dronda(), 0);
		if (X.Zona >= 0) {
			const FSilah *Ak = Silahlar::Hami().FindByPredicate([](const FSilah &S) { return FString(S.Ad).Contains(TEXT("AK")); });
			const FVector H = O->ZonaYeri(X.Zona).TransformPosition(FVector(X.L.X, X.L.Z, X.L.Y) * METR) / METR, P = H + O->GetActorForwardVector() * 8;
			GetWorld()->GetSubsystem<UGulleSistemi>()->At(P, (H - P).GetSafeNormal() * 690, Ak->Patron, nullptr, false);
		} else if (X.Zona == -1) {
			O->Beden.Yarala(EHisse::Bas, FVector(0, .03, -.06), FVector(0, .03, -.01), 45, .004);
		} else {
			O->Beden.Yaralar.Add({ EHisse::Bud, { TEXT("bud arteriyası") }, 1.5, false });
			O->Beden.Qan = 2.9003;
			if (No == 9) // yaxında kömək edən yoxdur
				for (ACanli *K : TArray<ACanli *>(ACanli::Hami(GetWorld())))
					if (K != O && K->Teref == O->Teref) K->Destroy();
		}
		Kec(2);
		break;
	}
	case 2: // zərbədən sonra: huşsuzdursa ayılmasını gözlə
		if (Dv < 1.4) break;
		if (Dv < 1.4 + Dt) Sekil(FString::Printf(TEXT("zerbe/%d_a"), No));
		if (O->Beden.bHussuz && Dv < 12) break;
		UE_LOG(LogTaktiki, Display, TEXT("ZƏRBƏ %s: ayaq %.2f qol %.2f qan %.2f güc %.2f yara %d axın %.2f huşsuz %.1f s"), X.Ad, O->Beden.Ayaq, O->Beden.Qol, O->Beden.Qan, O->Beden.Gucu(), O->Beden.Yaralar.Num(), O->Beden.Axin(), Hus);
		if (No < 4 || No == 5 || No == 8) Yox(TEXT("güllə dəydi"), O->Beden.Yaralar.Num() > 0, O->Beden.Yaralar.Num());
		Yox(TEXT("özünə gəlir"), !O->Beden.bHussuz, Hus);
		if (bool(No == 8)) Yox(TEXT("dron bağlandı"), !O->Dronda(), 0);
		if (O->Durus) O->Durus = 0;
		Ev = O->GetActorLocation();
		Pt0 = O->Patronda();
		Bas(EKeys::W, true);
		Kec(3);
		break;
	case 3:
		if (Dv < .6) Ev = O->GetActorLocation();
		if (Dv < 2) break;
		if (Hd2 == 0) {
			const double S = FVector::Dist2D(Ev, O->GetActorLocation()) / METR / 1.4;
			Yox(TEXT("yaralı yeriyir (m/s)"), S > X.MinS, S);
			Bas(EKeys::W, false);
			Bas(EKeys::LeftMouseButton, true);
			Hd2 = 1;
		}
		if (Dv < 2.35) break;
		Bas(EKeys::LeftMouseButton, false);
		Hd2 = 0;
		Yox(TEXT("atəş açır"), O->Patronda() < Pt0, Pt0 - O->Patronda());
		Sekil(FString::Printf(TEXT("zerbe/%d_b"), No));
		Bas(EKeys::H, true);
		Kec(4);
		break;
	case 4:
		if (O->Beden.Sarinacaq() && Dv < 15) break; // hər bədən hissəsinə 3.5 s
		Bas(EKeys::H, false);
		Yox(TEXT("yaralar sarındı"), !O->Beden.Sarinacaq(), Dv);
		for (int32 I = 0; I < 200; I++) O->Beden.Yenile(.1); // 20 saniyəlik sağalma
		Ev = O->GetActorLocation();
		Bas(EKeys::W, true);
		Bas(EKeys::LeftShift, true);
		Kec(5);
		break;
	case 5:
		if (Dv < .8) Ev = O->GetActorLocation();
		if (Dv < 2) break;
		{
			const double S = FVector::Dist2D(Ev, O->GetActorLocation()) / METR / 1.2;
			UE_LOG(LogTaktiki, Display, TEXT("ZƏRBƏ %s, 20 s sonra: ayaq %.2f qan %.2f güc %.2f"), X.Ad, O->Beden.Ayaq, O->Beden.Qan, O->Beden.Gucu());
			Yox(TEXT("sarınandan sonra qaçır (m/s)"), S > 3.4, S);
		}
		Bas(EKeys::W, false);
		Bas(EKeys::LeftShift, false);
		if (++No > Son) {
			UE_LOG(LogTaktiki, Display, TEXT("ZƏRBƏ nəticə: %d səhv"), Pis);
			Bitir();
		}
		Kec(0);
		break;
	default: break;
	}
}

void ASinaq::Hereketler(float Dt) {
	AOyuncu *O = G->Oyuncu();
	struct FAn { double T; TFunction<void()> F; };
	static TArray<FAn> A;
	static FVector Yer, Evvel;
	static double EnSur = 0, Tes = -1, Dayan = -1, TesB = 0, DayanB = 0, Sicrayis = 0, EvOf = 0, EvD = 0, AsB = -1, AsS = 0;
	static int32 KadrS = 0;
	static bool bOlc = false;
	auto Bas = [this](const FKey &K, bool b) {
		FViewport *Vp = GetWorld()->GetGameViewport() ? GetWorld()->GetGameViewport()->Viewport : nullptr;
		GetWorld()->GetFirstPlayerController()->InputKey(FInputKeyEventArgs(Vp, FInputDeviceId::CreateFromInternalId(0), K, b ? IE_Pressed : IE_Released, b ? 1.f : 0.f, false, FPlatformTime::Cycles64()));
	};
	auto Yox = [this](const TCHAR *Ad, bool b, double Q1, double Q2 = 0) {
		Pis += !b;
		UE_LOG(LogTaktiki, Display, TEXT("HƏRƏKƏT %s: %s (%.2f, %.2f)"), Ad, b ? TEXT("yaxşı") : TEXT("SƏHV"), Q1, Q2);
	};
	if (!A.Num()) {
		Yer = O->GetActorLocation() + FVector(0, 0, 9000);
		UStaticMesh *Kub = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		auto Qutu = [this, Kub](const FVector &P, const FVector &Ol) { // P: alt mərkəz (m, meydançaya görə), Ol: ölçü (m)
			auto *X = GetWorld()->SpawnActor<AStaticMeshActor>(Yer + (P + FVector(0, 0, Ol.Z * .5)) * METR, FRotator::ZeroRotator);
			X->SetMobility(EComponentMobility::Movable);
			X->GetStaticMeshComponent()->SetStaticMesh(Kub);
			X->GetStaticMeshComponent()->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Material/beton.beton")));
			X->SetActorScale3D(Ol);
		};
		Qutu(FVector(0, 0, -1), FVector(80, 80, 1));
		Qutu(FVector(6, 10, 0), FVector(.35, 4, 1.05));  // alçaq divar
		Qutu(FVector(6, 16, 0), FVector(3, 4, 1.75));    // hündür meydança
		Qutu(FVector(6, 22, 0), FVector(.5, 4, 2.6));    // aşılmaz divar
		for (int32 I = 0; I < 8; I++) Qutu(FVector(3 + I * .32, 28, 0), FVector(.32, 4, .18 * (I + 1)));
		Qutu(FVector(7.5, 28, 0), FVector(4, 4, 1.44));
		Qutu(FVector(4, 34, 1.3), FVector(4, 4, .3));    // alçaq tavan
		auto Qoy = [this, O](double X, double Y) {
			O->GetCharacterMovement()->StopMovementImmediately();
			O->SetActorLocation(Yer + FVector(X * METR, Y * METR, 89), false, nullptr, ETeleportType::TeleportPhysics);
			O->Bax(0, -.05);
			O->Durus = 0;
			Evvel = O->GetActorLocation();
		};
		auto Sk = [this](const TCHAR *Ad) { Sekil(FString(TEXT("hereket/")) + Ad); };
		A.Add({ .3, [=] { Qoy(-30, 0); } });
		A.Add({ 2.5, [=, this] { Bas(EKeys::W, true), TesB = T, Tes = -1, EnSur = 0, Sicrayis = 0, KadrS = 0, bOlc = true; } });
		A.Add({ 5.0, [=, this] { Yox(TEXT("yerimə sürəti"), EnSur > 3.2 && EnSur < 4, EnSur), Yox(TEXT("sürət yığması (s)"), Tes > .08 && Tes < .45, Tes), Yox(TEXT("yerişdə kamera sıçrayışı (sm)"), Sicrayis < .35, Sicrayis), Sk(TEXT("1_yeris")), Bas(EKeys::LeftShift, true), EnSur = 0, Sicrayis = 0; } });
		A.Add({ 7.5, [=, this] { Yox(TEXT("qaçış sürəti"), EnSur > 5.6 && EnSur < 6.8, EnSur), Yox(TEXT("qaçışda kamera sıçrayışı (sm)"), Sicrayis < .8, Sicrayis), Sk(TEXT("2_qacis")), bOlc = false, Evvel = O->GetActorLocation(), Bas(EKeys::C, true); } });
		A.Add({ 7.6, [=] { Bas(EKeys::C, false); } });
		A.Add({ 7.9, [=, this] { Yox(TEXT("C sürüşmə"), O->Her.Hal == AOyuncu::EHer::Surus, O->Her.Hiz), Sk(TEXT("3_surusme")), Bas(EKeys::LeftShift, false), Bas(EKeys::W, false); } });
		A.Add({ 9.4, [=, this] { const double M = FVector::Dist2D(Evvel, O->GetActorLocation()) / METR; Yox(TEXT("sürüşmə məsafəsi (m)"), M > 2.5 && M < 7.5 && O->Durus == 1, M, O->Durus); Qoy(0, 0); } });
		A.Add({ 10.4, [=, this] { Bas(EKeys::W, true); } });
		A.Add({ 11.4, [=, this] { Bas(EKeys::W, false), DayanB = T, Dayan = -1; } });
		A.Add({ 12.4, [=, this] { Yox(TEXT("dayanma (s)"), Dayan > .08 && Dayan < .5, Dayan); Qoy(2, 10), Bas(EKeys::W, true); } });
		A.Add({ 13.25, [=, this] { Bas(EKeys::SpaceBar, true), AsB = T, AsS = -1; } });
		A.Add({ 13.4, [=] { Bas(EKeys::SpaceBar, false); } });
		A.Add({ 13.52, [=] { Sk(TEXT("4_asma")); } });
		A.Add({ 14.6, [=, this] { const FVector P = (O->Ayaq() - Yer) / METR; Yox(TEXT("1.05 m divardan aşma"), P.X > 6.3 && P.Z < .1 && AsS > 0, P.X, AsS), Bas(EKeys::W, false); } });
		A.Add({ 15.0, [=, this] { Qoy(3.4, 16), Bas(EKeys::W, true); } });
		A.Add({ 15.5, [=, this] { Bas(EKeys::SpaceBar, true), AsB = T, AsS = -1; } });
		A.Add({ 15.6, [=] { Bas(EKeys::SpaceBar, false); } });
		A.Add({ 15.70, [=] { Sk(TEXT("5_qalxma")), Bas(EKeys::W, false); } });
		A.Add({ 17.4, [=, this] { const FVector P = (O->Ayaq() - Yer) / METR; Yox(TEXT("1.75 m-ə qalxma"), FMath::Abs(P.Z - 1.75) < .08, P.Z, AsS), Qoy(4.6, 22), Bas(EKeys::W, true); } });
		A.Add({ 17.9, [=] { Bas(EKeys::SpaceBar, true); } });
		A.Add({ 18.0, [=] { Bas(EKeys::SpaceBar, false); } });
		A.Add({ 19.0, [=, this] { const FVector P = (O->Ayaq() - Yer) / METR; Yox(TEXT("2.6 m divar keçilmir"), P.X < 5.9 && P.Z < .2, P.X, P.Z); Qoy(1, 28), Sicrayis = 0, KadrS = 0, bOlc = true; } });
		A.Add({ 20.9, [=, this] { const FVector P = (O->Ayaq() - Yer) / METR; Yox(TEXT("pilləkən"), P.Z > 1.35, P.Z, P.X), Yox(TEXT("pilləkəndə kamera sıçrayışı (sm)"), Sicrayis < 3.2, Sicrayis), bOlc = false, Bas(EKeys::W, false); Qoy(4, 34), O->Durus = 1; } });
		A.Add({ 22.5, [=] { Bas(EKeys::C, true); } });
		A.Add({ 22.6, [=] { Bas(EKeys::C, false); } });
		A.Add({ 23.4, [=, this] { Yox(TEXT("alçaq tavan altında qalxmır"), O->Durus == 1, O->Durus), Qoy(-30, -20), O->AddActorWorldOffset(FVector(0, 0, 620)); } });
		A.Add({ 25.4, [=, this] { Yox(TEXT("6 m-dən düşmə zədələyir"), O->Sagdir() && O->Beden.Ayaq < .8, O->Beden.Ayaq); UE_LOG(LogTaktiki, Display, TEXT("HƏRƏKƏT nəticə: %d səhv"), Pis); Hesabat(TEXT("hereket")); Bitir(); } });
	}
	if (T > 3) Vaxtlar.Add(Dt);
	const double Hz = O->GetVelocity().Size2D() / METR;
	EnSur = FMath::Max(EnSur, Hz);
	if (Tes < 0 && TesB > 0 && Hz > 3.1) Tes = T - TesB;
	if (Dayan < 0 && DayanB > 0 && Hz < .2) Dayan = T - DayanB;
	if (AsB > 0 && AsS < 0 && T > AsB + .1 && O->Her.Hal != AOyuncu::EHer::Asma) AsS = T - AsB;
	if (bOlc) { // gözün dünyadakı hündürlüyü: iki qonşu kadrın fərqi kəskin dəyişməməlidir
		const double Of = O->Goz().Z, D1 = Of - EvOf;
		if (++KadrS > 20 && Dt < .022) Sicrayis = FMath::Max(Sicrayis, FMath::Abs(D1 - EvD));
		EvD = D1, EvOf = Of;
	}
	while (No + 1 < A.Num() && T >= A[No + 1].T) A[++No].F();
}
void ASinaq::DronAtesi() {
	static double Bsl = -1, Yaz_ = 0, Ilk = -1;
	static ACanli *Hdf = nullptr;
	static float Hn = 16;
	AOyuncu *O = G->Oyuncu();
	const double Vx = GetWorld()->GetTimeSeconds();
	if (Bsl < 0) {
		FParse::Value(FCommandLine::Get(), TEXT("Hund="), Hn);
		if (Vx < 2) return;
		Bsl = Vx;
		GetWorld()->GetFirstPlayerController()->InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0), EKeys::V, IE_Pressed, 1, false, FPlatformTime::Cycles64()));
		return;
	}
	if (bOlmez) O->Beden = FBeden(), O->Beden.bOlmez = true;
	ADron *D = O->Dron;
	const bool bDus = !IsValid(D) || D->bDusdu;
	if (!Hdf && !bDus)
		for (ACanli *K : ACanli::Hami(GetWorld()))
			if (const AEsger *E = Cast<AEsger>(K); E && E->Teref == 1 && E->Doyuscu()) {
				Hdf = K;
				break;
			}
	if (!bDus && Hdf) D->SetActorLocation(Hdf->GetActorLocation() + FVector(600, 0, Hn * METR)), D->V = FVector::ZeroVector;
	int32 At = 0;
	for (const ACanli *K : ACanli::Hami(GetWorld()))
		if (const AEsger *E = Cast<AEsger>(K); E && E->Teref == 1) At += E->DronaAtir();
	if (At && Ilk < 0) Ilk = Vx - Bsl;
	if (Vx > Yaz_) {
		Yaz_ = Vx + 3;
		UE_LOG(LogTaktiki, Display, TEXT("DRON %.0f m, %.0f s: atan %d, %s"), Hn, Vx - Bsl, At, bDus ? TEXT("vurulub") : TEXT("havada"));
	}
	if ((bDus && Vx - Bsl > 3) || Vx - Bsl > 45) {
		UE_LOG(LogTaktiki, Display, TEXT("DRON nəticə: hündürlük %.0f m, ilk atəş %.1f s, %s (%.1f s)"), Hn, Ilk, bDus ? TEXT("vuruldu") : TEXT("salamat qaldı"), Vx - Bsl);
		Bitir();
	}
}
void ASinaq::Cihazlar(float Dt) {
	AOyuncu *O = G->Oyuncu();
	struct FAn { double T; TFunction<void()> F; };
	static TArray<FAn> A;
	static FString Onek;
	static TMap<FKey, double> Basilan;
	auto Bas = [this](const FKey &K, EInputEvent E, float M = 1) {
		FViewport *Vp = GetWorld()->GetGameViewport() ? GetWorld()->GetGameViewport()->Viewport : nullptr;
		GetWorld()->GetFirstPlayerController()->InputKey(FInputKeyEventArgs(Vp, FInputDeviceId::CreateFromInternalId(0), K, E, M, false, FPlatformTime::Cycles64()));
	};
	auto Duy = [Bas](const FKey &K, double San = .1) { Bas(K, IE_Pressed), Basilan.Add(K, San); };
	for (auto I = Basilan.CreateIterator(); I; ++I)
		if ((I->Value -= Dt) <= 0) Bas(I->Key, IE_Released), I.RemoveCurrent();
	auto Yox = [this](const TCHAR *Ad, bool b) {
		Pis += !b;
		UE_LOG(LogTaktiki, Display, TEXT("CİHAZ %s: %s"), Ad, b ? TEXT("işləyir") : TEXT("İŞLƏMİR"));
	};
	const bool bGece = AMuhit::Al(GetWorld())->Gecedir();
	auto EnYaxin = [this](const FVector &P) { // ən yaxın düşmən
		const ACanli *Yx = nullptr;
		for (const ACanli *K : ACanli::Hami(GetWorld()))
			if (const AEsger *E = Cast<AEsger>(K); E && E->Teref == 1 && E->Doyuscu() && (!Yx || FVector::Dist(P, E->GetActorLocation()) < FVector::Dist(P, Yx->GetActorLocation()))) Yx = E;
		return Yx;
	};
	auto DronBax = [this, O, EnYaxin] { // dronun kamerasını ən yaxın düşmənə çevir
		ADron *D = O->Dron;
		const ACanli *E = D ? EnYaxin(D->GetActorLocation()) : nullptr;
		if (!E) return;
		const FRotator R = (E->Merkez() - D->Kam->GetComponentLocation()).Rotation(), C = D->Kam->GetComponentRotation();
		const double K = FMath::Tan(FMath::DegreesToRadians(D->Kam->FieldOfView * .5)) / FMath::Tan(FMath::DegreesToRadians(44.0));
		D->Dondur(FMath::DegreesToRadians(FMath::FindDeltaAngleDegrees(C.Yaw, R.Yaw)) / K, FMath::DegreesToRadians(FMath::FindDeltaAngleDegrees(C.Pitch, R.Pitch)) / K);
	};
	if (!A.Num()) {
		Onek = FString::Printf(TEXT("cihaz/%s_"), G->S->Kod);
		const FString Xr = G->S->Xerite;
		const double X = Xr == TEXT("Baza") ? -3 : Xr == TEXT("Kend") ? -50 : -66, Zz = Xr == TEXT("Baza") ? 24 : Xr == TEXT("Kend") ? 5 : -14, Yw = Xr == TEXT("Baza") ? 0 : Xr == TEXT("Kend") ? -1.5 : -.9;
		auto Sk = [this](const TCHAR *Ad) { Sekil(Onek + Ad); };
		A.Add({ .5, [=, this] { O->SetActorLocation(G->YerTap(X, Zz) + FVector(0, 0, 92), false, nullptr, ETeleportType::TeleportPhysics), O->Bax(gd::UeYaw(Yw), .01); } });
		A.Add({ 3.0, [=, this] { Sk(TEXT("01_goz")); } });
		A.Add({ 3.2, [=, this] { Duy(EKeys::U); } });
		A.Add({ 4.0, [=, this] { Yox(TEXT("U görünən lazer"), O->LzNov == 1), Sk(TEXT("02_lazer")); } });
		A.Add({ 4.2, [=, this] { Duy(EKeys::RightMouseButton, 1.5); } });
		A.Add({ 5.4, [=, this] { Sk(TEXT("03_lazer_nisan")); } });
		A.Add({ 6.0, [=, this] { Duy(EKeys::U); } });
		A.Add({ 6.9, [=, this] { Yox(TEXT("U ikinci basış"), O->LzNov == (bGece ? 2 : 0)), Sk(TEXT("04_lazer2")); } });
		if (bGece) A.Add({ 7.1, [=, this] { Duy(EKeys::U); } });
		A.Add({ 7.4, [=, this] { Duy(EKeys::J); } });
		A.Add({ 8.4, [=, this] { Yox(TEXT("J istilik kamerası"), O->Istilik() && AMuhit::Al(GetWorld())->IstilikVar()), Sk(TEXT("05_istilik")); } });
		A.Add({ 8.6, [=, this] { Duy(EKeys::RightMouseButton, 1.6); } });
		A.Add({ 9.9, [=, this] { Sk(TEXT("06_istilik_nisan")); } });
		A.Add({ 10.3, [=, this] { // tüstünün arxasında düşmən
			const FVector P = O->Ayaq() / METR + O->GetActorForwardVector() * 9;
			AEffekt::Al(this)->Perde(P);
			if (const ACanli *E = EnYaxin(O->GetActorLocation())) const_cast<ACanli *>(E)->SetActorLocation(G->YerTap(P.X + O->GetActorForwardVector().X * 9, P.Y + O->GetActorForwardVector().Y * 9) + FVector(0, 0, 92), false, nullptr, ETeleportType::TeleportPhysics);
		} });
		A.Add({ 15.0, [=, this] { Sk(TEXT("07_istilik_tustu")); } });
		A.Add({ 15.2, [=, this] { Duy(EKeys::J); } });
		A.Add({ 16.0, [=, this] { Yox(TEXT("J söndü"), !O->Istilik() && O->Cihaz() == bGece), Sk(TEXT("08_tustu")); } });
		A.Add({ 16.3, [=, this] { Duy(EKeys::V); } });
		A.Add({ 17.0, [=, this] { Yox(TEXT("V dron"), O->Dronda()), Duy(EKeys::SpaceBar, 4.5); } });
		A.Add({ 19.0, [=, this] { Sk(TEXT("09_dron_qalxir")); } });
		A.Add({ 22.5, [=, this] { Yox(TEXT("dron qalxır"), O->Dron && O->Dron->Hund() > 14), DronBax(), Duy(EKeys::W, 1.0); } });
		A.Add({ 24.3, [=, this] { DronBax(); } });
		A.Add({ 24.8, [=, this] { Sk(TEXT("10_dron")), Duy(EKeys::J); } });
		A.Add({ 25.5, [=, this] { Sk(TEXT("11_dron_j")); } });
		A.Add({ 25.7, [=, this] { for (int32 I = 0; I < 2; I++) Bas(EKeys::MouseScrollUp, IE_Pressed), Bas(EKeys::MouseScrollUp, IE_Released); } });
		A.Add({ 25.9, [=, this] { for (int32 I = 0; I < 2; I++) Bas(EKeys::MouseScrollUp, IE_Pressed), Bas(EKeys::MouseScrollUp, IE_Released); } });
		A.Add({ 26.2, [=, this] { DronBax(); } });
		A.Add({ 26.8, [=, this] { Yox(TEXT("təkər yaxınlaşdırma"), O->Dron && O->Dron->Boyutme() > 1.3), Yox(TEXT("düşmən işarələnir"), G->Kesf.Num() > 0), Sk(TEXT("12_dron_yaxin")); } });
		A.Add({ 27.0, [=, this] { for (int32 I = 0; I < 4; I++) O->Dron->Yaxinlas(-1); } });
		// qumbaranı düşmənin üstünə aparıb atmaq
		A.Add({ 27.1, [=, this] {
			if (const ACanli *E = O->Dron ? EnYaxin(O->Dron->GetActorLocation()) : nullptr) O->Dron->SetActorLocation(E->GetActorLocation() + FVector(-60, 0, 2600)), O->Dron->V = FVector::ZeroVector, Hd = Cast<AEsger>(const_cast<ACanli *>(E));
		} });
		A.Add({ 28.4, [=, this] { DronBax(); } });
		A.Add({ 28.8, [=, this] { Sk(TEXT("13_dron_atmaq")), Duy(EKeys::LeftMouseButton); } });
		A.Add({ 32.0, [=, this] { Yox(TEXT("sol düymə qumbara"), O->Dron && O->Dron->Qumbara == 1); UE_LOG(LogTaktiki, Display, TEXT("CİHAZ hədəf qumbaradan sonra: %s"), Hd.IsValid() && Hd->Doyuscu() ? TEXT("salamat") : TEXT("döyüşdən çıxdı")); Sk(TEXT("14_dron_partladi")); } });
		A.Add({ 32.3, [=, this] { Duy(EKeys::V); } });
		A.Add({ 33.3, [=, this] { Yox(TEXT("V özünə qayıtdı"), !O->Dronda() && O->Dron), Sk(TEXT("15_isareler")); } });
		A.Add({ 33.5, [=, this] { Duy(EKeys::M); } });
		A.Add({ 33.8, [=, this] { Bas(EKeys::MouseX, IE_Axis, 80), Bas(EKeys::MouseY, IE_Axis, 255); /* 60 m-dən yaxına atəş açılmır */ } });
		A.Add({ 34.2, [=, this] { Duy(EKeys::RightMouseButton); } });
		A.Add({ 34.5, [=, this] { Duy(EKeys::N); } });
		A.Add({ 35.2, [=, this] { Yox(TEXT("M xəritə"), O->bXerite), Yox(TEXT("sağ düymə nişan"), O->bIsare), Sk(TEXT("16_xerite")); } });
		A.Add({ 35.4, [=, this] { Duy(EKeys::N); } });
		A.Add({ 36.0, [=, this] { if (G->S->Topcu) Yox(TEXT("N topçu"), G->Ucanlar.Num() == 6), Hd = nullptr; Duy(EKeys::M); } });
		A.Add({ 36.6, [=, this] { Yox(TEXT("M bağlandı"), !O->bXerite), Duy(EKeys::L); } });
		A.Add({ 37.2, [=, this] { Yox(TEXT("L məsafəölçən"), O->Mesafe() >= 0), Duy(EKeys::V); } });
		if (bGece) {
			A.Add({ 38.0, [=, this] { Duy(EKeys::V); } });
			A.Add({ 38.3, [=, this] { O->CihazQoy(false), AIsiqRaketi::At(GetWorld(), O->Ayaq() + O->GetActorForwardVector() * 2500); } });
			A.Add({ 43.0, [=, this] { Sk(TEXT("17_isiq_raketi")); } });
			A.Add({ 43.2, [=, this] { O->CihazQoy(true); } });
			A.Add({ 44.5, [=, this] { Sk(TEXT("18_isiq_cihaz")), Duy(EKeys::V); } });
		}
		A.Add({ 46.0, [=, this] { Yox(TEXT("drona yenidən baxış"), O->Dronda()), Duy(EKeys::G); } });
		A.Add({ 47.0, [=, this] { Yox(TEXT("G dron qayıdır"), !O->Dronda() && O->Dron && O->Dron->bEvde); } });
		for (int32 I = 0; I < 4; I++) A.Add({ 58.6 + I * 1.2, [=, this] { if (G->S->Topcu) Sk(*FString::Printf(TEXT("19_topcu%d"), I)); } });
		A.Add({ 64, [=, this] { Yox(TEXT("dron geri qayıtdı"), !IsValid(O->Dron) && O->DronSay == G->S->Dron); UE_LOG(LogTaktiki, Display, TEXT("CİHAZ dron sayı %d, olmalıdır %d"), O->DronSay, G->S->Dron); } });
		A.Add({ 64.5, [=, this] { UE_LOG(LogTaktiki, Display, TEXT("CİHAZ nəticə: %d səhv"), Pis); Hesabat(TEXT("cihaz")); Bitir(); } });
		if (G->S->Topcu) A.Add({ 58.0, [=, this] { // mərmilərin düşəcəyi yerə bax
			if (G->Ucanlar.Num()) O->Bax((G->Ucanlar[0].P - O->GetActorLocation()).Rotation().Yaw, .03);
			else UE_LOG(LogTaktiki, Display, TEXT("CİHAZ topçu artıq düşüb"));
		} });
		A.Sort([](const FAn &P, const FAn &Q) { return P.T < Q.T; });
	}
	static float Sonu = 1e9f; // -Sonu=8: yalnız ilk addımlar (lazerin görünüşünü tez yoxlamaq üçün)
	FParse::Value(FCommandLine::Get(), TEXT("Sonu="), Sonu);
	if (T > Sonu) return Bitir();
	if (T > 3) Vaxtlar.Add(Dt);
	O->Beden = FBeden();
	while (No + 1 < A.Num() && T >= A[No + 1].T) A[++No].F();
}

/// Silahlar və partlayışlar: hər anın şəkli `Saved/Sinaq/silah` qovluğuna düşür
void ASinaq::Silahlar(float Dt) {
	AOyuncu *O = G->Oyuncu();
	struct FAn { double T; TFunction<void()> F; };
	static TArray<FAn> A;
	if (T > 3) Vaxtlar.Add(Dt);
	if (!A.Num()) {
		double Z = 2.5;
		auto Yer = [this, O](double X, double Zz, double Yw, double Pt) {
			FHitResult H;
			const FVector P = GV(X, 0, Zz);
			GetWorld()->LineTraceSingleByChannel(H, P + FVector(0, 0, 220), P - FVector(0, 0, 3000), ECC_Visibility);
			O->SetActorLocation((H.bBlockingHit ? FVector(H.ImpactPoint) : P) + FVector(0, 0, 90), false, nullptr, ETeleportType::TeleportPhysics);
			O->Bax(gd::UeYaw(Yw), Pt);
			O->Beden = FBeden();
		};
		auto S = [this](const TCHAR *Ad) { return [this, Ad] { Sekil(FString(TEXT("silah/")) + Ad); }; };
		FString Sc;
		if (FParse::Value(FCommandLine::Get(), TEXT("-Silah="), Sc, false)) { // seçilmiş silahlar əldə: beldə, nişanda, atəşdə, doldurmada
			TArray<FString> Fl;
			Sc.ParseIntoArray(Fl, TEXT(","));
			A.Add({ .1, [=, this] { G->Gece(false); O->CihazQoy(false); Yer(6, -12, .5, .02); } });
			for (const FString &F : Fl) {
				const FSilah *X = Silahlar::Hami().FindByPredicate([&](const FSilah &Q) { return F == Q.Fayl; });
				if (!X) {
					UE_LOG(LogTaktiki, Error, TEXT("silah yoxdur: %s"), *F);
					continue;
				}
				const FString Ad = X->Ad;
				const double Bs = X->Tek() ? 1.7 : X->doldur;
				auto Ck = [&](double Tt, const TCHAR *Q) { A.Add({ Z + Tt, [this, F, Q] { Sekil(FString::Printf(TEXT("elde/%s_%s"), *F, Q)); } }); };
				A.Add({ Z, [=] { O->Silahlandir({ Ad, TEXT("Glock 17") }, 9, 9, 9); } });
				Ck(.45, TEXT("1bel"));
				A.Add({ Z + .5, [=] { O->Sn.bNisan = true; } });
				Ck(1.35, TEXT("2nisan"));
				A.Add({ Z + 1.45, [=] { O->Sn.bAtes = true; } });
				Ck(1.5, TEXT("3ates"));
				A.Add({ Z + 1.7, [=] { O->Sn.bAtes = O->Sn.bNisan = false; } });
				if (X->surgulu || X->bPompa) Ck(1.45 + .48 * 60.0 / X->tempo, TEXT("4surgu"));
				const double D0 = X->surgulu || X->bPompa ? 1.75 + 60.0 / X->tempo : 1.95;
				A.Add({ Z + D0, [=] { O->Doldur(); } });
				Ck(D0 + Bs * .30, TEXT("5cixir"));
				Ck(D0 + Bs * .76, TEXT("6girir"));
				Z += D0 + Bs + .25;
			}
			A.Add({ Z, [this] { Hesabat(TEXT("elde")); Bitir(); } });
			return;
		}
		A.Add({ .1, [=, this] { G->Gece(false); Yer(6, -12, .5, 0); } });
		static const TCHAR *Sl[] = { TEXT("M4A1") };
		for (const TCHAR *X : Sl) {
			A.Add({ Z, [=, this] { O->Silahlandir({ X, TEXT("P38") }, 9, 9, 9); } });
			A.Add({ Z + .7, [=, this] { Sekil(FString::Printf(TEXT("silah/%s_1bel"), X)); } });
			A.Add({ Z + .8, [=] { O->Sn.bNisan = true; } });
			A.Add({ Z + 1.9, [=, this] { Sekil(FString::Printf(TEXT("silah/%s_2nisan"), X)); } });
			A.Add({ Z + 2.0, [=] { O->Sn.bAtes = true; } });
			A.Add({ Z + 2.05, [=, this] { Sekil(FString::Printf(TEXT("silah/%s_3ates"), X)); } });
			A.Add({ Z + 2.15, [=] { O->Sn.bAtes = O->Sn.bNisan = false; } });
			A.Add({ Z + 2.75, [=, this] { Sekil(FString::Printf(TEXT("silah/%s_4surgu"), X)); } });
			A.Add({ Z + 3.6, [=] { O->Doldur(); } });
			A.Add({ Z + 4.5, [=, this] { Sekil(FString::Printf(TEXT("silah/%s_5daraq"), X)); } });
			Z += 7;
		}
		A.Add({ Z, [=] { O->Silahlandir({ TEXT("M4A1"), TEXT("P38") }, 9, 9, 9); } });
		A.Add({ Z + 1, [=, this] { O->QumbaraAt(false); } });
		A.Add({ Z + 1.45, S(TEXT("q0_atis")) });
		const double Q = Z + 1.56 + 4;
		A.Add({ Q + .05, S(TEXT("q1_005")) });
		A.Add({ Q + .2, S(TEXT("q2_020")) });
		A.Add({ Q + .6, S(TEXT("q3_060")) });
		A.Add({ Q + 2, S(TEXT("q4_200")) });
		Z = Q + 3;
		// böyük partlayış: 24 m qabaqda
		auto On = [=](double M) { return O->Goz() / METR + O->GetActorForwardVector() * M + FVector(0, 0, -1.4); };
		A.Add({ Z, [=, this] { Yer(-3, 24, 0, .03); } });
		A.Add({ Z + .8, [=, this] { Partlayis::Partlat(GetWorld(), On(26), 7, 0, 0, nullptr); } });
		A.Add({ Z + .85, S(TEXT("p1_005")) });
		A.Add({ Z + 1.0, S(TEXT("p2_020")) });
		A.Add({ Z + 1.5, S(TEXT("p3_070")) });
		A.Add({ Z + 3, S(TEXT("p4_220")) });
		A.Add({ Z + 7, S(TEXT("p5_620")) });
		Z += 8;
		A.Add({ Z, [=, this] { AEffekt::Al(this)->Yandir(On(13) + FVector(0, 4, 0), 1, 40); AEffekt::Al(this)->Perde(On(14) - FVector(0, 5, 0)); } });
		A.Add({ Z + 5, S(TEXT("t1_yanma")) });
		A.Add({ Z + 14, S(TEXT("t2_perde")) });
		A.Add({ Z + 15, [=, this] { G->Gece(true); O->CihazQoy(false); } });
		A.Add({ Z + 18, S(TEXT("t3_gece")) });
		A.Add({ Z + 18.2, [=] { O->CihazQoy(true); } });
		A.Add({ Z + 20, S(TEXT("t4_gece_cihaz")) });
		A.Add({ Z + 20.2, [=, this] { O->CihazQoy(false); Partlayis::Partlat(GetWorld(), On(30), 3, 0, 0, nullptr); } });
		A.Add({ Z + 20.3, S(TEXT("t5_gece_partlayis")) });
		A.Add({ Z + 21, S(TEXT("t6_gece_partlayis")) });
		A.Add({ Z + 22, [=, this] { Hesabat(TEXT("silah")); Bitir(); } });
		A.Sort([](const FAn &x, const FAn &y) { return x.T < y.T; });
	}
	while (No + 1 < A.Num() && A[No + 1].T <= T) A[++No].F();
}

/// Yıxılma yoxlaması: 4 düşmənin yanına keçir, atır və yıxılmanın üç anını çəkir (0, 1 gündüz; 2, 3 gecə, cihazla)
void ASinaq::Olum(float Dt) {
	AOyuncu *O = G->Oyuncu();
	AEsger::bKor = true;
	O->Sn.bAtes = false;
	if (!Hd.IsValid()) {
		if (T < 2) return;
		if (++No >= 4) {
			Bitir();
			return;
		}
		if (AMuhit::Al(GetWorld())->Gecedir() != (No >= 2)) G->Gece(No >= 2);
		O->CihazQoy(No >= 2);
		O->Beden = FBeden();
		for (ACanli *K : ACanli::Hami(GetWorld())) {
			AEsger *E = Cast<AEsger>(K);
			if (!E || E->Teref != 1 || !E->Sagdir() || E->Hal() == AEsger::YERDE) continue;
			for (int32 I = 0; I < 12 && !Hd.IsValid(); I++) {
				const double A = I * UE_DOUBLE_PI / 6;
				const FVector P = E->GetActorLocation() + FVector(FMath::Cos(A), FMath::Sin(A), 0) * 480;
				FHitResult H, H2;
				if (GetWorld()->LineTraceSingleByChannel(H, P + FVector(0, 0, 60), E->Merkez(), KANAL_BAXIS) || !GetWorld()->LineTraceSingleByChannel(H2, P + FVector(0, 0, 60), P - FVector(0, 0, 300), ECC_Visibility)) continue;
				if (FMath::Abs(H2.ImpactPoint.Z - E->Ayaq().Z) > 40) continue;
				O->SetActorLocation(FVector(H2.ImpactPoint) + FVector(0, 0, 92), false, nullptr, ETeleportType::TeleportPhysics);
				Hd = E;
			}
			if (Hd.IsValid()) break;
		}
		T = 0;
		Kadr = 0;
		return;
	}
	const FVector Hf = Hd->Sagdir() && T < 3 ? Hd->Merkez() : Hd->GetMesh()->GetBoneLocation(Hd->GetMesh()->GetBoneName(0));
	const FRotator R = (Hf - O->Goz()).Rotation();
	O->Bax(R.Yaw, FMath::DegreesToRadians(R.Pitch));
	O->Sn.bNisan = T < 2.2;
	O->Sn.bAtes = T > 1.2 && T < 2.0;
	const double Anlar[3] = { 1.75, 2.4, 5.2 };
	if (Kadr < 3 && T > Anlar[Kadr]) {
		UE_LOG(LogTaktiki, Display, TEXT("ölüm %d_%d: sağ %d hal %d çanaq hündürlüyü %.0f sm"), No, Kadr, Hd->Sagdir(), int32(Hd->Hal()), Hd->GetMesh()->GetBoneLocation(Hd->GetMesh()->GetBoneName(0)).Z - Hd->Ayaq().Z);
		Sekil(FString::Printf(TEXT("olum/o%d_%d"), No, Kadr++));
	}
	if (T > 5.8) {
		Hd = nullptr;
		T = 2;
	}
}

void ASinaq::Foto(float Dt) {
	static const FNokte N[] = { // Godot koordinatı və bucağı
		{ TEXT("1_qapi_gunduz"), -3, 0, 24, 0, .02, false, false, false, false, 7 },
		{ TEXT("2_heyet_gunduz"), 6, 0, -12, .5, 0, false, false, false, false, 5 },
		{ TEXT("3_nisan_gunduz"), -10, 0, -30, .9, 0, false, false, false, true, 5 },
		{ TEXT("4_mese_gunduz"), -30, 0, 60, -.5, .03, false, false, false, false, 5 },
		{ TEXT("5_qapi_gece_goz"), -3, 0, 24, 0, .02, true, false, false, false, 6 },
		{ TEXT("6_qapi_gece_cihaz"), -3, 0, 24, 0, .02, true, true, false, false, 5 },
		{ TEXT("7_heyet_gece_lazer"), 6, 0, -12, .5, 0, true, true, true, false, 5 },
		{ TEXT("8_heyet_gece_goz"), 6, 0, -12, .5, 0, true, false, false, false, 5 },
		{ TEXT("9_bunker_gece_cihaz"), -24, 0, -14, .9, 0, true, true, true, true, 5 },
		{ TEXT("10_otaq_gece"), -26.5, 0, -57.2, .85, -.05, true, false, false, false, 5 },
		{ TEXT("11_kazarma_gece"), 24.6, 0, -65.6, -1.1, -.06, true, false, false, false, 5 },
		{ TEXT("12_konteyner_gunduz"), 12, 0, -40, .75, 0, false, false, false, false, 6 },
		{ TEXT("13_qulle_gunduz"), -37, 0, -14, .55, .12, false, false, false, false, 5 },
		{ TEXT("14_ot_gunduz"), -14, 0, 21, .5, -.16, false, false, false, false, 5 },
	};
	AOyuncu *O = G->Oyuncu();
	if (No >= 0) {
		if (T > 2.5) Vaxtlar.Add(Dt);
		if (!bSekil && T > N[No].Muddet - .4) {
			bSekil = true;
			Sekil(N[No].Ad);
		}
		O->Bax(gd::UeYaw(N[No].Yaw), N[No].Pitch);
		if (T < N[No].Muddet) return;
		Hesabat(N[No].Ad);
	}
	if (++No >= int32(UE_ARRAY_COUNT(N))) {
		Bitir();
		return;
	}
	T = 0;
	bSekil = false;
	const FNokte &X = N[No];
	if (AMuhit::Al(GetWorld())->Gecedir() != X.bGece) G->Gece(X.bGece);
	O->CihazQoy(X.bCihaz);
	O->LazerQoy(X.bLazer ? 2 : 0);
	O->Sn.bNisan = X.bNisan;
	O->Beden = FBeden();
	FHitResult H;
	const FVector P = GV(X.X, X.Y, X.Z);
	GetWorld()->LineTraceSingleByChannel(H, P + FVector(0, 0, 220), P - FVector(0, 0, 3000), ECC_Visibility);
	O->SetActorLocation((H.bBlockingHit ? FVector(H.ImpactPoint) : P) + FVector(0, 0, 90), false, nullptr, ETeleportType::TeleportPhysics);
}

/// Cari xəritənin baxış nöqtələri (Godot koordinatı)
void ASinaq::Gez(float Dt) {
	struct FG { const TCHAR *Ad; double X, Y, Z, Yaw, Pitch; EGun Gun; bool bNisan = false; const TCHAR *Silah = nullptr; };
	constexpr double P = UE_DOUBLE_PI;
	static const TArray<FG> Kend = {
		{ TEXT("k01_bag"), -104, 0, 33, -P * .5, 0, EGun::Gunduz }, { TEXT("k02_qerb_kuce"), -82, 0, 6.5, -1.45, .02, EGun::Gunduz }, { TEXT("k03_merkez"), -9, 0, 3, -1.15, .02, EGun::Gunduz }, { TEXT("k04_mekteb"), 15, 0, -4, 0, .03, EGun::Gunduz },
		{ TEXT("k05_mekteb_ic"), 15, 0, -25.5, .1, 0, EGun::Gunduz }, { TEXT("k06_dehliz"), 5, 0, -32, -P * .5, 0, EGun::Gunduz }, { TEXT("k07_iki_mertebe"), -25, 0, 2.5, -.35, .08, EGun::Gunduz }, { TEXT("k08_qalereya"), -18, 4.6, -5.4, -P, -.08, EGun::Gunduz }, { TEXT("k09_simal"), 42, 0, -46, P * .42, .02, EGun::Gunduz }, { TEXT("k10_heyet"), -30, 0, 10, 2.2, 0, EGun::Gunduz },
		{ TEXT("k11_ev_ic"), -41, 0, -5, -.6, -.03, EGun::Gunduz }, { TEXT("k12_yagis_kuce"), 3, 0, 9, .2, .02, EGun::Yagis }, { TEXT("k13_yagis_mekteb"), 15, 0, -9, P * .95, 0, EGun::Yagis }, { TEXT("k14_yagis_ic"), 9, 0, -26, P * .9, 0, EGun::Yagis }, { TEXT("k15_gece_cihaz"), -84, 0, 18, -1.5, 0, EGun::Gece }, { TEXT("k16_gece_kuce"), -40, 0, 5, -1.5, .02, EGun::Gece }, { TEXT("k17_cixis"), -2, 0, 84, 2.9, 0, EGun::Gunduz },
	};
	static const TArray<FG> Korpu = {
		{ TEXT("o01_pusqu"), -66, 0, -14, -.9, -.05, EGun::Gunduz }, { TEXT("o02_korpu_qerb"), -30, 0, -36.5, -1.5, .02, EGun::Gunduz }, { TEXT("o03_korpu_ustu"), -14, 0, -40, -P * .5, 0, EGun::Gunduz }, { TEXT("o04_sahil"), -13, 0, -22, -.7, .05, EGun::Gunduz }, { TEXT("o05_cay"), 3, 0, -62, P, 0, EGun::Gunduz }, { TEXT("o06_menteqe"), 22, 0, -40, -P * .5, .02, EGun::Gunduz },
		{ TEXT("o07_menteqe_ic"), 53, 0, -50, 1.3, 0, EGun::Gunduz }, { TEXT("o08_snayper"), -190, 0, 165, -.845, -.10, EGun::Gunduz }, { TEXT("o09_snayper_optika"), -190, 0, 165, -.845, -.125, EGun::Gunduz, true, TEXT("AWM") }, { TEXT("o10_xaraba"), -46, 0, -58, 1.1, 0, EGun::Gunduz }, { TEXT("o11_seher_pusqu"), -66, 0, -14, -.9, -.03, EGun::Seher }, { TEXT("o12_seher_korpu"), -34, 0, -40, -P * .5, .03, EGun::Seher }, { TEXT("o13_seher_cay"), -12, 0, -20, -.5, .02, EGun::Seher }, { TEXT("o14_serq_yol"), 84, 0, -43, P * .55, .02, EGun::Seher },
	};
	static const TArray<FG> Baza = {
		{ TEXT("b01_qurub_qapi"), -3, 0, 24, 0, .02, EGun::Qurub }, { TEXT("b02_qurub_heyet"), 6, 0, -12, .5, .02, EGun::Qurub }, { TEXT("b03_qurub_qerb"), 30, 0, -34, 1.5, .03, EGun::Qurub }, { TEXT("b04_seher"), -3, 0, 24, 0, .02, EGun::Seher }, { TEXT("b05_yagis"), -3, 0, 12, 0, .02, EGun::Yagis }, { TEXT("b06_gunduz"), -3, 0, 24, 0, .02, EGun::Gunduz },
	};
	static const TArray<FG> Susa = {
		{ TEXT("s01_dere"), -74, 0, 108, -.6, .25, EGun::Seher }, { TEXT("s02_etek"), -56, 0, 66, -.9, .30, EGun::Seher }, { TEXT("s03_cigir"), -22, 0, 54, -1.35, .10, EGun::Seher }, { TEXT("s04_menzere"), 8, 0, 44, P * .9, -.12, EGun::Seher }, { TEXT("s05_pille"), 37, 0, 64, 0, .45, EGun::Seher },
		{ TEXT("s06_duz"), 14, 0, 33, .15, .02, EGun::Seher }, { TEXT("s07_senger"), -20, 0, 14, 2.7, -.05, EGun::Seher }, { TEXT("s08_giris"), 3, 0, -6, .1, .03, EGun::Gunduz }, { TEXT("s09_kuce"), 24, 0, -35.5, P * .5, .02, EGun::Gunduz }, { TEXT("s10_meydan"), 16, 0, -55, .95, .08, EGun::Gunduz },
		{ TEXT("s11_mescid"), -12, 0, -65, P * .5, .22, EGun::Gunduz }, { TEXT("s12_bulaq"), 12, 0, -63, -P * .5, .04, EGun::Gunduz }, { TEXT("s13_qapi"), 1, 0, -98, 0, .10, EGun::Gunduz }, { TEXT("s14_simal_kuce"), -24, 0, -94.5, P * .5, .03, EGun::Gunduz }, { TEXT("s15_heyet"), -31, 0, -21, .9, .02, EGun::Gunduz }, { TEXT("s16_ev_ic"), 16, 0, -23.5, .6, 0, EGun::Gunduz },
	};
	const FString Xr = GetWorld()->GetMapName();
	static const TArray<FG> N = [&] { // -Gez=k01,k17: yalnız adı bunlarla başlayan nöqtələr
		TArray<FG> L = Xr.EndsWith(TEXT("Kend")) ? Kend : Xr.EndsWith(TEXT("Korpu")) ? Korpu : Xr.EndsWith(TEXT("Susa")) ? Susa : Baza;
		FString S;
		TArray<FString> A;
		if (FParse::Value(FCommandLine::Get(), TEXT("GezYer="), S, false)) { // x,y,z,yaw,pitch,hava;...  istənilən nöqtədən baxış
			static TArray<FString> Ad;
			TArray<FG> Y;
			S.ParseIntoArray(A, TEXT(";"));
			Ad.Reserve(A.Num());
			for (const FString &X : A) {
				TArray<FString> E;
				X.ParseIntoArray(E, TEXT(","));
				if (E.Num() < 6) continue;
				Ad.Add(FString::Printf(TEXT("c%02d"), Y.Num()));
				Y.Add({ *Ad.Last(), FCString::Atod(*E[0]), FCString::Atod(*E[1]), FCString::Atod(*E[2]), FCString::Atod(*E[3]), FCString::Atod(*E[4]), EGun(FCString::Atoi(*E[5])) });
			}
			return Y;
		}
		if (FParse::Value(FCommandLine::Get(), TEXT("Gez="), S, false)) {
			S.ParseIntoArray(A, TEXT(","));
			L = L.FilterByPredicate([&](const FG &X) { return A.ContainsByPredicate([&](const FString &B) { return FString(X.Ad).StartsWith(B); }); });
		}
		return L;
	}();
	AOyuncu *O = G->Oyuncu();
	const double Md = No <= 0 ? 7 : 3.2;
	if (No >= 0) {
		if (T > 1.6) Vaxtlar.Add(Dt);
		if (!bSekil && T > Md - .35) {
			bSekil = true;
			Sekil(FString(TEXT("gez/")) + N[No].Ad);
		}
		O->Bax(gd::UeYaw(N[No].Yaw), N[No].Pitch);
		if (T < Md) return;
		Hesabat(N[No].Ad);
	}
	if (++No >= N.Num()) {
		Bitir();
		return;
	}
	T = 0;
	bSekil = false;
	const FG &X = N[No];
	AMuhit *M = AMuhit::Al(GetWorld());
	if (M->Gun != X.Gun) M->Qur(X.Gun);
	O->CihazQoy(FString(X.Ad).Contains(TEXT("cihaz")));
	if (X.Silah) O->Silahlandir({ X.Silah, TEXT("P38") }, 3, 2, 2);
	O->Sn.bNisan = X.bNisan;
	O->Beden = FBeden();
	O->SetActorLocation(G->YerTap(X.X, X.Z, X.Y) + FVector(0, 0, 92), false, nullptr, ETeleportType::TeleportPhysics);
}

/// Yol şəbəkəsi: -Yol=x,z;x,z;... hər nöqtədən sonrakına tam yol varmı, yoxdursa harada qırılır. -YolXerite: hər nöqtənin ətrafı (# yol yoxdur, . var)
void ASinaq::Yol() {
	if (T < 2) return;
	FString S;
	FParse::Value(FCommandLine::Get(), TEXT("Yol="), S, false);
	TArray<FString> A;
	S.ParseIntoArray(A, TEXT(";"));
	TArray<FVector> N;
	for (const FString &X : A) {
		FString B, C;
		if (X.Split(TEXT(","), &B, &C)) N.Add(G->YerTap(FCString::Atod(*B), FCString::Atod(*C)));
	}
	if (auto *Nv = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()); Nv && FParse::Param(FCommandLine::Get(), TEXT("YolXerite"))) {
		if (const auto *R = Cast<ARecastNavMesh>(Nv->GetDefaultNavDataInstance(FNavigationSystem::DontCreate))) UE_LOG(LogTaktiki, Display, TEXT("TOR xana %.1f x %.1f, radius %.0f, hündürlük %.0f, pillə %.0f, parça %.0f"), R->GetCellSize(ENavigationDataResolution::Default), R->GetCellHeight(ENavigationDataResolution::Default), R->AgentRadius, R->AgentHeight, R->GetAgentMaxStepHeight(ENavigationDataResolution::Default), R->TileSizeUU);
		for (int32 I = 0; I < N.Num(); I++) {
			UE_LOG(LogTaktiki, Display, TEXT("TOR %s, 20 x 12 m, sol yuxarı künc şimal-qərb"), *A[I]);
			for (double Z = -6; Z <= 6; Z += .5) {
				FString L;
				for (double X = -10; X <= 10; X += .25) {
					FNavLocation Nl;
					L += Nv->ProjectPointToNavigation(N[I] + GV(X, 0, Z), Nl, FVector(8, 8, 120)) ? TEXT(".") : TEXT("#");
				}
				UE_LOG(LogTaktiki, Display, TEXT("TOR %s"), *L);
			}
		}
	}
	for (int32 I = 0; I + 1 < N.Num(); I++) {
		const UNavigationPath *P = UNavigationSystemV1::FindPathToLocationSynchronously(GetWorld(), N[I], N[I + 1], G->Oyuncu());
		const bool bV = P && P->IsValid();
		const FVector E = bV && P->PathPoints.Num() ? P->PathPoints.Last() : N[I];
		UE_LOG(LogTaktiki, Display, TEXT("YOL %s -> %s: %s, son (%.1f, %.1f, %.1f), uzunluq %.0f m, yer y %.1f"), *A[I], *A[I + 1], !bV ? TEXT("YOXDUR") : P->IsPartial() ? TEXT("YARIMÇIQ") : TEXT("tam"), E.X / METR, E.Z / METR, E.Y / METR, bV ? P->GetPathLength() / METR : 0, N[I].Z / METR);
	}
	Bitir();
}

/// Hava şəkli: 1.6 km hündürlükdən dar bucaqla, demək olar ki, ortoqonal
void ASinaq::Plan() {
	const FString Xr = G->S->Xerite;
	if (No < 0) {
		No = 0;
		const FVector P = Ssenariler::PlanYeri(Xr);
		ACameraActor *K = GetWorld()->SpawnActor<ACameraActor>(GV(P.X, 1600, P.Y), FRotator(-90, -90, 0));
		const FIntPoint E = GetWorld()->GetGameViewport()->Viewport->GetSizeXY();
		K->GetCameraComponent()->SetFieldOfView(float(FMath::RadiansToDegrees(2 * FMath::Atan(P.Z * .5 * E.X / E.Y / 1600))));
		K->GetCameraComponent()->bConstrainAspectRatio = false;
		GetWorld()->GetFirstPlayerController()->SetViewTarget(K);
		GetWorld()->GetFirstPlayerController()->GetHUD()->bShowHUD = false;
		AMuhit *M = AMuhit::Al(GetWorld());
		M->Qur(EGun::Gunduz);
		M->Duman->SetVisibility(false);
		G->Oyuncu()->SetActorHiddenInGame(true);
	}
	if (T > 9 && !bSekil) {
		bSekil = true;
		Sekil(TEXT("plan_") + Xr);
	}
	if (T > 10) Bitir();
}

/// Silah modelləri: sağdan, arxa-yuxarıdan və nişan xətti boyunca üç şəkil. -Silah=mp5,g3 seçir
void ASinaq::Vitrin() {
	static ACameraActor *K = nullptr;
	const FVector Mr(0, 3000, 900);
	if (!VtAd.Num()) {
		FString L;
		if (FParse::Value(FCommandLine::Get(), TEXT("-Silah="), L, false)) L.ParseIntoArray(VtAd, TEXT(","));
		else
			for (const FSilah &X : Silahlar::Hami()) VtAd.Add(X.Fayl);
		K = GetWorld()->SpawnActor<ACameraActor>();
		K->GetCameraComponent()->bConstrainAspectRatio = false;
		GetWorld()->GetFirstPlayerController()->SetViewTarget(K);
		GetWorld()->GetFirstPlayerController()->GetHUD()->bShowHUD = false;
		G->Oyuncu()->SetActorHiddenInGame(true);
		G->Oyuncu()->CihazQoy(false);
		AMuhit::Al(GetWorld())->Qur(EGun::Gunduz);
	}
	const int32 Ad = No / 3, Gr = No % 3;
	if (No >= 0 && T > (No < 3 && Gr == 0 ? 6 : .55) && !bSekil) {
		bSekil = true;
		Sekil(FString::Printf(TEXT("vitrin/%s_%d"), *VtAd[Ad], Gr));
	}
	if (No >= 0 && T < (No < 3 && Gr == 0 ? 6.2 : .75)) return;
	T = 0;
	bSekil = false;
	if (++No >= VtAd.Num() * 3) {
		Bitir();
		return;
	}
	const FString &F = VtAd[No / 3];
	static FBox Qt;
	if (No % 3 == 0) {
		for (AActor *A : Vt) A->Destroy();
		Vt.Reset();
		auto *Gv = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Silah/%s_govde.%s_govde"), *F, *F));
		if (!Gv) {
			UE_LOG(LogTaktiki, Error, TEXT("vitrin: %s yoxdur"), *F);
			No += 2;
			return;
		}
		Qt = Gv->GetBoundingBox();
		for (const TCHAR *H : { TEXT("govde"), TEXT("surgu"), TEXT("daraq"), TEXT("tetik"), TEXT("cekme") }) {
			auto *M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Silah/%s_%s.%s_%s"), *F, H, *F, H), nullptr, LOAD_NoWarn | LOAD_Quiet);
			if (!M) continue;
			const UStaticMeshSocket *Sk = Gv->FindSocket(FName(*(FString(TEXT("p_")) + H)));
			auto *A = GetWorld()->SpawnActor<AStaticMeshActor>(Mr + (Sk ? Sk->RelativeLocation : FVector::ZeroVector), FRotator::ZeroRotator);
			A->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			A->GetStaticMeshComponent()->SetStaticMesh(M);
			Vt.Add(A);
		}
	}
	const FVector O = Mr + Qt.GetCenter();
	const double L = Qt.GetSize().Y;
	FVector P = O + FVector(L * 1.75, 0, L * .12);
	double Fv = 36;
	if (No % 3 == 1) P = Mr + FVector(-L * .55, Qt.Max.Y + L * .45, L * .42), Fv = 42;
	if (No % 3 == 2) {
		const FSilah *Sl = Silahlar::Hami().FindByPredicate([&](const FSilah &X) { return F == X.Fayl; });
		P = Mr + FVector(0, Sl ? Sl->goz * 100 : 25, Sl ? Sl->nh * 100 : 5), Fv = 40;
	}
	K->SetActorLocationAndRotation(P, No % 3 == 2 ? FRotator(0, -90, 0) : (O - P).Rotation());
	K->GetCameraComponent()->SetFieldOfView(float(Fv));
}

void ASinaq::Menyu() {
	UTaktikiGi *Gi = G->GetGameInstance<UTaktikiGi>();
	struct FA { double T; EMenyu S; int32 Sec; const TCHAR *Ad; };
	static const FA A[] = { { 6, EMenyu::ANA, 0, TEXT("ana") }, { 8, EMenyu::SECIM, 0, TEXT("secim0") }, { 10, EMenyu::SECIM, 1, TEXT("secim1") }, { 12, EMenyu::SECIM, 2, TEXT("secim2") }, { 14, EMenyu::SECIM, 6, TEXT("secim6") }, { 16, EMenyu::AYAR, 0, TEXT("ayar") }, { 18, EMenyu::SILAHXANA, 1, TEXT("silahxana0") }, { 20, EMenyu::SILAHXANA, 1, TEXT("silahxana2") }, { 22, EMenyu::SILAHXANA, 1, TEXT("silahxana3") }, { 24, EMenyu::SILAHXANA, 1, TEXT("silahxana5") }, { 26, EMenyu::ONLAYN, 0, TEXT("onlayn1") }, { 28, EMenyu::ONLAYN, 100, TEXT("onlayn2") }, { 30, EMenyu::YUKLE, 1, TEXT("yukle") } };
	for (int32 I = 0; I < int32(UE_ARRAY_COUNT(A)); I++) {
		if (I > No && T > A[I].T) {
			No = I;
			Gi->Secilen = A[I].Sec;
			Gi->Rejim = A[I].S != EMenyu::ONLAYN ? 0 : A[I].Sec >= 100 ? 2 : 1;
			if (A[I].S == EMenyu::SILAHXANA) {
				static const TCHAR *Sl[] = { TEXT("AK-12"), TEXT("PKM"), TEXT("SVD"), TEXT("RPG-7") };
				Gi->Sinif = A[I].Ad[FCString::Strlen(A[I].Ad) - 1] - TCHAR('0');
				Gi->Silah = Sl[(I - 6) % 4];
			}
			Gi->Ac(A[I].S);
			bSekil = false;
		}
	}
	if (No >= 0 && !bSekil && T > A[No].T + 1.3) {
		bSekil = true;
		FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(Qovluq / TEXT("menyu/") + A[No].Ad + TEXT(".png")), true, false);
	}
	if (T > 32.5) Bitir();
}

/// Süni oyunçu: cari vəzifəni yerinə yetirir, gördüyü düşmənə atır. -Olmez: yaralanmır (vəzifə zəncirini axıra qədər yoxlamaq üçün)
void ASinaq::Doyus(float Dt) {
	const FUzunIs Uz_(TEXT("sınaq botu"));
	AOyuncu *O = G->Oyuncu();
	if (T > 2) Vaxtlar.Add(Dt);
	if (T > 2 && Dt > .05) UE_LOG(LogTaktiki, Display, TEXT("GECİKMƏ %.0f ms, T %.2f, kadr %llu, oyun %.0f, çəkiliş %.0f, RHI %.0f, GPU %.0f ms"), Dt * 1000, T, GFrameCounter, FPlatformTime::ToMilliseconds(GGameThreadTime), FPlatformTime::ToMilliseconds(GRenderThreadTime), FPlatformTime::ToMilliseconds(GRHIThreadTime), FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
	const bool bSeb = GetNetMode() != NM_Standalone, bEv = GetNetMode() != NM_Client;
	if (bOlmez)
		for (ACanli *K : ACanli::Hami(GetWorld()))
			if (K->bOyuncu && K->Sagdir()) K->Beden = FBeden(), K->Beden.bOlmez = true;
	UTaktikiGi *Gi = GetGameInstance<UTaktikiGi>();
	if (bSeb) { // yazışma: hərə öz növbəsində
		auto Anda = [&](double X) { return T > X && T - Dt <= X; };
		auto Tab = [&](EInputEvent E) { GetWorld()->GetFirstPlayerController()->InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport, FInputDeviceId::CreateFromInternalId(0), EKeys::Tab, E, 1, false, FPlatformTime::Cycles64())); };
		if (Anda(17.5)) Tab(IE_Pressed);
		if (Anda(18.5)) Tab(IE_Released);
		if (Anda(23.5)) Gi->YaziAc(false);
		if (Anda(24.5)) Gi->YaziBagla();
		if (!bEv && Anda(9)) { // müştərinin yeri serverdə qəbul olunurmu
			OnYer = O->GetActorLocation() - O->GetActorForwardVector() * 800;
			O->SetActorLocation(OnYer + FVector(0, 0, 20), false, nullptr, ETeleportType::TeleportPhysics);
		}
		if (!bEv && (Anda(9.05) || Anda(9.6) || Anda(10.5))) UE_LOG(LogTaktiki, Display, TEXT("ŞƏBƏKƏ yer fərqi %.1f m"), FVector::Dist2D(OnYer, O->GetActorLocation()) / 100);
		const double Nv = bEv ? 12 : 16;
		if (ATaktikiNezaret *C = Cast<ATaktikiNezaret>(GetWorld()->GetFirstPlayerController()); C && T > Nv && T - Dt <= Nv) C->ServerYazi(bEv ? TEXT("Salam, məni eşidirsən?") : TEXT("Bəli, yanındayam!"), !bEv);
	}
	AtesT -= Dt;
	auto &S = O->Sn;
	O->DurbinQoy(false);
	if (YukT < 0 && O->Qoyulan() > 0) YukT = 0; // qoyulmuş yük unudulmasın
	S.bAtes = S.bEl = S.bQac = false;
	const int32 Hi = G->S ? G->CariHedef() : -1;
	const FHedefT *Vz = Hi >= 0 ? &G->S->Hedefler[Hi] : nullptr;
	FVector Yer = Vz ? G->HedefYeri(Hi) : FVector::ZeroVector;
	if (Vz && Vz->Nov == EHedef::NISANLA && G->Sizma) { // bot axtarmağı bacarmır: qurğunun öz yerinə gedir
		double M = 1e18;
		for (const ASizma::FNis &X : G->Sizma->Nis)
			if (!X.bNis && !X.bVur && X.T.IsValid())
				if (const double D2 = FVector::DistSquared2D(X.T->GetActorLocation(), O->GetActorLocation()); D2 < M) M = D2, Yer = X.T->GetActorLocation();
	}
	double Uzaq = FVector::Dist2D(Yer, O->GetActorLocation()) / METR;
	// atəş hədəfi: düşmən, sonra maşın
	FVector Nis = FVector::ZeroVector;
	const AEsger *Nisanli = nullptr; // dəstənin nişanladığı ən yaxın düşmən
	for (const auto &X : G->Kesf)
		if (const AEsger *C = Cast<AEsger>(X.Key.Get()); C && C->Doyuscu() && C->Teref != O->Teref)
			if (!Nisanli || FVector::Dist2D(C->GetActorLocation(), O->GetActorLocation()) < FVector::Dist2D(Nisanli->GetActorLocation(), O->GetActorLocation())) Nisanli = C;
	double M = 1e9;
	for (ACanli *K : ACanli::Hami(GetWorld())) {
		const AEsger *E = Cast<AEsger>(K);
		if (K->Teref == O->Teref || (E ? !E->Doyuscu() : !K->Sagdir())) continue;
		const bool bZb = E && E->bZabit;
		const double X = FVector::Dist(K->Merkez(), O->Goz()) * (bZb ? .2 : 1);
		FHitResult H;
		const double Mk = O->Silah.Optikali() ? 60000 : 14000;
		if (X > Mk || X > M) continue;
		FVector Hr = K->Merkez();
		if (GetWorld()->LineTraceSingleByChannel(H, O->Goz(), Hr, KANAL_BAXIS) && (Hr = K->Goz(), GetWorld()->LineTraceSingleByChannel(H, O->Goz(), Hr, KANAL_BAXIS))) continue; // gövdə örtülüdür: başa
		M = X;
		Nis = Hr + (O->NisRejim == AOyuncu::N_TAM ? FVector::ZeroVector : K->GetVelocity() * (X / METR / (bZb ? .2 : 1) / 820)); // gedən hədəfin qabağına
	}
	if (Nis.IsZero() && Vz && Vz->Nov == EHedef::KARVAN)
		for (const AMasin *X : G->Masinlar) {
			if (!X || X->Zererli()) continue;
			const FVector P = X->GetActorLocation() + X->GetActorForwardVector() * 250 + FVector(0, 0, 110);
			FHitResult H;
			FCollisionQueryParams Q(NAME_None, false, O);
			if (GetWorld()->LineTraceSingleByChannel(H, O->Goz(), P, KANAL_GULLE, Q) && H.GetActor() != X) continue;
			if (FVector::Dist(P, O->Goz()) < 15000) Nis = P;
			break;
		}
	bool bDayanib = false; // karvan dayanıb, amma maşın görünmür: yanına get
	for (const AMasin *X : G->Masinlar) bDayanib |= X && X->bDayandi;
	// göz hədəfi görür, lülənin qabağı isə qaya kənarı ilə bağlıdır: 6 saniyə dəyməyibsə, bir az irəli get
	const int32 Dy = GetWorld()->GetSubsystem<UGulleSistemi>()->Stat.Deyen;
	if (Nis.IsZero() || Dy != SonD) NisT = 0;
	else if ((NisT += Dt) > 6 && Uzaq > 4) NisT = 0, KecT = 3;
	SonD = Dy;
	if ((KecT -= Dt) > 0) Nis = FVector::ZeroVector;
	if (G->TutQ > ATaktikiOyun::TUT_XEBER + 1 && !bTutS) bTutS = true, Sekil(FString::Printf(TEXT("doyus_%s_qalan"), G->S->Kod)); // ekranda "ətrafda qalan düşmən"
	if (static double QalT = 0; Vz && Vz->Nov == EHedef::MUDAFIE) { // yaxında gizlənən qalıbsa, oyunçu kimi özü axtarır
		QalT = Nis.IsZero() ? QalT + Dt : FMath::Min(QalT, 20.0);
		double Ym = 90 * METR;
		if (QalT > 25)
			for (const ACanli *C : ACanli::Hami(GetWorld()))
				if (const AEsger *E = Cast<AEsger>(C); E && E->Teref != O->Teref && E->Doyuscu() && !E->bIcerde)
					if (const double X = FVector::Dist2D(E->GetActorLocation(), O->GetActorLocation()); X < Ym) Ym = X, Yer = E->GetActorLocation(), Uzaq = FMath::Max(X / METR, 9.5);
	}
	if (bOlmez && !O->Patronda() && !O->Ehtiyat() && !O->Doldurur()) {
		UE_LOG(LogTaktiki, Display, TEXT("BOT patronu bitdi: T %.0f, mərhələ %d"), T, G->Merhele);
		O->KlientSursat();
	}
	if (!Nis.IsZero()) {
		const double Ms = FVector::Dist(Nis, O->Goz()) / METR;
		if (O->NisRejim == AOyuncu::N_EL && O->Silah.Optikali() && FMath::Abs(O->SifirM() - Ms) > 26) O->Sifirla(FMath::RoundToInt32(Ms / 50) * 50);
		const FRotator R = (Nis - O->Goz()).Rotation();
		const double Fy = FMath::FindDeltaAngleDegrees(O->GetActorRotation().Yaw, R.Yaw);
		O->Bax(O->GetActorRotation().Yaw + FMath::Clamp(Fy, -Dt * 160, Dt * 160), FMath::DegreesToRadians(R.Pitch));
		S.bNisan = true;
		S.Get = FVector2D::ZeroVector;
		if (O->Patronda() == 0 && !O->Doldurur()) O->Doldur();
		bool bHazir = true;
		if (O->Silah.Optikali()) { // uzaq atəş: çömbəl, nəfəsi tut, tor hədəfin üstünə düşəndə at
			S.Durus = Ms > 60 ? 1 : -1;
			S.bQac = FMath::Fmod(T, 9.0) < 5;
			bHazir = O->NisanXetasi(Nis) * Ms < (Ms > 60 ? .16 : .3);
		}
		if (!bHazir) AtesT = FMath::Max(AtesT, .03); // hazır olana qədər tətiyi gözlət
		if (FMath::Abs(Fy) < 1 && O->NisanK() > .95 && AtesT < .25) {
			S.bAtes = AtesT < 0;
			if (AtesT < -.22) AtesT = .5;
		}
	} else {
		S.bNisan = false;
		S.Get = FVector2D::ZeroVector;
		if (Cast<IElCat>(O->ElC()) && !(Vz && Vz->Nov == EHedef::MUDAFIE)) { // girov, sənəd
			S.bEl = true;
		} else if (YukT >= 0) { // yük qoyulub: uzaqlaş və partlat
			YukT += Dt;
			S.bQac = true;
			S.Get = FVector2D(0, 1);
			O->Bax((O->GetActorLocation() - Yer).Rotation().Yaw + 15 * FMath::Sin(T), 0);
			if (YukT > 5) {
				O->YukPartlat();
				YukT = -1;
			}
		} else if (Vz && Vz->Nov == EHedef::NISANLA && G->Sizma && G->Sizma->Nis.ContainsByPredicate([&](const ASizma::FNis &X) { // görünən qurğuya durbinlə bax
			if (X.bNis || X.bVur || !X.T.IsValid() || FVector::Dist(X.T->Merkez(), O->Goz()) > 1100 * METR || !ATexnika::Gorunur(GetWorld(), O->Goz(), X.T->Merkez(), O, X.T.Get())) return false;
			const FRotator R = (X.T->Merkez() - O->Goz()).Rotation();
			O->DurbinQoy(true);
			O->Bax(R.Yaw, FMath::DegreesToRadians(R.Pitch));
			return true;
		})) {
			S.Get = FVector2D::ZeroVector;
		} else if (Vz && ((Vz->Nov == EHedef::DAGIT && Uzaq < 3.3) || (Vz->Nov == EHedef::TEXNIKA && Uzaq < 4.4)) && O->YukSay > 0) {
			const FRotator R = (Yer - O->Goz()).Rotation();
			O->Bax(R.Yaw, FMath::DegreesToRadians(FMath::Min(R.Pitch, -12.0)));
			O->YukQoy();
			if (O->Qoyulan() > 0) YukT = 0;
		} else if (AQosun *Qs = AQosun::Al(this); Qs && Vz && Vz->Nov == EHedef::TUT && G->TutQ > ATaktikiOyun::TUT_XEBER && !Nisanli && (DestekT -= Dt) < 0) { // yalnız texnika qalıb: dəstək çağır
			DestekT = 20;
			for (const ATexnika *X : ATexnika::Hami(GetWorld()))
				if (X->Teref == 1 && X->Sagdir() && FVector::Dist2D(X->GetActorLocation(), Yer) < (Vz->R + 40) * METR) {
					for (int32 I = 0; I < AQosun::D_SAY && Qs->Say(Qs->Secilen) <= 0; I++) Qs->Novbeti();
					UE_LOG(LogTaktiki, Display, TEXT("BOT dəstək çağırır: %s, %s, alındı %d"), AQosun::DestekAd(Qs->Secilen), *X->Ad, Qs->Cagir(O, X->GetActorLocation()));
					Qs->Novbeti();
					break;
				}
		} else if (Vz && (Vz->Nov == EHedef::MUDAFIE || (Vz->Nov == EHedef::KARVAN && !bDayanib) || Vz->Nov == EHedef::OLDUR) && Uzaq < (Vz->Nov == EHedef::MUDAFIE ? 9 : 1e9)) {
			O->Bax(Vz->Nov == EHedef::MUDAFIE ? O->GetActorRotation().Yaw + Dt * 50 : (Yer - O->Goz()).Rotation().Yaw, FMath::DegreesToRadians(FMath::Clamp((Yer - O->Goz()).Rotation().Pitch, -12.0, 5.0)));
		} else if (Vz || G->Rejim == ATaktikiOyun::KOMANDA) {
			FVector Ht = Yer;
			const bool bAxtar = !Vz || Vz->Nov == EHedef::TEMIZLE;
			if (Vz && Vz->Nov == EHedef::TUT && G->TutQ > ATaktikiOyun::TUT_XEBER) { // dəstənin dediyi düşmənə get
				if (Nisanli) Ht = Nisanli->Ayaq();
			}
			if (Vz && Vz->Nov == EHedef::XILAS && G->Girov) Ht = G->Girov->Ayaq();
			if (bAxtar) {
				double Enk = 1e9;
				for (const ACanli *K : ACanli::Hami(GetWorld())) {
					const AEsger *E = Cast<AEsger>(K);
					const double Mf = FVector::Dist2D(K->GetActorLocation(), O->GetActorLocation());
					if (K->Teref != O->Teref && (E ? E->Doyuscu() : K->Sagdir()) && Mf < Enk) Enk = Mf, Ht = K->Ayaq();
				}
				if (Ht.Z - O->Ayaq().Z > 250 && Enk < 2200) Ht = O->Ayaq() + FRotator(0, 40 * FMath::Sin(T * .2), 0).RotateVector((O->Ayaq() - Ht).GetSafeNormal2D()) * 1500; // qüllənin dibindən görünmür: geri çəkil
			}
			FNavLocation Nl;
			auto *Ys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
			if (Ys && Ys->ProjectPointToNavigation(Ht, Nl, FVector(400, 400, 500))) Ht = Nl.Location;
			FVector Ist = Ht;
			if (const TArray<FVector> Y = YolTap(GetWorld(), O->Ayaq(), Ht, O); Y.Num() > 1) Ist = Y[FVector::Dist2D(Y[1], O->Ayaq()) < 40 && Y.Num() > 2 ? 2 : 1];
			const double Yw = (Ist - O->Ayaq()).Rotation().Yaw;
			O->Bax(O->GetActorRotation().Yaw + FMath::Clamp(FMath::FindDeltaAngleDegrees(O->GetActorRotation().Yaw, Yw), -Dt * 220.0, Dt * 220.0), Vz && (Vz->Nov == EHedef::SENED || Vz->Nov == EHedef::XILAS || Vz->Nov == EHedef::BAYRAQ) && Uzaq < 4 ? -.45 : 0);
			S.Get = FVector2D(0, 1);
			S.bQac = T > 1 && Uzaq > 25 && (!G->bHeyecan || G->Dusmen == 0);
			{ // çiyinlərin qabağı bağlıdırsa boş tərəfə sürüş (qapı küncləri)
				FCollisionQueryParams Q(NAME_None, false, O);
				auto Bagli = [&](double Yn) {
					FHitResult H;
					const FVector A = O->GetActorLocation() + O->GetActorRightVector() * Yn;
					return GetWorld()->SweepSingleByChannel(H, A, A + O->GetActorForwardVector() * 75, FQuat::Identity, ECC_WorldStatic, FCollisionShape::MakeSphere(9), Q);
				};
				const bool bSl = Bagli(-27), bSg = Bagli(27);
				if (bSl != bSg) S.Get = FVector2D(bSl ? .8 : -.8, .55);
			}
			if (O->GetVelocity().Size2D() < 30) { // ilişib: yana çıx
				if ((TixT += Dt) > 1.2) S.Get = FVector2D(FMath::Sin(T * .9) > 0 ? 1 : -1, -.3);
				if (TixT > 2.2) TixT = 0;
			}
			if (FVector::Dist2D(OnYer, O->GetActorLocation()) > 200) OnYer = O->GetActorLocation(), IlT = 0;
			else if ((IlT += Dt) > 9) { // 9 saniyə iki metr getməyib: yeri yaz və yolun növbəti nöqtəsinə keç
				IlT = 0;
				UE_LOG(LogTaktiki, Warning, TEXT("İLİŞDİ (%.1f, %.1f, %.1f) növbəti nöqtə (%.1f, %.1f) hədəf (%.1f, %.1f)"), O->Ayaq().X / 100, O->Ayaq().Y / 100, O->Ayaq().Z / 100, Ist.X / 100, Ist.Y / 100, Ht.X / 100, Ht.Y / 100);
				O->SetActorLocation(Ist + FVector(0, 0, 95) + (Ht - Ist).GetSafeNormal2D() * 30, false, nullptr, ETeleportType::TeleportPhysics);
			}
		}
	}
	// -EvDur: ev sahibi dayanıb durur, vəzifəni qoşulan oyunçu yerinə yetirir (çıxışa hər ikisi gedir)
	if (static const bool bDur = FParse::Param(FCommandLine::Get(), TEXT("EvDur")); bDur && bEv && bSeb && Vz && Vz->Nov != EHedef::CIX) {
		S.Get = FVector2D::ZeroVector;
		S.bAtes = S.bNisan = S.bEl = S.bQac = false;
		YukT = -1;
		if (O->YukSay < 2 && O->Qoyulan() > 0) O->YukPartlat();
	}
	if (bSeb && !bEv && T > 11 && T - Dt <= 11) O->QumbaraAt(false);
	if (bSeb && !bEv && T > 13 && T - Dt <= 13) O->QumbaraAt(true);
	// -Six: saniyədə bir şəkil və kadrın vəziyyəti (görüntü qüsuru axtarmaq üçün)
	if (static const bool bSix = FParse::Param(FCommandLine::Get(), TEXT("Six")); bSix && int32(T) != int32(T - Dt)) {
		UE_LOG(LogTaktiki, Display, TEXT("SIX %02d kadr %llu nişan %.2f basqı %.2f qan %.2f dt %.1f ms atəş %d"), int32(T), GFrameCounter, O->NisanK(), O->Basqi, O->Beden.Qan, Dt * 1000, S.bAtes);
		Sekil(FString::Printf(TEXT("six/s%02d"), int32(T)));
	}
	const int32 Sn = int32(T / 6);
	if (Sn > No) {
		No = Sn;
		Sekil(FString::Printf(TEXT("doyus_%s%s_%02d"), !bSeb ? TEXT("") : bEv ? TEXT("s_") : TEXT("m_"), G->S ? G->S->Kod : TEXT(""), Sn));
		int32 Hl[8] = {}, Ds = 0;
		for (ACanli *K : ACanli::Hami(GetWorld()))
			if (const AEsger *E = Cast<AEsger>(K); E && E->Sagdir()) {
				if (E->Teref != O->Teref) Hl[E->Hal()]++;
				else Ds++;
			}
		const auto &St = GetWorld()->GetSubsystem<UGulleSistemi>()->Stat;
		UE_LOG(LogTaktiki, Display, TEXT("döyüş %3.0f s: yer (%.0f, %.0f) qan %.2f mərhələ %d hədəfə %.0f m düşmən %d [növbə %d şübhə %d döyüş %d yerdə %d] dost %d atış %d dəyən %d dalğa %d maşın %d"), T, O->GetActorLocation().X / 100, O->GetActorLocation().Y / 100, O->Beden.Qan, G->Merhele, Uzaq, G->Dusmen, Hl[0], Hl[1], Hl[2], Hl[3], Ds, St.Atis, St.Deyen, G->Dalga, G->Masinlar.Num());
		if (G->Dusmen && G->Dusmen <= 5) { // kim qalıb, haradadır
			FString L;
			for (ACanli *K : ACanli::Hami(GetWorld()))
				if (const AEsger *E = Cast<AEsger>(K); E && E->Teref != O->Teref && E->Doyuscu()) L += FString::Printf(TEXT("  (%.0f, %.0f, h %.1f) hal %d sabit %d görür %d sürət %.1f"), E->Ayaq().X / METR, E->Ayaq().Y / METR, E->Ayaq().Z / METR, int32(E->Hal()), E->Sabitdir(), E->Gorur(), E->GetVelocity().Size2D() / METR);
			UE_LOG(LogTaktiki, Display, TEXT("qalanlar:%s"), *L);
			for (ACanli *K : ACanli::Hami(GetWorld())) // lap yaxındadır, amma bot onu görmür: arada nə var
				if (const AEsger *E = Cast<AEsger>(K); E && E->Teref != O->Teref && E->Doyuscu() && FVector::Dist(E->Merkez(), O->Goz()) < 30 * METR)
					for (const FVector &Hr : { E->Merkez(), E->Goz() }) {
						FHitResult H;
						const bool b = GetWorld()->LineTraceSingleByChannel(H, O->Goz(), Hr, KANAL_BAXIS);
						const UStaticMeshComponent *C = Cast<UStaticMeshComponent>(H.GetComponent());
						UE_LOG(LogTaktiki, Display, TEXT("YAXIN %s: göz %s hədəf %s, %s %s %s yer %s, duruş %d/%d, içində %d"), *E->GetName(), *O->Goz().ToCompactString(), *Hr.ToCompactString(), b ? TEXT("bağlı") : TEXT("açıq"), *GetNameSafe(H.GetActor()), C ? *GetNameSafe(C->GetStaticMesh()) : *GetNameSafe(H.GetComponent()), *H.ImpactPoint.ToCompactString(), O->Durus, E->Durus, H.bStartPenetrating);
					}
		}
		if (bSeb) {
			FString L;
			for (const APlayerState *P : G->PlayerArray)
				if (const ATaktikiHesab *H = Cast<ATaktikiHesab>(P)) L += FString::Printf(TEXT("  %s[k%d v%d h%d %.0f ms]"), *H->GetPlayerName(), H->Komanda, H->Oldurme, H->Olum, H->GetPingInMilliseconds());
			for (const ACanli *K : ACanli::Hami(GetWorld()))
				if (K->bOyuncu) L += FString::Printf(TEXT("  {%s (%.1f, %.1f) qan %.2f %s}"), *K->Ad, K->GetActorLocation().X / 100, K->GetActorLocation().Y / 100, K->Beden.Qan, K->Sagdir() ? TEXT("sağ") : TEXT("ölü"));
			int32 Qs = 0, Ys = 0;
			for (TActorIterator<AQumbara> I(GetWorld()); I; ++I) Qs++;
			for (TActorIterator<AYuk> I(GetWorld()); I; ++I) Ys++;
			L += FString::Printf(TEXT("  qumbara %d yük %d"), Qs, Ys);
			UE_LOG(LogTaktiki, Display, TEXT("ŞƏBƏKƏ %s hal %d rejim %d vaxt %.0f hesab %d:%d canlı %d%s"), bEv ? TEXT("server") : TEXT("müştəri"), int32(G->Hal), int32(G->Rejim), G->Vaxt, G->Xal[0], G->Xal[1], ACanli::Hami(GetWorld()).Num(), *L);
		}
	}
	if (G->Hal != ATaktikiOyun::GEDIR && T < Muddet) { // nəticə səhifəsi də yoxlanır
		if (NtT > 2 && Gi->Sehife() != EMenyu::NETICE) Gi->Ac(EMenyu::NETICE);
		if (NtT > 3.2 && !bSekil) bSekil = true, Sekil(FString::Printf(TEXT("doyus_%s%s_netice"), !bSeb ? TEXT("") : bEv ? TEXT("s_") : TEXT("m_"), G->S->Kod));
	}
	// -Davam: ev sahibi birinci oyundan sonra növbəti meydana keçir, qoşulan da arxasınca getməlidir
	if (static const bool bDavam = FParse::Param(FCommandLine::Get(), TEXT("Davam")); bDavam && Seans == 1 && NtT > 4 && T < Muddet) {
		if (bEv && !bKecdi) bKecdi = true, Gi->Basla(G->SNo >= 100 ? 100 + (G->SNo - 99) % 3 : (G->SNo + 1) % 6);
		return;
	}
	if (T > Muddet || NtT > 4) {
		UE_LOG(LogTaktiki, Display, TEXT("SINAQ nəticə %s: %s, mərhələ %d, vaxt %.0f s, qalan düşmən %d/%d, itki %d. %s"), G->S ? G->S->Kod : TEXT("-"), G->Hal == ATaktikiOyun::QELEBE ? TEXT("UĞUR") : (G->Hal == ATaktikiOyun::MEGLUB ? TEXT("MƏĞLUB") : TEXT("VAXT BİTDİ")), G->Merhele, G->Vaxt, G->Dusmen, G->DusmenSay, G->Itki, *G->Sebeb);
		Hesabat(TEXT("doyus"));
		Bitir();
	}
}
