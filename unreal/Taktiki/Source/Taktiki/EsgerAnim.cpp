#include "EsgerAnim.h"

void FEsgerAnimProxy::PreUpdate(UAnimInstance *I, float Dt) {
	FAnimInstanceProxy::PreUpdate(I, Dt);
	Poza = static_cast<UEsgerAnim *>(I)->Poza;
}
bool FEsgerAnimProxy::Evaluate(FPoseContext &O) {
	O.ResetToRefPose();
	if (!Poza.Num()) return true;
	const FBoneContainer &B = O.Pose.GetBoneContainer();
	for (const FCompactPoseBoneIndex C : O.Pose.ForEachBoneIndex()) {
		const int32 M = B.MakeMeshPoseIndex(C).GetInt();
		if (Poza.IsValidIndex(M)) O.Pose[C] = Poza[M];
	}
	return true;
}
