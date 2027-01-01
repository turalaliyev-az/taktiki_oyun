// Əsgərin fizika aktivi: 12 zərbə zonası (güllə üçün) və oynaqlar (reqdoll üçün).
#include "Hazirliq.h"
#include "Yazici.h"

#include "Canli.h"
#include "Engine/SkeletalMesh.h"
#include "PhysicsAssetUtils.h"
#include "PhysicsEngine/BoxElem.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/PhysicsConstraintTemplate.h"
#include "PhysicsEngine/SkeletalBodySetup.h"

namespace Hazirliq {
bool BedenFizikasi() {
	const TCHAR *Adlar[] = { TEXT("m01"), TEXT("m03"), TEXT("m04") };
	TArray<USkeletalMesh *> Ms;
	for (const TCHAR *A : Adlar) {
		auto *M = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("/Game/Esger/%s.%s"), A, A));
		if (!M) {
			UE_LOG(LogTaktiki, Error, TEXT("Fizika aktivi: model yoxdur: %s"), A);
			return false;
		}
		Ms.Add(M);
	}
	USkeletalMesh *M = Ms[0];
	gd::Govde G;
	if (!G.qur(M)) return false;
	const FReferenceSkeleton &Rs = M->GetRefSkeleton();
	TArray<FTransform> Kom; // sümüklərin istirahət yeri (komponent fəzası)
	for (int32 I = 0; I < Rs.GetNum(); I++) {
		const int32 V = Rs.GetParentIndex(I);
		Kom.Add(V == INDEX_NONE ? Rs.GetRefBonePose()[I] : Rs.GetRefBonePose()[I] * Kom[V]);
	}
	UPhysicsAsset *P = Yazici::Yeni<UPhysicsAsset>(TEXT("/Game/Esger/PA_esger"));
	static const float KUTLE[8] = { 5, 1.5f, 24, 17, 2.2f, 1.8f, 8, 4.5f };
	FPhysAssetCreateParams Pr;
	for (int32 Z = 0; Z < Zona::SAY; Z++) {
		const EHisse H = Zona::Hisse(Z);
		const FVector O = ACanli::ZonaOlcu(H) * METR;
		const int32 No = FPhysicsAssetUtils::CreateNewBody(P, Rs.GetBoneName(G.zona_sumuk(Z)), Pr);
		USkeletalBodySetup *B = P->SkeletalBodySetups[No];
		const FTransform T = gd::UeT(G.zona_bag(Z));
		FKBoxElem E(O.X, O.Z, O.Y);
		E.Center = T.GetLocation();
		E.Rotation = T.Rotator();
		B->AggGeom.EmptyElements();
		B->AggGeom.BoxElems.Add(E);
		B->CollisionTraceFlag = CTF_UseSimpleAsComplex;
		B->PhysMaterial = FizMat(EMat::Et);
		B->DefaultInstance.SetMassOverride(KUTLE[int32(H)]);
		B->DefaultInstance.LinearDamping = .05f;
		B->DefaultInstance.AngularDamping = 1.2f;
		B->CreatePhysicsMeshes();
		UE_LOG(LogTaktiki, Display, TEXT("zona %d: %s mərkəz %s"), Z, *B->BoneName.ToString(), *(T * Kom[G.zona_sumuk(Z)]).GetLocation().ToString());
	}
	P->UpdateBodySetupIndexMap();
	// sıfır vəziyyəti: uşaq sümük istirahətdən Ox ətrafında Orta bucağı qədər dönmüş haldadır; hədlər ondan hər tərəfə sayılır
	// S1: yana, S2: önə-arxaya (dərəcə)
	auto Oynaq = [&](int32 Zu, int32 Zv, const FVector &Tref, double Orta, double S1, double S2, double Tw) {
		const int32 U = G.zona_sumuk(Zu), V = G.zona_sumuk(Zv);
		const FTransform Tu = Kom[U], Tv = Kom[V];
		const FVector J = Tu.GetLocation(), D = (gd::UeT(G.zona_bag(Zu)) * Tu).GetLocation() - J, Dn = D.GetSafeNormal();
		FVector Ox = FVector::CrossProduct(Dn, Tref).GetSafeNormal();
		if (Ox.IsNearlyZero()) Ox = FVector(1, 0, 0);
		const FQuat Don(Ox, Orta);
		const FTransform Um(Don * Tu.GetRotation(), J);
		const bool bMente = S1 <= 0; // menteşə: Tw yarım hərəkət bucağıdır, X oynağın oxudur
		const FTransform F(bMente ? FRotationMatrix::MakeFromXZ(Ox, Dn).ToQuat() : FRotationMatrix::MakeFromXY(Dn, Ox).ToQuat(), J);
		const FTransform F1 = F.GetRelativeTransform(Tu), F2 = (F1 * Um).GetRelativeTransform(Tv);
		const FName N = Rs.GetBoneName(U);
		UPhysicsConstraintTemplate *C = P->ConstraintSetup[FPhysicsAssetUtils::CreateNewConstraint(P, N)];
		FConstraintInstance &I = C->DefaultInstance;
		I.ConstraintBone1 = N;
		I.ConstraintBone2 = Rs.GetBoneName(V);
		I.SetRefFrame(EConstraintFrame::Frame1, F1);
		I.SetRefFrame(EConstraintFrame::Frame2, F2);
		I.SetLinearLimits(LCM_Locked, LCM_Locked, LCM_Locked, 0);
		I.SetAngularSwing1Limit(bMente ? ACM_Locked : ACM_Limited, float(S1));
		I.SetAngularSwing2Limit(bMente ? ACM_Locked : ACM_Limited, float(S2));
		I.SetAngularTwistLimit(ACM_Limited, float(Tw));
		I.SetDisableCollision(true);
		C->SetDefaultProfile(I);
	};
	const FVector On(0, 1, 0), Arxa(0, -1, 0); // istirahət pozasında model +Y-ə baxır
	Oynaq(1, 2, On, .10, 20, 20, 25);
	Oynaq(0, 1, On, .10, 28, 25, 35);
	Oynaq(2, 3, On, .25, 18, 28, 22);
	for (int32 K = 0; K < 8; K += 4) {
		Oynaq(4 + K, 2, On, .75, 75, 70, 40);
		Oynaq(5 + K, 4 + K, On, 1.12, 0, 0, 68);
		Oynaq(6 + K, 3, On, .60, 32, 52, 25);
		Oynaq(7 + K, 6 + K, Arxa, 1.12, 0, 0, 68);
	}
	// qutular oynaqlarda bir-birinə girir: bədənin öz hissələri toqquşmur
	P->CollisionDisableTable.Reset();
	for (int32 A = 0; A < Zona::SAY; A++)
		for (int32 B = A + 1; B < Zona::SAY; B++) P->DisableCollision(A, B);
	P->UpdateBoundsBodiesArray();
	P->SetPreviewMesh(M);
	const bool b = Yazici::Saxla(P);
	for (USkeletalMesh *X : Ms) {
		X->SetPhysicsAsset(P);
		X->PostEditChange();
		Yazici::Saxla(X);
	}
	UE_LOG(LogTaktiki, Display, TEXT("fizika aktivi: %d cisim, %d oynaq"), P->SkeletalBodySetups.Num(), P->ConstraintSetup.Num());
	return b;
}
} // namespace Hazirliq
