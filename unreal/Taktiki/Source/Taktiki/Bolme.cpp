// Oyunçu komandir deyil, artilleriyaçı, operator və ya pilotdur
#include "Bolme.h"

#include "Async/Async.h"
#include "Camera/CameraComponent.h"
#include "Dunya.h"
#include "Engine/World.h"
#include "Esger.h"
#include "GameFramework/PlayerController.h"
#include "Gulle.h"
#include "Hava.h"
#include "Obyekt.h"
#include "Oyuncu.h"
#include "Qosun.h"
#include "Ses.h"
#include "TaktikiOyun.h"
#include "Texnika.h"
#include "Zerbe.h"

namespace {
TWeakObjectPtr<ABolme> Cari;
FVector2D Vek(double Dr) { return FVector2D(FMath::Cos(FMath::DegreesToRadians(Dr)), FMath::Sin(FMath::DegreesToRadians(Dr))); }
FVector2D D2(const FVector &V) { return FVector2D(V.X, V.Y); }
const TCHAR *BolmeAd(ERol R) { return RolT(R).Ad; }
} // namespace

ABolme::ABolme() {
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics; // gəminin bu kadrdakı yerindən sonra
	Kam = CreateDefaultSubobject<UCameraComponent>(TEXT("Kam"));
	RootComponent = Kam;
	Kam->bConstrainAspectRatio = false;
}
ABolme *ABolme::Al(const UObject *W) { return Cari.IsValid() && W && Cari->GetWorld() == W->GetWorld() ? Cari.Get() : nullptr; }
AOyuncu *ABolme::Oy() const {
	const ATaktikiOyun *G = ATaktikiOyun::Al(this);
	return G ? G->Oyuncu() : nullptr;
}
void ABolme::Qur(AQosun *Q) {
	Cari = this;
	Qs = Q;
	const FEmr &E = Q->Emr();
	// hər bölmə həmişə var; plana alınan qüvvə ona əlavə sursat və gəmi verir
	GemiSay[int32(ERol::MI24)] = 1 + E.Say(EQuvve::MI24);
	GemiSay[int32(ERol::SU25)] = 1 + E.Say(EQuvve::SU25);
	GemiSay[int32(ERol::PUA)] = 1;
	const FVector2D H = Q->Yerli(E.H) + Vek(E.Yon) * 320;
	const ADunya *D = ADunya::Al(this);
	Mp = FVector(H.X, H.Y, (D ? D->Hund(H.X, H.Y) : 0) + 230);
	IlkT = E.Rol != ERol::KOMANDIR ? .4 : 0;
	Sursat.Reset();
}

// ---------- seçim ----------
bool ABolme::Olar(ERol R, FString *Niye) const {
	auto Yox = [&](const FString &S) {
		if (Niye) *Niye = S;
		return false;
	};
	const AOyuncu *O = Oy();
	if (!O || !O->Sagdir() || !Qs) return Yox(TEXT("yoxdur"));
	if (R == Rol) return Yox(TEXT("buradasan"));
	if (R == ERol::KOMANDIR) {
		const ATaktikiOyun *G = ATaktikiOyun::Al(this);
		for (const AEsger *E : G->Deste)
			if (E && E->Sagdir() && (E->bIcerde || E->Ds.Hal) && Cast<AHava>(E->MinikA.Get())) return Yox(TEXT("dəstə helikopterdədir, enəndə qayıt"));
		return true;
	}
	if (!Aktiv() && (O->Ds.Hal || Cast<AHava>(O->Minik))) return Yox(TEXT("əvvəl yerə en"));
	if (R == ERol::TOPCU || R == ERol::RSZO) {
		int32 N = 0;
		for (int32 I = R == ERol::RSZO ? int32(ETop::GRAD) : 0; I < (R == ERol::RSZO ? int32(ETop::SAY) : int32(ETop::GRAD)); I++) N += Qs->Art->Canli(Qs->Art->Bat[I]);
		if (!N) return Yox(TEXT("məhv edilib"));
		return true;
	}
	if (R == ERol::PUA && Qs->Pua && Qs->Pua->Sagdir()) return true;
	if (GemiSay[int32(R)] <= 0) return Yox(TEXT("gəmi qalmayıb"));
	if (const double T = SecT[int32(R)] - GetWorld()->GetTimeSeconds(); T > 0) return Yox(FString::Printf(TEXT("hazırlanır, %.0f s"), T));
	return true;
}
FString ABolme::Hal(ERol R) const {
	switch (R) {
		case ERol::KOMANDIR: {
			int32 N = 0;
			for (const AEsger *E : ATaktikiOyun::Al(this)->Deste) N += E && E->Doyuscu();
			return FString::Printf(TEXT("dəstədə %d döyüşçü"), N);
		}
		case ERol::TOPCU:
		case ERol::RSZO: {
			int32 N = 0, Ms = 0;
			for (int32 I = R == ERol::RSZO ? int32(ETop::GRAD) : 0; Qs && Qs->Art && I < (R == ERol::RSZO ? int32(ETop::SAY) : int32(ETop::GRAD)); I++)
				if (const auto &B = Qs->Art->Bat[I]; Qs->Art->Canli(B)) N++, Ms += B.Say[0];
			return FString::Printf(TEXT("%d batareya, %d %s"), N, Ms, R == ERol::RSZO ? TEXT("raket") : TEXT("mərmi"));
		}
		case ERol::PUA: return FString::Printf(TEXT("%d bomba"), Qs && Qs->Pua && Qs->Pua->Sagdir() ? Qs->Pua->Bomba : GemiSay[int32(R)] * 4);
		default: return FString::Printf(TEXT("%d gəmi"), GemiSay[int32(R)] + (Rol == R));
	}
}
bool ABolme::Sec(ERol R) {
	AOyuncu *O = Oy();
	FString Ny;
	if (!Olar(R, &Ny)) {
		ATaktikiOyun::MesajY(this, FString::Printf(TEXT("%s: %s"), BolmeAd(R), *Ny), TEXT("Qərargah"));
		return false;
	}
	bPanel = false;
	if (R == ERol::KOMANDIR) {
		Qayit();
		return true;
	}
	if (!Aktiv()) { // dəstədən ayrılır
		if (ATexnika *T = Cast<ATexnika>(O->Minik)) T->Dus();
		Yi = 0;
		DesteT = 0;
		bYolBas = false;
	} else {
		Cix();
	}
	Rol = R;
	Sc = 0, At1 = At2 = QayT = TestiqT = 0, DolT = 0, Boyutme = 1;
	bMovqe = bOptika = false;
	BazaT = -1;
	const FEmr &E = Qs->Emr();
	BaxYaw = E.Yon + 180, BaxPit = -32;
	if (R == ERol::MI24 || R == ERol::SU25) GemiYarat();
	else if (R == ERol::PUA) {
		const FVector2D H = Qs->Yerli(E.H);
		AHava *P = Qs->Pua && Qs->Pua->Sagdir() && Qs->Pua->Is == AHava::DOVRE ? Qs->Pua.Get() : nullptr;
		if (!P) {
			GemiSay[int32(R)]--;
			P = AHava::Yarat(GetWorld(), EHava::PUA, 0, H + Vek(E.Yon) * 1000, 900, E.Yon + 90);
			P->Dovre(H, 1000, 1e6);
			Qs->Pua = P;
		}
		P->PilotOl();
		P->Dovre(P->Merkez(), 1000, 1e6);
		Hv = P;
		Boyutme = 4;
	}
	if (AHava *H = Hv.Get()) AddTickPrerequisiteActor(H);
	if (Artilleriya()) {
		bMerKam = false;
		Rejim = AArtilleriya::YAYLIM;
		int32 Yn = SonBat[R == ERol::RSZO];
		const int32 A = R == ERol::RSZO ? int32(ETop::GRAD) : 0, Z = R == ERol::RSZO ? int32(ETop::SAY) : int32(ETop::GRAD);
		for (int32 I = A; I < Z && !Qs->Art->Canli(Qs->Art->Bat[Yn]); I++) Yn = I;
		BatSec(Yn);
	}
	Silahla();
	if (!O->Minik || O->Minik != this) O->Min(this);
	KamP = FVector::ZeroVector;
	// dəstənin yanındakı səslər yox, bu bölmənin öz səsləri eşidilir
	if (!Artilleriya()) Ses::Qulaq = nullptr;
	ATaktikiOyun::MesajY(this, FString::Printf(TEXT("%s. Qayıtmaq üçün Tab"), RolT(R).Izah), BolmeAd(R));
	UE_LOG(LogTaktiki, Display, TEXT("BÖLMƏ: %s"), BolmeAd(R));
	return true;
}
void ABolme::GemiYarat() {
	const FEmr &E = Qs->Emr();
	const FVector2D H = Qs->Yerli(E.H);
	const bool bH = Rol == ERol::MI24;
	GemiSay[int32(Rol)]--;
	AHava *X = AHava::Yarat(GetWorld(), bH ? EHava::MI24 : EHava::SU25, 0, H + Vek(E.Yon) * (bH ? 2300 : 5200), bH ? 70 : 650, E.Yon + 180);
	X->PilotOl();
	BaxPit = bH ? -6 : -5;
	Hv = X;
}
void ABolme::Silahla() {
	switch (Rol) {
		case ERol::TOPCU:
		case ERol::RSZO:
			if (const AArtilleriya::FBat *B = Bat()) {
				static const TCHAR *Pk[] = { TEXT("2 raket"), TEXT("4 raket"), TEXT("6 raket"), TEXT("10 raket"), TEXT("12 raket"), TEXT("20 raket"), TEXT("24 raket"), TEXT("40 raket") };
				static const int32 Ps[] = { 2, 4, 6, 10, 12, 20, 24, 40 };
				if (Rol == ERol::TOPCU) Sursat = { { TEXT("qəlpəli-fuqas"), B->Say[0] }, { TEXT("tüstü"), B->Say[1] }, { TEXT("işıq"), B->Say[2] } };
				else {
					Sursat.Reset();
					for (const int32 P : B->N().Paket)
						for (int32 I = 0; I < 8; I++)
							if (Ps[I] == P) Sursat.Add({ Pk[I], B->Say[0] });
				}
			}
			break;
		case ERol::MI24: Sursat = { { TEXT("30 mm top"), 420 }, { TEXT("S-8 raketləri"), 40 }, { TEXT("idarə olunan raket"), 8 } }, Tele = 6; break;
		case ERol::SU25: Sursat = { { TEXT("30 mm top"), 250 }, { TEXT("S-8 raketləri"), 32 }, { TEXT("250 kq bomba"), 4 } }, Tele = 8; break;
		case ERol::PUA: Sursat = { { TEXT("idarə olunan bomba"), Hv.IsValid() ? Hv->Bomba : 0 } }; break;
		default: Sursat.Reset(); break;
	}
}
/// Bölmədən çıxanda: gəmi bazaya qayıdır, sursat yadda qalır
void ABolme::Cix() {
	if (Artilleriya() && Qs->Art) SonBat[Rol == ERol::RSZO] = Bi, Qs->Art->Oyuncunun = -1;
	if (AHava *H = Hv.Get()) {
		RemoveTickPrerequisiteActor(H);
		H->PilotCix();
		if (H->Sagdir() && H->Nov != EHava::PUA) GemiSay[int32(Rol)]++, SecT[int32(Rol)] = GetWorld()->GetTimeSeconds() + 25;
	}
	Hv = nullptr;
	Ucan.Reset();
	Ses::Qulaq = nullptr;
	Rol = ERol::KOMANDIR;
}
/// Dəstəyə qayıdış: komandir öz adamlarının yanında peyda olur
void ABolme::Qayit() {
	AOyuncu *O = Oy();
	ATaktikiOyun *G = ATaktikiOyun::Al(this);
	Cix();
	if (!O || !G) return;
	const FVector2D Ar = Vek(Qs->Emr().Yon);
	const AEsger *En = nullptr;
	double Ex = -1e9;
	for (const AEsger *E : G->Deste) { // arxadakı döyüşçünün yanı ən təhlükəsizdir
		if (!E || !E->Doyuscu() || E->bIcerde || E->Ds.Hal) continue;
		if (const double X = FVector2D::DotProduct(D2(E->GetActorLocation() / METR), Ar) - (E->Gorur() ? 30 : 0); X > Ex) Ex = X, En = E;
	}
	const FVector2D P = En ? D2(En->GetActorLocation() / METR) + Ar * 2.2 : D2(O->GetActorLocation() / METR);
	O->Dus(G->YerTap(P.X, P.Y), Qs->Emr().Yon + 180);
	for (AEsger *E : G->Deste)
		if (E) E->DesteQoy(true);
	ATaktikiOyun::MesajY(this, TEXT("Komandanlıq səndədir"), En ? En->Ad : FString(TEXT("Qərargah")));
	UE_LOG(LogTaktiki, Display, TEXT("BÖLMƏ: komandir, dəstənin yanında %.0f %.0f"), P.X, P.Y);
}
void ABolme::Panel() {
	const AOyuncu *O = Oy();
	if (!O || O->Ds.Hal) return;
	if (O->DuymeIndi(EKeys::Tab)) {
		bPanel = !bPanel;
		Ses::Ui(this, TEXT("toxunma"), -14);
	}
	if (!bPanel) return;
	static const FKey L[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six };
	for (int32 I = 0; I < int32(ERol::SAY); I++)
		if (O->DuymeIndi(L[I])) {
			if (ERol(I) == Rol) bPanel = false;
			else Sec(ERol(I));
			return;
		}
}

// ---------- nişan ----------
void ABolme::Dondur(double X, double Y) {
	const double Kz = Boyutme > 1.01 ? 1 / Boyutme : 1;
	BaxYaw = FMath::UnwindDegrees(BaxYaw + FMath::RadiansToDegrees(X) * Kz);
	BaxPit = FMath::Clamp(BaxPit + FMath::RadiansToDegrees(Y) * Kz, Rol == ERol::SU25 ? -65.0 : -89.0, Artilleriya() && !bMovqe ? 5.0 : Rol == ERol::PUA ? -8.0 : 55.0);
}
void ABolme::Nisanla(const FVector &A, const FRotator &R) {
	const FVector Yn = R.Vector();
	FHitResult H;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(BolmeNis), true, this);
	if (Hv.IsValid()) Q.AddIgnoredActor(Hv.Get());
	bNisanVar = false;
	FVector Nq = A + Yn * 800000;
	if (GetWorld()->LineTraceSingleByChannel(H, A + Yn * 300, A + Yn * 800000, KANAL_GULLE, Q)) Nq = H.ImpactPoint, bNisanVar = true;
	if (const ADunya *D = ADunya::Al(this)) {
		FVector C;
		if (Qarabag::FTorpaq::Al().Sua(FVector(A.X / METR + D->M0.X, A.Y / METR + D->M0.Y, A.Z / METR + D->H0), Yn, 9000, C)) {
			const FVector Cy = FVector(C.X - D->M0.X, C.Y - D->M0.Y, C.Z - D->H0) * METR;
			if (!bNisanVar || FVector::Dist(A, Cy) < FVector::Dist(A, Nq)) Nq = Cy, bNisanVar = true;
		}
	}
	NisanP = Nq;
	NisanM = bNisanVar ? FVector::Dist(Nq, A) / METR : -1;
	DostM = 1e9;
	if (bNisanVar) UZerbeSistemi::YaxinDost(GetWorld(), 0, Nq / METR, 400, &DostM);
}
double ABolme::Yaxin() const { return Artilleriya() && Bat() ? Bat()->N().Yax : Rol == ERol::PUA ? 15 : 0; }
AArtilleriya *ABolme::Art() const { return Qs ? Qs->Art.Get() : nullptr; }
AArtilleriya::FBat *ABolme::Bat() const { return Artilleriya() && Qs && Qs->Art && Qs->Art->Bat.IsValidIndex(Bi) ? &Qs->Art->Bat[Bi] : nullptr; }
bool ABolme::Tuslanib() const { return Bat() && Art()->Tuslanib(*Bat()); }
const TCHAR *ABolme::RejimAd(AArtilleriya::ERejim R) {
	static const TCHAR *L[] = { TEXT("bir yaylım"), TEXT("təsir atəşi: dörd yaylım"), TEXT("eyni anda düşmə"), TEXT("sınaq mərmisi") };
	return L[FMath::Clamp(int32(R), 0, 3)];
}
/// Kameranın gördüyü düşmən hamıya bildirilir: xəritədə və ekranda qalır
void ABolme::Kesfet(double Dt) {
	if ((GozT -= Dt) > 0) return;
	GozT = .5;
	ATaktikiOyun *G = ATaktikiOyun::Al(this);
	const FVector A = Kam->GetComponentLocation(), Yn = Kam->GetForwardVector();
	const double Ac = FMath::Cos(FMath::DegreesToRadians(Kam->FieldOfView * .55)), Uz = (Rol == ERol::SU25 ? 1400 : 1100) * FMath::Clamp(FMath::Sqrt(Boyutme), 1.0, 2.2) * (G->S->Gun == EGun::Gece && !Oy()->Istilik() ? .35 : 1);
	TArray<ACanli *> L;
	for (ACanli *K : ACanli::Hami(GetWorld())) {
		if (K->Teref != 1 || !K->Sagdir() || K->bIcerde) continue;
		const FVector V = K->Merkez() - A;
		if (V.Size() > Uz * METR || FVector::DotProduct(V.GetSafeNormal(), Yn) < Ac || FMath::FRand() > .35) continue;
		if (ATexnika::Gorunur(GetWorld(), A, K->Goz(), Hv.Get(), K)) L.Add(K);
	}
	if (L.Num()) G->KesfM(0, L);
	for (ATexnika *T : ATexnika::Hami(GetWorld())) {
		if (T->Teref != 1 || !T->Sagdir() || T->bBelli) continue;
		const FVector V = T->Merkez() - A;
		if (V.Size() > Uz * 2.4 * METR || FVector::DotProduct(V.GetSafeNormal(), Yn) < Ac || !ATexnika::Gorunur(GetWorld(), A, T->Merkez() + FVector(0, 0, 60), Hv.Get(), T)) continue;
		T->bBelli = T->bElan = true;
		ATaktikiOyun::MesajY(this, FString::Printf(TEXT("Görürəm: %s, %.0f m"), *T->XeberAd(), FMath::RoundToDouble(V.Size() / METR / 50) * 50), BolmeAd(Rol));
	}
}

// ---------- artilleriya ----------
void ABolme::BatSec(int32 Yn) {
	Bi = Yn;
	Qs->Art->Oyuncunun = Bi;
	Sc = Yn == int32(ETop::GRAD) ? 1 : 0;
	HelT = 0;
	TestiqT = 0;
	const auto &B = Qs->Art->Bat[Bi];
	if (B.N().Reaktiv()) Rejim = AArtilleriya::YAYLIM;
	Ses::Qulaq = B.M.Num() && B.M[0].IsValid() ? Cast<AActor>(B.M[0].Get()) : nullptr;
	UE_LOG(LogTaktiki, Display, TEXT("BATAREYA: %s, %s"), B.N().Ad, *Qs->Art->HalYaz(B));
}
/// Mərminin ardınca: uçuş arxadan, düşəndən sonra üç saniyə həmin yerə baxır
bool ABolme::MermiKamerasi(double Dt) {
	const AArtilleriya *A = Art();
	const AArtilleriya::FUcan *U = nullptr;
	for (const auto &X : A->Ucan)
		if (X.Bi == Bi) U = &X; // axırıncı atılan
	const double T = GetWorld()->GetTimeSeconds();
	if (U) {
		const FVector Yn = U->V.GetSafeNormal();
		FVector H = U->P - Yn * (U->N->Tnt > 20 ? 20 : 11) + FVector(0, 0, 2.6);
		H.Z = FMath::Max(H.Z, A->YerH(D2(H)) + 4);
		MkP = MkT <= 0 ? H : MkP + U->V * Dt + (H - MkP - U->V * Dt) * FMath::Min(Dt * 5, 1.0);
		MkT = 3;
		Kam->SetWorldLocationAndRotation(MkP * METR, (U->P + Yn * 30 - MkP).Rotation());
		Kam->SetFieldOfView(74);
		return true;
	}
	if ((MkT -= Dt) <= 0) return false;
	// düşdü: bir az geridən və yuxarıdan
	const FVector Hd = A->SonDeydi.P, Ar = (MkP - Hd).GetSafeNormal2D();
	FVector H = Hd + Ar * 75;
	H.Z = A->YerH(D2(H)) + 34;
	if (T - A->SonDeydi.T < 3.2) MkP += (H - MkP) * FMath::Min(Dt * 3, 1.0);
	Kam->SetWorldLocationAndRotation(MkP * METR, (Hd - MkP).Rotation());
	Kam->SetFieldOfView(70);
	return true;
}
void ABolme::TopcuIsi(double Dt) {
	AOyuncu *O = Oy();
	AArtilleriya *A = Art();
	const bool bR = Rol == ERol::RSZO;
	const ADunya *D = ADunya::Al(this);
	auto B = [O](const FKey &Dy) { return O->DuymeBasili(Dy); };
	auto I = [O](const FKey &Dy) { return O->DuymeIndi(Dy); };
	// batareyanın seçilməsi
	if (const int32 C = I(EKeys::E) - I(EKeys::Q); C && !bPanel) {
		const int32 B0 = bR ? int32(ETop::GRAD) : 0, N = bR ? 3 : 4;
		for (int32 K = 1; K <= N; K++) {
			const int32 Yn = B0 + ((Bi - B0 + C * K) % N + N) % N;
			if (!A->Canli(A->Bat[Yn])) continue;
			if (Yn != Bi) BatSec(Yn), Ses::Ui(this, TEXT("klik"), -6, 1.15);
			break;
		}
	}
	AArtilleriya::FBat &Bt = A->Bat[Bi];
	const FTopNov &N = Bt.N();
	if (!A->Canli(Bt) && A->Ucan.Num() == 0) { // batareya məhv olub: sağ qalana keç
		const int32 B0 = bR ? int32(ETop::GRAD) : 0, Sy = bR ? 3 : 4;
		int32 Yn = -1;
		for (int32 K = 0; K < Sy; K++)
			if (A->Canli(A->Bat[B0 + K])) Yn = B0 + K;
		if (Yn < 0) {
			ATaktikiOyun::MesajY(this, TEXT("Bütün qurğular sıradan çıxıb"), BolmeAd(Rol));
			Qayit();
			return;
		}
		BatSec(Yn);
		return;
	}
	if (I(EKeys::V)) bMovqe = !bMovqe, Boyutme = 1;
	if (I(EKeys::C)) bMerKam = !bMerKam, MkT = 0, ATaktikiOyun::MesajY(this, bMerKam ? TEXT("Kamera mərminin ardınca gedəcək") : TEXT("Kamera müşahidə dronunda qalır"), BolmeAd(Rol));
	if (I(EKeys::R) && !bPanel) {
		if (A->YerDeyis(Bi)) ATaktikiOyun::MesajY(this, FString::Printf(TEXT("Mövqe dəyişir: yığılma %.0f s, yol, sonra açılma %.0f s"), N.Yig, N.Acil), N.Qisa), Ses::Ui(this, TEXT("klik"), -4, .8);
		else ATaktikiOyun::MesajY(this, TEXT("İndi köçmək olmur: ") + A->HalYaz(Bt), N.Qisa);
	}
	if (I(EKeys::G) && !bR) {
		Rejim = AArtilleriya::ERejim((int32(Rejim) + 1) % (N.T == ETex::MINA || N.T == ETex::TOP ? 2 : 3)); // eyni anda düşmə yalnız özüyeriyənlərdə
		Ses::Ui(this, TEXT("klik"), -8, 1.1);
		ATaktikiOyun::MesajY(this, FString::Printf(TEXT("Atəş rejimi: %s"), RejimAd(Rejim)), N.Qisa);
	}
	if (Rejim == AArtilleriya::ANI && Bi != int32(ETop::S1) && Bi != int32(ETop::S3)) Rejim = AArtilleriya::YAYLIM;
	if (const int32 C = I(EKeys::MouseScrollUp) - I(EKeys::MouseScrollDown); C && !O->bXerite) Boyutme = FMath::Clamp(Boyutme * (C > 0 ? 1.35 : 1 / 1.35), 1.0, 12.0);
	if (I(EKeys::T) && A->Tap.Num()) { // tapşırığın yerinə bax
		const FVector2D P = A->Tap[0].P;
		const FVector2D Q = P + Vek(Qs->Emr().Yon) * 190;
		bMovqe = false;
		Mp = FVector(Q.X, Q.Y, A->YerH(Q) + 210);
		const FRotator Rx = (FVector(P.X, P.Y, A->YerH(P)) - Mp).Rotation();
		BaxYaw = Rx.Yaw, BaxPit = Rx.Pitch;
	}
	const FRotator R(BaxPit, BaxYaw, 0);
	const bool bArd = bMerKam && MermiKamerasi(Dt);
	if (!bArd) MkT = 0;
	if (bArd) {
		// kamera mərmidədir: nişan yerində qalır
	} else if (bMovqe) { // silahların arxası: atəş görünür, nişan yerində qalır
		const FVector2D Mv = A->Merkez(Bt), Hd = (D2(NisanP / METR) - Mv).GetSafeNormal(), Yn(-Hd.Y, Hd.X);
		const FRotator Rm(-7 + FMath::Clamp(BaxPit + 32, -14.0, 20.0) * .5, FMath::RadiansToDegrees(FMath::Atan2(Hd.Y, Hd.X)) - 24 + 5 * FMath::Sin(GetWorld()->GetTimeSeconds() * .15), 0);
		const double Uz = Bi == int32(ETop::MINA) ? .55 : Bi == int32(ETop::SMERC) || Bi == int32(ETop::TOS) ? .75 : 1;
		const FVector2D Q = Mv - Hd * (bR ? 30 : 24) * Uz + Yn * (bR ? 20 : 17) * Uz;
		Kam->SetWorldLocationAndRotation(FVector(Q.X, Q.Y, (D ? FMath::Max(D->Hund(Q.X, Q.Y), D->Hund(Mv.X, Mv.Y)) : 0) + 4.5) * METR, Rm);
		Kam->SetFieldOfView(70);
	} else {
		FVector2D Gt(B(EKeys::W) - B(EKeys::S), B(EKeys::D) - B(EKeys::A));
		if (O->Sn.bVar) Gt = FVector2D(O->Sn.Get.Y, O->Sn.Get.X);
		const double Sr = (B(EKeys::LeftShift) ? 110 : 45) / FMath::Sqrt(Boyutme);
		const FVector2D Gd = Gt.GetClampedToMaxSize(1).GetRotated(BaxYaw) * Sr * Dt;
		const FVector2D H = Qs->Yerli(Qs->Emr().H);
		FVector2D Q = D2(Mp) + Gd;
		if (FVector2D::Distance(Q, H) > 2200) Q = H + (Q - H).GetSafeNormal() * 2200;
		const double Yz = D ? D->Hund(Q.X, Q.Y) : 0;
		Mp = FVector(Q.X, Q.Y, FMath::Clamp(Mp.Z + (B(EKeys::SpaceBar) - B(EKeys::LeftControl)) * 40 * Dt, Yz + 60, Yz + 600));
		const double T = GetWorld()->GetTimeSeconds();
		Kam->SetWorldLocationAndRotation((Mp + FVector(FMath::Sin(T * .7) * .3, FMath::Cos(T * .6) * .3, FMath::Sin(T * .9) * .2)) * METR, R);
		Kam->SetFieldOfView(float(FMath::RadiansToDegrees(2 * FMath::Atan(FMath::Tan(FMath::DegreesToRadians(35.0)) / Boyutme))));
		Nisanla(Kam->GetComponentLocation(), R);
	}
	// lülələr nişanın ardınca dönür
	const FVector2D Hd = D2(NisanP / METR);
	if ((HelT -= Dt) <= 0) {
		HelT = .25;
		Hell = bNisanVar ? A->BatHelli(Bt, Hd) : FHell();
		if (Hell.bVar && Bt.Hal == AArtilleriya::HAZIR && !A->Atir(Bi)) A->Tusla(Bt, Hd);
		Yay = A->Yayilma(Bt, Hd);
	}
	const int32 EvSc = Sc;
	Silahla();
	Sc = FMath::Clamp(EvSc, 0, FMath::Max(Sursat.Num() - 1, 0));
	static const FKey L[] = { EKeys::One, EKeys::Two, EKeys::Three };
	for (int32 J = 0; J < Sursat.Num(); J++)
		if (I(L[J]) && !bPanel && (Sursat[J].Say > 0 || bR)) Sc = J, Ses::Ui(this, TEXT("klik"), -10);
	DolT = Bt.Dol, DolM = FMath::Max(Bt.DolM, .1);
	TestiqT = FMath::Max(TestiqT - Dt, 0.0);
	QayT = FMath::Max(QayT - Dt, 0.0);
	for (int32 J = Ucan.Num() - 1; J >= 0; J--)
		if ((Ucan[J].T -= Dt) < -3) Ucan.RemoveAt(J);
	const bool bSinaqA = !O->Sn.bVar && I(EKeys::RightMouseButton) && !O->bXerite; // bir mərmi: düzəliş üçün
	const bool bAt = O->Sn.bVar ? O->Sn.bAtes : I(EKeys::LeftMouseButton) && !O->bXerite;
	if ((!bAt && !bSinaqA) || QayT > 0 || bPanel) return;
	if (!A->Hazir(Bt)) {
		if (!O->Sn.bVar) Ses::Ui(this, TEXT("bos"), -8);
		return;
	}
	if (!bNisanVar) return;
	const bool bFq = bR || Sc == 0;
	if (!Hell.bVar) {
		ATaktikiOyun::MesajY(this, TEXT("Bu mövqedən çatmır: dağ kəsir, ya da məsafə uyğun deyil. Başqa batareya seç [Q E]"), N.Qisa);
		QayT = .6;
		return;
	}
	if (!Tuslanib()) return;
	if (bFq && DostM < Yaxin()) {
		ATaktikiOyun::MesajY(this, FString::Printf(TEXT("Atəş olmaz: bizimkilər hədəfdən %.0f m-dədir, ən azı %.0f m lazımdır"), DostM, N.Yax), N.Qisa);
		QayT = .8;
		return;
	}
	if (bFq && DostM < N.Teh && TestiqT <= 0 && !O->Sn.bVar) { // təhlükəli yaxın: ikinci basış
		TestiqT = 4;
		QayT = .35;
		Ses::Ui(this, TEXT("tx_siren"), -8);
		return;
	}
	TestiqT = 0;
	FString Ny;
	const AArtilleriya::ERejim Rj = bSinaqA ? AArtilleriya::SINAQ : bR ? AArtilleriya::YAYLIM : bFq ? Rejim : AArtilleriya::YAYLIM;
	const double Uc = A->Atis(Bi, Hd, bR ? N.Paket[Sc] : A->Canli(Bt), bR || Sc == 0 ? AArtilleriya::FUQAS : Sc == 1 ? AArtilleriya::TUSTU : AArtilleriya::ISIQ, Rj, O, &Ny);
	if (Uc < 0) {
		ATaktikiOyun::MesajY(this, FString::Printf(TEXT("Atəş olmadı: %s"), *Ny), N.Qisa);
		QayT = .5;
		return;
	}
	Ucan.Add({ Hd, Uc, Uc });
	MkT = 0;
}

// ---------- pilot ----------
bool ABolme::BazaYeri() const { return BazaMes() <= 0; }
double ABolme::BazaMes() const {
	const AHava *H = Hv.Get();
	if (!H) return 1e9;
	const FEmr &E = Qs->Emr();
	return (H->Heli() ? 2000 : 4200) - FVector2D::DotProduct(D2(H->GetActorLocation() / METR) - Qs->Yerli(E.H), Vek(E.Yon));
}
void ABolme::UcusIsi(double Dt) {
	AOyuncu *O = Oy();
	AHava *H = Hv.Get();
	if (!H) {
		Qayit();
		return;
	}
	auto B = [O](const FKey &Dy) { return O->DuymeBasili(Dy); };
	auto I = [O](const FKey &Dy) { return O->DuymeIndi(Dy); };
	const bool bH = Rol == ERol::MI24;
	if (H->Sagdir()) {
		H->Pl.Irel = B(EKeys::W) - B(EKeys::S), H->Pl.Yan = B(EKeys::D) - B(EKeys::A), H->Pl.Qalx = B(EKeys::SpaceBar) - (B(EKeys::LeftControl) || B(EKeys::C));
		if (O->Sn.bVar) H->Pl.Irel = O->Sn.Get.Y, H->Pl.Yan = O->Sn.Get.X;
		const bool bXr = O->bXerite;
		bOptika = O->Sn.bVar ? O->Sn.bNisan : !bXr && B(EKeys::RightMouseButton);
		if (const int32 C = I(EKeys::MouseScrollUp) - I(EKeys::MouseScrollDown); C && !bXr) OptB = FMath::Clamp(OptB * (C > 0 ? 1.4 : 1 / 1.4), 2.0, bH ? 10.0 : 4.0);
		Boyutme = bOptika ? FMath::Min(OptB, bH ? 10.0 : 4.0) : 1;
		static const FKey L[] = { EKeys::One, EKeys::Two, EKeys::Three };
		for (int32 J = 0; J < Sursat.Num(); J++)
			if (I(L[J]) && !bPanel) Sc = J, Ses::Ui(this, TEXT("klik"), -10);
		// silah
		At1 -= Dt;
		const bool bBas = O->Sn.bVar ? O->Sn.bAtes : !bXr && B(EKeys::LeftMouseButton), bIlk = O->Sn.bVar ? O->Sn.bAtes : !bXr && I(EKeys::LeftMouseButton);
		FMermi &M = Sursat[Sc];
		if (M.Say > 0 && At1 <= 0 && !bPanel) {
			if (Sc == 0 && bBas) {
				H->TopAt(NisanP, O);
				M.Say--, At1 = bH ? .11 : .06;
			} else if (Sc == 1 && bBas) { // raketlər burnun baxdığı yerə gedir, nişana bir az düzəlir
				const FVector On = H->LuleYonu(), Hp = H->GetActorLocation();
				FVector Yn = (NisanP - Hp).GetSafeNormal();
				Balistika::Tusla("S-8", Hp / METR, (NisanM > 2600 || NisanM < 0 ? Hp + Yn * 260000 : NisanP) / METR, H->V, FVector::ZeroVector, Yn);
				H->RaketAt(FMath::VInterpNormalRotationTo(On, Yn, 1, bH ? 14 : 5).GetSafeNormal(), O);
				M.Say--, At1 = .12;
			} else if (Sc == 2 && bIlk) {
				if (bH) {
					if (!bNisanVar || NisanM > 5500) ATaktikiOyun::MesajY(this, TEXT("Hədəf uzaqdır"), BolmeAd(Rol)), At1 = .5;
					else H->IdareliAt(O, NisanP), M.Say--, At1 = 1.6;
				} else {
					H->BombaAt(O);
					M.Say--, At1 = .3;
				}
			}
		} else if (M.Say <= 0 && bIlk && At1 <= 0) {
			ATaktikiOyun::MesajY(this, TEXT("Qurtarıb. Arxaya qayıt, sursat doldur"), BolmeAd(Rol));
			At1 = 1;
		}
		if (I(EKeys::G) && Tele > 0) Tele--, H->Tele();
		// arxa zonada sursat təzələnir
		bool bTam = Tele >= (bH ? 6 : 8);
		static const int32 Tm[2][3] = { { 420, 40, 8 }, { 250, 32, 4 } };
		for (int32 J = 0; J < 3; J++) bTam &= Sursat[J].Say >= Tm[!bH][J];
		if (!bTam && BazaYeri()) {
			BazaT = FMath::Max(BazaT, 0.0) + Dt;
			if (BazaT > 9) {
				const int32 S0 = Sc;
				Silahla();
				Sc = S0;
				BazaT = -1;
				H->Can = FMath::Max(H->Can, .85);
				Ses::Ui(this, TEXT("klik"), -4, .8);
				ATaktikiOyun::MesajY(this, TEXT("Sursat dolu, zədə düzəldildi"), TEXT("Baza"));
			}
		} else {
			BazaT = -1;
		}
		// xəbərdarlıq səsi
		if ((BipT -= Dt) <= 0) {
			BipT = .1;
			if (H->RaketT > 0) BipT = H->RaketM < 1200 ? .22 : .4, Ses::Ui(this, TEXT("tx_kilid"), -6, 1.25);
			else if (H->bYuxari && !bH) BipT = .5, Ses::Ui(this, TEXT("tx_siren"), -8, 1.3);
			else if (H->KilidT > 0) BipT = 1.0, Ses::Ui(this, TEXT("tx_kilid"), -14, .9);
		}
	} else if ((QayT += Dt) > 4.5) {
		ATaktikiOyun::MesajY(this, TEXT("Pilot sağdır. Dəstəyə qayıdırsan"), TEXT("Qərargah"));
		if (Olar(ERol::KOMANDIR)) Qayit();
		else if (GemiSay[int32(Rol)] > 0) { // dəstə havadadır: o biri gəmi ilə davam edir
			const ERol R0 = Rol;
			RemoveTickPrerequisiteActor(H);
			Hv = nullptr;
			QayT = 0;
			GemiYarat();
			AddTickPrerequisiteActor(Hv.Get());
			Rol = R0;
			Silahla();
		}
		return;
	}
	// kamera
	const FRotator R(BaxPit, BaxYaw, 0);
	const FVector P = H->GetActorLocation();
	if (bOptika && bH && H->Sagdir()) { // operatorun nişangahı burunun altındadır
		Kam->SetWorldLocationAndRotation(P + H->GetActorForwardVector() * 820 + H->GetActorUpVector() * 40, R);
	} else {
		const double Ar = bH ? 1900 : 2100, Us = bH ? 800 : 640; // gəmi çarpazın altında qalır
		FVector Q = P - R.Vector() * Ar + FVector(0, 0, Us);
		if (const ADunya *D = ADunya::Al(this)) Q.Z = FMath::Max(Q.Z, (D->Hund(Q.X / METR, Q.Y / METR) + 1.5) * METR);
		Kam->SetWorldLocationAndRotation(Q, R);
	}
	Kam->SetFieldOfView(float(FMath::RadiansToDegrees(2 * FMath::Atan(FMath::Tan(FMath::DegreesToRadians(O->BazaFov * .5)) / Boyutme))));
	Nisanla(Kam->GetComponentLocation(), R);
	// pilot kameranın baxdığı yerə uçur; optikada helikopter burnunu ona çevirir
	H->Pl.Nisan = (bNisanVar && NisanM > 200 ? (NisanP - P).GetSafeNormal() : R.Vector());
	if (!bH) H->Pl.Nisan = bNisanVar && NisanM < 6000 ? (NisanP - P).GetSafeNormal() : R.Vector();
}
void ABolme::PuaIsi(double Dt) {
	AOyuncu *O = Oy();
	AHava *H = Hv.Get();
	if (!H || (!H->Sagdir() && (QayT += Dt) > 3)) {
		if (Olar(ERol::KOMANDIR)) Qayit();
		return;
	}
	auto B = [O](const FKey &Dy) { return O->DuymeBasili(Dy); };
	auto I = [O](const FKey &Dy) { return O->DuymeIndi(Dy); };
	if (const int32 C = I(EKeys::MouseScrollUp) - I(EKeys::MouseScrollDown); C && !O->bXerite) Boyutme = FMath::Clamp(Boyutme * (C > 0 ? 1.4 : 1 / 1.4), 1.0, 30.0);
	FVector2D Gt(B(EKeys::W) - B(EKeys::S), B(EKeys::D) - B(EKeys::A));
	if (!Gt.IsZero()) { // dövrənin mərkəzi
		const FVector2D Hm = Qs->Yerli(Qs->Emr().H);
		FVector2D M = H->Merkez() + Gt.GetSafeNormal().GetRotated(BaxYaw) * 60 * Dt;
		if (FVector2D::Distance(M, Hm) > 3000) M = Hm + (M - Hm).GetSafeNormal() * 3000;
		H->MerkezQoy(M);
	}
	// kamera yerdəki nöqtəni saxlayır: aparat dövrə vurur, nişan yerində qalır
	const FVector A = H->GetActorLocation() - FVector(0, 0, 90);
	if (bNisanVar && FMath::Abs(FMath::FindDeltaAngleDegrees(BaxYaw, KohYaw)) + FMath::Abs(BaxPit - KohPit) < .0001) {
		const FRotator Y = (NisanP - A).Rotation();
		BaxYaw = Y.Yaw, BaxPit = FMath::Clamp(Y.Pitch, -89.0, -8.0);
	} else if (bNisanVar) { // siçan hərəkət edib: kameranın dönməsi saxlanan nöqtəyə nisbətən
		const FRotator Y = (NisanP - A).Rotation();
		BaxYaw = Y.Yaw + FMath::FindDeltaAngleDegrees(KohYaw, BaxYaw), BaxPit = FMath::Clamp(Y.Pitch + BaxPit - KohPit, -89.0, -8.0);
	}
	KohYaw = BaxYaw, KohPit = BaxPit;
	const FRotator R(BaxPit, BaxYaw, 0);
	Kam->SetWorldLocationAndRotation(A, R);
	Kam->SetFieldOfView(float(FMath::RadiansToDegrees(2 * FMath::Atan(FMath::Tan(FMath::DegreesToRadians(35.0)) / Boyutme))));
	Nisanla(A, R);
	if (H->Bomba <= 0) { // boş aparatın yerinə arxadan doludan biri gəlir
		if (SurT <= 0) SurT = 90;
		else if ((SurT -= Dt) <= 0) {
			SurT = 0;
			H->Bomba = 4;
			Ses::Ui(this, TEXT("klik"), -4, .8);
			ATaktikiOyun::MesajY(this, TEXT("Əvəzedici aparat çatdı: 4 bomba"), BolmeAd(Rol));
		}
	} else {
		SurT = 0;
	}
	Sursat[0].Say = H->Bomba;
	At1 -= Dt;
	const bool bAt = O->Sn.bVar ? O->Sn.bAtes : I(EKeys::LeftMouseButton) && !O->bXerite;
	if (!bAt || At1 > 0 || !bNisanVar || bPanel || !H->Sagdir()) return;
	At1 = 1.5;
	if (H->Bomba <= 0) ATaktikiOyun::MesajY(this, FString::Printf(TEXT("Bomba qalmayıb. Dolu aparat %.0f saniyəyə çatır"), FMath::CeilToDouble(SurT)), BolmeAd(Rol));
	else if (DostM < Yaxin()) ATaktikiOyun::MesajY(this, FString::Printf(TEXT("Atmaq olmaz: bizimkilər %.0f m-dədir"), DostM), BolmeAd(Rol));
	else H->Vur_(NisanP), ATaktikiOyun::MesajY(this, TEXT("Bomba getdi: nişanı hədəfin üstündə saxla"), BolmeAd(Rol));
}

// ---------- komandirsiz dəstə ----------
/// Dəstə plan üzrə irəliləyir, yeri tutur, müdafiədə qalır, bayrağı özü qaldırır
void ABolme::DesteIsi(double Dt) {
	if ((DesteT -= Dt) > 0) return;
	DesteT = 1;
	ATaktikiOyun *G = ATaktikiOyun::Al(this);
	const FEmr &E = Qs->Emr();
	const FQuvve *Q = E.Deste();
	if (!Q) return;
	const TArray<FVector2D> &Yl = Q->Yol.Num() > 1 ? Q->Yol : Q->Noqte;
	FVector2D Mk(0, 0);
	int32 N = 0;
	for (AEsger *A : G->Deste) {
		if (!A || !A->Sagdir()) continue;
		A->DesteQoy(false);
		if (A->Doyuscu() && !A->bIcerde && !A->Ds.Hal) Mk += D2(A->GetActorLocation() / METR), N++;
	}
	if (!N) { // helikopterdədir, yoxsa sıradan çıxıb
		for (const AEsger *A : G->Deste)
			if (A && A->Doyuscu()) return;
		if ((EhtT += 1) == 1) ATaktikiOyun::Mesaj(this, Ehtiyat > 0 ? TEXT("Dəstə sıradan çıxıb! Ehtiyat dəstə yoldadır") : TEXT("Dəstə sıradan çıxıb, ehtiyat qalmayıb. İki dəqiqən var: Tab ilə komandirə keçib yeri özün tut"), TEXT("Qərargah"));
		if (EhtT >= 25 && Ehtiyat > 0) EhtiyatGetir();
		else if (EhtT > 120) G->Bitir(false, TEXT("Dəstə və ehtiyat itirildi, yeri tutan qalmadı"));
		return;
	}
	EhtT = 0;
	Mk /= N;
	if (!bYolBas) { // dəstə yolun hansı yerindədir
		bYolBas = true;
		double En = 1e18;
		for (int32 I = 0; I < Yl.Num(); I++)
			if (const double M = FVector2D::Distance(Qs->Yerli(Yl[I]), Mk); M < En) En = M, Yi = I;
	}
	// nöqtəyə öndəki döyüşçü çatanda yarısı da yaxındadırsa, növbəti nöqtə: yolda qalan bir nəfər hamını saxlamır
	const AEsger *Ln = nullptr;
	for (;;) {
		const FVector2D Hd = Yl.Num() ? Qs->Yerli(Yl[Yi]) : Qs->Yerli(E.H);
		double En = 1e18;
		int32 Yx = 0;
		for (const AEsger *A : G->Deste) {
			if (!A || !A->Doyuscu() || A->bIcerde || A->Ds.Hal) continue;
			const double M = FVector2D::Distance(D2(A->GetActorLocation() / METR), Hd);
			if (M < En) En = M, Ln = A;
			Yx += M < 30;
		}
		if (Yi >= Yl.Num() - 1 || En > 14 || Yx * 2 < N) break;
		Yi++;
	}
	const FVector2D Lp = D2(Ln->GetActorLocation() / METR);
	Mk = FVector2D::ZeroVector;
	int32 Nq = 0;
	for (AEsger *A : G->Deste) {
		if (!A || !A->Doyuscu() || A->bIcerde || A->Ds.Hal) continue;
		const FVector2D P = D2(A->GetActorLocation() / METR);
		const double M = FVector2D::Distance(P, Lp);
		if (M < 45) Mk += P, Nq++;
		FVector &T = GeriT.FindOrAdd(A);
		if (FVector2D::Distance(D2(T), P) > 4 || A->Gorur()) T = FVector(P.X, P.Y, 0);
		else T.Z += 1;
		if (A == Ln || M < 45 || T.Z < 25) continue;
		T = FVector(Lp.X, Lp.Y, 0); // yolu bağlıdır: öndəkilərin arxasına qoşulur (komandir onu görmür)
		const FVector Yr = G->YerTap(Lp.X + Vek(E.Yon).X * 6, Lp.Y + Vek(E.Yon).Y * 6);
		A->SetActorLocation(Yr + FVector(0, 0, 92), false, nullptr, ETeleportType::TeleportPhysics);
		UE_LOG(LogTaktiki, Display, TEXT("DƏSTƏ geridə qalan: %s, %.0f m"), *A->Ad, M);
	}
	Mk /= FMath::Max(Nq, 1);
	// öndəki döyüşçü gedilməyən nöqtəyə dirənib: növbəti nöqtə, axırıncıda isə hədəfə tərəf 25 m
	if (FVector &T = GeriT.FindOrAdd(const_cast<AEsger *>(Ln)); T.Z > 20 && Yi < Yl.Num() - 1) {
		T.Z = 0, Yi++;
		UE_LOG(LogTaktiki, Display, TEXT("DƏSTƏ nöqtəni keçdi: %d / %d"), Yi, Yl.Num());
	} else if (const FVector2D Hs = Qs->Yerli(E.H) - Lp; T.Z > 45 && Hs.Size() > 40) {
		T.Z = 0;
		const FVector2D Yn = Lp + Hs.GetSafeNormal() * 25;
		const_cast<AEsger *>(Ln)->SetActorLocation(G->YerTap(Yn.X, Yn.Y) + FVector(0, 0, 92), false, nullptr, ETeleportType::TeleportPhysics);
		UE_LOG(LogTaktiki, Display, TEXT("DƏSTƏ maneəni keçdi: hədəfə %.0f m"), Hs.Size() - 25);
	}
	FVector2D H = Yl.Num() ? Qs->Yerli(Yl[Yi]) : Qs->Yerli(E.H);
	const bool bSon = Yi >= Yl.Num() - 1;
	if (bSon) H = Qs->Yerli(E.H);
	// düşmən qalıb, amma nə hücum edir, nə görünür: dəstə onu özü axtarır
	bool bAxtar = false;
	if (G->Dusmen != SonD) SonD = G->Dusmen, DurT = 0;
	else DurT += 1;
	if (DurT > 40) TexnikaAxtar(Mk);
	if (DurT > 60 && N < 2 && Ehtiyat > 0 && bSon) { // tək qalan döyüşçü hücumu axıra çatdıra bilməz
		DurT = 0;
		EhtiyatGetir();
		return;
	}
	if (N < 2 && !Ehtiyat && G->Dusmen > 0) { // bir nəfərlə, köməksiz döyüş bitmir: oyunçu özü gəlməlidir
		if (DurT == 60) ATaktikiOyun::Mesaj(this, TEXT("Dəstədən bir nəfər qalıb, ehtiyat yoxdur. Tab ilə komandirə keç, üç dəqiqən var"), TEXT("Qərargah"));
		if (DurT > 240) {
			G->Bitir(false, TEXT("Dəstə və ehtiyat itirildi, yeri tutan qalmadı"));
			return;
		}
	}
	const ATexnika *Tn = nullptr; // qumbaraatanın axtardığı maşın
	if (bSon && DurT > 40) {
		double Et = 500;
		for (const ATexnika *X : ATexnika::Hami(GetWorld()))
			if (X->Teref == 1 && X->Sagdir())
				if (const double M = FVector2D::Distance(D2(X->GetActorLocation() / METR), Mk); M < Et) Et = M, Tn = X;
		double Ex = 1e9;
		for (const ACanli *K : ACanli::Hami(GetWorld()))
			if (const AEsger *A = Cast<AEsger>(K); A && A->Teref == 1 && A->Doyuscu() && !A->bIcerde)
				if (const double M = FVector2D::Distance(D2(A->GetActorLocation() / METR), Mk); M < FMath::Min(Ex, 500.0)) Ex = M, H = D2(A->GetActorLocation() / METR), bAxtar = true;
	}
	const UZerbeSistemi *Zs = UZerbeSistemi::Al(this);
	const FZerbe *Z = Zs ? Zs->Tehluke(FVector(H.X, H.Y, 0), 12) : nullptr;
	const bool bGozle = Z && Z->T < 30 && FVector::Dist2D(Z->P, FVector(Mk.X, Mk.Y, 0)) > Z->R;
	int32 K = 0;
	for (AEsger *A : G->Deste) {
		const int32 J = K++;
		if (!A || !A->Doyuscu() || A->bIcerde || A->Ds.Hal) continue;
		const FVector2D P = bGozle ? D2(A->GetActorLocation() / METR) : H + (bSon && !bAxtar ? Vek(E.Yon + 90 + J * 90) * (7 + J % 4 * 2) : Vek(E.Yon + 90) * (J % 4 - 1.5) * 4);
		FVector Yr = bGozle ? A->GetActorLocation() : G->YerTap(P.X, P.Y);
		if (Tn && !bGozle && A->Silah.Mermi == EMermi::Raket) { // 90 m-ə qədər yaxınlaşıb atır
			const FVector2D Tp = D2(Tn->GetActorLocation() / METR), Yx = Tp + (D2(A->GetActorLocation() / METR) - Tp).GetSafeNormal() * 90;
			Yr = G->YerTap(Yx.X, Yx.Y);
		}
		A->HucumYeri(Yr);
		if (!A->Hucumda()) A->HucumaKec(Yr);
	}
	// bayraq mərhələsi: dirəyin yanındakı döyüşçü qaldırır
	const int32 C = G->CariHedef();
	if (C < 0 || G->S->Hedefler[C].Nov != EHedef::BAYRAQ || !G->Direk || !G->Direk->Hazirdir()) return;
	AEsger *En = nullptr;
	double Ex = 1e9;
	for (AEsger *A : G->Deste)
		if (A && A->Doyuscu() && !A->bIcerde)
			if (const double M = FVector::Dist2D(A->GetActorLocation(), G->Direk->GetActorLocation()) / METR; M < Ex) Ex = M, En = A;
	if (!En) return;
	En->HucumYeri(G->Direk->GetActorLocation());
	if (Ex < 9 && (BayraqT += 1) > 3) G->Direk->Et(nullptr), ATaktikiOyun::Mesaj(this, TEXT("Bayrağı qaldırıram!"), En->Ad);
}

/// Yolun məntəqəyə 220 m qalmış yerində altı yeni döyüşçü
void ABolme::EhtiyatGetir() {
	ATaktikiOyun *G = ATaktikiOyun::Al(this);
	const FEmr &E = Qs->Emr();
	const FQuvve *Q = E.Deste();
	EhtT = 0;
	Ehtiyat--;
	FVector2D P = E.H + Vek(E.Yon) * 220;
	if (Q && Q->Daxil == EDaxil::PIYADA && Q->Yol.Num() > 1) {
		double M = 0;
		int32 I = Q->Yol.Num() - 1;
		for (; I > 0 && M < 220; I--) M += FVector2D::Distance(Q->Yol[I], Q->Yol[I - 1]);
		P = Q->Yol[I];
	}
	P = Qs->Yerli(Emeliyyat::EnisYeri(P, 60));
	static const TCHAR *Ad[3][6] = { { TEXT("Ramin"), TEXT("Orxan"), TEXT("Cavid"), TEXT("Toğrul"), TEXT("Əli"), TEXT("Murad") }, { TEXT("Samir"), TEXT("Vüqar"), TEXT("Kənan"), TEXT("Emin"), TEXT("Səbuhi"), TEXT("Elvin") }, { TEXT("Rauf"), TEXT("İlqar"), TEXT("Fərid"), TEXT("Zaur"), TEXT("Nicat"), TEXT("Turan") } };
	static const TCHAR *Sl[6] = { TEXT("M4A1"), TEXT("PKM"), TEXT("RPG-7"), TEXT("M4A1"), TEXT("HK416"), TEXT("RPG-7") };
	for (int32 I = 0; I < 6; I++) {
		FEsgerQur X;
		X.Ad = Ad[FMath::Clamp(Ehtiyat, 0, 2)][I];
		X.Silah = Sl[I];
		X.bTibbci = I == 3;
		X.Teref = 0;
		X.Sira = X.Model = I;
		X.bCihaz = E.Gun == EGun::Gece;
		if (AEsger *A = AEsger::Yarat(GetWorld(), G->YerTap(P.X + (I % 2) * 2.5, P.Y + (I / 2) * 2.5), E.Yon + 180, X)) G->Deste.Add(A);
	}
	bYolBas = false;
	ATaktikiOyun::Mesaj(this, FString::Printf(TEXT("Ehtiyat dəstə çatdı, məntəqəyə gedir. Ehtiyatda qalan dəstə: %d"), Ehtiyat), TEXT("Qərargah"));
	UE_LOG(LogTaktiki, Display, TEXT("EHTİYAT dəstə %.0f %.0f, qalır %d"), P.X, P.Y, Ehtiyat);
}

void ABolme::TexnikaAxtar(const FVector2D &Mk) {
	if (AxYol.IsValid()) {
		if (!AxYol.IsReady()) return;
		TArray<FVector2D> L = AxYol.Consume(), C;
		for (const FVector2D &P : L) C.Add(Qs->Yerli(P));
		if (ATexnika *T = AxT.Get(); T && T->Sagdir() && !T->Surucu && !T->Hedef() && C.Num() > 1) T->Get(C);
		return;
	}
	if ((AxG -= 1) > 0) return;
	AxG = 20;
	for (ATexnika *T : ATexnika::Hami(GetWorld())) {
		if (T->Teref != 0 || !T->Sagdir() || T->Surucu || T->Artilleriya() || T->bBatareya || T->Hedef() || FMath::Abs(T->V) > .5 || T == AxT.Get()) continue;
		const FVector2D P = D2(T->GetActorLocation() / METR);
		FVector2D H;
		double M = 900;
		auto Bax = [&](const AActor *A, double Cm) {
			const FVector2D Q = D2(A->GetActorLocation() / METR);
			if (const double X = FVector2D::Distance(Q, P) * Cm; X < M && FVector2D::Distance(Q, Mk) < 1200) M = X, H = Q;
		};
		for (const ATexnika *X : ATexnika::Hami(GetWorld()))
			if (X->Teref == 1 && X->Sagdir()) Bax(X, .6);
		for (const ACanli *K : ACanli::Hami(GetWorld()))
			if (const AEsger *A = Cast<AEsger>(K); A && A->Teref == 1 && A->Doyuscu() && !A->bIcerde) Bax(A, 1);
		if (M >= 900) return;
		AxT = T;
		AxYol = Async(EAsyncExecution::ThreadPool, [Em = Qs->Emr(), A = P + Qs->Emr().Mk, B = H + Qs->Emr().Mk] { return Emeliyyat::YolTap(Em, A, B, true); });
		return;
	}
	AxT = nullptr; // növbəti dəfə birincidən
}

// ---------- kadr ----------
void ABolme::Tick(float Dtf) {
	Super::Tick(Dtf);
	const double Dt = FMath::Min(double(Dtf), .05);
	const ATaktikiOyun *G = ATaktikiOyun::Al(this);
	AOyuncu *O = Oy();
	if (!G || !O || !Qs || G->Hal != ATaktikiOyun::GEDIR) return;
	if (IlkT > 0 && (IlkT -= Dt) <= 0) Sec(Qs->Emr().Rol); // planda seçilən bölmə
	Panel();
	if (!Aktiv()) return;
	if (O->Minik != this) { // oyunçu başqa yolla çıxıb
		Cix();
		return;
	}
	if (Artilleriya()) TopcuIsi(Dt);
	else if (Rol == ERol::PUA) PuaIsi(Dt);
	else UcusIsi(Dt);
	if (!Aktiv()) return;
	Kesfet(Dt);
	DesteIsi(Dt);
}
