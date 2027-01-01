#include "Qosun.h"

#include "Async/Async.h"
#include "Dunya.h"
#include "EngineUtils.h"
#include "Esger.h"
#include "Gulle.h"
#include "Hava.h"
#include "Menyu.h"
#include "Oyuncu.h"
#include "Partlayis.h"
#include "Ses.h"
#include "TaktikiOyun.h"
#include "Texnika.h"

namespace {
TWeakObjectPtr<AQosun> Cari;
FVector2D Vek(double Dr) { return FVector2D(FMath::Cos(FMath::DegreesToRadians(Dr)), FMath::Sin(FMath::DegreesToRadians(Dr))); }
double Bucaq(const FVector2D &V) { return FMath::RadiansToDegrees(FMath::Atan2(V.Y, V.X)); }
} // namespace

AQosun::AQosun() { PrimaryActorTick.bCanEverTick = true; }
AQosun *AQosun::Al(const UObject *W) { return Cari.IsValid() && W && Cari->GetWorld() == W->GetWorld() ? Cari.Get() : nullptr; }
const TCHAR *AQosun::DestekAd(int32 I) {
	static const TCHAR *L[] = { TEXT("Topçu"), TEXT("Su-25"), TEXT("PUA"), TEXT("Mi-24") };
	return L[FMath::Clamp(I, 0, 3)];
}
FVector2D AQosun::Uzaq(double Sap, double M) const { return Yerli(E.H) + Vek(E.Yon + Sap) * M; }

void AQosun::Qur(const FEmr &X) {
	Cari = this;
	E = X;
	Cixib.SetNumZeroed(E.Biz.Num());
	UWorld *W = GetWorld();
	ATaktikiOyun *G = ATaktikiOyun::Al(this);
	// düşmənin texnikası
	for (const FDusmenQ &D : E.Dus) {
		if (D.Nov < EDusmen::TANK) continue;
		static const ETex Nv[] = { ETex::TANK, ETex::PDM, ETex::TOP, ETex::OSA };
		ATexnika *M = ATexnika::Yarat(W, Nv[int32(D.Nov) - int32(EDusmen::TANK)], 1, Yerli(D.P), D.Yaw);
		if (!M) continue;
		M->No = Texnika.Num();
		M->bSabit = true;
		M->bBelli = D.bBelli;
		Texnika.Add(M);
	}
	// bizim yerüstü qüvvələr əvvəldən çıxış mövqeyindədir
	static const TCHAR *Sl[6] = { TEXT("HK416"), TEXT("M4A1"), TEXT("M249"), TEXT("RPG-7"), TEXT("M4A1"), TEXT("M110") };
	static const TCHAR *Ad[12] = { TEXT("Kamran"), TEXT("Tofiq"), TEXT("Vüsal"), TEXT("Samir"), TEXT("Anar"), TEXT("Elnur"), TEXT("Ruslan"), TEXT("Fərid"), TEXT("Zaur"), TEXT("İlqar"), TEXT("Emin"), TEXT("Cavid") };
	int32 No = 0;
	for (int32 I = 0; I < E.Biz.Num(); I++) {
		const FQuvve &Q = E.Biz[I];
		if (!Q.Noqte.Num()) continue;
		switch (Q.Nov) {
			case EQuvve::TANK:
			case EQuvve::PDM: {
				const FVector2D P = Yerli(Q.Noqte[0]);
				ATexnika *M = ATexnika::Yarat(W, Q.Nov == EQuvve::TANK ? ETex::TANK : ETex::PDM, 0, P, Bucaq((Q.Yol.Num() > 1 ? Q.Yol[1] : E.H) - Q.Noqte[0]));
				if (!M) break;
				M->No = Texnika.Num();
				M->bSabit = true;
				M->Ad = Q.Nov == EQuvve::TANK ? FString::Printf(TEXT("Tank %d"), I) : FString::Printf(TEXT("PDM %d"), I);
				Texnika.Add(M);
				Maslar.Add(I, M);
				break;
			}
			case EQuvve::MANQA: {
				FManqa &Mq = Manqa.Add(I);
				for (int32 K = 0; K < 6; K++) {
					FEsgerQur Z;
					Z.Teref = 0, Z.bBot = true, Z.Silah = Sl[K], Z.Ad = Ad[No % 12], Z.Model = No, Z.Sira = 20 + No++, Z.bCihaz = E.Gun == EGun::Gece;
					const FVector2D P = Yerli(Q.Noqte[0]) + Vek(E.Yon + 90) * ((K - 2.5) * 2.6) + Vek(E.Yon) * (K % 2 * 2.2);
					if (AEsger *A = AEsger::Yarat(W, G->YerTap(P.X, P.Y), E.Yon + 180, Z)) Mq.L.Add(A);
				}
				if (Q.Daxil != EDaxil::PIYADA)
					for (const TWeakObjectPtr<AEsger> &A : Mq.L) A->Icerde(this);
				break;
			}
			case EQuvve::DESTE: {
				if (Q.Daxil == EDaxil::PIYADA || !G->Oyuncu()) break;
				const FVector2D H = Yerli(Q.Noqte[0]), D0 = H + Vek(E.Yon) * 2700;
				Desant = AHava::Yarat(W, EHava::MI17, 0, D0, 70, E.Yon + 180);
				TArray<AEsger *> L;
				for (AEsger *A : G->Deste) L.Add(A);
				Desant->Mindir(G->Oyuncu(), L);
				if (Q.Daxil == EDaxil::HELI) Desant->Enis({ H + Vek(E.Yon) * 700, H });
				else Desant->Atil({ H + Vek(E.Yon) * 900, H });
				Cixib[I] = 1;
				break;
			}
			case EQuvve::SU25: Qalan[D_SU25]++; break;
			case EQuvve::MI24: Qalan[D_MI24]++; break;
			case EQuvve::PUA: Qalan[D_PUA] += 3; break;
			default: break;
		}
	}
	// əks-hücumun texnikasının yolu arxa planda hesablanır
	for (int32 I = 0; I < 2; I++)
		DalgaYol[I] = Async(EAsyncExecution::ThreadPool, [Em = E, I] {
			for (int32 K = 0; K < 10; K++) {
				const FVector2D A = Em.H + Vek(Em.Yon + 180 + (K % 2 ? 1 : -1) * (K * 9 + I * 25)) * (720 + K * 25), B = Em.H + Vek(Em.Yon + 180 + (K % 2 ? 20 : -20)) * 45;
				TArray<FVector2D> L = Emeliyyat::YolTap(Em, A, B, true);
				if (L.Num() > 1) return L;
			}
			return TArray<FVector2D>();
		});
	UE_LOG(LogTaktiki, Display, TEXT("QOŞUN: %d texnika, %d manqa, düşmən mövqeyi %d"), Texnika.Num(), Manqa.Num(), E.Dus.Num());
}
bool AQosun::DesantGozlenir() const { return Desant && Desant->Oy; }

void AQosun::Cixar(int32 I) {
	const FQuvve &Q = E.Biz[I];
	UWorld *W = GetWorld();
	const FVector2D H = Yerli(Q.Noqte.Last());
	auto Yrl = [&](const TArray<FVector2D> &L) { TArray<FVector2D> C; for (const FVector2D &P : L) C.Add(Yerli(P)); return C; };
	switch (Q.Nov) {
		case EQuvve::TANK:
		case EQuvve::PDM:
			if (ATexnika *M = Maslar.FindRef(I).Get(); M && !M->Surucu && Q.Yol.Num() > 1) M->Get(Yrl(Q.Yol)), ATaktikiOyun::Mesaj(this, TEXT("Hərəkətə başladıq"), M->Ad);
			break;
		case EQuvve::MANQA: {
			FManqa *Mq = Manqa.Find(I);
			if (!Mq) break;
			if (Q.Daxil == EDaxil::PIYADA) {
				Mq->Yol = Yrl(Q.Yol.Num() ? Q.Yol : Q.Noqte);
				Mq->Yi = 0;
				break;
			}
			const FVector2D P = Yerli(Q.Noqte[0]);
			AHava *M = AHava::Yarat(W, EHava::MI17, 0, P + Vek(E.Yon + 8) * 2900, 70, E.Yon + 188);
			TArray<AEsger *> L;
			for (const TWeakObjectPtr<AEsger> &A : Mq->L)
				if (A.IsValid()) L.Add(A.Get());
			M->Mindir(nullptr, L);
			if (Q.Daxil == EDaxil::HELI) M->Enis({ P + Vek(E.Yon) * 700, P });
			else M->Atil({ P + Vek(E.Yon) * 900, P });
			Mq->Yol = Yrl(Q.Yol.Num() ? Q.Yol : Q.Noqte);
			Mq->Yi = 0;
			break;
		}
		case EQuvve::SU25: AHava::Yarat(W, EHava::SU25, 0, H + Vek(E.Yon + 15) * 5200, 420, E.Yon + 195)->Hucum(H, 2); break;
		case EQuvve::MI24:
			for (int32 K = 0; K < 2; K++) AHava::Yarat(W, EHava::MI24, 0, H + Vek(E.Yon - 12 + K * 9) * (3300 + K * 260), 60, E.Yon + 180)->Hucum(H + Vek(K * 180) * 30, 3);
			break;
		case EQuvve::PUA:
			Pua = AHava::Yarat(W, EHava::PUA, 0, H + Vek(E.Yon) * 2300, 900, E.Yon + 180);
			Pua->Dovre(H, 1000, 900);
			PuaT = 34;
			PuaP = H;
			break;
		case EQuvve::TOPCU:
			TopAt(H, 6, 15, 22, 7, 36.6);
			ATaktikiOyun::Mesaj(this, TEXT("Plan üzrə atəş açıldı"), TEXT("Topçu"));
			break;
		default: break;
	}
}
void AQosun::TopAt(const FVector2D &P, int32 Say, double Yay, double T0, double Tnt, double Polad) {
	const ADunya *D = ADunya::Al(this);
	for (int32 I = 0; I < Say; I++) {
		const FVector2D Q = P + FVector2D(Qauss(0, Yay * .6), Qauss(0, Yay * .6));
		Bombalar.Add({ FVector(Q.X, Q.Y, D ? D->Hund(Q.X, Q.Y) : 0), T0 + I * Ixtiyari(.8, 1.7), false, Tnt, Polad });
	}
}
void AQosun::Dalga(int32 No, int32) {
	if (No < 0 || No > 1 || E.Guc + No < 1) return;
	const TArray<FVector2D> L = DalgaYol[No].IsValid() ? DalgaYol[No].Get() : TArray<FVector2D>();
	if (L.Num() < 2) return;
	ATexnika *M = ATexnika::Yarat(GetWorld(), No && E.Guc > 1 ? ETex::TANK : ETex::PDM, 1, Yerli(L[0]), Bucaq(L[1] - L[0]));
	if (!M) return;
	TArray<FVector2D> C;
	for (const FVector2D &P : L) C.Add(Yerli(P));
	M->No = Texnika.Num();
	M->Get(C);
	Texnika.Add(M);
	ATaktikiOyun::Mesaj(this, FString::Printf(TEXT("Əks-hücumda %s var!"), *M->XeberAd()));
}

// ---------- çağırılan dəstək ----------
int32 AQosun::Say(int32 I) const {
	const ATaktikiOyun *G = ATaktikiOyun::Al(this);
	if (I == D_PUA) return Pua && Pua->Sagdir() ? FMath::Min(Qalan[I], Pua->Bomba) : 0;
	return I == D_TOPCU ? (G ? G->TopcuSay : 0) : Qalan[FMath::Clamp(I, 0, D_SAY - 1)];
}
bool AQosun::DestekVar() const {
	for (int32 I = 0; I < D_SAY; I++)
		if (Say(I) > 0) return true;
	return false;
}
void AQosun::Novbeti() {
	for (int32 I = 0; I < D_SAY; I++)
		if (Say(Secilen = (Secilen + 1) % D_SAY) > 0) return;
}
bool AQosun::Cagir(AOyuncu *O, const FVector &P) {
	ATaktikiOyun *G = ATaktikiOyun::Al(this);
	const FVector2D H(P.X / METR, P.Y / METR);
	if (Secilen == D_TOPCU) {
		G->TopcuCagir(O, P);
		return true;
	}
	if (Qalan[Secilen] <= 0) return false;
	const double Tx = Secilen == D_SU25 ? 110 : Secilen == D_MI24 ? 60 : 22;
	for (const ACanli *K : ACanli::Hami(GetWorld()))
		if (K->Teref == 0 && K->Sagdir() && FVector::Dist2D(K->GetActorLocation(), P) < Tx * METR) {
			ATaktikiOyun::Mesaj(this, FString::Printf(TEXT("Olmaz: %s hədəfə çox yaxındır"), K == O ? TEXT("sən") : *K->Ad), DestekAd(Secilen));
			return false;
		}
	if (Secilen == D_PUA) {
		if (!Pua || !Pua->Sagdir() || Pua->Bomba <= 0) {
			ATaktikiOyun::Mesaj(this, TEXT("PUA hazır deyil"), TEXT("PUA"));
			return false;
		}
		Pua->Vur_(P);
		ATaktikiOyun::Mesaj(this, TEXT("Hədəf qəbul edildi, bomba getdi"), TEXT("PUA"));
	} else if (Secilen == D_SU25) {
		AHava::Yarat(GetWorld(), EHava::SU25, 0, H + Vek(E.Yon - 20) * 5400, 420, E.Yon + 160)->Hucum(H, 1);
		ATaktikiOyun::Mesaj(this, TEXT("Hədəfi görürəm, otuz saniyə"), TEXT("Su-25"));
	} else {
		for (int32 K = 0; K < 2; K++) AHava::Yarat(GetWorld(), EHava::MI24, 0, H + Vek(E.Yon - 12 + K * 9) * (3000 + K * 260), 60, E.Yon + 180)->Hucum(H, 2);
		ATaktikiOyun::Mesaj(this, TEXT("Cütlük gəlir, bir dəqiqə"), TEXT("Mi-24"));
	}
	Qalan[Secilen]--;
	return true;
}

void AQosun::Tick(float Dtf) {
	Super::Tick(Dtf);
	ATaktikiOyun *G = ATaktikiOyun::Al(this);
	if (!G || G->Hal != ATaktikiOyun::GEDIR) return;
	const double Dt = Dtf;
	T += Dt;
	for (int32 I = 0; I < E.Biz.Num(); I++)
		if (!Cixib[I] && T >= E.Biz[I].T0 && E.Biz[I].Noqte.Num()) Cixib[I] = 1, Cixar(I);
	// mərmilər
	for (int32 I = Bombalar.Num() - 1; I >= 0; I--) {
		FBomba &B = Bombalar[I];
		B.T -= Dt;
		if (!B.bFit && B.T < 1.7) B.bFit = true, Ses::Cal(this, TEXT("vizilti_a"), B.P * METR + FVector(0, 0, 3000), 5, 40);
		if (B.T > 0) continue;
		const FBomba X = B;
		Bombalar.RemoveAt(I);
		FHitResult H;
		const FVector Yn = FVector(.45, .3, -.84).GetSafeNormal();
		const FVector Q = GetWorld()->LineTraceSingleByChannel(H, X.P * METR - Yn * 9000, X.P * METR + Yn * 800, KANAL_GULLE) ? FVector(H.ImpactPoint + H.ImpactNormal * 15) / METR : X.P + FVector(0, 0, .12);
		Partlayis::Partlat(GetWorld(), Q, X.Tnt, X.Polad, 0, nullptr);
	}
	// PUA plandakı hədəfi vurur
	if (Pua && Pua->Sagdir() && PuaT > 0 && (PuaT -= Dt) <= 0) {
		const ADunya *D = ADunya::Al(this);
		FVector P = FVector(PuaP.X, PuaP.Y, D ? D->Hund(PuaP.X, PuaP.Y) : 0) * METR;
		double M = 300 * METR;
		for (const ATexnika *X : ATexnika::Hami(GetWorld()))
			if (X->Teref == 1 && X->Sagdir())
				if (const double Q = FVector::Dist2D(X->GetActorLocation(), P); Q < M) M = Q, P = X->GetActorLocation();
		Pua->Vur_(P);
	}
	if ((YenT -= Dt) > 0) return;
	YenT = 1;
	if (static const bool bSn = FParse::Param(FCommandLine::Get(), TEXT("unattended")); bSn && int32(T) % 15 == 0) { // sınaq jurnalı
		int32 Bz = 0, Ds = 0;
		for (const ACanli *K : ACanli::Hami(GetWorld()))
			if (const AEsger *A = Cast<AEsger>(K); A ? A->Doyuscu() : K->Sagdir()) (K->Teref ? Ds : Bz)++;
		FString L;
		for (const ATexnika *X : Texnika)
			if (X) L += FString::Printf(TEXT(" %s%d[%.0f %.0f v%.0f can%.1f%s%s]"), X->Teref ? TEXT("D") : TEXT("B"), int32(X->Nov), X->GetActorLocation().X / METR, X->GetActorLocation().Y / METR, X->V, X->Can, X->bDayanib ? TEXT(" dayanıb") : TEXT(""), X->Hedef() ? TEXT(" hədəf") : TEXT(""));
		UE_LOG(LogTaktiki, Display, TEXT("DÖYÜŞ %.0f s: biz %d, düşmən %d, hava %d;%s"), T, Bz, Ds, AHava::Hami(GetWorld()).Num(), *L);
	}
	// dəstə düşmənin texnikasını görəndə deyir, maşın xəritədə görünür
	for (ATexnika *X : Texnika) {
		if (!X || !X->Teref || !X->Sagdir() || X->bElan) continue;
		const FVector P = X->GetActorLocation() + FVector(0, 0, 170);
		const ACanli *Goren = nullptr;
		double Mx = 900 * METR;
		for (const ACanli *K : ACanli::Hami(GetWorld()))
			if (!K->Teref && K->Sagdir() && !K->MinikA.IsValid())
				if (const double M = FVector::Dist(K->Goz(), P); M < Mx && ATexnika::Gorunur(GetWorld(), K->Goz(), P, K, X)) Mx = M, Goren = K;
		if (!Goren) continue;
		X->bElan = X->bBelli = true;
		static const TCHAR *Tr[8] = { TEXT("şərqdə"), TEXT("cənub-şərqdə"), TEXT("cənubda"), TEXT("cənub-qərbdə"), TEXT("qərbdə"), TEXT("şimal-qərbdə"), TEXT("şimalda"), TEXT("şimal-şərqdə") };
		const AOyuncu *Oy = G->Oyuncu();
		const FVector Ar = P - (Oy ? Oy->GetActorLocation() : Goren->GetActorLocation());
		const AEsger *Es = Cast<AEsger>(Goren);
		ATaktikiOyun::Mesaj(this, FString::Printf(TEXT("%s%s %s, %d m"), Es ? TEXT("") : TEXT("Düşmən: "), Es ? *X->Ad : *X->XeberAd(), Tr[int32(FMath::Fmod(Ar.Rotation().Yaw + 720 + 22.5, 360.0) / 45) % 8], FMath::RoundToInt32(Ar.Size2D() / METR / 10) * 10), Es ? Es->Ad : FString());
		break;
	}
	// manqaların irəliləməsi
	for (auto &X : Manqa) {
		FManqa &M = X.Value;
		if (!M.Yol.Num()) continue;
		FVector2D Mk(0, 0);
		int32 N = 0;
		for (const auto &A : M.L)
			if (A.IsValid() && A->Doyuscu() && !A->bIcerde && !A->Ds.Hal) Mk += FVector2D(A->GetActorLocation()) / METR, N++;
		if (!N) continue;
		Mk /= N;
		const int32 Ev = M.Yi;
		while (M.Yi < M.Yol.Num() - 1 && FVector2D::Distance(Mk, M.Yol[M.Yi]) < 16) M.Yi++;
		const bool bYeni = Ev != M.Yi || !M.bGedir;
		const bool bSon = M.Yi == M.Yol.Num() - 1;
		M.bGedir = true;
		for (int32 K = 0; K < M.L.Num(); K++) {
			AEsger *A = M.L[K].Get();
			if (!A || !A->Doyuscu() || A->bIcerde || A->Ds.Hal) continue;
			const FVector2D P = M.Yol[M.Yi] + Vek(E.Yon + 90) * ((K - 2.5) * (bSon ? 5 : 3.2));
			const FVector Q = G->YerTap(P.X, P.Y);
			if (bYeni || !A->Hucumda()) A->HucumaKec(Q);
		}
	}
	// düşmənin haubitsaları: biri bizi görürsə, atəş gəlir
	bool bGorur = false;
	for (ACanli *K : ACanli::Hami(GetWorld()))
		if (const AEsger *A = Cast<AEsger>(K); A && A->Teref == 1 && A->Doyuscu() && A->Gorur()) bGorur = true;
	int32 Top = 0;
	for (const ATexnika *X : Texnika) Top += X && X->Nov == ETex::TOP && X->Teref == 1 && X->Sagdir();
	if (Top && bGorur && T > 60 && (TopT -= 1) <= 0) {
		TArray<FVector2D> L;
		for (const ACanli *K : ACanli::Hami(GetWorld())) {
			if (K->Teref || !K->Sagdir() || K->bIcerde) continue;
			const FVector2D P = FVector2D(K->GetActorLocation()) / METR;
			bool b = true;
			for (const ACanli *D : ACanli::Hami(GetWorld())) b &= D->Teref != 1 || !D->Sagdir() || FVector::Dist2D(D->GetActorLocation(), K->GetActorLocation()) > 7500;
			if (b) L.Add(P);
		}
		TopT = Ixtiyari(38, 60) / Top;
		if (L.Num()) {
			TopAt(L[FMath::RandHelper(L.Num())] + Vek(Ixtiyari(0, 360)) * Ixtiyari(22, 50), 2 + Top, 26, Ixtiyari(7, 10), 3.9, 15);
			if (!bTopXeber) bTopXeber = true, ATaktikiOyun::Mesaj(this, TEXT("Düşmən haubitsası atəş açır! Yerini dəyiş, topu məhv et"));
		}
	}
}
