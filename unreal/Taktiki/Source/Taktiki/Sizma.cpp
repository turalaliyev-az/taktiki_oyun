#include "Sizma.h"
#include "Artilleriya.h"
#include "Dunya.h"
#include "Effekt.h"
#include "Esger.h"
#include "Fizika.h"
#include "GameFramework/PlayerController.h"
#include "Gulle.h"
#include "Hava.h"
#include "Muhit.h"
#include "Obyekt.h"
#include "Oyuncu.h"
#include "Qosun.h"
#include "Ses.h"
#include "TaktikiOyun.h"
#include "Texnika.h"

namespace {
TWeakObjectPtr<ASizma> CariS;
FVector2D Vk(double Dr) { return FVector2D(FMath::Cos(FMath::DegreesToRadians(Dr)), FMath::Sin(FMath::DegreesToRadians(Dr))); }
} // namespace

ASizma::ASizma() { PrimaryActorTick.bCanEverTick = true; }
ASizma *ASizma::Al(const UObject *W) { return CariS.IsValid() && W && CariS->GetWorld() == W->GetWorld() ? CariS.Get() : nullptr; }
void ASizma::EndPlay(const EEndPlayReason::Type R) {
	AEsger::bGizli = AEsger::bBirlikde = false;
	AEsger::bAtesIcaze = true;
	Super::EndPlay(R);
}

void ASizma::Qur(ATaktikiOyun *Oy, const FEmr &X) {
	CariS = this;
	G = Oy;
	E = X;
	AEsger::bGizli = true, AEsger::bBirlikde = false, AEsger::bAtesIcaze = false;
	FRandomStream Rs(int32(E.H.X + E.H.Y * 3));
	for (ATexnika *M : ATexnika::Hami(GetWorld())) {
		if (M->Teref != 1) continue;
		M->bGozetci = false; // heyət dincəlir: həyəcana qədər piyadanı axtarmır
		if (!M->Artilleriya() && !M->Reaktiv() && M->Nov != ETex::OSA) continue;
		M->bBelli = false;
		FNis &N = Nis.AddDefaulted_GetRef();
		N.T = M, N.Ad = M->Ad;
		N.Txm = FVector2D(M->GetActorLocation()) / METR + Vk(Rs.FRand() * 360) * Rs.FRandRange(22, 48);
	}
	// qərargah: yük maşını, komandir, iki qarovul, sənədlər
	const FVector2D Q = Yerli(E.Qrg);
	if (ATexnika *M = ATexnika::Yarat(GetWorld(), ETex::YUK, 1, Q, E.Yon + 65)) {
		M->bSabit = true, M->bGozetci = false, M->bBelli = false;
		M->Ad = TEXT("Qərargah maşını");
		M->No = 190;
	}
	const FVector2D Sn = Q + Vk(E.Yon + 155) * 3.6;
	AEsyaEl *S = GetWorld()->SpawnActor<AEsyaEl>(Oy->YerTap(Sn.X, Sn.Y), FRotator(0, 30, 0));
	S->Qur(true);
	Oy->Sened = S;
	static const TCHAR *Sl[3] = { TEXT("AKS-74U"), TEXT("AK-74"), TEXT("AKM") };
	for (int32 I = 0; I < 3; I++) {
		FDusmenT D;
		const FVector2D P = Q + Vk(E.Yon + 130 + I * 75) * (I ? 8 : 5);
		D.X = P.X, D.Z = P.Y, D.Silah = Sl[I], D.bZabit = !I;
		D.Yaw = I * 2.1;
		if (I) D.Marsrut = { P, Q + Vk(E.Yon + 190 + I * 75) * 9, Q + Vk(E.Yon + 250 + I * 75) * 8 };
		Oy->DusmenQoy(D);
	}
	UE_LOG(LogTaktiki, Display, TEXT("SIZMA quruldu: qurğu %d, qərargah %.0f %.0f"), Nis.Num(), Q.X, Q.Y);
}
int32 ASizma::Nisanlanan() const { int32 N = 0; for (const FNis &X : Nis) N += X.bNis || X.bVur; return N; }
int32 ASizma::Vurulan() const { int32 N = 0; for (const FNis &X : Nis) N += X.bVur; return N; }
bool ASizma::DeqiqYer(const FVector2D &P, double R) const {
	for (const FNis &X : Nis)
		if (X.bNis && X.T.IsValid() && FVector2D::Distance(FVector2D(X.T->GetActorLocation()) / METR, P) < R) return true;
	return false;
}
FVector ASizma::HedefYeri(bool bVurma) const {
	const AOyuncu *O = G.IsValid() ? G->Oyuncu() : nullptr;
	const FVector P = O ? O->GetActorLocation() : FVector::ZeroVector;
	FVector En = G.IsValid() ? G->YerTap(Yerli(E.H).X, Yerli(E.H).Y) : P;
	double M = 1e18;
	for (const FNis &X : Nis) {
		if (X.bVur || (!bVurma && X.bNis)) continue;
		const FVector Q = X.bNis && X.T.IsValid() ? X.T->GetActorLocation() + FVector(0, 0, 200) : G->YerTap(X.Txm.X, X.Txm.Y) + FVector(0, 0, 200);
		if (const double D = FVector::DistSquared2D(Q, P); D < M) M = D, En = Q;
	}
	return En;
}
bool ASizma::CixisHazir() const {
	if (!Hel.IsValid() || !Hel->Sagdir()) return HelT > 0 && T - HelT > 12; // vurulub və ya gedib: piyada çıxırıq
	return Hel->bYerde || T - HelT > 150;
}

/// Nişanlama: durbin, optika və ya dron qurğuya baxanda ölçü götürülür
void ASizma::Nisanla(double Dt) {
	const AOyuncu *O = G->Oyuncu();
	const auto *Pc = GetWorld()->GetFirstPlayerController();
	if (!O || !O->Sagdir() || !Pc || !Pc->PlayerCameraManager) return;
	const FVector A = Pc->PlayerCameraManager->GetCameraLocation(), I = Pc->PlayerCameraManager->GetCameraRotation().Vector();
	const double Fv = Pc->PlayerCameraManager->GetFOVAngle(), Bc = FMath::Cos(FMath::DegreesToRadians(FMath::Clamp(Fv * .13, .8, 2.6)));
	const double Uz = (Fv < 40 || O->Dronda() ? 1600 : 220) * METR; // adi gözlə uzaqdan seçilmir
	for (FNis &X : Nis) {
		if (X.bNis || X.bVur || !X.T.IsValid()) continue;
		const FVector P = X.T->Merkez(), V = P - A;
		const AActor *Kim = O->Dronda() ? static_cast<const AActor *>(O->Dron) : O;
		const bool b = V.Size() < Uz && FVector::DotProduct(V.GetSafeNormal(), I) > Bc && ATexnika::Gorunur(GetWorld(), A, P, Kim, X.T.Get());
		X.K = FMath::Clamp(X.K + (b ? Dt / 1.3 : -Dt * .4), 0.0, 1.0);
		if (X.K < 1) continue;
		X.bNis = true;
		X.T->bElan = X.T->bBelli = true;
		Ses::Ui(this, TEXT("klik"), -4, 1.3);
		ATaktikiOyun::Mesaj(this, FString::Printf(TEXT("Nişanlandı: %s, %.0f m. Koordinat topçuya ötürüldü"), *X.Ad, FVector::Dist2D(P, O->GetActorLocation()) / METR));
		UE_LOG(LogTaktiki, Display, TEXT("SIZMA: nişanlandı %s (%d/%d), %.0f s"), *X.Ad, Nisanlanan(), Nis.Num(), T);
	}
}

void ASizma::HeyecanQaldir(const FVector &P, const TCHAR *Niye, bool bGorundu) {
	SonP = P, SonT = T;
	Cagiran = nullptr;
	for (ATexnika *M : ATexnika::Hami(GetWorld()))
		if (M->Teref == 1) M->bGozetci = true;
	for (ACanli *K : ACanli::Hami(GetWorld()))
		if (AEsger *A = Cast<AEsger>(K); A && A->Teref == 1 && A->Doyuscu()) A->Xeber(P, 30);
	if (Heyecan()) {
		Sev = HEYECAN;
		return;
	}
	Sev = HEYECAN;
	HeySay++;
	G->bHeyecan = true;
	IsiqT = 4, TopT = 28, AxtT = 6;
	if (bGorundu && Vurulan() < Nis.Num()) G->bElave = false;
	Ses::Ui(this, TEXT("tx_siren"), -3);
	ATaktikiOyun::Mesaj(this, FString::Printf(TEXT("HƏYƏCAN! %s Axtarış dəstəsi çıxır%s"), Niye, bGorundu ? TEXT(", yerini dəyiş!") : TEXT(", amma yerini bilmirlər")));
	UE_LOG(LogTaktiki, Display, TEXT("SIZMA: HƏYƏCAN %.0f s, %s göründü %d"), T, Niye, bGorundu);
}
void ASizma::AxtarisDestesi() {
	const FVector Mk = G->YerTap(Yerli(E.H).X, Yerli(E.H).Y);
	const FVector2D Oy = FVector2D(SonP) / METR;
	TArray<FVector2D> L;
	for (int32 I = 0; I < 50 && L.Num() < 2; I++) { // kənddən və onun arxasından: oyunçunun gözü qabağında yaranmasın
		const FVector2D Q = Yerli(E.H) + Vk(E.Yon + 180 + Ixtiyari(-90, 90)) * Ixtiyari(40, 260);
		if (FVector2D::Distance(Q, Oy) < 130) continue;
		const TArray<FVector> Y = YolTap(GetWorld(), G->YerTap(Q.X, Q.Y), Mk, this);
		if (Y.Num() > 1 && FVector::Dist2D(Y.Last(), Mk) < 6 * METR) L.Add(Q);
	}
	if (!L.Num()) L.Add(Yerli(E.H));
	static const TCHAR *Sl[6] = { TEXT("AK-74"), TEXT("PKM"), TEXT("AKM"), TEXT("AK-12"), TEXT("AK-74"), TEXT("SVD") };
	const int32 Say = 5 + E.Guc * 2;
	for (int32 I = 0; I < Say; I++) {
		FDusmenT D;
		const FVector2D P = L[I % L.Num()] + Vk(I * 77) * (2 + I * .6);
		D.X = P.X, D.Z = P.Y, D.Silah = Sl[I % 6];
		D.bFener = E.Gun == EGun::Gece && I % 3 == 0;
		G->Gelenler.Add({ D, SonP });
	}
	UE_LOG(LogTaktiki, Display, TEXT("SIZMA: axtarış dəstəsi %d nəfər, giriş %d"), Say, L.Num());
}

void ASizma::Yenile(double Dt) {
	AOyuncu *O = G->Oyuncu();
	TArray<AEsger *> Ds;
	for (ACanli *K : ACanli::Hami(GetWorld()))
		if (AEsger *A = Cast<AEsger>(K); A && A->Teref == 1 && A->Doyuscu() && !A->bIcerde) Ds.Add(A);
	// oyunçunun görünmə dərəcəsi
	double Yx = 0;
	for (const AEsger *A : Ds)
		if (const double X = O ? FMath::Min(A->GormeK(O), 1.0) : 0; X > Yx) Yx = X, GorP = A->GetActorLocation();
	Gor = Yx;
	// bizi bilənlər
	AEsger *Bil = nullptr;
	int32 Say = 0;
	bool bGor = false, bSub = false;
	for (AEsger *A : Ds) {
		bSub |= A->Hal() == AEsger::SUBHE;
		if (A->Hal() != AEsger::DOYUS) continue;
		Say++;
		if (!Bil || A->Gorur()) Bil = A;
		if (A->Gorur()) {
			bGor = true;
			if (const ACanli *H = A->HedefC()) SonP = H->Ayaq(), SonT = T;
		}
	}
	// cəsəd: yaxından keçən onu görüb radioya sarılır
	if (!Heyecan() && !Cagiran.IsValid())
		for (ACanli *K : ACanli::Hami(GetWorld())) {
			const AEsger *C = Cast<AEsger>(K);
			if (!C || C->Teref != 1 || C->Doyuscu() || Tapilan.Contains(K)) continue;
			const AMuhit *Mh = AMuhit::Al(GetWorld());
			const double R = Mh && Mh->Gecedir() && Mh->Isiqlanma(C->Merkez()) < .2 ? 13 : 30;
			for (AEsger *A : Ds) {
				const FVector V = C->Merkez() - A->Goz();
				if (V.Size() > R * METR || FVector::DotProduct(V.GetSafeNormal2D(), A->GetActorForwardVector()) < .1) continue;
				FHitResult H;
				if (GetWorld()->LineTraceSingleByChannel(H, A->Goz(), C->Merkez() + FVector(0, 0, 25), KANAL_BAXIS)) continue;
				Tapilan.Add(K);
				Cagiran = A;
				A->Xeber(C->Ayaq(), 28);
				UE_LOG(LogTaktiki, Display, TEXT("SIZMA: cəsəd tapıldı, %.0f s"), T);
				break;
			}
			if (Cagiran.IsValid()) break;
		}
	const bool bCesed = Cagiran.IsValid() && Cagiran->Doyuscu();
	if (!Heyecan()) {
		if (Say || bCesed) {
			if (Sev != RADIO) {
				Sev = RADIO;
				RadM = RadT = bCesed && !Say ? 9 : 7;
				if (!Say) SonP = Cagiran->Ayaq();
				Ses::Ui(this, TEXT("tx_siren"), -12, 1.3);
				ATaktikiOyun::Mesaj(this, FString::Printf(TEXT("%s Radio ilə xəbər verməmiş sustur: %.0f saniyə"), Say ? TEXT("Səni gördülər!") : TEXT("Cəsədi tapdılar!"), RadT));
			}
			RadT -= Dt * (Say > 2 ? 1.4 : 1);
			if (RadT <= 0) HeyecanQaldir(SonP, Say ? TEXT("Xəbər getdi.") : TEXT("Cəsəd tapılıb."), true);
		} else if (Sev == RADIO) {
			Sev = SUBHE;
			SubT = 12;
			Cagiran = nullptr;
			ATaktikiOyun::Mesaj(this, TEXT("Susduruldu, xəbər getmədi"));
			UE_LOG(LogTaktiki, Display, TEXT("SIZMA: xəbər getmədi, %.0f s"), T);
		} else {
			if (bSub) SubT = FMath::Max(SubT, 2.0);
			Sev = (SubT -= Dt) > 0 ? SUBHE : SAKIT;
		}
	} else {
		if ((AxtT -= Dt) <= 0 && AxtT > -900) AxtT = -1000, AxtarisDestesi();
		const double Ys = T - SonT;
		if (Sev == HEYECAN && Ys > 45) {
			Sev = AXTARIS;
			ATaktikiOyun::Mesaj(this, TEXT("Səni itirdilər, ətrafı axtarırlar. Yerində qalma"));
		} else if (Sev == AXTARIS && bGor) {
			Sev = HEYECAN;
		} else if (Sev == AXTARIS && Ys > 150) {
			Sev = SUBHE, SubT = 30;
			Cagiran = nullptr;
			ATaktikiOyun::Mesaj(this, TEXT("Axtarış dayandı, amma qarovul ayıqdır"));
			UE_LOG(LogTaktiki, Display, TEXT("SIZMA: axtarış bitdi, %.0f s"), T);
			return;
		}
		if (Sev == HEYECAN) {
			const AMuhit *Mh = AMuhit::Al(GetWorld());
			if (Mh && Mh->Gecedir() && IsiqSay < 7 && (IsiqT -= Dt) <= 0) { // səmanı işıqlandırırlar
				IsiqT = 30, IsiqSay++;
				AIsiqRaketi::At(GetWorld(), SonP + FVector(Ixtiyari(-25, 25), Ixtiyari(-25, 25), 0) * METR);
			}
			if (Ys < 20 && TopSay < 3 && (TopT -= Dt) <= 0) { // gördükləri yerə artilleriya
				TopT = 42;
				if (AArtilleriya *Ar = AArtilleriya::Al(this); Ar && Ar->DusmenAtesi(FVector2D(SonP) / METR + Vk(FMath::FRand() * 360) * Ixtiyari(18, 40))) TopSay++;
			}
		} else if (Ds.Num() && FMath::FRand() < Dt * .35) { // axtaranlar son yerin ətrafını gəzir
			AEsger *A = Ds[FMath::RandHelper(Ds.Num())];
			if (A->Hucumda() && !A->Gorur()) A->HucumYeri(G->YerTap(SonP.X / METR + Ixtiyari(-70, 70), SonP.Y / METR + Ixtiyari(-70, 70)));
		}
	}
	// qurğuların halı
	for (FNis &X : Nis) {
		if (X.bVur || (X.T.IsValid() && !X.T->Susub())) continue;
		X.bVur = true;
		ATaktikiOyun::Mesaj(this, FString::Printf(TEXT("%s sıradan çıxdı (%d / %d)"), *X.Ad, Vurulan(), Nis.Num()));
		UE_LOG(LogTaktiki, Display, TEXT("SIZMA: %s vuruldu (%d/%d), %.0f s"), *X.Ad, Vurulan(), Nis.Num(), T);
		if (!Heyecan()) HeyecanQaldir(X.T.IsValid() ? X.T->GetActorLocation() : FVector(X.Txm.X, X.Txm.Y, 0) * METR, TEXT("Partlayışı eşitdilər."), false);
	}
}

void ASizma::Tick(float Dtf) {
	Super::Tick(Dtf);
	if (!G.IsValid() || G->Hal != ATaktikiOyun::GEDIR || !G->Oyuncu()) return;
	const double Dt = Dtf;
	T += Dt;
	AOyuncu *O = G->Oyuncu();
	if (!bDeyildi && T > 3) {
		bDeyildi = true;
		ATaktikiOyun::Mesaj(this, TEXT("Dəstə atəşi saxlayır: sən atanda hərə öz hədəfinə atır. [F9] sərbəst atəş"));
	}
	// dəstə komandirlə birlikdə atır
	const int32 At = GetWorld()->GetSubsystem<UGulleSistemi>()->Stat.Atis;
	if (At != SonAtis) SonAtis = At, BirT = 3.5;
	BirT -= Dt;
	const bool bAc = bSerbest || BirT > 0 || Sev == RADIO || Sev == HEYECAN;
	AEsger::bAtesIcaze = bAc;
	AEsger::bBirlikde = BirT > 0 && !Heyecan();
	Nisanda = 0;
	for (const AEsger *A : G->Deste) Nisanda += A && A->Doyuscu() && A->Gorur();
	Nisanla(Dt);
	// çıxış: helikopter dəstə yaxınlaşanda gəlir
	const FVector2D Cx = Yerli(E.Cix);
	const bool bSonM = G->S && G->CariHedef() == G->S->Hedefler.Num() - 1;
	if (bSonM && !bYaxin) {
		bYaxin = true;
		ATaktikiOyun::Mesaj(this, TEXT("İş görüldü! Helikopter havadadır, çıxış nöqtəsinə çəkil"), TEXT("Qərargah"));
	}
	if (bSonM && HelT < 0 && FVector2D::Distance(FVector2D(O->GetActorLocation()) / METR, Cx) < 260) {
		HelT = T;
		const FVector2D Ge = (Cx - Yerli(E.H)).GetSafeNormal(); // kəndin əks tərəfindən
		AHava *M = AHava::Yarat(GetWorld(), EHava::MI17, 0, Cx + Ge * 1900, 60, FMath::RadiansToDegrees(FMath::Atan2(-Ge.Y, -Ge.X)));
		M->bGozle = true;
		M->Enis({ Cx + Ge * 600, Cx });
		Hel = M;
		ATaktikiOyun::Mesaj(this, TEXT("Yaxınlaşıram, qırx saniyə. Meydançanı qoruyun"), TEXT("Pilot"));
	}
	if ((YenT -= Dt) > 0) return;
	YenT = .2;
	Yenile(.2);
}
