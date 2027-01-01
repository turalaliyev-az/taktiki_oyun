#include "Beden.h"

// Orqanların yeri və əmsallar Godot versiyasındakı ilə eynidir (cpp/src/beden.cpp).
namespace {
enum class ETip : uint8 { Beyin, Ani, Agri, Arteriya, Nefes, Urek, Onurga, Ayaq, Qol };
struct FOrqan {
	const TCHAR *Ad;
	FVector A, B; ///< orqanın oxu
	double R, El, Qan;
	ETip T;
};
using V = FVector;
const TArray<FOrqan> &Orqanlar(EHisse H) {
	static const TArray<FOrqan> T[int32(EHisse::Say)] = {
		{ { TEXT("beyin"), V(0, .03, -.03), V(0, .03, .04), .062, .7, .6, ETip::Beyin },
			{ TEXT("beyin kötüyü"), V(0, -.05, .03), V(0, -.01, .03), .018, .6, .3, ETip::Ani },
			{ TEXT("üz sümükləri"), V(0, -.05, -.06), V(0, -.02, -.07), .045, .1, .25, ETip::Agri } },
		{ { TEXT("yuxu arteriyası"), V(-.035, -.05, -.015), V(-.035, .05, -.015), .006, .25, 1.4, ETip::Arteriya },
			{ TEXT("yuxu arteriyası"), V(.035, -.05, -.015), V(.035, .05, -.015), .006, .25, 1.4, ETip::Arteriya },
			{ TEXT("boyun fəqərələri"), V(0, -.05, .025), V(0, .05, .025), .018, .15, .1, ETip::Ani },
			{ TEXT("nəfəs borusu"), V(0, -.05, -.035), V(0, .05, -.035), .011, .1, .1, ETip::Nefes } },
		{ { TEXT("ürək"), V(-.015, .01, -.03), V(-.045, -.05, -.045), .040, .45, 3.5, ETip::Urek },
			{ TEXT("aorta"), V(-.005, .10, .02), V(-.01, -.16, .045), .013, .3, 4.0, ETip::Arteriya },
			{ TEXT("sağ ağciyər"), V(.085, .08, 0), V(.09, -.09, .01), .062, .12, .40, ETip::Nefes },
			{ TEXT("sol ağciyər"), V(-.09, .08, .01), V(-.10, -.09, .02), .056, .12, .38, ETip::Nefes },
			{ TEXT("onurğa"), V(0, -.17, .078), V(0, .17, .07), .019, .12, .15, ETip::Onurga } },
		{ { TEXT("qaraciyər"), V(.09, .09, -.02), V(.02, .08, -.045), .052, .6, 1.0, ETip::Agri },
			{ TEXT("dalaq"), V(-.10, .08, .03), V(-.09, .05, .03), .030, .6, .7, ETip::Agri },
			{ TEXT("böyrək"), V(.065, .05, .05), V(.065, -.02, .05), .028, .5, .5, ETip::Agri },
			{ TEXT("qarın aortası"), V(0, .13, .04), V(0, -.05, .045), .011, .3, 3.5, ETip::Arteriya },
			{ TEXT("bağırsaq"), V(-.05, -.03, -.03), V(.05, -.03, -.03), .065, .15, .18, ETip::Agri },
			{ TEXT("onurğa"), V(0, .14, .07), V(0, -.12, .07), .021, .12, .15, ETip::Onurga },
			{ TEXT("çanaq sümüyü"), V(-.11, -.08, .02), V(.11, -.08, .02), .030, .1, .45, ETip::Ayaq } },
		{ { TEXT("bazu arteriyası"), V(.012, .13, .01), V(.012, -.13, .0), .004, .2, .45, ETip::Arteriya },
			{ TEXT("bazu sümüyü"), V(0, .14, 0), V(0, -.14, 0), .012, .12, .08, ETip::Qol } },
		{ { TEXT("said sümükləri"), V(0, .12, 0), V(0, -.12, 0), .015, .12, .10, ETip::Qol } },
		{ { TEXT("bud arteriyası"), V(.02, .20, -.035), V(.02, -.18, .03), .0055, .25, 1.3, ETip::Arteriya },
			{ TEXT("bud sümüyü"), V(0, .20, 0), V(0, -.20, 0), .015, .12, .25, ETip::Ayaq } },
		{ { TEXT("baldır sümüyü"), V(0, .18, -.01), V(0, -.18, -.01), .018, .12, .12, ETip::Ayaq } },
	};
	return T[int32(H)];
}
double ParcaMesafesi(const FVector &P1, const FVector &P2, const FVector &Q1, const FVector &Q2) {
	FVector A, B;
	FMath::SegmentDistToSegmentSafe(P1, P2, Q1, Q2, A, B);
	return FVector::Dist(A, B);
}
} // namespace

const TCHAR *FBeden::HisseAdi(EHisse H) {
	static const TCHAR *AD[] = { TEXT("baş"), TEXT("boyun"), TEXT("sinə"), TEXT("qarın"), TEXT("bazu"), TEXT("said"), TEXT("bud"), TEXT("baldır") };
	return AD[int32(H)];
}

TArray<const TCHAR *> FBeden::Yarala(EHisse H, const FVector &A, const FVector &B, double Enerji, double Cap, double K) {
	const double Uz = FMath::Max(FVector::Dist(A, B), .02);
	// Müvəqqəti boşluğun radiusu: π·r²·P = dE/dx, P ≈ 1 MPa
	const double Bosluq = FMath::Sqrt(Enerji / Uz / (UE_DOUBLE_PI * 1.0e6));
	TArray<const TCHAR *> Adlar;
	double Ax = .03 + .00006 * Enerji;
	for (const FOrqan &O : Orqanlar(H)) {
		if (ParcaMesafesi(A, B, O.A, O.B) > O.R + Cap * .5 * K + Bosluq * O.El) continue;
		if (!Adlar.ContainsByPredicate([&](const TCHAR *X) { return !FCString::Strcmp(X, O.Ad); })) Adlar.Add(O.Ad);
		Ax += O.Qan;
		switch (O.T) {
			case ETip::Ani: Oldur(O.Ad); break;
			case ETip::Beyin:
				if (Enerji > 60) Oldur(TEXT("beyin"));
				else bHussuz = true;
				break;
			case ETip::Urek:
				if (UrekT < 0) UrekT = Ixtiyari(5, 11);
				break;
			case ETip::Onurga: bIflic = !bOyuncu; Ayaq = 0; Agri += .3; break;
			case ETip::Ayaq: Ayaq = FMath::Min(Ayaq, H != EHisse::Qarin ? .15 : .3); Agri += .3; break;
			case ETip::Qol: Qol *= .35; Agri += .25; break;
			case ETip::Nefes: Nefes *= .55; Agri += .15; break;
			case ETip::Agri: Agri += .3; break;
			case ETip::Arteriya: break;
		}
	}
	if (H == EHisse::Bud || H == EHisse::Baldir) Ayaq = FMath::Min(Ayaq, .6);
	if (H == EHisse::Bazu || H == EHisse::Said) Qol = FMath::Min(Qol, .65);
	if (bOyuncu) Ayaq = FMath::Max(Ayaq, AYAQ_MIN), Qol = FMath::Max(Qol, .3), Nefes = FMath::Max(Nefes, .4);
	Yaralar.Add({ H, Adlar, Ax, false });
	Agri = FMath::Min(Agri + .15 + Enerji / 4000.0, 1.2);
	Sok = FMath::Min(Sok + .2 + Enerji / 1100.0, 1.5);
	return Adlar;
}
void FBeden::ZireheDeydi(double Enerji) {
	Agri = FMath::Min(Agri + Enerji / 14000.0, 1.0);
	Sok = FMath::Min(Sok + Enerji / 3500.0, 1.2);
}
void FBeden::Dalga(double Kpa) {
	if (Kpa > 20) {
		Qulaq = FMath::Max(Qulaq, FMath::Min(Kpa / 6.0, 40.0));
		Sok = FMath::Min(Sok + Kpa / 120.0, 1.5);
	}
	if (Kpa > 100) {
		Nefes *= .5;
		Yaralar.Add({ EHisse::Sine, { TEXT("ağciyər barotravması") }, .5, false });
		Agri = 1.0;
	}
	if (Kpa > 200 && FMath::FRand() < (Kpa - 200) / 250.0) Oldur(TEXT("zərbə dalğası"));
}
void FBeden::Oldur(const FString &S) {
	if (bOlu || bOlmez) return;
	bOlu = true;
	Sebeb = S;
}
double FBeden::Axin() const {
	double S = 0;
	for (const FYara &Y : Yaralar) S += Y.Axin;
	return S;
}
void FBeden::Yenile(double Dt) {
	if (bOlu) return;
	Qan -= Axin() * FMath::Square(Qan / 5.0) * Dt / 60.0;
	Agri = FMath::Max(Agri - Dt * .006, FMath::Min(.12 * Yaralar.Num(), .6));
	Sok = FMath::Max(Sok - Dt * .22, 0.0);
	Qulaq = FMath::Max(Qulaq - Dt, 0.0);
	if (UrekT >= 0) {
		UrekT -= Dt;
		if (UrekT < 0) {
			bHussuz = true;
			Oldur(TEXT("ürək"));
		}
	}
	if (Qan < 2.9) bHussuz = true;
	if (bOyuncu) {
		if (bHussuz) AyilT = AyilT < 0 ? HUS_T : FMath::Max(AyilT - Dt, 0.0);
		else AyilT = -1;
		// sarınmış yara sağalır: axsama keçir, qan yavaş-yavaş bərpa olunur
		const double S = Dt / 12;
		if (!SarinmamisAyaq() && Ayaq < .88) Ayaq = FMath::Min(Ayaq + S * .5, .88);
		if (!Sarinacaq()) {
			if (Qol < .75) Qol = FMath::Min(Qol + S * .4, .75);
			if (Nefes < .85) Nefes = FMath::Min(Nefes + S * .4, .85);
			if (Yaralar.Num() && Qan < 4.6) Qan = FMath::Min(Qan + .010 * Dt, 4.6);
			Agri = FMath::Max(Agri - Dt * .02, .1);
		}
	}
	if (Qan < 2.4) Oldur(TEXT("qan itkisi"));
}
double FBeden::Gucu() const {
	if (bOlu || bHussuz) return 0;
	return FMath::Clamp(1.0 - Agri * .45, .2, 1.0) * FMath::Clamp((Qan - 2.6) / 1.6, .1, 1.0) * FMath::Lerp(.6, 1.0, Nefes);
}
FYara *FBeden::Sarinacaq() {
	FYara *E = nullptr;
	for (FYara &Y : Yaralar)
		if (!Y.bSarildi && (!E || Y.Axin > E->Axin)) E = &Y;
	return E;
}
bool FBeden::SarinmamisAyaq() const {
	for (const FYara &Y : Yaralar)
		if (!Y.bSarildi && (Y.Hisse == EHisse::Bud || Y.Hisse == EHisse::Baldir || Y.Hisse == EHisse::Qarin)) return true;
	return false;
}
void FBeden::Ayilt(bool bSari) {
	if (bSari) {
		for (FYara &Y : Yaralar)
			if (!Y.bSarildi) Sari(Y);
		Qan = FMath::Max(Qan, 3.5);
		Ayilma++;
	}
	bHussuz = false;
	AyilT = -1;
}
/// Bir sarğı həmin bədən hissəsindəki bütün deşikləri bağlayır: güllənin giriş və çıxış yeri ayrıca vaxt aparmır
void FBeden::Sari(FYara &Y) {
	const EHisse H = Y.Hisse;
	for (FYara &X : Yaralar) {
		if (X.bSarildi || X.Hisse != H) continue;
		X.bSarildi = true;
		X.Axin *= H >= EHisse::Bazu ? .04 : .4; // turniket / basma sarğısı
	}
}
