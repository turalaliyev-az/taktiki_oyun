// Artilleriya: batareyaların hərəkəti, mərmi və raketlərin uçuşu, düzəliş, əks-batareya mübarizəsi, atəş tapşırıqları
#include "Artilleriya.h"

#include "Async/Async.h"
#include "Bolme.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dunya.h"
#include "Effekt.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Esger.h"
#include "Gulle.h"
#include "Hava.h"
#include "Muhit.h"
#include "Obyekt.h"
#include "Oyuncu.h"
#include "Partlayis.h"
#include "Qosun.h"
#include "Ses.h"
#include "TaktikiOyun.h"
#include "Texnika.h"
#include "Zerbe.h"

namespace {
TWeakObjectPtr<AArtilleriya> Cari;
constexpr double ADIM = .05; ///< uçuşun hesab addımı (s): həll və həqiqi uçuş eyni addımla gedir
FVector2D Vek(double Dr) { return FVector2D(FMath::Cos(FMath::DegreesToRadians(Dr)), FMath::Sin(FMath::DegreesToRadians(Dr))); }
FVector2D D2(const FVector &V) { return FVector2D(V.X, V.Y); }
/// Uçuşun bir addımı: ağırlıq, havanın müqaviməti, raketdə mühərrikin itələməsi
void Addim(const FTopNov &N, double V0, FVector &P, FVector &V, double &Yas) {
	if (Yas < N.Muh) V += V.GetSafeNormal() * ((V0 - 45) / N.Muh * ADIM);
	V -= V * (N.Surt * V.Size() * ADIM);
	V.Z -= 9.81 * ADIM;
	P += V * ADIM;
	Yas += ADIM;
}
} // namespace

const FTopNov &TopNov(ETop T) {
	// Məsafələr oyun sahəsinə görə qısadır, ona görə topçular zəif doldurmalarla atır; yığılma və açılma vaxtları da sıxılıb
	static const FTopNov L[] = {
		{ ETex::MINA, TEXT("120 mm-lik minaatan 2S12"), TEXT("Minaatan"), 3, 3.2, 12, 25, .00010, { 100, 119, 140, 170, 210, 272 }, 0, .0085, .0055, .020, 4, 9, 9, 900, 1350, -3, 80, 45, 72, { 30, 9, 6 }, { 1, 1, 1 }, .030, TEXT("0.5-7.1 km, dəqiqədə 12 atış, 16 kq mina") },
		{ ETex::TOP, TEXT("122 mm-lik haubitsa D-30"), TEXT("D-30"), 3, 3.9, 15, 40, .000045, { 110, 140, 180, 235, 276, 340 }, 0, .0055, .0026, .014, 6, 12, 14, 1500, 2300, -19, 95, 60, 88, { 24, 6, 6 }, { 1, 1, 1 }, .045, TEXT("15.4 km, dəqiqədə 6-8 atış, 690 m/s") },
		{ ETex::S1, TEXT("122 mm-lik özüyeriyən 2S1"), TEXT("2S1"), 3, 3.9, 15, 40, .000045, { 110, 140, 180, 235, 276, 340 }, 0, .0055, .0026, .014, 6, 3, 4, 1600, 2400, 15, 95, 60, 88, { 24, 6, 0 }, { 1, 1, 1 }, .045, TEXT("15.3 km, dəqiqədə 5 atış, 60 km/saat") },
		{ ETex::S3, TEXT("152 mm-lik özüyeriyən 2S3"), TEXT("2S3"), 2, 7.0, 36, 65, .000040, { 120, 150, 190, 240, 300, 370 }, 0, .0045, .0022, .013, 7, 3, 4, 1900, 2700, -3, 120, 75, 108, { 18, 4, 4 }, { 1, 1, 1 }, .060, TEXT("18.5 km, dəqiqədə 4 atış, 43.6 kq mərmi") },
		{ ETex::RSZO, TEXT("Reaktiv qurğu BM-21 Qrad"), TEXT("Qrad"), 2, 6.4, 13, 35, .000030, { 150, 175, 200, 230, 270, 320 }, 1.6, .0190, .0110, .014, 9, 4, 9, 2000, 2900, 27, 190, 130, 142, { 40, 0, 0 }, { 10, 20, 40 }, .020, TEXT("20 km, 20 saniyədə 40 raket") },
		{ ETex::TOS, TEXT("Ağır alov qurğusu TOS-1A"), TEXT("TOS-1A"), 1, 22, 2, 30, .000060, { 110, 130, 150, 175, 205, 0 }, 1.4, .0150, .0110, .018, 12, 3, 5, 1300, 1750, 7, 220, 150, 165, { 24, 0, 0 }, { 6, 12, 24 }, .035, TEXT("6 km, 24 boru, termobarik raket") },
		{ ETex::SMERC, TEXT("300 mm-lik reaktiv qurğu Smerç"), TEXT("Smerç"), 1, 62, 90, 90, .000020, { 190, 215, 245, 280, 320, 0 }, 2.2, .0120, .0080, .009, 14, 6, 12, 3000, 3800, -8, 300, 200, 230, { 12, 0, 0 }, { 2, 4, 12 }, .070, TEXT("70-90 km, 12 raket, 300 mm") },
	};
	return L[int32(T)];
}

AArtilleriya::AArtilleriya() {
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Kok"));
}
AArtilleriya *AArtilleriya::Al(const UObject *W) { return Cari.IsValid() && W && Cari->GetWorld() == W->GetWorld() ? Cari.Get() : nullptr; }
double AArtilleriya::YerH(const FVector2D &P) const {
	const ADunya *D = ADunya::Al(this);
	return D ? D->Hund(P.X, P.Y) : 0;
}
double AArtilleriya::Yon() const { return Qs->Emr().Yon; }
/// Batareyanın I-ci silahının mövqedəki yeri
FVector2D AArtilleriya::Yuva(const FBat &B, int32 Mi, int32 I) const {
	const int32 N = FMath::Max(B.M.Num(), 1);
	const double Ar = B.Nov == ETop::MINA ? 12 : B.N().Reaktiv() ? 24 : 20, Y = Yon() + (B.Teref ? 180 : 0);
	return B.Mv[Mi] + Vek(Y + 90) * ((I - (N - 1) * .5) * Ar) + Vek(Y) * (I % 2 ? 4 : 0);
}

void AArtilleriya::Qur(AQosun *Q) {
	Cari = this;
	Qs = Q;
	static const TCHAR *Ms[3] = { TEXT("mermi"), TEXT("minam"), TEXT("raket") };
	for (int32 I = 0; I < 3; I++) Mesh[I] = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Texnika/%s_govde.%s_govde"), Ms[I], Ms[I]));
	const FEmr &E = Q->Emr();
	UWorld *W = GetWorld();
	// bizim batareyalar: hər sistemdən biri, plandakı qüvvə əlavə sursat verir
	for (int32 T = 0; T < int32(ETop::SAY); T++) {
		FBat &B = Bat.AddDefaulted_GetRef();
		B.Nov = ETop(T);
		B.No = T;
		const FTopNov &N = B.N();
		for (int32 K = 0; K < 3; K++) B.Say[K] = N.Say[K];
		if (E.Gun != EGun::Gece) B.Say[2] = 0;
		if (!N.Reaktiv()) B.Say[0] += (B.Nov == ETop::S3 ? 6 : 3) * E.Say(EQuvve::TOPCU);
		else if (B.Nov == ETop::GRAD) B.Say[0] += 20 * E.Say(EQuvve::RSZO);
		for (int32 K = 0; K < 2; K++) B.Mv.Add(Q->Yerli(E.Mov.IsValidIndex(T * 2 + K) ? E.Mov[T * 2 + K] : Emeliyyat::BatareyaYeri(E, N.Reaktiv())));
		B.M.SetNum(N.Silah);
		for (int32 I = 0; I < N.Silah; I++) {
			ATexnika *M = ATexnika::Yarat(W, N.T, 0, Yuva(B, 0, I), E.Yon + 180 + (N.Reaktiv() ? Ixtiyari(-6, 6) : 0));
			if (!M) continue;
			M->bBatareya = M->bSabit = true;
			M->No = 40 + T * 10 + I;
			M->Ad = FString::Printf(TEXT("%s %d"), N.Qisa, I + 1);
			B.M[I] = M;
		}
		if (B.M[0].IsValid() && B.M[0]->Yerisiz())
			for (int32 I = 0; I < (B.Nov == ETop::MINA ? 1 : N.Silah); I++) { // yerisiz silahı yük maşını aparır
				ATexnika *Y = ATexnika::Yarat(W, ETex::YUK, 0, Yuva(B, 0, B.Nov == ETop::MINA ? 1 : I) + Vek(E.Yon) * 15 + Vek(E.Yon + 90) * 5, E.Yon + 90);
				if (!Y) continue;
				Y->bBatareya = Y->bSabit = true;
				Y->No = 140 + T * 10 + I;
				Y->Ad = FString::Printf(TEXT("%s, maşın %d"), N.Qisa, I + 1);
				B.Yuk.Add(Y);
			}
		Tusla(B, Q->Yerli(E.H));
	}
	// düşmənin hər qurğusu ayrıca batareyadır: özüyeriyənlər atəşdən sonra yerini dəyişir
	for (ATexnika *X : Q->Texnika) {
		if (!X || X->Teref != 1 || !X->Artilleriya()) continue;
		FBat &B = Bat.AddDefaulted_GetRef();
		for (int32 T = 0; T < int32(ETop::SAY); T++)
			if (TopNov(ETop(T)).T == X->Nov) B.Nov = ETop(T);
		B.Teref = 1, B.No = Bat.Num() - 1;
		B.M.Add(X);
		B.Say[0] = 999, B.Say[1] = B.Say[2] = 0;
		const FVector2D P = D2(X->GetActorLocation()) / METR;
		B.Mv.Add(P);
		if (!X->Yerisiz())
			for (int32 K = 0; K < 2; K++) B.Mv.Add(Q->Yerli(Emeliyyat::MovqeTap(E, P + Q->Emr().Mk, 170, 420, E.Yon + 180, 1, 31 * B.No + K)));
	}
	for (const FBat &B : Bat) UE_LOG(LogTaktiki, Display, TEXT("ARTİLLERİYA: %s (%s) %d qurğu, mövqe %.0f m, ikinci %.0f m aralı"), B.N().Ad, B.Teref ? TEXT("düşmən") : TEXT("biz"), B.M.Num(), FVector2D::Distance(B.Yer(), Q->Yerli(E.H)), B.Mv.Num() > 1 ? FVector2D::Distance(B.Mv[0], B.Mv[1]) : 0);
}
void AArtilleriya::EndPlay(const EEndPlayReason::Type R) {
	for (FBat &B : Bat)
		if (B.bYol && B.Yol.IsValid()) B.Yol.Wait(); // arxa plandakı yol hesabı əməliyyatın nüsxəsi ilə işləyir
	Super::EndPlay(R);
}
int32 AArtilleriya::Canli(const FBat &B) const {
	int32 N = 0;
	for (const auto &M : B.M) N += M.IsValid() && !M->Susub();
	return N;
}
FString AArtilleriya::HalYaz(const FBat &B) const {
	if (!Canli(B)) return TEXT("sıradan çıxıb");
	switch (B.Hal) {
		case YIGILIR: return FString::Printf(TEXT("yığılır, %.0f s"), FMath::CeilToDouble(B.HalT));
		case YOLDA: return TEXT("yoldadır");
		case ACILIR: return FString::Printf(TEXT("mövqedə açılır, %.0f s"), FMath::CeilToDouble(B.HalT));
		default: return B.Dol > 0 ? FString::Printf(TEXT("doldurulur, %.0f s"), FMath::CeilToDouble(B.Dol)) : FString(TEXT("hazırdır"));
	}
}

// ---------- ballistika ----------
TArray<FHell> AArtilleriya::Heller(const FTopNov &N, const FVector &A, const FVector &B) const {
	TArray<FHell> L;
	const double M = FVector::Dist2D(A, B), Dh = B.Z - A.Z;
	if (M < 30) return L;
	const FTexNov &Tn = TexNov(N.T);
	const double B0 = FMath::DegreesToRadians(FMath::Max(Tn.LuleAlt, 2.0)), B1 = FMath::DegreesToRadians(Tn.LuleUst - 1);
	// hədəfin hündürlüyünə enəndə keçilən məsafə, mənfi: çatmır
	auto At = [&](double V0, double Bc, FHell *H) {
		FVector P(0, 0, 0), V = FVector(FMath::Cos(Bc), 0, FMath::Sin(Bc)) * (N.Reaktiv() ? 45 : V0);
		double Yas = 0, Z = 0;
		for (int32 I = 0; I < 1400; I++) {
			const FVector P0 = P;
			Addim(N, V0, P, V, Yas);
			Z = FMath::Max(Z, P.Z);
			if (V.Z < 0 && P.Z <= Dh) {
				if (P0.Z < Dh) return -1.0; // bu hündürlüyə qalxmır
				const double U = (P0.Z - Dh) / FMath::Max(P0.Z - P.Z, 1e-6);
				if (H) H->T = Yas - ADIM * (1 - U), H->Zirve = Z;
				return FMath::Lerp(P0.X, P.X, U);
			}
		}
		return -1.0;
	};
	auto Keciir = [&](double V0, double Bc) { // yolda təpəyə dəymir
		FVector P(0, 0, 0), V = FVector(FMath::Cos(Bc), 0, FMath::Sin(Bc)) * (N.Reaktiv() ? 45 : V0);
		double Yas = 0;
		const FVector2D Yn = (D2(B) - D2(A)) / M;
		for (int32 I = 0; I < 1400 && P.X < M * .965; I++) {
			Addim(N, V0, P, V, Yas);
			if (I % 5 || P.X < 25) continue;
			if (A.Z + P.Z < YerH(D2(A) + Yn * P.X) + FMath::Min(5.0, (M - P.X) * .10)) return false;
			if (V.Z < 0 && P.Z < Dh) break;
		}
		return true;
	};
	for (int32 K = 0; K < 6 && N.V0[K] > 0; K++) {
		double On = -1, Ob = 0;
		for (int32 I = 0; I <= 16; I++) {
			const double Bc = FMath::Lerp(B0, B1, I / 16.0), X = At(N.V0[K], Bc, nullptr);
			if (I && On >= 0 && X >= 0 && (On - M) * (X - M) <= 0) {
				double Sa = Ob, Sb = Bc;
				const bool bArt = X > On;
				for (int32 J = 0; J < 13; J++) {
					const double O = (Sa + Sb) * .5;
					((At(N.V0[K], O, nullptr) < M) == bArt ? Sa : Sb) = O;
				}
				FHell H;
				H.bVar = true, H.Dol = K, H.Buc = (Sa + Sb) * .5;
				if (At(N.V0[K], H.Buc, &H) > 0 && Keciir(N.V0[K], H.Buc)) L.Add(H);
			}
			On = X, Ob = Bc;
		}
	}
	L.Sort([](const FHell &X, const FHell &Y) { return X.T < Y.T; });
	return L;
}
FHell AArtilleriya::Hell(const FTopNov &N, const FVector &A, const FVector &B, bool bDik) const {
	const TArray<FHell> L = Heller(N, A, B);
	if (!L.Num()) return FHell();
	if (bDik) return L.Last();
	for (const FHell &H : L) // ən tez çatan, amma çox yastı olmayan
		if (H.Buc > FMath::DegreesToRadians(13.0)) return H;
	return L.Last();
}
FHell AArtilleriya::BatHelli(const FBat &B, const FVector2D &P) const {
	const FVector2D A = B.Yer();
	return Hell(B.N(), FVector(A.X, A.Y, YerH(A) + 2), FVector(P.X, P.Y, YerH(P)));
}
void AArtilleriya::Tusla(FBat &B, const FVector2D &P) {
	const FHell H = BatHelli(B, P);
	const double Bc = H.bVar ? H.Buc : FMath::DegreesToRadians(B.N().T == ETex::MINA ? 65.0 : 30.0);
	for (const auto &M : B.M) {
		if (!M.IsValid() || M->Susub()) continue;
		const FVector2D Y = (P - D2(M->GetActorLocation()) / METR).GetSafeNormal();
		M->Tusla(FVector(Y.X * FMath::Cos(Bc), Y.Y * FMath::Cos(Bc), FMath::Sin(Bc)));
	}
}
bool AArtilleriya::Tuslanib(const FBat &B) const {
	for (const auto &M : B.M)
		if (M.IsValid() && !M->Susub() && M->LuleXeta() > .035) return false;
	return true;
}
double AArtilleriya::Yayilma(const FBat &B, const FVector2D &P) const {
	const double M = FVector2D::Distance(P, B.Yer()), S = M * (B.N().SUz + B.N().SYan) * .5;
	return FMath::Sqrt(S * S + FMath::Square(FVector2D::Distance(P, B.Son) < 150 ? B.Bil : M * B.N().Xeta));
}

// ---------- atəş ----------
/// Yeni hədəf: topoqrafiya, hava və lülənin köhnəlməsi ilk atışı yayındırır. Düzəliş bu səhvi azaldır
void AArtilleriya::XetaQur(FBat &B, const FVector2D &P, double Hz) {
	if (FVector2D::Distance(P, B.Son) < 150) {
		B.Son = P;
		return;
	}
	const double S = Hz >= 0 ? Hz : FVector2D::Distance(P, B.Yer()) * B.N().Xeta * (B.Teref ? .8 : 1);
	B.Xt = FVector2D(Qauss(0, S), Qauss(0, S * .55));
	B.Bil = S;
	B.Duz = 0;
	B.Son = P;
}
double AArtilleriya::Atis(int32 Bi, const FVector2D &P, int32 Say, EMermiN Nv, ERejim R, AOyuncu *Kim, FString *Niye, double Hz) {
	auto Yox = [&](const TCHAR *S) {
		if (Niye) *Niye = S;
		return -1.0;
	};
	if (!Bat.IsValidIndex(Bi)) return Yox(TEXT("belə batareya yoxdur"));
	FBat &B = Bat[Bi];
	const FTopNov &N = B.N();
	if (!Canli(B)) return Yox(TEXT("atəş açan silah qalmayıb"));
	if (B.Hal != HAZIR) return Yox(TEXT("batareya yerini dəyişir"));
	if (B.Dol > 0) return Yox(TEXT("doldurulur"));
	if (B.Say[Nv] <= 0) return Yox(TEXT("bu sursat qurtarıb"));
	const FVector2D A = B.Yer();
	const double Zh = YerH(P) + (Nv == ISIQ ? 260 : 0);
	const TArray<FHell> Hl = Heller(N, FVector(A.X, A.Y, YerH(A) + 2), FVector(P.X, P.Y, Zh));
	if (!Hl.Num()) return Yox(FVector2D::Distance(P, A) < 700 ? TEXT("hədəf çox yaxındır") : TEXT("dağ yolu kəsir, bu mövqedən çatmır"));
	FHell H = Hl.Last();
	for (const FHell &X : Hl)
		if (X.Buc > FMath::DegreesToRadians(13.0)) {
			H = X;
			break;
		}
	XetaQur(B, P, Hz);
	TArray<ATexnika *> L;
	for (const auto &M : B.M)
		if (M.IsValid() && !M->Susub()) L.Add(M.Get());
	Tusla(B, P);
	const int32 Gr = ++GrupNo;
	double Ilk = 1e9, Son = 0, Axir = 0;
	int32 Cem = 0;
	auto Ver = [&](ATexnika *M, double T, const FHell &X) {
		Atislar.Add({ M, T, X, P, Bi, Gr, Nv, Kim });
		Ilk = FMath::Min(Ilk, T + X.T), Son = FMath::Max(Son, T + X.T), Axir = FMath::Max(Axir, T);
		Cem++;
	};
	const double Ilki = .25; // lülələr onsuz da tuşlanmış olmalıdır, atış onu gözləyir
	if (R == SINAQ) {
		Ver(L[0], Ilki, H);
	} else if (R == ANI && !N.Reaktiv()) { // hər silah üç fərqli bucaqla atır: mərmilər bir anda düşür
		TArray<FHell> S;
		for (int32 I = Hl.Num() - 1; I >= 0 && S.Num() < 3; I--)
			if (!S.Num() || S.Last().T - Hl[I].T > N.Doldur * .55) S.Add(Hl[I]);
		const int32 Ns = FMath::Min(FMath::Min(S.Num() * L.Num(), B.Say[Nv]), 9);
		for (int32 I = 0; I < Ns; I++) Ver(L[I % L.Num()], Ilki + S[0].T - S[I / L.Num()].T + (I % L.Num()) * .12, S[I / L.Num()]);
	} else {
		if (R == TESIR && !N.Reaktiv()) Say = L.Num() * 4;
		Say = FMath::Min(Say, B.Say[Nv]);
		const double Ar = B.Nov == ETop::SMERC ? 2.4 : B.Nov == ETop::TOS ? .55 : .5 / L.Num();
		for (int32 I = 0; I < Say; I++) Ver(L[I % L.Num()], N.Reaktiv() ? Ilki + I * Ar + Ixtiyari(0, .08) : Ilki + I / L.Num() * N.Doldur + (I % L.Num()) * .35 + Ixtiyari(0, .2), H);
	}
	B.Say[Nv] -= B.Teref ? 0 : Cem;
	B.Dol = B.DolM = Axir + N.Doldur + (N.Reaktiv() ? Cem * .3 : 0);
	Gruplar.Add(Gr, { Bi, P, Cem });
	if (Nv == FUQAS)
		if (UZerbeSistemi *Zs = UZerbeSistemi::Al(this)) Zs->Elan(B.Teref ? (N.Reaktiv() ? TEXT("Düşmənin reaktiv yaylımı") : TEXT("Düşmən artilleriyası")) : N.Reaktiv() ? TEXT("Reaktiv artilleriya") : TEXT("Artilleriya"), B.Teref, FVector(P.X, P.Y, YerH(P)), N.Xeb + B.Bil * .6, Ilk, Son - Ilk + .8);
	UE_LOG(LogTaktiki, Display, TEXT("ATIŞ %s%s: %d ədəd, məsafə %.0f m, doldurma %d (%.0f m/s), bucaq %.1f, uçuş %.1f s, zirvə %.0f m, səhv %.0f %.0f"), B.Teref ? TEXT("düşmən ") : TEXT(""), N.Qisa, Cem, FVector2D::Distance(P, A), H.Dol + 1, N.V0[H.Dol], FMath::RadiansToDegrees(H.Buc), H.T, H.Zirve, B.Xt.X, B.Xt.Y);
	return Ilk;
}
void AArtilleriya::AtisYenile(double Dt) {
	for (int32 I = Atislar.Num() - 1; I >= 0; I--) {
		FAtis &X = Atislar[I];
		if ((X.T -= Dt) > 0) continue;
		ATexnika *M = X.M.Get();
		if (!M || M->Susub()) {
			if (FGrup *G = Gruplar.Find(X.Grup)) G->Say--;
			Atislar.RemoveAt(I);
			continue;
		}
		FBat &B = Bat[X.Bi];
		const FTopNov &N = B.N();
		// hər atışın öz bucağı var (eyni anda düşmə): lülə ona çatana qədər gözləyir
		const FVector2D Yn2 = (X.P - D2(M->GetActorLocation()) / METR).GetSafeNormal();
		M->Tusla(FVector(Yn2.X * FMath::Cos(X.H.Buc), Yn2.Y * FMath::Cos(X.H.Buc), FMath::Sin(X.H.Buc)));
		if (M->LuleXeta() > .03 && (X.Goz += Dt) < 5) continue;
		FVector Ag = M->Merkez() / METR;
		M->BatareyaAtesi(&Ag);
		// sistematik səhv və bu atışın öz səpələnməsi başlanğıc sürətə və istiqamətə çevrilir
		const FVector2D Hx = X.P - D2(Ag);
		const double Ms = Hx.Size(), Ms0 = FVector2D::Distance(X.P, B.Yer()), Uz = B.Xt.X + Qauss(0, N.SUz * Ms) - (Ms - Ms0), Yan = B.Xt.Y + Qauss(0, N.SYan * Ms);
		const FVector2D Yn = Hx / Ms, Yd = (Yn * Ms + FVector2D(-Yn.Y, Yn.X) * Yan).GetSafeNormal();
		// uzununa səhv: bucaq sabit, sürət dəyişir. Məsafə sürətin kvadratı ilə mütənasibdir
		const double Kv = FMath::Sqrt(FMath::Clamp(1 + Uz / Ms, .5, 1.5));
		FUcan &U = Ucan.AddDefaulted_GetRef();
		U.N = &N;
		U.P = Ag;
		U.V0 = N.V0[X.H.Dol] * Kv;
		U.V = FVector(Yd.X * FMath::Cos(X.H.Buc), Yd.Y * FMath::Cos(X.H.Buc), FMath::Sin(X.H.Buc)) * (N.Reaktiv() ? 45 * Kv : U.V0);
		U.Hd = X.P, U.T = X.H.T;
		U.Teref = B.Teref, U.Bi = X.Bi, U.Grup = X.Grup, U.Nv = X.Nv, U.Kim = X.Kim;
		if (Hovuz.Num()) {
			U.C = Hovuz.Pop();
		} else {
			U.C = NewObject<UStaticMeshComponent>(this);
			U.C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			U.C->SetCanEverAffectNavigation(false);
			U.C->SetMobility(EComponentMobility::Movable);
			U.C->RegisterComponent();
			AddInstanceComponent(U.C);
		}
		U.C->SetStaticMesh(Mesh[N.Reaktiv() ? 2 : B.Nov == ETop::MINA ? 1 : 0]);
		U.C->SetWorldScale3D(FVector(B.Nov == ETop::SMERC ? 2.1 : B.Nov == ETop::TOS ? 1.25 : B.Nov == ETop::S3 ? 1.2 : 1));
		U.C->SetWorldLocationAndRotation(Ag * METR, U.V.Rotation());
		U.C->SetVisibility(true);
		if (N.Reaktiv()) { // mühərrikin işığı: eyni anda bir neçə raketdə
			if (Isiqlar.Num()) U.L = Isiqlar.Pop();
			else if (int32 Is = 0; [&] { for (const FUcan &Y : Ucan) Is += Y.L != nullptr; return Is < 5; }()) {
				U.L = NewObject<UPointLightComponent>(this);
				U.L->SetMobility(EComponentMobility::Movable);
				U.L->SetIntensityUnits(ELightUnits::Candelas);
				U.L->SetIntensity(9000);
				U.L->SetLightColor(FLinearColor(1, .62f, .30f));
				U.L->SetAttenuationRadius(6000);
				U.L->SetCastShadows(false);
				U.L->RegisterComponent();
				AddInstanceComponent(U.L);
			}
			if (U.L) U.L->SetVisibility(true);
		}
		if (B.Teref == 0) EksBatareya(X.Bi);
		else if (!M->bBelli && X.T > -9) { // atəş açan batareyanı səsindən və radardan tapırlar
			M->bBelli = true;
			ATaktikiOyun::Mesaj(this, FString::Printf(TEXT("Radar atəş açan batareyanı tapdı: %s. Xəritədədir"), *M->XeberAd()), TEXT("Topçu kəşfiyyatı"));
		}
		Atislar.RemoveAt(I);
	}
}
void AArtilleriya::Buraxil(int32 I) {
	FUcan &U = Ucan[I];
	if (U.C) U.C->SetVisibility(false), Hovuz.Add(U.C);
	if (U.L) U.L->SetVisibility(false), Isiqlar.Add(U.L);
	Ucan.RemoveAt(I);
}
void AArtilleriya::UcusYenile(double Dt) {
	AEffekt *F = AEffekt::Al(this);
	const ADunya *D = ADunya::Al(this);
	int32 Pt = 0; // bir kadrda iki partlayışdan çox olmasın
	for (int32 I = Ucan.Num() - 1; I >= 0; I--) {
		FUcan &U = Ucan[I];
		U.Qal += Dt;
		U.T -= Dt;
		bool bBit = false;
		while (U.Qal >= ADIM && !bBit) {
			if (Pt >= 2 && U.P.Z < YerH(D2(U.P)) + 60 && U.V.Z < 0) break; // növbəti kadr
			U.Qal -= ADIM;
			const FVector P0 = U.P;
			Addim(*U.N, U.V0, U.P, U.V, U.Yas);
			const double S = FVector::Dist(P0, U.P);
			const FVector Yn = U.V.GetSafeNormal();
			if (F && U.N->Muh > 0 && U.Yas < U.N->Muh + .3) { // raketin izi: uzaqlaşdıqca topalar seyrək və iri olur
				auto Ara = [](double M) { return M < 50 ? 2.5 : M < 220 ? 8.0 : 20.0; };
				if (U.IzM <= 0) U.IzM = 1;
				const double Yl = FVector::Dist(P0, U.P);
				const double Kc = U.Yas * 90;
				while (U.IzM < Yl) {
					F->Tustu(P0 + Yn * U.IzM, Kc < 50 ? 2.2 : Kc < 150 ? 4.5 : 8, Kc < 50 ? 2.6 : 3.6, .55, FVector::ZeroVector);
					U.IzM += Ara(Kc);
				}
				U.IzM -= Yl;
			} else if (U.L) {
				U.L->SetVisibility(false), Isiqlar.Add(U.L), U.L = nullptr;
			}
			if (U.Nv == ISIQ && U.Yas > 2 && U.V.Z < 0 && FVector2D::Distance(D2(U.P), U.Hd) < 45 + S) {
				AIsiqRaketi::At(GetWorld(), FVector(U.P.X, U.P.Y, YerH(D2(U.P))) * METR);
				Ses::Cal(this, TEXT("qumbaraatan"), U.P * METR, 4, 60);
				TapYoxla(U.P, *U.N, ISIQ);
				if (FGrup *G = Gruplar.Find(U.Grup)) G->Dusen = G->Say, G->T = 9;
				Buraxil(I);
				bBit = true;
				break;
			}
			const double Yh = YerH(D2(U.P));
			if (!U.bFit && U.V.Z < 0 && U.T < 1.8) U.bFit = true, Ses::Cal(this, TEXT("vizilti_a"), FVector(U.Hd.X, U.Hd.Y, YerH(U.Hd) + 30) * METR, U.N->Tnt > 20 ? 9 : 5, 40, U.N->Tnt > 20 ? .7 : 1);
			if (U.P.Z > Yh + 45 || U.Yas < .6) continue;
			FHitResult H;
			FCollisionQueryParams Q(SCENE_QUERY_STAT(MermiYolu), true, this);
			const bool bTq = D && D->Toqqusur(U.P);
			if (GetWorld()->LineTraceSingleByChannel(H, P0 * METR, (U.P + Yn * .3) * METR, KANAL_GULLE, Q)) {
				Pt++;
				Dusdu(I, FVector(H.ImpactPoint + H.ImpactNormal * 12) / METR, &H, Yn);
				bBit = true;
			} else if (U.P.Z < Yh - (bTq ? 3 : 0)) { // döyüş sahəsindən kənarda toqquşma toru yoxdur
				Pt++;
				Dusdu(I, FVector(U.P.X, U.P.Y, Yh + .12), nullptr, Yn);
				bBit = true;
			} else if (U.Yas > 90) {
				Buraxil(I);
				bBit = true;
			}
		}
		if (bBit) continue;
		const FVector Q = (U.P + U.V * U.Qal) * METR;
		if (U.C) U.C->SetWorldLocationAndRotation(Q, U.V.Rotation());
		if (U.L) U.L->SetWorldLocation(Q - U.V.GetSafeNormal() * 220);
	}
}
void AArtilleriya::Dusdu(int32 I, const FVector &Q, const FHitResult *H, const FVector &Yn) {
	const FUcan U = Ucan[I];
	Buraxil(I);
	SonDeydi = { Q, GetWorld()->GetTimeSeconds() };
	if (FGrup *G = Gruplar.Find(U.Grup)) {
		G->Dusen++;
		G->Cem += D2(Q) - U.Hd;
		G->T = 1.2;
		G->bBax |= Gorunur(D2(Q));
	}
	AEffekt *F = AEffekt::Al(this);
	if (U.Nv == TUSTU) {
		if (F) F->Perde(Q);
		Ses::Cal(this, TEXT("qumbaraatan"), Q * METR, 4, 40);
		TapYoxla(Q, *U.N, TUSTU);
		return;
	}
	AOyuncu *Kim = U.Kim.Get();
	TGuardValue<const TCHAR *> Ad(Partlayis::CariAd, U.Teref ? (U.N->Reaktiv() ? TEXT("düşmənin reaktiv artilleriyası") : TEXT("düşmən artilleriyası")) : TEXT("öz artilleriyamız"));
	if (ATexnika *T = H ? Cast<ATexnika>(H->GetActor()) : nullptr) T->Vur(U.N->Desme, Q, Yn, Kim, U.Teref); // birbaşa dəydi
	Partlayis::Partlat(GetWorld(), Q, U.N->Tnt, U.N->Polad, 0, Kim);
	if (U.N->T == ETex::TOS && F && FMath::FRand() < .4) F->Yandir(Q, Ixtiyari(1.6, 3), Ixtiyari(12, 22));
	TapYoxla(Q, *U.N, FUQAS);
}

// ---------- düzəliş ----------
bool AArtilleriya::Gorunur(const FVector2D &P) const {
	if (const ABolme *B = ABolme::Al(this); B && B->Aktiv()) {
		const FVector A = B->Kam->GetComponentLocation() / METR;
		if (FVector::Dist(A, FVector(P.X, P.Y, A.Z)) < 2200) return true;
	}
	if (Qs->Pua && Qs->Pua->GetActorLocation().Z > 0) return true;
	for (const ACanli *K : ACanli::Hami(GetWorld()))
		if (!K->Teref && K->Sagdir() && FVector2D::Distance(D2(K->GetActorLocation()) / METR, P) < 700) return true;
	return false;
}
/// Yaylımın hamısı düşəndə müşahidəçi orta yayınmanı deyir, batareya nişanı düzəldir
void AArtilleriya::Duzelis(FGrup &G) {
	FBat &B = Bat[G.Bi];
	if (B.Teref || G.Dusen <= 0 || !G.bBax || FVector2D::Distance(G.P, B.Son) > 150) return;
	const FVector2D Yn = (G.P - B.Yer()).GetSafeNormal(), X = G.Cem / G.Dusen;
	const double Uz = FVector2D::DotProduct(X, Yn), Yan = FVector2D::DotProduct(X, FVector2D(-Yn.Y, Yn.X));
	// müşahidənin dəqiqliyi: çox mərmi düşəndə orta nöqtə yaxşı bilinir
	const double K = G.Dusen > 3 ? .15 : .30;
	B.Xt = B.Xt * K + FVector2D(Qauss(0, 2.5), Qauss(0, 1.5));
	B.Bil = FMath::Max(B.Bil * K, 3.0);
	B.Duz++;
	FString S;
	if (FMath::Abs(Uz) >= 8) S = FString::Printf(TEXT("%.0f m %s"), FMath::RoundToDouble(FMath::Abs(Uz) / 5) * 5, Uz > 0 ? TEXT("yaxın") : TEXT("uzaq"));
	if (FMath::Abs(Yan) >= 6) S += FString::Printf(TEXT("%s%.0f m %s"), S.IsEmpty() ? TEXT("") : TEXT(", "), FMath::RoundToDouble(FMath::Abs(Yan) / 5) * 5, Yan > 0 ? TEXT("sola") : TEXT("sağa"));
	if (G.Bi == Oyuncunun || S.IsEmpty() || B.Duz == 1) ATaktikiOyun::Mesaj(this, S.IsEmpty() ? FString(TEXT("Hədəfdədir, düzəliş lazım deyil")) : TEXT("Düzəliş: ") + S, TEXT("Müşahidəçi"));
}

// ---------- komandirin çağırışı ----------
FVector2D AArtilleriya::Merkez(const FBat &B) const {
	FVector2D P(0, 0);
	int32 N = 0;
	for (const auto &M : B.Hal == YOLDA && B.Yuk.Num() ? B.Yuk : B.M)
		if (M.IsValid()) P += D2(M->GetActorLocation()) / METR, N++;
	return N ? P / N : B.Yer();
}
bool AArtilleriya::Cagir(ETop T, const FVector2D &P, int32 Say, AOyuncu *Kim, double *T0, double Hz) {
	const int32 Bi = int32(T);
	FBat &B = Bat[Bi];
	if (!Canli(B)) return false;
	const FHell H = BatHelli(B, P);
	if (!H.bVar) return false;
	B.Say[0] = FMath::Max(B.Say[0], Say + 2); // çağırışın sursatı ayrıca hesablanıb
	FIs X{ Bi, P, Say, Kim };
	X.Hz = Hz;
	if (Hz >= 0 || B.N().Reaktiv() || (FVector2D::Distance(P, B.Son) < 150 && B.Duz > 0)) X.Mer = 2; // tuşlanmış hədəf: birbaşa təsir atəşi
	Isler.Add(X);
	if (T0) *T0 = H.T + (B.Hal == HAZIR ? 1 : 20);
	return true;
}
void AArtilleriya::IslerYenile(double Dt) {
	for (int32 I = Isler.Num() - 1; I >= 0; I--) {
		FIs &X = Isler[I];
		FBat &B = Bat[X.Bi];
		X.T += Dt;
		if (!Canli(B) || X.T > 120) {
			ATaktikiOyun::Mesaj(this, TEXT("Atəşi yerinə yetirə bilmirik"), B.N().Qisa);
			Isler.RemoveAt(I);
			continue;
		}
		if (X.Mer == 1) { // sınaq mərmisinin düşməsi və düzəliş gözlənilir
			if (B.Duz <= 0 && X.T < 45) continue;
			X.Mer = 2;
		}
		if (!Hazir(B)) continue;
		if (X.Mer == 0) {
			if (Atis(X.Bi, X.P, 1, FUQAS, SINAQ, X.Kim.Get()) < 0) X.Mer = 2;
			else X.Mer = 1, B.Dol = FMath::Min(B.Dol, 5.0), X.T = 0;
			continue;
		}
		if (UZerbeSistemi::YaxinDost(GetWorld(), 0, FVector(X.P.X, X.P.Y, YerH(X.P)), B.N().Yax)) { // düzəliş vaxtı bizimkilər yaxınlaşıb
			if (X.T < 60) continue;
		}
		const double T = Atis(X.Bi, X.P, X.Say, FUQAS, YAYLIM, X.Kim.Get(), nullptr, X.Hz);
		if (T > 0 && X.Hz < 0) ATaktikiOyun::Mesaj(this, FString::Printf(TEXT("Təsir atəşi: %d %s, %.0f saniyə. Başını aşağı tut!"), X.Say, B.N().Reaktiv() ? TEXT("raket") : TEXT("mərmi"), T), B.N().Qisa);
		Isler.RemoveAt(I);
	}
}

// ---------- yerdəyişmə ----------
bool AArtilleriya::YerDeyis(int32 Bi) {
	FBat &B = Bat[Bi];
	if (B.Hal != HAZIR || B.Mv.Num() < 2 || !Canli(B)) return false;
	for (int32 I = Atislar.Num() - 1; I >= 0; I--)
		if (Atislar[I].Bi == Bi) { // qalan atışlar dayandırılır, sursat geri qayıdır
			B.Say[Atislar[I].Nv] += B.Teref ? 0 : 1;
			if (FGrup *G = Gruplar.Find(Atislar[I].Grup)) G->Say--;
			Atislar.RemoveAt(I);
		}
	const int32 Yn = (B.Mi + 1) % B.Mv.Num();
	TArray<TPair<FVector2D, FVector2D>> L; // maşınların yolu
	const FVector2D Mk = Qs->Emr().Mk;
	const TArray<TWeakObjectPtr<ATexnika>> &G = B.Yuk.Num() ? B.Yuk : B.M;
	for (int32 I = 0; I < G.Num(); I++) {
		const FVector2D Hd = Yuva(B, Yn, B.Yuk.Num() == 1 ? 1 : I) + (B.Yuk.Num() ? Vek(Yon()) * 15 : FVector2D::ZeroVector);
		L.Add({ (G[I].IsValid() ? D2(G[I]->GetActorLocation()) / METR : B.Yer()) + Mk, Hd + Mk });
	}
	B.Yol = Async(EAsyncExecution::ThreadPool, [Em = Qs->Emr(), L] {
		TArray<TArray<FVector2D>> R;
		for (const auto &X : L) {
			TArray<FVector2D> &Y = R.Add_GetRef(Emeliyyat::YolTap(Em, X.Key, X.Value, true));
			for (FVector2D &P : Y) P -= Em.Mk;
		}
		return R;
	});
	B.bYol = true;
	B.Mi = Yn;
	B.Hal = YIGILIR;
	B.HalT = B.N().Yig;
	B.Dol = 0;
	B.Son = FVector2D(1e9, 1e9), B.Duz = 0;
	for (const auto &M : B.M) // lülə yürüş vəziyyətinə
		if (M.IsValid() && !M->Susub()) M->Tusla(M->GetActorForwardVector() + FVector(0, 0, M->Nov == ETex::MINA ? 1.5 : .06));
	UE_LOG(LogTaktiki, Display, TEXT("YERDƏYİŞMƏ: %s%s, %d-ci mövqeyə"), B.Teref ? TEXT("düşmən ") : TEXT(""), B.N().Qisa, Yn + 1);
	return true;
}
/// Maşınlar mövqeyə çatıb: hamısı öz yerində durur
void AArtilleriya::Yerles(FBat &B) {
	const double Yw = Yon() + (B.Teref ? 0 : 180);
	for (int32 I = 0; I < B.M.Num(); I++) {
		ATexnika *M = B.M[I].Get();
		if (!M || M->bDagildi) continue;
		const FVector2D Y = Yuva(B, B.Mi, I);
		if (M->Yerisiz()) M->Kocur(Y, Yw), M->Gizlet(false);
		else if (!M->bDayanib && FVector2D::Distance(D2(M->GetActorLocation()) / METR, Y) > 25) M->Kocur(Y, Yw); // ilişib: kamera baxmayan yerdə düzəlir
		M->Yol.Reset();
		M->bSabit = true;
	}
	for (int32 I = 0; I < B.Yuk.Num(); I++)
		if (ATexnika *Y = B.Yuk[I].Get(); Y && !Y->bDagildi) {
			const FVector2D P = Yuva(B, B.Mi, B.Yuk.Num() == 1 ? 1 : I) + Vek(Yon()) * 15;
			if (FVector2D::Distance(D2(Y->GetActorLocation()) / METR, P) > 25 && !Y->bDayanib) Y->Kocur(P, Yon() + 90);
			Y->Yol.Reset();
			Y->bSabit = true;
		}
}
void AArtilleriya::BatYenile(int32 Bi, double Dt) {
	FBat &B = Bat[Bi];
	B.Dol = FMath::Max(B.Dol - Dt, 0.0);
	if (B.GelT >= 0 && (B.GelT -= Dt) < 0) B.GelT = -1;
	if (B.Hal == HAZIR) {
		B.Iz = FMath::Max(B.Iz - Dt * .006, 0.0);
		// az qalanda arxadan sursat maşını gəlir
		if (!B.Teref && B.Say[0] < (B.N().Reaktiv() ? B.N().Paket[0] : B.M.Num())) {
			if (B.SurT <= 0) B.SurT = B.N().Reaktiv() ? 70 : 45;
			else if ((B.SurT -= Dt) <= 0) {
				const int32 N = B.N().Reaktiv() ? B.N().Paket[1] : B.M.Num() * 4;
				B.Say[0] += N;
				B.SurT = 0;
				if (Bi == Oyuncunun) ATaktikiOyun::Mesaj(this, FString::Printf(TEXT("Sursat maşını gəldi: %d %s"), N, B.N().Reaktiv() ? TEXT("raket") : TEXT("mərmi")), B.N().Qisa);
			}
		}
		return;
	}
	B.HalT -= Dt;
	TArray<TWeakObjectPtr<ATexnika>> &G = B.Yuk.Num() ? B.Yuk : B.M;
	if (B.Hal == YIGILIR) {
		if (B.HalT > 0 || (B.bYol && !B.Yol.IsReady())) return;
		const TArray<TArray<FVector2D>> L = B.Yol.Get();
		B.bYol = false;
		for (int32 I = 0; I < G.Num(); I++) {
			ATexnika *M = G[I].Get();
			if (!M || M->bDagildi || !L.IsValidIndex(I) || L[I].Num() < 2) continue;
			M->Get(L[I]);
		}
		B.Hal = YOLDA;
		B.HalT = 110;
		return;
	}
	if (B.Hal == YOLDA) {
		// qoşquda: top maşının arxasınca gedir (D-30 lüləsindən qoşulur), minaatan kuzovdadır
		for (int32 I = 0; I < B.M.Num() && B.Yuk.Num(); I++) {
			ATexnika *M = B.M[I].Get();
			const ATexnika *Y = B.Yuk[FMath::Min(I, B.Yuk.Num() - 1)].Get();
			if (!M || !Y || M->bDagildi) continue;
			if (B.Nov == ETop::MINA) {
				M->Gizlet(true);
			} else if (!Y->bDagildi) {
				const FVector2D P = D2(Y->GetActorLocation()) / METR - D2(Y->GetActorForwardVector()) * 7.4;
				M->Kocur(P, Y->GetActorRotation().Yaw);
				M->Tusla(M->GetActorForwardVector() + FVector(0, 0, .05));
			}
		}
		bool b = true;
		for (const auto &M : G) b &= !M.IsValid() || M->bDagildi || M->bDayanib || (!M->Yol.Num() && FMath::Abs(M->V) < .6);
		if (!b && B.HalT > 0) return;
		UE_LOG(LogTaktiki, Display, TEXT("YERDƏYİŞMƏ: %s çatdı, %.0f s%s"), B.N().Qisa, 110 - B.HalT, b ? TEXT("") : TEXT(" (gecikdi, yerinə qoyuldu)"));
		Yerles(B);
		B.Hal = ACILIR;
		B.HalT = B.N().Acil;
		return;
	}
	if (B.HalT > 0) return;
	B.Hal = HAZIR;
	B.Iz = 0;
	Tusla(B, B.Teref ? FVector2D(0, 0) : Qs->Yerli(Qs->Emr().H));
	if (Bi == Oyuncunun) ATaktikiOyun::Mesaj(this, TEXT("Yeni mövqedəyik, atəşə hazırıq"), B.N().Qisa);
}

// ---------- əks-batareya mübarizəsi ----------
/// Hər atış mövqeni bir az da ələ verir. Dolanda düşmən artilleriyası cavab atəşi açır
void AArtilleriya::EksBatareya(int32 Bi) {
	FBat &B = Bat[Bi];
	const double Ev = B.Iz;
	B.Iz = FMath::Min(B.Iz + B.N().Iz * (Qs->Emr().Guc ? 1 : .7), 1.3);
	if (Ev < .65 && B.Iz >= .65 && Bi == Oyuncunun) ATaktikiOyun::Mesaj(this, TEXT("Çox atdıq, yerimizi tapa bilərlər. [R] ilə mövqeni dəyiş"), B.N().Qisa);
	if (B.Iz < 1 || B.GelT >= 0 || EksT > 0) return;
	for (int32 I = int32(ETop::SAY); I < Bat.Num(); I++) {
		FBat &D = Bat[I];
		if (!Hazir(D)) continue;
		const FVector2D P = B.Yer() + FVector2D(Qauss(0, 16), Qauss(0, 16));
		D.Dol = 0;
		const double T = Atis(I, P, D.N().Reaktiv() ? 10 : 5, FUQAS, YAYLIM, nullptr, nullptr, 14);
		if (T < 0) continue;
		B.GelT = T;
		EksT = 50;
		B.Iz = .55;
		if (Bi == Oyuncunun) Ses::Ui(this, TEXT("tx_siren"), -4);
		ATaktikiOyun::Mesaj(this, FString::Printf(TEXT("Düşmən radarı %s batareyasını tapdı! %.0f saniyəyə üstünə atəş düşür%s"), B.N().Qisa, T, Bi == Oyuncunun ? TEXT(". [R] yerini dəyiş!") : TEXT("")), TEXT("Topçu kəşfiyyatı"));
		return;
	}
}
bool AArtilleriya::DusmenAtesi(const FVector2D &P) {
	TArray<int32> L;
	for (int32 I = int32(ETop::SAY); I < Bat.Num(); I++)
		if (Hazir(Bat[I])) L.Add(I);
	while (L.Num()) {
		const int32 K = FMath::RandHelper(L.Num()), I = L[K];
		L.RemoveAt(K);
		FBat &B = Bat[I];
		const double T = Atis(I, P, B.N().Reaktiv() ? 12 : B.Nov == ETop::MINA ? 5 : 3, FUQAS, YAYLIM, nullptr);
		if (T < 0) continue;
		if (B.N().Reaktiv()) ATaktikiOyun::Mesaj(this, TEXT("Düşmənin reaktiv qurğusu işləyir! Səngərə, uzan!"));
		else if (!bIlkEks) bIlkEks = true, ATaktikiOyun::Mesaj(this, TEXT("Düşmən artilleriyası atəş açır! Yerini dəyiş, topu məhv et"));
		B.AxT = B.Dol + Ixtiyari(4, 9); // sonra mövqeni dəyişir
		return true;
	}
	return false;
}
/// Oyunçunun idarə etmədiyi batareyalar: aşkarlananda köçür, düşmən batareyasına cavab verir
void AArtilleriya::SuniKomandir(int32 Bi, double Dt) {
	FBat &B = Bat[Bi];
	if (B.Hal != HAZIR || !Canli(B)) return;
	if (B.Teref) {
		if (B.AxT > 0 && (B.AxT -= Dt) <= 0 && B.Mv.Num() > 1) YerDeyis(Bi);
		return;
	}
	if (Bi == Oyuncunun) return;
	if (B.GelT > 3 && YerDeyis(Bi)) return;
	if (Qs->Emr().bSizma) return; // kəşfiyyatda batareyalar susur: dəstə özü çağırmasa, atəş yerimizi bildirər
	if ((B.AxT -= Dt) > 0) return;
	B.AxT = 1;
	if (Bi != int32(ETop::S1) && Bi != int32(ETop::D30)) return; // əks-batareya işi 122 mm-liklərindir
	if (!Hazir(B) || B.Say[0] < 6) return;
	for (const FIs &X : Isler)
		if (X.Bi == Bi) return;
	for (int32 I = int32(ETop::SAY); I < Bat.Num(); I++) {
		const FBat &D = Bat[I];
		const ATexnika *M = D.M[0].Get();
		if (!M || M->Susub() || !M->bBelli || D.Hal != HAZIR) continue;
		if (D.GelT > 0) continue;
		const FVector2D P = D2(M->GetActorLocation()) / METR;
		if (UZerbeSistemi::YaxinDost(GetWorld(), 0, M->GetActorLocation() / METR, 140)) continue;
		const double T = Atis(Bi, P, 6, FUQAS, YAYLIM, nullptr);
		if (T < 0) continue;
		Bat[I].GelT = T + 8;
		B.AxT = 75;
		ATaktikiOyun::Mesaj(this, FString::Printf(TEXT("Əks-batareya atəşi: %s, altı mərmi, %.0f saniyə"), *M->XeberAd(), T), B.N().Qisa);
		return;
	}
}

// ---------- tapşırıqlar ----------
void AArtilleriya::TapVer(double Dt) {
	for (int32 I = Tap.Num() - 1; I >= 0; I--) {
		FTap &X = Tap[I];
		if (X.Nov == EKS || X.Nov == ZIREH) {
			if (!X.M.IsValid() || X.M->Susub() || (X.Nov == ZIREH && X.M->bDayanib)) {
				EksVur += X.Nov == EKS;
				TapBitir(I, true);
				continue;
			}
			X.P = D2(X.M->GetActorLocation()) / METR;
		}
		if ((X.T -= Dt) <= 0) TapBitir(I, false);
	}
	if ((TapT -= Dt) > 0 || Tap.Num() >= 2) return;
	TapT = Ixtiyari(16, 28);
	const FEmr &E = Qs->Emr();
	const FVector2D H = Qs->Yerli(E.H);
	UWorld *W = GetWorld();
	auto Var = [&](const ATexnika *M) { return Tap.ContainsByPredicate([M](const FTap &X) { return X.M.Get() == M; }); };
	auto Uzaq = [&](const FVector2D &P, double R) { return UZerbeSistemi::YaxinDost(W, 0, FVector(P.X, P.Y, YerH(P)), R) == nullptr; };
	auto Ver = [&](FTap X) {
		ATaktikiOyun::Mesaj(this, X.Ad + TEXT(". ") + X.Meslehet, TEXT("Qərargah"));
		Ses::Ui(this, TEXT("klik"), -4, 1.2);
		UE_LOG(LogTaktiki, Display, TEXT("TAPŞIRIQ: %s (%.0f %.0f)"), *X.Ad, X.P.X, X.P.Y);
		Tap.Add(MoveTemp(X));
	};
	// əvvəl atəş açan batareya, sonra zenit və zirehli texnika
	for (int32 K = 0; K < 2; K++)
		for (ATexnika *M : Qs->Texnika) {
			if (!M || M->Teref != 1 || M->Susub() || !M->bBelli || M->bDayanib || Var(M)) continue;
			if (M->Artilleriya() != (K == 0) || !Uzaq(D2(M->GetActorLocation()) / METR, 110)) continue;
			FTap X;
			X.Nov = K ? ZIREH : EKS;
			X.M = M, X.P = D2(M->GetActorLocation()) / METR;
			X.T = 110, X.R = 50;
			X.Ad = K ? FString::Printf(TEXT("Texnikanı vur: %s"), *M->XeberAd()) : FString::Printf(TEXT("Əks-batareya: %s"), *M->XeberAd());
			X.Meslehet = K ? TEXT("152 mm və ya düzəlişdən sonra təsir atəşi") : M->Yerisiz() ? TEXT("sınaq mərmisi, düzəliş, sonra təsir atəşi") : TEXT("tez vur, atəşdən sonra yerini dəyişir");
			Ver(X);
			return;
		}
	const ATaktikiOyun *G = ATaktikiOyun::Al(this);
	FVector2D Bz(0, 0);
	int32 N = 0;
	for (const ACanli *K : ACanli::Hami(W))
		if (const AEsger *A = Cast<AEsger>(K); A && !A->Teref && A->Doyuscu() && !A->bIcerde && !A->bGirov) Bz += D2(A->GetActorLocation()) / METR, N++;
	if (!N) return;
	Bz /= N;
	const double Ms = FVector2D::Distance(Bz, H);
	TArray<const AEsger *> Dl;
	for (const ACanli *K : ACanli::Hami(W))
		if (const AEsger *A = Cast<AEsger>(K); A && A->Teref == 1 && A->Doyuscu() && G->Kesf.Contains(const_cast<ACanli *>(K)) && Uzaq(D2(A->GetActorLocation()) / METR, 100)) Dl.Add(A);
	if (E.Gun == EGun::Gece && FMath::FRand() < .4) {
		FTap X;
		X.Nov = ISIQT, X.P = H, X.T = 60, X.R = 150;
		X.Ad = TEXT("Hədəfi işıqlandır"), X.Meslehet = TEXT("minaatan və ya D-30 ilə işıq mərmisi");
		Ver(X);
	} else if (Ms > 150 && Ms < 480 && FMath::FRand() < .4) { // hücumun qabağında pərdə
		FTap X;
		X.Nov = TUSTUP, X.P = H + (Bz - H) * .38, X.T = 75, X.R = 55, X.Lazim = 3;
		X.Ad = TEXT("Tüstü pərdəsi qoy"), X.Meslehet = TEXT("üç tüstü mərmisi, dəstə arxasınca keçəcək");
		Ver(X);
	} else if (Dl.Num()) {
		const AEsger *A = Dl[FMath::RandHelper(Dl.Num())];
		FTap X;
		X.Nov = SUSDUR, X.P = D2(A->GetActorLocation()) / METR, X.T = 80, X.R = 45, X.Lazim = 5;
		X.Ad = TEXT("Atəş nöqtəsini susdur"), X.Meslehet = TEXT("qırx beş metrin içinə beş mərmi");
		Ver(X);
	} else if (Ms > 260) {
		FTap X;
		X.Nov = BARAJ, X.P = H - (Bz - H).GetSafeNormal() * 30, X.T = 90, X.R = 90, X.Lazim = 10;
		X.Ad = TEXT("Hücumdan əvvəl mövqeləri döy"), X.Meslehet = TEXT("doxsan metrin içinə on mərmi və ya raket");
		if (Uzaq(X.P, 200)) Ver(X);
	}
}
void AArtilleriya::TapYoxla(const FVector &Q, const FTopNov &N, EMermiN Nv) {
	for (int32 I = Tap.Num() - 1; I >= 0; I--) {
		FTap &X = Tap[I];
		if (FVector2D::Distance(X.P, D2(Q)) > X.R * (N.Tnt > 20 ? 1.3 : 1)) continue;
		if (X.Nov == TUSTUP ? Nv != TUSTU : X.Nov == ISIQT ? Nv != ISIQ : X.Nov == SUSDUR || X.Nov == BARAJ ? Nv != FUQAS : true) continue;
		X.Olan += N.Tnt > 20 ? 4 : 1;
		if (X.Olan >= X.Lazim) TapBitir(I, true);
	}
}
void AArtilleriya::TapBitir(int32 I, bool b) {
	const FTap X = Tap[I];
	Tap.RemoveAt(I);
	(b ? TapBitdi : TapQacdi)++;
	if (b && Bat.IsValidIndex(Oyuncunun)) { // mükafat: bu batareyaya sursat
		FBat &B = Bat[Oyuncunun];
		B.Say[0] += B.N().Reaktiv() ? B.N().Paket[0] : B.M.Num() * 2;
	}
	Ses::Ui(this, TEXT("klik"), -2, b ? 1.5 : .6);
	ATaktikiOyun::Mesaj(this, b ? TEXT("Tapşırıq yerinə yetirildi: ") + X.Ad + TEXT(". Sursat göndərildi") : TEXT("Vaxt keçdi: ") + X.Ad, TEXT("Qərargah"));
	UE_LOG(LogTaktiki, Display, TEXT("TAPŞIRIQ %s: %s"), b ? TEXT("YERİNƏ YETDİ") : TEXT("VAXTI KEÇDİ"), *X.Ad);
	TapT = FMath::Max(TapT, 7.0);
}

void AArtilleriya::Tick(float Dtf) {
	Super::Tick(Dtf);
	const ATaktikiOyun *G = ATaktikiOyun::Al(this);
	if (!G || G->Hal != ATaktikiOyun::GEDIR || !Qs) return;
	const double Dt = Dtf;
	EksT = FMath::Max(EksT - Dt, 0.0);
	for (int32 I = 0; I < Bat.Num(); I++) BatYenile(I, Dt), SuniKomandir(I, Dt);
	IslerYenile(Dt);
	AtisYenile(Dt);
	UcusYenile(Dt);
	for (auto I = Gruplar.CreateIterator(); I; ++I) {
		FGrup &X = I.Value();
		if (X.Dusen < X.Say) continue;
		if ((X.T -= Dt) > 0 && X.Say > 0) continue;
		if (X.T > -5) Duzelis(X);
		I.RemoveCurrent();
	}
	if (const ABolme *B = ABolme::Al(this); B && B->Artilleriya()) TapVer(Dt);
	else Oyuncunun = -1;
}
