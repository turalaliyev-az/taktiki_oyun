#include "Esger.h"
#include "Dunya.h"

#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Dron.h"
#include "Minik.h"
#include "Texnika.h"
#include "Effekt.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Gulle.h"
#include "Muhit.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "Partlayis.h"
#include "Ses.h"
#include "TaktikiOyun.h"

namespace {
/// Sakit havada düşmə və uçuş vaxtı, hər 50 m
struct FUcus { double Dusme, T; };
FUcus Ucus(FName P, double M) {
	static TMap<FName, TArray<Balistika::FSetir>> K;
	TArray<Balistika::FSetir> &C = K.FindOrAdd(P);
	if (!C.Num()) {
		TArray<double> D;
		for (int32 I = 0; I < 14; I++) D.Add(I * 50.0);
		const FVector Kh = Balistika::Kulek;
		Balistika::Kulek = FVector::ZeroVector;
		C = Balistika::Cedvel(P, D);
		Balistika::Kulek = Kh;
	}
	const double X = FMath::Clamp(M / 50, 0.0, C.Num() - 1.001);
	const int32 I = int32(X);
	return { FMath::Lerp(C[I].Dusme, C[I + 1].Dusme, X - I), FMath::Lerp(C[I].T, C[I + 1].T, X - I) };
}
double Ferq(double A, double B) { return FMath::FindDeltaAngleDegrees(A, B); }
} // namespace

AEsger::AEsger(const FObjectInitializer &O) : Super(O) {
	Fener = CreateDefaultSubobject<USpotLightComponent>(TEXT("Fener"));
	Fener->SetupAttachment(GetCapsuleComponent());
	Fener->SetRelativeLocation(FVector(26, 13, 48));
	Fener->SetIntensityUnits(ELightUnits::Candelas);
	Fener->SetIntensity(420);
	Fener->SetAttenuationRadius(3400);
	Fener->SetOuterConeAngle(19);
	Fener->SetInnerConeAngle(6);
	Fener->SetLightColor(FLinearColor(.92f, .96f, 1));
	Fener->VolumetricScatteringIntensity = 1.8f;
	Fener->SetVisibility(false);
}

TArray<FVector> YolTap(UWorld *W, const FVector &A, const FVector &B, const AActor *Kim) {
	TArray<FVector> L;
	UNavigationSystemV1 *Nv = FNavigationSystem::GetCurrent<UNavigationSystemV1>(W);
	const ANavigationData *T = Nv ? Nv->GetDefaultNavDataInstance(FNavigationSystem::DontCreate) : nullptr;
	if (!T) return L;
	const FPathFindingResult N = Nv->FindPathSync(FPathFindingQuery(Kim, *T, A, B));
	if (N.IsSuccessful() && N.Path)
		for (const FNavPathPoint &P : N.Path->GetPathPoints()) L.Add(P.Location);
	return L;
}
AEsger *AEsger::Yarat(UWorld *W, const FVector &P, double Yaw, const FEsgerQur &Q) {
	const FUzunIs Uz_(TEXT("əsgər yaratmaq"));
	FActorSpawnParameters Sp;
	Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	FVector Yr = P; // ağacın, daşın və ya divarın içində yaranmasın: yaxındakı boş yer
	if (const UNavigationSystemV1 *Nv = ADunya::Al(W) ? FNavigationSystem::GetCurrent<UNavigationSystemV1>(W) : nullptr) {
		auto Dolu = [&](const FVector &X) { return W->OverlapBlockingTestByChannel(X + FVector(0, 0, 105), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(32, 78)); };
		if (Dolu(P))
			for (int32 I = 0; I < 28; I++) {
				FNavLocation L;
				const double A = I * 2.4, R = (70 + I * 14);
				if (!Nv->ProjectPointToNavigation(P + FVector(FMath::Cos(A), FMath::Sin(A), 0) * R, L, FVector(60, 60, 250)) || Dolu(L.Location)) continue;
				Yr = L.Location;
				break;
			}
	}
	AEsger *E = W->SpawnActor<AEsger>(AEsger::StaticClass(), Yr + FVector(0, 0, 89), FRotator(0, Yaw, 0), Sp);
	if (E) E->Qur(Q);
	return E;
}
/// Kimlik-dən model, geyim və ayaq uyğunlaşması: serverdə də, müştəridə də eynidir
void AEsger::GorunusQur() {
	static const TCHAR *A[3] = { TEXT("m01"), TEXT("m03"), TEXT("m04") };
	Sira = Kimlik.Sira;
	bZabit = Kimlik.Bayraq & FKimlik::ZABIT;
	bGirov = Kimlik.Bayraq & FKimlik::GIROV;
	bFenerli = Kimlik.Bayraq & FKimlik::FENER;
	bTibbci = Kimlik.Bayraq & FKimlik::TIBBCI;
	bDeste = Kimlik.Bayraq & FKimlik::DESTE;
	const int32 Md = Teref == 0 && !bGirov ? 0 : Kimlik.Model % 3;
	if (!ModelQur(A[Md])) return;
	if (Teref == 0) {
		const int32 No = GetMesh()->GetMaterialIndex(TEXT("body"));
		if (Md == 0 && No != INDEX_NONE) GetMesh()->SetMaterial(No, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Material/m01_body_dost.m01_body_dost")));
	}
	if (bGirov || bZabit) { // girov və zabit dəbilqəsizdir; girovun təchizatı da yoxdur
		for (const TCHAR *H : { TEXT("helmet"), TEXT("equipment") }) {
			if (bZabit && FCString::Strcmp(H, TEXT("equipment")) == 0) continue;
			const int32 No = GetMesh()->GetMaterialIndex(H);
			if (No != INDEX_NONE) GetMesh()->ShowMaterialSection(No, No, false, 0);
		}
	}
	if (bGirov) Govde.S = nullptr;
	YerAyagi();
}
void AEsger::NetYaz() {
	if (GetNetMode() == NM_Standalone) return;
	Net.Silah = bGirov ? 255 : uint8(SilahNo);
	Net.Durus = uint8(Durus);
	Net.Hal = uint8(Hl);
	Net.Bayraq = (bNis ? FCanliNet::NISAN : 0) | (Govde.hazir ? FCanliNet::HAZIR : 0) | (bAzad ? FCanliNet::AZAD : 0) | (Govde.boru_bos ? FCanliNet::BORU_BOS : 0) | (bGorur ? FCanliNet::GORUR : 0) | (LzNov == 2 ? FCanliNet::LAZER_IQ : 0);
	Net.Doldur = DoldurT > 0 ? uint8(1 + FMath::Clamp((1 - DoldurT / DoldurM()) * 254, 0.0, 254.0)) : 0;
	Net.Meyl = int16(FMath::Clamp(Meyl, -1.5, 1.5) * 10000);
	Net.Baxis = int16(FMath::Clamp(FRotator::NormalizeAxis(Baxis), -180.0, 180.0) * 180);
}
void AEsger::UzaqTick(float Dt) {
	Hl = EHal(Net.Hal);
	bAzad = Net.Bayraq & FCanliNet::AZAD;
	bGorur = Net.Bayraq & FCanliNet::GORUR;
	if (Yixilib() || !bGorunus) {
		Fener->SetVisibility(false);
		return;
	}
	UzaqPoza(Dt);
	const AMuhit *Mh = AMuhit::Al(GetWorld());
	Fener->SetVisibility(bFenerli && Mh && Mh->Gecedir() && Hl != DOYUS);
}
void AEsger::Qur(const FEsgerQur &Q) {
	Teref = Q.Teref;
	Sira = Q.Sira;
	Marsrut = Q.Marsrut;
	bSabit = Q.bSabit;
	bFenerli = Q.bFener;
	bCihaz = Q.bCihaz;
	bTibbci = Q.bTibbci;
	bZabit = Q.bZabit;
	bGirov = Q.bGirov;
	bHucum = Q.bHucum;
	HucumYer = Q.Hucum;
	Bacariq = Q.Bacariq;
	bDeste = Teref == 0 && !Q.bBot;
	Silah = Silahlar::S(Q.Silah);
	SilahNo = Silahlar::No(Silah.Ad);
	if (Q.bSus && Silah.SusOlar()) Silah.bSusqun = true, Silah.SesTz *= 1.4, Silah.SesDb = -17;
	Qum = Q.Qumbara >= 0 ? Q.Qumbara : (Teref == 0 ? 2 : FMath::RandRange(0, 1));
	Ad = Q.Ad.IsEmpty() ? FString::Printf(TEXT("Düşmən %d"), Sira + 1) : Q.Ad;
	Ev = TutYer = Ayaq();
	EvYaw = Baxis = GetActorRotation().Yaw;
	DusT = FMath::FRand() * 2;
	BaxT = FMath::FRand() * .25;
	if (bDeste) Hl = SonHal = bGirov ? GIROV : IZLE;
	Kimlik.Ad = Ad;
	Kimlik.Teref = uint8(Teref);
	Kimlik.Model = uint8(Q.Model % 3);
	Kimlik.Sira = uint8(Sira & 255);
	Kimlik.Bayraq = FKimlik::VAR | (bZabit ? FKimlik::ZABIT : 0) | (bGirov ? FKimlik::GIROV : 0) | (bFenerli ? FKimlik::FENER : 0) | (bTibbci ? FKimlik::TIBBCI : 0) | (bDeste ? FKimlik::DESTE : 0);
	bGorunus = true;
	GorunusQur();
	if (!bGirov) SilahQur(GetCapsuleComponent(), false);
	Daraq = Silah.daraq;
	Poza(0, 0, false, GetActorRotation().Yaw, .02);
}

double AEsger::Vaxt() const { return GetWorld()->GetTimeSeconds(); }
double AEsger::Yaw(const FVector &P) const { return (P - GetActorLocation()).Rotation().Yaw; }
bool AEsger::Bosdur(const FVector &A, const FVector &B) const {
	FHitResult H;
	return !GetWorld()->LineTraceSingleByChannel(H, A, B, KANAL_BAXIS);
}
bool AEsger::Acigam(double Hd) const { return bSonYer && Bosdur(SonYer + FVector(0, 0, 150), Ayaq() + FVector(0, 0, Hd * METR)); }

// ---------- xəbər, zərbə ----------
void AEsger::Xeber(const FVector &P, double Xeta) {
	if (bKor || !Sagdir() || Hl == YERDE || bGirov || (bGorur && Xeta > 3)) return;
	SonYer = P + FVector(Qauss(0, 1), Qauss(0, 1), 0) * Xeta * METR;
	bSonYer = true;
	SonVaxt = Vaxt();
	if (Hl == NOVBE || Hl == SUBHE) {
		const EHal Y = Xeta > 25 ? SUBHE : DOYUS;
		if (Hl != Y) {
			Hl = Y;
			Kec(YOX, 0);
			YolHedef = FVector(1e9);
		}
	}
}
void AEsger::HucumaKec(const FVector &P) {
	if (bHucum || bSabit || bGirov || bDeste) return;
	bHucum = true;
	HucumYer = P;
	Xeber(P, 12);
}
void AEsger::DesteQoy(bool b) {
	if (bGirov || bDeste == b) return;
	bDeste = b;
	bHucum = false;
	YolHedef = FVector(1e9);
	if (Hl == YERDE) return;
	Hl = b ? IZLE : NOVBE;
	SonHal = NOVBE;
	Ev = Ayaq();
}
void AEsger::SesEsitdi(const FVector &P, double Guc) {
	const double M = Mes(P);
	if (bHucum && Hl == NOVBE && Mes(HucumYer) > 30) return; // hücuma qaçan səsə görə dayanmır
	if (M < Guc && !bDeste) Xeber(P, bGizli && Guc < 60 && Hl != DOYUS ? 27.0 : FMath::Max(M * (Hl == NOVBE ? .30 : .10), 2.0));
}
void AEsger::DronEsitdi(ADron *D) {
	if (bKor || !Doyuscu()) return;
	const double M = FVector::Dist(D->GetActorLocation(), GetActorLocation()) / METR;
	if (M > 48 || (M > 26 && Hl == DOYUS)) return; // döyüşün səsində uzaqdan eşidilmir
	Drn = D;
	DrnT = 5;
	if (!bGorur && Hl == NOVBE && M < 32) Xeber(D->GetActorLocation() * FVector(1, 1, 0) + FVector(0, 0, Ayaq().Z), 27);
}
/// Dron görünürsə və adam hədəfi yoxdursa: dayanıb ona atır
void AEsger::DronaBax(double Dt, FVector &Ist) {
	bDrn = false;
	if (!Drn.IsValid() || Drn->bDusdu || bGorur || Silah.Mermi != EMermi::Gulle || (DrnT -= Dt) <= 0 || Hl == NOVBE) return;
	if (Fz == AT || Fz == QACQ || Fz == QAC) return;
	const FVector P = Drn->GetActorLocation();
	const double M = FVector::Dist(P, Goz()) / METR;
	if (M > 85 || !Bosdur(Goz(), P)) return;
	if (const AMuhit *Mh = AMuhit::Al(GetWorld()); Mh && Mh->Gecedir() && !bCihaz && M > 30) return;
	bDrn = bNis = true;
	Durus = 0;
	Ist = FVector::ZeroVector;
}
// ---------- texnika ----------
void AEsger::TexnikaGor(ATexnika *T) {
	if (bKor || !Doyuscu() || Silah.Mermi != EMermi::Raket || (bDeste && !bAtesIcaze)) return;
	if (TexH.IsValid() && TexH.Get() != T && TexT > 2) return;
	if (TexH.Get() != T) NisanT = 0;
	TexH = T;
	TexT = 3;
	if (Hl == NOVBE) Xeber(T->GetActorLocation(), 3);
}
void AEsger::TexnikayaBax(double Dt, FVector &Ist) {
	TexT -= Dt;
	ATexnika *T = TexH.Get();
	bTex = false;
	if (!T || TexT <= 0 || !T->Sagdir() || Raket < 0 || Silah.Mermi != EMermi::Raket || Fz == QACQ || Fz == AT) return;
	const double M = Mes(T->GetActorLocation());
	if (M < 18 || M > 300) return;
	bTex = true;
	Ist = FVector::ZeroVector;
	Durus = FMath::Min(Durus, 1);
	Govde.hazir = true;
}

void AEsger::BasdiGulle(double X, const FGulle &B) {
	if (Hl == YERDE) return;
	if (X > .12 && Basqi < 1) Govde.diksin(FMath::Clamp(X * 1.7, .2, .85));
	Basqi = FMath::Min(Basqi + X, 1.5);
	if (B.Sahib.IsValid()) Xeber(B.Sahib->Ayaq(), FVector::Dist(B.Bas, B.P) * .06);
}
void AEsger::Zirehe(double E, const FGulle &B) {
	Super::Zirehe(E, B);
	Govde.vurulma(gd::GdY(B.V.GetSafeNormal()), .75, 2);
	BasdiGulle(.8, B);
}
void AEsger::Vuruldu(const FGulle &B, int32 Z, const FVector &Imp, const FVector &P) {
	const bool bSag = !Yixilib();
	Super::Vuruldu(B, Z, Imp, P);
	if (B.Sahib.IsValid()) Xeber(B.Sahib->Ayaq(), FVector::Dist(B.Bas, P) * .05);
	if (Beden.bOlu) {
		Fener->SetVisibility(false);
		if (bDeste && bSag) ATaktikiOyun::Mesaj(this, FString::Printf(TEXT("%s həlak oldu"), *Ad));
		return;
	}
	const EHisse H = Zona::Hisse(Z);
	// ağrı şoku: yarası ağır olan yıxılır və döyüşdən çıxır
	if (bDeste && bSag && !bGirov) ATaktikiOyun::Mesaj(this, FString::Printf(TEXT("Yaralandım! (%s)"), FBeden::HisseAdi(H)), Ad);
	if (bSag && (Beden.bIflic || Beden.bHussuz || Beden.Ayaq < .2 || Beden.Sok > Ixtiyari(.65, 1.5) || Beden.Agri > Ixtiyari(.8, 1.5))) {
		Hl = YERDE;
		Fener->SetVisibility(false);
		Yixil(Imp, Z, P);
	} else if (H == EHisse::Bud || H == EHisse::Baldir) {
		Durus = FMath::Max(Durus, 1);
	}
	if (Fz == ATES || Fz == PIK || Fz == ACIQ) Kec(Mv ? QAYIT : DIKS, Mv ? .9 : .1);
}

void AEsger::Dalga(double Kpa, const FVector &P, ACanli *Kim) {
	const bool bSag = Sagdir();
	Super::Dalga(Kpa, P, Kim);
	if (!bSag) return;
	if (Beden.bOlu) {
		Fener->SetVisibility(false);
		if (bDeste) ATaktikiOyun::Mesaj(this, FString::Printf(TEXT("%s həlak oldu"), *Ad));
		return;
	}
	if (Kpa > 1.5) Xeber(P * METR, 60);
	if (Kpa > 45 && Hl != YERDE) {
		Hl = YERDE;
		const FVector M = Merkez() / METR;
		Yixil((M - P).GetSafeNormal() * FMath::Min(Kpa * .5, 160.0), 2, M);
	}
}

// ---------- görmə ----------
void AEsger::Bax(double Dt) {
	if (bKor || bGirov) return;
	const AMuhit *Mh = AMuhit::Al(GetWorld());
	if (!Mh) return;
	const AEffekt *Fx = AEffekt::Al(this);
	const FVector G = Goz();
	const double By = GetActorRotation().Yaw - FMath::RadiansToDegrees(Govde.by);
	const FVector On = FRotator(0, By, 0).Vector();
	ACanli *Yax = nullptr;
	double Ym = 1e9;
	const double Uzaq = Silah.Optikali() ? 700 : 450;
	for (ACanli *D : Hami(GetWorld())) {
		if (D->Teref == Teref || D->bIcerde) continue;
		const AEsger *De = Cast<AEsger>(D);
		if (!D->Sagdir() || D->Beden.bHussuz || (De && (De->Hl == YERDE || De->bGirov))) { // yerə sərilən huşsuz hədəf deyil
			Gorme.Remove(D);
			continue;
		}
		const FVector Q = D->Merkez(), V = Q - G;
		const double M = V.Size() / METR;
		double *K0 = Gorme.Find(D), A = K0 ? *K0 : 0;
		if (M > Uzaq) {
			if (K0) Gorme.Remove(D);
			continue;
		}
		const double C = FVector::DotProduct(On, V.GetSafeNormal2D());
		double Gk = (C < .1 && M > 4) || !(Bosdur(G, D->Goz()) || Bosdur(G, Q)) ? 0 : Mh->Gorunme(D, M, bCihaz);
		if (Gk > .015 && Mh->Gecedir() && (D->LzNov == 1 || (D->LzNov == 2 && bCihaz))) Gk = FMath::Max(Gk, .75); // gecə yanan lazer yeri bildirir
		if (Gk > .015 && Fx) Gk *= Fx->Kecirilme(G / METR, Q / METR); // tüstü pərdəsi
		if (Gk < .015) {
			A = Hedef == D ? FMath::Max(FMath::Min(A, .95) - Dt * .12, 0.0) : FMath::Max(A - Dt * .25, 0.0);
		} else {
			const double Hz = D->GetVelocity().Size2D() / METR;
			A = FMath::Min(A + 60 * FMath::Sqrt(D->Sahe()) / FMath::Max(M, 3.0) * (1 + Hz * .45) * (Hl == NOVBE ? .5 : 1.3) * FMath::Lerp(.35, 1.0, C) * Gk * (Silah.Optikali() ? 2.0 : 1.0) * (bDeste || M < 130 ? 1.0 : FMath::Pow(130 / M, 1.4)) * Dt, 2.0); // 130 m-dən sonra adamı seçmək çətindir
			if (A >= 1) {
				double Mq = M;
				if (bDeste && bGizli && !bAtesIcaze) // hərə öz hədəfini götürür
					for (ACanli *Y : Hami(GetWorld()))
						if (const AEsger *Ye = Cast<AEsger>(Y); Ye && Ye != this && Ye->bDeste && Ye->bGorur && Ye->Hedef == D) Mq += 400;
				if (Mq < Ym) Ym = Mq, Yax = D;
			} else if (A > .45 && Hl == NOVBE) {
				Baxis = Yaw(Q);
				Xeber(Q, 30);
			}
		}
		if (A > 0) Gorme.Add(D, A);
		else Gorme.Remove(D);
	}
	bGorur = Yax != nullptr;
	if (!Yax) return;
	if (Hedef != Yax) NisanT = 0;
	const bool bYeni = Vaxt() - SonVaxt > 6;
	Hedef = Yax;
	SonYer = Yax->Ayaq();
	bSonYer = true;
	SonVaxt = GorVaxt = Vaxt();
	if (!bDeste && Hl != DOYUS) {
		Hl = DOYUS;
		Kec(YOX, 0);
		Mv = FMovqe();
	}
	if (Fz == YOXLA) Kec(DIKS, Ixtiyari(.1, .25));
	if (bYeni || Vaxt() - XeberT > 4) { // səslə xəbər verir
		XeberT = Vaxt();
		for (ACanli *K : Hami(GetWorld()))
			if (AEsger *E = Cast<AEsger>(K); E && E != this && E->Teref == Teref && !E->bGorur && E->Mes(Ayaq()) < 32) E->Xeber(SonYer, 2.5);
	}
	if (bYeni && bDeste) {
		static const TCHAR *T[8] = { TEXT("şimalda"), TEXT("şimal-şərqdə"), TEXT("şərqdə"), TEXT("cənub-şərqdə"), TEXT("cənubda"), TEXT("cənub-qərbdə"), TEXT("qərbdə"), TEXT("şimal-qərbdə") };
		const double Yw = FMath::Fmod(Yaw(SonYer) + 90 + 720 + 22.5, 360.0); // Unreal -Y = şimal
		ATaktikiOyun::Mesaj(this, FString::Printf(TEXT("Düşmən %s, %d m"), T[int32(Yw / 45) % 8], FMath::RoundToInt32(Ym / 5) * 5), Ad);
	}
}
void AEsger::QumbaradanQac() {
	if (Fz == QACQ || Fz == AT || bKor) return;
	for (const auto &Q : AQumbara::Hami()) {
		const FVector V = (GetActorLocation() - Q->GetActorLocation()) / METR;
		if (V.Size() > 7.5 || Q->T > 3.3 || Q->Suret().Size() > 7 || !Bosdur(Goz(), Q->GetActorLocation() + FVector(0, 0, 10))) continue;
		Axt = Ayaq() + (V * FVector(1, 1, 0)).GetSafeNormal().RotateAngleAxis(Qauss(0, 23), FVector::UpVector) * 800;
		Yol.Reset();
		Kec(QACQ, FMath::Max(Q->T + .3, 1.0));
		Govde.diksin(.7);
		if (bDeste) ATaktikiOyun::Mesaj(this, TEXT("Qumbara!"), Ad);
		return;
	}
}

// ---------- əsas dövr ----------
void AEsger::Tick(float Dt) {
	const FUzunIs Uz_(TEXT("əsgər kadrı"));
	Super::Tick(Dt);
	if (!Server()) {
		UzaqTick(Dt);
		return;
	}
	if (bIcerde) { // texnikanın içində
		if (const AActor *M = MinikA.Get()) SetActorLocation(M->GetActorLocation() + FVector(0, 0, 120), false, nullptr, ETeleportType::TeleportPhysics);
		return;
	}
	Beden.Yenile(Dt);
	BedenYay(Dt);
	if (Ds.Hal) { // paraşütlə enir
		if (!Beden.bOlu && !Yixilib()) {
			if (const ACanli *O = Lider(GetWorld()); O && Teref == 0) { // komandirin yanına enməyə çalışır
				const FVector Y = FRotator(0, -GetActorRotation().Yaw, 0).RotateVector((O->GetActorLocation() - GetActorLocation()) * FVector(1, 1, 0));
				Ds.Idare = Y.Size2D() > 1500 ? FVector2D(Y.Y, Y.X).GetSafeNormal() : FVector2D::ZeroVector;
			}
			DesantIsi(Dt);
			Govde.hazir = true;
			Poza(0, 0, false, GetActorRotation().Yaw, Dt);
			return;
		}
		if (AActor *P = Cast<AActor>(Ds.Pr.Get())) P->Destroy();
		Ds.Hal = 0;
	}
	Basqi = FMath::Max(Basqi - Dt * .35, 0.0);
	if (Beden.bOlu) {
		if (!Yixilib()) Yixil(FVector::ZeroVector, 3, Merkez() / METR);
		SetActorTickEnabled(false);
		return;
	}
	if (Yixilib()) {
		Net.Hal = uint8(Hl);
		return;
	}
	if (Beden.bHussuz) {
		Hl = YERDE;
		Yixil(FVector::ZeroVector, 3, Merkez() / METR);
		return;
	}
	bNis = false;
	Govde.hazir = false;
	Govde.baxilan = INFINITY;
	BaxT -= Dt;
	if (BaxT <= 0) {
		BaxT = .2;
		Bax(.2);
		QumbaradanQac();
	}
	FVector Ist = Dusun(Dt);
	DronaBax(Dt, Ist);
	TexnikayaBax(Dt, Ist);
	// ilişib: getmək istəyir, yerindən tərpənmir. Yana addım atır, yolu təzədən axtarır, alınmasa maneəni keçir
	if (FVector::Dist2D(TixYer, Ayaq()) > 250) TixYer = Ayaq(), TixSay = 0;
	const double Esl = FVector::Dist2D(TixSon, Ayaq()) / FMath::Max(Dt, .001);
	TixSon = Ayaq();
	TixT = Ist.Size2D() > .6 && FMath::Min(Esl, GetVelocity().Size2D()) < 30 ? TixT + Dt : FMath::Max(TixT - Dt * 3, 0.0);
	if (YanT > 0) {
		if ((YanT -= Dt) <= 0) YolHedef = FVector(1e9);
		Ist = FRotator(0, 80 * YanI, 0).RotateVector(Ist);
	} else if (TixT > 1.1) {
		TixT = 0;
		YanT = .7;
		YanI = -YanI;
		bool bYaxin = false;
		for (const ACanli *K : Hami(GetWorld())) bYaxin |= K->bOyuncu && Mes(K->Ayaq()) < 14;
		if (++TixSay > 4 && !bYaxin && Yol.IsValidIndex(Yi)) {
			TixSay = 0;
			SetActorLocation(Yol[FMath::Min(Yi + 1, Yol.Num() - 1)] + FVector(0, 0, 92), false, nullptr, ETeleportType::TeleportPhysics);
			UE_LOG(LogTaktiki, Display, TEXT("əsgər ilişmişdi: (%.1f, %.1f)"), TixYer.X / METR, TixYer.Y / METR);
		}
	}
	// nişan bucağı
	double M = 0;
	if (bTex) {
		const FRotator R = (TexH->Merkez() - Goz()).Rotation();
		Baxis = R.Yaw;
		M = FMath::DegreesToRadians(R.Pitch);
		bNis = true;
	} else if (bDrn) {
		const FRotator R = (Drn->GetActorLocation() - Goz()).Rotation();
		Baxis = R.Yaw;
		M = FMath::DegreesToRadians(R.Pitch);
	} else if (bNis && bSonYer) {
		const ACanli *D = bGorur ? Hedef.Get() : nullptr;
		const FVector V = (D ? D->Merkez() : (BasdirT > 0 ? BasdirYer : SonYer + FVector(0, 0, 100))) - Goz();
		Baxis = V.Rotation().Yaw;
		M = FMath::DegreesToRadians(V.Rotation().Pitch);
	}
	Meyl = FMath::Lerp(Meyl, M, FMath::Clamp(Dt * 9.0, 0.0, 1.0));
	Ates(Dt);
	if (FYara *Y = Beden.Sarinacaq(); Y && Basqi < .2 && !bGorur && (Fz == YOX || Fz == GIZLI) && (SariT += Dt) > 5) {
		Beden.Sari(*Y);
		SariT = 0;
	}
	// yoldaşların içindən keçməmək üçün ayrılma
	for (const ACanli *K : Hami(GetWorld())) {
		if (K == this || !K->Sagdir()) continue;
		const FVector V = (GetActorLocation() - K->GetActorLocation()) * FVector(1, 1, 0);
		const double L = V.Size() / METR;
		if (L < .95 && L > .01) Ist += V / (L * METR) * (.95 - L) * 1.4;
	}
	// hərəkət
	double Hd = Ist.Size2D();
	UCharacterMovementComponent *Mc = GetCharacterMovement();
	if (const AMuhit *Mt = AMuhit::Al(GetWorld()); Mt && Mt->Suda(Ayaq())) Hd = FMath::Min(Hd, 1.7);
	if (Hd > .1) { // yana və geri gedən yavaşdır
		const double Cs = FMath::Cos(FMath::DegreesToRadians(Ferq(GetActorRotation().Yaw, Ist.Rotation().Yaw)));
		Hd *= .85 + .15 * Cs;
	}
	// ətalət: 0.5-0.7 saniyəyə sürət yığır, iki addıma dayanır, qaçanda yerindəcə istiqamət dəyişmir
	Mc->MaxWalkSpeed = float(FMath::Max(Hd, .05) * METR);
	Mc->MaxAcceleration = float(FMath::Clamp(760 - Silah.kutle * 22, 560.0, 720.0));
	Mc->GroundFriction = 4.5f;
	Mc->BrakingFrictionFactor = .5f;
	Mc->BrakingDecelerationWalking = 560;
	if (Hd > .1) AddMovementInput(Ist.GetSafeNormal2D(), 1);
	const double Hz = GetVelocity().Size2D() / METR;
	// dayananda əvvəl göz, baş və silah dönür; fərq böyüyəndə ayaqlar yerini dəyişir
	const double Ry = GetActorRotation().Yaw, F = FMath::Abs(Ferq(Ry, Baxis));
	if (Hz > .5 || F > 35) bDon = true;
	else if (F < 4) bDon = false;
	if (bDon) SetActorRotation(FRotator(0, FMath::FixedTurn(Ry, Baxis, Dt * (Hz > .5 || bNis ? 344 : 195) * FMath::Clamp(FMath::DegreesToRadians(F) * 1.6, .25, 1.0)), 0));
	if ((AddimM += Hz * Dt) > (Hz > 3.6 ? 1.45 : .74) && Hz > .5) {
		AddimM = 0;
		Ses::Cal(this, TEXT("addimb"), Ayaq(), Hz > 3.6 ? -4 : -13, 2.2);
	}
	Govde.durus = gd::move_toward(Govde.durus, Durus, Dt * (Durus < 2 && Govde.durus <= 1 ? 2.4 : 1.5));
	if (Govde.surgu_u >= 0 && (Govde.surgu_u += Dt * Silah.tempo / 60.0) > 1) Govde.surgu_u = -1;
	Govde.doldur_u = DoldurT > 0 ? 1 - DoldurT / DoldurM() : -1;
	Govde.boru_bos = Silah.Dq == EDaraq::Raket && Daraq <= 0;
	Poza(Hz, Meyl, bNis && Hz < 3.6, Baxis, Dt);
	NetYaz();
	const AMuhit *Mh = AMuhit::Al(GetWorld());
	Fener->SetVisibility(bFenerli && Mh && Mh->Gecedir() && Hl != DOYUS);
	LzNov = bCihaz && Mh && Mh->Gecedir() && bNis ? 2 : 0;
}

FVector AEsger::Dusun(double Dt) {
	DusT -= Dt;
	FzT -= Dt;
	BasdirT -= Dt;
	if (ZonaT > 0 && Hl != YERDE && Hl != GIROV) { // zərbə zonasından qaçır
		ZonaT -= Dt;
		Durus = 0;
		if (Mes(ZonaP) > 1.5) return Yeri(ZonaP, 5.8);
	} else if (UzanT > 0 && Hl != YERDE && Hl != GIROV) {
		UzanT -= Dt;
		Durus = 2;
		return FVector::ZeroVector;
	}
	switch (Hl) {
		case IZLE:
		case DUR:
		case GET: return Dost(Dt);
		case GIROV: return GirovHal();
		case NOVBE: return Novbe();
		case SUBHE: return Subhe();
		case DOYUS:
			// dalğa dayanmır: uzaqdan gələn atəş səsinə görə divarın dalında gözləmir
			if (bHucum && (Vaxt() - SonVaxt > 9 || (!bGorur && Vaxt() - GorVaxt > 9 && Mes(HucumYer) > 30)) && Basqi < .3 && (Fz == GIZLI || Fz == YOXLA || Fz == DIKS)) {
				Hl = NOVBE;
				Kec(YOX, 0);
				YolHedef = FVector(1e9);
				return FVector::ZeroVector;
			}
			if (Vaxt() - SonVaxt > 55) {
				Hl = SUBHE;
				Axt = SonYer;
				Kec(YOXLA, 14);
				return FVector::ZeroVector;
			}
			return Doyus(Dt);
		default: return FVector::ZeroVector;
	}
}

FVector AEsger::Novbe() {
	Durus = 0;
	if (bHucum) {
		Govde.hazir = true;
		if (Mes(HucumYer) < 7) {
			if (DusT <= 0) {
				DusT = Ixtiyari(3, 7);
				Baxis = EvYaw + Ixtiyari(-90, 90);
			}
			Durus = 1;
			return FVector::ZeroVector;
		}
		return Yeri(HucumYer + FVector((Sira % 5 - 2) * 160, (Sira % 3 - 1) * 160, 0), 3.3 + .15 * (Sira % 4));
	}
	if (Marsrut.Num() < 2) {
		if (!bSabit && Mes(Ev) > 1.4) return Yeri(Ev, 1.3);
		if (DusT <= 0) {
			DusT = Ixtiyari(6, 14);
			Baxis = EvYaw + Ixtiyari(-63, 63);
		}
		return FVector::ZeroVector;
	}
	if (DusT > 0) return FVector::ZeroVector;
	if (Mes(Marsrut[Mi]) < 1.2) {
		Mi = (Mi + 1) % Marsrut.Num();
		DusT = FMath::FRand() < .7 ? Ixtiyari(3, 11) : 0;
	}
	return Yeri(Marsrut[Mi], 1.32 + .05 * (Sira % 3));
}

FVector AEsger::Subhe() {
	const double Yas = Vaxt() - SonVaxt;
	Govde.hazir = true;
	Durus = 0;
	switch (Fz) {
		case YOX:
			Baxis = Yaw(SonYer);
			Durus = 1;
			Kec(DIKS, Ixtiyari(.4, 1.1));
			Mv = bSabit ? FMovqe() : MovqeTap(Ayaq(), 11);
			break;
		case DIKS:
			Durus = 1;
			Baxis = Yaw(SonYer);
			if (FzT <= 0) Kec(Mv ? QAC : GIZLI, Mv ? 7 : Ixtiyari(3, 6));
			break;
		case QAC:
			if (Mes(Mv.Yer) < .6 || FzT <= 0) {
				Kec(GIZLI, Ixtiyari(3, 9));
				return FVector::ZeroVector;
			}
			return Yeri(Mv.Yer, 4.4);
		case GIZLI:
			Durus = FMath::Fmod(Vaxt() + Sira, 5.0) < 2.5 ? 1 : 0;
			Baxis = Yaw(SonYer) + FMath::Sin(Vaxt() * .5 + Sira) * 28;
			if (FzT <= 0) {
				Axt = SonYer;
				Kec(Sira % 2 == 0 && !bSabit ? YOXLA : GIZLI, Sira % 2 == 0 ? 45 : Ixtiyari(4, 9));
			}
			if (Yas > 34 && Fz != YOXLA) {
				Hl = NOVBE;
				Kec(YOX, 0);
			}
			break;
		case YOXLA:
			if (bSabit || Yas > 60 || FzT <= 0) {
				Hl = NOVBE;
				Kec(YOX, 0);
				return FVector::ZeroVector;
			}
			if (DusT > 0) return FVector::ZeroVector;
			if (Mes(Axt) < 2.5) {
				DusT = Ixtiyari(1.5, 3.5);
				Axt = SonYer + FVector(Ixtiyari(-11, 11), Ixtiyari(-11, 11), 0) * METR;
				return FVector::ZeroVector;
			}
			if (FMath::FRand() < .004f) DusT = Ixtiyari(.8, 2.0);
			return Yeri(Axt, 1.75);
		default: Kec(YOX, 0);
	}
	return FVector::ZeroVector;
}

FVector AEsger::Doyus(double Dt) {
	const FVector Dayan = FVector::ZeroVector;
	const double Yas = Vaxt() - SonVaxt, Uz = Mes(SonYer);
	Govde.hazir = Fz != QAC;
	if ((Fz != QAC && Fz != YOXLA) || bGorur) Baxis = Yaw(SonYer);
	if (bGorur && Uz < 9 && (Fz == QAC || Fz == GIZLI || Fz == PIK || Fz == YOXLA || Fz == QAYIT)) Kec(ACIQ, 1.6);
	switch (Fz) {
		case AT: // qumbara atır
			Durus = 0;
			Govde.hazir = false;
			if (1.35 - FzT > .62 && !bAtildi) {
				bAtildi = true;
				Qum--;
				AQumbara::At(this, Goz() + GetActorRotation().RotateVector(FVector(35, 20, 25)), Qv, false);
			}
			if (FzT <= 0) Kec(Mv ? QAYIT : DIKS, .5);
			return Dayan;
		case QACQ: // qumbaradan qaçır
			Durus = 0;
			if (FzT <= 0) {
				Kec(DIKS, .2);
				return Dayan;
			}
			if (Mes(Axt) < 1) {
				Durus = 2;
				return Dayan;
			}
			return Yeri(Axt, 5.6);
		case YOX:
			Kec(DIKS, Ixtiyari(.10, .40));
			Govde.diksin(.6);
			break;
		case DIKS:
			Durus = Basqi > .4 ? 1 : 0;
			if (FzT <= 0) Qerar();
			break;
		case QAC: {
			const double D = Mes(Mv.Yer);
			Durus = 0;
			if (D < .6) {
				Durus = 1;
				Kec(GIZLI, Ixtiyari(.35, 1.2) + Basqi * .8);
				return Dayan;
			}
			if (FzT <= 0) {
				Qerar();
				return Dayan;
			}
			if (FMath::Abs(Ferq(GetActorRotation().Yaw, Yaw(SonYer))) < 75) Govde.baxilan = gd::GdYaw(Yaw(SonYer));
			return Yeri(Mv.Yer, D > 2.2 ? 5.3 : 3.4);
		}
		case GIZLI:
			Durus = 1;
			if ((GozT -= Dt) <= 0) {
				GozT = .6;
				if (!bSabit && Acigam(.6)) {
					Qerar();
					return Dayan;
				}
			}
			if (QumbaraHazir(Uz, Yas)) return Dayan;
			if (Daraq < Silah.daraq * .45) Doldur();
			if (FzT <= 0 && DoldurT <= 0) {
				if (Basqi > .8) {
					FzT = Ixtiyari(.4, .9);
					return Dayan;
				}
				if (!bDeste && !bSabit && Yas > 11 && Sira % 3 != 2) {
					Axt = SonYer;
					Kec(YOXLA, 30);
					return Dayan;
				}
				if (!Mv || (!bSabit && PikSay >= PikMaks)) {
					PikMaks = FMath::RandRange(1, 4);
					Qerar();
					return Dayan;
				}
				if (Mv.Tip == M_GOZLE) {
					PikSay++;
					FzT = Ixtiyari(2, 5);
					return Dayan;
				}
				PikD = Mv.Tip == M_YAN && FMath::FRand() < .6 ? 1 : 0;
				Kec(PIK, 1.5);
			}
			return Mv ? Addimla(Mv.Yer, 1.5) : Dayan;
		case PIK:
			Durus = PikD;
			bNis = true;
			if (Mes(Mv.Pik) < .16 || FzT <= 0) {
				Kec(ATES, Ixtiyari(1.5, 3.2));
				return Dayan;
			}
			return Addimla(Mv.Pik, 1.8);
		case ATES:
			Durus = PikD;
			bNis = true;
			if (bGorur && Basqi < .3 && FzT < .3 && FMath::FRand() < Dt * 3) FzT += .7;
			if (Basqi > .85 || Daraq <= 0 || (FzT <= 0 && Salvo == 0)) {
				PikSay++;
				Kec(QAYIT, 1.6);
			}
			break;
		case QAYIT:
			Durus = 1;
			if (!Mv) {
				Qerar();
				return Dayan;
			}
			if (Mes(Mv.Yer) < .2 || FzT <= 0) {
				Kec(GIZLI, Ixtiyari(.6, 2.0) + Basqi * 1.2);
				return Dayan;
			}
			return Addimla(Mv.Yer, 2.3);
		case ACIQ: // örtük yoxdur: diz üstə atır
			bNis = true;
			Durus = Uz < 12 ? 0 : 1;
			if (Daraq <= 0) Doldur();
			if (FzT <= 0 && Salvo == 0 && DoldurT <= 0) Qerar();
			break;
		case YOXLA:
			Durus = 0;
			if (FzT <= 0) {
				Kec(Mv ? GIZLI : DIKS, .5);
				return Dayan;
			}
			if (DusT > 0) return Dayan;
			if (Mes(Axt) < 2.2) {
				DusT = Ixtiyari(.9, 2.2);
				Axt = SonYer + FVector(Ixtiyari(-10, 10), Ixtiyari(-10, 10), 0) * METR;
				return Dayan;
			}
			return Yeri(Axt, 1.8);
	}
	return Dayan;
}

/// Növbəti mövqe: örtük + atəş imkanı + taktikaya uyğun istiqamət
void AEsger::Qerar() {
	Yol.Reset();
	PikSay = 0;
	const FVector P0 = Ayaq();
	if (bSabit) {
		Mv = { M_UST, P0, P0 };
		Kec(GIZLI, Ixtiyari(.4, 1.2));
		return;
	}
	const FVector V = (SonYer - P0) * FVector(1, 1, 0);
	const double Uz = V.Size() / METR;
	FVector Q = P0;
	double R = 15;
	const int32 T = Sira % 3; // 0 basdırma, 1 irəliləmə, 2 yandan dolanma
	if (bDeste) {
		R = 13;
		const FVector Dy = DayaqYer();
		if (Hl == GET) Q += ((EmrYer - P0) * FVector(1, 1, 0)).GetClampedToMaxSize(1400);
		else if (Mes(Dy) > 9) Q = Dy;
	} else if ((T > 0 || bHucum) && Basqi < .9 && Uz > 14 && Hereketde() < 3) {
		const FVector Yn = V.GetSafeNormal();
		Q += (T == 2 ? Yn.RotateAngleAxis(Sira % 2 ? 54 : -54, FVector::UpVector) : Yn) * FMath::Clamp(Uz * .5, 6.0, bHucum && Uz > 80 ? 30.0 : 17.0) * METR;
	}
	Mv = MovqeTap(Q, R);
	if (bHucum && !bDeste && Uz > 45 && Basqi < .9 && (!Mv || FVector::Dist2D(Mv.Yer, SonYer) > (Uz - 4) * METR)) { // açıq çöl, qabaqda örtük yoxdur: hücum dayanmır, qısa qaçışla irəli
		FNavLocation L;
		UNavigationSystemV1 *Nv = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
		if (Nv && Nv->ProjectPointToNavigation(P0 + V.GetSafeNormal().RotateAngleAxis(Ixtiyari(-35, 35), FVector::UpVector) * Ixtiyari(10, 20) * METR, L, FVector(300, 300, 400))) Mv = { M_UST, L.Location, L.Location };
	}
	if (!Mv) Mv = MovqeTap(P0, 24);
	if (!Mv) {
		Kec(ACIQ, Ixtiyari(2.2, 4.5));
		return;
	}
	if (Mes(Mv.Yer) < .9) Kec(GIZLI, Ixtiyari(.4, 1.3));
	else Kec(QAC, Mes(Mv.Yer) / 2.4 + 4);
}

AEsger::FMovqe AEsger::MovqeTap(const FVector &Mr, double R) {
	const FUzunIs Uz_(TEXT("örtük axtarışı"));
	UNavigationSystemV1 *Nv = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (!Nv || !bSonYer) return FMovqe();
	struct FNam { double X; FVector P; };
	TArray<FNam> N;
	const FVector P0 = Ayaq(), Goz2 = SonYer + FVector(0, 0, 150);
	for (int32 I = 0; I < 70; I++) {
		FNavLocation L;
		const FVector2D D = FMath::RandPointInCircle(float(R * METR));
		if (!Nv->ProjectPointToNavigation(Mr + FVector(D.X, D.Y, 0), L, FVector(60, 60, 200))) continue;
		const double Uz = FVector::Dist2D(L.Location, SonYer) / METR;
		double X = -FMath::Max(11 - Uz, 0.0) * .9 - FVector::Dist2D(P0, L.Location) / METR * .16 + FMath::FRand() * 1.6 - (!bDeste && Sira % 3 == 1 ? Uz * .09 : 0) - (bDeste ? FVector::Dist2D(L.Location, Hl == GET ? EmrYer : DayaqYer()) / METR * .16 : 0);
		bool bTut = false;
		for (const ACanli *K : Hami(GetWorld()))
			if (const AEsger *E = Cast<AEsger>(K); E && E != this && E->Sagdir() && E->Teref == Teref && (E->Mes(L.Location) < 1.3 || (E->Mv && FVector::Dist2D(E->Mv.Yer, L.Location) < 170))) bTut = true;
		if (!bTut) N.Add({ X, L.Location });
	}
	N.Sort([](const FNam &A, const FNam &B) { return A.X > B.X; });
	FMovqe En, Eh;
	double Ex = -1e9, EhX = -1e9;
	for (int32 I = 0; I < FMath::Min(N.Num(), 36); I++) {
		const FVector P = N[I].P, A0 = P + FVector(0, 0, 62);
		FHitResult H;
		if (!GetWorld()->LineTraceSingleByChannel(H, A0, Goz2, KANAL_BAXIS)) continue;
		const double Ara = FVector::Dist(A0, H.ImpactPoint) / METR;
		double X = N[I].X - FMath::Max(Ara - 1.6, 0.0) * 1.1; // örtük bədənin yanında olmalıdır
		if (X < Ex) continue;
		FMovqe M;
		if (Bosdur(Goz2, P + FVector(0, 0, 152))) {
			M = { M_UST, P, P };
			X += .6;
		}
		const FVector Yan = FVector::CrossProduct((P - SonYer).GetSafeNormal2D(), FVector::UpVector);
		for (int32 S = -1; S <= 1 && !M; S += 2)
			for (double U : { 75.0, 115.0 }) {
				const FVector Pk = P + Yan * S * U;
				if (Bosdur(P + FVector(0, 0, 90), Pk + FVector(0, 0, 90)) && Bosdur(Goz2, Pk + FVector(0, 0, 145))) {
					M = { M_YAN, P, Pk };
					break;
				}
			}
		if (!M) {
			if (X > EhX && Ara < 2.6) {
				EhX = X;
				Eh = { M_GOZLE, P, P };
			}
			continue;
		}
		Ex = X;
		En = M;
	}
	return En ? En : Eh;
}

// ---------- hərəkət ----------
FVector AEsger::Addimla(const FVector &P, double Hiz) const {
	const FVector D = (P - Ayaq()) * FVector(1, 1, 0) / METR;
	const double M = D.Size();
	return M < .10 ? FVector::ZeroVector : D / M * FMath::Min(Hiz, M * 5);
}
FVector AEsger::Yeri(const FVector &P, double Hiz) {
	const FVector P0 = Ayaq();
	if (!Yol.Num() && Vaxt() < YolBosT && FVector::Dist(YolHedef, P) < 120) return FVector::ZeroVector; // ora yol yoxdur: yamaca qarşı yerində qaçmır
	if (FVector::Dist(YolHedef, P) > 120 || !Yol.Num()) {
		const FUzunIs Uz_(TEXT("yol axtarışı"));
		YolHedef = P;
		Yol.Reset();
		Yol = YolTap(GetWorld(), P0, P, this);
		Yi = 0;
		if (Yol.Num() < 2) {
			if (Mes(P) > 25 && ADunya::Al(this)) {
				Yol.Reset();
				YolBosT = Vaxt() + Ixtiyari(2.5, 4);
				return FVector::ZeroVector;
			}
			Yol = { P0, P };
		}
	}
	while (Yi + 1 < Yol.Num() && Mes(Yol[Yi]) < .45 + Hiz * .05) Yi++;
	const FVector D0 = (Yol[Yi] - P0) * FVector(1, 1, 0) / METR;
	const double M = D0.Size();
	const bool bSon = Yi == Yol.Num() - 1;
	if (bSon && M < .3) {
		Yol.Reset();
		if (Mes(P) > 3) YolBosT = Vaxt() + Ixtiyari(2.5, 4); // yol yarımçıq idi
		return FVector::ZeroVector;
	}
	FVector D = D0 / FMath::Max(M, .01);
	const FVector H = GetVelocity() * FVector(1, 1, 0) / METR;
	double K = 1;
	if (H.Size() > 1.2) { // istiqamət tədricən dəyişir, döngədə yavaşıyır
		const double A = Ferq(H.Rotation().Yaw, D.Rotation().Yaw);
		K = FMath::Clamp(1.25 - FMath::DegreesToRadians(FMath::Abs(A)) * .55, .35, 1.0);
		if (M > 1) D = FRotator(0, H.Rotation().Yaw + FMath::Clamp(A, -18.0, 18.0), 0).Vector();
	}
	if (!bNis) Baxis = D.Rotation().Yaw;
	if (bSon) K = FMath::Min(K, FMath::Clamp(M * .8, .35, 1.0));
	return D * Hiz * K * FMath::Clamp(Beden.Ayaq, .2, 1.0) * FMath::Lerp(.6, 1.0, Beden.Gucu());
}

// ---------- atəş ----------
/// Qumbaraatan boşdursa və ya düşmən çox yaxındırsa qısa avtomata keçir
void AEsger::EhtiyatSilah() {
	Silah = Silahlar::S(Teref == 0 ? TEXT("MP5A3") : TEXT("AKS-74U"));
	SilahNo = Silahlar::No(Silah.Ad);
	SilahQur(GetCapsuleComponent(), false);
	Govde.boru_bos = false;
	Daraq = Silah.daraq;
	AtesT = 1.2;
	Salvo = 0;
}
double AEsger::DoldurM() const { return Silah.Tek() ? 5.2 : FMath::Max(3.4, Silah.bos + .6); }
double AEsger::AtesM() const {
	if (Silah.Optikali()) return Silah.bSusqun ? 250 : 620;
	switch (Silah.Sinif) {
		case ESinif::Ov: return 42;
		case ESinif::Tapanca: return 60;
		case ESinif::Pp: return 130;
		case ESinif::Pulemyot: return 330;
		case ESinif::Agir: return 190;
		default: return 230;
	}
}
void AEsger::Doldur() {
	if (DoldurT > 0 || Daraq >= Silah.daraq || (Silah.Sinif == ESinif::Agir && Raket <= 0)) return;
	if (Silah.Sinif == ESinif::Agir) Raket--;
	DoldurT = DoldurM();
	Salvo = 0;
	Ses::Cal(this, TEXT("daraq_cix"), Goz(), -4, 3);
}
void AEsger::Ates(double Dt) {
	AtesT = FMath::Max(AtesT - Dt, -Dt);
	if (DoldurT > 0) {
		if ((DoldurT -= Dt) <= 0) {
			Daraq = Silah.daraq;
			Ses::Cal(this, TEXT("daraq_otur"), Goz(), -4, 3);
		}
		return;
	}
	if (Daraq <= 0) {
		if (Silah.Sinif == ESinif::Agir && Raket <= 0) EhtiyatSilah();
		else Doldur();
		return;
	}
	if (!bDrn && (!bNis || Fz == PIK || !bSonYer || (bDeste && !bAtesIcaze))) {
		if (bDeste && bGorur && !bAtesIcaze) NisanT = FMath::Min(NisanT + Dt, 3.0); // atəşi saxlayır, amma hədəfi nişandadır
		else if (!bNis) NisanT = FMath::Max(NisanT - Dt, 0.0);
		Salvo = 0;
		return;
	}
	FVector Nk, Hz = FVector::ZeroVector;
	double Gen = 0;
	const ACanli *D = bGorur ? Hedef.Get() : nullptr;
	if (bTex) {
		NisanT += Dt;
		Nk = TexH->Merkez();
		Hz = TexH->SuretV();
		Gen = .003;
	} else if (D && D->Sagdir()) {
		NisanT += Dt;
		Nk = D->Merkez();
		Hz = D->GetVelocity() / METR;
		if (!Bosdur(Goz(), Nk)) Nk = D->Goz() - FVector(0, 0, 6);
	} else if (bDrn) {
		Nk = Drn->GetActorLocation();
		Hz = Drn->V;
		Gen = .006;
		NisanT += Dt;
	} else if (bDeste && BasdirT > 0) { // komandirin göstərdiyi yerə
		Nk = BasdirYer;
		Gen = .012;
		NisanT = 1;
	} else if (Vaxt() - SonVaxt < 6) { // basdırma atəşi: son gördüyü yerə
		Nk = SonYer + FVector(0, 0, 90);
		Gen = .014;
		NisanT += Dt;
	} else {
		Salvo = 0;
		return;
	}
	const FVector G = (Goz() - FVector(0, 0, 8)) / METR, V = Nk / METR - G;
	const double M = V.Size();
	if (M > (bTex ? 300 : AtesM() * (Teref == 0 ? 1.4 : 1.0))) return;
	if (Silah.Mermi != EMermi::Gulle) { // yaxında, girov və ya yoldaş yanında atmır
		if (M < 20) {
			EhtiyatSilah();
			return;
		}
		for (const ACanli *K : Hami(GetWorld()))
			if (K != this && K->Sagdir() && K->Teref == Teref && FVector::Dist(K->Merkez(), Nk) < 1100) return;
	}
	const double Ly = gd::UeYaw(Govde.lule_yaw(gd::GdYaw(GetActorRotation().Yaw)));
	if (FMath::Abs(Ferq(Ly, V.Rotation().Yaw)) > FMath::RadiansToDegrees(.09 + .8 / FMath::Max(M, 4.0)) || Govde.nk < .75 || AtesT > 0 || (Salvo == 0 && NisanT < .30 + M / 260)) return;
	if (Salvo == 0) {
		for (const ACanli *K : Hami(GetWorld())) { // yoldaş xətdədirsə atmır
			if (K == this || K->Teref != Teref || !K->Sagdir()) continue;
			const FVector Km = K->Merkez() / METR, Q = FMath::ClosestPointOnSegment(Km, G, Nk / METR);
			if (FVector::Dist(Q, Km) < .8 && FVector::Dist(Q, Nk / METR) > 1.5) {
				AtesT = .4;
				return;
			}
		}
		if (Gen > 0 && !bDrn && !Bosdur(G * METR, (G + V.GetSafeNormal() * FMath::Min(M, 3.0)) * METR)) {
			AtesT = .5;
			return;
		}
		SalvoM = Silah.surgulu || !Silah.avto ? 1 : Silah.Sinif == ESinif::Pulemyot ? FMath::RandRange(5, Gen > 0 ? 14 : 9) : M < 45 ? FMath::RandRange(3, 6) : (M < 130 ? FMath::RandRange(2, 4) : FMath::RandRange(1, 2));
	}
	static const double DAYAQ[3] = { 1.0, .75, .5 };
	const FUcus U = Ucus(Silah.Patron, M);
	FVector Yon = (Nk / METR + Hz * U.T + FVector(0, 0, FMath::Abs(U.Dusme)) - G).GetSafeNormal();
	double X = ((bDeste ? .0034 : .0068) + (bDeste ? .010 : .020) * FMath::Exp(-NisanT * .7)) / Bacariq * (Silah.Optikali() ? .30 : 1.0);
	if (!bDeste) X += FMath::Max(M - 150, 0.0) * 1.1e-5; // uzaq məsafədə nişan səhvi artır
	if (bDrn) X += .013; // başının üstündəki kiçik hədəf
	X = (X + .014 * Basqi + Gen) * FMath::Lerp(2.2, 1.0, Beden.Gucu()) * (2 - Beden.Qol) * (1 + (Silah.Sinif == ESinif::Pulemyot ? .09 : .22) * Salvo) * DAYAQ[Durus];
	X += GetVelocity().Size2D() / METR * .004;
	const FVector Sag = FVector::CrossProduct(FVector::UpVector, Yon).GetSafeNormal();
	Yon = (Yon + Sag * Qauss(0, X) + FVector::UpVector * (Qauss(0, X * .8) + .0016 * Salvo)).GetSafeNormal();
	const FVector Ag = G + Yon * .55;
	const bool bIz = Daraq % 4 == 0;
	FVector Vg = Yon;
	if (Silah.Mermi != EMermi::Gulle) {
		AMermi::At(this, Ag, Yon, Silah);
		if (Silah.Mermi == EMermi::Raket) AMermi::ArxaQaz(this, SilahYeri().TransformPosition(gd::UeP(Govde.hisse.gilz)) / METR, Yon);
	} else {
		Vg = Yon * Balistika::Patron(Silah.Patron).V0 * Qauss(1, .008);
		GetWorld()->GetSubsystem<UGulleSistemi>()->At(Ag, Vg, Silah.Patron, this, bIz);
	}
	Govde.atis();
	LuleIsti += .02;
	if (Silah.surgulu || Silah.bPompa) Govde.surgu_u = 0;
	if (AEffekt *F = AEffekt::Al(this)) {
		if (!Silah.bSusqun) F->AgizAlovu(Agiz() / METR, Yon, false);
		FTransform Gt = SilahYeri();
		Gt.SetLocation(Gt.TransformPosition(gd::UeP(Govde.hisse.gilz)));
		if (*Silah.GilzAd) F->Gilz(Gt, Sag * (Govde.hisse.gilz.x < -.004 ? -1 : 1) * Ixtiyari(2.2, 3.4) - Yon * Ixtiyari(-.4, .8) + FVector(0, 0, Ixtiyari(1, 1.9)), Silah.GilzAd);
	}
	Ses::Ates(this, Ag * METR, false, Silah.Ses, Silah.SesTz, Silah.SesDb);
	for (ACanli *K : Hami(GetWorld()))
		if (AEsger *E = Cast<AEsger>(K); E && E->Teref != Teref && !E->bDeste) E->SesEsitdi(Ayaq(), Silah.bSusqun ? 40 : 420);
	ATaktikiOyun::AtisYay(this, SilahNo, Silah.bSusqun, Ag, Vg, bIz);
	Daraq--;
	if (++Salvo >= SalvoM || Daraq <= 0) {
		Salvo = 0;
		AtesT = FMath::Max(Ixtiyari(.35, .95) + M / 420, Silah.surgulu || Silah.bPompa ? 60.0 / Silah.tempo + .4 : 0.0);
	} else {
		AtesT += 60.0 / Silah.tempo;
	}
}

// ---------- qumbara ----------
int32 AEsger::Hereketde() const {
	int32 N = 0;
	for (const ACanli *K : Hami(GetWorld()))
		if (const AEsger *E = Cast<AEsger>(K)) N += E != this && E->Teref == Teref && E->Fz == QAC && E->Doyuscu() && E->Mes(Ayaq()) < 40;
	return N;
}
/// 38° bucaqla atış, sürət məsafədən hesablanır; yoldaş yaxındadırsa və ya tavan varsa atmır
bool AEsger::QumbaraHazir(double Uz, double Yas) {
	if (Qum <= 0 || Uz < 13 || Uz > 33 || Yas > 7 || Vaxt() - SonQ < 11 || (bDeste && !bAtesIcaze)) return false;
	for (const ACanli *K : Hami(GetWorld()))
		if (K->Teref == Teref && K->Sagdir() && FVector::Dist(K->Ayaq(), SonYer) < 1100) return false;
	const FVector A = Goz() / METR + FVector(0, 0, .25), D = SonYer / METR - A;
	const double X = D.Size2D() * .93, B = .663, Pay = 2 * FMath::Square(FMath::Cos(B)) * (X * FMath::Tan(B) - D.Z);
	if (Pay <= 0) return false;
	const double V = FMath::Sqrt(9.81 * X * X / Pay);
	if (V > 21) return false;
	Qv = D.GetSafeNormal2D() * V * FMath::Cos(B) + FVector(Qauss(0, .5), Qauss(0, .5), V * FMath::Sin(B) + Qauss(0, .3));
	FVector O = A, W = Qv; // yolun ilk yarısı boşdurmu
	for (int32 I = 0; I < 5; I++) {
		const FVector N = O + W * .22;
		W.Z -= 9.81 * .22;
		if (!Bosdur(O * METR, N * METR)) return false;
		O = N;
	}
	SonQ = Vaxt();
	bAtildi = false;
	Baxis = Yaw(SonYer);
	Kec(AT, 1.35);
	TekHereket(gd::K_AT);
	if (bDeste) ATaktikiOyun::Mesaj(this, TEXT("Qumbara atıram!"), Ad);
	return true;
}

// ---------- bizim dəstə ----------
void AEsger::Emr(EHal H, const FVector &P) {
	if (!Doyuscu() && !bAzad) return;
	if (Hl == YERDE) return;
	Hl = H;
	EmrYer = P;
	SonHal = NOVBE; // yenidən qurulsun
	YolHedef = FVector(1e9);
}
void AEsger::Basdirma(const FVector &P, double San) {
	BasdirYer = P;
	BasdirT = San;
	SonYer = P - FVector(0, 0, 40);
	bSonYer = true;
	SonVaxt = Vaxt();
}
void AEsger::AzadEt() {
	bAzad = true;
	Hl = IZLE;
	SonHal = NOVBE;
	Durus = 0;
}
FVector AEsger::DayaqYer() const {
	const ACanli *O = Lider(GetWorld());
	return Hl == IZLE && O ? O->Ayaq() : TutYer;
}
FVector AEsger::GirovHal() {
	Durus = 1;
	return FVector::ZeroVector;
}
FVector AEsger::Dost(double Dt) {
	const ACanli *O = Lider(GetWorld());
	if (!O) return FVector::ZeroVector;
	Govde.hazir = true;
	if (Hl != SonHal) {
		SonHal = Hl;
		Mv = FMovqe();
		Kec(YOX, 0);
		if (Hl == DUR) TutYer = Ayaq();
	}
	if (Fz == QACQ || Fz == AT) return Doyus(Dt);
	if (BasdirT > 0 && !bGorur) {
		SonYer = BasdirYer - FVector(0, 0, 40);
		SonVaxt = Vaxt();
	}
	if (bGirov) { // xilas edilmiş girov: atəş açılanda çömbəlir, qalan vaxt komandirin arxasınca gedir
		if (Basqi > .6) {
			Durus = 1;
			return FVector::ZeroVector;
		}
	} else {
		if (bTibbci && Basqi < .6 && !(bGorur && bAtesIcaze))
			if (ACanli *X = Yarali()) return Mualice(X, Dt);
		if (bBirlikde && bGorur) { // komandirin atəşi ilə birlikdə: yerindən tərpənmədən
			bNis = true;
			Durus = FMath::Max(Durus, 1);
			Baxis = Yaw(SonYer);
			return FVector::ZeroVector;
		}
		const bool bT = bSonYer && ((bGorur && bAtesIcaze) || Basqi > .3 || (bAtesIcaze && Vaxt() - SonVaxt < 7));
		if (Hl == GET && Yerinde(EmrYer, 4)) {
			Hl = SonHal = DUR;
			TutYer = EmrYer;
			ATaktikiOyun::Mesaj(this, TEXT("Mövqedəyəm."), Ad);
		}
		if (bT && (Hl == GET || Mes(DayaqYer()) < (bTemas ? 34.0 : 26.0))) {
			if (!bTemas) {
				bTemas = true;
				Mv = FMovqe();
				Kec(YOX, 0);
			}
			return Doyus(Dt);
		}
		if (bTemas) {
			bTemas = false;
			Mv = FMovqe();
			Kec(YOX, 0);
		}
	}
	if (Hl == GET) {
		Durus = 0;
		return Yeri(EmrYer, 3.4);
	}
	if (bGizli && !bAtesIcaze && bGorur && O->GetVelocity().Size2D() < 120 && Mes(O->Ayaq()) < 22) { // səssiz nişan alır, əmr gözləyir
		bNis = true;
		Durus = FMath::Max(Durus, 1);
		Baxis = Yaw(SonYer);
		return FVector::ZeroVector;
	}
	if (Hl == IZLE) {
		static const double X[4] = { -4.0, 4.0, -7.5, 7.5 }, Z[4] = { 3.5, 4.5, 8.0, 9.0 };
		const int32 I = Sira % 4;
		const FVector Q = bGirov ? O->Ayaq() - O->GetActorForwardVector() * 220 : O->Ayaq() + O->GetActorRotation().RotateVector(FVector(-Z[I], X[I], 0) * METR);
		const double M = Mes(Q), Os = O->GetVelocity().Size2D() / METR;
		bGedir = M > (bGedir ? 1.2 : 3.0);
		if (bGedir) {
			DurT = 0;
			Durus = O->Durus < 2 || M > 12 ? 0 : 2;
			if (O->Durus == 1 && M < 12) Durus = 1;
			return Yeri(Q, Durus == 0 ? FMath::Clamp(Os + (M - 1.5) * .45, 1.3, 5.3) : (Durus == 1 ? 1.7 : .55));
		}
	} else if (!Yerinde(TutYer, 1.5)) {
		Durus = 0;
		return Yeri(TutYer, 2.0);
	}
	// dayananda hərə öz sektoruna baxır, bir azdan diz üstə çökür
	DurT += Dt;
	Durus = Hl == IZLE && O->Durus ? O->Durus : (DurT > 2.5 + Sira ? 1 : 0);
	if (DusT <= 0) {
		static const double Sektor[4] = { -32, 32, -132, 132 };
		DusT = Ixtiyari(4, 9);
		Baxis = O->GetActorRotation().Yaw + Sektor[Sira % 4] + Ixtiyari(-20, 20);
	}
	return FVector::ZeroVector;
}
/// Tibbçi: 60 m-dəki ən yaxın yaralı (komandir daxil)
ACanli *AEsger::Yarali() const {
	ACanli *En = nullptr;
	double M = 60;
	for (ACanli *K : Hami(GetWorld())) {
		if (K == this || K->Teref != Teref || K->Beden.bOlu || !K->Beden.Sarinacaq()) continue;
		const double D = Mes(K->Merkez());
		if (D < M) M = D, En = K;
	}
	return En;
}
FVector AEsger::Mualice(ACanli *X, double Dt) {
	FVector P = X->Merkez();
	P.Z = X->Ayaq().Z;
	if (!Yerinde(P, 1.3)) {
		Durus = 0;
		MualiceT = 0;
		return Yeri(P, Yerinde(P, 3) ? 2.2 : 5.0);
	}
	Durus = 1;
	Baxis = Yaw(P);
	Govde.hazir = false;
	if (!Govde.tek_var()) TekHereket(gd::K_SARIMA);
	if ((MualiceT += Dt) > 3.5) {
		MualiceT = 0;
		if (FYara *Y = X->Beden.Sarinacaq()) {
			const EHisse H = Y->Hisse;
			X->Beden.Sari(*Y);
			ATaktikiOyun::Mesaj(this, FString::Printf(TEXT("%s: %s sarındı."), *X->Ad, FBeden::HisseAdi(H)), Ad);
		}
	}
	return FVector::ZeroVector;
}
