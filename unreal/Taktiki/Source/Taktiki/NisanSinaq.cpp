// Nişan yoxlaması: xaç hədəfin üstündədir, güllə hara dəyir. Silahlar x məsafələr, ayaq üstə və çömbəlib.
// Açarlar: -Silahlar=AWM,M110 (hamısı: -Silahlar=hami)  -Atis=4  -Suretli (gedən hədəf)  -Ortuk (qabaqda alçaq divar)  -Termal
#include "Components/CapsuleComponent.h"
#include "Dunya.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/UObjectIterator.h"
#include "Misc/App.h"
#include "Esger.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Gulle.h"
#include "Oyuncu.h"
#include "Silah.h"
#include "Sinaq.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Texnika.h"
#include "TaktikiOyun.h"

void ASinaq::Nisanlar(float Dt) {
	AOyuncu *O = G->Oyuncu();
	if (!O) return;
	struct FHd { TWeakObjectPtr<AEsger> K; double M; FVector P; };
	struct FIs { FString Sl; int32 H; };
	struct FCm { int32 N = 0, Dey = 0, Ust = 0, UstD = 0; double Cem = 0, En = 0, Uz = 0; }; // Uz: nişanın həqiqi məsafəsi (təpənin üstündən uzağa düşə bilər)
	static TArray<FHd> Hl;
	static TArray<FIs> Isl;
	static TMap<FString, FCm> Cdv;
	static int32 Fz = 0, Cehd = 0, Is = -1, At = 0, Say = 4, Kohne = 0, Pisl = 0;
	static double FzT = 0, AtT = 0;
	static bool bUst = false; // atış anında xaç həqiqətən bədənin üstündə idi (4 sm pay ilə)
	static FString SonSl;
	static const bool bSur = FParse::Param(FCommandLine::Get(), TEXT("Suretli")), bOr = FParse::Param(FCommandLine::Get(), TEXT("Ortuk")), bTer = FParse::Param(FCommandLine::Get(), TEXT("Termal"));
	UWorld *W = GetWorld();
	UGulleSistemi *Gs = W->GetSubsystem<UGulleSistemi>();
	const ADunya *Dn = ADunya::Al(this);
	FzT += Dt;
	auto Yer = [&](double X, double Y, double &Z) {
		if (Dn) return Z = Dn->Hund(X, Y), true;
		FHitResult H;
		FCollisionQueryParams Q(NAME_None, false, O);
		if (!W->LineTraceSingleByChannel(H, FVector(X, Y, 60) * METR, FVector(X, Y, -40) * METR, KANAL_GULLE, Q) || Cast<ACanli>(H.GetActor()) || H.ImpactNormal.Z < .8) return false;
		Z = H.ImpactPoint.Z / METR;
		return true;
	};
	for (ACanli *K : ACanli::Hami(W))
		if (AEsger *E = Cast<AEsger>(K); E && E->IsActorTickEnabled() && Fz > 0) E->SetActorTickEnabled(false), E->GetCharacterMovement()->StopMovementImmediately();
	if (Fz == 0) {
		if (T < 2.5) return;
		UGulleSistemi::bSinaq = true;
		FParse::Value(FCommandLine::Get(), TEXT("-Atis="), Say);
		static const double Ms[] = { 50, 100, 200, 300, 400, 500, 600, 800, 1000 };
		const double R0 = Dn ? Dn->Doyus - 25 : 220;
		const FRandomStream Rn(7 + Cehd * 31);
		auto Hedefler = [&](const FVector &P, int32 Cm) { // P: yer (m)
			TArray<TPair<double, FVector>> L;
			const FVector A = P + FVector(0, 0, 1.05); // çömbələndə də görünsün
			for (const double M : Ms)
				for (int32 J = 0; J < Cm; J++) {
					const double B = Rn.FRandRange(0, UE_DOUBLE_TWO_PI), Xh = P.X + FMath::Cos(B) * M, Yh = P.Y + FMath::Sin(B) * M;
					double Zh;
					if (FMath::Abs(Xh) > R0 || FMath::Abs(Yh) > R0 || !Yer(Xh, Yh, Zh)) continue;
					FHitResult H;
					bool bAciq = true;
					for (const ECollisionChannel Kn : { KANAL_BAXIS, KANAL_GULLE })
						for (const FVector2D U : { FVector2D(0, .5), FVector2D(.6, 1.3) }) bAciq = bAciq && !W->LineTraceSingleByChannel(H, (A + FVector(0, 0, U.X)) * METR, FVector(Xh, Yh, Zh + U.Y) * METR, Kn, FCollisionQueryParams(NAME_None, true, O));
					if (!bAciq) continue;
					L.Add({ M, FVector(Xh, Yh, Zh) });
					break;
				}
			return L;
		};
		if (!Cehd || FzT < 0) { // müşahidə yeri; ağaclar və evlər yüklənəndən sonra hədəflər təzədən seçilir
			TArray<TPair<double, FVector>> Ey;
			FVector EyP = FVector::ZeroVector;
			for (int32 I = 0; I < 400; I++) {
				const double X = Rn.FRandRange(-R0, R0), Y = Rn.FRandRange(-R0, R0);
				double Z;
				if (!Yer(X, Y, Z) || W->OverlapAnyTestByChannel(FVector(X, Y, Z + 1.15) * METR, FQuat::Identity, KANAL_BAXIS, FCollisionShape::MakeSphere(70))) continue;
				if (const auto L = Hedefler(FVector(X, Y, Z), 10); L.Num() > Ey.Num() || (L.Num() == Ey.Num() && L.Num() && L.Last().Key > Ey.Last().Key)) Ey = L, EyP = FVector(X, Y, Z);
			}
			O->SetActorLocation(EyP * METR + FVector(0, 0, 90), false, nullptr, ETeleportType::TeleportPhysics);
			Cehd++, FzT = 0;
			return;
		}
		if (FzT < 3 || (Dn && !Dn->Sakit() && FzT < 20)) return;
		const FVector EyP = O->Ayaq() / METR;
		const auto Ey = Hedefler(EyP, 300);
		if (Ey.Num() < 6 && Cehd < 9) {
			UE_LOG(LogTaktiki, Display, TEXT("NİŞAN: yer yaramır (%d hədəf)"), Ey.Num());
			FzT = -1;
			return;
		}
		TArray<AEsger *> Kl;
		for (ACanli *K : ACanli::Hami(W))
			if (AEsger *E = Cast<AEsger>(K); E && E->Teref != O->Teref && E->Sagdir() && !E->bIcerde) Kl.Add(E);
		for (const auto &X : Ey) {
			if (!Kl.Num()) break;
			AEsger *E = Kl.Pop();
			E->SetActorLocationAndRotation(X.Value * METR + FVector(0, 0, E->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2), FRotator(0, (EyP - X.Value).Rotation().Yaw, 0), false, nullptr, ETeleportType::TeleportPhysics);
			Hl.Add({ E, X.Key, X.Value * METR });
		}
		UE_LOG(LogTaktiki, Display, TEXT("NİŞAN: yer (%.0f, %.0f, %.0f), %d hədəf, külək (%.1f, %.1f)"), EyP.X, EyP.Y, EyP.Z, Hl.Num(), Balistika::Kulek.X, Balistika::Kulek.Y);
		FString Sc = TEXT("AWM,M110,SVD,Mosin,M82A1,M4A1,AKM,HK416,PKM,MP5A3,Glock 17,M32,RPG-7");
		FParse::Value(FCommandLine::Get(), TEXT("-Silahlar="), Sc, false);
		TArray<FString> Sl;
		if (Sc == TEXT("hami")) for (const FSilah &X : Silahlar::Hami()) Sl.Add(X.Ad);
		else Sc.ParseIntoArray(Sl, TEXT(","));
		for (const FString &X : Sl) {
			const FSilah &S = Silahlar::S(X);
			const double Ust = S.Mermi == EMermi::Qirxliq ? 320 : S.Mermi == EMermi::Raket ? 420 : S.Optikali() ? 1e9 : S.Sinif == ESinif::Ov ? 60 : S.tapanca ? 110 : S.Sinif == ESinif::Pp ? 210 : S.Sinif == ESinif::Pulemyot ? 610 : 410;
			for (int32 I = 0; I < Hl.Num(); I++)
				if (Hl[I].M < Ust && (S.Mermi == EMermi::Gulle || Hl[I].M > 90) && (!S.Optikali() || Hl[I].M > 90)) Isl.Add({ X, I });
		}
		Fz = 1, FzT = 0;
		return;
	}
	if (Fz == 1) {
		if (FzT < 1) return;
		for (int32 I = 0; I < Hl.Num(); I++) {
			FHitResult H;
			FCollisionQueryParams Q(NAME_None, true, O);
			const bool b = W->LineTraceSingleByChannel(H, O->Goz(), Hl[I].K->Merkez(), KANAL_GULLE, Q);
			const bool bG = b && H.GetActor() == Hl[I].K.Get();
			UE_LOG(LogTaktiki, Display, TEXT("NİŞAN hədəf %.0f m (%.0f): %s %s"), Hl[I].M, FVector::Dist(O->Goz(), Hl[I].K->Merkez()) / METR, bG ? TEXT("görünür") : TEXT("BAĞLIDIR"), bG ? TEXT("") : *GetNameSafe(H.GetActor()));
			if (!bG) Isl.RemoveAll([I](const FIs &X) { return X.H == I; });
		}
		Fz = 2, FzT = 0, Is = 0, At = 0;
		Kohne = Gs->QeydN;
		if (bTer) O->IstilikQoy(true);
	}
	if (Fz == 3) return;
	if (static bool bRl = FParse::Param(FCommandLine::Get(), TEXT("Relyef")); bRl && Dn) { // uzaq torpağın kobud toru gülləni tutan yerlə nə qədər fərqlənir
		bRl = false;
		const auto &Tq = Qarabag::FTorpaq::Al();
		auto Tor = [&](const FVector2D &P, double Ad) {
			const double U = P.X / Ad, V = P.Y / Ad, I = FMath::Floor(U), J = FMath::Floor(V);
			auto Hh = [&](double a, double b) { return Tq.Yer(a * Ad, b * Ad, Ad) - Dn->H0; };
			return FMath::BiLerp(Hh(I, J), Hh(I + 1, J), Hh(I, J + 1), Hh(I + 1, J + 1), U - I, V - J);
		};
		const FRandomStream Rn(3);
		for (const double M : { 200.0, 400.0, 600.0, 800.0 }) {
			int32 Gor = 0, Yalan = 0, Gizli = 0;
			double Fr = 0;
			int32 Fn = 0;
			for (int32 I = 0; I < 500; I++) {
				const FVector2D A(Rn.FRandRange(-550, 550) + Dn->M0.X, Rn.FRandRange(-550, 550) + Dn->M0.Y), B = A + FVector2D(M, 0).GetRotated(Rn.FRandRange(0, 360));
				const double Za = Tor(A, 1.5) + 1.6, Zb = Tor(B, 1.5) + 1.2;
				bool b15 = true, bKb = true;
				for (double S = 8; S < M - 1 && (b15 || bKb); S += 3) {
					const FVector2D P = FMath::Lerp(A, B, S / M);
					const double Z = FMath::Lerp(Za, Zb, S / M), H1 = Tor(P, 1.5), H2 = Tor(P, S < 270 ? 1.5 : S < 540 ? 3 : 6);
					b15 = b15 && Z > H1, bKb = bKb && Z > H2;
					if (S > 270) Fr += FMath::Abs(H1 - H2), Fn++;
				}
				Gor += bKb, Yalan += bKb && !b15, Gizli += !bKb && b15;
			}
			UE_LOG(LogTaktiki, Display, TEXT("RELYEF %.0f m: ekranda görünən %d, onlardan güllə yolu bağlı %d; əksinə gizli %d; torun fərqi orta %.2f m"), M, Gor, Yalan, Gizli, Fn ? Fr / Fn : 0.0);
		}
	}
	static const TCHAR *Tx = FParse::Param(FCommandLine::Get(), TEXT("Tank")) ? TEXT("TANK") : FParse::Param(FCommandLine::Get(), TEXT("Pdm")) ? TEXT("PDM") : nullptr;
	if (Tx && Fz != 3) { // texnikanın topu: hər sursatla hər hədəfə iki atış
		static TWeakObjectPtr<ATexnika> Tk;
		static double Gz = 0;
		if (!Tk.IsValid()) {
			Tk = ATexnika::Yarat(W, Tx[0] == 'T' ? ETex::TANK : ETex::PDM, 0, FVector2D(O->GetActorLocation()) / METR, O->GetActorRotation().Yaw);
			for (TActorIterator<ATexnika> I(W); I; ++I) // sınaq zamanı başqa texnika atmasın
				if (*I != Tk.Get()) I->Destroy();
			for (ACanli *K : TArray<ACanli *>(ACanli::Hami(W)))
				if (AEsger *E = Cast<AEsger>(K); E && E->Teref != O->Teref && !Hl.ContainsByPredicate([E](const FHd &X) { return X.K == E; })) E->Destroy();
			Tk->Min(O);
			Is = At = 0, Kohne = Gs->QeydN, FzT = 0;
			return;
		}
		ATexnika *Tt = Tk.Get();
		const int32 Cm = Hl.Num() * 2;
		const auto *Pc = W->GetFirstPlayerController();
		if (Is < Tt->Srs.Num() && Tt->Srs[Is].Patron == "9M113") Is++, At = 0;
		if (Is >= Tt->Srs.Num() || !Pc) Tx = nullptr, Is = Isl.Num();
		else if (FHd &Hx = Hl[FMath::Min(At / 2, Hl.Num() - 1)]; At >= Cm || Hx.M < 90 || !Hx.K.IsValid()) {
			if (At >= Cm) Is++, At = 0;
			else At++;
			Gz = 0;
		} else {
			Tt->Sc = Is;
			Tt->Srs[Is].Say = FMath::Max(Tt->Srs[Is].Say, 2);
			O->Sn.bVar = O->Sn.bNisan = true;
			const FVector Hp = Hx.P + FVector(0, 0, 110);
			const FRotator Ist = (Hp - Pc->PlayerCameraManager->GetCameraLocation()).Rotation(), Var = Pc->PlayerCameraManager->GetCameraRotation();
			const double Gc = Tt->Boyutme * .25; // kameranın görüntüsü bir kadr gecikir: addım-addım yaxınlaşır
			Tt->Dondur(FMath::DegreesToRadians(FMath::FindDeltaAngleDegrees(Var.Yaw, Ist.Yaw)) * Gc, FMath::DegreesToRadians(Ist.Pitch - Var.Pitch) * Gc);
			Gz += Dt;
			if (O->Sn.bAtes) O->Sn.bAtes = false, AtT = T, Fz = 5;
			else if (Fz == 5) {
				if (Gs->QeydN != Kohne || T - AtT > 32) {
					FCm &C = Cdv.FindOrAdd(FString::Printf(TEXT("%s|%.0f"), *Tt->Srs[Is].Patron.ToString(), Hx.M));
					C.N++;
					const double F = Gs->QeydN != Kohne ? Gs->Qeyd.Last().Ferq : 99;
					C.Cem += F, C.En = FMath::Max(C.En, F), C.Dey += F < 1.5;
					if (F < 99) C.Uz = FMath::Max(C.Uz, Gs->Qeyd.Last().M);
					Kohne = Gs->QeydN;
					Fz = 2, At++, Gz = 0;
				}
			} else if (static int32 Yz = 0; ++Yz % 200 == 0 && Yz < 2000) {
				UE_LOG(LogTaktiki, Display, TEXT("NİŞAN texnika: kamera %.1f %.1f, istənilən %.1f %.1f, lülə %.1f %.1f, fərq %.1f mrad, nişan %.0f m, sürücü %d, can %.1f, tab %s"), Var.Yaw, Var.Pitch, Ist.Yaw, Ist.Pitch, Tt->LuleYonu().Rotation().Yaw, Tt->LuleYonu().Rotation().Pitch, Tt->LuleXeta() * 1000, Tt->NisanM, Tt->Surucu != nullptr, Tt->Can, *GetNameSafe(Pc->GetViewTarget()));
			} else if (Gz > 1 && Tt->LuleXeta() < .0006 && Tt->DolT <= 0) O->Sn.bAtes = true, Kohne = Gs->QeydN;
			else if (Gz > 25) {
				UE_LOG(LogTaktiki, Display, TEXT("NİŞAN texnika: lülə %.0f m hədəfə çatmır (%.1f mrad)"), Hx.M, Tt->LuleXeta() * 1000);
				At++, Gz = 0;
			}
		}
		return;
	}
	if (Is >= Isl.Num()) { // yekun
		Fz = 3;
		TMap<FString, int32> Nt;
		for (const auto &X : Cdv) {
			FString Sl, Ml;
			X.Key.Split(TEXT("|"), &Sl, &Ml);
			static const FSilah Top;
			const bool bTop = Balistika::Patronmu(*Sl);
			const FSilah &S = bTop ? Top : Silahlar::S(Sl);
			const double M = FCString::Atod(*Ml), Hd_ = bTop ? .3 + FMath::Max(M, X.Value.Uz) * .004 : (S.Mermi == EMermi::Gulle ? .08 + M * (S.moa * .000291 * 1.35 + .00025) : .5 + M * .012) * (S.Sinif == ESinif::Ov ? 4 : 1);
			const bool bPis = X.Value.En > Hd_;
			Pisl += bPis;
			UE_LOG(LogTaktiki, Display, TEXT("NİŞAN CƏDVƏL %-10s %5.0f m: fərq orta %.2f, ən çox %.2f m (hədd %.2f), hədəfə dəydi %d/%d, xaç bədəndə ikən %d/%d%s"), *Sl, M, X.Value.Cem / X.Value.N, X.Value.En, Hd_, X.Value.Dey, X.Value.N, X.Value.UstD, X.Value.Ust, bPis ? TEXT("  SƏHV") : TEXT(""));
		}
		UE_LOG(LogTaktiki, Display, TEXT("NİŞAN NƏTİCƏ: %s, %d sətir, səhv %d"), Pisl || !Cdv.Num() ? TEXT("PİS") : TEXT("YAXŞI"), Cdv.Num(), Pisl);
		Bitir();
		return;
	}
	const FIs &X = Isl[Is];
	FHd &H = Hl[X.H];
	AEsger *K = H.K.Get();
	if (!K) {
		Is++;
		return;
	}
	if (SonSl != X.Sl || (At == 0 && FzT < Dt * 1.5)) {
		SonSl = X.Sl;
		O->Silahlandir({ X.Sl, TEXT("P38") }, 3, 2, 2);
		if (O->NisRejim == AOyuncu::N_EL) Balistika::Kulek = FVector::ZeroVector, O->Sifirla(FMath::RoundToInt32(H.M / 50) * 50); // əl ilə: çarx hədəfin məsafəsində, külək yox
		O->Beden = FBeden();
	}
	if (bSur) { // yana gedən hədəf: 1.5-4 m/s
		const FVector Yn = FVector::CrossProduct(FVector::UpVector, (H.P - O->Ayaq()).GetSafeNormal2D());
		const double Tp = FMath::Fmod(T, 4.0), V = Tp < 2 ? 2.5 : -2.5, U = Tp < 2 ? Tp * 2.5 - 2.5 : 7.5 - Tp * 2.5; // sabit sürətlə sağa-sola
		const FVector Py = H.P + Yn * U * METR;
		K->GetCharacterMovement()->SetComponentTickEnabled(false);
		double Z = Py.Z / METR;
		Yer(Py.X / METR, Py.Y / METR, Z);
		K->SetActorLocation(FVector(Py.X, Py.Y, Z * METR + K->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2));
		K->GetCharacterMovement()->Velocity = Yn * V * METR;
		if (FHitResult Hq; W->LineTraceSingleByChannel(Hq, O->Goz(), K->Merkez(), KANAL_GULLE, FCollisionQueryParams(NAME_None, true, O)) && Hq.GetActor() != K && Fz == 2) return; // təpənin arxasındadır: gözlə
		if ((Tp > 1.0 && Tp < 2.05) || Tp > 3.0) { // dönməyə az qalıb: güllə uçana qədər istiqamət dəyişməsin
			if (Fz == 2) return;
		}
	}
	if (bOr) { // gözün qabağında alçaq divar: üstü nişan xəttindən 4 sm aşağıda
		static TWeakObjectPtr<AStaticMeshActor> Dv;
		if (!Dv.IsValid()) {
			Dv = W->SpawnActor<AStaticMeshActor>();
			Dv->SetMobility(EComponentMobility::Movable);
			Dv->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
			Dv->SetActorScale3D(FVector(.15, 1.6, .5));
		}
		const FVector Yn = (K->Merkez() - O->Goz()).GetSafeNormal();
		Dv->SetActorLocationAndRotation(O->Goz() + Yn * 110 - FVector(0, 0, 25 + 4), FRotator(0, Yn.Rotation().Yaw, 0));
	}
	auto &S = O->Sn;
	S.bVar = true;
	S.bNisan = true;
	S.Durus = At >= Say / 2 ? 1 : -1;
	const FRotator R = ((At % 2 || !FApp::CanEverRender() ? K->Merkez() : K->ZonaYeri(1).GetLocation()) - O->Goz()).Rotation();
	O->Bax(R.Yaw, FMath::DegreesToRadians(R.Pitch));
	if (S.bAtes) {
		S.bAtes = false;
		AtT = T;
		Fz = 4;
		return;
	}
	if (Fz == 4) { // nəticəni gözlə
		if (At == 0 && FApp::CanEverRender()) { // atəş anı və az sonra
			static int32 Kd = 0;
			static double Kt = -1;
			if (Kt != AtT) Kt = AtT, Kd = 0;
			if (const double Ks = T - AtT; (Kd == 0 && Ks > .05) || (Kd == 1 && Ks > .32)) Sekil(FString::Printf(TEXT("nisan/%s%s_%.0f_s%d"), bTer ? TEXT("t_") : TEXT(""), *X.Sl, H.M, Kd++));
			if (T - AtT < .5) return;
		}
		if (Gs->QeydN == Kohne && T - AtT < 9) return;
		FCm &C = Cdv.FindOrAdd(FString::Printf(TEXT("%s|%.0f"), *X.Sl, H.M));
		C.N++;
		if (Gs->QeydN == Kohne) {
			UE_LOG(LogTaktiki, Display, TEXT("NİŞAN %s %.0f m: atış qeydə düşmədi"), *X.Sl, H.M);
			C.En = 99;
		} else {
			const FAtisQeyd &Q = Gs->Qeyd.Last();
			C.Cem += Q.Ferq;
			C.En = FMath::Max(C.En, Q.Ferq);
			C.Dey += Q.bHedef;
			C.Ust += bUst, C.UstD += bUst && Q.bHedef;
			if (bUst && !Q.bHedef) UE_LOG(LogTaktiki, Display, TEXT("NİŞAN %s %.0f m: xaç bədəndə idi, güllə dəymədi (fərq %.2f m)"), *X.Sl, H.M, Q.Ferq);
		}
		Kohne = Gs->QeydN;
		Fz = 2;
		FzT = .2;
		if (++At >= Say) At = 0, Is++, FzT = 0;
		return;
	}
	if (!O->Patronda() && !O->Doldurur()) O->Doldur();
	if (static FString Cek; FApp::CanEverRender() && At == 0 && FzT > 1.15) { // atışdan əvvəlki görüntü
		if (const FString Ad = FString::Printf(TEXT("nisan/%s%s_%.0f"), bTer ? TEXT("t_") : TEXT(""), *X.Sl, H.M); Ad != Cek) {
			Cek = Ad;
			Sekil(Ad);
			if (FParse::Param(FCommandLine::Get(), TEXT("Yaxin"))) { // kameranın qarşısında nə var
				const APlayerCameraManager *Pc = W->GetFirstPlayerController()->PlayerCameraManager;
				const FVector Kp = Pc->GetCameraLocation(), Ky = Pc->GetCameraRotation().Vector();
				for (TObjectIterator<UPrimitiveComponent> C; C; ++C) {
					if (C->GetWorld() != W || !C->IsRegistered() || !C->IsVisible() || !C->GetOwner() || C->GetOwner()->IsHidden()) continue;
					auto De = [&](const FBox &Bx, const TCHAR *Nv) {
						FVector Ht, Nr;
						float Tt = 0;
						if (!Bx.IsInsideOrOn(Kp) && !FMath::LineExtentBoxIntersection(Bx, Kp, Kp + Ky * 1500, FVector::ZeroVector, Ht, Nr, Tt)) return;
						UE_LOG(LogTaktiki, Display, TEXT("YAXIN %s: %s / %s (%s) %.0f sm, ölçü %s%s"), *Ad, *C->GetOwner()->GetName(), *C->GetName(), Nv, Tt * 1500, *(Bx.GetSize()).ToCompactString(), C->bOwnerNoSee ? TEXT(" sahib görmür") : TEXT(""));
					};
					if (const auto *Is2 = Cast<UInstancedStaticMeshComponent>(*C)) {
						if (!Is2->GetStaticMesh()) continue;
						const FBox Mb = Is2->GetStaticMesh()->GetBoundingBox();
						for (const int32 N : Is2->GetInstancesOverlappingSphere(Kp, 1500)) {
							FTransform Tr;
							Is2->GetInstanceTransform(N, Tr, true);
							De(Mb.TransformBy(Tr), *Is2->GetStaticMesh()->GetName());
						}
					} else De(C->Bounds.GetBox(), *C->GetClass()->GetName());
				}
			}
		}
	}
	if (O->Patronda() > 0 && O->NisanK() > .99 && !O->Doldurur() && FzT > (At == 0 ? 1.4 : At == Say / 2 ? 1.0 : .35) && T - AtT > 60.0 / Silahlar::S(X.Sl).tempo + .25) {
		S.bAtes = true;
		Kohne = Gs->QeydN;
		const FVector Ya = O->NisanXetti(), Sg = FVector::CrossProduct(FVector::UpVector, Ya).GetSafeNormal(), Yx = FVector::CrossProduct(Ya, Sg);
		bUst = true;
		for (const FVector2D U : { FVector2D(0, 0), FVector2D(4, 0), FVector2D(-4, 0), FVector2D(0, 4), FVector2D(0, -4) }) {
			FHitResult Hq;
			FCollisionQueryParams Qq(NAME_None, true, O);
			bUst = bUst && W->LineTraceSingleByChannel(Hq, O->Goz(), O->Goz() + Ya * (H.M + 30) * METR + Sg * U.X + Yx * U.Y, KANAL_GULLE, Qq) && Hq.GetActor() == K;
		}
	}
}
