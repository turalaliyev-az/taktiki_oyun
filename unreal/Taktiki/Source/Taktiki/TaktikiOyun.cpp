#include "TaktikiOyun.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Dunya.h"
#include "Effekt.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Esger.h"
#include "GameFramework/PlayerController.h"
#include "Gulle.h"
#include "Lazer.h"
#include "Kismet/GameplayStatics.h"
#include "Menyu.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "NavigationSystem.h"
#include "Engine/SceneCapture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Obyekt.h"
#include "Oyuncu.h"
#include "Qosun.h"
#include "Sizma.h"
#include "Texnika.h"
#include "Partlayis.h"
#include "Net/UnrealNetwork.h"
#include "Sebeke.h"
#include "Ses.h"
#include "Sinaq.h"
#include "Zerbe.h"

ATaktikiOyun::ATaktikiOyun() {
	PrimaryActorTick.bCanEverTick = true;
	SetNetUpdateFrequency(60);
}
ATaktikiOyun *ATaktikiOyun::Al(const UObject *W) { return W && W->GetWorld() ? W->GetWorld()->GetGameState<ATaktikiOyun>() : nullptr; }

// ---------- şəbəkə ----------
void ATaktikiOyun::GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const {
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ATaktikiOyun, Nt);
	DOREPLIFETIME(ATaktikiOyun, Deste);
	DOREPLIFETIME(ATaktikiOyun, Girov);
	DOREPLIFETIME(ATaktikiOyun, Zabit);
	DOREPLIFETIME(ATaktikiOyun, Masinlar);
	DOREPLIFETIME(ATaktikiOyun, Sened);
	DOREPLIFETIME(ATaktikiOyun, Anbarlar);
	DOREPLIFETIME(ATaktikiOyun, Direk);
}
void ATaktikiOyun::BeginPlay() {
	Super::BeginPlay();
	if (!HasAuthority()) KlientQur();
}
void ATaktikiOyun::NetYaz() {
	if (GetNetMode() == NM_Standalone || !S) return;
	Nt.SNo = uint8(SNo), Nt.Rejim = Rejim, Nt.Merhele = uint8(Merhele), Nt.Hal = Hal, Nt.Dalga = uint8(Dalga), Nt.Ulduz = uint8(Ulduz);
	Nt.Bayraq = (bElave ? 1 : 0) | (bSag ? 2 : 0) | (bHeyecan ? 4 : 0);
	Nt.Dusmen = int16(Dusmen), Nt.DusmenSay = int16(DusmenSay), Nt.Itki = int16(Itki), Nt.Xal0 = int16(Xal[0]), Nt.Xal1 = int16(Xal[1]);
	Nt.Vaxt = uint16(Vaxt);
	Nt.KarvanT = uint8(FMath::Clamp(KarvanT, 0.0, 255.0)), Nt.DalgaT = uint8(FMath::Clamp(DalgaT, 0.0, 255.0));
	Nt.Topcu = uint8(TopcuSay);
	Nt.Hh.SetNum(Hh.Num());
	for (int32 I = 0; I < Hh.Num(); I++) Nt.Hh[I] = uint8((Hh[I].bBitdi ? 128 : 0) | FMath::Min(Hh[I].Say, 127));
	Nt.Sebeb = Sebeb;
	Nt.Kulek = Balistika::Kulek;
}
void ATaktikiOyun::OnRep_Nt() {
	if (HasAuthority()) return;
	KlientQur();
	if (!bQurulub) return;
	Merhele = Nt.Merhele, Dalga = Nt.Dalga, Ulduz = Nt.Ulduz;
	bElave = Nt.Bayraq & 1, bHeyecan = (Nt.Bayraq & 4) != 0;
	bSag = O && O->Beden.Qan > 4.2;
	Dusmen = Nt.Dusmen, DusmenSay = Nt.DusmenSay, Itki = Nt.Itki, Xal[0] = Nt.Xal0, Xal[1] = Nt.Xal1;
	if (FMath::Abs(Vaxt - Nt.Vaxt) > 1.5) Vaxt = Nt.Vaxt;
	KarvanT = Nt.KarvanT, DalgaT = Nt.DalgaT, TopcuSay = Nt.Topcu;
	Hh.SetNum(Nt.Hh.Num());
	for (int32 I = 0; I < Hh.Num(); I++) Hh[I] = { (Nt.Hh[I] & 128) != 0, Nt.Hh[I] & 127 };
	Sebeb = Nt.Sebeb;
	if (Hal != EHal(Nt.Hal)) {
		Hal = EHal(Nt.Hal);
		HalT = 0;
		if (UTaktikiGi *G = GetGameInstance<UTaktikiGi>(); G && Hal == QELEBE && Rejim == BIRGE && !FParse::Param(FCommandLine::Get(), TEXT("unattended"))) G->NeticeYaz(S->Kod, Ulduz, Vaxt);
	}
}
/// Müştəridə: xəritə açılıb, server hansı əməliyyatın getdiyini deyib
void ATaktikiOyun::KlientQur() {
	if (bQurulub || Nt.SNo == 255 || !HasActorBegunPlay()) return;
	UWorld *W = GetWorld();
	AMuhit *M = AMuhit::Al(W);
	S = Ssenariler::Nomre(Nt.SNo);
	if (!S || !M || !M->HasActorBegunPlay()) return;
	bQurulub = true;
	SNo = Nt.SNo;
	Rejim = ERejim(Nt.Rejim);
	GAreScreenMessagesEnabled = false;
	FMath::RandInit(int32(FPlatformTime::Cycles()));
	Balistika::Kulek = Nt.Kulek;
	for (TActorIterator<AStansiya> I(W); I; ++I) St = *I;
	M->Qur(S->Gun);
	ALazer::Qur(W);
	const UTaktikiGi *Gi = GetGameInstance<UTaktikiGi>();
	bKomek = Gi && Gi->Sx->bKomek;
	Techizat();
	FString Sn;
	if (FParse::Value(FCommandLine::Get(), TEXT("Sinaq="), Sn)) {
		bKomek = false;
		W->SpawnActor<ASinaq>()->Basla(Sn, this);
	}
}
void ATaktikiOyun::YerliOyuncu(AOyuncu *P) {
	O = P;
	Techizat();
}
/// Bu kompüterin oyunçusuna seçdiyi silahları ver (ilk dəfə və hər canlananda)
void ATaktikiOyun::Techizat() {
	if (!O || !S) return;
	UTaktikiGi *Gi = GetGameInstance<UTaktikiGi>();
	FString Sl = Gi && !Gi->Silah.IsEmpty() ? Gi->Silah : FString(S->Silah);
	FParse::Value(FCommandLine::Get(), TEXT("Silah="), Sl);
	const FString Tp = Gi && !Gi->Tapanca.IsEmpty() ? Gi->Tapanca : FString(S->Tapanca);
	O->Silahlandir({ Sl, Tp }, S->Qumbara, S->Tustu, S->Yuk, S->bSusdurucu);
	if (Gi) {
		O->Hessas = Gi->Sx->Hessas;
		O->BazaFov = Gi->Sx->Fov;
		O->NisRejim = FMath::Clamp(Gi->Sx->NisRejim, 0, 2);
		FParse::Value(FCommandLine::Get(), TEXT("-NisRejim="), O->NisRejim);
		const EMenyu Sh = Gi->Sehife();
		if (Hal == GEDIR && Sh != EMenyu::SILAHXANA && Sh != EMenyu::FASILE && Sh != EMenyu::AYAR) Gi->Ac(EMenyu::YOX);
		O->bIdare = Gi->Sehife() == EMenyu::YOX && !Gi->Yazir(); // menyu açıq ikən canlanıb
	}
	O->CihazQoy(S->Gun == EGun::Gece);
	if (Vaxt < 3) MesajY(this, FString(TEXT("V dron, J istilik kamerası, U lazer, M xəritə")) + (S->Topcu ? TEXT(", N topçu atəşi") : TEXT("")) + (S->Gun == EGun::Gece ? TEXT(", K gecə cihazı") : TEXT("")), TEXT("Avadanlıq"));
	if (FString Sn; FParse::Value(FCommandLine::Get(), TEXT("Sinaq="), Sn)) O->Sn.bVar = Sn != TEXT("giris") && Sn != TEXT("axin") && Sn != TEXT("cihaz") && Sn != TEXT("dronatesi") && Sn != TEXT("hereket") && Sn != TEXT("zerbe") && Sn != TEXT("zerbeq");
}
int32 ATaktikiOyun::Terefim() const {
	if (O) return O->Teref;
	const ATaktikiNezaret *C = Cast<ATaktikiNezaret>(GetWorld()->GetFirstPlayerController());
	const ATaktikiHesab *H = C ? C->GetPlayerState<ATaktikiHesab>() : nullptr;
	return H ? H->Komanda : 0;
}
void ATaktikiOyun::AtisYay(ACanli *Kim, int32 No, bool bSus, const FVector &P, const FVector &V, bool bIzli) {
	ATaktikiOyun *G = Al(Kim);
	if (!G || G->GetNetMode() == NM_Standalone || !G->HasAuthority()) return;
	FAtisNet &X = G->Atislar.AddDefaulted_GetRef();
	X.Kim = Kim, X.Silah = uint8(No), X.Bayraq = (bSus ? 1 : 0) | (bIzli ? 2 : 0), X.P = P, X.V = V;
	if (G->Atislar.Num() < 12) return;
	G->AtisM(G->Atislar);
	G->Atislar.Reset();
}
void ATaktikiOyun::AtisM_Implementation(const TArray<FAtisNet> &L) {
	if (HasAuthority()) return;
	UGulleSistemi *Gs = GetWorld()->GetSubsystem<UGulleSistemi>();
	for (const FAtisNet &X : L) {
		if (!X.Kim || X.Kim->IsLocallyControlled() || !Silahlar::Hami().IsValidIndex(X.Silah)) continue;
		const FSilah &Sl = Silahlar::Hami()[X.Silah];
		const FVector Yon = FVector(X.V).GetSafeNormal();
		if (Sl.Mermi == EMermi::Gulle) Gs->At(X.P, X.V, Sl.Patron, X.Kim, X.Bayraq & 2, true);
		else if (Sl.Mermi == EMermi::Raket) AMermi::ArxaQaz(X.Kim, FVector(X.P) - Yon * 1.2, Yon);
		X.Kim->AtisGoster(Sl, X.Bayraq & 1, X.P, Yon);
	}
}
void ATaktikiOyun::PartlayisYay(UWorld *W, const FVector &P, double Tnt, double Polad, bool bTop) {
	if (ATaktikiOyun *G = W->GetGameState<ATaktikiOyun>(); G && G->HasAuthority() && G->GetNetMode() != NM_Standalone) G->PartlayisM(P, float(Tnt), float(Polad), bTop);
}
void ATaktikiOyun::PartlayisM_Implementation(FVector_NetQuantize100 P, float Tnt, float Polad, bool bTop) {
	if (!HasAuthority()) Partlayis::Goster(GetWorld(), P, Tnt, Polad, bTop);
}
void ATaktikiOyun::MesajM_Implementation(const FString &Kim, const FString &Mt) { XeberElave(Kim, Mt); }
void ATaktikiOyun::XeberElave(const FString &Kim, const FString &Mt) {
	const double T = GetWorld()->GetTimeSeconds();
	for (const FXeber &X : Xeberler)
		if (X.S == Mt && T - X.T < 3) return;
	Xeberler.Add({ Kim, Mt, T });
	if (Xeberler.Num() > 6) Xeberler.RemoveAt(0);
	UE_LOG(LogTaktiki, Display, TEXT("XƏBƏR %s: %s"), *Kim, *Mt);
}
void ATaktikiOyun::YaziElave(const FString &Kim, const FString &Mt, int32 Tr, bool bKm) {
	Yazilar.Add({ Kim, Mt, Tr, bKm, GetWorld()->GetTimeSeconds() });
	if (Yazilar.Num() > 30) Yazilar.RemoveAt(0);
	UE_LOG(LogTaktiki, Display, TEXT("YAZI %s: %s"), *Kim, *Mt);
	Ses::Ui(this, TEXT("klik"), -12, 1.7);
}

// ---------- oyunçular ----------
void ATaktikiOyun::OyuncuGeldi(APlayerController *C) {
	if (bQurulub && Hal == GEDIR) OyuncuQoy(Cast<ATaktikiNezaret>(C)); // xəritə hələ açılırsa Qur özü yerləşdirir
}
/// Serverdə: oyunçunun bədənini yerləşdir və idarəni ona ver
AOyuncu *ATaktikiOyun::OyuncuQoy(ATaktikiNezaret *C) {
	if (!C || !S) return nullptr;
	UWorld *W = GetWorld();
	ATaktikiHesab *H = C->GetPlayerState<ATaktikiHesab>();
	const int32 Tr = Rejim == KOMANDA && H ? H->Komanda : 0;
	int32 Sr = 0;
	for (const ACanli *K : ACanli::Hami(W)) Sr += K->bOyuncu && K->Sagdir();
	const double Yw = gd::UeYaw(S->BasYaw) + (Tr ? 180 : 0);
	FVector Bas = YerTap(S->Bas.X, S->Bas.Y);
	if (Rejim == KOMANDA) {
		Bas = Canlanma(Tr);
	} else if (const ACanli *Ld = ACanli::Lider(W); Sr && Vaxt > 20 && Ld && Ld->Sagdir()) { // gec qoşulan və ya qayıdan: sağ yoldaşın yaxınlığında
		Bas = GizliYer(Ld->Ayaq(), 1100, 0);
	} else if (Sr) { // sonrakı oyunçular komandirin yanında, hərəsi öz yerində
		const FVector D = FRotator(0, Yw, 0).RotateVector(FVector(-.6 * Sr, (Sr % 2 ? 1 : -1) * 1.5 * ((Sr + 1) / 2), 0));
		Bas = YerTap(S->Bas.X + D.X, S->Bas.Y + D.Y);
	}
	const FTransform T(FRotator(0, Yw, 0), Bas + FVector(0, 0, 90));
	AOyuncu *P = W->SpawnActorDeferred<AOyuncu>(AOyuncu::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	P->Kimlik.Ad = Rejim == TEK || !H ? FString(TEXT("Komandir")) : H->GetPlayerName();
	P->Kimlik.Teref = uint8(Tr);
	P->Kimlik.Bayraq = FKimlik::VAR;
	P->FinishSpawning(T);
	if (APawn *K = C->GetPawn()) K->SetLifeSpan(25);
	C->OlumT = -1;
	C->CanlanT = 0;
	C->Possess(P);
	P->bSayildi = false;
	return P;
}
/// Serverdə hər kadr: həlak olan oyunçular bir müddətdən sonra qayıdır
void ATaktikiOyun::OyuncularYenile(double Dt) {
	int32 Sag = 0, Cem = 0;
	for (FConstPlayerControllerIterator I = GetWorld()->GetPlayerControllerIterator(); I; ++I) {
		ATaktikiNezaret *C = Cast<ATaktikiNezaret>(I->Get());
		if (!C) continue;
		const AOyuncu *P = Cast<AOyuncu>(C->GetPawn());
		Cem++;
		if (P && P->Sagdir()) {
			Sag++;
			continue;
		}
		if (Rejim == TEK) continue;
		if (C->OlumT < 0) C->OlumT = Rejim == KOMANDA ? 6 : 20;
		else if ((C->OlumT -= Dt) <= 0) {
			if (OyuncuQoy(C)) Sag++;
			continue;
		}
		C->CanlanT = uint8(FMath::CeilToInt(C->OlumT));
	}
	if (Sag || !Cem || Rejim == KOMANDA || !bQurulub) return;
	if (Rejim == BIRGE && Vaxt < 3) return; // hələ yerləşirlər
	const AOyuncu *P = O;
	Bitir(false, Rejim == BIRGE ? FString(TEXT("Bütün oyunçular həlak oldu")) : P && !P->Beden.Sebeb.IsEmpty() ? TEXT("Həlak oldun: ") + P->Beden.Sebeb : FString(TEXT("Həlak oldun")));
}

// ---------- komanda döyüşü ----------
/// Komandanın başlanğıc yerinin ətrafında, düşmənin görmədiyi yer
FVector ATaktikiOyun::Canlanma(int32 Tr) const {
	const FVector2D Mk = Tr ? S->Merkez : S->Bas;
	return GizliYer(YerTap(Mk.X, Mk.Y), 1600, Tr);
}
FVector ATaktikiOyun::GizliYer(const FVector &M, double R, int32 Tr) const {
	const FUzunIs Uz_(TEXT("doğulma yeri"));
	const UNavigationSystemV1 *Nv = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	FVector En = M;
	double Ex = -1e9;
	for (int32 I = 0; I < 14 && Nv; I++) {
		FNavLocation L;
		if (!Nv->GetRandomReachablePointInRadius(M, float(R), L)) continue;
		double X = FMath::FRand() * 4;
		for (const ACanli *K : ACanli::Hami(GetWorld())) {
			if (!K->Sagdir()) continue;
			const double D = FVector::Dist(K->GetActorLocation(), L.Location) / METR;
			if (K->Teref != Tr) {
				X -= FMath::Max(45 - D, 0.0);
				FHitResult H;
				if (D < 150 && !GetWorld()->LineTraceSingleByChannel(H, L.Location + FVector(0, 0, 150), K->Goz(), KANAL_BAXIS)) X -= 12;
			}
			else if (D < 2) X -= 20;
		}
		if (X > Ex) Ex = X, En = L.Location;
	}
	return En;
}
void ATaktikiOyun::BotQoy(int32 Tr) {
	static const TCHAR *Sl[2][6] = { { TEXT("M4A1"), TEXT("HK416"), TEXT("SCAR-L"), TEXT("M249"), TEXT("MP5A3"), TEXT("M110") }, { TEXT("AK-74"), TEXT("AKM"), TEXT("AK-12"), TEXT("PKM"), TEXT("Vityaz"), TEXT("SVD") } };
	static const TCHAR *Ad[2][8] = { { TEXT("Elçin"), TEXT("Rəşad"), TEXT("Nurlan"), TEXT("Orxan"), TEXT("Kamran"), TEXT("Tofiq"), TEXT("Vüsal"), TEXT("Samir") }, { TEXT("Qartal"), TEXT("Tülkü"), TEXT("Canavar"), TEXT("Şahin"), TEXT("Vaşaq"), TEXT("Ayı"), TEXT("Qarğa"), TEXT("Kirpi") } };
	FEsgerQur Q;
	Q.Teref = Tr;
	Q.bBot = true;
	Q.Silah = Sl[Tr][BotNo % 6];
	Q.Ad = Ad[Tr][BotNo % 8];
	Q.Model = 1 + BotNo % 2;
	Q.Sira = BotNo++;
	Q.bHucum = true;
	Q.Hucum = Canlanma(1 - Tr);
	static const double Bc[3] = { .60, 1, 1.5 };
	const UTaktikiGi *G = GetGameInstance<UTaktikiGi>();
	Q.Bacariq = Bc[G ? FMath::Clamp(G->Sx->Cetinlik, 0, 2) : 1];
	AEsger::Yarat(GetWorld(), Canlanma(Tr), gd::UeYaw(S->BasYaw) + (Tr ? 180 : 0), Q);
}
/// Xal: vuranın komandasına. Öz-özünə və yoldaşa dəyən zərbə xal vermir
void ATaktikiOyun::Oldu(ACanli *Ol) {
	ACanli *V = Ol->SonVuran.Get();
	const bool bDs = V && V->Teref != Ol->Teref;
	auto Hs = [](ACanli *K) { return K && K->GetPlayerState() ? Cast<ATaktikiHesab>(K->GetPlayerState()) : nullptr; };
	if (ATaktikiHesab *H = Hs(Ol)) H->Olum++;
	if (bDs)
		if (ATaktikiHesab *H = Hs(V)) H->Oldurme++;
	if (Rejim != KOMANDA) return;
	if (bDs || !V) Xal[1 - FMath::Clamp(Ol->Teref, 0, 1)]++;
	Mesaj(this, V && V != Ol ? FString::Printf(TEXT("%s  ►  %s   (%s)"), *V->Ad, *Ol->Ad, V->Silah.Ad) : FString::Printf(TEXT("%s həlak oldu"), *Ol->Ad));
	if (Cast<AEsger>(Ol)) Ol->SetLifeSpan(14);
}
int32 ATaktikiOyun::XalHedef() {
	static int32 X = 0;
	if (!X && !FParse::Value(FCommandLine::Get(), TEXT("Xal="), X)) X = 40;
	return X;
}
void ATaktikiOyun::KomandaYenile(double Dt) {
	int32 Sy[2] = {};
	for (const ACanli *K : ACanli::Hami(GetWorld())) {
		if (const AEsger *E = Cast<AEsger>(K); E && !E->Doyuscu()) continue;
		Sy[FMath::Clamp(K->Teref, 0, 1)]++;
	}
	for (int32 I = 0; I < 2; I++)
		if (Sy[I] < KOMANDA_SAY && (BotGoz[I] -= Dt) <= 0) {
			BotQoy(I);
			BotGoz[I] = Vaxt < 3 ? .1 : 3.5;
		}
	if ((BotT -= Dt) <= 0) { // botların hədəfi: ən yaxın düşmənin təxmini yeri
		BotT = 7;
		for (ACanli *K : ACanli::Hami(GetWorld())) {
			AEsger *E = Cast<AEsger>(K);
			if (!E || !E->Doyuscu()) continue;
			const ACanli *En = nullptr;
			double M = 1e18;
			for (const ACanli *D : ACanli::Hami(GetWorld())) {
				const AEsger *De = Cast<AEsger>(D);
				if (D->Teref == E->Teref || !D->Sagdir() || (De && !De->Doyuscu())) continue;
				const double X = FVector::DistSquared(D->GetActorLocation(), E->GetActorLocation());
				if (X < M) M = X, En = D;
			}
			FNavLocation L;
			const UNavigationSystemV1 *Nv = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
			if (En && Nv && Nv->GetRandomReachablePointInRadius(En->Ayaq(), 1800, L)) E->HucumYeri(L.Location);
		}
	}
	const int32 Fr = Xal[0] - Xal[1];
	if (FMath::Max(Xal[0], Xal[1]) < XalHedef() && Vaxt < VAXT_HEDEF) return;
	Bitir(Fr > 0, Fr == 0 ? FString(TEXT("Heç-heçə")) : FString::Printf(TEXT("Hesab %d : %d"), Xal[0], Xal[1]));
}

void ATaktikiOyun::Gece(bool b) {
	if (AMuhit *M = AMuhit::Al(GetWorld())) M->Qur(b ? EGun::Gece : EGun::Gunduz);
	if (O) O->CihazQoy(b);
}
void ATaktikiOyun::Mesaj(const UObject *W, const FString &S, const FString &Kim) {
	ATaktikiOyun *G = Al(W);
	if (!G) return;
	if (G->HasAuthority() && G->GetNetMode() != NM_Standalone) G->MesajM(Kim, S);
	else G->XeberElave(Kim, S);
}
void ATaktikiOyun::MesajY(const UObject *W, const FString &S, const FString &Kim) {
	if (ATaktikiOyun *G = Al(W)) G->XeberElave(Kim, S);
}

// ---------- kəşfiyyat, xəritə, topçu, işıq raketi ----------
void ATaktikiOyun::KesfM_Implementation(uint8 Tr, const TArray<ACanli *> &L) {
	if (Terefim() != Tr) return;
	const double T = GetWorld()->GetTimeSeconds();
	int32 Yn = 0;
	for (ACanli *K : L) {
		if (!K) continue;
		const FKesf *E = Kesf.Find(K);
		Yn += !E || T - E->T > KESF_T;
		Kesf.Add(K, { K->Merkez(), T });
	}
	if (Yn) Ses::Ui(this, TEXT("klik"), -12, 1.6);
}
FVector2D ATaktikiOyun::XeriteNoqtesi(const FVector &P) const {
	const FVector C = Ssenariler::PlanYeri(S->Xerite);
	return FVector2D((P.X / METR - C.X) / C.Z + .5, (P.Y / METR - C.Y) / C.Z + .5);
}
FVector ATaktikiOyun::XeriteYeri(const FVector2D &U) const {
	const FVector C = Ssenariler::PlanYeri(S->Xerite);
	return YerTap(C.X + (U.X - .5) * C.Z, C.Y + (U.Y - .5) * C.Z);
}
/// Altı mərmi 22-28 saniyəyə çatır. Səpələnmə: uzununa 11 m, eninə 6 m (1 sapma) və batareyanın ümumi xətası
void ATaktikiOyun::TopcuCagir(ACanli *Kim, const FVector &P) {
	if (Hal != GEDIR || TopcuSay <= 0 || Ucanlar.Num()) return;
	for (const ACanli *K : ACanli::Hami(GetWorld())) {
		const AEsger *E = Cast<AEsger>(K);
		if (!K->Sagdir() || (K->Teref != Kim->Teref && !(E && E->bGirov))) continue;
		if (const double M = FVector::Dist2D(K->GetActorLocation(), P) / METR; M < 60 && !K->bIcerde) {
			Mesaj(this, FString::Printf(TEXT("Atəş olmaz: %s hədəfdən %.0f m-dədir"), K == Kim ? TEXT("sən") : *K->Ad, FMath::FloorToDouble(M)), TEXT("Topçu"));
			return;
		}
	}
	TopcuSay--;
	TopcuKim = Kim;
	const FVector Ox = FRotator(0, Ixtiyari(0, 360), 0).Vector(), Yn(-Ox.Y, Ox.X, 0), Xt = Ox * Qauss(0, 5) + Yn * Qauss(0, 4);
	TArray<FVector_NetQuantize10> L;
	TArray<float> T;
	const double T0 = Ixtiyari(21, 24);
	for (int32 I = 0; I < 6; I++) {
		const FVector Q = P / METR + Xt + Ox * Qauss(0, 9) + Yn * Qauss(0, 5);
		L.Add(YerTap(Q.X, Q.Y));
		T.Add(float(T0 + I * .9 + Ixtiyari(0, .8)));
	}
	TopcuM(L, T);
	Mesaj(this, FString::Printf(TEXT("Atəş açıldı, %.0f saniyəyə çatır. Başını aşağı tut!"), T0), TEXT("Topçu"));
}
void ATaktikiOyun::TopcuM_Implementation(const TArray<FVector_NetQuantize10> &P, const TArray<float> &T) {
	Ucanlar.Reset();
	FVector Mk = FVector::ZeroVector;
	float T0 = 1e9f, T1 = 0;
	for (int32 I = 0; I < FMath::Min(P.Num(), T.Num()); I++) Ucanlar.Add({ P[I], T[I] }), Mk += P[I], T0 = FMath::Min(T0, T[I]), T1 = FMath::Max(T1, T[I]);
	if (Ucanlar.Num())
		if (UZerbeSistemi *Zs = UZerbeSistemi::Al(this)) Zs->Elan(TEXT("Artilleriya"), 0, Mk / Ucanlar.Num() / METR, 95, T0, T1 - T0 + .5);
}
void ATaktikiOyun::TopcuYenile(double Dt) {
	for (int32 I = Ucanlar.Num() - 1; I >= 0; I--) {
		FUcan &X = Ucanlar[I];
		X.T -= Dt;
		if (!X.bFit && X.T < 1.7) {
			X.bFit = true;
			Ses::Cal(this, TEXT("vizilti_a"), X.P + FVector(0, 0, 3000), 5, 40);
		}
		if (X.T > 0) continue;
		const FVector P = X.P;
		Ucanlar.RemoveAt(I);
		if (!HasAuthority()) continue;
		FHitResult H; // maili trayektoriya: dam və divar mərmini qabaqcadan partladır
		const FVector Yn = FVector(.45, .3, -.84).GetSafeNormal();
		const FVector Q = GetWorld()->LineTraceSingleByChannel(H, P - Yn * 9000, P + Yn * 800, KANAL_GULLE) ? FVector(H.ImpactPoint + H.ImpactNormal * 15) : P + FVector(0, 0, 12);
		Partlayis::Partlat(GetWorld(), Q / METR, 7, 36.6, 0, TopcuKim.Get());
	}
}
/// Gecə həyəcandan sonra düşmən üstümüzə işıq raketi atır
void ATaktikiOyun::IsiqYenile(double Dt) {
	if (S->Gun != EGun::Gece || !bHeyecan || IsiqSay <= 0) return;
	if (IsiqT < 0) IsiqT = Ixtiyari(5, 9);
	if ((IsiqT -= Dt) > 0) return;
	bool bDoyus = false;
	for (const ACanli *K : ACanli::Hami(GetWorld()))
		if (const AEsger *E = Cast<AEsger>(K); E && E->Teref == 1 && E->Doyuscu() && E->Hal() == AEsger::DOYUS) bDoyus = true;
	const ACanli *Ld = ACanli::Lider(GetWorld());
	if (!bDoyus || !Ld) {
		IsiqT = 5;
		return;
	}
	IsiqSay--;
	IsiqT = Ixtiyari(55, 80);
	AIsiqRaketi::At(GetWorld(), Ld->Ayaq() + FVector(Ixtiyari(-1, 1), Ixtiyari(-1, 1), 0) * 2500);
	Mesaj(this, TEXT("Düşmən işıq raketi atdı: kölgəyə keç"));
}

FVector ATaktikiOyun::YerTap(double X, double Z, double Y) const {
	UWorld *W = GetWorld();
	FCollisionQueryParams Q(NAME_None, false);
	FVector P = GV(X, 0, Z);
	double Yz = 0;
	const ADunya *Dn = ADunya::Al(this);
	if (Dn) Yz = Dn->Hund(X, Z) * METR;
	for (int32 I = Dn ? 24 : 0; I < 24; I++) { // ağac və dam üst-üstə ola bilər: relyefə çatana qədər keçirik
		FHitResult H;
		if (!W->LineTraceSingleByChannel(H, FVector(P.X, P.Y, 30000), FVector(P.X, P.Y, -10000), ECC_Visibility, Q)) break;
		const auto *C = Cast<UStaticMeshComponent>(H.GetComponent());
		Yz = H.ImpactPoint.Z;
		if (C && C->GetStaticMesh() && C->GetStaticMesh()->GetName().StartsWith(TEXT("yer_"))) break;
		if (C && C->GetStaticMesh() && C->GetStaticMesh()->GetName() == TEXT("korpu")) break;
		if (H.GetComponent()) Q.AddIgnoredComponent(H.GetComponent());
	}
	FHitResult H;
	P.Z = Yz + Y * METR;
	if (W->LineTraceSingleByChannel(H, P + FVector(0, 0, 160), P - FVector(0, 0, 600), ECC_Visibility)) P.Z = H.ImpactPoint.Z;
	return P;
}

void ATaktikiOyun::Basla(const FString &OptionsString) {
	UWorld *W = GetWorld();
	GAreScreenMessagesEnabled = false; // redaktorun "Preparing Shaders" yazıları görünməsin
	FMath::RandInit(int32(FPlatformTime::Cycles()));
	Balistika::Kulek = FVector(Ixtiyari(-2.5, 2.5), Ixtiyari(-2.5, 2.5), 0);
	AEsger::bKor = false;
	AEsger::bAtesIcaze = true;
	for (TActorIterator<AStansiya> I(W); I; ++I) St = *I;
	FString Kod = UGameplayStatics::ParseOption(OptionsString, TEXT("Ssenari")), Sn;
	if (Kod.IsEmpty() && !UGameplayStatics::HasOption(OptionsString, TEXT("Menyu"))) FParse::Value(FCommandLine::Get(), TEXT("Ssenari="), Kod);
	const bool bSinaq = FParse::Value(FCommandLine::Get(), TEXT("Sinaq="), Sn);
	FString Qs;
	if (static bool bQosuldu = false; !bQosuldu && FParse::Value(FCommandLine::Get(), TEXT("Qosul="), Qs)) { // əmr sətrindən birbaşa qoşulma
		bQosuldu = true;
		Hal = MENYU;
		if (UTaktikiGi *G = GetGameInstance<UTaktikiGi>()) G->Qosul(Qs);
		return;
	}
	if (Sn == TEXT("dunya")) { // torpağın şəkilləri: döyüş yoxdur
		Hal = MENYU;
		if (!ADunya::Al(this)) UGameplayStatics::OpenLevel(this, TEXT("/Game/Xerite/Qarabag"));
		else W->SpawnActor<ASinaq>()->Basla(Sn, this);
		return;
	}
	FString Rj = UGameplayStatics::ParseOption(OptionsString, TEXT("Rejim"));
	if (Rj.IsEmpty()) FParse::Value(FCommandLine::Get(), TEXT("Rejim="), Rj);
	Rejim = ERejim(FMath::Clamp(FCString::Atoi(*Rj), 0, 2));
	const auto &L = Ssenariler::Hami();
	for (int32 I = 0; I < L.Num(); I++)
		if (Kod == L[I].Kod) S = &L[SNo = I];
	for (int32 I = 0; I < Ssenariler::Meydanlar().Num(); I++)
		if (Kod == Ssenariler::Meydanlar()[I].Kod) S = &Ssenariler::Meydanlar()[I], SNo = 100 + I, Rejim = KOMANDA;
	if (Kod.StartsWith(TEXT("qarabag"))) { // açıq dünya: əməliyyatı plan qurur
		UTaktikiGi *Gi = GetGameInstance<UTaktikiGi>();
		const bool bPl = Kod == TEXT("qarabag_plan");
		if (bPl) {
			Hal = MENYU;
			if (!ADunya::Al(this)) UGameplayStatics::OpenLevel(this, TEXT("/Game/Xerite/Qarabag"), true, TEXT("Ssenari=qarabag_plan"));
			else Gi->Ac(EMenyu::PLAN);
			if (bSinaq && ADunya::Al(this)) W->SpawnActor<ASinaq>()->Basla(Sn, this);
			return;
		}
		const bool bKs = Kod.Contains(TEXT("_kesf")); // kəşfiyyat dəstəsinin sızması
		const int32 No = Kod.EndsWith(TEXT("serbest")) ? -1 : FCString::Atoi(*Kod.RightChop(bKs ? 13 : 8));
		if (!Gi->Emr.bHazir || Gi->Emr.No != No || Gi->Emr.bSizma != bKs) Gi->Emr = Emeliyyat::Yeni(FMath::Max(No, 0), bKs);
		S = Emeliyyat::Ssenari(Gi->Emr);
		Kod = S->Kod;
		SNo = Ssenariler::QARABAG;
		Rejim = TEK;
	}
	if (!S && bSinaq && Sn != TEXT("axin") && Sn != TEXT("menyu")) S = &L[0], Kod = S->Kod;
	if (S && Kod == S->Kod && (!W->GetMapName().EndsWith(S->Xerite) || (Rejim != TEK && GetNetMode() == NM_Standalone))) { // ssenarinin öz xəritəsi açılsın
		UGameplayStatics::OpenLevel(this, FName(*(FString(TEXT("/Game/Xerite/")) + S->Xerite)), true, (Rejim == TEK ? FString() : FString::Printf(TEXT("listen?Rejim=%d?"), int32(Rejim))) + TEXT("Ssenari=") + Kod);
		S = nullptr;
		Hal = MENYU;
		return;
	}
	if (!S || Sn == TEXT("menyu")) {
		S = nullptr;
		if (!W->GetMapName().EndsWith(TEXT("Susa"))) { // menyunun fonu Şuşadır
			Hal = MENYU;
			UGameplayStatics::OpenLevel(this, TEXT("/Game/Xerite/Susa"), true, TEXT("Menyu"));
			return;
		}
		MenyuQur();
	} else if (ADunya::Al(this)) {
		QarabagBasla();
	} else {
		Qur();
	}
	if (bSinaq) {
		bKomek = false;
		W->SpawnActor<ASinaq>()->Basla(Sn, this);
	}
}

/// Torpaq, binalar və yol toru hazırlanana qədər yükləmə ekranı qalır, sonra qüvvələr yerləşir
void ATaktikiOyun::QarabagBasla() {
	UTaktikiGi *Gi = GetGameInstance<UTaktikiGi>();
	ADunya *D = ADunya::Al(this);
	Emeliyyat::Movqeler(Gi->Emr);
	const FEmr &E = Gi->Emr;
	auto Ac = [&](const FVector2D &P, double R) { D->Aciq.Add(FVector((P - E.Mk) * METR, R * METR)); };
	for (const FQuvve &Q : E.Biz)
		if (Q.Noqte.Num()) Ac(Q.Noqte[0], Q.Daxil == EDaxil::HELI ? 15 : 5);
	for (const FDusmenQ &Q : E.Dus) Ac(Q.P, Q.Nov >= EDusmen::TANK ? 6 : 1.5);
	Ac(E.H, 4);
	if (E.bSizma) Ac(E.Cix, 16), Ac(E.Qrg, 7);
	for (const FVector2D &P : E.Mov) { // artilleriyanın əsas və ehtiyat mövqeləri
		const double Yn = FMath::DegreesToRadians(E.Yon + 90);
		for (int32 I = -1; I <= 1; I++) Ac(P + FVector2D(FMath::Cos(Yn), FMath::Sin(Yn)) * I * 20, 13);
	}
	AMuhit::Al(GetWorld())->Qur(S->Gun);
	D->Qur(E.Mk, false);
	SGoz = S;
	S = nullptr;
	Hal = MENYU;
	bGozle = true;
	Gi->Ac(EMenyu::YUKLE);
}
/// Taktiki xəritə üçün döyüş sahəsinin yuxarıdan şəkli, bir də dairəvi xəritə üçün geniş ətraf
void ATaktikiOyun::PlanCek() {
	auto Cek = [&](double En, int32 Px, double Z, bool bHamisi) {
		UTextureRenderTarget2D *R = NewObject<UTextureRenderTarget2D>(this);
		R->RenderTargetFormat = RTF_RGBA8_SRGB;
		R->InitAutoFormat(Px, Px);
		R->UpdateResourceImmediate(true);
		ASceneCapture2D *A = GetWorld()->SpawnActor<ASceneCapture2D>(FVector(0, 0, Z), FRotator(-90, -90, 0));
		USceneCaptureComponent2D *C = A->GetCaptureComponent2D();
		C->ProjectionType = ECameraProjectionMode::Orthographic;
		C->OrthoWidth = float(En);
		C->TextureTarget = R;
		C->CaptureSource = SCS_BaseColor;
		C->bCaptureEveryFrame = false;
		C->bCaptureOnMovement = false;
		C->ShowFlags.SetFog(false);
		C->ShowFlags.SetAtmosphere(false);
		C->ShowFlags.SetDistanceCulledPrimitives(bHamisi); // 900 m-dən binalar da görünsün
		C->CaptureScene();
		A->SetLifeSpan(3);
		return R;
	};
	PlanRt = Cek(Ssenariler::PlanYeri(TEXT("Qarabag")).Z * METR, 2048, 90000, true);
	double Z = 300; // kamera ən hündür dağdan bir az yuxarıda: mühərrik ondan 2621 m-dən dərini çəkmir
	if (const ADunya *D = ADunya::Al(this))
		for (double X = -.5; X <= .5; X += .025)
			for (double Y = -.5; Y <= .5; Y += .025) Z = FMath::Max(Z, D->Hund(X * GENIS_M, Y * GENIS_M) + 90);
	GenisRt = Cek(GENIS_M * METR, 2048, Z * METR, false);
}

/// Əsas menyu: azad Şuşa, meydanda bayraq, bizim əsgərlər gəzir, kamera yavaş süzülür
void ATaktikiOyun::MenyuQur() {
	Hal = MENYU;
	AEsger::bKor = true;
	if (AMuhit *M = AMuhit::Al(GetWorld())) M->Qur(EGun::Gunduz);
	GetWorld()->SpawnActor<ABayraq>(YerTap(6, -65), FRotator::ZeroRotator)->Hazir();
	const TArray<FVector2D> Yl[] = { { { -8, -58 }, { 9, -56 }, { 12, -70 }, { -6, -74 } }, { { 3, -80 }, { 2, -50 }, { -4, -62 } }, { { 20, 28 }, { 5, 24 }, { 2, 2 }, { 12, 14 } }, { { -2, 30 }, { -18, 32 }, { -30, 30 } }, { { 10, -60 } }, { { 1.5, -68 } } };
	for (int32 I = 0; I < int32(UE_ARRAY_COUNT(Yl)); I++) {
		FEsgerQur Q;
		Q.Teref = 0, Q.bBot = true, Q.Model = Q.Sira = Nomre++, Q.Silah = I % 3 == 1 ? TEXT("M4A1") : TEXT("HK416");
		for (const FVector2D &V : Yl[I]) Q.Marsrut.Add(YerTap(V.X, V.Y));
		Q.bSabit = Q.Marsrut.Num() < 2;
		const FVector P = Q.Marsrut[0];
		if (Q.bSabit) Q.Marsrut.Reset();
		AEsger::Yarat(GetWorld(), P, I * 65, Q);
	}
	MenyuKam = GetWorld()->SpawnActor<ACameraActor>();
	MenyuKam->GetCameraComponent()->SetFieldOfView(66);
	MenyuKam->GetCameraComponent()->bConstrainAspectRatio = false;
	if (APlayerController *C = GetWorld()->GetFirstPlayerController()) {
		C->SetViewTarget(MenyuKam);
		if (APlayerCameraManager *Pk = C->PlayerCameraManager) { // modellər diskdən gələnə qədər (1 saniyə) fon qaranlıqdır, yarımçıq görünməsin
			const FLinearColor Rn(.004f, .006f, .007f);
			Pk->SetManualCameraFade(1, Rn, false);
			FTimerHandle Z;
			GetWorldTimerManager().SetTimer(Z, FTimerDelegate::CreateWeakLambda(Pk, [Pk, Rn] { Pk->StartCameraFade(1, 0, .8f, Rn); }), 1.3f, false);
		}
	}
	if (UTaktikiGi *G = GetGameInstance<UTaktikiGi>()) G->Ac(G->Bildiris.IsEmpty() ? EMenyu::ANA : EMenyu::ONLAYN);
}

AEsger *ATaktikiOyun::DusmenQoy(const FDusmenT &D, bool bHucum, const FVector &Hc) {
	FEsgerQur Q;
	Q.Silah = D.Silah;
	Q.Model = Nomre;
	Q.Sira = Nomre++;
	for (const FVector2D &V : D.Marsrut) Q.Marsrut.Add(YerTap(V.X, V.Y));
	Q.bSabit = D.bSabit;
	Q.bFener = D.bFener;
	Q.bZabit = D.bZabit;
	Q.bCihaz = D.bCihaz;
	Q.bHucum = bHucum;
	Q.Hucum = Hc;
	static const double Bc[3] = { .60, 1, 1.5 };
	const UTaktikiGi *G = GetGameInstance<UTaktikiGi>();
	Q.Bacariq = Bc[G ? FMath::Clamp(G->Sx->Cetinlik, 0, 2) : 1];
	if (D.bZabit) Q.Ad = TEXT("Komandir");
	AEsger *E = AEsger::Yarat(GetWorld(), YerTap(D.X, D.Z, D.Y), gd::UeYaw(D.Yaw), Q);
	DusmenSay++;
	if (D.bZabit) Zabit = E;
	return E;
}

void ATaktikiOyun::Qur() {
	UWorld *W = GetWorld();
	UTaktikiGi *Gi = GetGameInstance<UTaktikiGi>();
	Hh.SetNum(S->Hedefler.Num());
	AMuhit::Al(W)->Qur(S->Gun);
	ALazer::Qur(W);
	TopcuSay = S->Topcu;
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	const double Yw = gd::UeYaw(S->BasYaw);
	bQurulub = true;
	for (FConstPlayerControllerIterator I = W->GetPlayerControllerIterator(); I; ++I) OyuncuQoy(Cast<ATaktikiNezaret>(I->Get()));
	for (const FDusmenT &D : S->Dusmenler) DusmenQoy(D);
	const auto &Ds = Ssenariler::Deste();
	for (int32 I = 0; I < FMath::Min(S->Deste, Ds.Num()); I++) {
		FEsgerQur Q;
		Q.Ad = Ds[I].Ad;
		Q.Silah = Ds[I].Silah;
		Q.bTibbci = Ds[I].bTibbci;
		Q.Teref = 0;
		Q.Sira = I;
		Q.bSus = S->bSizma;
		Q.bCihaz = S->Gun == EGun::Gece;
		const FVector Y = FRotator(0, Yw, 0).RotateVector(FVector(-3 - 2.2 * (I / 2), I % 2 ? 2.4 : -2.4, 0));
		Deste.Add(AEsger::Yarat(W, YerTap(S->Bas.X + Y.X, S->Bas.Y + Y.Y), Yw, Q));
	}
	if (S->bGirov) {
		FEsgerQur Q;
		Q.Ad = TEXT("Girov");
		Q.Teref = 0;
		Q.bGirov = true;
		Q.Model = 2;
		Q.Sira = 9;
		Girov = AEsger::Yarat(W, YerTap(S->Girov.X, S->Girov.Z, S->Girov.Y), 200, Q);
	}
	for (const FObyektT &X : S->Obyektler) {
		const FVector Y = YerTap(X.X, X.Z);
		const FRotator R(0, -FMath::RadiansToDegrees(X.Yaw), 0);
		if (X.Nov == FObyektT::ANBAR || X.Nov == FObyektT::CEN) {
			AAnbar *A = W->SpawnActor<AAnbar>(Y, R, P);
			A->Qur(X.Nov == FObyektT::CEN);
			Anbarlar.Add(A);
		} else if (X.Nov == FObyektT::BAYRAQ) {
			Direk = W->SpawnActor<ABayraq>(Y, R, P);
		} else {
			W->SpawnActor<AEsyaEl>(Y, R, P)->Qur(X.Nov == FObyektT::SENED);
		}
	}
	// bazada stansiya həmişə var; başqa vəzifədə işləmir
	KarvanT = S->KarvanT;
	if (S->Dalgalar.Num()) DalgaT = S->Dalgalar[0].Gecikme;
	bKomek = Gi && Gi->Sx->bKomek;
	if (Gi) Gi->Ac(EMenyu::YOX);
	if (Rejim != KOMANDA) Mesaj(this, FString::Printf(TEXT("Əməliyyat \"%s\" başladı"), S->Ad));
}

// ---------- vəzifələr ----------
int32 ATaktikiOyun::CariHedef() const {
	for (int32 I = 0; I < Hh.Num(); I++)
		if (!Hh[I].bBitdi && S->Hedefler[I].Merhele == Merhele) return I;
	return -1;
}
FVector ATaktikiOyun::HedefYeri(int32 I) const {
	const FHedefT &H = S->Hedefler[I];
	switch (H.Nov) {
		case EHedef::DAGIT:
			for (const AAnbar *A : Anbarlar)
				if (A && !A->bDagildi) return A->GetActorLocation() + FVector(0, 0, 120);
			if (!Anbarlar.Num() && St.IsValid()) return St->GetActorLocation() + FVector(0, 0, 150);
			break;
		case EHedef::XILAS: break; // yeri dəqiq bilinmir: bina göstərilir
		case EHedef::SENED:
			if (Sened) return Sened->GetActorLocation() + FVector(0, 0, 60);
			break;
		case EHedef::KARVAN:
			for (const AMasin *M : Masinlar)
				if (M && !M->Zererli()) return M->GetActorLocation() + FVector(0, 0, 300);
			break;
		case EHedef::NISANLA:
		case EHedef::TEXNIKA:
			if (Sizma) return Sizma->HedefYeri(H.Nov == EHedef::TEXNIKA);
			break;
		case EHedef::BAYRAQ:
			if (Direk) return Direk->GetActorLocation() + FVector(0, 0, 130);
			break;
		default: break;
	}
	if (ADunya::Al(this)) return YerTap(H.Yer.X, H.Yer.Y) + FVector(0, 0, 150);
	FHitResult Q;
	const FVector P = GV(H.Yer.X, 0, H.Yer.Y);
	return GetWorld()->LineTraceSingleByChannel(Q, FVector(P.X, P.Y, 20000), FVector(P.X, P.Y, -10000), ECC_Visibility) ? FVector(Q.ImpactPoint) + FVector(0, 0, 150) : P;
}
void ATaktikiOyun::DalgaCagir() {
	const FDalgaT &D = S->Dalgalar[Dalga];
	const FVector Mk = YerTap(S->Merkez.X, S->Merkez.Y);
	TArray<FVector2D> Gr = D.Giris;
	if (ADunya::Al(this)) { // dağda bəzi yamaclardan hədəfə yol yoxdur: yalnız çatıla bilən yerdən girirlər
		auto Catir = [&](const FVector2D &Q) {
			const TArray<FVector> L = YolTap(GetWorld(), YerTap(Q.X, Q.Y), Mk, this);
			return L.Num() > 1 && FVector::Dist2D(L.Last(), Mk) < 6 * METR;
		};
		Gr.RemoveAll([&](const FVector2D &Q) { return !Catir(Q); });
		const FVector2D Oy = Oyuncu() ? FVector2D(Oyuncu()->GetActorLocation()) / METR : S->Merkez;
		for (int32 I = 0; I < 40 && Gr.Num() < 2; I++) {
			const FVector2D Q = S->Merkez + (D.Giris[I % D.Giris.Num()] - S->Merkez).GetRotated(Ixtiyari(-25, 25) * (1 + I * .1)) * Ixtiyari(.5, 1.0);
			if (FVector2D::Distance(Q, Oy) > 110 && Catir(Q)) Gr.Add(Q);
		}
		UE_LOG(LogTaktiki, Display, TEXT("DALĞA %d: çatıla bilən giriş %d / %d"), Dalga + 1, Gr.Num(), D.Giris.Num());
		if (!Gr.Num()) Gr = D.Giris;
	}
	for (int32 I = 0; I < D.Say; I++) {
		const FVector2D G = Gr[I % Gr.Num()];
		FDusmenT X;
		X.X = G.X + Ixtiyari(-5, 5);
		X.Z = G.Y + Ixtiyari(-5, 5);
		static const TCHAR *Qr[6] = { TEXT("AK-74"), TEXT("AKM"), TEXT("PKM"), TEXT("AK-74"), TEXT("SVD"), TEXT("AK-12") };
		X.Silah = D.Say - I <= D.Raket ? TEXT("RPG-7") : Qr[I % 6];
		Gelenler.Add({ X, Mk });
	}
	Dusmen += D.Say; // elə bu kadrda "düşmən qalmadı" sayılmasın
	Dalga++;
	SonDalgaV = Vaxt;
	if (Qosun) Qosun->Dalga(Dalga - 1, D.Say);
	Mesaj(this, FString::Printf(TEXT("Dalğa %d / %d gəlir!"), Dalga, S->Dalgalar.Num()));
	Ses::Ui(this, TEXT("klik"), -4, .6);
}
void ATaktikiOyun::DusHerkes(AMasin *M) {
	for (AMasin *X : Masinlar)
		if (X) X->Dayan();
	if (M->bDagildi) return; // içindəkilər qalmadı
	const FVector Gr = -M->GetActorForwardVector(), Sg = M->GetActorRightVector();
	for (int32 I = 0; I < 3; I++) {
		const FVector P = (M->GetActorLocation() + Gr * (440 + 90 * I) + Sg * (I - 1) * 130) / METR;
		FDusmenT D;
		D.X = P.X;
		D.Z = P.Y;
		D.Silah = I == 1 ? TEXT("AKS-74U") : TEXT("AK-74");
		const ACanli *Ld = ACanli::Lider(GetWorld());
		if (AEsger *E = DusmenQoy(D); E && Ld) E->Xeber(Ld->Ayaq(), 14);
	}
}

/// Yer tutulub, amma ətrafda düşmən qalıb: dəstə yerlərini deyir və nişanlayır, piyada isə gizlənmir, hücuma keçir
void ATaktikiOyun::QalanlariDe(const FVector &P, double R, double Dt) {
	if ((TutXeberT -= Dt) > 0) return;
	TutXeberT = 6;
	const double T = GetWorld()->GetTimeSeconds();
	const FVector Oy = Oyuncu() ? Oyuncu()->GetActorLocation() : P;
	FVector Yx = P;
	double M = 1e9;
	int32 N = 0;
	auto Bax = [&](const FVector &X) {
		N++;
		if (const double Q = FVector::Dist2D(X, Oy); Q < M) M = Q, Yx = X;
	};
	for (ACanli *K : ACanli::Hami(GetWorld())) {
		AEsger *E = Cast<AEsger>(K);
		if (!E || E->Teref != 1 || E->bIcerde || !E->Doyuscu() || FVector::Dist2D(P, E->GetActorLocation()) > (R + 30) * METR) continue;
		Bax(E->GetActorLocation());
		Kesf.Add(E, { E->Merkez(), T });
		E->HucumaKec(P);
	}
	for (ATexnika *X : ATexnika::Hami(GetWorld())) {
		if (X->Teref != 1 || !X->Sagdir() || FVector::Dist2D(P, X->GetActorLocation()) > (R + 40) * METR) continue;
		Bax(X->GetActorLocation());
		X->bElan = X->bBelli = true;
	}
	if (!N || N == TutSay) return;
	TutSay = N;
	static const TCHAR *Tr[8] = { TEXT("şərqdə"), TEXT("cənub-şərqdə"), TEXT("cənubda"), TEXT("cənub-qərbdə"), TEXT("qərbdə"), TEXT("şimal-qərbdə"), TEXT("şimalda"), TEXT("şimal-şərqdə") };
	Mesaj(this, FString::Printf(TEXT("Yer hələ təmiz deyil, qalan düşmən: %d. Ən yaxını %s, %d m"), N, Tr[int32(FMath::Fmod((Yx - Oy).Rotation().Yaw + 720 + 22.5, 360.0) / 45) % 8], FMath::Max(FMath::RoundToInt32(M / METR / 10) * 10, 10)));
}
void ATaktikiOyun::HedefYenile(double Dt) {
	// həyəcan
	if (!bHeyecan && !S->bSizma)
		for (const ACanli *K : ACanli::Hami(GetWorld()))
			if (const AEsger *E = Cast<AEsger>(K); E && E->Teref == 1 && E->Sagdir() && E->Hal() == AEsger::DOYUS) {
				bHeyecan = true;
				if (S->Elave == FSsenari::GIZLI && !S->bSizma) {
					if (!Hh[0].bBitdi) bElave = false;
					TakviyeT = 25;
					Mesaj(this, TEXT("Həyəcan! Səni axtarırlar, kömək gəlir."));
				}
				break;
			}
	const ACanli *Ld = ACanli::Lider(GetWorld());
	if (TakviyeT > 0 && (TakviyeT -= Dt) <= 0 && Ld)
		for (int32 I = 0; I < 4; I++) Gelenler.Add({ { .X = 22.0 + I * 2, .Z = -58 }, Ld->Ayaq() });
	if ((GelenT -= Dt) <= 0 && Gelenler.Num()) {
		GelenT = .12;
		DusmenQoy(Gelenler[0].D, true, Gelenler[0].Hara);
		Gelenler.RemoveAt(0);
	}
	// karvan
	if (S->Masin && Masinlar.Num() < S->Masin && (KarvanT -= Dt) <= 0) {
		TArray<FVector> Y;
		for (const FVector2D &V : S->Yol) Y.Add(YerTap(V.X, V.Y));
		if (Y.Num() > 1)
			for (int32 I = 0; I < S->Masin; I++) {
				AMasin *M = GetWorld()->SpawnActor<AMasin>();
				M->Qur(Y, I * 24, 7.5, I);
				M->Dusdu = [this](AMasin *X) { DusHerkes(X); };
				Masinlar.Add(M);
			}
		Mesaj(this, TEXT("Karvan yolda görünür: üç maşın"));
	}
	// dalğalar: yalnız müdafiə vəzifəsi başlayandan sonra
	bool bMudafie = false, bSon = true;
	for (const FHedefT &H : S->Hedefler) bMudafie |= H.Nov == EHedef::MUDAFIE && H.Merhele == Merhele, bSon &= H.Merhele <= Merhele;
	// əks-hücumda hamı meydana gəlir. Yerindən tərpənməyən (qüllə, atəş nöqtəsi) və bizi görməyən düşmən dalğanı gözlətmir
	int32 Hucumda = Dusmen;
	if (bMudafie && Dalga > 0) {
		const FVector Mr = YerTap(S->Merkez.X, S->Merkez.Y);
		// dalğadan iki dəqiqə keçib, sağ qalan uzaqdadır və döyüşmür: hücum sınıb, düşmən geri çəkilir
		const bool bSinib = Vaxt - SonDalgaV > 120;
		int32 Cek = 0;
		for (ACanli *K : ACanli::Hami(GetWorld())) {
			AEsger *E = Cast<AEsger>(K);
			if (!E || E->Teref != 1 || !E->Doyuscu()) continue;
			if (!E->Sabitdir()) {
				E->HucumaKec(Mr);
				// uzaqdan bizi görən, amma yaxınlaşmayan tək düşmən də əməliyyatı saxlamır
				if (const double M = FVector::Dist2D(E->GetActorLocation(), Mr) / METR; bSinib && M > 60 && (!E->Gorur() || M > 200 || Vaxt - SonDalgaV > 210)) Cek++;
			} else if (!E->Gorur()) Hucumda--;
		}
		if (Cek && Hucumda - Cek <= 0) {
			Hucumda -= Cek;
			if (!bCekildi && Dalga >= S->Dalgalar.Num()) bCekildi = true, Mesaj(this, TEXT("Hücum sındı: düşmənin qalanı geri çəkilir"));
		} else if (Hucumda > 0 && Dalga >= S->Dalgalar.Num() && Vaxt - SonDalgaV > 150) {
			QalanlariDe(Mr, 250, Dt); // qalanlar xəritədə görünür, oyunçu axtarıb tapmalı olmur
		}
	}
	if (bMudafie && Dalga < S->Dalgalar.Num()) {
		if (Dalga == 0 || Hucumda <= 1) {
			if ((DalgaT -= Dt) <= 0) {
				DalgaCagir();
				Hucumda += S->Dalgalar[Dalga - 1].Say;
				if (Dalga < S->Dalgalar.Num()) DalgaT = S->Dalgalar[Dalga].Gecikme;
			}
		}
	}
	// bəndlər
	int32 Bitdi = 0, Cem = 0;
	for (int32 I = 0; I < Hh.Num(); I++) {
		const FHedefT &H = S->Hedefler[I];
		if (H.Merhele != Merhele) continue;
		Cem++;
		FHedefHal &X = Hh[I];
		if (!X.bBitdi) {
			bool b = false;
			switch (H.Nov) {
				case EHedef::DAGIT:
					X.Say = 0;
					if (Anbarlar.Num()) {
						for (const AAnbar *A : Anbarlar) X.Say += A->bDagildi;
					} else {
						X.Say = St.IsValid() && !St->bIsleyir;
					}
					b = X.Say >= H.Say;
					break;
				case EHedef::TEMIZLE: b = Dusmen == 0; break;
				case EHedef::OLDUR:
					b = Zabit && !Zabit->Doyuscu();
					if (b && S->Elave == FSsenari::BIR_GULLE) bElave = GetWorld()->GetSubsystem<UGulleSistemi>()->Stat.Atis <= 1;
					break;
				case EHedef::XILAS: b = Girov && Girov->bAzad; break;
				case EHedef::SENED:
					if (!Sened && Masinlar.Num()) {
						const AMasin *M = Masinlar[0];
						const FVector P = (M->GetActorLocation() + M->GetActorForwardVector() * 430 + M->GetActorRightVector() * 120) / METR;
						Sened = GetWorld()->SpawnActor<AEsyaEl>(YerTap(P.X, P.Y), FRotator(0, 40, 0));
						Sened->Qur(true);
					}
					b = Sened && Sened->bGoturuldu;
					break;
				case EHedef::KARVAN: {
					X.Say = 0;
					for (const AMasin *M : Masinlar) X.Say += M->Zererli();
					b = X.Say >= H.Say;
					break;
				}
				case EHedef::MUDAFIE:
					X.Say = FMath::Max(Dalga - (Hucumda > 0 ? 1 : 0), 0);
					b = Dalga >= S->Dalgalar.Num() && Hucumda <= 0;
					break;
				case EHedef::BAYRAQ: b = Direk && Direk->Qalxdi(); break;
				case EHedef::TUT: { // zonada bizimki var, yaxında döyüşə bilən düşmən yoxdur
					const FVector P = HedefYeri(I);
					bool bBiz = false;
					int32 Dn = 0;
					for (const ACanli *K : ACanli::Hami(GetWorld())) {
						const AEsger *E = Cast<AEsger>(K);
						const double Ms = FVector::Dist2D(P, K->GetActorLocation()) / METR;
						if (K->bIcerde || !(E ? E->Doyuscu() : K->Sagdir())) continue;
						if (K->Teref == 0) bBiz |= Ms < H.R;
						else Dn += Ms < H.R + 30;
					}
					for (const ATexnika *M : ATexnika::Hami(GetWorld())) Dn += M->Teref == 1 && M->Sagdir() && FVector::Dist2D(P, M->GetActorLocation()) < (H.R + 40) * METR;
					X.Say = Dn;
					TutT = bBiz && !Dn ? TutT + Dt : 0;
					b = TutT > 6;
					if (!Dn) TutQ = 0;
					else if (bBiz) TutQ += Dt;
					if (TutQ > TUT_XEBER) QalanlariDe(P, H.R, Dt);
					break;
				}
				case EHedef::NISANLA: X.Say = Sizma ? Sizma->Nisanlanan() : 0, b = Sizma && X.Say >= FMath::Min(H.Say, Sizma->Nis.Num()); break;
				case EHedef::TEXNIKA: X.Say = Sizma ? Sizma->Vurulan() : 0, b = Sizma && X.Say >= FMath::Min(H.Say, Sizma->Nis.Num()); break;
				case EHedef::CIX: {
					const FVector P = HedefYeri(I);
					if (!bCixNisan && bSon) { // aralıq nöqtədə tüstü yerimizi verər
						bCixNisan = true;
						if (AEffekt *F = AEffekt::Al(this)) F->Nisan(P / METR - FVector(0, 0, 1.4), FLinearColor(.10f, .62f, .20f), 600);
					}
					bool bBiri = false, bHami = true; // bir oyunçu nöqtədə, qalanları yaxında
					for (const ACanli *K : ACanli::Hami(GetWorld())) {
						if (!K->bOyuncu || !K->Sagdir()) continue;
						const double Ms = FVector::Dist2D(P, K->GetActorLocation()) / METR;
						bBiri |= Ms < H.R;
						bHami &= Ms < H.R + 20;
					}
					b = bBiri && bHami && (!Girov || FVector::Dist2D(Girov->GetActorLocation(), P) < (H.R + 15) * METR);
					if (Sizma && bSon) b = b && Sizma->CixisHazir();
					break;
				}
			}
			if (b) {
				X.bBitdi = true;
				Mesaj(this, FString::Printf(TEXT("✓ %s"), H.Metn));
				Ses::Ui(this, TEXT("klik"), -6, .8);
			}
		}
		Bitdi += X.bBitdi;
	}
	if (Cem && Bitdi == Cem) {
		Merhele++;
		if (const int32 N = CariHedef(); N >= 0) Mesaj(this, FString::Printf(TEXT("Yeni vəzifə: %s"), S->Hedefler[N].Metn));
		else Bitir(true);
	}
}

void ATaktikiOyun::Bitir(bool b, const FString &Niye) {
	if (Hal != GEDIR) return;
	Hal = b ? QELEBE : MEGLUB;
	HalT = 0;
	Sebeb = Niye;
	bSag = O && O->Beden.Qan > 4.2;
	if (S->Elave == FSsenari::ITKISIZ && Itki) bElave = false;
	Ulduz = b ? 1 + bElave + bSag : 0;
	UE_LOG(LogTaktiki, Display, TEXT("ƏMƏLİYYAT %s: %s, ulduz %d, vaxt %.0f s, düşmən %d/%d, itki %d. %s"), S->Kod, b ? TEXT("UĞUR") : TEXT("MƏĞLUB"), Ulduz, Vaxt, DusmenSay - Dusmen, DusmenSay, Itki, *Niye);
	if (UTaktikiGi *G = GetGameInstance<UTaktikiGi>(); G && b && Rejim != KOMANDA && !FParse::Param(FCommandLine::Get(), TEXT("unattended"))) G->NeticeYaz(S->Kod, Ulduz, Vaxt);
}

void ATaktikiOyun::Tick(float Dt) {
	const FUzunIs Uz_(TEXT("oyun qaydaları"));
	Super::Tick(Dt);
	APlayerController *C = GetWorld()->GetFirstPlayerController();
	UTaktikiGi *Gi = GetGameInstance<UTaktikiGi>();
	HalT += Dt;
	if (!HasAuthority() && !bQurulub) OnRep_Nt();
	if (bGozle) {
		const ADunya *D = ADunya::Al(this);
		if (!D || !D->Hazirdir()) return;
		bGozle = false;
		S = SGoz;
		Hal = GEDIR;
		HalT = Vaxt = 0;
		Qur();
		Qosun = GetWorld()->SpawnActor<AQosun>();
		Qosun->Qur(Gi->Emr);
		if (S->bSizma) Sizma = GetWorld()->SpawnActor<ASizma>(), Sizma->Qur(this, Gi->Emr);
		PlanCek();
		return;
	}
	if (Hal == MENYU) {
		struct FN { FVector A, B, Ba, Bb; };
		static const FN N[3] = {
			{ { 14.8, 3.3, -51.0 }, { 12.8, 3.7, -51.8 }, { -15, 11.8, -79 }, { -17, 12, -80 } },   // meydan: bayraq, məscid
			{ { -12, 3.2, 43 }, { -8, 4.4, 39.5 }, { 30, 1.4, 62 }, { 36, .6, 62 } },         // sıldırım, dərə, dağlar
			{ { 22, 1.9, 31 }, { 15, 3.0, 25 }, { -14, 7, -40 }, { -8, 7, -46 } } };        // çəmən və şəhər

		const double Md = 16, U = FMath::Fmod(HalT, Md) / Md, E = U;
		const FN &X = N[int32(HalT / Md) % 3];
		const FVector P = FMath::Lerp(X.A, X.B, E), B = FMath::Lerp(X.Ba, X.Bb, E);
		if (MenyuKam) {
			MenyuKam->SetActorLocationAndRotation(GV(P.X, P.Y, P.Z), (GV(B.X, B.Y, B.Z) - GV(P.X, P.Y, P.Z)).Rotation());
			if (C && C->GetViewTarget() != MenyuKam) C->SetViewTarget(MenyuKam);
		}
		return;
	}
	if (!C || (!O && !HasAuthority())) return;
	if (C->WasInputKeyJustPressed(EKeys::F1)) bKomek = !bKomek;
	if (C->WasInputKeyJustPressed(EKeys::F3)) bFps = !bFps;
	if (C->WasInputKeyJustPressed(EKeys::Escape) && Gi && Hal == GEDIR) Gi->Ac(EMenyu::FASILE);
	else if (C->WasInputKeyJustPressed(EKeys::I) && Gi && Hal == GEDIR && O && O->Sagdir() && Gi->Sehife() == EMenyu::YOX && !Gi->Yazir()) Gi->SilahxanaAc(EMenyu::YOX);
	if (HasAuthority()) {
		int32 Ds = 0, Is = 0;
		for (ACanli *K : TArray<ACanli *>(ACanli::Hami(GetWorld()))) {
			const AEsger *E = Cast<AEsger>(K);
			Ds += K->Teref == 1 && (E ? E->Doyuscu() : K->Sagdir());
			if (!K->bSayildi && (E ? !E->Doyuscu() && !E->bGirov : !K->Sagdir())) {
				K->bSayildi = true;
				Oldu(K);
			}
		}
		for (const AEsger *E : Deste) Is += E && !E->Sagdir();
		Dusmen = Ds + Gelenler.Num();
		Itki = Is;
		if (Atislar.Num()) AtisM(Atislar), Atislar.Reset();
		NetYaz();
	}
	if (Hal != GEDIR) {
		if (!bNetice && HalT > (Hal == QELEBE ? 2.5 : 3.5) && Gi) {
			bNetice = true;
			if (!FParse::Param(FCommandLine::Get(), TEXT("unattended"))) Gi->Ac(EMenyu::NETICE);
		}
		return;
	}
	Vaxt += Dt;
	TopcuYenile(Dt);
	if (!HasAuthority()) return;
	IsiqYenile(Dt);
	if (Rejim == KOMANDA) KomandaYenile(Dt);
	else HedefYenile(Dt);
	if (Hal == GEDIR) OyuncularYenile(Dt);
	if (Hal != GEDIR) return;
	if (Girov && !Girov->Sagdir()) Bitir(false, TEXT("Girov həlak oldu"));
	else if (Girov && Girov->Hal() == AEsger::YERDE) Bitir(false, TEXT("Girov ağır yaralandı"));
	else
		for (const AMasin *M : Masinlar)
			if (M && M->bCatdi && !M->Zererli()) Bitir(false, TEXT("Karvan keçib getdi"));
}
