// Aktyor hərəkəti yazılarını mühərrikin öz nümunələrindən (Epic Mannequin) əsgər skeletinə köçürür.
// Fayllar Epic lisenziyasındadır: layihədə və GitHub-da saxlanmır, hər kompüterdə quraşdırılmış mühərrikdən götürülür (/Game/Mocap .gitignore-dadır).
#include "Hazirliq.h"
#include "Yazici.h"

#include "Animation/AnimData/IAnimationDataController.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Engine/SkeletalMesh.h"
#include "HAL/FileManager.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Skelet.h"

namespace Hazirliq {
namespace {
struct FSum { const TCHAR *Menbe, *Ov; }; ///< mənbə sümüyü və istiqaməti verən uşağı
const FSum SUM[gd::S_SAY] = {
	{ TEXT("pelvis"), nullptr }, { TEXT("spine_02"), nullptr }, { TEXT("spine_03"), nullptr }, { TEXT("spine_05"), nullptr }, { TEXT("neck_01"), nullptr }, { TEXT("head"), nullptr },
	{ TEXT("clavicle_l"), TEXT("upperarm_l") }, { TEXT("upperarm_l"), TEXT("lowerarm_l") }, { TEXT("lowerarm_l"), TEXT("hand_l") }, { TEXT("hand_l"), TEXT("middle_01_l") },
	{ TEXT("clavicle_r"), TEXT("upperarm_r") }, { TEXT("upperarm_r"), TEXT("lowerarm_r") }, { TEXT("lowerarm_r"), TEXT("hand_r") }, { TEXT("hand_r"), TEXT("middle_01_r") },
	{ TEXT("thigh_l"), TEXT("calf_l") }, { TEXT("calf_l"), TEXT("foot_l") }, { TEXT("foot_l"), TEXT("ball_l") }, { TEXT("ball_l"), nullptr },
	{ TEXT("thigh_r"), TEXT("calf_r") }, { TEXT("calf_r"), TEXT("foot_r") }, { TEXT("foot_r"), TEXT("ball_r") }, { TEXT("ball_r"), nullptr },
};
FQuat Cerceve(const FVector &Sol) { // sol +x, yuxarı +z
	const FVector X = FVector(Sol.X, Sol.Y, 0).GetSafeNormal(), Z = FVector::UpVector, Y = FVector::CrossProduct(Z, X);
	return FQuat(FMatrix(X, Y, Z, FVector::ZeroVector));
}
TArray<FTransform> Kompozit(const FReferenceSkeleton &R, TFunctionRef<FTransform(int32)> Yerli) {
	TArray<FTransform> G;
	for (int32 I = 0; I < R.GetRawBoneNum(); I++) {
		const int32 V = R.GetRawParentIndex(I);
		G.Add(V == INDEX_NONE ? Yerli(I) : Yerli(I) * G[V]);
	}
	return G;
}
bool Kocur(const FString &Yol, const TCHAR *Ad, USkeletalMesh *M) {
	UAnimSequence *A = LoadObject<UAnimSequence>(nullptr, *(Yol + TEXT(".") + FPaths::GetBaseFilename(Yol)));
	if (!A || !A->GetSkeleton()) {
		UE_LOG(LogTaktiki, Error, TEXT("mocap oxunmadı: %s"), *Yol);
		return false;
	}
	const FReferenceSkeleton &Rs = A->GetSkeleton()->GetReferenceSkeleton(), &Rt = M->GetRefSkeleton();
	const TArray<FTransform> S0 = Kompozit(Rs, [&](int32 I) { return Rs.GetRawRefBonePose()[I]; }), T0 = Kompozit(Rt, [&](int32 I) { return Rt.GetRawRefBonePose()[I]; });
	gd::Skeleton3D Sk;
	gd::Skelet Sl;
	Sk.qur(Rt);
	Sl.qur(&Sk);
	int32 Ms[gd::S_SAY], Ht[gd::S_SAY];
	FQuat Uy[gd::S_SAY];
	auto Sn = [&](const TCHAR *N) { return Rs.FindRawBoneIndex(N); };
	for (int32 J = 0; J < gd::S_SAY; J++) {
		Ms[J] = Sn(SUM[J].Menbe);
		Ht[J] = Sl.ix[J];
		if (Ms[J] == INDEX_NONE) {
			UE_LOG(LogTaktiki, Error, TEXT("mocap: sümük yoxdur %s"), SUM[J].Menbe);
			return false;
		}
	}
	const FQuat Cev = Cerceve(T0[Ht[gd::S_BUD]].GetLocation() - T0[Ht[gd::S_BUD_R]].GetLocation()) * Cerceve(S0[Ms[gd::S_BUD]].GetLocation() - S0[Ms[gd::S_BUD_R]].GetLocation()).Inverse();
	for (int32 J = 0; J < gd::S_SAY; J++) { // iki skeletin sakit pozası fərqlidir: uzuvlar istiqamətə görə uyğunlaşdırılır
		Uy[J] = FQuat::Identity;
		if (!SUM[J].Ov) continue;
		const FVector Ds = Cev.RotateVector(S0[Sn(SUM[J].Ov)].GetLocation() - S0[Ms[J]].GetLocation()).GetSafeNormal();
		const int32 Us = J == gd::S_EL || J == gd::S_EL_R ? Sk.find_bone(J == gd::S_EL ? TEXT("Bip01 L Finger2") : TEXT("Bip01 R Finger2")) : Ht[J + 1];
		const FVector Dt = (T0[Us].GetLocation() - T0[Ht[J]].GetLocation()).GetSafeNormal();
		Uy[J] = FQuat::FindBetweenNormals(Dt, Ds);
	}
	Uy[gd::S_BARMAQ] = Uy[gd::S_AYAQ], Uy[gd::S_BARMAQ_R] = Uy[gd::S_AYAQ_R];
	auto Ayaq = [](const TArray<FTransform> &G, int32 B, int32 D, int32 P) { return FVector::Dist(G[B].GetLocation(), G[D].GetLocation()) + FVector::Dist(G[D].GetLocation(), G[P].GetLocation()); };
	const double Mq = Ayaq(T0, Ht[gd::S_BUD], Ht[gd::S_BALDIR], Ht[gd::S_AYAQ]) / Ayaq(S0, Ms[gd::S_BUD], Ms[gd::S_BALDIR], Ms[gd::S_AYAQ]);
	const int32 N = FMath::Max(FMath::RoundToInt32(A->GetPlayLength() * 30), 1);
	TArray<FVector3f> Ps[gd::S_SAY], Ol;
	TArray<FQuat4f> Qs[gd::S_SAY];
	FVector K0, K1;
	for (int32 F = 0; F <= N; F++) {
		const double Z = FMath::Min(double(A->GetPlayLength()), F / 30.0);
		const TArray<FTransform> G = Kompozit(Rs, [&](int32 I) {
			FTransform X;
			A->GetBoneTransform(X, FSkeletonPoseBoneIndex(I), FAnimExtractContext(Z), true);
			if (I == 0) {
				(F ? K1 : K0) = X.GetLocation();
				return Rs.GetRawRefBonePose()[0]; // yerində: yerdəyişməni oyun verir
			}
			return X;
		});
		FQuat Gt[gd::S_SAY];
		for (int32 J = 0; J < gd::S_SAY; J++) {
			const FQuat D = Cev * (G[Ms[J]].GetRotation() * S0[Ms[J]].GetRotation().Inverse()) * Cev.Inverse();
			Gt[J] = (D * Uy[J] * T0[Ht[J]].GetRotation()).GetNormalized();
			const int32 V = Rt.GetRawParentIndex(Ht[J]);
			int32 Vj = INDEX_NONE;
			for (int32 I = 0; I < J; I++)
				if (Ht[I] == V) Vj = I;
			const FQuat Vq = V == INDEX_NONE ? FQuat::Identity : (Vj != INDEX_NONE ? Gt[Vj] : T0[V].GetRotation());
			Qs[J].Add(FQuat4f((Vq.Inverse() * Gt[J]).GetNormalized()));
			FVector P = Rt.GetRawRefBonePose()[Ht[J]].GetLocation();
			if (J == 0) P = T0[Ht[0]].GetLocation() + Cev.RotateVector(G[Ms[0]].GetLocation() - S0[Ms[0]].GetLocation()) * Mq;
			Ps[J].Add(FVector3f(P));
		}
		Ol.Add(FVector3f::OneVector);
	}
	auto *Y = Yazici::Yeni<UAnimSequence>(FString(TEXT("/Game/Mocap/")) + Ad);
	Y->SetSkeleton(M->GetSkeleton());
	IAnimationDataController &C = Y->GetController();
	C.InitializeModel();
	C.OpenBracket(FText::FromString(TEXT("mocap")), false);
	C.SetFrameRate(FFrameRate(30, 1), false);
	C.SetNumberOfFrames(FFrameNumber(N), false);
	for (int32 J = 0; J < gd::S_SAY; J++) {
		const FName Nm = Rt.GetBoneName(Ht[J]);
		C.AddBoneCurve(Nm, false);
		C.SetBoneTrackKeys(Nm, Ps[J], Qs[J], Ol, false);
	}
	C.NotifyPopulated();
	C.CloseBracket(false);
	Yazici::Saxla(Y);
	const FVector Kv = (K1 - K0) / (100.0 * A->GetPlayLength());
	UE_LOG(LogTaktiki, Display, TEXT("mocap %s: %.2f s, kök sürəti (%.2f, %.2f) m/s, miqyas %.3f"), Ad, A->GetPlayLength(), Kv.X, Kv.Y, Mq);
	return true;
}
} // namespace

bool Mocap() {
	USkeletalMesh *M = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Esger/m01.m01"));
	if (!M) return false;
	const FString Mh = FPaths::ConvertRelativePathToFull(FPaths::EngineDir()), Mn = Mh / TEXT("../Templates/TemplateResources/High/Characters/Content/Mannequins");
	const FString Ov = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()) / TEXT("Characters"); // mənbə faylların öz ünvanı belədir
	IFileManager &Fm = IFileManager::Get();
	TArray<FString> Var;
	Fm.FindFilesRecursive(Var, *Ov, TEXT("*"), true, false);
	if (Var.Num()) {
		UE_LOG(LogTaktiki, Error, TEXT("Content/Characters artıq var, toxunulmadı"));
		return false;
	}
	for (const TCHAR *Q : { TEXT("Anims/Rifle"), TEXT("Anims/Death"), TEXT("Meshes") }) {
		TArray<FString> L;
		Fm.FindFilesRecursive(L, *(Mn / Q), TEXT("*.uasset"), true, false);
		for (const FString &F : L) {
			FString X = F;
			FPaths::MakePathRelativeTo(X, *(Mn + TEXT("/")));
			Fm.Copy(*(Ov / TEXT("Mannequins") / X), *F);
		}
	}
	FPackageName::RegisterMountPoint(TEXT("/MoverExamples/"), Mh / TEXT("Plugins/Experimental/MoverExamples/Content/"));
	static const TCHAR *TR[8] = { TEXT("Fwd"), TEXT("Fwd_Right"), TEXT("Right"), TEXT("Bwd_Right"), TEXT("Bwd"), TEXT("Bwd_Left"), TEXT("Left"), TEXT("Fwd_Left") };
	const FString Rf = TEXT("/Game/Characters/Mannequins/Anims/Rifle/"), Cm = TEXT("/MoverExamples/Characters/Mannequins/Animations/Manny/MM_Unarmed_Crouch_Walk_");
	bool b = true;
	for (int32 I = 0; I < 8; I++) {
		b &= Kocur(Rf + TEXT("Walk/MF_Rifle_Walk_") + TR[I], *FString::Printf(TEXT("y%d"), I), M);
		b &= Kocur(Rf + TEXT("Jog/MF_Rifle_Jog_") + TR[I], *FString::Printf(TEXT("q%d"), I), M);
		if (I % 2 == 0) b &= Kocur(Cm + TR[I], *FString::Printf(TEXT("c%d"), I), M);
	}
	static const TCHAR *ZR[] = { TEXT("Front_Lgt_01"), TEXT("Front_Lgt_02"), TEXT("Front_Lgt_03"), TEXT("Front_Lgt_04"), TEXT("Front_Med_01"), TEXT("Front_Med_02"), TEXT("Front_Hvy_01"), TEXT("Back_Med_01") };
	for (int32 I = 0; I < 8; I++) b &= Kocur(Rf + TEXT("HitReact/MM_HitReact_") + ZR[I], *FString::Printf(TEXT("z%d"), I), M);
	b &= Kocur(Rf + TEXT("Jump/MM_Rifle_Jump_Start"), TEXT("t0"), M) && Kocur(Rf + TEXT("Jump/MM_Rifle_Jump_Fall_Loop"), TEXT("t1"), M) && Kocur(Rf + TEXT("Jump/MM_Rifle_Jump_Fall_Land"), TEXT("t2"), M);
	static const TCHAR *OL[] = { TEXT("Front_01"), TEXT("Front_02"), TEXT("Front_03"), TEXT("Back_01"), TEXT("Left_01"), TEXT("Right_01") };
	for (int32 I = 0; I < 6; I++) b &= Kocur(FString(TEXT("/Game/Characters/Mannequins/Anims/Death/MM_Death_")) + OL[I], *FString::Printf(TEXT("o%d"), I), M);
	Fm.DeleteDirectory(*Ov, false, true); // yalnız yuxarıda özümüz köçürdüyümüz nüsxə
	return b;
}
} // namespace Hazirliq
