#include "SilahQur.h"
#include "Hazirliq.h"

#include "CompGeom/PolygonTriangulation.h"
#include "DynamicMesh/DynamicMeshAttributeSet.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshSocket.h"
#include "Operations/MeshBoolean.h"
#include "Yazici.h"

using namespace UE::Geometry;
using P2 = FVector2D;
using P3 = FVector3d;

namespace {
TArray<FName> Renkler;
constexpr double Pi = UE_DOUBLE_PI;

double Sahe(const TArray<P2> &P) {
	double S = 0;
	for (int32 I = 0, N = P.Num(); I < N; I++) S += P2::CrossProduct(P[I], P[(I + 1) % N]);
	return S * .5;
}
/// Yaxın nöqtələri atır, saat əqrəbinin əksinə düzür
TArray<P2> Temiz(const TArray<P2> &P) {
	TArray<P2> Q;
	for (const P2 &X : P)
		if (!Q.Num() || (X - Q.Last()).Size() > .02) Q.Add(X);
	while (Q.Num() > 3 && (Q[0] - Q.Last()).Size() < .02) Q.Pop();
	if (Sahe(Q) < 0) Algo::Reverse(Q);
	return Q;
}
/// Künclər qövslə əvəz olunur
TArray<P2> Yumru(const TArray<P2> &P, double R, int32 Seg) {
	TArray<P2> Q;
	const int32 N = P.Num();
	for (int32 I = 0; I < N; I++) {
		const P2 &A = P[(I + N - 1) % N], &B = P[I], &K = P[(I + 1) % N];
		const P2 E0 = (B - A).GetSafeNormal(), E1 = (K - B).GetSafeNormal();
		const double F = FMath::Atan2(P2::CrossProduct(E0, E1), P2::DotProduct(E0, E1)), Fm = FMath::Abs(F);
		if (Fm < .42 || R <= 0) {
			Q.Add(B);
			continue;
		}
		const double Tn = FMath::Tan(FMath::Min(Fm, 2.9) * .5), T = FMath::Min3(R * 1.12 * Tn, (B - A).Size() * .45, (K - B).Size() * .45), Rr = T / Tn;
		const P2 Nr = P2(-E0.Y, E0.X) * FMath::Sign(F), M = B - E0 * T + Nr * Rr;
		const int32 S = FMath::Max(1, FMath::RoundToInt32(Fm / (Pi * .5) * (Seg + 1)));
		for (int32 J = 0; J <= S; J++) {
			const double Al = F * J / S;
			const P2 D = -Nr;
			Q.Add(M + P2(D.X * FMath::Cos(Al) - D.Y * FMath::Sin(Al), D.X * FMath::Sin(Al) + D.Y * FMath::Cos(Al)) * Rr);
		}
	}
	return Temiz(Q);
}
/// Profilin içəri çəkilməsi: tərəf çevrilirsə həmin yerdə məsafə azaldılır
void Ic(const TArray<P2> &P, double D, TArray<P2> &Yon, TArray<double> &Mes) {
	const int32 N = P.Num();
	Yon.SetNum(N);
	Mes.Init(D, N);
	for (int32 I = 0; I < N; I++) {
		const P2 E0 = (P[I] - P[(I + N - 1) % N]).GetSafeNormal(), E1 = (P[(I + 1) % N] - P[I]).GetSafeNormal();
		const P2 N0(-E0.Y, E0.X), N1(-E1.Y, E1.X), Or = (N0 + N1).GetSafeNormal();
		Yon[I] = Or / FMath::Max(P2::DotProduct(Or, N0), .35);
	}
	for (int32 T = 0; T < 60; T++) {
		bool bOk = true;
		for (int32 I = 0; I < N; I++) {
			const int32 J = (I + 1) % N;
			const P2 E = P[J] - P[I], Y = E + Yon[J] * Mes[J] - Yon[I] * Mes[I];
			if (P2::DotProduct(E, Y) < E.SizeSquared() * .04) {
				Mes[I] *= .86;
				Mes[J] *= .86;
				bOk = false;
			}
		}
		if (bOk) break;
	}
}
double Hecm(const FDynamicMesh3 &M) {
	double V = 0;
	for (int32 T : M.TriangleIndicesItr()) {
		const FIndex3i I = M.GetTriangle(T);
		V += P3::DotProduct(M.GetVertex(I.A), P3::CrossProduct(M.GetVertex(I.B), M.GetVertex(I.C)));
	}
	return V;
}
void Hazirla(FDynamicMesh3 &M) {
	M.EnableAttributes();
	M.Attributes()->EnableMaterialID();
}
void Uc(FDynamicMesh3 &M, int32 A, int32 B, int32 K, int32 Mt) {
	if (A == B || B == K || A == K) return;
	const int32 T = M.AppendTriangle(A, B, K);
	if (T >= 0) M.Attributes()->GetMaterialID()->SetValue(T, Mt);
}
} // namespace

int32 FSilahHisse::Reng(FName N) {
	const int32 I = Renkler.Find(N);
	return I != INDEX_NONE ? I : Renkler.Add(N);
}
int32 FSilahHisse::Elave(FDynamicMesh3 &&M) {
	if (Hecm(M) > 0) M.ReverseOrientation(); // mühərrikin qaydası: normal (v2-v0)×(v1-v0)
	return C.Add({ MoveTemp(M) });
}

int32 FSilahHisse::Cokluq(TArray<P2> Pr, double U0, double U1, const TCHAR *Mt, double Fas, int32 Seg, TFunctionRef<P3(double, double, double)> Yr) {
	Pr = Temiz(Pr);
	Fas = FMath::Min(Fas, FMath::Abs(U1 - U0) * .49);
	const TArray<P2> Q = Yumru(Pr, Fas, Seg);
	const int32 N = Q.Num(), Lay = Fas > 0 ? Seg : 0;
	TArray<P2> Yn;
	TArray<double> Ms;
	Ic(Q, Fas, Yn, Ms);
	const int32 R0 = Reng(Mt), R1 = Fas > 0 && Fas < 2.6 && !FString(Mt).StartsWith(TEXT("rezin")) && !FString(Mt).StartsWith(TEXT("suse")) && !FString(Mt).StartsWith(TEXT("parlaq")) && !FString(Mt).StartsWith(TEXT("qirmizi")) ? Reng(FName(*(FString(Mt) + TEXT("_k")))) : R0;
	FDynamicMesh3 M;
	Hazirla(M);
	auto Nq = [&](int32 Tr, int32 K, int32 I) { return Tr * (Lay + 1) * N + K * N + (I % N); };
	TArray<P2> Son;
	for (int32 Tr = 0; Tr < 2; Tr++)
		for (int32 K = 0; K <= Lay; K++) {
			const double Th = Lay ? Pi * .5 * K / Lay : 0, D = 1 - FMath::Cos(Th), U = Fas * (1 - FMath::Sin(Th));
			for (int32 I = 0; I < N; I++) {
				const P2 P = Q[I] + Yn[I] * Ms[I] * D;
				M.AppendVertex(Yr(Tr ? U1 - U : U0 + U, P.X, P.Y));
				if (Tr && K == Lay) Son.Add(P);
			}
		}
	for (int32 I = 0; I < N; I++) {
		Uc(M, Nq(1, 0, I), Nq(0, 0, I), Nq(0, 0, I + 1), R0);
		Uc(M, Nq(1, 0, I), Nq(0, 0, I + 1), Nq(1, 0, I + 1), R0);
		for (int32 K = 0; K < Lay; K++) {
			Uc(M, Nq(1, K + 1, I), Nq(1, K, I), Nq(1, K, I + 1), R1);
			Uc(M, Nq(1, K + 1, I), Nq(1, K, I + 1), Nq(1, K + 1, I + 1), R1);
			Uc(M, Nq(0, K, I), Nq(0, K + 1, I), Nq(0, K + 1, I + 1), R1);
			Uc(M, Nq(0, K, I), Nq(0, K + 1, I + 1), Nq(0, K, I + 1), R1);
		}
	}
	TArray<FIndex3i> Tc;
	TArray<FVector2d> Sd;
	for (const P2 &P : Son) Sd.Add(FVector2d(P.X, P.Y));
	PolygonTriangulation::TriangulateSimplePolygon<double>(Sd, Tc, false);
	for (const FIndex3i &T : Tc) {
		const bool bMus = P2::CrossProduct(Son[T.B] - Son[T.A], Son[T.C] - Son[T.A]) >= 0;
		const int32 B = bMus ? T.B : T.C, K = bMus ? T.C : T.B;
		Uc(M, Nq(1, Lay, T.A), Nq(1, Lay, B), Nq(1, Lay, K), R0);
		Uc(M, Nq(0, Lay, T.A), Nq(0, Lay, K), Nq(0, Lay, B), R0);
	}
	return Elave(MoveTemp(M));
}
int32 FSilahHisse::Prof(const TArray<P2> &Pr, double En, const TCHAR *Mt, double Fas, double X0, int32 Seg) {
	return Cokluq(Pr, X0 - En / 2, X0 + En / 2, Mt, Fas, Seg, [](double U, double A, double B) { return P3(U, A, B); });
}
int32 FSilahHisse::ProfZ(const TArray<P2> &Pr, double Z0, double Z1, const TCHAR *Mt, double Fas) {
	return Cokluq(Pr, Z0, Z1, Mt, Fas, 2, [](double U, double A, double B) { return P3(A, B, U); });
}
int32 FSilahHisse::ProfY(const TArray<P2> &Pr, double Y0, double Y1, const TCHAR *Mt, double Fas) {
	return Cokluq(Pr, Y0, Y1, Mt, Fas, 2, [](double U, double A, double B) { return P3(A, U, B); });
}
int32 FSilahHisse::Kub(const P3 &Mr, const P3 &Ol, const TCHAR *Mt, double Fas, int32 Seg) {
	const double A = Ol.Y / 2, B = Ol.Z / 2;
	return Prof({ { Mr.Y - A, Mr.Z - B }, { Mr.Y + A, Mr.Z - B }, { Mr.Y + A, Mr.Z + B }, { Mr.Y - A, Mr.Z + B } }, Ol.X, Mt, FMath::Min(Fas, .45 * FMath::Min(Ol.Y, Ol.Z)), Mr.X, Seg);
}
int32 FSilahHisse::Torna(const TArray<P2> &Pr, const TCHAR *Mt, double A, double B, int32 Seg, EOx Ox) {
	FDynamicMesh3 M;
	Hazirla(M);
	const int32 R0 = Reng(Mt), R1 = FString(Mt).StartsWith(TEXT("rezin")) || FString(Mt).StartsWith(TEXT("suse")) || FString(Mt).StartsWith(TEXT("mis")) || FString(Mt).StartsWith(TEXT("ucluq")) || FString(Mt).StartsWith(TEXT("parlaq")) || FString(Mt).StartsWith(TEXT("qirmizi")) ? R0 : Reng(FName(*(FString(Mt) + TEXT("_k"))));
	auto Yr = [&](double U, double P, double Q) { return Ox == Y ? P3(A + P, U, B + Q) : (Ox == X ? P3(U, A + P, B + Q) : P3(A + P, B + Q, U)); };
	TArray<TArray<int32>> Hl;
	for (const P2 &P : Pr) {
		TArray<int32> &L = Hl.AddDefaulted_GetRef();
		if (P.Y <= .02) L.Init(M.AppendVertex(Yr(P.X, 0, 0)), Seg);
		else
			for (int32 I = 0; I < Seg; I++) {
				const double Al = 2 * Pi * I / Seg;
				L.Add(M.AppendVertex(Yr(P.X, P.Y * FMath::Cos(Al), P.Y * FMath::Sin(Al))));
			}
	}
	for (int32 J = 0; J + 1 < Pr.Num(); J++) {
		const P2 D = Pr[J + 1] - Pr[J];
		const bool bKn = D.Size() < 2.2 && FMath::Abs(D.X) > .1 && FMath::Abs(D.Y) > .1; // kiçik maili halqa: yonulmuş kənar
		for (int32 I = 0; I < Seg; I++) {
			const int32 K = (I + 1) % Seg;
			Uc(M, Hl[J][I], Hl[J][K], Hl[J + 1][K], bKn ? R1 : R0);
			Uc(M, Hl[J][I], Hl[J + 1][K], Hl[J + 1][I], bKn ? R1 : R0);
		}
	}
	for (int32 Uc0 = 0; Uc0 < 2; Uc0++) {
		const int32 J = Uc0 ? Pr.Num() - 1 : 0;
		if (Pr[J].Y <= .02) continue;
		const int32 O = M.AppendVertex(Yr(Pr[J].X, 0, 0));
		for (int32 I = 0; I < Seg; I++) Uc0 ? Uc(M, O, Hl[J][I], Hl[J][(I + 1) % Seg], R0) : Uc(M, O, Hl[J][(I + 1) % Seg], Hl[J][I], R0);
	}
	return Elave(MoveTemp(M));
}
int32 FSilahHisse::Sil(double U0, double U1, double R, const TCHAR *Mt, double A, double B, int32 Seg, EOx Ox) {
	const double F = FMath::Min3(R * .18, FMath::Abs(U1 - U0) * .2, .9);
	return Torna({ { U0, R - F }, { U0 + F, R }, { U1 - F, R }, { U1, R - F } }, Mt, A, B, Seg, Ox);
}
int32 FSilahHisse::Boru(double Y0, double Y1, double R1, double R0, const TCHAR *Mt, double A, double B, int32 Seg, EOx Ox) {
	const int32 I = Sil(Y0, Y1, R1, Mt, A, B, Seg, Ox), K = Torna({ { Y0 - 2, R0 }, { Y1 + 2, R0 } }, Mt, A, B, Seg, Ox);
	Kes(I, K);
	return I;
}
int32 FSilahHisse::Yay(const P3 &Mr, double R, double Ml, double U0, double U1, const TCHAR *Mt) {
	TArray<P3> L;
	const int32 N = FMath::Max(4, FMath::CeilToInt32(FMath::Abs(U1 - U0) / 12));
	for (int32 I = 0; I <= N; I++) {
		const double A = FMath::DegreesToRadians(FMath::Lerp(U0, U1, double(I) / N));
		L.Add(Mr + P3(0, FMath::Cos(A) * R, FMath::Sin(A) * R));
	}
	return Mil(L, Ml, Mt);
}
int32 FSilahHisse::Mil(const TArray<P3> &Yol, double R, const TCHAR *Mt, int32 Seg) {
	FDynamicMesh3 M;
	Hazirla(M);
	const int32 R0 = Reng(Mt), N = Yol.Num();
	P3 Yn = FMath::Abs((Yol[1] - Yol[0]).GetSafeNormal().X) > .9 ? P3(0, 0, 1) : P3(1, 0, 0);
	for (int32 J = 0; J < N; J++) {
		const P3 T0 = (Yol[FMath::Max(J, 1)] - Yol[FMath::Max(J, 1) - 1]).GetSafeNormal(), T1 = (Yol[FMath::Min(J, N - 2) + 1] - Yol[FMath::Min(J, N - 2)]).GetSafeNormal(), T = (T0 + T1).GetSafeNormal();
		Yn = (Yn - T * P3::DotProduct(Yn, T)).GetSafeNormal();
		const P3 Us = P3::CrossProduct(T, Yn);
		for (int32 I = 0; I < Seg; I++) {
			const double A = 2 * Pi * I / Seg;
			M.AppendVertex(Yol[J] + (Yn * FMath::Cos(A) + Us * FMath::Sin(A)) * R);
		}
	}
	for (int32 J = 0; J + 1 < N; J++)
		for (int32 I = 0; I < Seg; I++) {
			const int32 K = (I + 1) % Seg;
			Uc(M, J * Seg + I, J * Seg + K, (J + 1) * Seg + K, R0);
			Uc(M, J * Seg + I, (J + 1) * Seg + K, (J + 1) * Seg + I, R0);
		}
	const int32 O0 = M.AppendVertex(Yol[0]), O1 = M.AppendVertex(Yol.Last());
	for (int32 I = 0; I < Seg; I++) {
		Uc(M, O0, (I + 1) % Seg, I, R0);
		Uc(M, O1, (N - 1) * Seg + I, (N - 1) * Seg + (I + 1) % Seg, R0);
	}
	return Elave(MoveTemp(M));
}
void FSilahHisse::Kes(int32 I, int32 Alet) {
	FDynamicMesh3 R;
	// kəsimin içi cismin öz rəngindədir
	const int32 Mt = C[I].M.Attributes()->GetMaterialID()->GetValue(0);
	FDynamicMesh3 &A = C[Alet].M;
	for (int32 T : A.TriangleIndicesItr()) A.Attributes()->GetMaterialID()->SetValue(T, Mt);
	FMeshBoolean B(&C[I].M, &A, &R, FMeshBoolean::EBooleanOp::Difference);
	B.SnapTolerance = 1e-4;
	B.bSimplifyAlongNewEdges = true;
	B.bPreserveTriangleGroups = false;
	B.bPreserveVertexNormals = false;
	B.bPreserveOverlayUVs = false;
	B.Compute();
	if (R.TriangleCount() > 0) C[I].M = MoveTemp(R);
	else UE_LOG(LogTaktiki, Error, TEXT("Kəsim alınmadı: %s"), *Ad);
	C.RemoveAt(Alet);
}
void FSilahHisse::Don(int32 I, EOx Ox, double Dr, const P3 &Mr) {
	const FQuat4d Q(Ox == X ? P3(1, 0, 0) : (Ox == Y ? P3(0, 1, 0) : P3(0, 0, 1)), FMath::DegreesToRadians(Dr));
	FDynamicMesh3 &M = C[I].M;
	for (int32 V : M.VertexIndicesItr()) M.SetVertex(V, Mr + Q.RotateVector(M.GetVertex(V) - Mr));
}
void FSilahHisse::Kocur(int32 I, const P3 &D) {
	FDynamicMesh3 &M = C[I].M;
	for (int32 V : M.VertexIndicesItr()) M.SetVertex(V, M.GetVertex(V) + D);
}
int32 FSilahHisse::Guzgu(int32 I) {
	FDynamicMesh3 M = C[I].M;
	for (int32 V : M.VertexIndicesItr()) {
		P3 P = M.GetVertex(V);
		P.X = -P.X;
		M.SetVertex(V, P);
	}
	M.ReverseOrientation();
	return C.Add({ MoveTemp(M) });
}
void FSilahHisse::Yaz(const TCHAR *Fayl, const TMap<FName, P3> *Noqte) const {
	FMeshQur Q;
	auto Un = [&](const P3 &P) { return FVector(P.X - Pivot.X, Pivot.Y - P.Y, P.Z - Pivot.Z) * .1; };
	const double Hd = FMath::Cos(FMath::DegreesToRadians(33.0));
	for (const FCisim &K : C) {
		const FDynamicMesh3 &M = K.M;
		TMap<int32, TPair<P3, double>> Nm; // üçbucağın normalı və sahəsi
		for (int32 T : M.TriangleIndicesItr()) {
			const FIndex3i I = M.GetTriangle(T);
			const P3 V = P3::CrossProduct(M.GetVertex(I.C) - M.GetVertex(I.A), M.GetVertex(I.B) - M.GetVertex(I.A));
			Nm.Add(T, { V.GetSafeNormal(1e-14), V.Size() * .5 });
		}
		for (int32 T : M.TriangleIndicesItr()) {
			const TPair<P3, double> &N0 = Nm[T];
			if (N0.Value < 1e-7) continue;
			const FIndex3i I = M.GetTriangle(T);
			FVector P[3], N[3];
			const FVector2D U[3] = { { 0, 0 }, { 1, 0 }, { 0, 1 } };
			for (int32 J = 0; J < 3; J++) {
				P3 S = P3::ZeroVector;
				M.EnumerateVertexTriangles(I[J], [&](int32 X) {
					const TPair<P3, double> &N1 = Nm[X];
					if (P3::DotProduct(N0.Key, N1.Key) > Hd) S += N1.Key * N1.Value;
				});
				S = S.GetSafeNormal(1e-14);
				P[J] = Un(M.GetVertex(I[J]));
				N[J] = FVector(S.X, -S.Y, S.Z);
			}
			Q.Ucbucaq(P, N, U, Renkler[M.Attributes()->GetMaterialID()->GetValue(T)]);
		}
	}
	FMeshQur::FSecim S;
	S.bNanite = false;
	S.bToqqusma = false;
	UStaticMesh *Ms = Q.Yaz(FString::Printf(TEXT("/Game/Silah/%s_%s"), Fayl, *Ad), [](FName M) {
		UMaterialInterface *Mt = Hazirliq::Mat(TEXT("S_") + M.ToString());
		return Mt ? Mt : Hazirliq::Mat(TEXT("S_") + M.ToString().LeftChop(2));
	}, S);
	if (Ms && Noqte) {
		for (const auto &X : *Noqte) {
			UStaticMeshSocket *Sk = NewObject<UStaticMeshSocket>(Ms);
			Sk->SocketName = X.Key;
			Sk->RelativeLocation = FVector(X.Value.X, -X.Value.Y, X.Value.Z) * .1;
			Ms->AddSocket(Sk);
		}
		Yazici::Saxla(Ms);
	}
	UE_LOG(LogTaktiki, Display, TEXT("silah %s_%s: %d üçbucaq"), Fayl, *Ad, Q.Say());
}
void FSilahModel::Yaz() {
	for (const auto &X : H) {
		N.Add(FName(*(TEXT("p_") + X->Ad)), X->Pivot);
		X->Yaz(*Fayl);
	}
	G.Yaz(*Fayl, &N);
}
