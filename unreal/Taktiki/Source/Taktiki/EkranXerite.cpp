// Yuxarıdakı dairəvi xəritə-kompas və zərbə xəbərdarlığı
#include "Artilleriya.h"
#include "Bolme.h"
#include "Camera/CameraComponent.h"
#include "CanvasItem.h"
#include "Dron.h"
#include "Dunya.h"
#include "EkranReng.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Esger.h"
#include "GameFramework/PlayerController.h"
#include "Hava.h"
#include "Oyuncu.h"
#include "Qosun.h"
#include "Sizma.h"
#include "RenderUtils.h"
#include "TaktikiOyun.h"
#include "Texnika.h"
#include "Zerbe.h"

using namespace EkranReng;

namespace {
FVector2D D2(const FVector &V) { return FVector2D(V.X, V.Y); }
FVector2D Vek(double Dr) { return FVector2D(FMath::Cos(FMath::DegreesToRadians(Dr)), FMath::Sin(FMath::DegreesToRadians(Dr))); }
}

// ---------- ümumi ----------
bool ATaktikiHud::Ek(const FVector &P, FVector2D &S) const {
	const APlayerCameraManager *Km = PlayerOwner->PlayerCameraManager;
	const FVector V = P - Km->GetCameraLocation();
	if (FVector::DotProduct(V, Km->GetCameraRotation().Vector()) < 20) return false;
	const FVector E = Canvas->Project(P);
	S = FVector2D(E.X, E.Y) / K;
	return FMath::Abs(S.X) < 9000 && FMath::Abs(S.Y) < 9000;
}
/// Yerdəki çevrə: nöqtələri (sm) ekranda birləşdirir
void ATaktikiHud::YerCevre(const TArray<FVector> &L, double En, const FLinearColor &C) {
	FVector2D A, B;
	bool bA = L.Num() && Ek(L.Last(), A);
	for (const FVector &P : L) {
		const bool bB = Ek(P, B);
		if (bA && bB && FMath::Max(A.X, B.X) > 0 && FMath::Min(A.X, B.X) < W && FMath::Max(A.Y, B.Y) > 0 && FMath::Min(A.Y, B.Y) < H) Xett(A.X * K, A.Y * K, B.X * K, B.Y * K, En * K, C);
		A = B, bA = bB;
	}
}
TArray<FVector> ATaktikiHud::CevreQur(const FVector2D &P, double R, int32 N) const {
	TArray<FVector> L;
	const ADunya *D = ADunya::Al(this);
	for (int32 I = 0; I < N && D; I++) {
		const FVector2D Q = P + Vek(I * 360.0 / N) * R;
		L.Add(FVector(Q.X, Q.Y, D->Hund(Q.X, Q.Y) + .45) * METR);
	}
	return L;
}
/// Dolu çoxbucaqlı (1080-lik ölçüdə, qabarıq)
void ATaktikiHud::Dolu(const TArray<FVector2D> &L, const FLinearColor &C) {
	TArray<FCanvasUVTri> T;
	for (int32 I = 1; I + 1 < L.Num(); I++) {
		FCanvasUVTri &X = T.AddDefaulted_GetRef();
		X.V0_Pos = L[0] * K, X.V1_Pos = L[I] * K, X.V2_Pos = L[I + 1] * K;
		X.V0_Color = X.V1_Color = X.V2_Color = C;
	}
	if (T.IsEmpty()) return;
	FCanvasTriangleItem X(T, GWhiteTexture);
	X.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(X);
}
/// İstiqamət oxu. Dr: ekranda yuxarıdan saat əqrəbi üzrə bucaq
void ATaktikiHud::Ox(const FVector2D &C, double Dr, double R, const FLinearColor &Rg) {
	const FVector2D f = Vek(Dr - 90), y(-f.Y, f.X);
	Dolu({ C + f * R, C - f * R * .75 + y * R * .72, C - f * R * .32 }, Rg);
	Dolu({ C + f * R, C - f * R * .32, C - f * R * .75 - y * R * .72 }, Rg);
}

// ---------- dairəvi xəritə ----------
/// Xəritə baxdığın tərəfə dönür: yuxarı həmişə qarşındır. Kənarındakı halqa kompasdır
void ATaktikiHud::MiniXerite(const ATaktikiOyun *G, const AOyuncu *O) {
	const APlayerCameraManager *Km = PlayerOwner->PlayerCameraManager;
	const double T = GetWorld()->GetTimeSeconds();
	const ABolme *Bl = Cast<ABolme>(O->Minik);
	const AHava *Hv = Bl ? Bl->Gemi() : Cast<AHava>(O->Minik);
	const ATexnika *Tx = Cast<ATexnika>(O->Minik);
	FVector M = O->GetActorLocation();
	double Yaw = Km->GetCameraRotation().Yaw, R = 130; // dairənin radiusu (m)
	if (O->Dronda()) M = O->Dron->GetActorLocation(), R = 220;
	else if (Bl && Bl->Artilleriya()) M = Bl->bMovqe ? Bl->NisanP : Km->GetCameraLocation(), Yaw = Bl->BaxYaw, R = 480;
	else if (Bl && Hv && Hv->Nov == EHava::PUA) M = Bl->NisanP, R = 560;
	else if (Hv) M = Hv->GetActorLocation(), R = Hv->Heli() ? 1100 : 2400;
	else if (Tx) M = Tx->GetActorLocation(), R = 260;
	else if (O->Ds.Hal) R = 320;
	if (PlayerOwner->WasInputKeyJustPressed(EKeys::O)) XrPil = (XrPil + 1) % 3;
	static const double Pl[3] = { 1, 2, .5 };
	R *= Pl[XrPil];
	XrMq = XrMq <= 0 || FMath::Abs(FMath::Loge(R / XrMq)) > 2.5 ? R : XrMq * FMath::Pow(R / XrMq, FMath::Min(1.0, FApp::GetDeltaTime() * 7));
	R = XrMq;

	constexpr double Rp = 122, Hl = 19;
	const FVector2D C(W - Rp - Hl - 24, Rp + Hl + 22), M2 = D2(M) / METR, f = Vek(Yaw), r(-f.Y, f.X);
	const double Mq = Rp / R;
	auto Nq = [&](const FVector2D &D) { return FVector2D(D | r, -(D | f)) * Mq; }; // metr fərqi -> mərkəzdən nöqtə
	auto N = [&](const FVector &P) { return Nq(D2(P) / METR - M2); };
	TArray<FVector2D> Dr;
	for (int32 I = 0; I < 72; I++) Dr.Add(C + Vek(I * 5) * (Rp + Hl));
	Dolu(Dr, FLinearColor(.006f, .009f, .008f, .62f));
	for (int32 I = 0; I < 72; I++) Dr[I] = C + Vek(I * 5) * Rp;
	Dolu(Dr, FLinearColor(.035f, .045f, .038f, .96f));

	// hava şəkli: dairə şəklin kvadratına görə kəsilir
	auto Sekil = [&](const FTexture *Rs, const FVector2D &Mk, double En, const FLinearColor &Rg) {
		if (!Rs) return;
		const FVector2D U0 = (M2 - Mk) / En + FVector2D(.5, .5);
		TArray<FVector2D> Q, Y;
		for (int32 I = 0; I < 72; I++) Q.Add(U0 + Vek(I * 5) * (R / En));
		for (int32 A = 0; A < 4; A++) {
			auto Ic = [A](const FVector2D &P) { const double X = A & 1 ? P.Y : P.X; return A & 2 ? 1 - X : X; }; // >= 0: içəridə
			Y.Reset();
			for (int32 I = 0; I < Q.Num(); I++) {
				const FVector2D &P0 = Q[I], &P1 = Q[(I + 1) % Q.Num()];
				const double a = Ic(P0), b = Ic(P1);
				if (a >= 0) Y.Add(P0);
				if ((a >= 0) != (b >= 0)) Y.Add(FMath::Lerp(P0, P1, a / (a - b)));
			}
			Swap(Q, Y);
			if (Q.Num() < 3) return;
		}
		TArray<FCanvasUVTri> L;
		auto E = [&](const FVector2D &U) { return (C + Nq((U - U0) * En)) * K; };
		for (int32 I = 1; I + 1 < Q.Num(); I++) {
			FCanvasUVTri &X = L.AddDefaulted_GetRef();
			X.V0_Pos = E(Q[0]), X.V1_Pos = E(Q[I]), X.V2_Pos = E(Q[I + 1]);
			X.V0_UV = Q[0], X.V1_UV = Q[I], X.V2_UV = Q[I + 1];
			X.V0_Color = X.V1_Color = X.V2_Color = Rg;
		}
		FCanvasTriangleItem X(L, Rs);
		X.BlendMode = SE_BLEND_Opaque;
		Canvas->DrawItem(X);
	};
	const FVector Py = Ssenariler::PlanYeri(G->S->Xerite);
	if (G->PlanRt && G->PlanRt->GetResource()) {
		if (G->GenisRt && G->GenisRt->GetResource()) Sekil(G->GenisRt->GetResource(), FVector2D(Py.X, Py.Y), ATaktikiOyun::GENIS_M, FLinearColor(1.35f, 1.38f, 1.35f));
		if (R < 800) Sekil(G->PlanRt->GetResource(), FVector2D(Py.X, Py.Y), Py.Z, FLinearColor(1.35f, 1.38f, 1.35f));
	} else {
		static TWeakObjectPtr<UTexture2D> Sk;
		static FString SkAd;
		const FString A = FString::Printf(TEXT("plan_%s"), G->S->Xerite);
		if (!Sk.IsValid() || SkAd != A) Sk = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/Tekstur/%s.%s"), *A, *A), nullptr, LOAD_NoWarn | LOAD_Quiet), SkAd = A;
		if (Sk.IsValid() && Sk->GetResource()) Sk->SetForceMipLevelsToBeResident(4), Sekil(Sk->GetResource(), FVector2D(Py.X, Py.Y), Py.Z, FLinearColor(.74f, .76f, .74f));
	}

	// dairə ilə kəsilən xətt (mərkəzdən nöqtələr)
	auto X = [&](const FVector2D &A, const FVector2D &B, double E, const FLinearColor &Rg) {
		const FVector2D D = B - A;
		const double a = D | D, b = A | D, c = (A | A) - (Rp - 2) * (Rp - 2), Ds = b * b - a * c;
		if (a < 1e-6 || Ds <= 0) return;
		const double Kk = FMath::Sqrt(Ds), t0 = FMath::Max((-b - Kk) / a, 0.0), t1 = FMath::Min((-b + Kk) / a, 1.0);
		if (t0 >= t1) return;
		const FVector2D P = (C + A + D * t0) * K, Q = (C + A + D * t1) * K;
		Xett(P.X, P.Y, Q.X, Q.Y, E * K, Rg);
	};
	auto Daire = [&](const FVector2D &A, double Rd, double E, const FLinearColor &Rg, int32 Sy = 40) {
		for (int32 I = 0; I < Sy; I++) X(A + Vek(I * 360.0 / Sy) * Rd, A + Vek((I + 1) * 360.0 / Sy) * Rd, E, Rg);
	};
	auto Ic = [&](const FVector2D &P, double Kn = 6) { return P.Size() < Rp - Kn; };
	auto Kenar = [&](const FVector2D &P) { return Ic(P, 8) ? P : P.GetSafeNormal() * (Rp - 8); };
	auto Romb = [&](const FVector2D &P, double Rd, const FLinearColor &Rg) { Dolu({ C + P + FVector2D(0, -Rd), C + P + FVector2D(Rd, 0), C + P + FVector2D(0, Rd), C + P + FVector2D(-Rd, 0) }, Rg); };
	const FLinearColor Qr(0, 0, 0, .75f);

	// baxış bucağı
	const double Fv = Km->GetFOVAngle() * .5;
	for (double S : { -1.0, 1.0 }) X(FVector2D::ZeroVector, Vek(-90 + S * Fv) * Rp, 1, Sol(Ag, .30));
	Daire(FVector2D::ZeroVector, Rp * .5, 1, Sol(Ag, .16));

	// gözlənilən zərbələr
	if (const UZerbeSistemi *Zs = UZerbeSistemi::Al(this))
		for (const FZerbe &Z : Zs->Hami()) {
			if (!Z.Bilinir()) continue;
			const FVector2D P = Nq(D2(Z.P) - M2);
			const bool bY = Z.T < 10;
			const FLinearColor Rg = bY ? Sol(Qirmizi, FMath::Fmod(T, .5) < .32 ? 1 : .45) : Kehreba;
			Daire(P, FMath::Max(Z.R * Mq, 5.0), bY ? 3 : 2, Rg);
			if (Ic(P, 14)) Yaz(FString::Printf(TEXT("%.0f"), FMath::Max(Z.T, 0.0)), C.X + P.X, C.Y + P.Y - 9, 14, Rg, 1, true);
		}
	if (O->TopcuT > 0) {
		const AQosun *Q = AQosun::Al(this);
		const FVector2D P = N(O->TopcuP);
		Daire(P, FMath::Max((Q ? AQosun::DestekR(Q->Secilen) : 95) * Mq, 5.0), 1.5, Kehreba);
		if (Ic(P)) Romb(P, 4, Kehreba);
	}
	if (const AArtilleriya *A = AArtilleriya::Al(this)) {
		if (A->Oyuncunun >= 0)
			for (const AArtilleriya::FTap &Tp : A->Tap) { // artilleriyanın tapşırığı
				const FVector2D P = N(FVector(Tp.P.X, Tp.P.Y, 0) * METR);
				if (Ic(P)) Daire(P, FMath::Max(Tp.R * Mq, 5.0), 1.5, Mavi), Romb(P, 5, Mavi);
			}
		for (const AArtilleriya::FUcan &Mr : A->Ucan) // havadakı mərmilər
			if (!Mr.Teref)
				if (const FVector2D P = N(Mr.P * METR); Ic(P)) Qutu(C.X + P.X - 1, C.Y + P.Y - 1, 2.5, 2.5, Ag);
	}
	// texnika və gəmilər
	for (const ATexnika *Q : ATexnika::Hami(GetWorld())) {
		if (Q == Tx || (Q->Teref && !Q->bBelli)) continue;
		const FVector2D P = N(Q->GetActorLocation());
		if (!Ic(P)) continue;
		const FLinearColor Rg = Q->bDagildi ? Sol(Boz, .55) : Q->Teref ? Qirmizi : Yasil;
		const double a = Q->bBatareya ? 4 : 5;
		Qutu(C.X + P.X - a - 1, C.Y + P.Y - a * .7 - 1, a * 2 + 2, a * 1.4 + 2, Qr);
		Qutu(C.X + P.X - a, C.Y + P.Y - a * .7, a * 2, a * 1.4, Rg);
	}
	for (const AHava *Q : AHava::Hami(GetWorld())) {
		if (!Q->Sagdir() || (Q == Hv && !(Bl && Hv->Nov == EHava::PUA))) continue;
		const FVector2D P = N(Q->GetActorLocation());
		const double a = Q->GetActorRotation().Yaw - Yaw;
		if (Ic(P, 9)) Ox(C + P, a, 9.5, Qr), Ox(C + P, a, 7.5, Q->Teref ? Qirmizi : Mavi);
		else Ox(C + Kenar(P), a, 5, Q->Teref ? Qirmizi : Sol(Mavi, .7)); // xəritədən kənarda: hansı tərəfdə olduğu
	}
	// adamlar
	for (const auto &Q : G->Kesf)
		if (const ACanli *Cn = Q.Key.Get(); Cn && Cn->Sagdir())
			if (const double Ys = T - Q.Value.T; Ys < 90)
				if (const FVector2D P = N(Q.Value.P); Ic(P)) Romb(P, 6, Sol(Qr, 1 - Ys / 110)), Romb(P, 4.5, Sol(Qirmizi, FMath::Clamp(1 - Ys / 90, .25, 1.0)));
	for (const ACanli *Cn : ACanli::Hami(GetWorld())) {
		const AEsger *E = Cast<AEsger>(Cn);
		if (Cn == O || Cn->Teref != O->Teref || !Cn->Sagdir() || Cn->bIcerde || (E && E->bGirov && !E->bAzad)) continue;
		const FVector2D P = N(Cn->GetActorLocation());
		const bool bD = Cn->bOyuncu || (E && G->Deste.Contains(E));
		if (!Ic(P)) continue;
		const FLinearColor Rg = E && !E->Doyuscu() && bD ? Kehreba : Yasil;
		if (bD) Ox(C + P, Cn->GetActorRotation().Yaw - Yaw, 7.5, Qr), Ox(C + P, Cn->GetActorRotation().Yaw - Yaw, 5.8, Rg);
		else Qutu(C.X + P.X - 2.5, C.Y + P.Y - 2.5, 5, 5, Rg);
	}
	if (IsValid(O->Dron) && !O->Dron->bDusdu && !O->Dronda())
		if (const FVector2D P = N(O->Dron->GetActorLocation()); Ic(P)) Daire(P, 6, 1.5, Mavi, 14), Romb(P, 2.5, Mavi);
	// vəzifə və öz nişanı: uzaqda olanda halqanın kənarında qalır
	double YaxH = 1e9;
	for (int32 I = 0; I < G->Hh.Num(); I++) {
		if (G->Hh[I].bBitdi || G->S->Hedefler[I].Merhele != G->Merhele || (G->S->Hedefler[I].Nov == EHedef::TEMIZLE && G->Hh.Num() > 1)) continue;
		const FVector Yr = G->HedefYeri(I);
		const FVector2D P = Kenar(N(Yr));
		Romb(P, 9, Qr), Romb(P, 7, Kehreba);
		YaxH = FMath::Min(YaxH, FVector::Dist2D(Yr, M) / METR);
	}
	if (O->bIsare) {
		const FVector2D P = Kenar(N(O->Isare));
		Romb(P, 7.5, Qr), Romb(P, 5.5, Mavi);
	}
	if (Bl && Bl->bNisanVar && !(Hv && Hv->Nov == EHava::PUA)) { // nişan nöqtəsi
		const FVector2D P = N(Bl->NisanP);
		for (const FVector2D &D : { FVector2D(1, 0), FVector2D(0, 1) }) X(P - D * 8, P - D * 3, 2, Ag), X(P + D * 3, P + D * 8, 2, Ag);
	}
	if (Bl && Bl->Artilleriya()) { // komandirsiz qalan dəstənin yeri
		const FVector2D P = Kenar(N(O->GetActorLocation()));
		Daire(P, 5, 1.5, Yasil, 14);
	}
	Ox(C, Hv && Hv->Nov != EHava::PUA ? Hv->GetActorRotation().Yaw - Yaw : 0, 11, Qr);
	Ox(C, Hv && Hv->Nov != EHava::PUA ? Hv->GetActorRotation().Yaw - Yaw : 0, 9, FLinearColor::White);

	// kompas halqası
	const double Ss = FRotator::ClampAxis(Yaw + 90);
	Cevre(C.X * K, C.Y * K, Rp * K, 2 * K, Sol(Ag, .55), 72);
	Cevre(C.X * K, C.Y * K, (Rp + Hl) * K, 1.5 * K, Sol(Ag, .25), 72);
	static const TCHAR *Tr[4] = { TEXT("Şm"), TEXT("Ş"), TEXT("C"), TEXT("Q") };
	for (int32 D = 0; D < 360; D += 10) {
		const FVector2D Y = Vek(D - Ss - 90);
		if (D % 90 == 0) {
			const FVector2D P = C + Y * (Rp + Hl * .5);
			Yaz(Tr[D / 90], P.X, P.Y - 10, 16, D ? Ag : Kehreba, 1, true);
			continue;
		}
		const double U = D % 30 ? 4 : 9;
		const FVector2D A = (C + Y * (Rp + 3)) * K, B = (C + Y * (Rp + 3 + U)) * K;
		Xett(A.X, A.Y, B.X, B.Y, 1.5 * K, Sol(Ag, D % 30 ? .45 : .85));
	}
	Dolu({ C + FVector2D(0, -Rp - 1), C + FVector2D(-6, -Rp - Hl + 5), C + FVector2D(6, -Rp - Hl + 5) }, Kehreba);
	const double Ya = C.Y + Rp + Hl + 5;
	const bool bIpucu = !O->Minik && !O->Dronda() && !G->bKomek;
	Qutu(C.X - Rp - 12, Ya - 2, Rp * 2 + 24, bIpucu ? 50 : 26, FLinearColor(0, 0, 0, .42f)); // ağacın, göyün fonunda da oxunsun
	Yaz(FString::Printf(TEXT("%03d°"), FMath::RoundToInt32(Ss) % 360), C.X, Ya, 18, Ag, 1, true);
	if (YaxH < 1e8) Yaz(FString::Printf(TEXT("◆ %.0f m"), YaxH), C.X - Rp, Ya + 1, 15, Kehreba);
	Yaz(FString::Printf(TEXT("[O]  %.0f m"), R), C.X + Rp, Ya + 2, 14, Boz, 2);
	if (bIpucu) Yaz(ABolme::Al(this) ? TEXT("[Tab] bölmə seç     [I] silah seç") : TEXT("[I] silah seç"), C.X, Ya + 25, 15, Ag, 1);
}

// ---------- zərbə xəbərdarlığı ----------
/// Öz artilleriyamız, raketlərimiz və aviasiyamız harada və neçə saniyəyə vuracaq. Zonanın içində olanda ekranın yuxarısında qırmızı xəbər və çıxış istiqaməti
void ATaktikiHud::ZerbeEkrani(const ATaktikiOyun *G, const AOyuncu *O) {
	const UZerbeSistemi *Zs = UZerbeSistemi::Al(this);
	if (!Zs || Zs->Hami().IsEmpty()) return;
	const APlayerCameraManager *Km = PlayerOwner->PlayerCameraManager;
	const double T = GetWorld()->GetTimeSeconds();
	const ABolme *Bl = Cast<ABolme>(O->Minik);
	const FVector Kp = Km->GetCameraLocation() / METR;
	for (const FZerbe &Z : Zs->Hami()) { // yerdəki sərhəd
		if (!Z.Bilinir() || FVector::Dist2D(Z.P, Kp) - Z.R > (Bl || O->Dronda() ? 3500 : 420)) continue;
		const bool bY = Z.T < 10;
		if (O->DurbinK < .3) YerCevre(Z.Halqa, bY ? 3 : 2, bY ? Sol(Qirmizi, FMath::Fmod(T, .5) < .32 ? .95 : .4) : Sol(Kehreba, .7));
		if (FVector2D S; Ek(Z.P * METR + FVector(0, 0, 400), S) && S.X > 40 && S.X < W - 40 && S.Y > 190 && S.Y < H - 60 && !O->Optikada()) Yaz(Z.T > 0 ? FString::Printf(TEXT("%s  %.0f s"), *Z.Ad, Z.T) : Z.Ad, S.X, S.Y, 15, bY ? Qirmizi : Kehreba, 1, true);
	}
	double Y = !G->Sizma || Bl ? 92 : G->Sizma->Sev == ASizma::RADIO ? 148 : 120; // həyəcan yazısının altında
	const ATexnika *Tx = Cast<ATexnika>(O->Minik);
	const FVector P = (Tx ? Tx->GetActorLocation() : O->GetActorLocation()) / METR;
	const bool bYerde = O->Sagdir() && !Bl && !Cast<AHava>(O->Minik) && !O->Ds.Hal;
	const double Yw = Km->GetCameraRotation().Yaw;
	auto Bucaq = [&](const FVector &V) { return FMath::RadiansToDegrees(FMath::Atan2(V.Y, V.X)) - Yw; };
	const FZerbe *Z = bYerde ? Zs->Tehluke(P, 160) : nullptr;
	if (Z) {
		const double Kn = FVector::Dist2D(Z->P, P) - Z->R;
		const FString Vx = Z->T > 0 ? FString::Printf(TEXT("%.0f s"), FMath::CeilToDouble(Z->T)) : FString(TEXT("vurur"));
		if (Kn < 0) { // içəridədir
			const FVector Cx = UZerbeSistemi::CixisYeri(*Z, P);
			const double M = FVector::Dist2D(Cx, P);
			const bool bYan = FMath::Fmod(T, .6) < .38, bGec = !Tx && M / 5.4 > Z->T + 1.5;
			Qutu(W * .5 - 330, Y, 660, 104, FLinearColor(bYan ? .62f : .34f, .02f, .01f, .78f));
			Qutu(W * .5 - 330, Y, 660, 3, Qirmizi), Qutu(W * .5 - 330, Y + 101, 660, 3, Qirmizi);
			Ox(FVector2D(W * .5 - 274, Y + 52), Bucaq(Cx - P), 34, FLinearColor::White);
			Yaz(bGec ? (O->Durus == 2 ? TEXT("UZANIQLI QAL!") : TEXT("ÇATMAZSAN: UZAN!  [Z]")) : Tx ? TEXT("MAŞINI ZONADAN ÇIXAR!") : TEXT("ZƏRBƏ ZONASI: QAÇ!"), W * .5 - 216, Y + 12, 32, FLinearColor::White, 0, true);
			Yaz(FString::Printf(TEXT("%s: %s.  Ox istiqamətində %.0f m"), Z->Teref == O->Teref ? *Z->Ad : TEXT("Düşmənin artilleriyası"), *Vx, M), W * .5 - 216, Y + 60, 20, Ag);
			if (!O->Dronda()) Dunyada(G->YerTap(Cx.X, Cx.Y) + FVector(0, 0, 160), Yasil, TEXT("çıxış"), 11);
			Y += 114;
		} else {
			Qutu(W * .5 - 300, Y, 600, 46, FLinearColor(.30f, .15f, .01f, .72f));
			Ox(FVector2D(W * .5 - 270, Y + 23), Bucaq(Z->P - P), 15, Kehreba);
			Yaz(FString::Printf(TEXT("%s %.0f m yaxınlığa vuracaq, %s. O tərəfə getmə"), Z->Teref == O->Teref ? *Z->Ad : TEXT("Düşmən"), FMath::Max(Kn, 1.0), *Vx), W * .5 - 240, Y + 11, 19, Kehreba, 0, true);
			Y += 54;
		}
	}
	TArray<const FZerbe *> L;
	for (const FZerbe &X : Zs->Hami())
		if (&X != Z && X.Teref == O->Teref && X.Bilinir()) L.Add(&X);
	L.Sort([](const FZerbe &A, const FZerbe &B) { return A.T < B.T; });
	for (int32 I = 0; I < FMath::Min(L.Num(), 3); I++, Y += 24) {
		const double M = FVector::Dist2D(L[I]->P, P);
		Yaz(FString::Printf(TEXT("%s:  %s%s"), *L[I]->Ad, L[I]->T > 0 ? *FString::Printf(TEXT("%.0f s"), FMath::CeilToDouble(L[I]->T)) : TEXT("vurur"), bYerde ? *FString::Printf(TEXT(",  %.0f m"), M) : TEXT("")), W * .5, Y, 16, L[I]->T < 10 ? Kehreba : Ag, 1, true);
	}
}
