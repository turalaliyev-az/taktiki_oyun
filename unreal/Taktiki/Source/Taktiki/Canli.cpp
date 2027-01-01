#include "Canli.h"

#include "Animation/AnimInstance.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshSocket.h"
#include "Engine/World.h"
#include "EsgerAnim.h"
#include "PhysicsEngine/BodyInstance.h"
#include "PhysicsEngine/ConstraintInstance.h"
#include "Effekt.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Gulle.h"
#include "Net/UnrealNetwork.h"
#include "Ses.h"

namespace {
TMap<TWeakObjectPtr<const UWorld>, TArray<ACanli *>> Siyahi;
}

ACanli::ACanli(const FObjectInitializer &O) : Super(O) {
	PrimaryActorTick.bCanEverTick = true;
	bUseControllerRotationPitch = bUseControllerRotationYaw = bUseControllerRotationRoll = false; // dönməni özümüz idarə edirik
	UCapsuleComponent *C = GetCapsuleComponent();
	C->InitCapsuleSize(24, 87);
	C->SetCollisionResponseToChannel(KANAL_GULLE, ECR_Ignore);
	C->SetCollisionResponseToChannel(KANAL_BAXIS, ECR_Ignore);
	C->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	C->SetCanEverAffectNavigation(false);
	USkeletalMeshComponent *M = GetMesh();
	M->SetRelativeLocation(FVector(0, 0, -87));
	M->SetCollisionProfileName(TEXT("Custom"));
	M->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	M->SetCollisionObjectType(ECC_Pawn);
	M->SetCollisionResponseToAllChannels(ECR_Ignore);
	M->SetCollisionResponseToChannel(KANAL_GULLE, ECR_Block);
	M->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones; // zərbə zonaları həmişə yerində olsun
	M->bUseAttachParentBound = false;
	SilahKok = CreateDefaultSubobject<USceneComponent>(TEXT("Silah"));
	SilahKok->SetupAttachment(C);
	UCharacterMovementComponent *H = GetCharacterMovement();
	H->GravityScale = 1;
	H->MaxAcceleration = 900;
	H->BrakingDecelerationWalking = 900;
	H->GroundFriction = 6;
	H->MaxStepHeight = 38;
	H->SetWalkableFloorAngle(50);
	H->JumpZVelocity = 300;
	H->bRunPhysicsWithNoController = true;
	H->NavAgentProps.AgentRadius = 30;
	H->NavAgentProps.AgentHeight = 175;
	H->NavAgentProps.bCanCrouch = false;
	// Hərəkəti oyunçunun öz kompüteri idarə edir: dostlar arasında oyunda ən rəvan variantdır
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(60);
	SetMinNetUpdateFrequency(20);
	H->NetworkSmoothingMode = ENetworkSmoothingMode::Disabled; // yumşaltmanı Poza edir
	H->bIgnoreClientMovementErrorChecksAndCorrection = true;
	H->bServerAcceptClientAuthoritativePosition = true;
}
void ACanli::GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const {
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ACanli, Kimlik);
	DOREPLIFETIME_CONDITION(ACanli, Net, COND_SkipOwner);
	DOREPLIFETIME(ACanli, BedenN);
	DOREPLIFETIME(ACanli, YixilN);
}

ACanli *ACanli::Oyuncu(const UWorld *W) {
	for (ACanli *C : Hami(W))
		if (C->bOyuncu && C->IsLocallyControlled()) return C;
	return nullptr;
}
ACanli *ACanli::Lider(const UWorld *W, const FVector *Yaxin) {
	ACanli *En = nullptr;
	double M = 1e18;
	for (ACanli *C : Hami(W)) {
		if (!C->bOyuncu || C->Teref != 0) continue;
		// ev sahibi sağdırsa dəstə onunladır; yaxın nöqtə verilibsə ən yaxın oyunçu seçilir
		const double D = (C->Sagdir() ? 0 : 1e12) + (Yaxin ? FVector::DistSquared(*Yaxin, C->GetActorLocation()) : (C->IsLocallyControlled() ? 0 : 1));
		if (D < M) M = D, En = C;
	}
	return En;
}
const TArray<ACanli *> &ACanli::Hami(const UWorld *W) { return Siyahi.FindOrAdd(W); }

FVector ACanli::ZonaOlcu(EHisse H) {
	static const FVector O[int32(EHisse::Say)] = { { .165, .25, .20 }, { .12, .09, .12 }, { .35, .33, .25 }, { .32, .30, .23 }, { .105, .28, .105 }, { .085, .27, .085 }, { .165, .41, .175 }, { .12, .42, .125 } };
	return O[int32(H)];
}

void ACanli::BeginPlay() {
	Super::BeginPlay();
	Siyahi.FindOrAdd(GetWorld()).AddUnique(this);
	GetMesh()->AddTickPrerequisiteActor(this);
	OnRep_Kimlik();
}
// ---------- şəbəkə ----------
void ACanli::OnRep_Kimlik() {
	if (Server() || bGorunus || !(Kimlik.Bayraq & FKimlik::VAR) || !HasActorBegunPlay()) return;
	Ad = Kimlik.Ad;
	Teref = Kimlik.Teref;
	bGorunus = true;
	GorunusQur();
	if (YixilN.bVar) OnRep_Yixil();
}
void ACanli::OnRep_Beden() {
	if (Server()) return;
	Beden.Qan = BedenN.Qan, Beden.Agri = BedenN.Agri, Beden.Sok = BedenN.Sok, Beden.Ayaq = BedenN.Ayaq, Beden.Qol = BedenN.Qol, Beden.Nefes = BedenN.Nefes;
	Beden.Qulaq = BedenN.Qulaq;
	Beden.bOlu = BedenN.Bayraq & 1, Beden.bHussuz = BedenN.Bayraq & 2, Beden.bIflic = BedenN.Bayraq & 4, Beden.bKomek = BedenN.Bayraq & 8;
	Beden.AyilT = BedenN.Ayil ? (BedenN.Ayil - 1) / 10.0 : -1;
	Beden.Sebeb = BedenN.Sebeb;
	Beden.Yaralar.Reset();
	for (int32 I = 0; I + 1 < BedenN.Yara.Num(); I += 2) Beden.Yaralar.Add({ EHisse(FMath::Min(BedenN.Yara[I] & 127, int32(EHisse::Say) - 1)), {}, BedenN.Yara[I + 1] / 60.0, (BedenN.Yara[I] & 128) != 0 });
}
void ACanli::BedenYay(double Dt) {
	if (!Server() || GetNetMode() == NM_Standalone) return;
	const uint8 Bq = (Beden.bOlu ? 1 : 0) | (Beden.bHussuz ? 2 : 0) | (Beden.bIflic ? 4 : 0) | (Beden.bKomek ? 8 : 0);
	if ((BedenT -= Dt) > 0 && Bq == BedenN.Bayraq && Beden.Yaralar.Num() * 2 == BedenN.Yara.Num()) return;
	BedenT = .2;
	BedenN.Qan = float(Beden.Qan), BedenN.Agri = float(Beden.Agri), BedenN.Sok = float(Beden.Sok), BedenN.Ayaq = float(Beden.Ayaq), BedenN.Qol = float(Beden.Qol), BedenN.Nefes = float(Beden.Nefes);
	BedenN.Qulaq = float(Beden.Qulaq);
	BedenN.Bayraq = Bq;
	BedenN.Ayil = Beden.AyilT < 0 ? 0 : uint8(1 + FMath::RoundToInt32(FMath::Min(Beden.AyilT, 20.0) * 10));
	BedenN.Sebeb = Beden.Sebeb;
	BedenN.Yara.Reset();
	for (const FYara &Y : Beden.Yaralar) BedenN.Yara.Add(uint8(Y.Hisse) | (Y.bSarildi ? 128 : 0)), BedenN.Yara.Add(uint8(FMath::Clamp(Y.Axin * 60, 0.0, 255.0)));
}
void ACanli::OnRep_Yixil() {
	if (Server() || !YixilN.bVar || bReqdoll || !bGorunus) return;
	Yixil(YixilN.Impuls, YixilN.Zona, YixilN.P);
}
void ACanli::PostNetReceiveLocationAndRotation() {
	const FVector A = GetActorLocation();
	Super::PostNetReceiveLocationAndRotation();
	Surusme += A - GetActorLocation();
	if (Surusme.SizeSquared() > 200 * 200) Surusme = FVector::ZeroVector; // uzağa köçürmə
}
void ACanli::TekHereket(gd::Klip K) {
	Govde.tek_hereket(K, 1.0, true);
	Net.Hereket = uint8((Net.Hereket & 0xE0) + 0x20) | uint8(K & 31);
	HerKohne = Net.Hereket;
}
void ACanli::LazerXetti(FVector &A, FVector &Yon) const {
	const FTransform S = SilahYeri();
	A = S.TransformPosition(gd::UeP(Govde.hisse.agiz + gd::V(.022, -.012, .14)));
	Yon = S.TransformVectorNoScale(FVector(0, -1, 0)).GetSafeNormal();
}
void ACanli::IstiQoy(UPrimitiveComponent *C, bool b, double T) {
	if (!C) return;
	if (b)
		if (const int32 S = FMath::Clamp(FMath::RoundToInt32(T * 255), 1, 255); C->CustomDepthStencilValue != S) C->SetCustomDepthStencilValue(S);
	if (C->bRenderCustomDepth != b) C->SetRenderCustomDepth(b);
}
/// Canlı bədən isti, cansız bədən tədricən soyuyur; silah atəşdən qızır
void ACanli::Isti(bool b) {
	const double T = GetWorld()->GetTimeSeconds();
	if (Beden.bOlu && OluT < 0) OluT = T;
	LuleIsti *= FMath::Exp(-(T - IstiT) / 30);
	IstiT = T;
	IstiQoy(GetMesh(), b, Beden.bOlu ? .42 + .50 * FMath::Exp(-(T - OluT) / 240) : .94);
	for (auto &H : SilahHisse) IstiQoy(H.Value, b, .22 + .7 * FMath::Min(LuleIsti, 1.0));
}
void ACanli::UzaqSilah() {
	const TArray<FSilah> &L = Silahlar::Hami();
	SilahNo = Net.Silah;
	if (!L.IsValidIndex(SilahNo)) return;
	Silah = L[SilahNo];
	SilahQur(GetCapsuleComponent(), false);
}
void ACanli::UzaqPoza(double Dt) {
	if (Net.Silah != SilahNo) UzaqSilah();
	if (Net.Hereket != HerKohne) {
		HerKohne = Net.Hereket;
		Govde.tek_hereket(gd::Klip(Net.Hereket & 31), 1.0, true);
	}
	Durus = FMath::Min<int32>(Net.Durus, 2);
	LzNov = Net.Bayraq & FCanliNet::LAZER_IQ ? 2 : (Net.Bayraq & FCanliNet::LAZER ? 1 : 0);
	const double Hz = GetVelocity().Size2D() / METR;
	MeylG = FMath::Lerp(MeylG, Net.Meyl / 10000.0, FMath::Clamp(Dt * 14, 0.0, 1.0));
	Govde.hazir = Net.Bayraq & FCanliNet::HAZIR;
	Govde.baxilan = INFINITY;
	Govde.boru_bos = Net.Bayraq & FCanliNet::BORU_BOS;
	Govde.durus = gd::move_toward(Govde.durus, Durus, Dt * (Durus < 2 && Govde.durus <= 1 ? 2.4 : 1.5));
	if (Govde.surgu_u >= 0 && (Govde.surgu_u += Dt * Silah.tempo / 60.0) > 1) Govde.surgu_u = -1;
	Govde.doldur_u = Net.Doldur ? (Net.Doldur - 1) / 254.0 : -1;
	Poza(Hz, MeylG, (Net.Bayraq & FCanliNet::NISAN) && Hz < 3.6, Net.Baxis / 180.0, Dt);
	if ((UzAddim += Hz * Dt) > (Hz > 3.6 ? 1.45 : .74) && Hz > .5) {
		UzAddim = 0;
		Ses::Cal(this, TEXT("addimb"), Ayaq(), Hz > 3.6 ? -4 : (Durus ? -24 : -13), 2.2);
		AddimSesi(Hz);
	}
}
void ACanli::AtisGoster(const FSilah &S, bool bSus, const FVector &P, const FVector &Yon) {
	Govde.atis();
	LuleIsti += .02;
	if (S.surgulu || S.bPompa) Govde.surgu_u = 0;
	if (AEffekt *F = AEffekt::Al(this)) {
		const FVector Ag = Agiz() / METR;
		if (!bSus) F->AgizAlovu(FVector::DistSquared(Ag, P) < 4 ? Ag : P, Yon, false);
		FTransform Gt = SilahYeri();
		Gt.SetLocation(Gt.TransformPosition(gd::UeP(Govde.hisse.gilz)));
		const FVector Sag = FVector::CrossProduct(FVector::UpVector, Yon).GetSafeNormal();
		if (*S.GilzAd) F->Gilz(Gt, Sag * (Govde.hisse.gilz.x < -.004 ? -1 : 1) * Ixtiyari(2.2, 3.4) - Yon * Ixtiyari(-.4, .8) + FVector(0, 0, Ixtiyari(1, 1.9)), S.GilzAd);
	}
	if (bSus) Ses::Cal(this, *(FString(S.Ses) + TEXT("_o")), P * METR, -17, 3, S.SesTz * Ixtiyari(1.35, 1.45));
	else Ses::Ates(this, P * METR, false, S.Ses, S.SesTz, S.SesDb);
}
void ACanli::YerAyagi() {
	Govde.yer_y = [this](const gd::Vector3 &P) {
		FHitResult H;
		const FVector X = gd::UeP(P);
		const double Z = Ayaq().Z;
		return (GetWorld()->LineTraceSingleByChannel(H, FVector(X.X, X.Y, Z + 45), FVector(X.X, X.Y, Z - 45), KANAL_BAXIS) ? H.ImpactPoint.Z : Z) / METR;
	};
}
void ACanli::EndPlay(const EEndPlayReason::Type R) {
	Siyahi.FindOrAdd(GetWorld()).Remove(this);
	if (R != EEndPlayReason::Destroyed) Siyahi.Remove(GetWorld());
	Super::EndPlay(R);
}

FVector ACanli::Ayaq() const { return GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight()); }
FVector ACanli::Goz() const {
	if (bReqdoll) return GetMesh()->GetBoneLocation(GetMesh()->GetBoneName(Govde.zona_sumuk(0)));
	return Ayaq() + GetActorQuat().RotateVector(gd::UeOn(Govde.goz_y) * METR);
}
FVector ACanli::Merkez() const {
	if (bReqdoll) return GetMesh()->GetBoneLocation(GetMesh()->GetBoneName(Govde.zona_sumuk(2)));
	const double D = Govde.durus;
	return Ayaq() + GetActorQuat().RotateVector(GovdeSur) + FVector(0, 0, (D <= 1 ? FMath::Lerp(1.2, .75, FMath::Clamp(D, 0., 1.)) : FMath::Lerp(.75, .2, D - 1)) * METR);
}
FTransform ACanli::ZonaYeri(int32 Z) const {
	if (bReqdoll) return gd::UeT(Govde.zona_bag(Z)) * GetMesh()->GetBoneTransform(GetMesh()->GetBoneName(Govde.zona_sumuk(Z)), RTS_World);
	return gd::UeAktor(Govde.zona_yeri(Z)) * FTransform(GetActorQuat(), Ayaq() + Surusme + GetActorQuat().RotateVector(GovdeSur));
}

bool ACanli::ModelQur(const TCHAR *A) {
	USkeletalMesh *M = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("/Game/Esger/%s.%s"), A, A));
	if (!M || !Govde.qur(M)) {
		UE_LOG(LogTaktiki, Error, TEXT("Əsgər modeli qurulmadı: %s"), A);
		return false;
	}
	GetMesh()->SetSkeletalMeshAsset(M);
	GetMesh()->SetAnimInstanceClass(UEsgerAnim::StaticClass());
	Anim = Cast<UEsgerAnim>(GetMesh()->GetAnimInstance());
	for (int32 Z = 0; Z < Zona::SAY; Z++) Zonalar.Add(M->GetRefSkeleton().GetBoneName(Govde.zona_sumuk(Z)), Z);
	return true;
}

void ACanli::SilahQur(USceneComponent *Valideyn, bool bBirinciSexs) {
	if (SilahKok->GetAttachParent() != Valideyn) SilahKok->AttachToComponent(Valideyn, FAttachmentTransformRules::KeepRelativeTransform);
	for (auto &H : SilahHisse)
		if (H.Value) H.Value->DestroyComponent();
	SilahHisse.Reset();
	const TCHAR *H[] = { TEXT("govde"), TEXT("surgu"), TEXT("daraq"), TEXT("tetik"), TEXT("cekme") };
	const FString Ks = FString::Printf(TEXT("/Game/Silah/%s_"), Silah.Fayl);
	for (const TCHAR *X : H) {
		if (!Silah.bCekme && FCString::Strcmp(X, TEXT("cekme")) == 0) continue;
		UStaticMesh *Ms = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("%s%s.%s_%s"), *Ks, X, Silah.Fayl, X), nullptr, Silah.bKod ? LOAD_NoWarn | LOAD_Quiet : LOAD_None);
		if (!Ms) { // modellərin hamısında hər hissə olmur (məs. barabanda sürgü yoxdur)
			if (FCString::Strcmp(X, TEXT("govde")) == 0) UE_LOG(LogTaktiki, Error, TEXT("Silah modeli yoxdur: %s"), Silah.Fayl);
			continue;
		}
		if (Silah.bKod && FCString::Strcmp(X, TEXT("govde")) == 0) {
			auto Sk = [Ms](const TCHAR *A, gd::Vector3 &V) {
				if (const UStaticMeshSocket *S = Ms->FindSocket(A)) V = gd::GdP(FVector(S->RelativeLocation));
			};
			Sk(TEXT("agiz"), Silah.agiz);
			Sk(TEXT("sag_el"), Silah.sag_el);
			Sk(TEXT("sol_el"), Silah.sol_el);
			Sk(TEXT("gilz"), Silah.gilz);
			Sk(TEXT("daraq_yeri"), Silah.daraq_yeri);
			Silah.daraq_yeri.y += .05; // cədvəldəki silahlarda nöqtə yuvadadır, soket isə daraqın tutulan yerindədir
			Silah.surgu0 = Silah.daraq0 = Silah.tetik0 = gd::Vector3();
			Sk(TEXT("p_surgu"), Silah.surgu0);
			Sk(TEXT("p_daraq"), Silah.daraq0);
			Sk(TEXT("p_tetik"), Silah.tetik0);
		}
		if (Silah.bKod && FCString::Strcmp(X, TEXT("cekme")) == 0) Silah.cekme_yeri = gd::GdP(Ms->GetBounds().Origin);
		auto *C = NewObject<UStaticMeshComponent>(this, MakeUniqueObjectName(this, UStaticMeshComponent::StaticClass(), FName(*FString::Printf(TEXT("silah_%s"), X))));
		C->SetStaticMesh(Ms);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCanEverAffectNavigation(false); // yoxsa hər əsgər yarananda və öləndə yol toru yenidən qurulur
		C->SetupAttachment(SilahKok);
		if (bBirinciSexs) {
			C->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
			C->bSelfShadowOnly = false;
		}
		C->RegisterComponent();
		SilahHisse.Add(X, C);
	}
	const FName N[4] = { "surgu", "daraq", "tetik", "cekme" };
	for (int32 I = 0; I < 4; I++) Hs[I].c = SilahHisse.FindRef(N[I]);
	Govde.S = &Silah;
	gd::SilahHisse &Q = Govde.hisse;
	Q.agiz = Silah.agiz;
	Q.sag_el = Silah.sag_el;
	Q.sol_el = Silah.sol_el;
	Q.gilz = Silah.gilz;
	Q.daraq_yeri = Silah.daraq_yeri;
	Q.cekme_yeri = Silah.cekme_yeri;
	Q.surgu0.origin = Silah.surgu0;
	Q.daraq0.origin = Silah.daraq0;
	Q.tetik0.origin = Silah.tetik0;
	Govde.hisse.surgu = &Hs[0];
	Govde.hisse.daraq = &Hs[1];
	Govde.hisse.tetik = &Hs[2];
	Govde.hisse.cekme = &Hs[3];
	Hs[0].set_transform(Govde.hisse.surgu0);
	Hs[1].set_transform(Govde.hisse.daraq0);
	Hs[2].set_transform(Govde.hisse.tetik0);
}

FVector ACanli::Agiz() const { return SilahYeri().TransformPosition(gd::UeP(Govde.hisse.agiz)); }

void ACanli::Poza(double Suret, double Meyl, bool bNisan, double HedefYaw, double Dt) {
	if (bReqdoll || !Anim) return;
	using namespace gd;
	const FVector A = Ayaq();
	Govde.dunya = Transform3D(Basis(V_UST, GdYaw(GetActorRotation().Yaw)), GdP(A));
	Govde.suret_v = GdP(GetVelocity());
	Govde.hedef_yaw = GdYaw(HedefYaw);
	Govde.ayaq_saglam = Beden.Ayaq;
	Govde.havada = GetCharacterMovement()->IsFalling() || GetCharacterMovement()->IsFlying(); // uçuş: maneədən aşma
	if (const APlayerCameraManager *K = GetWorld()->GetFirstPlayerController() ? GetWorld()->GetFirstPlayerController()->PlayerCameraManager : nullptr) Govde.uzaq = FVector::Dist(K->GetCameraLocation(), A) / METR;
	Govde.poza(Suret, Meyl, bNisan, Dt);
	Govde.iskelet.ver(Anim->Poza);
	const double Yh = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	FTransform K = UeAktor(Govde.kok);
	Surusme *= FMath::Exp(-Dt * 14);
	const FVector Sr = GetActorQuat().UnrotateVector(Surusme) + GovdeSur;
	K.AddToTranslation(Sr - FVector(0, 0, Yh));
	GetMesh()->SetRelativeTransform(K);
	FTransform S = UeAktor(Govde.silah_n);
	S.AddToTranslation(Sr - FVector(0, 0, Yh));
	SilahKok->SetRelativeTransform(S);
}

void ACanli::Vuruldu(const FGulle &B, int32 Zona, const FVector &Impuls, const FVector &P) {
	Basqi = FMath::Min(Basqi + .9, 1.5);
	if (B.Sahib.IsValid()) SonVuran = B.Sahib;
	if (Beden.bOlu) {
		Yixil(Impuls, Zona, P);
		return;
	}
	Govde.vurulma(gd::GdY(Impuls.GetSafeNormal()), FMath::Clamp(.45 + Impuls.Size() * .08, .45, 1.0), Zona);
}

void ACanli::Dalga(double Kpa, const FVector &P, ACanli *Kim) {
	const bool bSag = Sagdir();
	Beden.Dalga(Kpa);
	Basqi = FMath::Min(Basqi + Kpa / 25.0, 1.8);
	if (Kim && Kpa > 20) SonVuran = Kim;
	const FVector M = Merkez() / METR;
	if (Beden.bOlu) Yixil((M - P).GetSafeNormal() * FMath::Min(Kpa * .5, 260.0), 2, M);
	else if (!bReqdoll) Govde.diksin(FMath::Min(Kpa / 12.0, 1.0));
	if (bSag && Kim && Kim->bOyuncu && Kim->Teref != Teref && Beden.bOlu) Kim->Deydi(this, FVector::Dist(Kim->Merkez() / METR, M));
}

void ACanli::Yixil(const FVector &Impuls, int32 Zona, const FVector &P) {
	const FUzunIs Uz_(TEXT("yıxılma"));
	if (bReqdoll) return;
	bReqdoll = true;
	if (Server()) {
		YixilN.bVar = true;
		YixilN.Zona = uint8(FMath::Clamp(Zona, 0, Zona::SAY - 1));
		YixilN.Impuls = Impuls;
		YixilN.P = P;
		BedenT = 0;
		BedenYay(0);
	}
	const FVector V = GetVelocity();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetCharacterMovement()->DisableMovement();
	USkeletalMeshComponent *M = GetMesh();
	SilahKok->AttachToComponent(M, FAttachmentTransformRules::KeepWorldTransform, M->GetBoneName(Govde.s.ix[gd::S_EL_R]));
	M->SetCollisionObjectType(ECC_PhysicsBody);
	M->SetCollisionResponseToAllChannels(ECR_Ignore);
	M->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	M->SetCollisionResponseToChannel(KANAL_GULLE, ECR_Block);
	M->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	M->SetAllBodiesSimulatePhysics(true);
	M->SetSimulatePhysics(true);
	M->bBlendPhysics = true;
	// pozanın öz sürəti (yellənən ayaq) bədəni havaya atmasın: hamısı gövdə ilə bir gedir, yuxarı hissə bir az tez
	const double Yr = Ayaq().Z;
	M->SetAllPhysicsAngularVelocityInRadians(FVector::ZeroVector);
	for (FBodyInstance *B : M->Bodies)
		if (B && B->IsInstanceSimulatingPhysics()) B->SetLinearVelocity(V * FMath::GetMappedRangeValueClamped(FVector2D(0, 150), FVector2D(.45, 1.0), B->GetUnrealWorldTransform().GetLocation().Z - Yr), false);
	// güllənin impulsu (N·s = kq·m/s) kiçikdir, bədəni əsasən əzələ boşalması yıxır
	const FName S = M->GetBoneName(Govde.zona_sumuk(FMath::Clamp(Zona, 0, Zona::SAY - 1)));
	M->AddImpulseAtLocation(Impuls * METR * 2.2, P * METR, S);
	// əzələ dərhal boşalmır: gövdə və qollar bir an pozanı saxlayır, dizlər isə birinci bükülür. Başdan vurulan dərhal yıxılır
	const double Az = Zona::Hisse(Zona) == EHisse::Bas ? .10 : gd::randf_range(.35, .70);
	AzaleVer(1);
	GetWorldTimerManager().SetTimer(AzTm, FTimerDelegate::CreateWeakLambda(this, [this, Az, T0 = GetWorld()->GetTimeSeconds()] {
		const double K = 1 - (GetWorld()->GetTimeSeconds() - T0) / Az;
		AzaleVer(FMath::Max(K, 0.0));
		if (K <= 0) GetWorldTimerManager().ClearTimer(AzTm);
	}), .04f, true);
	SetActorTickEnabled(!Beden.bOlu || !Server());
}
void ACanli::AzaleVer(double K) {
	USkeletalMeshComponent *M = GetMesh();
	M->bUpdateJointsFromAnimation = K > 0;
	for (FConstraintInstance *C : M->Constraints) {
		if (!C) continue;
		const FString N = C->JointName.ToString();
		const double G = K * (N.Contains(TEXT("Calf")) || N.Contains(TEXT("Thigh")) ? .12 : N.Contains(TEXT("Foot")) ? .4 : 1.0);
		C->SetAngularDriveMode(EAngularDriveMode::TwistAndSwing); // diz və dirsək menteşədir, SLERP onlarda işləmir
		C->SetOrientationDriveTwistAndSwing(K > 0, K > 0);
		C->SetAngularVelocityDriveTwistAndSwing(K > 0, K > 0);
		C->SetAngularDriveParams(float(AZALE * G), float(AZALE * .06 * G + 2), 0);
	}
}
