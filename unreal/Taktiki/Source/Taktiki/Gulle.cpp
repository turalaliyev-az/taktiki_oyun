#include "Gulle.h"

#include "Beden.h"
#include "Canli.h"
#include "Dunya.h"
#include "Effekt.h"
#include "Engine/World.h"
#include "Muhit.h"
#include "Oyuncu.h"
#include "Partlayis.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Ses.h"

namespace {
EMat Mati(const FHitResult &H) {
	const UPhysicalMaterial *P = H.PhysMaterial.Get();
	const int32 S = P ? int32(P->SurfaceType) : 0;
	return S > 0 && S <= int32(EMat::Say) ? EMat(S - 1) : EMat::Torpaq;
}
/// Eyni cismin arxa üzünü geriyə şüa ilə tap (m)
bool Cixis(const FHitResult &H, const FVector &P, const FVector &Yon, double Maks, FVector &C) {
	UPrimitiveComponent *K = H.GetComponent();
	if (!K) return false;
	FHitResult X;
	FCollisionQueryParams Q(NAME_None, true);
	if (!K->LineTraceComponent(X, (P + Yon * Maks) * METR, (P + Yon * .0002) * METR, Q) || X.bStartPenetrating) return false;
	C = X.ImpactPoint / METR;
	return true;
}
} // namespace

void UGulleSistemi::At(const FVector &P, const FVector &V, FName Patron, ACanli *Sahib, bool bIzli, bool bUzaq, const FVector *Nis) {
	const FPatron &D = Balistika::Patron(Patron);
	if (Sahib && Sahib->bOyuncu && !bUzaq) Stat.Atis++;
	FGulle B;
	B.bUzaq = bUzaq;
	B.Ad = Patron;
	B.P = B.Bas = P;
	B.V = V;
	B.D = D;
	B.BC = D.BC * Balistika::BC_SI;
	B.Eyri = D.Eyri;
	B.bIzli = bIzli;
	B.Sahib = Sahib;
	B.Teref = Sahib ? Sahib->Teref : -1;
	if (Nis) B.Nis = *Nis, B.NisK = 1e9;
	if (D.Say <= 1) {
		G.Add(B);
		return;
	}
	const FVector Yn = V.GetSafeNormal(), Sg = FVector::CrossProduct(FVector::UpVector, Yn).GetSafeNormal(), Yx = FVector::CrossProduct(Yn, Sg);
	for (int32 I = 0; I < D.Say; I++) { // qırma: hər dənə ayrıca uçur
		B.V = (Yn + Sg * Qauss(0, D.Yayilma) + Yx * Qauss(0, D.Yayilma)).GetSafeNormal() * V.Size() * Qauss(1, .012);
		B.bIzli = false;
		G.Add(B);
		B.NisK = -1;
	}
}
void UGulleSistemi::Yaz(const FAtisQeyd &X) {
	if (Qeyd.Num() > 400) Qeyd.RemoveAt(0, 200);
	Qeyd.Add(X);
	QeydN++;
	UE_LOG(LogTaktiki, Display, TEXT("ATIŞ %s: nişan %.0f m, fərq %.2f m, uçuş %.2f s, dəydi: %s"), *X.Ad.ToString(), X.M, X.Ferq, X.T, *X.Dey);
}
void UGulleSistemi::Bitdi(const FGulle &B) {
	double Fq = B.NisK; // yerə bir az tez dəyibsə, fərq yer boyunca yox, nişan xəttinə görə ölçülür
	if (Fq >= 0 && FVector::DotProduct(B.Nis - B.P, B.V) > 0 && FVector::Dist(B.P, B.Nis) < FVector::Dist(B.Bas, B.Nis) * .08) Fq = FMath::Min(Fq, FMath::PointDistToLine(B.Nis, B.V, B.P));
	if (B.NisK >= 0) Yaz({ B.Ad, FVector::Dist(B.Bas, B.Nis), Fq, B.Yas, B.Dey.IsEmpty() ? TEXT("heç nə") : B.Dey, B.Dey.StartsWith(TEXT("canlı")) });
}

void UGulleSistemi::AtMermi(const FVector &P, const FVector &V, FName Pt, ACanli *Sahib, int32 Teref, AActor *Atan, bool bIzli, const FVector *Nis) {
	const FPatron &D = Balistika::Patron(Pt);
	FGulle B;
	B.Ad = Pt;
	B.P = B.Bas = P;
	B.V = V;
	B.D = D;
	B.BC = D.BC * Balistika::BC_SI;
	B.Eyri = D.Eyri;
	B.bIzli = bIzli;
	B.Sahib = Sahib;
	B.Teref = Teref;
	B.Atan = Atan;
	B.Tnt = D.Tnt, B.Polad = D.Polad, B.Desme = D.Desme, B.Say = D.Qelpe;
	B.MotorT0 = D.MotorT0, B.MotorT1 = D.MotorT1, B.MotorA = D.MotorA;
	B.bMermi = D.Desme > 0;
	if (Nis) B.Nis = *Nis, B.NisK = 1e9;
	G.Add(B);
}
void UGulleSistemi::Partla(const FGulle &B, const FVector &P) {
	if (B.Tnt > 0) Partlayis::Partlat(GetWorld(), P, B.Tnt, B.Polad, B.Say, B.Sahib.Get());
}

void UGulleSistemi::Qelpe(const FVector &P, const FVector &V, double Kutle, ACanli *Sahib) {
	if (G.Num() > 500) return;
	FGulle B;
	B.bUzaq = GetWorld()->GetNetMode() == NM_Client; // qəlpənin yarası serverdə hesablanır
	B.P = B.Bas = P;
	B.V = V;
	B.D.Kutle = Kutle;
	B.D.Cap = FMath::Pow(Kutle / 7850.0, 1.0 / 3.0) * 1.15;
	B.D.KSert = 1.6;
	B.D.KYumsaq = 1.3;
	B.BC = Kutle / FMath::Square(B.D.Cap);
	B.Eyri = EEyri::Qelpe;
	B.bQelpe = true;
	B.Sahib = Sahib;
	G.Add(B);
}

void UGulleSistemi::Tick(float Dt) {
	const FUzunIs Uz_(TEXT("güllələr"));
	Super::Tick(Dt);
	AEffekt *Fx = AEffekt::Al(this);
	const double SesS = Balistika::SesSureti();
	const FVector Din = Ses::Dinleyici(GetWorld()) / METR;
	const int32 N = FMath::Clamp(FMath::CeilToInt(Dt * 60), 1, 6);
	int32 Iz = 0;
	const ADunya *Dn = ADunya::Al(this);
	const double Alt = Dn ? -2500 : -60;
	for (int32 I = G.Num() - 1; I >= 0; I--) {
		FGulle B = MoveTemp(G[I]);
		const FVector P0 = B.P;
		bool bYasa = true;
		for (int32 K = 0; K < N && bYasa; K++) {
			const double H = double(Dt) / N;
			B.Yas += H;
			if (B.MotorA > 0 && B.Yas >= B.MotorT0 && B.Yas < B.MotorT1) {
				B.V += B.V.GetSafeNormal() * B.MotorA * H;
				if (Fx && (B.IzM += B.V.Size() * H) > 5) B.IzM = 0, Fx->Tustu(B.P - B.V.GetSafeNormal() * 1.2, .55, 2.6, .26);
			}
			const Balistika::FAddim R = Balistika::Addim(B.P, B.V, B.BC, B.Eyri, H);
			const FVector Ev = B.P;
			bYasa = Ucur(B, R.P, R.V);
			if (B.NisK >= 0) B.NisK = FMath::Min(B.NisK, FMath::PointDistToSegment(B.Nis, Ev, B.P));
			if (!bYasa || !Dn || B.bQelpe || FMath::Abs(B.P.X) + FMath::Abs(B.P.Y) < Dn->Doyus * .5) continue;
			if (const double Hy = Dn->Hund(B.P.X, B.P.Y); B.P.Z < Hy && !Dn->Toqqusur(B.P)) { // toqquşma torundan kənarda yer hündürlüklə yoxlanır
				bYasa = false;
				const FVector Py(B.P.X, B.P.Y, Hy);
				if (B.Tnt > 0) Partla(B, Py + FVector(0, 0, .15));
				else if (Fx && FVector::Dist(Py, Din) < 700) Fx->Toz(Py, FVector::UpVector, EMat::Torpaq, B.bMermi ? 4 : 1);
			}
		}
		const double V = B.V.Size();
		if (V > SesS && !B.bQelpe && !(B.Sahib.IsValid() && B.Sahib->bOyuncu && B.Sahib->IsLocallyControlled())) { // yanından keçən səsüstü güllə: şaqqıltı
			const FVector Q = FMath::ClosestPointOnSegment(Din, P0, B.P);
			const double M = FVector::Dist(Q, Din);
			if (M < 14 && Q != P0 && Q != B.P) {
				Ses::Cal(this, TEXT("saqqilti"), Q * METR, 3.0 - M * .5, 7);
				if (M < 3.5) Ses::Cal(this, TEXT("fit"), Q * METR, -4, 4);
				if (ACanli *O = ACanli::Oyuncu(GetWorld())) O->Bastir(1.2 / (1.0 + M));
			}
		}
		// yaxından keçən güllə düşməni basdırır
		if (B.Teref >= 0 && !B.bQelpe && GetWorld()->GetNetMode() != NM_Client)
			for (ACanli *C : ACanli::Hami(GetWorld())) {
				if (C->bOyuncu || C->Teref == B.Teref || !C->Sagdir() || C->bIcerde) continue;
				const FVector M = C->Merkez() / METR, Q = FMath::ClosestPointOnSegment(M, P0, B.P);
				const double D = FVector::Dist(Q, M);
				if (D < 2.6 && Q != P0 && Q != B.P) C->BasdiGulle(.55 / (1.0 + D), B);
			}
		if (B.bIzli && bYasa && B.Yas > .03 && Fx) Fx->Izli(Iz++, P0, B.P, Din);
		if (bYasa && B.bMermi && B.Yas > 30) bYasa = false, Partla(B, B.P);
		if (!bYasa || (!B.bMermi && (B.Yas > 6 || V < 45)) || B.P.Z < Alt) Bitdi(B), G.RemoveAtSwap(I);
		else G[I] = MoveTemp(B);
	}
	if (Fx) Fx->IzliBitir(Iz);
}

bool UGulleSistemi::Ucur(FGulle &B, const FVector &P1, const FVector &V1) {
	UWorld *W = GetWorld();
	AEffekt *Fx = AEffekt::Al(this);
	FVector A = B.P, Yon = (P1 - A).GetSafeNormal();
	double Qaldi = FVector::Dist(A, P1);
	B.V = V1;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(Gulle), true);
	Q.bReturnPhysicalMaterial = true;
	if (B.Sahib.IsValid() && !B.bQelpe) Q.AddIgnoredActor(B.Sahib.Get()); // öz qumbarasının qəlpəsi atana da dəyir
	if (B.Atan.IsValid()) Q.AddIgnoredActor(B.Atan.Get());
	for (int32 K = 0; K < 12; K++) {
		const FVector Son = A + Yon * Qaldi;
		FCollisionQueryParams Qx = Q;
		if (B.Xaric.IsValid()) Qx.AddIgnoredComponent(B.Xaric.Get());
		FHitResult H;
		if (!W->LineTraceSingleByChannel(H, A * METR, Son * METR, KANAL_GULLE, Qx)) {
			B.P = Son;
			B.Xaric = nullptr;
			return true;
		}
		const FVector P = H.ImpactPoint / METR, N = H.ImpactNormal;
		const double V = B.V.Size();
		if (B.bMermi) UE_LOG(LogTaktiki, Verbose, TEXT("MƏRMİ %s: %.1f m uçdu, dəydi %s / %s, hündürlük %.1f"), *B.Ad.ToString(), FVector::Dist(B.Bas, P), *GetNameSafe(H.GetActor()), *GetNameSafe(H.GetComponent()), P.Z);
		Qaldi -= FVector::Dist(A, P);
		if (B.NisK >= 0) {
			B.NisK = FMath::Min(B.NisK, FMath::PointDistToSegment(B.Nis, A, P));
			if (B.Dey.IsEmpty()) B.Dey = FString::Printf(TEXT("%s%s / %s, %.0f m"), Cast<ACanli>(H.GetActor()) ? TEXT("canlı ") : TEXT(""), *GetNameSafe(H.GetActor()), *GetNameSafe(H.GetComponent()), FVector::Dist(B.Bas, P));
		}
		if (ACanli *C = Cast<ACanli>(H.GetActor())) {
			if (B.Tnt > 0) { // mərmi bədəndə partlayır
				Partla(B, P - Yon * .1);
				return false;
			}
			if (!Bedene(B, C, H, C->SumukZonasi(H.BoneName), Yon)) return false;
			A = B.P;
			Qaldi = FMath::Max(Qaldi, .01);
			continue;
		}
		const EMat M = Mati(H);
		const Maneler::FMaterial &Mt = Maneler::M(M);
		if (IHedef *Hd = Cast<IHedef>(H.GetActor())) {
			B.P = P;
			Hd->GulleDeydi(B, B.bMermi ? B.Desme / 1000 : Maneler::Derinlik(B.D, M, V));
		}
		if (B.Tnt > 0) {
			if (Fx && M == EMat::Polad) Fx->Qigilcim(P, N);
			Partla(B, P - Yon * .12);
			return false;
		}
		if (B.bMermi && M == EMat::Polad) { // altkalibrli ox zirehdə qalır
			if (Fx)
				for (int32 I = 0; I < 5; I++) Fx->Qigilcim(P, N);
			Ses::Cal(this, TEXT("metal"), P * METR, 12, 20, .5);
			return false;
		}
		const double Buc = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(FMath::Abs(FVector::DotProduct(Yon, N)), 0.0, 1.0)));
		if (Buc < Mt.Rikoset + Qauss(0, 2)) {
			const FVector Vn = N * FVector::DotProduct(B.V, N), Vt = B.V - Vn;
			B.V = FQuat(N, Qauss(0, .05)).RotateVector(Vt * Ixtiyari(.72, .9) - Vn * Ixtiyari(.15, .4));
			B.BC *= .4;
			B.P = P + N * .02;
			B.Xaric = nullptr;
			if (Fx) {
				Fx->Toz(P, N, M, .8);
				if (M == EMat::Polad || FMath::FRand() < .35f) Fx->Qigilcim(P, N);
			}
			Ses::Cal(this, Mt.Ses, P * METR, 0, 5);
			Stat.Rikoset++;
			return true;
		}
		const double Maks = Maneler::Derinlik(B.D, M, V);
		FVector C;
		const bool bC = Cixis(H, P, Yon, Maks, C);
		if (Fx) {
			Fx->Iz(P, N, M, B.D.Cap, H.GetComponent());
			Fx->Toz(P, N, M, FMath::Clamp(B.D.Kutle * V * V / 3000.0, .5, 2.2));
			if (M == EMat::Polad) Fx->Qigilcim(P, N);
		}
		Ses::Cal(this, Mt.Ses, P * METR, 0, 5);
		if (!bC) return false;
		const double Vq = Maneler::QaliqSuret(B.D, M, V, FVector::Dist(P, C));
		if (Vq < 40) return false;
		const double Itki = 1.0 - Vq / V;
		Yon = (Yon + FVector(Qauss(0, 1), Qauss(0, 1), Qauss(0, 1)) * .07 * Itki).GetSafeNormal();
		B.V = Yon * Vq;
		if (Itki > .03) B.BC *= FMath::Lerp(1.0, .35, FMath::Min(Itki * 2, 1.0));
		B.Xaric = nullptr;
		Stat.Desme++;
		if (Fx) {
			Fx->Toz(C, Yon, M, 1.0);
			Fx->Iz(C, Yon, M, B.D.Cap * 1.6, H.GetComponent());
		}
		A = C + Yon * .002;
		Qaldi = FMath::Max(Qaldi * Vq / V, .01);
	}
	B.P = A;
	return true;
}

bool UGulleSistemi::Bedene(FGulle &B, ACanli *K, const FHitResult &H, int32 Zona, FVector &Yon) {
	const FVector P = H.ImpactPoint / METR;
	if (bSinaq) return false;
	if (Zona == Zona::YOX) {
		B.P = P + Yon * .15;
		return true;
	}
	const FTransform Zt = K->ZonaYeri(Zona);
	auto Yerli = [&](const FVector &D) { const FVector L = Zt.InverseTransformPosition(D * METR) / METR; return FVector(L.X, L.Z, L.Y); };
	const FVector Lp = Yerli(P), Ly = (Yerli(P + Yon) - Lp).GetSafeNormal();
	if (GetWorld()->GetNetMode() == NM_Client && !B.bUzaq && B.Sahib.IsValid()) // öz gülləm: yaranı server hesablasın
		if (AOyuncu *O = Cast<AOyuncu>(B.Sahib.Get())) {
			FDeymeNet N;
			N.Kim = K;
			N.Zona = uint8(Zona);
			N.Patron = uint8(Silahlar::No(O->Silah.Ad));
			for (int32 I = 0; I < Silahlar::Hami().Num() && Silahlar::Hami()[N.Patron].Patron != B.Ad; I++) N.Patron = uint8(I); // silah uçuş vaxtı dəyişilə bilər
			N.BC = float(B.BC), N.Yas = float(B.Yas);
			N.P = P, N.V = B.V, N.Bas = B.Bas, N.Lp = Lp, N.Ly = Ly;
			O->ServerDeydi(N);
		}
	return Yara(B, K, Zona, P, Lp, Ly, Yon);
}
void UGulleSistemi::Deydi(const FDeymeNet &D, ACanli *Sahib) {
	if (!D.Kim || !Sahib || D.Zona >= Zona::SAY || !Silahlar::Hami().IsValidIndex(D.Patron)) return;
	const FPatron &Pt = Balistika::Patron(Silahlar::Hami()[D.Patron].Patron);
	if (FVector(D.V).Size() > Pt.V0 * 1.1 || FVector::Dist(FVector(D.P) * METR, D.Kim->GetActorLocation()) > 600) return; // mümkün olmayan zərbə
	FGulle B;
	B.Ad = Silahlar::Hami()[D.Patron].Patron;
	B.P = D.P, B.Bas = D.Bas, B.V = D.V;
	B.D = Pt;
	B.BC = D.BC;
	B.Eyri = Pt.Eyri;
	B.Yas = D.Yas;
	B.Sahib = Sahib;
	FVector Yon = B.V.GetSafeNormal();
	Yara(B, D.Kim, D.Zona, D.P, D.Lp, D.Ly.GetSafeNormal(), Yon);
}
/// Güllənin bədəndəki yolu. Lp, Ly: zona fəzasında giriş və istiqamət (x sağ, y yuxarı, z arxa). Müştəridə yalnız görünən təsir
bool UGulleSistemi::Yara(FGulle &B, ACanli *K, int32 Zona, const FVector &P, const FVector &Lp, const FVector &Ly, FVector &Yon) {
	AEffekt *Fx = AEffekt::Al(this);
	const EHisse His = Zona::Hisse(Zona);
	const FVector Ol = ACanli::ZonaOlcu(His) * .5; // zona qutusunun arxa üzü
	const bool bEsl = !B.bUzaq && GetWorld()->GetNetMode() != NM_Client;
	const double M = B.D.Kutle;
	double V = B.V.Size();
	double Uz = 1e9;
	for (int32 I = 0; I < 3; I++)
		if (FMath::Abs(Ly[I]) > 1e-4) Uz = FMath::Min(Uz, ((Ly[I] > 0 ? Ol[I] : -Ol[I]) - Lp[I]) / Ly[I]);
	Uz = FMath::Clamp(Uz, .01, .7);
	const FVector C = P + Yon * Uz, Lc = Lp + Ly * Uz;
	B.Xaric = nullptr;
	auto Zirehde = [&] { // atan bilsin: dəydi, amma zireh saxladı
		if (!bEsl || !K->Sagdir() || !B.Sahib.IsValid() || !B.Sahib->bOyuncu || K->Teref == B.Sahib->Teref) return;
		if (B.Sahib->IsLocallyControlled()) Stat.Deyen++;
		B.Sahib->Deydi(K, -1);
	};
	// zireh: sinədə ön/arxa 25×30 sm lövhə, başda dəbilqə
	if (His == EHisse::Sine && FMath::Abs(Ly.Z) > .45 && FMath::Abs(Lp.X) < .13 && FMath::Abs(Lp.Y) < .155) {
		const double Vz = Maneler::QaliqSuret(B.D, EMat::Zireh, V, .02 / FMath::Abs(Ly.Z));
		Ses::Cal(this, TEXT("metal"), P * METR, -7, 4);
		if (Vz < 50) {
			Zirehde();
			if (bEsl) K->Zirehe(.5 * M * V * V, B);
			else K->ZerbeGoster(Yon, .75, 2);
			if (Fx) Fx->Toz(P, -Yon, EMat::Beton, .6);
			return false;
		}
		V = Vz;
	} else if (His == EHisse::Bas && Lp.Y > 0) {
		const double Vz = Maneler::QaliqSuret(B.D, EMat::Kevlar, V, .009);
		Ses::Cal(this, TEXT("metal"), P * METR, -5, 4);
		if (Vz < 50) {
			Zirehde();
			if (bEsl) K->Zirehe(.5 * M * V * V * 1.6, B);
			else K->ZerbeGoster(Yon, .75, 0);
			return false;
		}
		V = Vz;
	}
	const double V2 = Maneler::QaliqSuret(B.D, EMat::Et, V, Uz);
	FVector Uc = Lc;
	if (V2 <= 0) Uc = Lp + Ly * FMath::Min(Maneler::Derinlik(B.D, EMat::Et, V), Uz);
	const double E = .5 * M * (V * V - V2 * V2);
	const bool bSag = K->Sagdir();
	if (bEsl) K->Beden.Yarala(His, Lp, Uc, E, B.D.Cap, B.D.KYumsaq);
	if (Fx) {
		Fx->Toz(P, -Yon, EMat::Et, .55);
		if (V2 > 60) {
			Fx->Toz(C, Yon, EMat::Et, .7);
			Fx->QanIzi(C, Yon);
		}
	}
	Ses::Cal(this, TEXT("beden"), P * METR, 1, 6);
	if (bEsl) K->Vuruldu(B, Zona, B.V.GetSafeNormal() * M * (V - V2), P);
	else if (!K->Yixilib()) K->ZerbeGoster(Yon, .7, Zona);
	if (bEsl && bSag && B.Sahib.IsValid() && B.Sahib->bOyuncu && K->Teref != B.Sahib->Teref) {
		if (B.Sahib->IsLocallyControlled()) Stat.Deyen++, Stat.Uzaq = FMath::Max(Stat.Uzaq, FVector::Dist(B.Bas, P));
		B.Sahib->Deydi(K, FVector::Dist(B.Bas, P));
	}
	B.V = Yon * V2;
	B.P = C + Yon * .02;
	B.BC *= .5;
	return V2 > 45;
}
