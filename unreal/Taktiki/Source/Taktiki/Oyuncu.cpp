#include "Oyuncu.h"
#include "Texnika.h"
#include "Qosun.h"
#include "Sizma.h"
#include "Zerbe.h"
#include "Dunya.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dron.h"
#include "Effekt.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Esger.h"
#include "EsgerAnim.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Gulle.h"
#include "Hava.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Muhit.h"
#include "Net/UnrealNetwork.h"
#include "Obyekt.h"
#include "Partlayis.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Ses.h"
#include "TaktikiOyun.h"

using namespace gd;

namespace {
Basis fy(double a) { return Basis(V_UST, a); }
/// Kamera: həm valideyn, həm uşaq fəzası "ön = -z"
FTransform UeKamera(const Transform3D &T) { return FTransform(FMatrix(UeOn(-T.basis.c[2]), UeOn(T.basis.c[0]), UeOn(T.basis.c[1]), UeOn(T.origin) * METR)); }
} // namespace

AOyuncu::AOyuncu(const FObjectInitializer &O) : Super(O) {
	bOyuncu = true;
	Slot.AddDefaulted();
	Slot[0].S = &Silahlar::S(TEXT("M4A1"));
	Teref = 0;
	Ad = TEXT("Komandir");
	Kam = CreateDefaultSubobject<UCameraComponent>(TEXT("Kamera"));
	Kam->SetupAttachment(GetCapsuleComponent());
	Kam->SetFieldOfView(88);
	Kam->bUsePawnControlRotation = false;
	Kam->SetEnableFirstPersonFieldOfView(true);
	Kam->SetEnableFirstPersonScale(true);
	Kam->FirstPersonFieldOfView = 88;
	Kam->FirstPersonScale = .35f; // silah divarın içinə girmir
	Qollar = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Qollar"));
	Qollar->SetupAttachment(Kam);
	Qollar->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Qollar->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
	Qollar->SetBoundsScale(3);
	Qollar->SetCastShadow(false);
	OzBeden = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("OzBeden"));
	OzBeden->SetupAttachment(GetCapsuleComponent());
	OzBeden->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	OzBeden->SetOnlyOwnerSee(true);
	OzBeden->SetCastShadow(false); // kölgəni tam gövdə salır
	OzBeden->SetBoundsScale(2);
	OzBeden->SetVisibility(false);
	Iq = CreateDefaultSubobject<USpotLightComponent>(TEXT("Iq"));
	Iq->SetupAttachment(Kam);
	Iq->SetRelativeLocation(FVector(30, 8, -10));
	Iq->SetIntensityUnits(ELightUnits::Candelas);
	Iq->SetIntensity(16);
	Iq->SetAttenuationRadius(12000);
	Iq->SetOuterConeAngle(17);
	Iq->SetInnerConeAngle(3);
	Iq->VolumetricScatteringIntensity = .5f;
	Iq->SetVisibility(false);
	// öz bədəni: tam gövdə yalnız kölgə salır, aşağı baxanda görünən hissə OzBeden-dir
	GetMesh()->SetOwnerNoSee(true);
	GetMesh()->bCastHiddenShadow = true;
	AutoPossessPlayer = EAutoReceiveInput::Disabled;
}

void AOyuncu::BeginPlay() {
	Super::BeginPlay();
	if (Server()) { // Kimlik spawn-dan əvvəl doldurulur
		Ad = Kimlik.Ad;
		Teref = Kimlik.Teref;
		bGorunus = true;
		GorunusQur();
	}
}
void AOyuncu::GorunusQur() {
	if (!ModelQur(Teref == 0 ? TEXT("m01") : TEXT("m03"))) return;
	const int32 No = GetMesh()->GetMaterialIndex(TEXT("body"));
	if (Teref == 0 && No != INDEX_NONE) GetMesh()->SetMaterial(No, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Material/m01_body_dost.m01_body_dost")));
	YerAyagi();
}
void AOyuncu::PawnClientRestart() {
	Super::PawnClientRestart();
	YerliQur();
}
/// Birinci şəxs hissəsi: yalnız bu kompüterin öz oyunçusunda
void AOyuncu::YerliQur() {
	if (bYerli) return;
	bYerli = true;
	USkeletalMesh *Q = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Esger/qollar.qollar"));
	if (!Q) return;
	Qollar->SetSkeletalMeshAsset(Q);
	Qollar->SetAnimInstanceClass(UEsgerAnim::StaticClass());
	QolAnim = Cast<UEsgerAnim>(Qollar->GetAnimInstance());
	Qollar->AddTickPrerequisiteActor(this);
	QolS.qur(Q->GetRefSkeleton());
	qs.qur(&QolS);
	const Basis B = fy(-.42) * Govde::R180;
	QolT = Transform3D(B, -(B * V(0, 1.70, .10)));
	Qollar->SetRelativeTransform(UeAktor(QolT));
	qs.barmaq(SAG, TUTMA_SAG);
	qs.barmaq(SOL, TUTMA_SOL);
	mp = V(.118, -.132, -.315);
	bHazir = true;
	OnCharacterMovementUpdated.AddUniqueDynamic(this, &AOyuncu::HereketBitdi);
	Silahlandir({ TEXT("M4A1"), TEXT("P38") }, 3, 2, 2);
	SilahYenile(.02, false, 0, false);
	if (ATaktikiOyun *G = ATaktikiOyun::Al(this)) G->YerliOyuncu(this);
}

// ---------- şəbəkə ----------
/// Başqasının oyunçusu: pozası serverdən gələn haldan qurulur
void AOyuncu::UzaqTick(float Dt) {
	if (Server()) {
		BedenIsi(Dt);
		if (Beden.bOlu && !bReqdoll) Yixil(FVector::ZeroVector, 3, Merkez() / METR);
		if (!bReqdoll && GetController()) SetActorRotation(FRotator(0, GetControlRotation().Yaw, 0));
	}
	if (bReqdoll || !bGorunus) return;
	Durus = FMath::Min<int32>(Net.Durus, 2);
	Kapsul(Dt);
	UzaqPoza(Dt);
}
void AOyuncu::NetYaz(double Dt) {
	if (GetNetMode() == NM_Standalone) return;
	FCanliNet N;
	N.Silah = uint8(SilahNo);
	N.Durus = uint8(Durus);
	N.Bayraq = (bNisan || (Patronda() > 0 && t - son_at < 1.5) ? FCanliNet::NISAN : 0) | FCanliNet::HAZIR | (Silah.Dq == EDaraq::Raket && !W().bLule ? FCanliNet::BORU_BOS : 0) | (SusQ() ? FCanliNet::SUS : 0) | (LzNov == 1 ? FCanliNet::LAZER : LzNov == 2 ? FCanliNet::LAZER_IQ : 0);
	N.Doldur = DolU >= 0 ? uint8(1 + FMath::Clamp(DolU * 254, 0.0, 254.0)) : 0;
	N.Meyl = int16(FMath::Clamp(meyl, -1.5, 1.5) * 10000);
	N.Baxis = int16(FMath::Clamp(FRotator::NormalizeAxis(GetActorRotation().Yaw), -180.0, 180.0) * 180);
	N.Hereket = Net.Hereket;
	if (Controller) Controller->SetControlRotation(FRotator(FMath::RadiansToDegrees(meyl), GetActorRotation().Yaw, 0));
	if (Server()) {
		Net = N;
		return;
	}
	if ((NetT -= Dt) > 0) return;
	NetT = 1 / 30.0;
	ServerHal(N);
}
void AOyuncu::ServerHal_Implementation(const FCanliNet &N) {
	const uint8 H = Net.Hereket;
	Net = N;
	Net.Hereket = H; // hərəkət ayrıca çağırışla gəlir
}
void AOyuncu::ServerAtis_Implementation(uint8 No, bool bSs, FVector_NetQuantize100 P, FVector_NetQuantize100 V, bool bIzli) {
	if (!Silahlar::Hami().IsValidIndex(No) || !Sagdir()) return;
	const FSilah &S = Silahlar::Hami()[No];
	const FVector Yon = FVector(V).GetSafeNormal();
	GetWorld()->GetSubsystem<UGulleSistemi>()->At(P, V, S.Patron, this, bIzli, true);
	AtisGoster(S, bSs, P, Yon);
	for (ACanli *K : Hami(GetWorld()))
		if (AEsger *E = Cast<AEsger>(K); E && E->Teref != Teref) E->SesEsitdi(Ayaq(), bSs ? 38 : 420);
	ATaktikiOyun::AtisYay(this, No, bSs, P, V, bIzli);
}
void AOyuncu::ServerDeydi_Implementation(const FDeymeNet &N) {
	if (Sagdir()) GetWorld()->GetSubsystem<UGulleSistemi>()->Deydi(N, this);
}
void AOyuncu::ServerMermi_Implementation(uint8 No, FVector_NetQuantize100 P, FVector_NetQuantizeNormal Yon, FVector_NetQuantize100 Arxa) {
	if (!Silahlar::Hami().IsValidIndex(No) || !Sagdir()) return;
	const FSilah &S = Silahlar::Hami()[No];
	if (S.Mermi == EMermi::Gulle) return;
	AMermi::At(this, P, Yon, S);
	if (S.Mermi == EMermi::Raket) AMermi::ArxaQaz(this, Arxa, Yon);
	if (!bYerli) AtisGoster(S, false, P, Yon);
	ATaktikiOyun::AtisYay(this, No, false, P, FVector(Yon), false);
	for (ACanli *K : Hami(GetWorld()))
		if (AEsger *E = Cast<AEsger>(K); E && E->Teref != Teref) E->SesEsitdi(Ayaq(), 420);
}
void AOyuncu::ServerQumbara_Implementation(FVector_NetQuantize100 P, FVector_NetQuantize100 V, bool bTs) {
	if (Sagdir()) AQumbara::At(this, P, V, bTs);
}
void AOyuncu::ServerYuk_Implementation(FVector_NetQuantize100 P, FVector_NetQuantizeNormal N, AActor *Hara) {
	if (Sagdir() && FVector::Dist(P, GetActorLocation()) < 500) AYuk::Qoy(this, P, N, Hara);
}
void AOyuncu::ServerYukPartlat_Implementation() {
	TArray<AYuk *> L;
	for (TActorIterator<AYuk> I(GetWorld()); I; ++I)
		if (I->Sahibi() == this) L.Add(*I);
	for (AYuk *Y : L) Y->Partla();
}
void AOyuncu::ServerEt_Implementation(AActor *A) {
	IElCat *E = Cast<IElCat>(A);
	if (E && E->Hazirdir() && Sagdir() && FVector::Dist(A->GetActorLocation(), GetActorLocation()) < 500) E->Et(this);
}
void AOyuncu::ServerSari_Implementation() {
	if (FYara *Y = Beden.Sarinacaq()) Beden.Sari(*Y);
}
void AOyuncu::ServerHereket_Implementation(uint8 K) { TekHereket(gd::Klip(FMath::Min<int32>(K, gd::K_SAY - 1))); }
void AOyuncu::KlientSursat_Implementation() {
	SursatVer();
	ATaktikiOyun::MesajY(this, TEXT("Sursat tamamlandı"));
}
void AOyuncu::KlientDeydi_Implementation(bool bOldu, float Uzq) {
	DeyT = GetWorld()->GetTimeSeconds();
	bOldurdu = bOldu;
	bZirehe = Uzq < 0;
	if (Server()) return;
	auto &St = GetWorld()->GetSubsystem<UGulleSistemi>()->Stat;
	St.Deyen++;
	St.Uzaq = FMath::Max(St.Uzaq, double(Uzq));
}
void AOyuncu::KlientZerbe_Implementation(bool bZireh, FVector_NetQuantizeNormal Yon) { ZerbeEffekti(bZireh, Yon); }
void AOyuncu::KlientDalga_Implementation(float Kpa) { DalgaEffekti(Kpa); }
void AOyuncu::AddimSesi(double Hz) {
	if (!Server()) return;
	const double Gc = S3(Hz > 3.6 ? 22.0 : 9.0, 3.5, 1.5);
	for (ACanli *K : Hami(GetWorld()))
		if (AEsger *E = Cast<AEsger>(K); E && E->Teref != Teref) E->SesEsitdi(Ayaq(), Gc);
}

bool AOyuncu::Bas(const FKey &K, bool bIlk) const {
	const auto *P = Cast<APlayerController>(GetController());
	return P && bIdare && !Beden.bHussuz && (bIlk ? P->WasInputKeyJustPressed(K) : P->IsInputKeyDown(K));
}
/// Bədənin və silahın düymələri: dronu idarə edəndə susur, xəritə açıq olanda siçan düymələri xəritəyə gedir
bool AOyuncu::Basili(const FKey &K) const { return !Dronda() && !(bXerite && K.IsMouseButton()) && Bas(K, false); }
bool AOyuncu::Indi(const FKey &K) const { return !Dronda() && !(bXerite && K.IsMouseButton()) && Bas(K, true); }
FVector AOyuncu::Goz() const { return bYerli ? FVector(Kam->GetComponentLocation()) : Super::Goz(); }

// ---------- silahlar ----------
void AOyuncu::Silahlandir(const TArray<FString> &Adlar, int32 Qm, int32 Ts, int32 Yk, bool bSs) {
	bSus = bSs;
	TmQ = Qm;
	TmT = Ts;
	TmY = Yk;
	Slot.Reset();
	for (const FString &A : Adlar) {
		FSlot &X = Slot.AddDefaulted_GetRef();
		X.S = &Silahlar::S(A);
		X.Rejim = X.S->avto ? 2 : 0;
		X.Sifir = X.S->sifir;
		X.Daraq = X.S->daraq - 1; // biri lülədədir
		X.Ehtiyat.Init(X.S->Tek() ? 1 : X.S->daraq, X.S->daraq_say);
	}
	Qumbara = Qm;
	Tustu = Ts;
	YukSay = Yk;
	if (const ATaktikiOyun *G = ATaktikiOyun::Al(this); G && G->S) DronSay = G->S->Dron;
	if (bHazir) Sec(0);
}
/// Qalan sursatın payı saxlanır: silah dəyişmək sursat artırmasın
void AOyuncu::SilahDeyis(const FString &Es, const FString &Tp) {
	if (Slot.Num() < 2 || !Sagdir()) return;
	const FString *Ad[2] = { &Es, &Tp };
	int32 Yn = -1;
	for (int32 I = 1; I >= 0; I--) {
		FSlot &X = Slot[I];
		if (*Ad[I] == X.S->Ad || Silahlar::No(**Ad[I]) < 0) continue;
		double Ql = X.Daraq;
		for (const int32 N : X.Ehtiyat) Ql += N;
		const double Tam = (X.S->Tek() ? 1.0 : double(X.S->daraq)) * X.S->daraq_say + X.S->daraq - 1;
		FSlot Y;
		Y.S = &Silahlar::S(*Ad[I]);
		Y.Rejim = Y.S->avto ? 2 : 0;
		Y.Sifir = Y.S->sifir;
		Y.Daraq = Y.S->daraq - 1;
		Y.Ehtiyat.Init(Y.S->Tek() ? 1 : Y.S->daraq, FMath::Clamp(FMath::CeilToInt32(Y.S->daraq_say * Ql / FMath::Max(Tam, 1.0)), 1, Y.S->daraq_say));
		X = Y;
		Yn = I;
	}
	if (Yn < 0) return;
	DeyHedef = -1;
	DeyVaxt = 0;
	if (bHazir) Sec(Yn);
	Ses::Ui(this, TEXT("daraq_otur"), -4);
}
void AOyuncu::SursatVer() {
	for (FSlot &X : Slot) X.Ehtiyat.Init(X.S->Tek() ? 1 : X.S->daraq, X.S->daraq_say);
	Qumbara = FMath::Max(Qumbara, TmQ);
	Tustu = FMath::Max(Tustu, TmT);
	YukSay = FMath::Max(YukSay, TmY);
	Ses::Ui(this, TEXT("daraq_otur"), -4);
}
void AOyuncu::Sec(int32 I) {
	Sl = I;
	Silah = *W().S;
	SilahNo = Silahlar::No(Silah.Ad);
	DolU = SurguT = AtT = -1;
	surgu_g = BarabanA = BarabanH = 0;
	SalvoQ = 0;
	bGilzVar = false;
	SilahQur(Kam, true);
	if (bSus && I == 0 && Silah.SusOlar()) { // səsboğucu silahın hissəsi kimi gizlənir və görünür
		SusMesh = NewObject<UStaticMeshComponent>(this);
		SusMesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Model/susdurucu.susdurucu")));
		SusMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		SusMesh->SetCanEverAffectNavigation(false);
		SusMesh->SetupAttachment(SilahKok);
		SusMesh->SetRelativeLocation(UeP(Silah.agiz + V(0, 0, .012)));
		SusMesh->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
		SusMesh->RegisterComponent();
		SilahHisse.Add(TEXT("susdurucu"), SusMesh);
		Govde.hisse.agiz = Silah.agiz + V(0, 0, -.16);
	}
	LazerQutusu();
	for (auto &H : SilahHisse) H.Value->SetCastShadow(false);
	Sifirla(W().Sifir);
}
void AOyuncu::Sifirla(int32 M) {
	W().Sifir = FMath::Clamp(M, Silah.sifir < 100 ? 50 : 100, Silah.Optikali() ? 1200 : 500);
	sifir_b = Balistika::SifirBucagi(Silah.Patron, W().Sifir, Silah.nh);
}
const TCHAR *AOyuncu::RejimAd() const {
	if (Silah.Mermi != EMermi::Gulle) return TEXT("");
	return Silah.surgulu ? TEXT("sürgülü") : (Silah.bPompa ? TEXT("pompa") : (W().Rejim == 2 ? TEXT("avto") : (W().Rejim == 1 ? TEXT("üçlü") : TEXT("tək"))));
}
void AOyuncu::Deyis(int32 I) {
	if ((I == Sl && DeyHedef < 0) || !Slot.IsValidIndex(I) || DeyVaxt > 0 || AtT >= 0) return;
	DeyHedef = I;
	DeyVaxt = .75;
	DolU = -1;
	bTetik = false;
	Ses::Ui(this, TEXT("toxunma"), -18);
}
void AOyuncu::QumbaraAt(bool bTs) {
	if (AtT >= 0 || DolU >= 0 || DeyVaxt > 0 || QoyT >= 0 || (bTs ? Tustu : Qumbara) <= 0) return;
	AtT = 0;
	bAtildi = false;
	bAtTustu = bTs;
	if (GetNetMode() != NM_Standalone) ServerHereket(uint8(gd::K_AT));
	Ses::Ui(this, TEXT("klik"), -8);
}
int32 AOyuncu::Qoyulan() const {
	int32 N = 0;
	for (TActorIterator<AYuk> I(GetWorld()); I; ++I) N += I->Sahibi() == this;
	return N;
}
/// Yükün yeri: baxılan səth, qarşı boşdursa qabaqdakı yer
bool AOyuncu::YukYeri(FHitResult &H) const {
	FCollisionQueryParams Q(NAME_None, false, this);
	const FVector A = Kam->GetComponentLocation(), I = Kam->GetForwardVector();
	if (GetWorld()->LineTraceSingleByChannel(H, A, A + I * 230, KANAL_GULLE, Q)) return true;
	const FVector On = A + I.GetSafeNormal2D() * 80;
	return GetWorld()->LineTraceSingleByChannel(H, On, On - FVector(0, 0, 260), KANAL_GULLE, Q);
}
void AOyuncu::YukQoy() {
	if (YukSay <= 0 || QoyT >= 0 || AtT >= 0 || DolU >= 0 || DeyVaxt > 0) return;
	FHitResult H;
	if (!YukYeri(H)) {
		ATaktikiOyun::MesajY(this, TEXT("Yük üçün səthə yaxınlaş"));
		return;
	}
	QoyT = 0;
	Ses::Ui(this, TEXT("toxunma"), -12);
}
void AOyuncu::DurbinQoy(bool b) {
	if (bDurbin == b || (b && (DolU >= 0 || AtT >= 0 || QoyT >= 0))) return;
	bDurbin = b;
	Ses::Ui(this, TEXT("toxunma"), -12, 1.2);
}
void AOyuncu::YukPartlat() {
	if (!Qoyulan()) return;
	Ses::Ui(this, TEXT("klik"), -4);
	ServerYukPartlat();
}
void AOyuncu::GilzAt() {
	if (!*Silah.GilzAd) return;
	const double Yn = Govde.hisse.gilz.x;
	const FVector Gv = FMath::Abs(Yn) < .004 ? FVector(randf_range(-.4, .4), randf_range(-.3, .5), randf_range(-2.4, -1.4)) : FVector(randf_range(.1, 1.5), (Yn < 0 ? -1 : 1) * randf_range(3.0, 4.6), randf_range(.9, 1.9)); // sağa, sola və ya aşağı
	FTransform G = SilahYeri();
	G.SetLocation(G.TransformPosition(UeP(Govde.hisse.gilz)));
	if (AEffekt *F = AEffekt::Al(this)) F->Gilz(G, Kam->GetComponentQuat().RotateVector(Gv) + GetVelocity() / METR, Silah.GilzAd);
}
void AOyuncu::Dalga(double Kpa, const FVector &P, ACanli *Kim) {
	Super::Dalga(Kpa, P, Kim);
	if (Kpa < .4) return;
	if (bYerli) DalgaEffekti(Kpa);
	else KlientDalga(float(Kpa));
}
void AOyuncu::DalgaEffekti(double Kpa) {
	sars = minf(sars + Kpa / 14, 1.6);
	tepme_v += V2(randfn(0, 1), randf_range(.3, 1)) * minf(Kpa / 9, 4);
	if (Kpa > 12) ZerbeT = maxf(ZerbeT, minf(Kpa / 60, 1));
}

/// F: qarşıdakı əşya və ya girov
void AOyuncu::ElIsi(double Dt) {
	if ((ElAxtar -= Dt) < 0) {
		ElAxtar = .12;
		const AActor *Kohne = ElH.Get();
		ElH = nullptr;
		double En = .55;
		for (TActorIterator<AActor> I(GetWorld()); I; ++I) {
			const IElCat *E = Cast<IElCat>(*I);
			if (!E || !E->Hazirdir()) continue;
			const ACanli *C = Cast<ACanli>(*I);
			const FVector V = (C ? C->Merkez() : I->GetActorLocation() + FVector(0, 0, 20)) - Kam->GetComponentLocation();
			if (V.Size() > E->ElUzaq()) continue;
			const double K = FVector::DotProduct(V.GetSafeNormal(), Kam->GetForwardVector());
			if (K > En) En = K, ElH = *I;
		}
		if (ElH.Get() != Kohne) ElT = 0;
	}
	IElCat *E = Cast<IElCat>(ElH.Get());
	if (!E || !(Sn.bVar ? Sn.bEl : Basili(EKeys::F))) {
		ElT = 0;
		return;
	}
	if ((ElT += Dt) >= E->ElMuddet()) {
		ElT = 0;
		ElH = nullptr;
		ElAxtar = .6;
		ServerEt(Cast<AActor>(E));
	}
}
/// Dəstəyə əmrlər: F5 arxamca, F6 dayan, F7 / orta düymə ora get, F8 basdır, F9 atəş icazəsi
void AOyuncu::Emrler() {
	const bool bGet = Bas(EKeys::F7, true) || Bas(EKeys::MiddleMouseButton, true), bBas = Bas(EKeys::F8, true), bIz = Bas(EKeys::F5, true), bDr = Bas(EKeys::F6, true);
	if (Bas(EKeys::F9, true)) ServerEmr(4, FVector::ZeroVector, FVector::ForwardVector);
	if (!bGet && !bBas && !bIz && !bDr) return;
	FHitResult H;
	FVector Yn;
	if (!BaxisYeri(H, 400, &Yn) && (bGet || bBas)) return;
	ServerEmr(bIz ? 0 : (bDr ? 1 : (bGet ? 2 : 3)), H.ImpactPoint, Yn);
}
void AOyuncu::ServerEmr_Implementation(uint8 Emr, FVector_NetQuantize100 P, FVector_NetQuantizeNormal Yon) { EmrVer(Emr, P, Yon); }
/// Serverdə: 0 arxamca, 1 dayan, 2 ora get, 3 basdır, 4 atəş icazəsi
void AOyuncu::EmrVer(int32 Emr, const FVector &P, const FVector &Yon) {
	if (!Sagdir()) return;
	TArray<AEsger *> D;
	for (ACanli *K : Hami(GetWorld()))
		if (AEsger *E = Cast<AEsger>(K); E && E->bDeste && (E->Doyuscu() || E->bAzad)) D.Add(E);
	if (!D.Num()) return;
	if (ASizma *Sz = Emr == 4 ? ASizma::Al(this) : nullptr) {
		Sz->bSerbest = !Sz->bSerbest;
		ATaktikiOyun::Mesaj(this, Sz->bSerbest ? TEXT("Atəş sərbəstdir!") : TEXT("Atəş kəs! Mənimlə birlikdə."), Ad);
		return;
	}
	if (Emr == 4) {
		AEsger::bAtesIcaze = !AEsger::bAtesIcaze;
		ATaktikiOyun::Mesaj(this, AEsger::bAtesIcaze ? TEXT("Atəş sərbəstdir!") : TEXT("Atəş kəs! Yalnız əmrlə."), Ad);
		return;
	}
	const bool bIz = Emr == 0, bDr = Emr == 1, bGet = Emr == 2;
	int32 N = 0;
	const FVector Sg = FVector::CrossProduct(FVector::UpVector, Yon).GetSafeNormal();
	for (AEsger *E : D) {
		if (bIz) E->Emr(AEsger::IZLE);
		else if (bDr) E->Emr(AEsger::DUR);
		else if (E->bGirov) continue;
		else if (bGet) E->Emr(AEsger::GET, P + Sg * ((N % 2 ? 1 : -1) * (100 + 140 * (N / 2))) - Yon.GetSafeNormal2D() * 60);
		else E->Basdirma(P, 7);
		N++;
	}
	ATaktikiOyun::Mesaj(this, bIz ? TEXT("Arxamca!") : (bDr ? TEXT("Mövqe tut!") : (bGet ? TEXT("Ora irəlilə!") : TEXT("Ora basdırma atəşi!"))), Ad);
}

// ---------- zərbə ----------
void AOyuncu::Bastir(double X) {
	Super::Bastir(X * .6);
	sars = minf(sars + X * .12, 1);
}
void AOyuncu::Zirehe(double E, const FGulle &B) {
	Super::Zirehe(E, B);
	if (B.Sahib.IsValid()) SonVuran = B.Sahib;
	const FVector Yn = (B.Bas - B.P).GetSafeNormal();
	if (bYerli) ZerbeEffekti(true, Yn);
	else KlientZerbe(true, Yn);
}
/// Zərbənin oyunçunun özündə hiss olunan tərəfi: kamera, ekran, istiqamət
void AOyuncu::ZerbeEffekti(bool bZireh, const FVector &Yn) {
	if (Dronda()) { // özünə atəş açılır
		DronaKec(false);
		ATaktikiOyun::MesajY(this, TEXT("Sənə atəş açırlar! Dron yerində qalır, V ilə qayıdırsan"), TEXT("Dron"));
	}
	bXerite = false;
	ZerbeYon.Add({ GetWorld()->GetTimeSeconds(), Yn.Rotation().Yaw });
	if (ZerbeYon.Num() > 4) ZerbeYon.RemoveAt(0);
	if (bZireh) {
		Bastir(1.2);
		ZerbeT = .5;
		sars = 1.1;
		tepme_v += V2(randfn(0, 2), 2.5);
		Ses::Ui(this, TEXT("beden"), -4);
		return;
	}
	ZerbeT = 1;
	sars = 1.2;
	tepme_v += V2(randfn(0, 2), 2);
	burul_v += randfn(0, 1.5);
	yer_v += V2(randfn(0, .3), -.5);
}
void AOyuncu::Vuruldu(const FGulle &B, int32 Z, const FVector &Imp, const FVector &P) {
	Super::Vuruldu(B, Z, Imp, P);
	UE_LOG(LogTaktiki, Display, TEXT("OYUNÇU YARA %.0f s %s: kim %s, %.0f m, %s, ayaq %.2f qol %.2f qan %.2f axın %.2f%s"), GetWorld()->GetTimeSeconds(), *Ad, B.Sahib.IsValid() ? *FString::Printf(TEXT("%s (%s)"), *GetNameSafe(B.Sahib.Get()), *B.Ad.ToString()) : *GetNameSafe(B.Atan.Get()), B.Sahib.IsValid() ? FVector::Dist(B.Sahib->GetActorLocation(), GetActorLocation()) / METR : B.Atan.IsValid() ? FVector::Dist(B.Atan->GetActorLocation(), GetActorLocation()) / METR : -1.0, FBeden::HisseAdi(Zona::Hisse(Z)), Beden.Ayaq, Beden.Qol, Beden.Qan, Beden.Axin(), Beden.bOlu ? TEXT(" ölüm") : TEXT(""));
	const FVector Yn = (B.Bas - B.P).GetSafeNormal();
	if (bYerli) ZerbeEffekti(false, Yn);
	else KlientZerbe(false, Yn);
}
void AOyuncu::Yixil(const FVector &Imp, int32 Z, const FVector &P) {
	if (bReqdoll) return;
	if (!bYerli) {
		Super::Yixil(Imp, Z, P);
		SetActorTickEnabled(true);
		return;
	}
	DronaKec(false);
	bXerite = false;
	LzNov = 0;
	Qollar->SetVisibility(false);
	OzBeden->SetVisibility(false);
	for (auto &H : SilahHisse) H.Value->SetVisibility(false);
	const FVector Yer = Kam->GetComponentLocation();
	Super::Yixil(Imp, Z, P);
	GetMesh()->SetOwnerNoSee(false);
	SetActorTickEnabled(true);
	Kam->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
	Kam->SetWorldLocation(Yer);
	Iq->SetVisibility(false);
}
void AOyuncu::Deydi(ACanli *K, double M) {
	KlientDeydi(K->Beden.bOlu, float(M));
}

// ---------- cihaz ----------
void AOyuncu::CihazQoy(bool b) {
	bCihaz = b;
	bIstilik = false;
	Ses::Ui(this, TEXT("klik"), -14);
	GorunusYenile();
}
void AOyuncu::IstilikQoy(bool b) {
	(Dronda() ? bDronIst : bIstilik) = b;
	Ses::Ui(this, TEXT("klik"), -12, 1.25);
	GorunusYenile();
}
void AOyuncu::LazerQoy(int32 Nov) {
	LzNov = Nov;
	GorunusYenile();
}
void AOyuncu::GorunusYenile() {
	const bool bIst = Istilik();
	if (AMuhit *M = AMuhit::Al(GetWorld())) {
		M->Cihaz(bCihaz && !bIst && !Dronda());
		M->Istilik(bIst);
		if (!Dronda()) M->Parazit(0);
	}
	Iq->SetVisibility(bCihaz && LzNov == 2 && !bReqdoll);
}
/// Qollar bədəndən sərindir, lülə atəşdən qızır
void AOyuncu::Isti(bool b) {
	Super::Isti(b);
	if (bYerli) IstiQoy(Qollar, b, .60), IstiQoy(OzBeden, b, .80);
}
/// Lazer qutusu lülənin yanında, sol əlin qabağındadır
void AOyuncu::LazerQutusu() {
	LzMesh = nullptr;
	UStaticMesh *M = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Model/lazer_qutu.lazer_qutu"));
	if (!M || !bYerli) return;
	LzMesh = NewObject<UStaticMeshComponent>(this);
	LzMesh->SetStaticMesh(M);
	LzMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	LzMesh->SetCanEverAffectNavigation(false);
	LzMesh->SetupAttachment(SilahKok);
	LzMesh->SetRelativeLocation(UeP(LazerYeri()));
	if (Silah.tapanca) LzMesh->SetRelativeScale3D(FVector(.72));
	LzMesh->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
	LzMesh->RegisterComponent();
	SilahHisse.Add(TEXT("lazer"), LzMesh);
}
/// Silah fəzasında qutunun mərkəzi
Vector3 AOyuncu::LazerYeri() const {
	if (Silah.tapanca) return V(0, Silah.agiz.y - .034, Silah.agiz.z + .040);
	const double Z = clampf(Silah.sol_el.z - .055, Silah.agiz.z + .07, Silah.agiz.z + .45);
	return V(.036, Silah.agiz.y - .006, Z);
}
/// Nişan alanda şüa güllənin gedəcəyi xəttə paraleldir, beldən isə lülə ilə birlikdə gəzir və 40 m-də nişan xəttini kəsir
void AOyuncu::LazerXetti(FVector &A, FVector &Yon) const {
	if (!bYerli) return Super::LazerXetti(A, Yon);
	const FTransform S = SilahYeri();
	A = S.TransformPosition(UeP(LazerYeri() + V(0, 0, -.045)));
	const FVector Ox = S.TransformVectorNoScale(FVector(0, -1, 0)).GetSafeNormal(), Ns = NisanXetti();
	// silah kənara dönübsə (qaçış, daraq) şüa da lülənin ardınca gedir
	const double K = FVector::DotProduct(Ox, Ns) > .985 && DolU < 0 && DeyVaxt <= 0 ? 1 : 0;
	const FVector Hd = (Kam->GetComponentLocation() + Ns * (Nq.M > 0 ? FMath::Clamp(Nq.M, 3.0, 400.0) : 100.0) * METR - A).GetSafeNormal(); // ləkə xaçın göstərdiyi yerə düşür
	Yon = K > 0 ? Hd : Ox;
}

// ---------- dron ----------
void AOyuncu::GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const {
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(AOyuncu, Dron, COND_OwnerOnly);
}
bool AOyuncu::Dronda() const { return bDronBax && IsValid(Dron) && !Dron->bDusdu; }
void AOyuncu::OnRep_Dron() {
	if (IsValid(Dron) && bDronGozle) {
		bDronGozle = false;
		DronaKec(true);
	}
}
/// V: dron yoxdursa buraxır, varsa görüntüyə keçir və ya özünə qayıdır (dron havada asılı qalır)
void AOyuncu::DronDuyme() {
	if (IsValid(Dron) && !Dron->bDusdu) {
		DronaKec(!Dronda());
		return;
	}
	if (bDronGozle) return;
	if (DronSay <= 0) {
		ATaktikiOyun::MesajY(this, TEXT("Dron qalmayıb"));
		return;
	}
	FHitResult H;
	FCollisionQueryParams Q(NAME_None, false, this);
	const FVector A = Kam->GetComponentLocation(), On = Kam->GetForwardVector().GetSafeNormal2D();
	if (GetWorld()->SweepSingleByChannel(H, A, A + FVector(0, 0, 600), FQuat::Identity, KANAL_BAXIS, FCollisionShape::MakeSphere(28), Q)) {
		ATaktikiOyun::MesajY(this, TEXT("Dronu açıq yerdən burax"));
		return;
	}
	const FVector P = A + FVector(0, 0, 25) + (GetWorld()->SweepSingleByChannel(H, A, A + On * 110, FQuat::Identity, KANAL_BAXIS, FCollisionShape::MakeSphere(28), Q) ? FVector::ZeroVector : On * 100);
	DronSay--;
	bDronGozle = true;
	ServerDron(P, float(GetActorRotation().Yaw));
	if (!Server()) return;
	if (IsValid(Dron)) OnRep_Dron();
	else bDronGozle = false, DronSay++;
}
void AOyuncu::ServerDron_Implementation(FVector_NetQuantize100 P, float Yaw) {
	if (!Sagdir() || (IsValid(Dron) && !Dron->bDusdu) || FVector::Dist(P, GetActorLocation()) > 500) return;
	Dron = ADron::Burax(this, P, Yaw);
}
void AOyuncu::DronaKec(bool b) {
	auto *Pc = Cast<APlayerController>(GetController());
	if (!bYerli || b == bDronBax) return;
	if (b && (!Pc || !IsValid(Dron))) return;
	bDronBax = b;
	bXerite = false;
	if (b && Dron->Batareya > ADron::BATAREYA - 1) bDronIst = AMuhit::Al(GetWorld())->Gecedir(); // gecə birbaşa istilik kamerası ilə qalxır
	if (Pc) {
		Pc->SetViewTarget(b ? static_cast<AActor *>(Dron) : this);
		if (Pc->PlayerCameraManager) Pc->PlayerCameraManager->SetGameCameraCutThisFrame();
		if (b) Pc->SetAudioListenerOverride(GetCapsuleComponent(), FVector(0, 0, 60), FRotator::ZeroRotator);
		else Pc->ClearAudioListenerOverride();
	}
	Ses::Qulaq = b ? this : nullptr;
	Ses::Ui(this, TEXT("klik"), -8, b ? 1.3 : .9);
	GorunusYenile();
}
void AOyuncu::DronBitdi(bool bSg) {
	DronaKec(false);
	bDronGozle = false;
	if (bSg) DronSay++;
	ATaktikiOyun::MesajY(this, bSg ? TEXT("Dron qayıtdı, batareya dəyişdirildi") : TEXT("Siqnal kəsildi: aparat vuruldu"), TEXT("Dron"));
	Ses::Ui(this, bSg ? TEXT("toxunma") : TEXT("fit"), -12);
}
void AOyuncu::KlientDronItdi_Implementation() {
	if (bDronBax) DronaKec(false);
}
void AOyuncu::ServerKesf_Implementation(const TArray<ACanli *> &L) {
	if (ATaktikiOyun *G = ATaktikiOyun::Al(this); G && L.Num() < 40) G->KesfM(uint8(Teref), L);
}
bool AOyuncu::BaxisYeri(FHitResult &H, double M, FVector *Yn) const {
	const USceneComponent *K = Dronda() ? static_cast<const USceneComponent *>(Dron->Kam) : Kam;
	FCollisionQueryParams Q(NAME_None, false, this);
	if (Dronda()) Q.AddIgnoredActor(Dron);
	const FVector A = K->GetComponentLocation(), I = K->GetForwardVector();
	if (Yn) *Yn = I;
	return GetWorld()->LineTraceSingleByChannel(H, A, A + I * (Dronda() ? 1500 : M) * METR, KANAL_GULLE, Q);
}

// ---------- topçu və xəritə ----------
/// Birinci basış hədəfi göstərir, 5 saniyə ərzində ikinci basış atəşi çağırır
bool AOyuncu::HedefYeri(FVector &P) const {
	if (const ATexnika *T = Cast<ATexnika>(Minik)) {
		P = T->NisanP;
		return true;
	}
	FHitResult H;
	if (!Minik && BaxisYeri(H, 900)) {
		P = H.ImpactPoint;
		return true;
	}
	const ADunya *D = ADunya::Al(this);
	const auto *Pc = Cast<APlayerController>(GetController());
	if (!D || !Pc || !Pc->PlayerCameraManager) return false;
	const FVector A = Pc->PlayerCameraManager->GetCameraLocation() / METR;
	FVector C;
	if (!Qarabag::FTorpaq::Al().Sua(FVector(A.X + D->M0.X, A.Y + D->M0.Y, A.Z + D->H0), Pc->PlayerCameraManager->GetCameraRotation().Vector(), 5000, C)) return false;
	P = FVector(C.X - D->M0.X, C.Y - D->M0.Y, C.Z - D->H0) * METR;
	return true;
}
bool AOyuncu::DestekIsi() {
	AQosun *Q = TopcuT > 0 ? AQosun::Al(this) : nullptr;
	if (!Q) return false;
	static const FKey L[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven };
	for (int32 I = 0; I < AQosun::D_SAY; I++)
		if (Bas(L[I], true)) {
			if (Q->Say(I)) Q->Secilen = I, TopcuT = 8, bYaxinT = false, Ses::Ui(this, TEXT("klik"), -8, 1.2);
			else ATaktikiOyun::MesajY(this, TEXT("Bu dəstək qalmayıb"), AQosun::DestekAd(I));
		}
	return true;
}
void AOyuncu::TopcuDuyme() {
	ATaktikiOyun *G = ATaktikiOyun::Al(this);
	if (!G || !G->S) return;
	if (AQosun *Q = AQosun::Al(this)) { // Qarabağ döyüşü: topçu, aviasiya, PUA
		if (!Q->DestekVar()) {
			ATaktikiOyun::MesajY(this, TEXT("Dəstək qalmayıb"), TEXT("Qərargah"));
		} else if (TopcuT > 0) {
			if (double M; !bYaxinT && UZerbeSistemi::YaxinDost(GetWorld(), 0, TopcuP / METR, AQosun::DestekR(Q->Secilen), &M) && M >= AQosun::DestekMin(Q->Secilen)) {
				bYaxinT = true; // zərbə dalğası bizimkilərə çatır: əmr bir dəfə də soruşulur
				TopcuT = 6;
				Ses::Ui(this, TEXT("tx_siren"), -8);
				return;
			}
			TopcuT = 0;
			bYaxinT = false;
			Q->Cagir(this, TopcuP);
		} else if (bXerite || HedefYeri(TopcuP)) {
			if (bXerite) TopcuP = G->XeriteYeri(XrK);
			if (!Q->Say(Q->Secilen)) Q->Novbeti();
			TopcuT = 8;
			bYaxinT = false;
			Ses::Ui(this, TEXT("klik"), -8, 1.2);
		} else {
			ATaktikiOyun::MesajY(this, TEXT("Hədəf görünmür, yerə və ya binaya bax"));
		}
		return;
	}
	if (G->TopcuSay <= 0) {
		ATaktikiOyun::MesajY(this, G->S->Topcu ? TEXT("Batareyanın mərmisi qurtarıb") : TEXT("Bu əməliyyatda topçu dəstəyi yoxdur"));
		return;
	}
	if (TopcuT > 0) {
		TopcuT = 0;
		ServerTopcu(TopcuP);
		return;
	}
	FHitResult H;
	if (bXerite) TopcuP = G->XeriteYeri(XrK);
	else if (BaxisYeri(H, 900)) TopcuP = H.ImpactPoint;
	else {
		ATaktikiOyun::MesajY(this, TEXT("Hədəf çox uzaqdır"));
		return;
	}
	TopcuT = 5;
	Ses::Ui(this, TEXT("klik"), -8, 1.2);
	ATaktikiOyun::MesajY(this, FString::Printf(TEXT("155 mm, 6 mərmi, hədəfə %.0f m. Təsdiq: yenə N"), FVector::Dist2D(TopcuP, GetActorLocation()) / METR), TEXT("Topçu"));
}
void AOyuncu::ServerTopcu_Implementation(FVector_NetQuantize100 P) {
	if (ATaktikiOyun *G = ATaktikiOyun::Al(this); G && Sagdir()) G->TopcuCagir(this, P);
}
void AOyuncu::XeriteIsi() {
	if (Bas(EKeys::M, true)) {
		bXerite = !bXerite;
		Ses::Ui(this, TEXT("toxunma"), -16);
		if (const ATaktikiOyun *G = ATaktikiOyun::Al(this); G && bXerite) XrK = G->XeriteNoqtesi(GetActorLocation());
	}
	const ATaktikiOyun *G = ATaktikiOyun::Al(this);
	if (!bXerite || !G) return;
	if (Bas(EKeys::LeftMouseButton, true)) {
		if (G->Deste.Num()) {
			const FVector P = G->XeriteYeri(XrK);
			ServerEmr(2, P, (P - GetActorLocation()).GetSafeNormal2D());
		} else {
			ATaktikiOyun::MesajY(this, TEXT("Bu əməliyyatda dəstə yoxdur"));
		}
	}
	if (Bas(EKeys::RightMouseButton, true)) {
		const FVector P = G->XeriteYeri(XrK);
		bIsare = !(bIsare && FVector::Dist2D(P, Isare) < 600); // nişanın üstünə basanda silinir
		Isare = P + FVector(0, 0, 150);
		Ses::Ui(this, TEXT("klik"), -12);
	}
}
// ---------- atış ----------
/// Ekrandakı xaçın (optikada: kameranın ortası), kollimator nöqtəsinin və ya arpacığın göstərdiyi istiqamət.
/// Güllə məhz bu xətlə gedir: ekranda görünməyən heç bir kənaraçıxma yoxdur
FVector AOyuncu::NisanXetti() const {
	if (Optikada()) return Kam->GetForwardVector();
	Vector2 f = (tepme + sirg) * .55; // geri təpmənin kameraya düşməyən payı
	if (nisan_k > .5 && Silah.Optik == EOptik::Mexaniki) f = f * (std::abs(Silah.agiz.z) / (Silah.goz + std::abs(Silah.agiz.z))); // göz arpacığın ucunu görür
	return Kam->GetComponentQuat().RotateVector(UeOn(Basis::from_euler(V(f.y, f.x, 0)) * V_ON)).GetSafeNormal();
}
/// Güllənin başlanğıcı (m) və lülənin istiqaməti
void AOyuncu::AtesXetti(FVector &A, FVector &Yon, FNisYer &N) const {
	const FVector Kp = Kam->GetComponentLocation() / METR, Y = NisanXetti();
	const bool bNis = nisan_k > .8;
	N = NisanYeri(Kp * METR, Y);
	FCollisionQueryParams Q(SCENE_QUERY_STAT(AtesXetti), true, this);
	if (Minik) Q.AddIgnoredActor(Minik);
	auto Bagli = [&](const FVector &X, const FVector &Z) {
		FHitResult H;
		return GetWorld()->LineTraceSingleByChannel(H, X * METR, Z * METR, KANAL_GULLE, Q);
	};
	// nişanda güllə göz xəttindən çıxır: xaçın gördüyünü qabaqdakı daş və ya divarın kənarı tutmasın
	A = bNis ? Kp + Y * .6 : Agiz() / METR;
	const FVector Ht = N.M > 0 ? N.T : Kp + Y * 300;
	const double M = FVector::Dist(Ht, Kp);
	if (bNis ? Bagli(Kp, A) : Bagli(Kp, A) || (M > 4 && Bagli(A, A + (Ht - A).GetSafeNormal() * 3))) A = Kp + Y * .1;
	if (NisRejim == N_EL && bNis) { // əl ilə: sıfırlanan məsafə, külək və yamac atıcının öz işidir
		const FQuat Kq = Kam->GetComponentQuat();
		Yon = FQuat(Kq.GetRightVector(), -sifir_b).RotateVector(Y);
		if (const FVector Al = Kp - Kq.GetUpVector() * Silah.nh + Yon * .6; M < 4 || !Bagli(Al, Al + Yon * 3)) A = Al;
		return;
	}
	Yon = (Ht - A).GetSafeNormal();
	if (M < 6 || N.M < 0) return;
	Balistika::Tusla(Silah.Patron, A, Ht, GetVelocity() / METR, NisRejim == N_TAM ? N.V : FVector::ZeroVector, Yon, &N.Tu);
}
bool AOyuncu::QabaqYeri(FVector &P) const {
	if (NisRejim != N_MESAFE || !Optikada() || Nq.M < 15 || Silah.Mermi != EMermi::Gulle) return false;
	const AActor *X = Nq.Kim.Get();
	const ACanli *C = Cast<ACanli>(X);
	const ATexnika *Tx = Cast<ATexnika>(X);
	const FVector Vh = C ? C->GetVelocity() / METR : Tx ? Tx->SuretV() : FVector::ZeroVector;
	if (Vh.Size() < .5) return false;
	const FVector Mk = C ? C->Merkez() : Tx->Merkez();
	FVector Yon;
	double Tu = 0;
	if (!Balistika::Tusla(Silah.Patron, Kam->GetComponentLocation() / METR, Mk / METR, GetVelocity() / METR, Vh, Yon, &Tu)) return false;
	P = Mk + Vh * Tu * METR;
	return true;
}
AOyuncu::FNisYer AOyuncu::NisanYeri(const FVector &A, const FVector &Y) const {
	FNisYer N;
	const UWorld *W = GetWorld();
	FCollisionQueryParams Q(SCENE_QUERY_STAT(NisanYeri), true, this);
	Q.bReturnPhysicalMaterial = true;
	if (Minik) Q.AddIgnoredActor(Minik);
	constexpr double UZAQ = 3000;
	double Uz = -1;
	FVector P = A;
	for (int32 I = 0; I < 8; I++) { // şüşənin arxasına baxır
		FHitResult H;
		if (!W->LineTraceSingleByChannel(H, P, A + Y * UZAQ * METR, KANAL_GULLE, Q)) break;
		if (const UPhysicalMaterial *M = H.PhysMaterial.Get(); M && int32(M->SurfaceType) == int32(EMat::Suse) + 1) {
			P = H.ImpactPoint + Y * 2;
			continue;
		}
		Uz = FVector::Dist(A, H.ImpactPoint) / METR;
		N.Kim = H.GetActor();
		break;
	}
	// toqquşma torundan kənarda yer hündürlük xəritəsindən oxunur
	if (const ADunya *D = ADunya::Al(this); D && (Uz < 0 || !D->Toqqusur(A / METR + Y * Uz)))
		if (FVector C; D->YereSua(A, Y, UZAQ, C))
			if (const double Uy = FVector::Dist(A, C) / METR; Uz < 0 || Uy < Uz - 3) Uz = Uy, N.Kim = nullptr;
	auto Suret = [](const AActor *X) { const auto *T = Cast<ATexnika>(X); const auto *H = Cast<AHava>(X); return T ? T->SuretV() : H ? H->V : Cast<ACanli>(X) ? X->GetVelocity() / METR : FVector::ZeroVector; };
	if (const AActor *X = N.Kim.Get(); !Cast<ACanli>(X) && !Cast<ATexnika>(X) && !Cast<AHava>(X)) { // xaç hədəfin yanındadır (qabağına nişan alır): məsafə hədəfinki
		double En = 1e9;
		auto Bax_ = [&](const AActor *K, const FVector &Mk, double R) {
			const FVector V = Mk - A;
			const double L = FVector::DotProduct(V, Y) / METR;
			if (L < 15 || L > (Uz < 0 ? UZAQ : Uz + R)) return;
			const double Kn = (V - Y * L * METR).Size() / METR;
			if (Kn > R + Suret(K).Size() * L / 600 || Kn / L >= En) return;
			FHitResult H;
			if (W->LineTraceSingleByChannel(H, A, Mk, KANAL_GULLE, Q) && H.GetActor() != K) return;
			En = Kn / L;
			N.M = L;
			N.Kim = K;
		};
		for (const ACanli *K : Hami(W))
			if (K != this && K->Sagdir() && K->Teref != Teref && !K->bIcerde) Bax_(K, K->Merkez(), 1.1);
		for (const ATexnika *K : ATexnika::Hami(W))
			if (K->Sagdir() && K != Minik) Bax_(K, K->Merkez() + FVector(0, 0, 60), 3.5);
		if (N.M > 0) {
			N.T = A / METR + Y * N.M;
			return N;
		}
	}
	if (Uz < 0) return N;
	N.M = Uz;
	N.T = A / METR + Y * Uz;
	N.V = Suret(N.Kim.Get());
	return N;
}

double AOyuncu::NisanXetasi(const FVector &P) const { return FMath::Acos(FMath::Clamp(FVector::DotProduct(NisanXetti(), (P - Kam->GetComponentLocation()).GetSafeNormal()), -1.0, 1.0)); }
void AOyuncu::AtisCehdi(bool bIlk) {
	if (DolU >= 0 && Silah.Tek() && bIlk) { // tək-tək doldurma atəşlə kəsilir
		bTekSon = true;
		if (TekF == 0) TekF = 2, DolU = 1 - DolU;
		else if (TekF == 1 && DolU < .4) TekF = 2, DolU = 0;
	}
	if (DolU >= 0 || ates_t > 0 || SariT > 0 || SurguT >= 0 || DeyVaxt > 0 || AtT >= 0 || QoyT >= 0 || Beden.bHussuz || bReqdoll) return;
	if (!W().bLule) {
		SalvoQ = 0;
		if (bIlk) {
			Ses::Ui(this, TEXT("klik"), -10);
			Doldur();
		}
		return;
	}
	if (W().Rejim == 1) {
		if (bIlk && SalvoQ <= 0) SalvoQ = Silah.Salvo;
		if (SalvoQ-- <= 0) return;
	} else if (!(bIlk || W().Rejim == 2)) {
		return;
	}
	ates_t = (t - son_at > .3 ? 0.0 : ates_t) + 60.0 / Silah.tempo;
	salvo = t - son_at < .25 ? salvo + 1 : 1;
	son_at = t;
	teti_k = 1;
	W().bLule = false;
	BarabanH += PI / 3;
	if (Silah.surgulu || Silah.bPompa) {
		SurguT = 0;
		bGilzVar = true;
	} else {
		if (W().Daraq > 0) {
			W().Daraq--;
			W().bLule = true;
		}
		surgu_g = 1;
		GilzAt();
	}
	const FTransform St = SilahYeri();
	const FQuat Kq = Kam->GetComponentQuat();
	const FVector Ag = Agiz() / METR;
	FVector A, Yon;
	FNisYer Ny;
	AtesXetti(A, Yon, Ny);
	AtNis = Ny.T + Ny.V * Ny.Tu;
	bAtNis = Ny.M > 0 && (UGulleSistemi::bSinaq || salvo == 1);
	// silahın öz dəqiqliyi; beldən atəşdə dayaq zəifdir
	const double Sg = Silah.moa * .000291 / 3 + (nisan_k > .8 ? 0 : .0022 * (1 + .12 * Her.Hiz));
	Yon = (Yon + Kq.GetRightVector() * randfn(0, Sg) + Kq.GetUpVector() * randfn(0, Sg)).GetSafeNormal();
	UGulleSistemi *Gs = GetWorld()->GetSubsystem<UGulleSistemi>();
	const bool bSusQ = SusQ();
	Govde.atis();
	LuleIsti += .025;
	if (Silah.Mermi != EMermi::Gulle) {
		Gs->Stat.Atis++;
		const FVector Ax = St.TransformPosition(UeP(Govde.hisse.gilz)) / METR;
		ServerMermi(uint8(SilahNo), A, Yon, Ax);
		if (Silah.Mermi == EMermi::Raket) {
			if (!Server()) AMermi::ArxaQaz(this, Ax, Yon);
			sars = 1.2;
		}
	} else {
		const FVector Vg = Yon * Balistika::Patron(Silah.Patron).V0 * randfn(1, Silah.Optikali() ? .002 : .004) + GetVelocity() / METR;
		const bool bIz = W().Daraq % 5 == 0;
		Gs->At(A, Vg, Silah.Patron, this, bIz, false, bAtNis ? &AtNis : nullptr);
		if (Server()) ATaktikiOyun::AtisYay(this, SilahNo, bSusQ, A, Vg, bIz);
		else ServerAtis(uint8(SilahNo), bSusQ, A, Vg, bIz);
	}
	if (AEffekt *F = AEffekt::Al(this); F && !bSusQ && !Optikada()) F->AgizAlovu(Ag, St.TransformVectorNoScale(FVector(0, -1, 0)), true);
	if (bSusQ) Ses::Ui(this, *(FString(Silah.Ses) + TEXT("_o")), -13, Silah.SesTz * Ixtiyari(1.35, 1.45)), Ses::Ui(this, TEXT("surgu"), -20, 1.3);
	else Ses::Ates(this, A * METR, true, Silah.Ses, Silah.SesTz, Silah.SesDb);
	if (Server())
		for (ACanli *K : Hami(GetWorld()))
			if (AEsger *E = Cast<AEsger>(K); E && E->Teref != Teref) E->SesEsitdi(Ayaq(), bSusQ ? 38 : 420);
	// Geri təpmə: bucaq sürəti ω = I·h/J. İmpuls iki hissədə gəlir: güllə + qaz dərhal, sürgü isə arxaya çatanda.
	const double I = Balistika::TepmeImpulsu(Silah.Patron, Silah.qaz);
	const double om = I * Silah.qol / Silah.J * S3(1.05, .95, .84) * (bNisan ? 1.0 : 1.25) * (1.6 - .6 * Beden.Qol);
	const double T = 60.0 / Silah.tempo, g = I / (Silah.kutle + 2.5), p1 = Silah.surgulu || Silah.bPompa ? 1.0 : .66, ct = signf(randf() - .42);
	tepme_v += V2(om * randfn(.10, .26), om) * p1;
	geri_v += g * 1.55 * p1;
	burul_v += ct * om * randf_range(.55, 1.25);
	yer_v += V2(randfn(.02, .05), randf_range(.03, .10)) * g;
	sars = minf(sars + .30 + g * .28, 1.25);
	if (!Silah.surgulu && !Silah.bPompa) {
		zrb.Add({ minf(T * .40, .034), om * (1 - p1) * 1.15, g * 1.55 * (1 - p1) });
		zrb.Add({ minf(T * .86, .075), -om * .16, -g * .30 });
	}
	// atıcının tutmadığı qalxma: ilk atəşlərdə böyükdür, sonra bədən ona uyğunlaşır
	const double qx = om * .0068 / (1.0 + .16 * (salvo - 1)) * randf_range(.7, 1.3);
	meyl = minf(meyl + qx, 1.45);
	yigi += qx * .55;
	AddActorWorldRotation(FRotator(0, -FMath::RadiansToDegrees(om * randfn(-.0006, .0030)), 0));
}

void AOyuncu::Doldur() {
	if (DolU >= 0 || SurguT >= 0 || DeyVaxt > 0 || AtT >= 0 || QoyT >= 0 || !W().Ehtiyat.Num() || (Silah.bArtiq ? W().Daraq : Patronda()) >= Silah.daraq) return;
	SalvoQ = 0;
	if (Silah.Tek()) {
		TekF = 0;
		bTekSon = bOturdu = bNisan = false;
		DolU = 0;
		return;
	}
	int32 En = 0;
	for (int32 I = 1; I < W().Ehtiyat.Num(); I++)
		if (W().Ehtiyat[I] > W().Ehtiyat[En]) En = I;
	YeniN = W().Ehtiyat[En];
	W().Ehtiyat.RemoveAt(En);
	bDolBos = Silah.bArtiq ? !W().bLule : Silah.Dq == EDaraq::Alt; // lentli silahda sürgü hər dəfə çəkilir
	bCixdi = bOturdu = bBagla = false;
	DolT_ = bDolBos ? Silah.bos : Silah.doldur;
	DolU = 0;
	bNisan = false;
}
/// Doldurmadan sonra lülə boşdursa patronu ver
void AOyuncu::LuleyeVer() {
	if (W().bLule || W().Daraq <= 0) return;
	if (Silah.bPompa) {
		SurguT = 0;
		bGilzVar = false;
		return;
	}
	W().Daraq--;
	W().bLule = true;
	Ses::Ui(this, TEXT("surgu"), -5);
}
void AOyuncu::Mexanizm(double Dt) {
	BarabanA = lerpf(BarabanA, BarabanH, clampf(Dt * 22, 0, 1));
	surgu_g = maxf(surgu_g - Dt * (Silah.tempo / 60.0) * 1.5, 0);
	if (SurguT >= 0) { // sürgülü tüfəng: aç, gilzi at, yenisini ver
		const double U0 = SurguT;
		SurguT += Dt * Silah.tempo / 60.0;
		auto Kecdi = [&](double X) { return U0 < X && SurguT >= X; };
		if (Kecdi(.30)) Ses::Ui(this, TEXT("surgu_ac"), -7);
		if (Kecdi(.50) && bGilzVar) GilzAt();
		if (Kecdi(.72)) {
			Ses::Ui(this, TEXT("surgu"), -7);
			if (W().Daraq > 0) {
				W().Daraq--;
				W().bLule = true;
			}
		}
		if (SurguT >= 1) SurguT = -1;
	}
	if (DeyVaxt > 0) {
		DeyVaxt -= Dt;
		if (DeyHedef >= 0 && DeyVaxt < .38) {
			const int32 H = DeyHedef;
			DeyHedef = -1;
			Sec(H);
			Ses::Ui(this, TEXT("daraq_otur"), -16);
		}
	}
	if (AtT >= 0) {
		AtT += Dt;
		if (AtT > .56 && !bAtildi) {
			bAtildi = true;
			(bAtTustu ? Tustu : Qumbara)--;
			const FQuat K = Kam->GetComponentQuat();
			ServerQumbara(Kam->GetComponentLocation() + K.RotateVector(FVector(55, -12, 0)), K.RotateVector(FVector(15.5, 0, 3.4)) + GetVelocity() / METR * .6, bAtTustu);
		}
		if (AtT > .95) AtT = -1;
	}
	if (QoyT >= 0 && (QoyT += Dt) > 1.1) {
		QoyT = -1;
		FHitResult H;
		if (YukYeri(H)) {
			YukSay--;
			ServerYuk(H.ImpactPoint, H.ImpactNormal, H.GetActor());
			ATaktikiOyun::MesajY(this, TEXT("Yük yerindədir. Uzaqlaş və B ilə partlat"));
		}
	}
	if (DolU < 0) return;
	if (Silah.Tek()) {
		DolU += Dt / (TekF == 1 ? Silah.doldur : .32);
		if (TekF == 1 && !bOturdu && DolU > .64) {
			bOturdu = true;
			W().Ehtiyat.Pop();
			W().Daraq++;
			Ses::Ui(this, TEXT("daraq_otur"), -11, Ixtiyari(1.3, 1.45));
			geri_v -= .05;
		}
		if (DolU < 1) return;
		if (TekF == 2) {
			DolU = -1;
			LuleyeVer();
			return;
		}
		bTekSon |= W().Daraq >= Silah.daraq || !W().Ehtiyat.Num();
		TekF = bTekSon ? 2 : 1;
		DolU = 0;
		bOturdu = false;
		return;
	}
	DolU += Dt / DolT_;
	const double k = bDolBos ? .70 : .86;
	if (!bCixdi && DolU > k * .24) {
		bCixdi = true;
		Ses::Ui(this, TEXT("daraq_cix"), -9);
		const int32 Qalan = Silah.bArtiq ? W().Daraq : Patronda();
		if (Qalan > 0) W().Ehtiyat.Add(Qalan);
		W().Daraq = 0;
		if (!Silah.bArtiq) W().bLule = false;
	}
	if (!bOturdu && DolU >= k) {
		bOturdu = true;
		W().Daraq = YeniN;
		if (!Silah.bArtiq && !bDolBos) W().Daraq--, W().bLule = true;
		Ses::Ui(this, TEXT("daraq_otur"), -6);
		geri_v -= .25;
		tepme_v.y += .10;
	}
	if (bDolBos && !bBagla && DolU > (Silah.Cek == ECek::Sag ? .86 : (Silah.surgulu || Silah.Cek == ECek::Sol ? .88 : k + .13))) {
		bBagla = true;
		Ses::Ui(this, TEXT("surgu"), -5);
		W().Daraq--;
		W().bLule = true;
	}
	if (DolU >= 1) DolU = -1;
}

/// Yara oyunçunu səssizcə dondurmur: huşunu itirəndə bir neçə saniyəyə ya yoldaşı ayıldır, ya həlak olur
void AOyuncu::BedenIsi(double Dt) {
	Beden.bOyuncu = true;
	Beden.Yenile(Dt);
	if (Beden.bHussuz && Sagdir()) {
		const ACanli *Y = nullptr;
		double M = 6000;
		for (const ACanli *K : Hami(GetWorld())) {
			const AEsger *E = Cast<AEsger>(K);
			if (K == this || K->Teref != Teref || !K->Sagdir() || K->Beden.bHussuz || K->Yixilib() || (E && E->bGirov)) continue;
			if (const double D = FVector::Dist(K->GetActorLocation(), GetActorLocation()); D < M) M = D, Y = K;
		}
		const bool bQanli = Beden.Qan < 3.1; // başına zərbə alan özü ayılır
		Beden.bKomek = Y && Beden.Ayilma < 2;
		if (Beden.AyilT == 0) {
			UE_LOG(LogTaktiki, Display, TEXT("OYUNÇU HUŞSUZ %s: qan %.2f kömək %d ayılma %d"), *Ad, Beden.Qan, Beden.bKomek, Beden.Ayilma);
			if (!bQanli) Beden.Ayilt(false);
			else if (Beden.bKomek) Beden.Ayilt(true), ATaktikiOyun::Mesaj(this, FString::Printf(TEXT("%s, ayıl! Yaranı sarıdım, qan vurdum."), *Ad), Y->Ad);
			else Beden.Oldur(TEXT("qan itkisi"));
		}
	}
	BedenYay(Dt);
}

// ---------- hərəkət ----------
void AOyuncu::Tick(float Dtf) {
	const FUzunIs Uz_(TEXT("oyunçu kadrı"));
	Super::Tick(Dtf);
	if (!bYerli) {
		UzaqTick(Dtf);
		return;
	}
	const double Dt = FMath::Min(double(Dtf), .05);
	t += Dt;
	if (Server()) BedenIsi(Dt);
	if (Beden.bHussuz != bHusEv) { // yerə yıxılır, ayılanda uzanmış vəziyyətdə özünə gəlir
		bHusEv = Beden.bHussuz;
		if (bHusEv) DronaKec(false), bXerite = false, SariT = 0;
	}
	if (Beden.bHussuz) Durus = 2;
	HusK = FMath::FInterpTo(HusK, Beden.bHussuz && !Beden.bOlu ? 1.0 : 0.0, Dt, Beden.bHussuz ? 3.0 : 1.5);
	Basqi = maxf(Basqi - Dt * .45, 0);
	ZerbeT = maxf(ZerbeT - Dt * 1.3, 0);
	if (AMuhit *M = AMuhit::Al(GetWorld()); M && M->Ekran()) {
		UMaterialInstanceDynamic *E = M->Ekran();
		E->SetScalarParameterValue(TEXT("Basqi"), float(clampf(Basqi, 0, 1)));
		E->SetScalarParameterValue(TEXT("Zerbe"), float(ZerbeT));
		E->SetScalarParameterValue(TEXT("Solgun"), float(clampf((5.0 - Beden.Qan) / 2.0, 0, 1)));
		const double Az = clampf((3.5 - Beden.Qan) / .6, 0, 1); // huşunu itirməyə yaxın göz qaralır
		E->SetScalarParameterValue(TEXT("Isiq"), float(Beden.bOlu ? .55 : (1 - .94 * HusK) * (1 - Az * (.25 + .15 * std::sin(t * 4.5)))));
	}
	if (Server() && Beden.bOlu && !bReqdoll) Yixil(FVector::ZeroVector, 3, Merkez() / METR);
	if (bReqdoll) { // yıxılanda kamera başla birlikdə yerə düşür
		const FVector H = GetMesh()->GetBoneLocation(GetMesh()->GetBoneName(Govde.zona_sumuk(0)));
		Kam->SetWorldLocation(FMath::VInterpTo(Kam->GetComponentLocation(), H + FVector(0, 0, 14), Dtf, 7));
		Kam->SetWorldRotation(FMath::RInterpTo(Kam->GetComponentRotation(), FRotator(4, Kam->GetComponentRotation().Yaw, 62), Dtf, 2));
		return;
	}
	if (!bHazir) return;
	if (MinikIsi(Dt)) return;
	ates_t = maxf(ates_t - Dt, -Dt);
	Mexanizm(Dt);
	const auto *Pc = Cast<APlayerController>(GetController());
	// siçan
	if (Pc && !Sn.bVar && bIdare) {
		float X = 0, Y = 0;
		Pc->GetInputMouseDelta(X, Y);
		if (bXerite) XrK = FVector2D(clampf(XrK.X + X * .016, 0, 1), clampf(XrK.Y - Y * .016, 0, 1)), X = Y = 0;
		else if (Dronda()) Dron->Dondur(X * .0021 * 14 * Hessas, Y * .0021 * 14 * Hessas), X = Y = 0;
		const double h = .0021 * 14 * Hessas * std::tan(FMath::DegreesToRadians(Kam->FieldOfView * .5)) / std::tan(FMath::DegreesToRadians(BazaFov * .5)) * (bNisan ? .8 : 1.0);
		if (Y < 0) yigi = maxf(yigi + Y * h, 0);
		gec_v = gec_v - V2(X, -Y) * (h * 1.9);
		AddActorWorldRotation(FRotator(0, FMath::RadiansToDegrees(X * h), 0));
		meyl = clampf(meyl + Y * h, -1.45, 1.45);
	}
	if (Indi(EKeys::R)) Doldur();
	if (!DestekIsi()) {
		if (Indi(EKeys::One)) Deyis(0);
		if (Indi(EKeys::Two)) Deyis(1);
		if (Indi(EKeys::Three)) QumbaraAt(true);
		if (Indi(EKeys::Four)) YukQoy();
		if (Bas(EKeys::Five, true)) DurbinQoy(!bDurbin);
	}
	if (bDurbin && (Dronda() || Ds.Hal || !Sagdir() || Indi(EKeys::RightMouseButton) || Indi(EKeys::One) || Indi(EKeys::Two))) DurbinQoy(false);
	DurbinK = FMath::FInterpTo(DurbinK, bDurbin ? 1.0 : 0.0, Dt, 12);
	if (bDurbin) {
		FVector P;
		DurbinM = HedefYeri(P) ? FVector::Dist(P, Kam->GetComponentLocation()) / METR : -1;
	}
	if (Indi(EKeys::G)) QumbaraAt(false);
	if (Indi(EKeys::B)) YukPartlat();
	// cihazlar: dronda da işləyir
	TopcuT = maxf(TopcuT - Dt, 0);
	XeriteIsi();
	if (bDronGozle && IsValid(Dron) && !Dron->bDusdu && Dron->HasActorBegunPlay()) OnRep_Dron();
	if (Bas(EKeys::V, true)) DronDuyme();
	if (Bas(EKeys::N, true)) TopcuDuyme();
	if (Bas(EKeys::J, true)) IstilikQoy(!Istilik());
	if (Dronda()) {
		if (!bXerite) {
			if (const int32 Cr = Bas(EKeys::MouseScrollUp, true) - Bas(EKeys::MouseScrollDown, true)) Dron->Yaxinlas(Cr);
			if (Bas(EKeys::LeftMouseButton, true)) Dron->At();
		}
		if (Bas(EKeys::G, true)) Dron->Qayit(TEXT("Qayıdıram")), DronaKec(false);
	}
	if (Dronda()) {
		if (AMuhit *M = AMuhit::Al(GetWorld())) M->Parazit(clampf((.55 - Dron->Keyf) / .5, 0, 1));
		if (Beden.bHussuz) DronaKec(false);
	}
	if (Indi(EKeys::L)) {
		bOlcu = !bOlcu;
		Ses::Ui(this, TEXT("klik"), -14);
	}
	if (const int32 Cr = Indi(EKeys::MouseScrollUp) - Indi(EKeys::MouseScrollDown)) { // nişanda nişangahın məsafəsi, yoxsa silah
		if (nisan_k > .5) {
			if (NisRejim == N_EL) Sifirla(W().Sifir + Cr * 50), Ses::Ui(this, TEXT("klik"), -18, 1.4);
		} else {
			Deyis((Sl + 1) % Slot.Num());
		}
	}
	if (bOlcu) { // lazer məsafəölçən
		OlcuM = FMath::Max(NisanYeri(Kam->GetComponentLocation(), NisanXetti()).M, 0.0);
	} else {
		OlcuM = -1;
	}
	ElIsi(Dt);
	Emrler();
	if (Indi(EKeys::X) && (Silah.avto || Silah.Salvo)) {
		do W().Rejim = (W().Rejim + 2) % 3;
		while ((W().Rejim == 2 && !Silah.avto) || (W().Rejim == 1 && !Silah.Salvo));
		SalvoQ = 0;
		Ses::Ui(this, TEXT("klik"), -14);
	}
	if (Indi(EKeys::K)) CihazQoy(!bCihaz);
	if (Indi(EKeys::U)) { // görünən, gecə həm də infraqırmızı, söndür
		const AMuhit *M = AMuhit::Al(GetWorld());
		LazerQoy((LzNov + 1) % (M && M->Gecedir() ? 3 : 2));
		Ses::Ui(this, TEXT("klik"), -14, 1.15);
	}
	if (!Sn.bVar) bNisan = Basili(EKeys::RightMouseButton);
	else bNisan = Sn.bNisan;
	const bool bAt = !bDurbin && (Sn.bVar ? Sn.bAtes : Basili(EKeys::LeftMouseButton));
	if (bDurbin) bNisan = false;
	if (bAt || SalvoQ > 0) AtisCehdi(bAt && !bTetik);
	bTetik = bAt;

	if (Ds.Hal) { // paraşütlə
		Ds.Idare = Sn.bVar ? Sn.Get : FVector2D(Basili(EKeys::D) - Basili(EKeys::A), Basili(EKeys::W) - Basili(EKeys::S));
		if ((KulekT -= Dt) <= 0) KulekT = 1.9, Ses::Ui(this, TEXT("tx_kulek"), Ds.Hal == 1 ? 2 : -9);
		DesantIsi(Dt);
		Her.Hiz = 0, Her.bQac = false;
		KameraIsi(Dt);
	} else {
		HereketIsi(Dt);
	}
	const bool bQac = Her.bQac;
	const double Hiz = Her.Hiz;
	// sarğı
	if (FYara *Y = Beden.Sarinacaq(); Y && Basili(EKeys::H)) {
		if (SariT <= 0 && GetNetMode() != NM_Standalone) ServerHereket(uint8(gd::K_SARIMA));
		if ((SariT += Dt) > 3.5) {
			ServerSari();
			SariT = 0;
		}
	} else {
		SariT = 0;
	}
	Govde.durus = clampf((1.66 - hund) / .56, 0, 1) + clampf((1.10 - hund) / .78, 0, 1);
	Govde.faz_ver = FMath::Fmod(Her.Faza, 120.0); // addım səsi, kamera və ayaqlar eyni andadır
	GovdeSur.X = Durus == 2 ? 0 : -15 - 8 * FMath::Clamp(Govde.durus, 0.0, 1.0) - 12 * smoothstep(.95, 1.4, -meyl); // gözün yeri kameranınkıdır, gövdə ondan arxadadır; aşağı baxanda baş irəli əyilir
	Poza(Hiz, FMath::Max(meyl, -.25), !bQac, GetActorRotation().Yaw, Dt);
	OzBedenIsi();
	NetYaz(Dt);
	SilahYenile(Dt, Basili(EKeys::LeftShift), Hiz, bQac);
}

/// Öz gövdəsi: kölgə salan bədənin eyni pozası, modeldə baş və qollar yoxdur
void AOyuncu::OzBedenIsi() {
	if (!Anim) return;
	if (!OzAnim) { // müştəridə model oyunçudan bir az sonra gəlir
		USkeletalMesh *M = LoadObject<USkeletalMesh>(nullptr, Teref == 0 ? TEXT("/Game/Esger/m01_oz.m01_oz") : TEXT("/Game/Esger/m03_oz.m03_oz"));
		if (!M) return;
		OzBeden->SetSkeletalMeshAsset(M);
		for (int32 I = 0; I < OzBeden->GetNumMaterials(); I++) OzBeden->SetMaterial(I, GetMesh()->GetMaterial(I));
		OzBeden->SetAnimInstanceClass(UEsgerAnim::StaticClass());
		OzBeden->AddTickPrerequisiteActor(this);
		OzAnim = Cast<UEsgerAnim>(OzBeden->GetAnimInstance());
		if (!OzAnim) return;
	}
	const bool bGor = Sagdir() && Durus < 2 && hund > .75 && Her.Hal == EHer::Yer && !Dronda() && !Optikada() && DurbinK < .3 && meyl < -.25;
	if (OzBeden->IsVisible() != bGor) OzBeden->SetVisibility(bGor);
	if (!bGor) return;
	OzAnim->Poza = Anim->Poza;
	OzBeden->SetRelativeTransform(GetMesh()->GetRelativeTransform());
}

// ---------- silahın fizikası ----------
void AOyuncu::SilahYenile(double dt, bool bTut, double hiz, bool bQac) {
	nisan_k = move_toward(nisan_k, bNisan && Her.Hal != EHer::Asma && Her.Divar < .62 && DolU < 0 && DeyVaxt <= 0 && AtT < 0 && QoyT < 0 && !bQac ? 1.0 : 0.0, dt * maxf(4.4 - Silah.kutle * .32, 1.2));
	for (int32 i = zrb.Num() - 1; i >= 0; i--) {
		zrb[i].t -= dt;
		if (zrb[i].t > 0) continue;
		const FZrb z = zrb[i];
		zrb.RemoveAt(i);
		tepme_v += V2(z.om * randfn(.08, .22), z.om);
		geri_v += z.g;
		burul_v -= z.om * randf_range(.2, .7) * signf(burul_v + .001);
	}
	// Çiyinə sıxılmış avtomat 4-5 Hs ilə geri qayıdır; beldən atəşdə dayaq zəifdir.
	const double w0 = S3(27.0, 29.0, 31.0) * lerpf(.62, 1.0, nisan_k) * lerpf(.6, 1, Beden.Qol) * (Silah.tapanca ? .62 : 1.0), z = .8, h = dt * .25;
	for (int i = 0; i < 4; i++) {
		tepme_v += (tepme * (-w0 * w0) - tepme_v * (2 * z * w0)) * h;
		tepme += tepme_v * h;
		geri_v += (-geri * 520 - geri_v * 27) * h;
		geri = clampf(geri + geri_v * h, -.03, .06);
		burul_v += (-burul * 620 - burul_v * 24) * h;
		burul += burul_v * h;
		yer_v += (yer_ * -420 - yer_v * 26) * h;
		yer_ += yer_v * h;
	}
	sars = maxf(sars - dt * 8.5, 0);
	if (yigi > 0 && t - son_at > .09) {
		const double q = yigi * minf(1.0, dt * 6.5);
		meyl -= q;
		yigi -= q;
	}
	// nəfəs və əl titrəməsi (rad)
	double nef = 1.0;
	if (bNisan && bTut && nefes_borc < .9) {
		nefes_t += dt;
		nef = nefes_t < 5 ? .22 : 1.8;
		if (nefes_t > 6) nefes_borc = 1.0;
	} else {
		nefes_t = maxf(nefes_t - dt * 1.5, 0);
		nefes_borc = maxf(nefes_borc - dt * .25, 0);
	}
	const double amp = lerpf(S3(.0036, .0021, .00065), Silah.Optikali() ? S3(.0018, .0009, .0003) : S3(.0022, .0012, .0005), nisan_k) * (1 + Yorgun * 3.2 + Basqi * 1.6 + Her.Cald * 1.5 + nefes_borc) * nef * (2.6 - Beden.Gucu() - .6 * Beden.Qol);
	sirg = V2(Kuy(t * .77, 0) * 1.6, std::sin(t * TAU * (.24 + Yorgun * .35)) * .6 + Kuy(0, t * .77) * 1.2) * amp;
	const double kp = .45;
	const Vector2 tit = V2(Kuy(t * 14, 9), Kuy(9, t * 14)) * (Basqi * .02);
	const Vector3 sr = V(Kuy(t * 30, 31), Kuy(31, t * 30), Kuy(t * 26, 77)) * (sars * sars * (bNisan ? .0036 : .0052));
	// addım: ayaq dəyəndən az sonra bədən ən aşağıdadır, çəki bir ayaqdan o birinə keçir
	const double Fz = Her.Faza * PI, Yl = Her.Yel * (1 - .72 * nisan_k), Qc = 1 + .55 * qk;
	const double Bx = std::sin(Fz) * .0095 * Yl * Qc, By = -std::cos(2 * Fz - .55) * .0085 * Yl * Qc, Bd = std::sin(Fz) * .0030 * Yl * Qc, Bm = std::cos(2 * Fz - .2) * .0016 * Yl * Qc;
	const double Ym = Her.YanM * (1 - .6 * nisan_k) + Her.SurM * .065 + Her.AsM_ * -.075 + Bd;
	const Transform3D bas(Basis(V_ARXA, -egil * .22 + Ym), V(egil * .34 + Bx, hund - absf(egil) * .05 + By + Her.KamY + Her.Pille, -Her.IvM.X));
	const Transform3D km(Basis::from_euler(V(meyl + (tepme.y + sirg.y) * kp + tit.y + sr.x + Bm + Her.KamY * .16 - Her.AsM_ * .10, (tepme.x + sirg.x) * kp + tit.x + sr.y, sr.z * 1.6 + burul * .10)), V(0, yer_.y * .35, geri * .28));
	FTransform K = UeKamera(bas * km);
	K.AddToTranslation(FVector(0, 0, -GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));
	Kam->SetRelativeTransform(K);
	const bool bOp = Silah.Optikali();
	float F = float(FMath::RadiansToDegrees(2 * std::atan(std::tan(FMath::DegreesToRadians(BazaFov * .5)) / lerpf(1.0, bOp ? Silah.boyut : 1.22, smoothstep(bOp ? .84 : 0.0, 1.0, nisan_k)))));
	const bool bDr = Dronda(), bGor = !Optikada() && !bDr && DurbinK < .3;
	if (DurbinK > .02) F = FMath::Lerp(F, 11.5f, float(smoothstep(0, 1, DurbinK)));
	const bool bDeyisdi = Qollar->IsVisible() != bGor;
	if (bDeyisdi) Qollar->SetVisibility(bGor);
	// nişan alınmış halda silah yenidən qurulanda təzə hissələr də gizlənməlidir, yoxsa gövdə optikanı bağlayır
	for (auto &H : SilahHisse)
		if (H.Value->IsVisible() != bGor && (bDeyisdi || !bGor)) H.Value->SetVisibility(bGor);
	if (AMuhit *M = AMuhit::Al(GetWorld()); M && M->Ekran()) M->Ekran()->SetScalarParameterValue(TEXT("Optika"), bGor || bDr ? 0.f : 1.f);
	FovQ = FMath::FInterpTo(FovQ, qk * 5.0 + Her.SurM * 4.0, dt, 9);
	F += float(FovQ * (1 - nisan_k));
	Kam->SetFieldOfView(F);
	Kam->SetFirstPersonFieldOfView(F);
	if (bYerli && ((nisan_k > .5 && !Dronda()) || LzNov)) Nq = NisanYeri(Kam->GetComponentLocation(), NisanXetti());
	else Nq = FNisYer();
	ModelYenile(dt, hiz, bQac);
}

/// Birinci şəxsdə silah və qollar
void AOyuncu::ModelYenile(double dt, double hiz, bool bQac) {
	const double kp = .45;
	const Vector2 f = (tepme + sirg) * (1 - kp);
	const double e = smoothstep(0, 1, nisan_k);
	{ // silahın ətaləti: dönəndə geri qalır, dayananda azca ötüb qayıdır
		const double w = FMath::Clamp(15.5 - Silah.kutle * .75, 9.5, 15.0), ze = .58, h = dt * .25;
		for (int32 i = 0; i < 4; i++) {
			gec_v += (gecik * (-w * w) - gec_v * (2 * ze * w)) * h;
			gecik = (gecik + gec_v * h).limit_length(.11);
		}
	}
	qk = move_toward(qk, bQac ? 1.0 : 0.0, dt * (bQac ? 4.0 : 5.5));
	const double q = smoothstep(0, 1, qk);
	const bool tab = Silah.tapanca;
	const Vector3 bel = tab ? V(.085, -.150, -.40) : V(.118, -.132, -.315), ads = V(0, -Silah.nh, -Silah.goz);
	const double Fz = Her.Faza * PI - .45, Yl = Her.Yel * (1.0 - .90 * e);
	const Vector3 add = V(std::sin(Fz) * .0105 * (1 + 1.3 * q), -std::cos(2 * Fz - .5) * .0062 * (1 + 1.1 * q) - .004, std::cos(2 * Fz) * .004 * q) * Yl;
	const double yv = GetActorRotation().UnrotateVector(GetVelocity()).Y / METR;
	yan_e = lerpf(yan_e, clampf(yv * .012, -.05, .05), clampf(dt * 6, 0, 1));
	const Vector3 nf = V(Kuy(t * .56, 50) * .004, std::sin(t * 1.5) * .0022, 0) * (1.0 - .92 * e);
	Vector3 hp = bel.lerp(ads, e) + add + nf + V(Her.IvM.Y * .35, 0, -Her.IvM.X * .45) * (1 - .9 * e) + V(0, clampf(-Her.HavaV * .0095, -.035, .05) + Her.KamY * .22, 0) * (1 - .8 * e);
	Vector3 rr = V(0, 0, -yan_e * (1.0 - .6 * e)) + V(.018 * (1 - e), .055 * (1 - e), -.03 * (1 - e)) + V(gecik.y, gecik.x, -gecik.x * .6) * (1.0 - .82 * e);
	rr += V(std::cos(2 * Fz) * .006 * (1 + 2.2 * q), std::sin(Fz) * .007 * (1 + 2.0 * q), std::sin(Fz) * .010 * (1 + 2.5 * q)) * Yl;
	// divar yaxındırsa silah sinəyə çəkilir, sürüşəndə yana yatır, maneədən aşanda aşağı enir
	const double Dv = smoothstep(.12, .85, Her.Divar) * (1 - e), Sm = Her.SurM * (1 - e), As = Her.AsM_;
	hp += V(-.018, -.052, .135) * Dv + V(-.02, .012, .02) * Sm + V(.10, -.24, .10) * As;
	rr += V(.52, .12, .10) * Dv + V(.02, .04, .20) * Sm + V(-.42, .30, -.55) * As;
	hp += V(-.03, -.06, .05) * q;
	rr += V(-.10, .75, .28) * q;
	Tutus::Doldurma d;
	Tutus::El Rr = Tutus::sag(Govde.hisse, Silah), L = Tutus::sol(Govde.hisse, Silah);
	double sg = surgu_g, qx = 0;
	if (DolU >= 0) {
		const Vector3 Cb = V(-.16, -.36, .06);
		d = Silah.Tek() ? Tutus::tek_doldurma(Govde.hisse, Silah, TekF, minf(DolU, 1), Cb) : Tutus::doldurma(Govde.hisse, Silah, minf(DolU, 1), bDolBos, Cb);
		Rr = d.sag;
		L = d.sol;
		hp += V(-.045, .095, -.095) * d.egim;
		rr += V(.42, .16, tab ? -.35 : -.62) * (d.egim * (Silah.Dq == EDaraq::Ust || Silah.Dq == EDaraq::Raket ? .35 : 1.0));
		if (Silah.Dq == EDaraq::Ust) hp += V(.02, -.10, -.14) * d.egim; // daraq üstdədir: silah qabağa və aşağı verilir
		if (Silah.Tek()) {
			sg = W().bLule ? 0.0 : d.surgu;
		} else if (bDolBos) {
			sg = d.surgu;
			qx = d.qalx;
		}
	} else if (!W().bLule && Silah.bTutucu && !Silah.surgulu && !Silah.bPompa) {
		sg = 1.0; // boş silahda sürgü geridə qalır
	}
	if (Silah.Dq == EDaraq::Baraban || Silah.Dq == EDaraq::Raket) sg = 0;
	if (SurguT >= 0 && Silah.bPompa) {
		const Tutus::Pompa c = Tutus::pompa_cek(Govde.hisse, Silah, SurguT);
		L = c.sol;
		sg = c.surgu;
		rr += V(.03, .01, .05) * (c.surgu * (1.0 - .5 * e));
	} else if (SurguT >= 0) {
		const Tutus::Surgu c = Tutus::surgu_cek(Govde.hisse, Silah, SurguT);
		Rr = c.sag;
		sg = c.surgu;
		qx = c.qalx;
		rr += V(.02, 0, .10) * (c.surgu * (1.0 - .6 * e));
	}
	if (DeyVaxt > 0) {
		const double k = std::sin(clampf(DeyVaxt / .75, 0, 1) * PI);
		hp.y -= .42 * k;
		rr.x -= .9 * k;
	}
	if (AtT >= 0 || QoyT >= 0) { // qumbara və yük: sol əl işləyir, silah aşağı enir
		const double a = AtT >= 0 ? AtT : QoyT * .86, k = std::sin(clampf(a / .95, 0, 1) * PI);
		hp += V(.06, -.10, .04) * k;
		rr.x -= .25 * k;
		const Transform3D tm = SilahM.affine_inverse();
		const Vector3 a0 = V(-.30, -.38, -.05), a1 = AtT >= 0 ? V(-.26, .06, -.05) : V(-.16, -.14, -.28), a2 = V(-.06, .02, -.60);
		const Vector3 p = a0.lerp(a1, smoothstep(.1, .45, a)).lerp(a2, smoothstep(.45, .62, a)).lerp(a0, smoothstep(.7, .95, a));
		L = { tm * p, tm.basis * V(.1, .75, -.65), tm.basis * V(.3, -.5, -.8) };
	}
	if (As > .02 && Kam) { // maneədən aşanda sol əl kənardan tutur
		const FVector K = Kam->GetComponentTransform().InverseTransformPosition(Her.Kn) / METR;
		const Vector3 Hq = V(K.Y, K.Z, -K.X), Hd = Hq * minf(1.0, .66 / maxf(Hq.length(), .01)), Ev = SilahM * L.p;
		const double w = smoothstep(.05, .7, As) * (1 - smoothstep(.62, .85, Her.AsU));
		const Transform3D tm = SilahM.affine_inverse();
		L.p = tm * Ev.lerp(Hd, w);
		if (w > .4) L.f = tm.basis * V(.12, .30, -.94), L.o = tm.basis * V(0, -.95, -.30);
	}
	mp = mp.lerp(hp, clampf(dt * 16, 0, 1));
	mr = mr.lerp(rr, clampf(dt * 14, 0, 1));
	if (e > .98 && DolU < 0 && SurguT < 0) {
		mp = hp;
		mr = rr;
	}
	const Transform3D M(Basis::from_euler(mr) * Basis::from_euler(V(f.y + geri * .35 * (1 - e), f.x, 0)) * Basis(V_ARXA, burul), mp + V(yer_.x * (1.0 - .8 * e), yer_.y * (1.0 - .85 * e), geri * (1.0 - .28 * e)));
	SilahM = M;
	SilahKok->SetRelativeTransform(UeAktor(M));
	teti_k = maxf(teti_k - dt * 7, 0);
	Tutus::hisseler(Govde.hisse, Silah, sg, qx, bTetik ? 1.0 : teti_k, d.cekme);
	Transform3D Dq = d.var ? d.daraq * Govde.hisse.daraq0 : Govde.hisse.daraq0;
	if (Silah.Dq == EDaraq::Baraban) Dq = Dq * Transform3D(Basis(V_ARXA, BarabanA), Vector3());
	Govde.hisse.daraq->set_transform(Dq);
	Govde.hisse.daraq->set_visible((d.var ? d.gor : !Silah.Tek() && !(Silah.Dq == EDaraq::Raket && !W().bLule)) && !Optikada() && !Dronda() && DurbinK < .3);
	const Transform3D w = QolT.affine_inverse() * M;
	const Basis qi = QolT.basis.inverse();
	qs.tut(SAG, w * Rr.p, w.basis * Rr.f, w.basis * Rr.o, qi * V(.65, -1, .15));
	qs.tut(SOL, w * L.p, w.basis * L.f, w.basis * L.o, qi * V(-.60, -1, .10));
	if (QolAnim) QolS.ver(QolAnim->Poza);
}
