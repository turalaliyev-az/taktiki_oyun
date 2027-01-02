#include "Effekt.h"

#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Gulle.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Muhit.h"
#include "Ses.h"

namespace {
constexpr int32 HEDD[] = { 260, 70, 320, 24, 24, 220 };
struct FZerbe { FLinearColor Toz, Qir; double Guc, Olcu, Pay; const TCHAR *Iz; double IzK; };
FZerbe Zerbe(EMat M) {
	auto R = [](double r, double g, double b) { return FLinearColor(FColor(uint8(r * 255), uint8(g * 255), uint8(b * 255))); };
	switch (M) {
		case EMat::Polad: return { R(.62, .62, .62), R(.4, .4, .4), .10, .006, .3, TEXT("iz_metal"), 7 };
		case EMat::Beton: return { R(.72, .70, .67), R(.62, .60, .57), .34, .014, 1, TEXT("iz_beton"), 14 };
		case EMat::Kerpic: return { R(.66, .42, .32), R(.55, .30, .22), .34, .014, 1, TEXT("iz_kerpic"), 14 };
		case EMat::Agac: return { R(.60, .48, .34), R(.55, .40, .24), .18, .012, 1, TEXT("iz_agac"), 7 };
		case EMat::Suse: return { R(.80, .86, .86), R(.8, .9, .9), .12, .010, 1, TEXT("iz_beton"), 6 };
		case EMat::Et: return { R(.34, .05, .04), R(.3, .02, .02), .16, .004, 0, nullptr, 0 };
		case EMat::Qum: return { R(.70, .60, .44), R(.60, .50, .36), .42, .008, 1, TEXT("iz_torpaq"), 9 };
		default: return { R(.44, .35, .25), R(.30, .22, .15), .46, .014, 1, TEXT("iz_torpaq"), 14 };
	}
}
constexpr int32 FXH[] = { 40, 640, 48, 48 };
FVector Ixt(const FVector &N, double Yayilma) { return FMath::VRandCone(N, FMath::DegreesToRadians(Yayilma)); }
} // namespace

AEffekt::AEffekt() {
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork; // kameranın son yerindən sonra
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Kok"));
}
AEffekt *AEffekt::Al(const UObject *Kim) {
	static TWeakObjectPtr<AEffekt> E;
	UWorld *W = Kim ? Kim->GetWorld() : nullptr;
	if (E.IsValid() && E->GetWorld() == W) return E.Get();
	if (!W || !W->IsGameWorld() || W->bIsTearingDown || !W->HasBegunPlay()) return nullptr; // müştəridə dünya serverin halı gələnə qədər başlamır
	E = W->SpawnActor<AEffekt>();
	return E.Get();
}

void AEffekt::BeginPlay() {
	Super::BeginPlay();
	const TCHAR *M[] = { TEXT("M_Duman"), TEXT("M_Qan"), TEXT("M_Parca"), TEXT("M_Alov"), TEXT("M_AlovYan"), TEXT("izli") };
	auto Mt = [](const TCHAR *A) { return LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Material/%s.%s"), A, A)); };
	for (int32 N = 0; N < NOV_SAY; N++) {
		I[N] = IsmQur(FString::Printf(TEXT("zerre%d"), N), TEXT("/Game/Model/lovhe.lovhe"), Mt(M[N]), HEDD[N], 5);
		Z[N].Reserve(HEDD[N]);
	}
	const TCHAR *Fm[] = { TEXT("fx_torpaq"), TEXT("fx_bulud"), TEXT("fx_partlayis"), TEXT("fx_yanma") };
	for (int32 N = 0; N < FX_SAY; N++) {
		FxM[N] = UMaterialInstanceDynamic::Create(Mt(Fm[N]), this);
		FxI[N] = IsmQur(Fm[N], TEXT("/Game/Model/lovhe.lovhe"), FxM[N], FXH[N], 8);
		FxI[N]->SetTranslucentSortPriority(N);
		FxI[N]->SetVisibility(false);
		for (const TCHAR *S : { TEXT("_a"), TEXT("_b") }) // partlayış qəfil olur: atlas həmişə tam ölçüdə hazır dursun, yoxsa ilk saniyələr bulanıq görünür
			if (auto *T = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/Tekstur/%s%s.%s%s"), Fm[N], S, Fm[N], S))) T->bForceMiplevelsToBeResident = true;
	}
	if (const AMuhit *Mh = AMuhit::Al(GetWorld())) Isiqlandir(Mh);
	for (int32 K = 0; K < 7; K++) {
		auto *L = NewObject<UPointLightComponent>(this, FName(*FString::Printf(TEXT("od%d"), K)));
		L->SetupAttachment(RootComponent);
		L->SetIntensityUnits(ELightUnits::Candelas);
		L->SetLightColor(K < 3 ? FLinearColor(1, .60f, .28f) : FLinearColor(1, .46f, .15f));
		L->SetCastShadows(K == 0 || K == 3 || K == 4);
		L->SetSourceRadius(40);
		L->SetVisibility(false);
		L->RegisterComponent();
		OdL.Add(L);
	}
	IzI = IsmQur(TEXT("izli"), TEXT("/Game/Model/lovhe.lovhe"), Mt(TEXT("izli")), 40, 0);
	for (int32 K = 0; K < 3; K++) {
		auto *L = NewObject<UPointLightComponent>(this, FName(*FString::Printf(TEXT("alov%d"), K)));
		L->SetupAttachment(RootComponent);
		L->SetIntensityUnits(ELightUnits::Candelas);
		L->SetIntensity(0);
		L->SetAttenuationRadius(1300);
		L->SetLightColor(FLinearColor(1, .62f, .30f));
		L->SetCastShadows(K == 0);
		L->SetVisibility(false);
		L->RegisterComponent();
		Isiq.Add(L);
		IsiqT.Add(0);
	}
}

UInstancedStaticMeshComponent *AEffekt::IsmQur(const FString &Ad, const TCHAR *Mesh, UMaterialInterface *Mat, int32 Say, int32 Data) {
	auto *C = NewObject<UInstancedStaticMeshComponent>(this, FName(*Ad));
	C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, Mesh));
	if (Mat) C->SetMaterial(0, Mat);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCastShadow(false);
	C->SetCanEverAffectNavigation(false);
	C->SetNumCustomDataFloats(Data);
	C->bAffectDistanceFieldLighting = false;
	C->bAffectDynamicIndirectLighting = false;
	C->SetupAttachment(RootComponent);
	C->RegisterComponent();
	TArray<FTransform> T;
	T.Init(FTransform(FQuat::Identity, FVector(0, 0, -5000), FVector(.0001)), Say);
	C->AddInstances(T, false, true);
	return C;
}

AEffekt::FZerre &AEffekt::Yeni(ENov N) {
	if (Z[N].Num() >= HEDD[N]) Z[N].RemoveAt(0);
	return Z[N].AddDefaulted_GetRef();
}

void AEffekt::Toz(const FVector &P, const FVector &N, EMat M, double Olcu) {
	const double D = FVector::Dist(P, Ses::Dinleyici(GetWorld()) / METR);
	if (D > 400) return;
	const FZerbe Zb = Zerbe(M);
	const bool bYer = M == EMat::Torpaq || M == EMat::Qum, bEt = M == EMat::Et;
	const FVector Kulek = Balistika::Kulek * .5;
	const int32 Say = bEt ? 3 : (D < 120 ? 7 : 4);
	for (int32 K = 0; K < Say; K++) {
		FZerre &X = Yeni(DUMAN);
		X.P = P + N * .04;
		X.V = Ixt(N, bYer ? 16 : 34) * Ixtiyari(.8, bYer ? 7.5 : 5.0) * Olcu + Kulek * .3;
		X.Cekil = 5.0;
		X.Agir = bYer ? 1.2 : .15;
		X.Omur = Ixtiyari(.6, bEt ? .9 : 2.2);
		X.O0 = Zb.Guc * Olcu * .35;
		X.O1 = Zb.Guc * Olcu * Ixtiyari(1.6, 3.4);
		X.R = Zb.Toz;
		X.R.A = bEt ? .30f : .55f;
		X.Don = Ixtiyari(0, 6.28);
		X.DonV = Ixtiyari(-.6, .6);
		X.Kadr = float(FMath::RandHelper(4));
	}
	if (Zb.Pay > 0 && D < 160)
		for (int32 K = 0; K < int32(10 * FMath::Min(Zb.Pay * Olcu, 1.5)); K++) {
			FZerre &X = Yeni(PARCA);
			X.P = P + N * .02;
			X.V = Ixt(N, bYer ? 24 : 50) * Ixtiyari(1.2, bYer ? 7.0 : 5.5);
			X.Agir = 9.8;
			X.Cekil = .6;
			X.Omur = Ixtiyari(.8, 2.2);
			X.O0 = X.O1 = Zb.Olcu * Ixtiyari(.7, 2.6) * Olcu;
			X.R = Zb.Qir * float(Ixtiyari(.7, 1.1));
			X.R.A = 1;
			X.Don = Ixtiyari(0, 6.28);
			X.DonV = Ixtiyari(-18, 18);
			X.Kadr = float(FMath::RandHelper(4));
			X.bYer = true;
		}
	if (bEt && D < 120)
		for (int32 K = 0; K < 5; K++) {
			FZerre &X = Yeni(QAN);
			X.P = P + N * .04;
			X.V = Ixt(N, 28) * Ixtiyari(.6, 3.4);
			X.Agir = 6;
			X.Cekil = 2;
			X.Omur = Ixtiyari(.25, .6);
			X.O0 = .05;
			X.O1 = Ixtiyari(.16, .34);
			X.R = FLinearColor(.075f, .003f, .002f, .85f);
			X.Don = Ixtiyari(0, 6.28);
			X.Kadr = float(FMath::RandHelper(4));
		}
}

void AEffekt::Qigilcim(const FVector &P, const FVector &N) {
	for (int32 K = 0; K < 14; K++) {
		FZerre &X = Yeni(QIGILCIM);
		X.P = P + N * .01;
		X.V = Ixt(N, 62) * Ixtiyari(2, 13);
		X.Agir = 9.8;
		X.Cekil = 1.2;
		X.Omur = Ixtiyari(.08, .55);
		X.O0 = .006;
		X.O1 = .002;
		X.Uzun = .016;
		X.R = FLinearColor(1, .6f, .25f, 1);
	}
}

UDecalComponent *AEffekt::Dekal(const TCHAR *Mt, const FVector &P, const FVector &N, double Olcu, USceneComponent *K, double Derin) {
	auto *M = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Material/%s.%s"), Mt, Mt));
	const FVector S(Derin, Olcu * METR * .5, Olcu * METR * .5);
	FRotator R = (-N).Rotation();
	R.Roll = float(Ixtiyari(0, 360));
	UDecalComponent *D = K && K->Mobility == EComponentMobility::Movable ? UGameplayStatics::SpawnDecalAttached(M, S, K, NAME_None, P * METR, R, EAttachLocation::KeepWorldPosition) : UGameplayStatics::SpawnDecalAtLocation(this, M, S, P * METR, R);
	if (!D) return nullptr;
	D->SetFadeScreenSize(.0015f);
	Izler.Add(D);
	if (Izler.Num() > 160) {
		if (Izler[0].IsValid()) Izler[0]->DestroyComponent();
		Izler.RemoveAt(0);
	}
	return D;
}
void AEffekt::Iz(const FVector &P, const FVector &N, EMat M, double Cap, USceneComponent *K) {
	const FZerbe Zb = Zerbe(M);
	if (Zb.Iz) Dekal(Zb.Iz, P, N, Cap * Zb.IzK * Ixtiyari(.8, 1.3), K);
}
void AEffekt::QanIzi(const FVector &P, const FVector &Yon) {
	FHitResult H;
	const FVector D = (Yon + FVector(0, 0, -.35)).GetSafeNormal();
	if (GetWorld()->LineTraceSingleByObjectType(H, P * METR, (P + D * 3.5) * METR, FCollisionObjectQueryParams(ECC_WorldStatic)))
		if (UDecalComponent *X = Dekal(TEXT("iz_qan"), H.ImpactPoint / METR, H.ImpactNormal, Ixtiyari(.18, .5), nullptr)) X->SortOrder = 2;
}

void AEffekt::AgizAlovu(const FVector &P, const FVector &Yon, bool bOz) {
	FZerre &A = Yeni(ALOV);
	A.P = P + Yon * .05;
	A.V = Yon * 2;
	A.Omur = .035;
	A.O0 = bOz ? .10 : .22;
	A.O1 = A.O0 * 1.5;
	A.R = FLinearColor(1, .72f, .42f, bOz ? .55f : .9f) * float(bOz ? 6 : 14);
	A.R.A = bOz ? .55f : .9f;
	A.Don = Ixtiyari(0, 6.28);
	A.Kadr = float(FMath::RandHelper(4));
	for (int32 K = 0; K < 2; K++) {
		FZerre &D = Yeni(DUMAN);
		D.P = P + Yon * (.1 + .12 * K);
		D.V = Yon * Ixtiyari(1.5, 5) + Balistika::Kulek * .3;
		D.Cekil = 5;
		D.Agir = -.25;
		D.Omur = Ixtiyari(.35, .9);
		D.O0 = .05;
		D.O1 = Ixtiyari(.35, .8);
		D.R = FLinearColor(.55f, .55f, .55f, bOz ? .07f : .13f);
		D.Don = Ixtiyari(0, 6.28);
		D.DonV = Ixtiyari(-1, 1);
		D.Kadr = float(FMath::RandHelper(4));
	}
	UPointLightComponent *L = Isiq[IsiqNo];
	IsiqT[IsiqNo] = .045;
	IsiqNo = (IsiqNo + 1) % Isiq.Num();
	L->SetWorldLocation((P + Yon * .15) * METR);
	L->SetIntensity(bOz ? 26 : 60);
	L->SetVisibility(true);
}

void AEffekt::Gilz(const FTransform &S, const FVector &V, const TCHAR *Ad) {
	int32 Nv = GilzAd.IndexOfByKey(Ad);
	if (Nv == INDEX_NONE) {
		Nv = GilzAd.Add(Ad);
		GilzI.Add(IsmQur(FString(TEXT("gilz_")) + Ad, *FString::Printf(TEXT("/Game/Silah/%s_gilz.%s_gilz"), Ad, Ad), nullptr, 40, 0));
	}
	if (Gz.Num() >= 64) Gz.RemoveAt(0);
	FGilz &G = Gz.AddDefaulted_GetRef();
	G.Nov = Nv;
	G.P = S.GetLocation() / METR;
	G.Q = S.GetRotation();
	G.V = V;
	G.W = FVector(Ixtiyari(-20, 20), Ixtiyari(-20, 20), Ixtiyari(-20, 20));
}

void AEffekt::Izli(int32 No, const FVector &A, const FVector &B, const FVector &Goz) {
	if (No >= 40) return;
	const double U = FMath::Min(FVector::Dist(A, B), 9.0), K = FMath::Clamp(FVector::Dist(Goz, B) / 60, .5, 4.0) * .03;
	const FVector Y = (B - A).GetSafeNormal(), X = (Goz - B).GetSafeNormal();
	IzI->UpdateInstanceTransform(No, FTransform(FRotationMatrix::MakeFromZX(Y, X).ToQuat(), (B - Y * U * .5) * METR, FVector(1, K, U)), true, false, true);
}
void AEffekt::IzliBitir(int32 Say) {
	static int32 Kohne = 0;
	for (int32 K = Say; K < FMath::Min(Kohne, 40); K++) IzI->UpdateInstanceTransform(K, FTransform(FQuat::Identity, FVector(0, 0, -5000), FVector(.0001)), true, false, true);
	Kohne = Say;
	IzI->MarkRenderInstancesDirty();
}
int32 AEffekt::ZerreSayi() const {
	int32 S = 0;
	for (const auto &A : Z) S += A.Num();
	return S;
}

void AEffekt::Tick(float Dt) {
	const FUzunIs Uz_(TEXT("effektlər"));
	Super::Tick(Dt);
	const APlayerController *Pc = GetWorld()->GetFirstPlayerController();
	FVector Goz = FVector::ZeroVector;
	FRotator Gr;
	if (Pc) Pc->GetPlayerViewPoint(Goz, Gr);
	const FTransform Gizli(FQuat::Identity, FVector(0, 0, -5000), FVector(.0001));
	for (int32 N = 0; N < NOV_SAY; N++) {
		TArray<FZerre> &A = Z[N];
		for (int32 K = A.Num() - 1; K >= 0; K--) {
			FZerre &X = A[K];
			X.Yas += Dt;
			if (X.Yas > X.Omur) {
				A.RemoveAtSwap(K);
				continue;
			}
			X.V *= FMath::Exp(-X.Cekil * Dt);
			X.V.Z -= X.Agir * Dt;
			const FVector P2 = X.P + X.V * Dt;
			if (X.bYer && X.V.Z < 0) {
				FHitResult H;
				if (GetWorld()->LineTraceSingleByChannel(H, X.P * METR, P2 * METR, KANAL_BAXIS)) {
					X.V = FVector(X.V.X * .3, X.V.Y * .3, -X.V.Z * .2);
					X.DonV *= .3;
					X.bYer = FMath::Abs(X.V.Z) > .3;
					if (!X.bYer) {
						X.V = FVector::ZeroVector;
						X.Agir = X.DonV = 0;
					}
					continue;
				}
			}
			X.P = P2;
			X.Don += X.DonV * Dt;
		}
		if (N == DUMAN) A.Sort([&](const FZerre &a, const FZerre &b) { return FVector::DistSquared(a.P * METR, Goz) > FVector::DistSquared(b.P * METR, Goz); });
		static int32 Kohne[NOV_SAY] = {};
		const int32 Say = FMath::Max(A.Num(), Kohne[N]);
		if (!Say) continue;
		Kohne[N] = A.Num();
		TArray<FTransform> T;
		T.Reserve(Say);
		for (int32 K = 0; K < Say; K++) {
			if (K >= A.Num()) {
				T.Add(Gizli);
				continue;
			}
			const FZerre &X = A[K];
			const double U = X.Yas / X.Omur, O = FMath::Lerp(X.O0, X.O1, N == DUMAN ? 1 - FMath::Square(1 - U) : U);
			const FVector P = X.P * METR, B = (Goz - P).GetSafeNormal();
			if (X.Uzun > 0) {
				const FVector Y = X.V.GetSafeNormal();
				T.Emplace(FRotationMatrix::MakeFromZX(Y, B).ToQuat(), P, FVector(1, O, FMath::Max(X.V.Size() * X.Uzun, O)));
			} else {
				T.Emplace(FRotationMatrix::MakeFromXZ(B, FVector::UpVector).ToQuat() * FQuat(FVector::ForwardVector, X.Don), P, FVector(1, O, O));
			}
			const float Al = float(N == PARCA ? 1.0 : (N == ALOV || N == ALOVYAN || N == QIGILCIM ? 1 - U : FMath::Min(U * 12, 1.0) * FMath::Square(1 - U)));
			const float D[5] = { X.R.R, X.R.G, X.R.B, X.R.A * Al, X.Kadr };
			I[N]->SetCustomData(K, D, false);
		}
		I[N]->BatchUpdateInstancesTransforms(0, T, true, true, true);
	}
	for (int32 K = Teleler.Num() - 1; K >= 0; K--) { // istilik tələlərinin izi
		FTele &X = Teleler[K];
		X.V *= FMath::Exp(-.8 * Dt);
		X.V.Z -= 6 * Dt;
		X.P += X.V * Dt;
		if ((X.Yas += Dt) > 3.4) Teleler.RemoveAtSwap(K);
		else if ((X.D -= Dt) <= 0) X.D = .07, Tustu(X.P, .55, 2.6, .30);
	}
	FxTick(Dt, Goz);
	// gilzlər
	for (int32 K = Gz.Num() - 1; K >= 0; K--) {
		FGilz &G = Gz[K];
		G.Yas += Dt;
		if (G.Yas > 25) {
			Gz.RemoveAt(K);
			continue;
		}
		if (G.bYerde) continue;
		G.V.Z -= 9.8 * Dt;
		const FVector P2 = G.P + G.V * Dt;
		FHitResult H;
		if (GetWorld()->LineTraceSingleByChannel(H, G.P * METR, P2 * METR, KANAL_BAXIS)) {
			if (G.V.Size() > 1.6) Ses::Cal(this, TEXT("metal"), H.ImpactPoint, -26, 2, 2.2);
			G.P = H.ImpactPoint / METR + H.ImpactNormal * .005;
			G.V = G.V.MirrorByVector(H.ImpactNormal) * .32;
			G.W *= .5;
			if (G.V.Size() < .5) {
				G.bYerde = true;
				G.Q = FRotationMatrix::MakeFromYZ(FVector(FMath::Cos(G.Yas * 50), FMath::Sin(G.Yas * 50), 0), H.ImpactNormal).ToQuat();
			}
			continue;
		}
		G.P = P2;
		G.Q = FQuat(G.W.GetSafeNormal(), G.W.Size() * Dt) * G.Q;
	}
	for (int32 N = 0; N < GilzI.Num(); N++) {
		TArray<FTransform> T;
		for (const FGilz &G : Gz)
			if (G.Nov == N && T.Num() < 40) T.Emplace(G.Q, G.P * METR);
		const int32 S = T.Num();
		if (!S && !GilzI[N]->IsVisible()) continue;
		GilzI[N]->SetVisibility(S > 0);
		while (T.Num() < 40) T.Add(Gizli);
		GilzI[N]->BatchUpdateInstancesTransforms(0, T, true, true, true);
	}
	for (int32 K = 0; K < Isiq.Num(); K++)
		if (IsiqT[K] > 0 && (IsiqT[K] -= Dt) <= 0) Isiq[K]->SetVisibility(false);
}

// ---------- partlayış, tüstü, yanğın ----------
void AEffekt::Isiqlandir(const AMuhit *M) {
	for (UMaterialInstanceDynamic *X : FxM) {
		if (!X) continue;
		X->SetVectorParameterValue(TEXT("GunesYon"), FLinearColor(M->FxYon));
		X->SetVectorParameterValue(TEXT("GunesReng"), M->FxGunes);
		X->SetVectorParameterValue(TEXT("GoyReng"), M->FxGoy);
		X->SetScalarParameterValue(TEXT("AlovK"), M->FxAlov);
	}
}
void AEffekt::Topa(const FTopa &T, const FVector &P, int32 Say) {
	const int32 N = Say ? Say : T.Say;
	for (int32 K = 0; K < N; K++) {
		if (Fx[T.Sekil].Num() >= FXH[T.Sekil]) Fx[T.Sekil].RemoveAt(0);
		FFx &X = Fx[T.Sekil].AddDefaulted_GetRef();
		const bool bCox = T.Say > 1;
		X.P = P + FMath::VRand() * T.Radius * FMath::FRand();
		FVector Y;
		if (T.bHalqa) {
			const double A = FMath::FRand() * 2 * UE_DOUBLE_PI;
			Y = FVector(FMath::Cos(A), FMath::Sin(A), .03);
		} else {
			Y = Ixt(FVector::UpVector, T.Yayilma);
		}
		X.V = Y * Ixtiyari(T.V0, T.V1);
		X.A = Balistika::Kulek * T.Kulek + FVector(0, 0, T.Cazibe);
		X.Omur = T.Omur * (bCox ? Ixtiyari(.7, 1) : 1);
		X.Olcu = T.Olcu * (bCox ? Ixtiyari(.7, 1.25) : 1);
		X.B0 = T.B0;
		X.B1 = T.B1;
		X.Sonme = T.Sonme * Ixtiyari(.7, 1.2);
		X.bDik = T.bDik;
		if (!T.bDik) {
			X.Don = Ixtiyari(-UE_DOUBLE_PI, UE_DOUBLE_PI);
			X.DonV = Ixtiyari(-.16, .16);
		}
		X.Isti = T.Isti;
		X.Gedis = T.Gedis;
		X.Dovr = T.Dovr;
		X.Ofs = FMath::FRand() * 64;
		X.Yumsaq = T.Yumsaq;
		X.Qabaq = T.Qabaq;
		X.Itme = T.Itme;
		X.R = T.R;
		X.bDavam = T.bDavam;
		X.bGuzgu = FMath::RandBool();
	}
}
void AEffekt::OdYandir(const FVector &P, double Guc, double Omur, double Radius, int32 No, double Qalan) {
	// 0-2 partlayış, 3-6 yanğın; boş yoxdursa ən köhnəsi əvəz olunur
	const int32 A = Qalan > 0 ? 3 : 0, B = Qalan > 0 ? OdL.Num() : 3;
	int32 En = INDEX_NONE;
	for (int32 K = A; K < B && En == INDEX_NONE; K++)
		if (!OdL[K]->IsVisible()) En = K;
	if (En == INDEX_NONE) {
		double Ey = -1;
		for (const FOdIsiq &X : Od) {
			const int32 K = OdL.IndexOfByKey(X.L);
			if (K >= A && K < B && X.Yas > Ey) Ey = X.Yas, En = K;
		}
		Od.RemoveAll([&](const FOdIsiq &X) { return X.L == OdL[En]; });
	}
	UPointLightComponent *L = OdL[En];
	L->SetWorldLocation(P * METR);
	L->SetAttenuationRadius(float(Radius * METR));
	L->SetIntensity(float(Guc));
	L->SetVisibility(true);
	FOdIsiq &X = Od.AddDefaulted_GetRef();
	X.L = L;
	X.T = Omur;
	X.Guc = Guc;
	X.Faz = FMath::FRand() * 50;
	X.No = No;
	X.Qalan = Qalan;
}

void AEffekt::Ucqun(const FVector &P, double En, double Hun) {
	const double O = FMath::Clamp(En * 1.5 + Hun * .5, 4.0, 26.0);
	const FLinearColor Tz(.52f, .47f, .40f, .72f);
	Topa({ .Sekil = F_BULUD, .Say = 16, .Omur = 7.0 + .22 * O, .Olcu = O * .62, .R = Tz, .V0 = .20 * O, .V1 = .52 * O, .Yayilma = 100, .Sonme = .55 * O, .Cazibe = .1, .Kulek = .35, .B0 = .4, .B1 = 1.5, .Gedis = .8, .Yumsaq = .12 * O, .Radius = .30 * O, .Itme = .6 }, P + FVector(0, 0, Hun * .25));
	Topa({ .Sekil = F_BULUD, .Say = 9, .Omur = 12.0 + .3 * O, .Olcu = O * .9, .R = FLinearColor(.50f, .46f, .40f, .45f), .V0 = .03 * O, .V1 = .14 * O, .Yayilma = 70, .Sonme = .2 * O, .Cazibe = -.05, .Kulek = .55, .B0 = .6, .B1 = 1.7, .Yumsaq = .16 * O, .Radius = .25 * O, .Itme = .5 }, P + FVector(0, 0, Hun * .4));
	for (int32 K = 0; K < 60; K++) { // sıçrayan qırıntı
		FZerre &X = Yeni(PARCA);
		X.P = P + FVector(Ixtiyari(-En, En) * .7, Ixtiyari(-En, En) * .7, Ixtiyari(.2, 1) * Hun);
		X.V = Ixt(FVector::UpVector, 80) * Ixtiyari(1, 7);
		X.Agir = 9.8;
		X.Cekil = .3;
		X.Omur = Ixtiyari(1.5, 3.5);
		X.O0 = X.O1 = Ixtiyari(.04, .22);
		X.R = FLinearColor(.34f, .31f, .27f, 1) * float(Ixtiyari(.6, 1.1));
		X.R.A = 1;
		X.Don = Ixtiyari(0, 6.28);
		X.DonV = Ixtiyari(-9, 9);
		X.Kadr = float(FMath::RandHelper(4));
		X.bYer = true;
	}
	// toz görünməni də kəsir
	Buludlar.Add({ P + FVector(0, 0, Hun * .4), O * .35, O * .8, 0, 11, .55 });
}
void AEffekt::Partlayis(const FVector &P, double Tnt) {
	FHitResult H;
	const bool bYer = GetWorld()->LineTraceSingleByChannel(H, (P + FVector(0, 0, .3)) * METR, (P - FVector(0, 0, 30)) * METR, KANAL_BAXIS);
	const double W = FMath::Pow(Tnt, 1.0 / 3.0), O = 13.0 * FMath::Pow(W, 1.35), Yz = bYer ? H.ImpactPoint.Z / METR : P.Z - 30;
	const bool bYerde = P.Z - Yz < 1.5 * W + .2, bBoyuk = Tnt > .6;
	const FLinearColor Torpaq(.30f, .245f, .18f), Tz(.46f, .39f, .30f, .62f);
	// od kürəsi və qalxan qara tüstü; qumbarada od demək olar görünmür
	Topa({ .Sekil = F_PARTLAYIS, .Say = 1, .Omur = 2.6 + 2.4 * W, .Olcu = O * (bBoyuk ? 1.0 : .62), .R = FLinearColor(.27f, .24f, .21f), .Isti = bBoyuk ? 26.0 : 12.0, .Gedis = bBoyuk ? .43 : .34, .Yumsaq = .15 * O, .bDik = true, .Itme = .6 }, P);
	if (bBoyuk) Topa({ .Sekil = F_PARTLAYIS, .Say = 2, .Omur = 2.0 + 1.6 * W, .Olcu = O * .62, .R = FLinearColor(.24f, .21f, .18f), .Isti = 20, .Gedis = .45, .Yumsaq = .1 * O, .Radius = .10 * O, .bDik = true, .Itme = .6 }, P);
	if (bYerde) {
		Topa({ .Sekil = F_TORPAQ, .Say = Tnt > 1 ? 2 : 1, .Omur = 1.6 + 1.35 * W, .Olcu = O * 1.05, .R = Torpaq, .Gedis = .62, .Yumsaq = .06 * O, .Radius = .02 * O, .bDik = true, .Itme = .7 }, P);
		Topa({ .Sekil = F_BULUD, .Say = int32(12 + 8 * W), .Omur = 2.0 + 2.0 * W, .Olcu = O * .42, .R = Tz, .V0 = .55 * O, .V1 = 1.25 * O, .Sonme = 1.2 * O, .Kulek = .25, .B0 = .35, .B1 = 1.35, .Gedis = .8, .Yumsaq = .12 * O, .Radius = .05 * O, .bHalqa = true, .Itme = .30 }, P); // yer boyu qaçan toz
	}
	Topa({ .Sekil = F_BULUD, .Say = int32(6 + 6 * W), .Omur = 6.0 + 8.0 * W, .Olcu = O * .62, .R = FLinearColor(.34f, .32f, .30f, .42f), .V0 = .10 * O, .V1 = .42 * O, .Yayilma = 60, .Sonme = .35 * O, .Cazibe = .25, .Kulek = .16, .B0 = .45, .B1 = 1.7, .Gedis = .8, .Yumsaq = .15 * O, .Radius = .12 * O, .Itme = .35 }, P); // qalan tüstü
	for (int32 K = 0; K < int32(34 * FMath::Clamp(W, .6, 2.0)); K++) { // kəsəklər
		FZerre &X = Yeni(PARCA);
		X.P = P + FVector(0, 0, .1);
		X.V = Ixt(FVector::UpVector, 62) * Ixtiyari(4, 17) * FMath::Clamp(W, .6, 1.8);
		X.Agir = 9.8;
		X.Cekil = .35;
		X.Omur = Ixtiyari(1.6, 4);
		X.O0 = X.O1 = Ixtiyari(.02, .09) * FMath::Clamp(W, .6, 1.8);
		X.R = FLinearColor(.07f, .05f, .035f, 1);
		X.Don = Ixtiyari(0, 6.28);
		X.DonV = Ixtiyari(-14, 14);
		X.Kadr = float(FMath::RandHelper(4));
		X.bYer = true;
	}
	for (int32 K = 0; K < 40; K++) { // közərən qəlpələr
		FZerre &X = Yeni(QIGILCIM);
		X.P = P + FVector(0, 0, .1);
		X.V = Ixt(FVector::UpVector, 80) * Ixtiyari(12, 48);
		X.Agir = 9.8;
		X.Cekil = 1.6;
		X.Omur = Ixtiyari(.12, .9);
		X.O0 = .016;
		X.O1 = .004;
		X.Uzun = .02;
		X.R = FLinearColor(1, .55f, .2f, 1);
	}
	const AMuhit *Mh = AMuhit::Al(GetWorld());
	const bool bGece = Mh && Mh->Gecedir();
	OdYandir(P + FVector(0, 0, 1.0 + .10 * O), (bGece ? 2600.0 : 16000.0) * W, .25 + .22 * W, 30 * W + 8, 0, 0);
	const FVector Kl = Balistika::Kulek * .12;
	Buludlar.Add({ P + FVector(0, 0, .24 * O) + Kl, .10 * O, .30 * O, 1.5, 3.5 + 5.5 * W, .55 });
	if (bYerde) {
		Buludlar.Add({ P + FVector(0, 0, .08 * O) + Kl, .10 * O, .42 * O, 1.2, 2.0 + 2.0 * W, .35 });
		His(FVector(P.X, P.Y, Yz), 2.4 * O * .45);
	}
}
void AEffekt::Tustu(const FVector &P, double Olcu, double Omur, double Six, const FVector &V) {
	Topa({ .Sekil = F_BULUD, .Say = 1, .Omur = Omur, .Olcu = Olcu, .R = FLinearColor(.58f, .57f, .55f, float(Six)), .V0 = .1, .V1 = .4, .Cazibe = .05, .Kulek = .10, .B0 = .35, .B1 = 1.7, .Gedis = .85, .Yumsaq = .35 * Olcu, .Itme = .25 }, P);
	FFx &X = Fx[F_BULUD].Last();
	X.V += V;
	X.Sonme = V.Size() * 1.6;
}
void AEffekt::IstiTele(const FVector &P, const FVector &V) {
	FZerre &X = Yeni(ALOV);
	X.P = P, X.V = V;
	X.Agir = 6, X.Cekil = .8;
	X.Omur = 3.6;
	X.O0 = .9, X.O1 = .35;
	X.R = FLinearColor(1, .80f, .50f) * 60;
	X.R.A = 1;
	Teleler.Add({ P, V });
}
void AEffekt::His(const FVector &P, double En) {
	UDecalComponent *D = Dekal(TEXT("M_His"), P, FVector::UpVector, En, nullptr, 130);
	if (!D) return;
	Izler.RemoveAt(Izler.Num() - 1); // his güllə izlərinin növbəsinə düşmür
	D->SortOrder = 1;
	Hisler.Add(D);
	if (Hisler.Num() > 24) {
		if (Hisler[0].IsValid()) Hisler[0]->DestroyComponent();
		Hisler.RemoveAt(0);
	}
}
void AEffekt::Perde(const FVector &P) {
	// külək tüstünü aparır, ona görə pərdə küləkaltı tərəfə uzanır
	FMenbe &M = Menbeler.AddDefaulted_GetRef();
	M.T = { .Sekil = F_BULUD, .Say = 60, .Omur = 13, .Olcu = 3.4, .R = FLinearColor(.80f, .81f, .82f, .80f), .V0 = .7, .V1 = 2.2, .Yayilma = 84, .Sonme = .35, .Cazibe = -.01, .Kulek = .020, .B0 = .30, .B1 = 2.5, .Gedis = .9, .Yumsaq = 1.0, .Radius = .3, .bDavam = true, .Itme = .55 };
	M.P = P + FVector(0, 0, .15);
	M.Qalan = 38;
	M.No = ++MenbeNo;
	const FVector K = Balistika::Kulek * .10;
	Buludlar.Add({ P + FVector(0, 0, 1.4), .5, 4.2, 9, 46, 1.1 });
	for (int32 J = 1; J <= 2; J++) Gecikme.Add({ 4.0 * J, [this, P, K, J] { Buludlar.Add({ P + FVector(0, 0, 1.7) + K * (4.0 * J), .8, 4.4, 8, 42, .8 }); } });
}
void AEffekt::Nisan(const FVector &P, const FLinearColor &R, double San) {
	FMenbe &M = Menbeler.AddDefaulted_GetRef();
	M.T = { .Sekil = F_BULUD, .Say = 26, .Omur = 9, .Olcu = 1.1, .R = FLinearColor(R.R, R.G, R.B, .75f), .V0 = 1.2, .V1 = 1.9, .Yayilma = 10, .Cazibe = .06, .Kulek = .10, .B0 = .30, .B1 = 2.8, .Gedis = .9, .Yumsaq = .6, .Radius = .08, .bDavam = true, .Itme = .35 };
	M.P = P + FVector(0, 0, .1);
	M.Qalan = San;
	M.No = ++MenbeNo;
}
int32 AEffekt::Yandir(const FVector &P, double O, double San) {
	const int32 No = ++MenbeNo;
	const AMuhit *Mh = AMuhit::Al(GetWorld());
	const bool bGece = Mh && Mh->Gecedir();
	if (Mh && Mh->Gun == EGun::Yagis) San *= .6;
	FMenbe A, B;
	A.T = { .Sekil = F_YANMA, .Say = 4, .Omur = 2.6, .Olcu = 5.2 * O, .R = FLinearColor(.12f, .11f, .10f, .85f), .Isti = 13, .Dovr = 26, .Yumsaq = .5, .Radius = .85 * O, .Qabaq = 1.5 * O, .bDik = true, .bDavam = true, .Itme = .7 };
	B.T = { .Sekil = F_BULUD, .Say = 34, .Omur = 11, .Olcu = 2.6 * O, .R = FLinearColor(.055f, .050f, .048f, .72f), .V0 = 1.9, .V1 = 3.0, .Yayilma = 9, .Cazibe = .10, .Kulek = .13, .B0 = .45, .B1 = 3.4, .Gedis = .9, .Yumsaq = .8, .Radius = .35 * O, .bDavam = true, .Itme = .35 };
	A.P = P;
	B.P = P + FVector(0, 0, 1.2 * O);
	A.Qalan = B.Qalan = San;
	A.No = B.No = No;
	Menbeler.Add(A);
	Menbeler.Add(B);
	Topa(A.T, P, 2);
	OdYandir(P + FVector(0, 0, 1.5 * O), (bGece ? 55.0 : 160.0) * O, 0, 18 * O + 4, No, San);
	return No;
}
double AEffekt::Kecirilme(const FVector &A, const FVector &B) const {
	double X = 0;
	const FVector D = B - A;
	const double L = D.Size();
	if (L < .1) return 1;
	for (const FBulud &Q : Buludlar) {
		const double R = FMath::Lerp(Q.R0, Q.R1, FMath::Sqrt(FMath::Clamp(Q.Yas / Q.T, 0.0, 1.0)));
		const double M = FVector::DotProduct(Q.P - A, D) / (L * L), S = FMath::Clamp(M, 0.0, 1.0), H = FVector::Dist(A + D * S, Q.P);
		if (H >= R) continue;
		const double Yari = FMath::Sqrt(R * R - H * H), M0 = M * L; // kürənin içində qalan hissə
		X += FMath::Max(FMath::Min(M0 + Yari, L) - FMath::Max(M0 - Yari, 0.0), 0.0) * Q.Six * (1.0 - Hamar(.65, 1, Q.Yas / Q.Omur));
	}
	return FMath::Exp(-X);
}

void AEffekt::FxTick(float Dt, const FVector &Goz) {
	for (int32 K = Gecikme.Num() - 1; K >= 0; K--)
		if ((Gecikme[K].T -= Dt) <= 0) {
			const TFunction<void()> F = MoveTemp(Gecikme[K].F);
			Gecikme.RemoveAt(K);
			F();
		}
	for (int32 K = Menbeler.Num() - 1; K >= 0; K--) {
		FMenbe &M = Menbeler[K];
		M.Yigim += Dt * M.T.Say / M.T.Omur;
		const int32 S = int32(M.Yigim);
		M.Yigim -= S;
		if (S) Topa(M.T, M.P, S);
		if ((M.Qalan -= Dt) <= 0) Menbeler.RemoveAt(K);
	}
	for (int32 K = Buludlar.Num() - 1; K >= 0; K--)
		if ((Buludlar[K].Yas += Dt) > Buludlar[K].Omur) Buludlar.RemoveAt(K);
	for (int32 K = Od.Num() - 1; K >= 0; K--) {
		FOdIsiq &X = Od[K];
		X.Yas += Dt;
		double G;
		if (X.Qalan > 0) {
			const double T = X.Yas + X.Faz;
			G = X.Guc * (.75 + .25 * FMath::PerlinNoise1D(float(T * 6)) + .18 * FMath::PerlinNoise1D(float(T * 17))) * FMath::Min((X.Qalan - X.Yas) / 3, 1.0);
			if (X.Yas > X.Qalan) G = -1;
		} else {
			const double U = X.Yas / X.T;
			G = U < 1 ? X.Guc * FMath::Square(1 - U) : -1;
		}
		if (G < 0) {
			X.L->SetVisibility(false);
			Od.RemoveAt(K);
		} else {
			X.L->SetIntensity(float(G));
		}
	}
	const FVector Gm = Goz / METR;
	const FTransform Gizli(FQuat::Identity, FVector(0, 0, -5000), FVector(.0001));
	for (int32 N = 0; N < FX_SAY; N++) {
		TArray<FFx> &Ax = Fx[N];
		for (int32 K = Ax.Num() - 1; K >= 0; K--) {
			FFx &X = Ax[K];
			if ((X.Yas += Dt) > X.Omur) {
				Ax.RemoveAt(K);
				continue;
			}
			X.V += X.A * Dt;
			const double S = X.V.Size();
			if (S > .001) X.V *= FMath::Max(S - X.Sonme * Dt, 0.0) / S;
			X.P += X.V * Dt;
			X.Don += X.DonV * Dt;
		}
		const int32 Say = FMath::Max(Ax.Num(), FxKohne[N]);
		FxKohne[N] = Ax.Num();
		if (!Say) continue;
		FxI[N]->SetVisibility(Ax.Num() > 0);
		Ax.Sort([&](const FFx &a, const FFx &b) { return FVector::DistSquared(a.P, Gm) > FVector::DistSquared(b.P, Gm); });
		TArray<FTransform> Tr;
		Tr.Reserve(Say);
		for (int32 K = 0; K < Say; K++) {
			if (K >= Ax.Num()) {
				Tr.Add(Gizli);
				continue;
			}
			const FFx &X = Ax[K];
			const double U = X.Yas / X.Omur, O = X.Olcu * (X.B0 == X.B1 ? X.B0 : FMath::Lerp(X.B0, X.B1, FMath::Sqrt(U)));
			const FVector G = Gm - X.P, B = G.GetSafeNormal();
			FVector P = X.P + B * FMath::Min(X.Qabaq, G.Size() * .4);
			FQuat Q;
			if (X.bDik) { // şaquli qalır, yuxarıdan baxanda bir az əyilir
				const FVector Sg = FVector::CrossProduct(FVector::UpVector, B).GetSafeNormal(), Yx = FMath::Lerp(FVector::UpVector, FVector::CrossProduct(B, Sg).GetSafeNormal(), .35 * FMath::Abs(B.Z)).GetSafeNormal();
				Q = FRotationMatrix::MakeFromZX(Yx, B).ToQuat();
				P += Yx * O * .49;
			} else {
				Q = FRotationMatrix::MakeFromXZ(B, FVector::UpVector).ToQuat() * FQuat(FVector::ForwardVector, X.Don);
			}
			Tr.Emplace(Q, P * METR, FVector(1, O, O));
			const double Al = (X.bDavam ? FMath::Min(U / .12, 1.0) : 1) * (U > X.Itme ? 1 - (U - X.Itme) / (1 - X.Itme) : 1);
			const double F = X.Dovr > 0 ? FMath::Fmod(X.Yas * X.Dovr + X.Ofs, 64.0) : FMath::Pow(U, X.Gedis) * 62.9;
			const float D[8] = { X.R.R, X.R.G, X.R.B, float(X.R.A * Al), float(F), float(X.Isti), float(X.Yumsaq * METR), X.bGuzgu ? 1.f : 0.f };
			FxI[N]->SetCustomData(K, D, false);
		}
		FxI[N]->BatchUpdateInstancesTransforms(0, Tr, true, true, true);
	}
}
