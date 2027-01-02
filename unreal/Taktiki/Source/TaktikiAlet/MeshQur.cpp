#include "MeshQur.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "PhysicsEngine/BodySetup.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Yazici.h"

FMeshQur::FMeshQur() : A(D) {
	A.Register();
	A.GetVertexInstanceUVs().SetNumChannels(1);
}
FVertexID FMeshQur::TepeAl(const FVector &P) {
	const FIntVector K(FMath::RoundToInt(P.X * 200), FMath::RoundToInt(P.Y * 200), FMath::RoundToInt(P.Z * 200)); // 0.05 mm
	if (const FVertexID *V = Tepe.Find(K)) return *V;
	const FVertexID V = D.CreateVertex();
	A.GetVertexPositions()[V] = FVector3f(P);
	return Tepe.Add(K, V);
}

void FMeshQur::UcbucaqR(const FVector (&P)[3], const FVector (&N)[3], const FVector2D (&UV)[3], FName Mat, const FVector4f (&Reng)[3], const FVector4f *Ek) {
	const FVector Uz = FVector::CrossProduct(P[2] - P[0], P[1] - P[0]);
	if (Uz.SizeSquared() < 1e-10) return;
	const bool bTers = FVector::DotProduct(Uz, N[0] + N[1] + N[2]) < 0;
	if (bQeyd && !Ic) {
		FUc &X = Ucler.AddDefaulted_GetRef();
		for (int32 K = 0; K < 3; K++) X.P[K] = P[K], X.N[K] = N[K], X.U[K] = UV[K], X.R[K] = Reng[K];
		X.Mat = Mat;
	}
	FPolygonGroupID *G = Qrup.Find(Mat);
	if (!G) {
		G = &Qrup.Add(Mat, D.CreatePolygonGroup());
		A.GetPolygonGroupMaterialSlotNames()[*G] = Mat;
	}
	if (Ek && !bEk) bEk = true, A.GetVertexInstanceUVs().SetNumChannels(3);
	const FVertexID T[3] = { TepeAl(P[0]), TepeAl(P[1]), TepeAl(P[2]) };
	if (T[0] == T[1] || T[1] == T[2] || T[0] == T[2]) return;
	TArray<FVertexInstanceID, TInlineAllocator<3>> I;
	for (int32 K = 0; K < 3; K++) {
		const int32 X = bTers ? 2 - K : K;
		const FVertexInstanceID V = D.CreateVertexInstance(T[X]);
		A.GetVertexInstanceNormals()[V] = FVector3f(N[X].GetSafeNormal());
		A.GetVertexInstanceUVs().Set(V, 0, FVector2f(UV[X]));
		A.GetVertexInstanceColors()[V] = Reng[X];
		if (Ek) A.GetVertexInstanceUVs().Set(V, 1, FVector2f(Ek[X].X, Ek[X].Y)), A.GetVertexInstanceUVs().Set(V, 2, FVector2f(Ek[X].Z, Ek[X].W));
		I.Add(V);
	}
	D.CreatePolygon(*G, I);
}

void FMeshQur::Elave(const FMeshQur &B, const FTransform &T) {
	FStaticMeshConstAttributes Ba(B.D);
	const auto Yer = Ba.GetVertexPositions();
	const auto Nr = Ba.GetVertexInstanceNormals();
	const auto Uv = Ba.GetVertexInstanceUVs();
	const auto Rg = Ba.GetVertexInstanceColors();
	const auto Ad = Ba.GetPolygonGroupMaterialSlotNames();
	if (bQeyd) {
		for (FKub X : B.Kublar) X.C = T.TransformPosition(X.C), X.Don = T.GetRotation() * X.Don, Kublar.Add(X);
		for (FUc X : B.Ucler) {
			for (int32 K = 0; K < 3; K++) X.P[K] = T.TransformPosition(X.P[K]), X.N[K] = T.TransformVectorNoScale(X.N[K]);
			Ucler.Add(X);
		}
	}
	TGuardValue<int32> Qr(Ic, 1);
	for (const FTriangleID U : B.D.Triangles().GetElementIDs()) {
		const auto V = B.D.GetTriangleVertexInstances(U);
		FVector P[3], N[3];
		FVector2D Uu[3];
		FVector4f R[3], E[3];
		for (int32 K = 0; K < 3; K++) {
			if (B.bEk) E[K] = FVector4f(Uv.Get(V[K], 1).X, Uv.Get(V[K], 1).Y, Uv.Get(V[K], 2).X, Uv.Get(V[K], 2).Y);
			P[K] = T.TransformPosition(FVector(Yer[B.D.GetVertexInstanceVertex(V[K])]));
			N[K] = T.TransformVectorNoScale(FVector(Nr[V[K]]));
			Uu[K] = FVector2D(Uv.Get(V[K], 0));
			R[K] = Rg[V[K]];
		}
		UcbucaqR(P, N, Uu, Ad[B.D.GetTrianglePolygonGroup(U)], R, B.bEk ? E : nullptr);
	}
}

void FMeshQur::Dord(const FVector (&P)[4], const FVector &N, FName Mat) {
	const FVector Nn[3] = { N, N, N };
	// uv: üzün müstəvisində metrlə
	FVector X, Y;
	N.FindBestAxisVectors(X, Y);
	auto U = [&](const FVector &Q) { return FVector2D(FVector::DotProduct(Q, X), FVector::DotProduct(Q, Y)) / METR; };
	Ucbucaq({ P[0], P[1], P[2] }, Nn, { U(P[0]), U(P[1]), U(P[2]) }, Mat);
	Ucbucaq({ P[0], P[2], P[3] }, Nn, { U(P[0]), U(P[2]), U(P[3]) }, Mat);
}

void FMeshQur::Qutu(const FVector &C, const FVector &O, FName Mat, double F, const FQuat &Don) {
	const FVector H = O * .5;
	if (bQeyd && !Ic) Kublar.Add({ C, O, Mat, F, Don });
	TGuardValue<int32> Qr(Ic, 1);
	const double En = FMath::Min3(O.X, O.Y, O.Z);
	if (F < 0) F = FMath::Min(1.2, En * .22);
	if (En < .8) F = 0; // nazik lövhə
	auto Q = [&](const FVector &P) { return C + Don.RotateVector(P); };
	auto Y = [&](const FVector &N) { return Don.RotateVector(N); };
	// hər künc üçün üç nöqtə: x, y, z üzündə
	auto Nq = [&](int32 I, int32 S0, int32 S1, int32 S2) {
		const FVector S(S0, S1, S2);
		FVector P = S * (H - FVector(F));
		P[I] = S[I] * H[I];
		return P;
	};
	for (int32 I = 0; I < 3; I++) // əsas üzlər
		for (int32 S = -1; S <= 1; S += 2) {
			const int32 B = (I + 1) % 3, K = (I + 2) % 3;
			FVector P[4];
			const int32 Sx[4][2] = { { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, 1 } };
			for (int32 J = 0; J < 4; J++) {
				int32 T[3];
				T[I] = S; T[B] = Sx[J][0]; T[K] = Sx[J][1];
				P[J] = Q(Nq(I, T[0], T[1], T[2]));
			}
			FVector N = FVector::ZeroVector;
			N[I] = S;
			Dord({ P[0], P[1], P[2], P[3] }, Y(N), Mat);
		}
	if (F <= 0) return;
	const FVector2D U0[3] = { { 0, 0 }, { .01, 0 }, { 0, .01 } };
	for (int32 I = 0; I < 3; I++) // kənar zolaqlar (I oxu boyunca), hamar normal
		for (int32 S1 = -1; S1 <= 1; S1 += 2)
			for (int32 S2 = -1; S2 <= 1; S2 += 2) {
				const int32 B = (I + 1) % 3, K = (I + 2) % 3;
				auto Al = [&](int32 Uz, int32 Uc) {
					int32 T[3];
					T[I] = Uc; T[B] = S1; T[K] = S2;
					return Q(Nq(Uz, T[0], T[1], T[2]));
				};
				FVector N1 = FVector::ZeroVector, N2 = FVector::ZeroVector;
				N1[B] = S1;
				N2[K] = S2;
				N1 = Y(N1);
				N2 = Y(N2);
				const FVector P0 = Al(B, -1), P1 = Al(B, 1), P2 = Al(K, 1), P3 = Al(K, -1);
				Ucbucaq({ P0, P1, P2 }, { N1, N1, N2 }, U0, Mat);
				Ucbucaq({ P0, P2, P3 }, { N1, N2, N2 }, U0, Mat);
			}
	for (int32 X = -1; X <= 1; X += 2) // künclər
		for (int32 Yy = -1; Yy <= 1; Yy += 2)
			for (int32 Z = -1; Z <= 1; Z += 2)
				Ucbucaq({ Q(Nq(0, X, Yy, Z)), Q(Nq(1, X, Yy, Z)), Q(Nq(2, X, Yy, Z)) }, { Y(FVector(X, 0, 0)), Y(FVector(0, Yy, 0)), Y(FVector(0, 0, Z)) }, U0, Mat);
}

void FMeshQur::Tir(const FVector &A0, const FVector &B0, double Kq, FName Mat) {
	const FVector V = B0 - A0;
	if (V.Size() < .1) return;
	Qutu((A0 + B0) * .5, FVector(V.Size(), Kq, Kq), Mat, Kq > 5 ? .5 : 0, FRotationMatrix::MakeFromXZ(V, FMath::Abs(V.GetSafeNormal().Z) < .95 ? FVector::UpVector : FVector::ForwardVector).ToQuat());
}

void FMeshQur::Silindr(const FVector &A0, const FVector &B0, double R0, double R1, int32 T, FName Mat, double Metr) {
	const FVector Ox = (B0 - A0).GetSafeNormal();
	FVector X, Y;
	Ox.FindBestAxisVectors(X, Y);
	const double Uz = (B0 - A0).Size() / METR, Cev = 2 * UE_DOUBLE_PI * R0 / METR;
	for (int32 I = 0; I < T; I++) {
		const double A1 = 2 * UE_DOUBLE_PI * I / T, A2 = 2 * UE_DOUBLE_PI * (I + 1) / T;
		const FVector D1 = X * FMath::Cos(A1) + Y * FMath::Sin(A1), D2 = X * FMath::Cos(A2) + Y * FMath::Sin(A2);
		const double U1 = FMath::Max(1.0, FMath::RoundToDouble(Cev / Metr)) * I / T, U2 = FMath::Max(1.0, FMath::RoundToDouble(Cev / Metr)) * (I + 1) / T;
		const FVector P[4] = { A0 + D1 * R0, A0 + D2 * R0, B0 + D2 * R1, B0 + D1 * R1 };
		Ucbucaq({ P[0], P[1], P[2] }, { D1, D2, D2 }, { { U1, 0 }, { U2, 0 }, { U2, Uz / Metr } }, Mat);
		Ucbucaq({ P[0], P[2], P[3] }, { D1, D2, D1 }, { { U1, 0 }, { U2, Uz / Metr }, { U1, Uz / Metr } }, Mat);
		const FVector2D U0[3] = { { 0, 0 }, { .1, 0 }, { 0, .1 } };
		Ucbucaq({ A0, P[0], P[1] }, { -Ox, -Ox, -Ox }, U0, Mat);
		if (R1 > .1) Ucbucaq({ B0, P[3], P[2] }, { Ox, Ox, Ox }, U0, Mat);
	}
}

void FMeshQur::Kise(const FVector &C, const FVector &S, double Yaw, FName Mat) {
	const int32 En = 20, Bn = 12;
	auto Us = [](double X, double K) { return FMath::Sign(X) * FMath::Pow(FMath::Abs(X), K); };
	const FQuat Q(FVector::UpVector, Yaw);
	TArray<FVector> P, N;
	for (int32 J = 0; J <= Bn; J++)
		for (int32 I = 0; I <= En; I++) {
			const double F = -UE_DOUBLE_HALF_PI + UE_DOUBLE_PI * J / Bn, Al = 2 * UE_DOUBLE_PI * (I % En) / En;
			FVector V(Us(FMath::Cos(F), .55) * Us(FMath::Cos(Al), .45) * S.X * .5, Us(FMath::Cos(F), .55) * Us(FMath::Sin(Al), .5) * S.Y * .5, Us(FMath::Sin(F), .75) * S.Z * .5);
			V.Z *= 1.0 - .35 * FMath::Pow(FMath::Abs(V.X) / (S.X * .5), 4.0);
			V.Z += .6 * FMath::Sin(V.X * .4) * FMath::Cos(V.Y * .33);
			P.Add(C + Q.RotateVector(V));
			N.Add(Q.RotateVector((V / S / S).GetSafeNormal()));
		}
	const int32 W = En + 1;
	for (int32 J = 0; J < Bn; J++)
		for (int32 I = 0; I < En; I++) {
			const int32 a = J * W + I, b = a + 1, c = a + W, d = c + 1;
			auto U = [&](int32 K) { return FVector2D(double(K % W) / En * 2.0, double(K / W) / Bn); };
			Ucbucaq({ P[a], P[c], P[b] }, { N[a], N[c], N[b] }, { U(a), U(c), U(b) }, Mat);
			Ucbucaq({ P[b], P[c], P[d] }, { N[b], N[c], N[d] }, { U(b), U(c), U(d) }, Mat);
		}
}

UStaticMesh *FMeshQur::Yaz(const FString &Yol, TFunctionRef<UMaterialInterface *(FName)> Material, const FSecim &Sc) {
	UStaticMesh *M = Yazici::Yeni<UStaticMesh>(Yol);
	M->InitResources();
	M->SetLightingGuid();
	TArray<FStaticMaterial> Mt;
	for (const auto &G : Qrup) Mt.Emplace(Material(G.Key), G.Key, G.Key);
	M->SetStaticMaterials(Mt);
	M->SetNumSourceModels(1);
	FStaticMeshSourceModel &SM = M->GetSourceModel(0);
	SM.BuildSettings.bRecomputeNormals = false;
	SM.BuildSettings.bRecomputeTangents = true;
	SM.BuildSettings.bUseMikkTSpace = true;
	SM.BuildSettings.bGenerateLightmapUVs = false;
	SM.BuildSettings.bUseFullPrecisionUVs = true;
	SM.BuildSettings.bRemoveDegenerates = true;
	FMeshNaniteSettings Nn = M->GetNaniteSettings();
	Nn.bEnabled = Sc.bNanite;
	Nn.ShapePreservation = Sc.bNazik ? ENaniteShapePreservation::PreserveArea : ENaniteShapePreservation::None;
	Nn.FallbackTarget = ENaniteFallbackTarget::RelativeError;
	Nn.FallbackRelativeError = 0.f; // toqquşma və güllə eyni üçbucaqları görsün
	M->SetNaniteSettings(Nn);
	M->CreateMeshDescription(0, MoveTemp(D));
	M->CommitMeshDescription(0);
	M->CreateBodySetup();
	UBodySetup *B = M->GetBodySetup();
	B->CollisionTraceFlag = Sc.Forma ? CTF_UseSimpleAsComplex : CTF_UseComplexAsSimple;
	if (Sc.Forma) Sc.Forma(B);
	B->bDoubleSidedGeometry = true; // güllə divarın içindən arxa üzü tapa bilsin
	if (!Sc.bToqqusma) B->DefaultInstance.SetCollisionProfileName(TEXT("NoCollision"));
	else B->DefaultInstance.SetCollisionProfileName(TEXT("BlockAll"));
	M->Build(true);
	M->PostEditChange();
	Yazici::Saxla(M);
	return M;
}

// ---------- GLB ----------
bool FGlb::Oxu(const FString &Fayl) {
	TArray<uint8> F;
	if (!FFileHelper::LoadFileToArray(F, *Fayl) || F.Num() < 28) return false;
	auto U32 = [&](int32 O) { return *reinterpret_cast<const uint32 *>(F.GetData() + O); };
	if (U32(0) != 0x46546C67) return false;
	const uint32 Jn = U32(12);
	const FUTF8ToTCHAR T(reinterpret_cast<const ANSICHAR *>(F.GetData() + 20), Jn);
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(FString::ConstructFromPtrSize(T.Get(), T.Length())), J) || !J) return false;
	const int32 Bo = 20 + Jn;
	Bin.Append(F.GetData() + Bo + 8, U32(Bo));
	Duyunler.Reset();
	for (const auto &V : J->GetArrayField(TEXT("nodes"))) {
		const auto O = V->AsObject();
		FDuyun N;
		O->TryGetStringField(TEXT("name"), N.Ad);
		double M = -1;
		if (O->TryGetNumberField(TEXT("mesh"), M)) N.Mesh = int32(M);
		const TArray<TSharedPtr<FJsonValue>> *Tr;
		if (O->TryGetArrayField(TEXT("translation"), Tr)) N.Yer = GV((*Tr)[0]->AsNumber(), (*Tr)[1]->AsNumber(), (*Tr)[2]->AsNumber());
		if (O->TryGetArrayField(TEXT("rotation"), Tr)) N.Don = FQuat4d((*Tr)[0]->AsNumber(), (*Tr)[1]->AsNumber(), (*Tr)[2]->AsNumber(), (*Tr)[3]->AsNumber()).GetNormalized();
		if (O->HasField(TEXT("scale")) || O->HasField(TEXT("matrix"))) UE_LOG(LogTaktiki, Warning, TEXT("%s: %s düyününün miqyası nəzərə alınmır"), *Fayl, *N.Ad);
		Duyunler.Add(N);
	}
	return true;
}

TArray<double> FGlb::Ededler(int32 Ac, int32 &K) const {
	const auto A = J->GetArrayField(TEXT("accessors"))[Ac]->AsObject();
	const auto V = J->GetArrayField(TEXT("bufferViews"))[A->GetIntegerField(TEXT("bufferView"))]->AsObject();
	const FString T = A->GetStringField(TEXT("type"));
	K = T == TEXT("SCALAR") ? 1 : (T == TEXT("VEC2") ? 2 : (T == TEXT("VEC3") ? 3 : 4));
	const int32 Ct = A->GetIntegerField(TEXT("componentType")), N = A->GetIntegerField(TEXT("count"));
	const int32 Bt = Ct == 5126 || Ct == 5125 ? 4 : (Ct == 5123 || Ct == 5122 ? 2 : 1);
	double O1 = 0, O2 = 0, St = 0;
	A->TryGetNumberField(TEXT("byteOffset"), O1);
	V->TryGetNumberField(TEXT("byteOffset"), O2);
	V->TryGetNumberField(TEXT("byteStride"), St);
	const int32 Ad = St > 0 ? int32(St) : Bt * K;
	bool bNorm = false;
	A->TryGetBoolField(TEXT("normalized"), bNorm);
	TArray<double> Out;
	Out.Reserve(N * K);
	const uint8 *P = Bin.GetData() + int32(O1 + O2);
	for (int32 I = 0; I < N; I++)
		for (int32 J2 = 0; J2 < K; J2++) {
			const uint8 *Q = P + int64(I) * Ad + J2 * Bt;
			switch (Ct) {
				case 5126: Out.Add(*reinterpret_cast<const float *>(Q)); break;
				case 5125: Out.Add(*reinterpret_cast<const uint32 *>(Q)); break;
				case 5123: Out.Add(*reinterpret_cast<const uint16 *>(Q) / (bNorm ? 65535.0 : 1.0)); break;
				default: Out.Add(*Q / (bNorm ? 255.0 : 1.0)); break;
			}
		}
	return Out;
}

void FGlb::Elave(FMeshQur &Q, const FDuyun &N, bool bYer, double Miq) const {
	if (N.Mesh < 0) return;
	const auto M = J->GetArrayField(TEXT("meshes"))[N.Mesh]->AsObject();
	const TArray<TSharedPtr<FJsonValue>> *Mt = nullptr;
	J->TryGetArrayField(TEXT("materials"), Mt);
	int32 No = 0;
	for (const auto &Pv : M->GetArrayField(TEXT("primitives"))) {
		const auto P = Pv->AsObject();
		const auto At = P->GetObjectField(TEXT("attributes"));
		int32 K;
		const TArray<double> V = Ededler(At->GetIntegerField(TEXT("POSITION")), K);
		const TArray<double> Nr = At->HasField(TEXT("NORMAL")) ? Ededler(At->GetIntegerField(TEXT("NORMAL")), K) : TArray<double>();
		const TArray<double> Uv = At->HasField(TEXT("TEXCOORD_0")) ? Ededler(At->GetIntegerField(TEXT("TEXCOORD_0")), K) : TArray<double>();
		TArray<double> U1, U2, Ix;
		if (At->HasField(TEXT("TEXCOORD_2"))) U1 = Ededler(At->GetIntegerField(TEXT("TEXCOORD_1")), K), U2 = Ededler(At->GetIntegerField(TEXT("TEXCOORD_2")), K);
		if (P->HasField(TEXT("indices"))) Ix = Ededler(P->GetIntegerField(TEXT("indices")), K);
		else
			for (int32 I = 0; I < V.Num() / 3; I++) Ix.Add(I);
		FName Mat(*FString::Printf(TEXT("m%d"), No++));
		double Mi = -1;
		if (Mt && P->TryGetNumberField(TEXT("material"), Mi)) {
			FString Ad = (*Mt)[int32(Mi)]->AsObject()->GetStringField(TEXT("name")), Sol;
			if (Ad.Split(TEXT("."), &Sol, nullptr)) Ad = Sol;
			Mat = FName(*Ad);
		}
		for (int32 I = 0; I + 2 < Ix.Num(); I += 3) {
			FVector Pp[3], Nn[3];
			FVector2D Uu[3];
			FVector4f Ek[3];
			for (int32 T = 0; T < 3; T++) {
				const int32 X = int32(Ix[I + T]);
				if (U2.Num()) Ek[T] = FVector4f(float(U1[X * 2]), float(1 - U1[X * 2 + 1]), float(U2[X * 2]), float(1 - U2[X * 2 + 1])); // glTF v oxunu çevirir
				const FVector Pg = N.Don.RotateVector(FVector(V[X * 3], V[X * 3 + 1], V[X * 3 + 2])), Ng = Nr.Num() ? N.Don.RotateVector(FVector(Nr[X * 3], Nr[X * 3 + 1], Nr[X * 3 + 2])) : FVector::ZeroVector;
				Pp[T] = GV(Pg.X, Pg.Y, Pg.Z) * Miq + (bYer ? N.Yer : FVector::ZeroVector);
				Nn[T] = GY(Ng.X, Ng.Y, Ng.Z);
				Uu[T] = Uv.Num() ? FVector2D(Uv[X * 2], Uv[X * 2 + 1]) : FVector2D::ZeroVector;
			}
			if (!Nr.Num()) {
				// glTF-də ön üz saat əqrəbinin əksinədir; güzgü çevirməsindən sonra normal əks işarə alır
				const FVector G = -FVector::CrossProduct(Pp[1] - Pp[0], Pp[2] - Pp[0]).GetSafeNormal();
				Nn[0] = Nn[1] = Nn[2] = G;
			}
			const FVector4f Ag(1, 1, 1, 1);
			Q.UcbucaqR(Pp, Nn, Uu, Mat, { Ag, Ag, Ag }, U2.Num() ? Ek : nullptr);
		}
	}
}

TArray<FVector4> FMeshQur::Ox(double Ad, double Hund, TFunctionRef<bool(FName)> Olsun) const {
	const int32 N = FMath::CeilToInt32(Hund / Ad) + 1;
	TArray<TArray<FVector>> L;
	L.SetNum(N);
	const auto Adl = A.GetPolygonGroupMaterialSlotNames();
	for (const FTriangleID U : D.Triangles().GetElementIDs()) {
		if (!Olsun(Adl[D.GetTrianglePolygonGroup(U)])) continue;
		const auto T = D.GetTriangleVertices(U);
		FVector P[3];
		for (int32 I = 0; I < 3; I++) P[I] = FVector(D.GetVertexPosition(T[I]));
		for (int32 K = 0; K < N; K++) { // tilin kəsik müstəvisini keçdiyi yerlər
			const double Z = K * Ad;
			for (int32 I = 0; I < 3; I++)
				if (const FVector &X = P[I], &Y = P[(I + 1) % 3]; (X.Z < Z) != (Y.Z < Z)) L[K].Add(FMath::Lerp(X, Y, (Z - X.Z) / (Y.Z - X.Z)));
		}
	}
	auto Kesik = [&](int32 K, const FVector4 &O) { // budaqlar atılır: yalnız oxun yaxınlığındakı nöqtələr
		FVector4 Mn(O.X, O.Y, K * Ad, O.W);
		for (int32 J = 0; J < 6; J++) {
			FBox2D B(ForceInit);
			for (const FVector &X : L[K])
				if (FVector2D::Distance(FVector2D(X), FVector2D(Mn.X, Mn.Y)) < Mn.W * 1.35 + 2) B += FVector2D(X);
			if (!B.bIsValid) break;
			Mn = FVector4(B.GetCenter().X, B.GetCenter().Y, K * Ad, (B.GetExtent().X + B.GetExtent().Y) * .5);
		}
		return Mn;
	};
	TArray<FVector4> C;
	C.SetNum(N);
	const int32 Bs = N / 2; // ortadan başlayır: orada budaqlar gövdəyə qarışmır
	FVector4 Ilk(0, 0, 0, 12);
	double En = -1;
	for (const FVector &X : L[Bs]) { // gövdə qonşu kəsiklərin hamısında eyni yerdədir, budaq isə yox
		double Bal = 1;
		for (int32 K = Bs - 2; K <= Bs + 2; K++) {
			int32 Sy = 0;
			for (const FVector &Y : L[FMath::Clamp(K, 0, N - 1)]) Sy += FVector2D::DistSquared(FVector2D(X), FVector2D(Y)) < 15 * 15;
			Bal *= Sy;
		}
		if (Bal > En) En = Bal, Ilk = FVector4(X.X, X.Y, 0, 8);
	}
	C[Bs] = Kesik(Bs, Ilk);
	for (int32 K = Bs + 1; K < N; K++) C[K] = Kesik(K, C[K - 1]);
	for (int32 K = Bs - 1; K >= 0; K--) {
		C[K] = Kesik(K, C[K + 1]);
		C[K].W = FMath::Clamp(C[K].W, C[K + 1].W, C[K + 1].W * 1.5); // gövdə aşağıya doğru yoğunlaşır
	}
	return C;
}
