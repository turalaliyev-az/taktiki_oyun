#include "Emeliyyat.h"
#include "Artilleriya.h"

#include "Async/ParallelFor.h"
#include "Dunya.h"
#include "Gd.h"

using namespace Qarabag;

const FQuvveT &QuvveT(EQuvve Q) {
	static const FQuvveT L[] = {
		{ TEXT("Sənin dəstən"), TEXT("DƏSTƏ"), TEXT("Sən və dörd döyüşçü. Piyada, helikopterlə və ya paraşütlə gedir"), 0, 1, false, 1.9 },
		{ TEXT("Piyada manqası"), TEXT("MANQA"), TEXT("Altı əsgər, pulemyot və qumbaraatan"), 2, 3, false, 1.8 },
		{ TEXT("Tank"), TEXT("TANK"), TEXT("125 mm top, qalın zireh. Yaxında qumbaraatan təhlükəlidir"), 4, 3, false, 6.5 },
		{ TEXT("Piyada döyüş maşını"), TEXT("PDM"), TEXT("30 mm top və tank əleyhinə raket. Zirehi nazikdir"), 3, 3, false, 7.5 },
		{ TEXT("Mi-24 cütü"), TEXT("Mi-24"), TEXT("Raket və topla üç gediş. Zenitdən qorxur"), 4, 2, true, 62 },
		{ TEXT("Su-25"), TEXT("Su-25"), TEXT("İki 250 kq-lıq bomba və raketlər"), 4, 2, true, 180 },
		{ TEXT("Zərbə PUA-sı"), TEXT("PUA"), TEXT("Yuxarıdan kəşfiyyat və dörd dəqiq bomba"), 4, 1, true, 42 },
		{ TEXT("Topçu zərbəsi"), TEXT("TOPÇU"), TEXT("152 mm, altı mərmi, göstərilən yerə və vaxtda"), 1, 4, true, 300 },
		{ TEXT("Reaktiv artilleriya"), TEXT("RSZO"), TEXT("122 mm-lik iyirmi raket geniş sahəni vurur. Öz adamların 200 m aralı olsun"), 3, 2, true, 300 },
	};
	return L[int32(Q)];
}
const FRolT &RolT(ERol R) {
	static const FRolT L[] = {
		{ TEXT("Komandir"), TEXT("dəstənlə yerdə döyüşürsən") },
		{ TEXT("Artilleriya"), TEXT("minaatan, D-30, 2S1, 2S3: nişan al, düzəliş ver, mövqeni dəyiş") },
		{ TEXT("Reaktiv"), TEXT("Qrad, TOS-1A, Smerç: geniş sahəyə raket yaylımı") },
		{ TEXT("Mi-24"), TEXT("döyüş helikopteri: top, raket, idarə olunan raket") },
		{ TEXT("Su-25"), TEXT("hücum təyyarəsi: bomba, raket, top") },
		{ TEXT("PUA"), TEXT("yuxarıdan kəşfiyyat və dəqiq bomba") },
	};
	return L[int32(R)];
}
const FDusmenT2 &DusmenT2(EDusmen D) {
	static const FDusmenT2 L[] = { { TEXT("piyada"), TEXT("piyada") }, { TEXT("pulemyot nöqtəsi"), TEXT("pulemyot") }, { TEXT("qumbaraatançı"), TEXT("RPQ") }, { TEXT("snayper"), TEXT("snayper") }, { TEXT("tank"), TEXT("tank") }, { TEXT("piyada döyüş maşını"), TEXT("PDM") }, { TEXT("haubitsa"), TEXT("haubitsa"), true }, { TEXT("Osa zenit kompleksi"), TEXT("Osa"), true }, { TEXT("reaktiv yaylım qurğusu"), TEXT("RSZO"), true } };
	return L[int32(D)];
}
int32 FEmr::Xerc() const {
	int32 X = 0;
	for (const FQuvve &Q : Biz) X += QuvveT(Q.Nov).Qiymet;
	return X;
}
int32 FEmr::Say(EQuvve Q) const {
	int32 X = 0;
	for (const FQuvve &B : Biz) X += B.Nov == Q;
	return X;
}
FQuvve *FEmr::Deste() {
	for (FQuvve &Q : Biz)
		if (Q.Nov == EQuvve::DESTE) return &Q;
	return nullptr;
}

namespace {
const FTorpaq &T() { return FTorpaq::Al(); }
double Bucaq(const FVector2D &V) { return FMath::RadiansToDegrees(FMath::Atan2(V.Y, V.X)); }
FVector2D Vek(double Dr) { return FVector2D(FMath::Cos(FMath::DegreesToRadians(Dr)), FMath::Sin(FMath::DegreesToRadians(Dr))); }
double MeylDr(const FVector2D &P, double E = 8) { return FMath::RadiansToDegrees(FMath::Atan(T().Meyl(P.X, P.Y, E).Size())); }
double BinaMes(const FBinaX &B, const FVector2D &P) { // içəridə mənfi
	const FVector2D U = (P - FVector2D(B.P)).GetRotated(-FMath::RadiansToDegrees(B.Yaw));
	const double X = FMath::Abs(U.X) - B.Uz * .5, Y = FMath::Abs(U.Y) - B.En * .5;
	return FMath::Max(X, Y) < 0 ? FMath::Max(X, Y) : FVector2D(FMath::Max(X, 0.0), FMath::Max(Y, 0.0)).Size();
}
TArray<FBinaX> Evler(const FVector2D &M, double R) {
	TArray<FBinaX> L;
	ADunya::Evler_(FBox2D(M - FVector2D(R, R), M + FVector2D(R, R)), [&](const FBinaX &B) { L.Add(B); });
	return L;
}
bool Suda(const FVector2D &P, double Kn = 3) {
	FNoqte N;
	T().Yer(P.X, P.Y, 2, &N);
	return N.bEnli || N.Su < Kn;
}
} // namespace

namespace Emeliyyat {
const TArray<FYer> &Kataloq() {
	static const TArray<FYer> L = {
		{ TEXT("Füzuli istiqaməti"), TEXT("Füzuli"), 0, 0, TEXT("Düzənlikdə ilk müdafiə xətti. Açıq çöldə tank və piyada birlikdə irəliləyir, topçu düşmənin atəş nöqtələrini susdurur."), EGun::Gunduz, 1 },
		{ TEXT("Cəbrayıl yüksəklikləri"), TEXT("Cəbrayıl"), 0, 0, TEXT("Şəhərin üstündəki təpələr yolu nəzarətdə saxlayır. Əvvəl yüksəklik, sonra şəhər."), EGun::Qurub, 1 },
		{ TEXT("Xudafərin keçidi"), TEXT("Xudafərin"), 0, -350, TEXT("Araz boyunca yol və körpülər. Düşmən çəkilərkən körpünü mina ilə bağlaya bilər."), EGun::Seher, 1 },
		{ TEXT("Zəngilan"), TEXT("Zəngilan"), 0, 0, TEXT("Çay vadisi, iki tərəfi meşəli yamac. Texnika yalnız yolla gedir, piyada yamacla."), EGun::Gunduz, 1 },
		{ TEXT("Qubadlı"), TEXT("Qubadlı"), 0, 0, TEXT("Dar dərədə uzanan şəhər. Yuxarıdan baxan pulemyotlar yolu kəsir."), EGun::Yagis, 1 },
		{ TEXT("Laçın dəhlizi"), TEXT("Laçın"), 0, 0, TEXT("Dağ yolu və yamacdakı şəhər. Yolu kəsən qüvvə düşməni təchizatsız qoyur."), EGun::Qurub, 2 },
		{ TEXT("Hadrut"), TEXT("Hadrut"), 0, 0, TEXT("Meşəli dağların arasında qəsəbə. Gecə gizli yaxınlaşma ən qısa yoldur."), EGun::Gece, 1 },
		{ TEXT("Şuşa qayası"), TEXT("Şuşa"), 0, 0, TEXT("Sıldırım üstündə qala. Ağır texnika qalxa bilmir: yüngül silahlı dəstələr, helikopter və hava dəstəyi."), EGun::Seher, 2 },
		{ TEXT("Daşaltı dərəsi"), TEXT("Daşaltı"), 0, 0, TEXT("Qayanın altındakı kənd. Dərə hər tərəfdən görünür, gecə və tüstü kömək edir."), EGun::Gece, 1 },
		{ TEXT("Xocavənd"), TEXT("Xocavənd"), 0, 0, TEXT("Təpəlik əraziyə keçid. Zirehli texnika yan yollarla düşmənin arxasına çıxa bilər."), EGun::Gunduz, 1 },
		{ TEXT("Ağdam düzü"), TEXT("Ağdam"), 0, 0, TEXT("Dağılmış şəhər və geniş düzənlik. Xarabalıqlar yaxşı örtükdür, açıq yerlər isə ölüm zolağı."), EGun::Qurub, 2 },
		{ TEXT("Xocalı"), TEXT("Xocalı"), 0, 0, TEXT("Aeroport yolu və qəsəbə. Zenit kompleksi hava yolunu bağlayıb."), EGun::Seher, 2 },
		{ TEXT("Suqovuşan"), TEXT("Suqovuşan"), 0, 0, TEXT("Su anbarı və bənd. Bəndi dağıtmadan ələ keçirmək lazımdır."), EGun::Gunduz, 1 },
		{ TEXT("Talış yüksəkliyi"), TEXT("Talış"), 0, 0, TEXT("Dağətəyi kənd, üstündə səngərlər. Aşağıdan yuxarı hücum."), EGun::Qurub, 1 },
		{ TEXT("Kəlbəcər"), TEXT("Kəlbəcər"), 0, 0, TEXT("Yüksək dağlıq. Yol birdir, ona görə desant həlledicidir."), EGun::Seher, 2 },
		{ TEXT("Mincivan"), TEXT("Mincivan"), 0, 0, TEXT("Araz sahilində dəmir yolu stansiyası. Açıq düz, sürətli zirehli hücum."), EGun::Gunduz, 0 },
	};
	return L;
}
bool Gorunur(const FVector2D &A, double Ha, const FVector2D &B, double Hb) {
	if (!T().Gorunur(A, Ha, B, Hb, 18)) return false;
	double Ms = 0; // meşədən 60 m-dən çox görünmür
	const double M = FVector2D::Distance(A, B);
	const int32 N = FMath::Clamp(int32(M / 30), 1, 60);
	for (int32 I = 1; I < N; I++) Ms += FMath::Clamp(T().Mese(FMath::Lerp(A.X, B.X, double(I) / N), FMath::Lerp(A.Y, B.Y, double(I) / N)) - .3, 0.0, 1.0) * M / N;
	return Ms < 45 + Ha * 6;
}

// ---------- kəşfiyyat: düşmənin yerləşməsi ----------
void Kesfiyyat(FEmr &E) {
	FRandomStream Rs(int32(E.H.X * 13 + E.H.Y * 7) ^ (E.Guc * 9176));
	const TArray<FBinaX> Bn = Evler(E.H, 900);
	auto Bosdur = [&](const FVector2D &P, double M) {
		for (const FBinaX &B : Bn)
			if (BinaMes(B, P) < M) return false;
		return true;
	};
	// hədəfin özü: evlərin arasında açıq, çox maili olmayan yer
	{
		FVector2D En = E.H;
		double Ex = -1e9;
		for (int32 I = 0; I < 260; I++) {
			const FVector2D P = E.H + Vek(Rs.FRand() * 360) * (I ? Rs.FRand() * 190 : 0);
			if (Suda(P, 8) || !Bosdur(P, 4)) continue;
			double X = -MeylDr(P) * .5 - FVector2D::Distance(P, E.H) * .012 - T().Mese(P.X, P.Y) * 3;
			int32 Y = 0;
			for (const FBinaX &B : Bn) Y += FVector2D::Distance(FVector2D(B.P), P) < 70;
			X += FMath::Min(Y, 8) * .5;
			if (X > Ex) Ex = X, En = P;
		}
		E.H = En;
	}
	// hücum tərəfi: 500 m-dən düşmənə az görünən, hamar, quru yer
	double Ex = -1e9;
	for (int32 I = 0; I < 24; I++) {
		const double B = I * 15;
		const FVector2D P = E.H + Vek(B) * 500;
		if (Suda(P)) continue;
		double X = -FMath::Max(MeylDr(P, 25) - 12, 0.0) * .25;
		int32 Gr = 0;
		for (int32 K = 0; K < 12; K++) Gr += Gorunur(E.H + Vek(K * 30) * 40, 2.5, P + Vek(K * 67) * 45, 1.6);
		X -= Gr * .5;
		const double Dh = T().Xam(P.X, P.Y) - T().Xam(E.H.X, E.H.Y); // aşağıdan hücum çətindir
		X += FMath::Clamp(Dh / 40, -2.5, 1.0);
		T().Yollar_(FBox2D(P - FVector2D(150, 150), P + FVector2D(150, 150)), [&](int32 Y, int32) { if (T().Yol[Y].Nov < 3) X += .15; });
		X += Rs.FRand() * .6;
		if (X > Ex) Ex = X, E.Yon = B;
	}
	E.Mk = E.H + Vek(E.Yon) * 190;
	E.Dus.Reset();
	// atəş mövqeləri
	TArray<FVector2D> Nm; // hücum tərəfindəki yoxlama nöqtələri
	for (int32 I = 0; I < 26; I++) Nm.Add(E.H + Vek(E.Yon + Rs.FRandRange(-75, 75)) * Rs.FRandRange(150, 480));
	struct FNm { FVector2D P; double Gr, Or, Md, Dh; };
	TArray<FNm> Nz;
	Nz.SetNum(420);
	for (FNm &X : Nz) {
		const double M = 18 + 300 * FMath::Square(Rs.FRand());
		X.P = E.H + Vek(Rs.FRand() < .72 ? E.Yon + Rs.FRandRange(-100, 100) : Rs.FRand() * 360) * M;
	}
	ParallelFor(Nz.Num(), [&](int32 I) {
		FNm &X = Nz[I];
		X.Gr = -1;
		if (Suda(X.P, 5) || MeylDr(X.P) > 32 || !Bosdur(X.P, 1.2)) return;
		int32 G = 0;
		for (const FVector2D &N : Nm) G += FVector2D::Distance(N, X.P) < 420 && Gorunur(X.P, 1.5, N, 1.4);
		X.Gr = double(G) / Nm.Num();
		X.Or = T().Mese(X.P.X, X.P.Y) * .5;
		for (const FBinaX &B : Bn)
			if (const double M = BinaMes(B, X.P); M < 6) X.Or = FMath::Max(X.Or, .8 - M * .05);
		X.Dh = T().Xam(X.P.X, X.P.Y) - T().Xam(E.H.X, E.H.Y);
		X.Md = FVector2D::Distance(X.P, E.H);
	});
	TArray<FVector2D> Tutulan;
	auto Sec = [&](double Kg, double Ko, double Kh, double Mn, double Mx, double Ara, FVector2D &Cix) {
		const FNm *En = nullptr;
		double Ex2 = -1e9;
		for (const FNm &X : Nz) {
			if (X.Gr < 0 || X.Md < Mn || X.Md > Mx) continue;
			bool b = true;
			for (const FVector2D &Q : Tutulan) b &= FVector2D::Distance(Q, X.P) > Ara;
			if (!b) continue;
			const double S = Kg * X.Gr + Ko * X.Or + Kh * FMath::Clamp(X.Dh / 30, -1.0, 1.5) + Rs.FRand() * .25;
			if (S > Ex2) Ex2 = S, En = &X;
		}
		if (!En) return false;
		Cix = En->P;
		Tutulan.Add(Cix);
		return true;
	};
	auto Bax = [&](const FVector2D &P) { return Bucaq(E.H + Vek(E.Yon) * 500 - P) + Rs.FRandRange(-20, 20); };
	auto Qoy = [&](EDusmen N, const FVector2D &P, int32 Say, double Gizli) -> FDusmenQ & {
		FDusmenQ &D = E.Dus.AddDefaulted_GetRef();
		D.Nov = N, D.P = P, D.Say = Say, D.Yaw = Bax(P), D.bBelli = Rs.FRand() > Gizli;
		return D;
	};
	const int32 G = E.Guc;
	FVector2D P;
	for (int32 I = 0; I < 2 + G; I++)
		if (Sec(1.5, .6, .5, 15, 230, 55, P)) Qoy(EDusmen::PULEMYOT, P, 2, .25);
	for (int32 I = 0; I < 3 + G; I++)
		if (Sec(.8, 1.1, .2, 10, 300, 42, P)) {
			FDusmenQ &D = Qoy(EDusmen::PIYADA, P, 3 + (I + G) % 2, .3);
			if (I % 2 == 0) // növbə gəzir
				for (int32 K = 0; K < 3; K++) {
					const FVector2D Q = P + Vek(Rs.FRand() * 360) * Rs.FRandRange(14, 34);
					if (!Suda(Q, 4) && Bosdur(Q, 1.5) && MeylDr(Q) < 28) D.Marsrut.Add(Q);
				}
		}
	for (int32 I = 0; I < 1 + G; I++)
		if (Sec(.7, 1.0, .1, 30, 260, 50, P)) Qoy(EDusmen::RPG, P, 1, .5);
	if (Sec(1.4, .5, 1.4, 40, 300, 50, P)) Qoy(EDusmen::SNAYPER, P, 1, .6);
	// texnika: yaxınlıqda yol, hamar yer
	auto TexYer = [&](double Mn, double Mx, double B0, double Yay, FVector2D &Cix) {
		double Ex3 = -1e9;
		for (int32 I = 0; I < 160; I++) {
			const FVector2D Q = E.H + Vek(B0 + Rs.FRandRange(-Yay, Yay)) * Rs.FRandRange(Mn, Mx);
			FNoqte N;
			T().Yer(Q.X, Q.Y, 2, &N);
			if (N.Su < 8 || N.bEnli || MeylDr(Q) > 13 || T().Mese(Q.X, Q.Y) > .35) continue;
			bool b = true;
			for (const FVector2D &O : Tutulan) b &= FVector2D::Distance(O, Q) > 30;
			for (const FBinaX &X : Evler(Q, 14)) b &= BinaMes(X, Q) > 6;
			if (!b) continue;
			const double S = -MeylDr(Q) * .1 - FMath::Min(N.Yol, 200.0) * .006 + Rs.FRand();
			if (S > Ex3) Ex3 = S, Cix = Q;
		}
		if (Ex3 < -1e8) return false;
		Tutulan.Add(Cix);
		return true;
	};
	for (int32 I = 0; I < (G == 0 ? 0 : G); I++)
		if (TexYer(70, 330, E.Yon, 85, P)) Qoy(EDusmen::TANK, P, 1, .2);
	for (int32 I = 0; I < 1 + (G > 1); I++)
		if (TexYer(50, 300, E.Yon, 120, P)) Qoy(EDusmen::PDM, P, 1, .2);
	if (G > 0)
		for (int32 I = 0; I < G; I++)
			if (TexYer(I && G > 1 ? 1100 : 750, I && G > 1 ? 1900 : 1500, E.Yon + 180, 65, P)) Qoy(I && G > 1 ? EDusmen::RSZO : EDusmen::TOP, P, 1, .3); // güclü düşməndə reaktiv qurğu da var
	if (G > 0 && TexYer(600, 1300, E.Yon + 180, 80, P)) Qoy(EDusmen::OSA, P, 1, .35);
}

// ---------- yol ----------
TArray<FVector2D> YolTap(const FEmr &E, const FVector2D &A, const FVector2D &B, bool bM) {
	const double C = 10;
	FBox2D Q(ForceInit);
	Q += A;
	Q += B;
	Q = Q.ExpandBy(FMath::Clamp(FVector2D::Distance(A, B) * .35, 160.0, 700.0));
	const int32 Nx = FMath::Min(int32(Q.GetSize().X / C) + 1, 420), Nz = FMath::Min(int32(Q.GetSize().Y / C) + 1, 420);
	TArray<float> Qm; // xananın qiyməti (1 m üçün), mənfi: keçilməz
	Qm.SetNumUninitialized(Nx * Nz);
	TArray<uint8> Bina;
	Bina.SetNumZeroed(Nx * Nz);
	ADunya::Evler_(Q, [&](const FBinaX &X) {
		const double R = FMath::Max(X.Uz, X.En) * .75 + 4;
		for (int32 J = FMath::Max(int32((X.P.Y - R - Q.Min.Y) / C), 0); J <= FMath::Min(int32((X.P.Y + R - Q.Min.Y) / C), Nz - 1); J++)
			for (int32 I = FMath::Max(int32((X.P.X - R - Q.Min.X) / C), 0); I <= FMath::Min(int32((X.P.X + R - Q.Min.X) / C), Nx - 1); I++)
				if (BinaMes(X, Q.Min + FVector2D(I, J) * C) < (bM ? 4.2 : 1.0)) Bina[J * Nx + I] = 1;
	});
	TArray<const FDusmenQ *> Gz; // bizi görə biləcək düşmən
	for (const FDusmenQ &D : E.Dus)
		if (D.bBelli && !DusmenT2(D.Nov).bArxa) Gz.Add(&D);
	TArray<float> Gr; // 30 m-lik şəbəkədə görünmə
	const int32 Gx = Nx / 3 + 2, Gz2 = Nz / 3 + 2;
	if (!bM && Gz.Num()) {
		Gr.SetNumZeroed(Gx * Gz2);
		ParallelFor(Gz2, [&](int32 J) {
			for (int32 I = 0; I < Gx; I++) {
				const FVector2D P = Q.Min + FVector2D(I, J) * C * 3;
				float S = 0;
				for (const FDusmenQ *D : Gz)
					if (const double M = FVector2D::Distance(D->P, P); M < 480 && Gorunur(D->P, 1.6, P, 1.2)) S += float(1.4 - M / 480);
				Gr[J * Gx + I] = S;
			}
		});
	}
	ParallelFor(Nz, [&](int32 J) {
		for (int32 I = 0; I < Nx; I++) {
			const FVector2D P = Q.Min + FVector2D(I, J) * C;
			float &X = Qm[J * Nx + I];
			FNoqte N;
			T().Yer(P.X, P.Y, 8, &N);
			const double My = MeylDr(P, 7);
			if (Bina[J * Nx + I] || ((N.bEnli || (N.Su < 0 && bM && N.SuY - N.Y > .9)) && N.Yol > .5) || My > (bM ? 31 : 44)) {
				X = -1;
				continue;
			}
			const double Ms = T().Mese(P.X, P.Y);
			double K = 1 + FMath::Square(My / (bM ? 13 : 22)) * (bM ? 2 : 1.3);
			if (bM) K += Ms * 2.2 + (N.Yol > 1 ? .9 : 0) + (N.Su < 2 && N.Yol > .5 ? 3 : 0);
			else K += N.Su < 1 && N.Yol > .5 ? 2 : 0, K += 2.2 * Gr.Num() * 0;
			if (Gr.Num()) K += 2.6 * Gr[FMath::Min(J / 3, Gz2 - 1) * Gx + FMath::Min(I / 3, Gx - 1)];
			X = float(K);
		}
	});
	auto Xn = [&](const FVector2D &P) { return FIntPoint(FMath::Clamp(FMath::RoundToInt32((P.X - Q.Min.X) / C), 0, Nx - 1), FMath::Clamp(FMath::RoundToInt32((P.Y - Q.Min.Y) / C), 0, Nz - 1)); };
	auto Boslug = [&](FIntPoint P) { // bağlı xanadırsa yaxındakı açıq
		for (int32 R = 0; R < 9; R++)
			for (int32 J = -R; J <= R; J++)
				for (int32 I = -R; I <= R; I++)
					if (FMath::Max(FMath::Abs(I), FMath::Abs(J)) == R && P.X + I >= 0 && P.Y + J >= 0 && P.X + I < Nx && P.Y + J < Nz && Qm[(P.Y + J) * Nx + P.X + I] > 0) return FIntPoint(P.X + I, P.Y + J);
		return FIntPoint(-1, -1);
	};
	const FIntPoint S = Boslug(Xn(A)), F = Boslug(Xn(B));
	if (S.X < 0 || F.X < 0) return {};
	TArray<float> Gm;
	TArray<int32> Gl;
	Gm.Init(1e18f, Nx * Nz);
	Gl.Init(-1, Nx * Nz);
	struct FNq { float F; int32 I; bool operator<(const FNq &O) const { return F < O.F; } };
	TArray<FNq> H;
	const int32 Si = S.Y * Nx + S.X, Fi = F.Y * Nx + F.X;
	Gm[Si] = 0;
	H.HeapPush({ 0, Si });
	while (H.Num()) {
		FNq X;
		H.HeapPop(X, EAllowShrinking::No);
		if (X.I == Fi) break;
		const int32 Xi = X.I % Nx, Xj = X.I / Nx;
		if (X.F > Gm[X.I] + FMath::Sqrt(float(FMath::Square(Xi - F.X) + FMath::Square(Xj - F.Y))) * C + .5f) continue;
		for (int32 J = -1; J <= 1; J++)
			for (int32 I = -1; I <= 1; I++) {
				const int32 Yi = Xi + I, Yj = Xj + J, Y = Yj * Nx + Yi;
				if ((!I && !J) || Yi < 0 || Yj < 0 || Yi >= Nx || Yj >= Nz || Qm[Y] < 0) continue;
				if (I && J && (Qm[Xj * Nx + Yi] < 0 || Qm[Yj * Nx + Xi] < 0)) continue;
				const float G = Gm[X.I] + float((I && J ? 1.4142 : 1) * C) * (Qm[X.I] + Qm[Y]) * .5f;
				if (G >= Gm[Y]) continue;
				Gm[Y] = G;
				Gl[Y] = X.I;
				H.HeapPush({ G + FMath::Sqrt(float(FMath::Square(Yi - F.X) + FMath::Square(Yj - F.Y))) * float(C), Y });
			}
	}
	if (Gl[Fi] < 0 && Fi != Si) return {};
	TArray<FIntPoint> L;
	for (int32 I = Fi; I >= 0; I = Gl[I]) L.Add(FIntPoint(I % Nx, I / Nx));
	Algo::Reverse(L);
	// düzləşdirmə: düz xətt baha deyilsə aralıq nöqtələr atılır
	auto Duz = [&](const FIntPoint &P0, const FIntPoint &P1, double Hd) {
		const double M = FVector2D(P1 - P0).Size();
		double Cem = 0;
		for (double U = 0; U <= M; U += .5) {
			const FVector2D P = FMath::Lerp(FVector2D(P0), FVector2D(P1), U / FMath::Max(M, .01));
			const float K = Qm[FMath::RoundToInt32(P.Y) * Nx + FMath::RoundToInt32(P.X)];
			if (K < 0) return false;
			Cem += K * .5 * C;
		}
		return Cem < Hd * 1.06 + 2;
	};
	TArray<FVector2D> Cx;
	Cx.Add(A);
	int32 I = 0;
	while (I < L.Num() - 1) {
		int32 J = FMath::Min(I + 9, L.Num() - 1);
		for (; J > I + 1; J--)
			if (Duz(L[I], L[J], Gm[L[J].Y * Nx + L[J].X] - Gm[L[I].Y * Nx + L[I].X])) break;
		Cx.Add(Q.Min + FVector2D(L[J]) * C);
		I = J;
	}
	if (FVector2D::Distance(Cx.Last(), B) < C * 1.5) Cx.Last() = B;
	return Cx;
}
void YolYenile(const FEmr &E, FQuvve &Q) {
	Q.Yol.Reset();
	if (QuvveT(Q.Nov).bHava || Q.Noqte.Num() < 2) return;
	const bool bM = Q.Nov == EQuvve::TANK || Q.Nov == EQuvve::PDM;
	Q.Yol.Add(Q.Noqte[0]);
	for (int32 I = 1; I < Q.Noqte.Num(); I++) {
		TArray<FVector2D> L = YolTap(E, Q.Noqte[I - 1], Q.Noqte[I], bM);
		if (!L.Num()) {
			Q.Yol.Reset();
			return;
		}
		for (int32 K = 1; K < L.Num(); K++) Q.Yol.Add(L[K]);
	}
}

// ---------- eniş yeri, yoxlama ----------
bool EnisOlar(const FVector2D &P, FString *Niye) {
	auto Yox = [&](const TCHAR *S) {
		if (Niye) *Niye = S;
		return false;
	};
	if (Suda(P, 9)) return Yox(TEXT("çay yatağıdır"));
	if (MeylDr(P, 10) > 11) return Yox(TEXT("yer çox mailidir"));
	if (T().Mese(P.X, P.Y) > .45) return Yox(TEXT("meşədir"));
	for (const FBinaX &B : Evler(P, 45))
		if (BinaMes(B, P) < 17) return Yox(TEXT("binaya yaxındır"));
	return true;
}
FVector2D EnisYeri(const FVector2D &P, double R) {
	FVector2D En = P;
	double Ex = EnisOlar(P) ? 0 : 1e9;
	for (double M = 10; M <= R; M += 10)
		for (int32 I = 0; I < 16; I++) {
			const FVector2D Q = P + Vek(I * 22.5 + M) * M;
			const double X = M + MeylDr(Q, 10) * 4;
			if (X < Ex && EnisOlar(Q)) Ex = X, En = Q;
		}
	return En;
}
FVector2D MovqeTap(const FEmr &E, const FVector2D &Mk, double R0, double R1, double Yn, int32 Silah, int32 Toxum, double Yay, const TArray<FVector2D> &Tut) {
	FRandomStream Rs(int32(Mk.X * 7 + Mk.Y * 13) + Toxum * 977);
	FVector2D En = Mk + Vek(Yn) * (R0 + R1) * .5;
	double Ex = -1e9;
	for (int32 I = 0; I < 420; I++) {
		const FVector2D Q = Mk + Vek(Yn + Rs.FRandRange(-Yay, Yay)) * Rs.FRandRange(R0, R1);
		double S = Rs.FRand() * .5;
		for (const FVector2D &O : Tut) S -= FVector2D::Distance(O, Q) < 110 ? 12 : 0; // başqa batareyanın yeridir
		for (int32 L = 0; L < 5; L++) { // mövqenin eni boyunca düz olsun
			const FVector2D P = Q + Vek(E.Yon + 90) * ((L - 2) * (Silah > 1 ? 14 : 6));
			FNoqte N;
			T().Yer(P.X, P.Y, 2, &N);
			S -= FMath::Max(MeylDr(P) - 2, 0.0) * .35 + T().Mese(P.X, P.Y) * 1.5 + (N.Su < 10 || N.bEnli ? 20 : 0) + (N.Yol < 3 ? 1 : 0);
			if (S < Ex) break;
			for (const FBinaX &X : Evler(P, 16)) S -= BinaMes(X, P) < 7 ? 20 : 0;
		}
		if (S > Ex && Gorunur(E.H, 2, Q, 2)) S -= 2; // düşməndən gizli
		if (S > Ex) Ex = S, En = Q;
	}
	return En;
}
FVector2D BatareyaYeri(const FEmr &E, bool bR) { return MovqeTap(E, E.H, bR ? 1900 : 1500, bR ? 3000 : 2600, E.Yon + (bR ? 16 : -10), 3, bR ? 2 : 1, 26); }
void Movqeler(FEmr &E) {
	constexpr int32 N = int32(ETop::SAY);
	E.Mov.SetNumZeroed(N * 2);
	// əsas mövqelər bir-birindən aralı olsun deyə ardıcıl, ehtiyatlar paralel axtarılır
	TArray<FVector2D> Tut;
	for (int32 I = 0; I < N; I++) {
		const FTopNov &T = TopNov(ETop(I));
		Tut.Add(E.Mov[I * 2] = MovqeTap(E, E.H, T.Uz0, T.Uz1, E.Yon + T.Sap, T.Silah, 3 + I, 13, Tut));
	}
	ParallelFor(N, [&](int32 I) { E.Mov[I * 2 + 1] = MovqeTap(E, E.Mov[I * 2], 190, 400, E.Yon, TopNov(ETop(I)).Silah, 30 + I, 110, Tut); });
}
FString Yoxla(const FEmr &E, const FQuvve &Q) {
	const FString Ad = QuvveT(Q.Nov).Ad;
	if (!Q.Noqte.Num()) return Ad + TEXT(": yeri göstərilməyib");
	if (QuvveT(Q.Nov).bHava) return FString();
	const FVector2D Bs = Q.Noqte[0];
	if (Q.Nov == EQuvve::DESTE || Q.Nov == EQuvve::MANQA) {
		if (FMath::Max(FMath::Abs(Bs.X - E.Mk.X), FMath::Abs(Bs.Y - E.Mk.Y)) > SAHE) return Ad + TEXT(": döyüş sahəsindən kənardır");
		for (const FDusmenQ &D : E.Dus)
			if (D.bBelli && FVector2D::Distance(D.P, Bs) < (Q.Daxil == EDaxil::PIYADA ? 120 : 90)) return Ad + TEXT(": düşmənin lap yanındadır");
		FString N;
		if (Q.Daxil == EDaxil::HELI && !EnisOlar(Bs, &N)) return Ad + TEXT(": helikopter enə bilməz, ") + N;
		if (Suda(Bs)) return Ad + TEXT(": çayın içindədir");
	}
	if (Q.Nov != EQuvve::DESTE && Q.Noqte.Num() > 1 && !Q.Yol.Num()) return Ad + TEXT(": bu yerə yol yoxdur");
	return FString();
}

// ---------- hazır plan ----------
/// Planın dəyişən tərəfləri: qərargah bir neçəsini simulyasiyada yoxlayıb ən yaxşısını təklif edir
struct FVariant {
	double Deste = 0, Manqa = 55; ///< hücum istiqamətindən sapma (dərəcə)
	double TexT = 25;             ///< texnikanın başlama vaxtı (s)
	double TexUz = 190;           ///< texnikanın dayaq mövqeyi: hədəfdən məsafə (m)
};
static void Plan(FEmr &E, const FVariant &Vr) {
	E.Biz.Reset();
	auto Elave = [&](EQuvve N, std::initializer_list<FVector2D> L, double T0 = 0, EDaxil D = EDaxil::PIYADA) {
		FQuvve &Q = E.Biz.AddDefaulted_GetRef();
		Q.Nov = N, Q.Noqte = L, Q.T0 = T0, Q.Daxil = D;
		YolYenile(E, Q);
		return E.Biz.Num() - 1;
	};
	// dəstənin başlanğıcı: düşmənin görmədiyi, sahənin içində
	auto BasYeri = [&](double B0, double Yay, double Mn, double Mx) {
		FVector2D En = E.H + Vek(E.Yon) * 480;
		double Ex = -1e9;
		for (int32 I = 0; I < 130; I++) {
			const double U = (I % 10) / 9.0 * 2 - 1, M = FMath::Lerp(Mn, Mx, (I / 10) / 12.0);
			const FVector2D P = E.H + Vek(B0 + U * Yay) * M;
			if (FMath::Max(FMath::Abs(P.X - E.Mk.X), FMath::Abs(P.Y - E.Mk.Y)) > SAHE - 30 || Suda(P, 6) || MeylDr(P) > 24) continue;
			bool b = true;
			for (const FBinaX &X : Evler(P, 8)) b &= BinaMes(X, P) > 3;
			if (!b) continue;
			double X = -FMath::Abs(U) * .8 - MeylDr(P) * .03;
			for (const FDusmenQ &D : E.Dus)
				if (!DusmenT2(D.Nov).bArxa) { // tank və PDM uzaqdan vurur, tapılmayan mövqe də güllə atır
					const double Mf = FVector2D::Distance(D.P, P), Ag = (D.Nov >= EDusmen::TANK ? 3.2 : Mf < 620 ? 1.5 - Mf / 900 : .2) * (D.bBelli ? 1 : .6);
					if (Gorunur(D.P, D.Nov >= EDusmen::TANK ? 2.4 : 1.6, P, 1.5)) X -= Ag;
					X -= FMath::Max(260 - Mf, 0.0) * .02;
				}
			if (X > Ex) Ex = X, En = P;
		}
		return En;
	};
	const FVector2D Bs = BasYeri(E.Yon + Vr.Deste, 30, 340, 720);
	Elave(EQuvve::DESTE, { Bs, E.H });
	// texnika yoldan gəlir
	auto TexBas = [&](double Sap) {
		FVector2D En = E.H + Vek(E.Yon + Sap) * 1300;
		double Ex = 1e9;
		T().Yollar_(FBox2D(E.H - FVector2D(1900, 1900), E.H + FVector2D(1900, 1900)), [&](int32 Y, int32 I) {
			if (T().Yol[Y].Nov > 3) return;
			const FVector2D P(T().Nq[I].X, T().Nq[I].Y), D = P - E.H;
			const double M = D.Size();
			if (M < 850 || M > 1800) return;
			const double X = FMath::Abs(FMath::FindDeltaAngleDegrees(Bucaq(D), E.Yon + Sap)) * 8 + FMath::Abs(M - 1200) * .3 + T().Yol[Y].Nov * 40;
			if (X < Ex && MeylDr(P) < 14) Ex = X, En = P;
		});
		return En;
	};
	// dayaq mövqeyi: hədəfi 250-400 m-dən görən, maşının çıxa bildiyi yer
	auto TexSon = [&](double Sap) {
		FVector2D En = E.H + Vek(E.Yon + Sap) * 110;
		double Ex = -1e9;
		for (int32 I = 0; I < 120; I++) {
			const FVector2D P = E.H + Vek(E.Yon + Sap + (I % 12 - 5.5) * 7) * (70 + I / 12 * 32);
			FNoqte N;
			T().Yer(P.X, P.Y, 2, &N);
			if (MeylDr(P) > 16 || N.Su < 5 || T().Mese(P.X, P.Y) > .5) continue;
			bool b = true;
			for (const FBinaX &X : Evler(P, 10)) b &= BinaMes(X, P) > 5;
			if (!b) continue;
			const double X = Gorunur(P, 2.4, E.H, 1.5) * 2 - FMath::Abs(FVector2D::Distance(P, E.H) - Vr.TexUz) * .004 - MeylDr(P) * .05;
			if (X > Ex) Ex = X, En = P;
		}
		return En;
	};
	int32 Xl = E.Xal();
	auto Cat = [&](EQuvve N) { const int32 Q = QuvveT(N).Qiymet; if (Xl < Q) return false; Xl -= Q; return true; };
	// piyada dəstəkdən sonra qalxır: topçu və aviasiya əvvəl işləyir
	TArray<const FDusmenQ *> Top, Zn, Tk, Pl;
	for (const FDusmenQ &D : E.Dus) {
		if (!D.bBelli) continue;
		(D.Nov == EDusmen::TOP || D.Nov == EDusmen::RSZO ? Top : D.Nov == EDusmen::OSA ? Zn : D.Nov == EDusmen::TANK || D.Nov == EDusmen::PDM ? Tk : Pl).Add(&D);
	}
	if (Cat(EQuvve::MANQA)) Elave(EQuvve::MANQA, { BasYeri(E.Yon + Vr.Manqa, 25, 340, 640), E.H }, 10);
	bool bTex = false;
	for (const double Sap : { -14.0, 16.0 }) {
		const FVector2D A = TexBas(Sap), B = TexSon(Sap * 1.4);
		const EQuvve N = Sap < 0 ? EQuvve::TANK : EQuvve::PDM;
		if (Xl < QuvveT(N).Qiymet || !YolTap(E, A, B, true).Num()) continue;
		Cat(N);
		Elave(N, { A, B }, Vr.TexT);
		bTex = true;
	}
	// zenit kompleksi aviasiyadan əvvəl topçu ilə susdurulur
	if (Zn.Num() && Cat(EQuvve::TOPCU)) Elave(EQuvve::TOPCU, { Zn[0]->P }, 0);
	if (Top.Num() + Tk.Num() && Cat(EQuvve::PUA)) Elave(EQuvve::PUA, { Top.Num() ? Top[0]->P : Tk[0]->P }, Zn.Num() ? 40 : 0);
	if (Tk.Num() && Cat(EQuvve::SU25)) Elave(EQuvve::SU25, { Tk[0]->P }, 75);
	if (!bTex && Cat(EQuvve::MI24)) Elave(EQuvve::MI24, { Pl.Num() ? Pl[0]->P : E.H }, 60);
	for (int32 I = 0; I < 2 && I < Pl.Num() && Cat(EQuvve::TOPCU); I++) Elave(EQuvve::TOPCU, { Pl[I]->P }, 25 + I * 20);
	if (bTex && Xl >= 6 && Cat(EQuvve::MI24)) Elave(EQuvve::MI24, { Tk.Num() > 1 ? Tk[1]->P : Pl.Num() ? Pl.Last()->P : E.H }, 95);
	if (Xl >= 2 && Cat(EQuvve::MANQA)) Elave(EQuvve::MANQA, { BasYeri(E.Yon - Vr.Manqa, 25, 340, 640), E.H }, 10);
}
// ---------- sızma ----------
/// Qarnizon hücum gözləmir: növbətçilər və gəzən qarovul var, qurğular kəndin kənarına səpələnib. Yerləri əvvəldən bilinmir
void SizmaQur(FEmr &E) {
	E.bSizma = true;
	FRandomStream Rs(int32(E.H.X * 5 + E.H.Y * 11) ^ (E.Guc * 7919));
	E.Dus.RemoveAll([](const FDusmenQ &D) { return DusmenT2(D.Nov).bArxa || D.Nov == EDusmen::RPG || D.Nov == EDusmen::TANK; });
	const TArray<FBinaX> Bn = Evler(E.H, 620);
	auto Bina = [&](const FVector2D &P) { double M = 1e9; for (const FBinaX &B : Bn) M = FMath::Min(M, BinaMes(B, P)); return M; };
	auto Icinde = [&](const FVector2D &P, double Kn) { return FMath::Max(FMath::Abs(P.X - E.Mk.X), FMath::Abs(P.Y - E.Mk.Y)) < SAHE - Kn; };
	// baxış xəttini evlər də kəsir
	auto Acig = [&](const FVector2D &A, double Ha, const FVector2D &B, double Hb) {
		if (!Gorunur(A, Ha, B, Hb)) return false;
		const double Za = T().Xam(A.X, A.Y) + Ha, Zb = T().Xam(B.X, B.Y) + Hb, M = FVector2D::Distance(A, B);
		const FVector2D Yn = (B - A) / FMath::Max(M, 1.0);
		for (const FBinaX &X : Bn) {
			const FVector2D Mr(X.P);
			const double S = FMath::Clamp(FVector2D::DotProduct(Mr - A, Yn), 0.0, M), R = FMath::Max(X.Uz, X.En) * .75;
			if (FVector2D::Distance(Mr, A + Yn * S) > R) continue;
			const double Hn = T().Xam(Mr.X, Mr.Y) + (X.Nov == 3 ? X.Kat * 3 + 1 : X.Nov == 2 ? 6 : X.Nov == 4 ? 12 : X.Nov == 1 ? 3 : X.Kat * 2.8 + 1.8);
			for (double K = FMath::Max(S - R, 0.0); K <= FMath::Min(S + R, M); K += 1.5)
				if (BinaMes(X, A + Yn * K) < .4 && FMath::Lerp(Za, Zb, K / M) < Hn) return false;
		}
		return true;
	};
	auto Yaxin = [&](const FVector2D &P) { double M = 1e9; for (const FDusmenQ &D : E.Dus) M = FMath::Min(M, FVector2D::Distance(D.P, P)); return M; };
	auto Qoy = [&](EDusmen N, const FVector2D &P, int32 Say, bool b) -> FDusmenQ & {
		FDusmenQ &D = E.Dus.AddDefaulted_GetRef();
		D.Nov = N, D.P = P, D.Say = Say, D.Yaw = Rs.FRand() * 360, D.bBelli = b;
		return D;
	};
	// üç qurğu: düz, yola yaxın yer, bir-birindən aralı
	TArray<FVector2D> Hd;
	TArray<int32> Hi; // qurğuların siyahıdakı yeri (qarovulu ondan sonra gəlir)
	auto QurguYeri = [&](const FVector2D &P) {
		if (!Icinde(P, 60)) return false;
		FNoqte N;
		T().Yer(P.X, P.Y, 2, &N);
		return N.Su >= 8 && !N.bEnli && MeylDr(P) <= 14 && T().Mese(P.X, P.Y) <= .4 && Bina(P) >= 7;
	};
	for (const EDusmen Nv : { EDusmen::OSA, EDusmen::TOP, EDusmen::RSZO }) {
		FVector2D En = E.H + Vek(E.Yon + 120 * Hd.Num()) * 150;
		double Ex = -1e9;
		for (int32 I = 0; I < 420; I++) {
			const FVector2D P = E.H + Vek(Rs.FRand() * 360) * Rs.FRandRange(80, 290);
			if (!QurguYeri(P)) continue;
			FNoqte N;
			T().Yer(P.X, P.Y, 2, &N);
			double S = -MeylDr(P) * .08 - FMath::Min(N.Yol, 200.0) * .004 + Rs.FRand();
			for (const FVector2D &O : Hd) S -= FMath::Max(130 - FVector2D::Distance(O, P), 0.0) * .05;
			S -= FMath::Max(25 - Yaxin(P), 0.0) * .1;
			if (Bina(P) < 30) S += .5; // evin arxası: gizli yaxınlaşmaq olur
			if (S > Ex) Ex = S, En = P;
		}
		Hd.Add(En);
		Hi.Add(E.Dus.Num());
		Qoy(Nv, En, 1, false);
		// qurğunun qarovulu
		FDusmenQ &K = Qoy(EDusmen::PIYADA, En + Vek(Rs.FRand() * 360) * 9, 2, false);
		for (int32 J = 0; J < 3; J++) {
			const FVector2D Q = En + Vek(J * 120 + Rs.FRand() * 60) * Rs.FRandRange(9, 17);
			if (!Suda(Q, 4) && Bina(Q) > 1.5) K.Marsrut.Add(Q);
		}
	}
	// kəndin ətrafını dolanan qarovul cütləri
	for (int32 I = 0; I < 1 + (E.Guc + 1) / 2; I++) {
		const double R = 130 + I * 75, B0 = Rs.FRand() * 360;
		TArray<FVector2D> L;
		for (int32 J = 0; J < 5; J++) {
			const FVector2D Q = E.H + Vek(B0 + J * 38) * (R + Rs.FRandRange(-20, 20));
			if (!Suda(Q, 5) && Bina(Q) > 2 && MeylDr(Q) < 26) L.Add(Q);
		}
		if (L.Num() < 2) continue;
		for (int32 J = L.Num() - 2; J > 0; J--) L.Add(FVector2D(L[J])); // geri də həmin yolla
		FDusmenQ &K = Qoy(EDusmen::PIYADA, L[0], 2, I == 0);
		K.Marsrut = L;
	}
	// qərargah maşını: evin yanında
	{
		double Ex = -1e9;
		E.Qrg = E.H;
		for (int32 I = 0; I < 200; I++) {
			const FVector2D P = E.H + Vek(Rs.FRand() * 360) * Rs.FRandRange(4, 75);
			const double B = Bina(P);
			if (B < 5 || Suda(P, 5) || MeylDr(P) > 15) continue;
			double S = -B * .05 - MeylDr(P) * .1 + Rs.FRand() * .5;
			for (const FVector2D &O : Hd) S -= FMath::Max(40 - FVector2D::Distance(O, P), 0.0) * .2;
			if (S > Ex) Ex = S, E.Qrg = P;
		}
	}
	// müşahidə nöqtəsi: qurğuları və kəndi görən, özü gizli yer
	{
		struct FS { FVector2D P; double S = -1e9; int32 Gr = 0; };
		TArray<FVector2D> My; // qurğu qoyula bilən yerlər: nöqtə onların çoxunu görməlidir
		for (int32 I = 0; I < 1500 && My.Num() < 60; I++)
			if (const FVector2D P = E.H + Vek(Rs.FRand() * 360) * Rs.FRandRange(50, 320); QurguYeri(P)) My.Add(P);
		TArray<FS> L;
		L.SetNum(520);
		for (FS &X : L) X.P = E.H + Vek(E.Yon + Rs.FRandRange(-130, 130)) * Rs.FRandRange(170, 500);
		ParallelFor(L.Num(), [&](int32 I) {
			FS &X = L[I];
			if (!Icinde(X.P, 45) || Suda(X.P, 5) || MeylDr(X.P) > 32 || Bina(X.P) < 3) return;
			double S = 0;
			for (const FVector2D &O : Hd) S += Acig(X.P, 1.1, O, 1.9) ? 3 : 0;
			S += Acig(X.P, 1.1, E.H, 3);
			for (const FVector2D &O : My) X.Gr += FVector2D::Distance(O, X.P) > 130 && Acig(X.P, 1.1, O, 1.6);
			S += FMath::Min(X.Gr, 14) * .45;
			for (const FDusmenQ &D : E.Dus) {
				const double M = FVector2D::Distance(D.P, X.P);
				S -= FMath::Max(130 - M, 0.0) * .05;
				for (const FVector2D &Q : D.Marsrut) S -= FMath::Max(80 - FVector2D::Distance(Q, X.P), 0.0) * .03;
			}
			S += FMath::Clamp((T().Xam(X.P.X, X.P.Y) - T().Xam(E.H.X, E.H.Y)) / 25, -1.0, 1.5) + T().Mese(X.P.X, X.P.Y) * .8 - MeylDr(X.P) * .02;
			X.S = S;
		});
		const FS *En = &L[0];
		for (const FS &X : L)
			if (X.S > En->S) En = &X;
		E.Mus = En->P;
		UE_LOG(LogTaktiki, Display, TEXT("SIZMA: qurğu yeri %d, müşahidə nöqtəsindən görünən %d"), My.Num(), En->Gr);
		// oradan görünməyən qurğu qarovulu ilə birlikdə görünən yerə keçir: müşahidə boşa getməsin
		for (int32 J = 0; J < 3; J++) {
			if (Acig(E.Mus, 1.1, Hd[J], 1.9)) continue;
			FVector2D Ye = Hd[J];
			double Ey = -1e9;
			for (int32 I = 0; I < 900; I++) {
				const FVector2D P = E.H + Vek(Rs.FRand() * 360) * Rs.FRandRange(50, 320);
				const double Mm = FVector2D::Distance(P, E.Mus);
				if (Mm < 130 || Mm > 620 || FVector2D::Distance(P, E.Qrg) < 22) continue;
				double S = Rs.FRand() * .6 - FMath::Abs(Mm - 320) * .002;
				for (int32 K = 0; K < 3; K++) S -= K == J ? 0 : FMath::Max(75 - FVector2D::Distance(Hd[K], P), 0.0) * .06;
				if (S <= Ey || !QurguYeri(P) || !Acig(E.Mus, 1.1, P, 1.6)) continue;
				Ey = S, Ye = P;
			}
			if (Ey < -1e8) continue;
			const FVector2D F = Ye - Hd[J];
			Hd[J] = Ye;
			E.Dus[Hi[J]].P = Ye;
			FDusmenQ &K = E.Dus[Hi[J] + 1];
			K.P += F;
			for (FVector2D &X : K.Marsrut) X += F;
			K.Marsrut.RemoveAll([&](const FVector2D &X) { return Suda(X, 4) || Bina(X) <= 1.5; });
		}
	}
	const double Bm = Bucaq(E.Mus - E.H);
	// başlanğıc: müşahidə nöqtəsinin arxasında, kənddən görünməyən yer
	FVector2D Bs = E.H + Vek(Bm) * 560;
	double Ex = -1e9;
	for (int32 I = 0; I < 400; I++) {
		const FVector2D P = E.H + Vek(Bm + Rs.FRandRange(-45, 45)) * Rs.FRandRange(360, 720);
		const double Mm = FVector2D::Distance(P, E.Mus);
		if (!Icinde(P, 25) || Suda(P, 6) || MeylDr(P) > 24 || Bina(P) < 3 || Mm < 110 || Yaxin(P) < 190) continue;
		double S = -FMath::Abs(Mm - 230) * .006 - MeylDr(P) * .02 + T().Mese(P.X, P.Y) * .5;
		int32 G = 0;
		for (const FDusmenQ &D : E.Dus) G += Gorunur(D.P, 1.6, P, 1.5);
		S -= G * .5;
		if (S > Ex) Ex = S, Bs = P;
	}
	// çıxış: başqa istiqamətdə, helikopter enə bilən yer
	E.Cix = FVector2D::ZeroVector;
	Ex = -1e9;
	for (int32 I = 0; I < 700; I++) {
		const FVector2D P = E.H + Vek(E.Yon + Rs.FRandRange(-120, 120)) * Rs.FRandRange(300, 720);
		if (!Icinde(P, 35) || FVector2D::Distance(P, Bs) < 160 || Yaxin(P) < 170) continue;
		double S = -FMath::Abs(FVector2D::Distance(P, E.H) - 420) * .004 + Rs.FRand() * .4;
		if (S <= Ex - 2 || !EnisOlar(P)) continue;
		int32 G = 0;
		for (const FDusmenQ &D : E.Dus) G += Gorunur(D.P, 1.6, P, 2);
		S -= G * .25;
		if (S > Ex) Ex = S, E.Cix = P;
	}
	if (Ex < -1e8) E.Cix = EnisYeri(Bs, 220);
	E.Biz.Reset();
	FQuvve &Q = E.Biz.AddDefaulted_GetRef();
	Q.Nov = EQuvve::DESTE, Q.Noqte = { Bs, E.Mus, E.Cix }, Q.Daxil = EDaxil::PIYADA;
	YolYenile(E, Q);
	UE_LOG(LogTaktiki, Display, TEXT("SIZMA: başlanğıc %.0f m, müşahidə %.0f m, çıxış %.0f m, düşmən mövqeyi %d, görünən qurğu %d%d%d, risk %.2f"), FVector2D::Distance(Bs, E.H), FVector2D::Distance(E.Mus, E.H), FVector2D::Distance(E.Cix, E.H), E.Dus.Num(), Acig(E.Mus, 1.1, Hd[0], 1.9), Acig(E.Mus, 1.1, Hd[1], 1.9), Acig(E.Mus, 1.1, Hd[2], 1.9), SizmaRisk(E));
}
double SizmaRisk(const FEmr &E, double *Aciq) {
	const FQuvve *Q = E.Deste();
	double Cm = 0, Ac = 0;
	if (Q && Q->Yol.Num() > 1) {
		const double Gr = E.Gun == EGun::Gece ? 75 : E.Gun == EGun::Yagis ? 170 : 260; // əyilib gedən adamın seçildiyi məsafə
		for (int32 I = 1; I < Q->Yol.Num(); I++) {
			const FVector2D A = Q->Yol[I - 1], B = Q->Yol[I];
			const double M = FVector2D::Distance(A, B);
			const int32 N = FMath::Max(int32(M / 12), 1);
			for (int32 K = 0; K < N; K++) {
				const FVector2D P = FMath::Lerp(A, B, (K + .5) / N);
				double S = 0;
				for (const FDusmenQ &D : E.Dus) {
					const double R = FVector2D::Distance(D.P, P);
					if (!D.bBelli || R > Gr || !Gorunur(D.P, 1.6, P, 1.1)) continue;
					S += FMath::Square(1 - R / Gr) * (D.Nov == EDusmen::SNAYPER ? 1.8 : 1);
				}
				Cm += S * M / N, Ac += S > .02 ? M / N : 0;
			}
		}
	}
	if (Aciq) *Aciq = Ac;
	return 1 - FMath::Exp(-Cm / 55);
}
void HazirPlan(FEmr &E) {
	if (E.bSizma) { // sızmanın planı düşmənin yerləşməsi ilə birlikdə qurulur
		const TArray<FQuvve> Kn = E.Biz;
		if (FQuvve *Q = E.Deste(); Q && Q->Noqte.Num()) {
			const FVector2D Bs = Q->Noqte[0];
			Q->Noqte = { Bs, E.Mus, E.Cix };
			YolYenile(E, *Q);
		}
		return;
	}
	FVariant En;
	double Ex = -1;
	FEmr Yx = E;
	double Cm = 1;
	for (const FDusmenQ &D : E.Dus) Cm += D.Say;
	auto Sina = [&](const FVariant &V) {
		FEmr X = E;
		Plan(X, V);
		const FNetice N = Simulyasiya(X, 72);
		const double S = N.Ehtimal + .25 * N.DusmenItki / Cm - .012 * N.Itki - .02 * N.ItkiTex; // uğur sıfıra yaxındırsa da fərq görünsün
		if (S > Ex) Ex = S, En = V, Yx = MoveTemp(X);
	};
	for (const double Ds : { 0.0, -38.0, 38.0 })
		for (const double Mq : { 55.0, -55.0 }) Sina({ Ds, Mq });
	for (const double T0 : { 80.0, 150.0 }) {
		FVariant V = En;
		V.TexT = T0;
		Sina(V);
	}
	for (const double Uz : { 300.0, 420.0 }) {
		FVariant V = En;
		V.TexUz = Uz;
		Sina(V);
	}
	E = MoveTemp(Yx);
}
FEmr Yeni(const FVector2D &H, EGun Gn, int32 Gc, bool bSz) {
	FEmr E;
	E.H = H;
	E.Gun = Gn;
	E.Guc = Gc;
	const FYerAdi *A = T().Yaxin(H, 6000, EYer::Yer);
	static const TCHAR *Is[8] = { TEXT("şərqində"), TEXT("cənub-şərqində"), TEXT("cənubunda"), TEXT("cənub-qərbində"), TEXT("qərbində"), TEXT("şimal-qərbində"), TEXT("şimalında"), TEXT("şimal-şərqində") };
	E.Yer = A ? A->Ad : FString(TEXT("Yüksəklik"));
	if (A && FVector2D::Distance(A->P, H) > 500) E.Yer += FString::Printf(TEXT("dan %.1f km, %s"), FVector2D::Distance(A->P, H) / 1000, Is[FMath::FloorToInt32(FMath::Fmod(Bucaq(H - A->P) + 360 + 22.5, 360.0) / 45) % 8]);
	E.Ad = A ? A->Ad + TEXT(" istiqaməti") : FString(TEXT("Sərbəst əməliyyat"));
	E.Tesvir = TEXT("Xəritədə seçdiyin yer. Düşmən ərazini müdafiə edir: kəşfiyyat gördüklərini işarələyib, hamısı deyil.");
	Kesfiyyat(E);
	if (bSz) SizmaQur(E);
	else HazirPlan(E);
	E.bHazir = true;
	return E;
}
FEmr Yeni(int32 No, bool bSz) {
	const FYer &Y = Kataloq()[FMath::Clamp(No, 0, Kataloq().Num() - 1)];
	const FYerAdi *A = T().Tap(Y.Yer);
	if (!A) UE_LOG(LogTaktiki, Error, TEXT("Əməliyyat: %s adlı yer yoxdur"), Y.Yer);
	FEmr E = Yeni((A ? A->P : FVector2D::ZeroVector) + FVector2D(Y.Dx, Y.Dz), bSz ? EGun::Gece : Y.Gun, Y.Guc, bSz);
	E.No = No;
	E.Ad = Y.Ad;
	E.Yer = Y.Yer;
	E.Tesvir = Y.Tesvir;
	return E;
}

// ---------- oyunun ssenarisi ----------
const FSsenari *Ssenari(const FEmr &E) {
	static FSsenari S;
	static TArray<TUniquePtr<FString>> Yz; // ssenaridəki mətnlər: oyun bitənə qədər yaşayır
	Yz.Reset();
	auto M = [&](const FString &X) { return **Yz.Add_GetRef(MakeUnique<FString>(X)); };
	S = FSsenari();
	S.Kod = M(E.No >= 0 ? (E.bSizma ? FString::Printf(TEXT("qarabag_kesf_%d"), E.No) : FString::Printf(TEXT("qarabag_%d"), E.No)) : FString(E.bSizma ? TEXT("qarabag_kesf_serbest") : TEXT("qarabag_serbest")));
	S.Ad = M(E.Ad);
	S.AltAd = M(E.Yer);
	S.Xerite = TEXT("Qarabag");
	S.Gun = E.Gun;
	static const TCHAR *Vx[] = { TEXT("Gündüz"), TEXT("Səhər"), TEXT("Axşam"), TEXT("Yağış"), TEXT("Gecə") };
	S.Vaxt = Vx[FMath::Clamp(int32(E.Gun), 0, 4)];
	S.Tesvir = M(E.Tesvir);
	S.Plan = TEXT("");
	const FQuvve *D = E.Deste();
	const FVector2D Bs = D && D->Noqte.Num() ? D->Noqte[0] : E.H + Vek(E.Yon) * 450;
	S.Bas = Bs - E.Mk;
	S.BasYaw = gd::GdYaw(Bucaq(E.H - Bs));
	const FVector2D H = E.H - E.Mk;
	if (E.bSizma) {
		S.bSizma = true;
		S.AltAd = M(E.Yer + TEXT(", kəşfiyyat dəstəsi"));
		S.Hedefler.Add({ EHedef::CIX, TEXT("Müşahidə nöqtəsinə gizli çıx"), E.Mus - E.Mk, 20, 1, 0 });
		S.Hedefler.Add({ EHedef::NISANLA, TEXT("Qurğuları tap və nişanla: durbin [5] və ya dron [V]"), H, 20, 3, 1 });
		S.Hedefler.Add({ EHedef::TEXNIKA, TEXT("Qurğuları sıradan çıxar: partlayıcı yük və ya artilleriya"), H, 20, 3, 2 });
		S.Hedefler.Add({ EHedef::SENED, TEXT("Qərargah maşınının yanından sənədləri götür"), E.Qrg - E.Mk, 4, 1, 2 });
		S.Hedefler.Add({ EHedef::CIX, TEXT("Çıxış nöqtəsinə çəkil, helikopter götürəcək"), E.Cix - E.Mk, 17, 1, 3 });
	} else {
		S.Hedefler.Add({ EHedef::TUT, M(FString::Printf(TEXT("%s: düşməni çıxar, yeri tut"), *E.Yer)), H, E.R, 1, 0 });
		S.Hedefler.Add({ EHedef::MUDAFIE, TEXT("Əks-hücumu dəf et"), H, E.R, E.Guc > 0 ? 2 : 1, 1 });
		S.Hedefler.Add({ EHedef::BAYRAQ, TEXT("Bayrağı qaldır"), H, 4, 1, 2 });
	}
	static const TCHAR *Qr[6] = { TEXT("AK-74"), TEXT("AKM"), TEXT("AK-12"), TEXT("AK-74"), TEXT("AKS-74U"), TEXT("AKM") };
	int32 N = 0;
	const TArray<FBinaX> Bn = Evler(E.H, 500);
	for (const FDusmenQ &Q : E.Dus) {
		if (Q.Nov >= EDusmen::TANK) continue; // texnikanı döyüş rəhbəri yerləşdirir
		for (int32 I = 0; I < Q.Say; I++) {
			FDusmenT X;
			FVector2D P = Q.P + (I ? Vek(I * 130 + N * 40) * (2.6 + I * .9) : FVector2D::ZeroVector);
			for (int32 K = 0; K < 8; K++) { // divarın içinə düşməsin
				bool b = true;
				for (const FBinaX &B : Bn) b &= BinaMes(B, P) > .9;
				if (b) break;
				P = Q.P + Vek(K * 45 + I * 20) * (2 + K * .7);
			}
			X.X = P.X - E.Mk.X, X.Z = P.Y - E.Mk.Y;
			X.Yaw = gd::GdYaw(Q.Yaw + I * 25);
			X.Silah = Q.Nov == EDusmen::PULEMYOT && !I ? TEXT("PKM") : Q.Nov == EDusmen::RPG ? TEXT("RPG-7") : Q.Nov == EDusmen::SNAYPER ? TEXT("SVD") : Qr[N % 6];
			X.bSabit = Q.Nov == EDusmen::PULEMYOT || Q.Nov == EDusmen::SNAYPER;
			X.bCihaz = E.Gun == EGun::Gece && N % (E.bSizma ? 8 : 3) == 0;
			X.bFener = E.bSizma && E.Gun == EGun::Gece && !I && Q.Marsrut.Num() > 3; // gəzən qarovul fənərlə
			if (!I || (E.bSizma && Q.Marsrut.Num() > 3)) // cüt birlikdə gəzir
				for (const FVector2D &V : Q.Marsrut) X.Marsrut.Add(V - E.Mk + Vek(N * 97) * (I ? 1.6 : 0));
			S.Dusmenler.Add(X);
			N++;
		}
	}
	if (!E.bSizma) S.Obyektler.Add({ FObyektT::BAYRAQ, H.X, H.Y, 0, 2 });
	FVector2D Sr = E.H;
	for (int32 K = 0; K < 24; K++) { // sursat qutusu: hədəfin yanında açıq yer
		Sr = E.H + Vek(K * 47 + 20) * (7 + K * .6);
		bool b = true;
		for (const FBinaX &B : Bn) b &= BinaMes(B, Sr) > 1.2;
		if (b) break;
	}
	S.Obyektler.Add({ FObyektT::SURSAT, Sr.X - E.Mk.X, Sr.Y - E.Mk.Y, .4, 0 });
	S.Deste = 4;
	S.Qumbara = 4;
	S.Tustu = 3;
	S.Yuk = 2;
	S.Dron = 1;
	S.bSusdurucu = E.Gun == EGun::Gece;
	for (const FQuvve &Q : E.Biz) S.Topcu += Q.Nov == EQuvve::TOPCU;
	// əks-hücum: başlanğıcın əks tərəfindən
	S.Merkez = H;
	for (int32 I = 0; I < (E.Guc > 0 ? 2 : 1); I++) {
		FDalgaT W;
		W.Gecikme = I ? 30 : 45;
		W.Say = 7 + 2 * E.Guc + I * 2;
		W.Raket = 1 + I;
		for (int32 K = 0; K < 60 && W.Giris.Num() < 3; K++) {
			const FVector2D P = E.H + Vek(E.Yon + 180 + (K % 15 - 7) * 12 + I * 8) * (310 - K * 2.2);
			if (FMath::Max(FMath::Abs(P.X - E.Mk.X), FMath::Abs(P.Y - E.Mk.Y)) > SAHE || Suda(P, 5) || MeylDr(P) > 26) continue;
			bool b = true;
			for (const FVector2D &O : W.Giris) b &= FVector2D::Distance(O, P - E.Mk) > 60;
			if (b) W.Giris.Add(P - E.Mk);
		}
		if (!W.Giris.Num()) W.Giris.Add(H + Vek(E.Yon + 180) * 150);
		S.Dalgalar.Add(W);
	}
	S.Elave = FSsenari::ITKISIZ;
	S.ElaveMetn = TEXT("Dəstədə itki olmasın");
	S.Topcu = S.Topcu ? S.Topcu + 1 : 0;
	if (E.bSizma) { // dörd nəfər, səssiz silahlar, çoxlu yük. Artilleriya yalnız dəstə çağıranda atır
		S.Deste = 3, S.Yuk = 5, S.Qumbara = 2, S.Tustu = 4, S.Dron = 2, S.Topcu = 2;
		S.bSusdurucu = true;
		S.Elave = FSsenari::GIZLI;
		S.ElaveMetn = TEXT("Qurğular vurulana qədər ümumi həyəcan qalxmasın");
	}
	Ssenariler::Umumi = &S;
	return &S;
}
} // namespace Emeliyyat
