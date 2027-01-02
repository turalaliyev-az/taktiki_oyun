// Planlama otağı. Birinci səhifə bütün Qarabağın xəritəsi, ikinci səhifə seçilən yerin üçölçülü görünüşüdür:
// qüvvələr sürüklənib yerləşdirilir, arxa planda yüzlərlə gediş hesablanır, nümunə gediş vaxt xətti ilə göstərilir.
#include "Planlama.h"

#include "Async/Async.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Dunya.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Menyu.h"
#include "MenyuGorunus.h"
#include "Muhit.h"
#include "Rendering/DrawElements.h"
#include "Ses.h"
#include "Ssenari.h"
#include "TaktikiOyun.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SOverlay.h"

using namespace Gorunus;
using namespace Qarabag;

namespace {
const FLinearColor Biz(.10f, .46f, .92f), BizA(.35f, .72f, 1), Dusmen(.86f, .13f, .07f), DusmenA(1, .36f, .26f);
FVector2D Vek(double Dr) { return FVector2D(FMath::Cos(FMath::DegreesToRadians(Dr)), FMath::Sin(FMath::DegreesToRadians(Dr))); }
FLinearColor Sol(FLinearColor C, double A) { C.A *= float(A); return C; }
const FSlateBrush *Daire() {
	static const FSlateRoundedBoxBrush B(FLinearColor::White, 64.f);
	return &B;
}
FVector2D Olcu(const FString &S, const FSlateFontInfo &F) { return FVector2D(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(S, F)); }

/// Bir çəkilişin vərəqi: yerli koordinatda xətt, qutu, mətn
struct FVereq {
	FSlateWindowElementList &O;
	const FGeometry &G;
	int32 L;
	void Xett(const TArray<FVector2f> &P, const FLinearColor &C, double En = 2) {
		if (P.Num() > 1) FSlateDrawElement::MakeLines(O, L, G.ToPaintGeometry(), P, ESlateDrawEffect::None, C, true, float(En));
	}
	void Xett(const FVector2D &A, const FVector2D &B, const FLinearColor &C, double En = 2) { Xett({ FVector2f(A), FVector2f(B) }, C, En); }
	void Qutu(const FVector2D &P, const FVector2D &S, const FLinearColor &C, const FSlateBrush *B = Ag1()) {
		FSlateDrawElement::MakeBox(O, L, G.ToPaintGeometry(FVector2f(S), FSlateLayoutTransform(FVector2f(P))), B, ESlateDrawEffect::None, C);
	}
	void Cevre(const FVector2D &M, double R, const FLinearColor &C, double En = 2, int32 N = 32) {
		TArray<FVector2f> P;
		for (int32 I = 0; I <= N; I++) P.Add(FVector2f(M + Vek(I * 360.0 / N) * R));
		Xett(P, C, En);
	}
	void Noqte(const FVector2D &M, double R, const FLinearColor &C) { Qutu(M - FVector2D(R, R), FVector2D(R, R) * 2, C, Daire()); }
	void Romb(const FVector2D &M, double R, const FLinearColor &C, double En = 2) { Xett({ FVector2f(M + FVector2D(0, -R)), FVector2f(M + FVector2D(R, 0)), FVector2f(M + FVector2D(0, R)), FVector2f(M + FVector2D(-R, 0)), FVector2f(M + FVector2D(0, -R)) }, C, En); }
	void Yaz(const FString &S, const FVector2D &P, double Px, const FLinearColor &C, int32 Duz = 0, bool bQ = false) { ///< Duz: 0 sol, 1 orta
		const FSlateFontInfo F = Sr(Px, bQ);
		const FVector2D Ol = Duz ? Olcu(S, F) : FVector2D(800, 40);
		const FVector2D Q = P - FVector2D(Duz ? Ol.X / 2 : 0, 0);
		FSlateDrawElement::MakeText(O, L, G.ToPaintGeometry(FVector2f(800, 40), FSlateLayoutTransform(FVector2f(Q + FVector2D(1.2, 1.2)))), S, F, ESlateDrawEffect::None, FLinearColor(0, 0, 0, C.A * .85f));
		FSlateDrawElement::MakeText(O, L, G.ToPaintGeometry(FVector2f(800, 40), FSlateLayoutTransform(FVector2f(Q))), S, F, ESlateDrawEffect::None, C);
	}
};
} // namespace

class SPlanlama : public SCompoundWidget {
public:
	SLATE_BEGIN_ARGS(SPlanlama) {}
	SLATE_END_ARGS()
	static inline TWeakPtr<SPlanlama> Cari;

	void Construct(const FArguments &, UTaktikiGi *InG) {
		Gi = InG;
		SetClipping(EWidgetClipping::ClipToBounds);
		if (UTexture2D *T = LoadObject<UTexture2D>(nullptr, TEXT("/Game/Tekstur/qarabag_reng.qarabag_reng"), nullptr, LOAD_NoWarn | LOAD_Quiet)) {
			T->SetForceMipLevelsToBeResident(3600);
			Gi->Referans.AddUnique(T);
			Peyk = MakeShared<FSlateImageBrush>(static_cast<UObject *>(T), FVector2f(8192, 8192));
		}
		bSizma = Gi->bKesf;
		if (bSizma) Gun = EGun::Gece;
		if (Gi->bPlanDavam && Gi->Emr.bHazir) Gi->bPlanDavam = false, PlanaKec();
		else Paneller();
	}
	virtual ~SPlanlama() override {
		if (K.IsValid()) K->Destroy();
	}
	virtual bool SupportsKeyboardFocus() const override { return true; }

private:
	TWeakObjectPtr<UTaktikiGi> Gi;
	TSharedPtr<FSlateBrush> Peyk;
	enum EHal { XERITE, YUKLENIR, PLAN } Hal = XERITE;
	// xəritə
	FVector2D Xm = FVector2D::ZeroVector; ///< ekranın ortası (Qarabağ koordinatı, m)
	double Xo = 0;                        ///< bir nöqtədə neçə metr
	int32 Sec = -1;                       ///< kataloqdan seçilən
	bool bSerbest = false;
	FVector2D SerP = FVector2D::ZeroVector;
	EGun Gun = EGun::Gunduz;
	int32 Guc = 1;
	bool bSizma = false; ///< hücum yox, kəşfiyyat dəstəsinin sızması
	FString Xeta;
	// plan
	TWeakObjectPtr<ACameraActor> K;
	FVector2D Fq = FVector2D::ZeroVector, HFq = FVector2D::ZeroVector; ///< baxılan nöqtə (m)
	double Ms = 2600, HMs = 1500, Yw = 0, HYw = 0, Pt = -62, HPt = -48;
	FEmr Hq; ///< qərargahın planı: yeni qüvvənin ilk yeri buradan götürülür
	int32 Qs = -1;
	enum ESur { YOX, NOQTE, GEZ, FIRLA, XGEZ } Sur = YOX;
	int32 SurN = -1;
	double SurM = 0, YolT = 0;
	bool bYolLazim = false;
	FVector2D SonM = FVector2D::ZeroVector, TutQ = FVector2D::ZeroVector, Sican = FVector2D(-1, -1);
	TSet<FKey> Bs;
	TSharedPtr<Emeliyyat::FNetice> Nt;
	TFuture<Emeliyyat::FNetice> Sim;
	bool bSim = false, bKohne = false; ///< hesablanır; hesablanan plan artıq dəyişib
	double SimT = -1;
	bool bOynat = false, bGoster = false;
	double Ot = 0, Srt = 8;
	mutable TArray<FBox2D> Lov;          ///< bu kadrda çəkilmiş lövhələr
	mutable TMap<int32, FBox2D> BizLov;  ///< öz qüvvələrimizin lövhələri: siçanla tutmaq üçün
	TMap<int32, TArray<FVector>> Izler; ///< yolun relyef üzərindəki nöqtələri (sm)
	TSharedPtr<SWidget> Pn[3];
	TSharedPtr<SBox> PnQutu[3];

	FEmr &E() const { return Gi->Emr; }
	UWorld *Dunya() const { return Gi.IsValid() ? Gi->GetWorld() : nullptr; }
	ADunya *D() const { return ADunya::Al(Dunya()); }
	void Sesli(double Tz = 1) const { if (Dunya()) Ses::Ui(Dunya(), TEXT("klik"), -10, Tz); }

	// ---------- düymələr ----------
	TSharedRef<SWidget> Duyme(const FString &S, TFunction<void()> F, double Px = 18, bool bEsas = false, double En = 0, bool bAc = true, bool bSecili = false, bool bSolda = false) const {
		TSharedRef<SButton> B = SNew(SButton).ButtonStyle(&Bos()).ContentPadding(0).IsEnabled(bAc).IsFocusable(false).OnClicked_Lambda([this, F] {
			Sesli();
			F();
			return FReply::Handled();
		});
		const TWeakPtr<SButton> Z = B;
		auto Us = [Z, bAc] { const auto P = Z.Pin(); return bAc && P && P->IsHovered(); };
		TSharedRef<SBorder> Ic = SNew(SBorder).BorderImage(Ag1()).HAlign(bSolda ? HAlign_Left : HAlign_Center).VAlign(VAlign_Center).Padding(FMargin(En > 0 && En < 70 ? 0 : 12, 7)).BorderBackgroundColor_Lambda([=]() -> FSlateColor { return bEsas ? (Us() ? FLinearColor(1, .66f, .22f) : Vurgu) : bSecili ? FLinearColor(.30f, .17f, .04f, .95f) : (Us() ? SetirUst : Setir); })[
			SNew(STextBlock).Text(FText::FromString(S)).Font(Sr(Px, bEsas)).ColorAndOpacity_Lambda([=]() -> FSlateColor { return !bAc ? Sol(Boz, .55) : bEsas ? Qara : (bSecili || Us() ? Vurgu : Ag); })];
		if (En > 0) B->SetContent(SNew(SBox).WidthOverride(float(En))[Ic]);
		else B->SetContent(Ic);
		return B;
	}
	static TSharedRef<SWidget> Cizgi() { return SNew(SBox).HeightOverride(1.f)[SNew(SImage).Image(Ag1()).ColorAndOpacity(FLinearColor(1, 1, 1, .12f))]; }

	// ---------- panellər ----------
	void Paneller() {
		for (auto &X : Pn) X.Reset();
		TSharedRef<SOverlay> O = SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible);
		auto Qoy = [&](int32 I, TSharedRef<SWidget> W, EHorizontalAlignment H, EVerticalAlignment V, const FMargin &M, double En) {
			TSharedRef<SWidget> B = SNew(SBox).WidthOverride(En > 0 ? FOptionalSize(float(En)) : FOptionalSize())[SNew(SBorder).BorderImage(Ag1()).BorderBackgroundColor(Lovhe).Padding(FMargin(18, 16))[W]];
			Pn[I] = B;
			O->AddSlot().HAlign(H).VAlign(V).Padding(M)[B];
		};
		if (Hal == XERITE) {
			Qoy(0, XeriteBasliq(), HAlign_Left, VAlign_Top, FMargin(24, 24, 0, 0), 430);
			Qoy(1, XeriteSecim(), HAlign_Right, VAlign_Top, FMargin(0, 24, 24, 0), 470);
		} else if (Hal == PLAN) {
			Qoy(0, SolPanel(), HAlign_Left, VAlign_Top, FMargin(20, 20, 0, 0), 410);
			Qoy(1, SagPanel(), HAlign_Right, VAlign_Top, FMargin(0, 20, 20, 0), 450);
			Qoy(2, AltPanel(), HAlign_Center, VAlign_Bottom, FMargin(0, 0, 0, 20), 0);
		}
		ChildSlot[O];
	}
	TSharedRef<SWidget> XeriteBasliq() {
		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Yazi(TEXT("Qarabağ"), 40, Ag, true)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 14)[Yazi(TEXT("Narıncı nişanlar hazır əməliyyatlardır. Xəritənin istənilən yerinə basıb öz əməliyyatını da qura bilərsən."), 16, Boz, false, true)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 14)[Yazi(TEXT("təkər: yaxınlaşdır     sürüklə: gəz"), 14, Boz)]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[Duyme(TEXT("Əsas menyu"), [this] { Gi->AnaMenyu(); }, 18)];
	}
	TSharedRef<SWidget> Secenek(const TArray<FString> &V, int32 Cr, TFunction<void(int32)> F) {
		TSharedRef<SHorizontalBox> H = SNew(SHorizontalBox);
		for (int32 I = 0; I < V.Num(); I++) H->AddSlot().FillWidth(1).Padding(0, 0, I + 1 < V.Num() ? 3 : 0, 0)[Duyme(V[I], [this, F, I] { F(I); Paneller(); }, 15, false, 0, true, I == Cr)];
		return H;
	}
	TSharedRef<SWidget> XeriteSecim() {
		TSharedRef<SVerticalBox> V = SNew(SVerticalBox);
		auto Str = [&](TSharedRef<SWidget> W, double Ust = 0) { V->AddSlot().AutoHeight().Padding(0, float(Ust), 0, 0)[W]; };
		if (Sec < 0 && !bSerbest) {
			Str(Yazi(TEXT("Yer seç"), 28, Ag, true));
			Str(Yazi(TEXT("Əməliyyatın yerini seçəndən sonra qüvvələri özün yerləşdirəcəksən: tank, piyada döyüş maşını, helikopter və paraşüt desantı, Su-25, Mi-24, PUA və topçu. Plan simulyasiyada yoxlanır, sonra döyüş başlayır."), 17, Boz, false, true), 8);
			return V;
		}
		const auto &L = Emeliyyat::Kataloq();
		if (Sec >= 0) {
			Str(Yazi(L[Sec].Ad, 30, Ag, true, true));
			Str(Yazi(L[Sec].Tesvir, 17, Boz, false, true), 8);
			if (const int32 *U = Gi->Sx->Ulduz.Find((bSizma ? FString::Printf(TEXT("qarabag_kesf_%d"), Sec) : FString::Printf(TEXT("qarabag_%d"), Sec)))) {
				FString S;
				for (int32 I = 0; I < 3; I++) S += I < *U ? TEXT("★") : TEXT("☆");
				Str(Yazi(S, 24, Vurgu), 8);
			}
		} else {
			const FYerAdi *A = FTorpaq::Al().Yaxin(SerP, 9000, EYer::Yer);
			Str(Yazi(TEXT("Öz əməliyyatın"), 30, Ag, true));
			Str(Yazi(FString::Printf(TEXT("%s%.0f m yüksəklikdə."), A ? *FString::Printf(TEXT("Ən yaxın yer: %s, %.1f km. "), *A->Ad, FVector2D::Distance(A->P, SerP) / 1000) : TEXT(""), FTorpaq::Al().Xam(SerP.X, SerP.Y)), 17, Boz, false, true), 8);
		}
		Str(Yazi(TEXT("Əməliyyatın növü"), 15, Boz), 18);
		Str(Secenek({ TEXT("hücum"), TEXT("kəşfiyyat: gizli sızma") }, int32(bSizma), [this](int32 I) { if (bSizma != (I > 0)) Gi->bKesf = bSizma = I > 0, Gun = bSizma ? EGun::Gece : Sec >= 0 ? Emeliyyat::Kataloq()[Sec].Gun : EGun::Gunduz; }), 5);
		if (bSizma) Str(Yazi(TEXT("Dörd nəfər, səssiz silahlar. Görünmədən müşahidə nöqtəsinə çıx, qurğuları tap və nişanla, yük və ya artilleriya ilə sıradan çıxar, sənədləri götür, helikopterə çatdır."), 15, Boz, false, true), 6);
		Str(Yazi(TEXT("Günün vaxtı"), 15, Boz), 14);
		Str(Secenek({ TEXT("gündüz"), TEXT("səhər"), TEXT("axşam"), TEXT("yağış"), TEXT("gecə") }, int32(Gun), [this](int32 I) { Gun = EGun(I); }), 5);
		Str(Yazi(TEXT("Düşmənin gücü"), 15, Boz), 14);
		Str(Secenek({ TEXT("zəif"), TEXT("orta"), TEXT("güclü") }, Guc, [this](int32 I) { Guc = I; }), 5);
		if (!Xeta.IsEmpty()) Str(Yazi(Xeta, 16, DusmenA, false, true), 12);
		Str(Duyme(TEXT("Planlamaya keç"), [this] { Yarat(); }, 24, true), 20);
		return V;
	}
	TSharedRef<SWidget> SolPanel() {
		const FEmr &X = E();
		static const TCHAR *Vx[] = { TEXT("gündüz"), TEXT("səhər"), TEXT("axşam"), TEXT("yağış"), TEXT("gecə") };
		static const TCHAR *Gc[] = { TEXT("zəif"), TEXT("orta"), TEXT("güclü") };
		TSharedRef<SVerticalBox> V = SNew(SVerticalBox);
		auto Str = [&](TSharedRef<SWidget> W, double Ust = 0) { V->AddSlot().AutoHeight().Padding(0, float(Ust), 0, 0)[W]; };
		Str(Yazi(X.Ad, 28, Ag, true, true));
		Str(Yazi(FString::Printf(TEXT("%s.  Vaxt: %s.  Düşmən: %s"), *X.Yer, Vx[FMath::Clamp(int32(X.Gun), 0, 4)], Gc[FMath::Clamp(X.Guc, 0, 2)]), 15, Vurgu, false, true), 3);
		Str(Cizgi(), 12);
		// kəşfiyyat
		int32 Sy[int32(EDusmen::SAY)] = {}, Cm = 0;
		for (const FDusmenQ &Q : X.Dus)
			if (Q.bBelli) Sy[int32(Q.Nov)] += Q.Nov < EDusmen::TANK ? Q.Say : 1, Cm++;
		FString S;
		for (int32 I = 0; I < int32(EDusmen::SAY); I++)
			if (Sy[I]) S += FString::Printf(TEXT("%s%s %d"), S.IsEmpty() ? TEXT("") : TEXT(", "), DusmenT2(EDusmen(I)).Qisa, Sy[I]);
		Str(Yazi(TEXT("Kəşfiyyat"), 18, Ag, true), 12);
		Str(Yazi(FString::Printf(TEXT("Görünən: %s. Hələ tapılmayan mövqelər də ola bilər."), S.IsEmpty() ? TEXT("yoxdur") : *S), 15, Boz, false, true), 4);
		Str(Cizgi(), 12);
		if (X.bSizma) { // sızma: döyüşün yox, yolun hesabı
			double Ac = 0;
			const double Rk = Emeliyyat::SizmaRisk(X, &Ac);
			const FQuvve *Q = X.Deste();
			Str(Yazi(TEXT("Aşkarlanma ehtimalı"), 18, Ag, true), 12);
			Str(Yazi(FString::Printf(TEXT("%d%%"), int32(FMath::RoundToInt(Rk * 100))), 54, Rk < .25 ? Yasil : Rk < .5 ? Vurgu : DusmenA, true), 2);
			auto Ct = [&](const TCHAR *A, const FString &B) { Str(SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1)[Yazi(A, 15, Boz)] + SHorizontalBox::Slot().AutoWidth()[Yazi(B, 15, Ag)], 3); };
			Ct(TEXT("yolun uzunluğu"), FString::Printf(TEXT("%.0f m"), Q ? Q->Uzunluq() : 0));
			Ct(TEXT("düşmənin gördüyü hissə"), FString::Printf(TEXT("%.0f m"), Ac));
			Ct(TEXT("çömbəlib getsən"), FString::Printf(TEXT("%.0f dəqiqə"), Q ? FMath::Max(Q->Uzunluq() / 1.7 / 60, 1.0) : 0));
			Str(Yazi(TEXT("Hesab yalnız tapılmış düşmənə görədir: gəzən qarovulu və gizli mövqeləri yerindəcə dəqiqləşdir."), 14, Boz, false, true), 6);
			Str(Yazi(TEXT("Tapşırıq"), 18, Ag, true), 14);
			static const TCHAR *Ad[] = { TEXT("1. Müşahidə nöqtəsinə çıx. Yolu yaşıl xətdən çəkib dəyiş."), TEXT("2. Durbinlə [5] və ya dronla [V] üç qurğunu tap, üstündə saxla: nişanlanır."), TEXT("3. Qurğuya yük qoy [4], uzaqlaşıb partlat [B]. Nişanlanan hədəfə artilleriya da çağıra bilərsən [N]: sınaqsız, dəqiq düşür."), TEXT("4. Görən əsgər radio ilə 7 saniyəyə xəbər verir. Onu tez sustur, cəsədi gözdən uzaqda burax."), TEXT("5. Sənədləri götür, çıxış nöqtəsinə çəkil.") };
			for (const TCHAR *A : Ad) Str(Yazi(A, 15, Boz, false, true), 5);
			return V;
		}
		// simulyasiya
		Str(Yazi(TEXT("Simulyasiyanın proqnozu"), 18, Ag, true), 12);
		if (!Nt) {
			Str(Yazi(TEXT("hesablanır..."), 16, Boz), 4);
			return V;
		}
		const double P = Nt->Ehtimal;
		const FLinearColor C = bKohne ? Boz : P > .7 ? Yasil : P > .45 ? Vurgu : DusmenA;
		Str(SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[Yazi(FString::Printf(TEXT("%d%%"), int32(FMath::RoundToInt(P * 100))), 54, C, true)]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom).Padding(10, 0, 0, 11)[Yazi(bKohne ? TEXT("yenidən hesablanır...") : TEXT("uğur ehtimalı"), 16, Boz)], 2);
		auto Ct = [&](const TCHAR *A, const FString &B) { Str(SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1)[Yazi(A, 15, Boz)] + SHorizontalBox::Slot().AutoWidth()[Yazi(B, 15, Ag)], 3); };
		Ct(TEXT("şəxsi heyət itkisi"), FString::Printf(TEXT("%.1f"), Nt->Itki));
		Ct(TEXT("texnika itkisi"), FString::Printf(TEXT("%.1f"), Nt->ItkiTex));
		Ct(TEXT("düşmənin itkisi"), FString::Printf(TEXT("%.0f"), Nt->DusmenItki));
		Ct(TEXT("müddət"), FString::Printf(TEXT("%d:%02d"), int32(Nt->Vaxt) / 60, int32(Nt->Vaxt) % 60));
		Str(Yazi(TEXT("Qərargahın qeydləri"), 18, Ag, true), 14);
		for (const FString &R : Nt->Rey) Str(Yazi(R, 15, Boz, false, true), 5);
		return V;
	}
	static FLinearColor Reng(EQuvve N) { return N == EQuvve::DESTE ? Yasil : QuvveT(N).bHava ? FLinearColor(.62f, .52f, 1) : N == EQuvve::MANQA ? BizA : FLinearColor(.25f, .85f, .92f); }
	TSharedRef<SWidget> SagPanel() {
		FEmr &X = E();
		const int32 Xl = X.Xal() - X.Xerc();
		TSharedRef<SVerticalBox> V = SNew(SVerticalBox);
		auto Str = [&](TSharedRef<SWidget> W, double Ust = 0) { V->AddSlot().AutoHeight().Padding(0, float(Ust), 0, 0)[W]; };
		Str(SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1)[Yazi(TEXT("Qüvvələr"), 24, Ag, true)] + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Yazi(FString::Printf(TEXT("qalan xal: %d / %d"), Xl, X.Xal()), 17, Xl < 0 ? DusmenA : Xl ? Vurgu : Boz, true)]);
		TSharedRef<SScrollBox> Sb = SNew(SScrollBox).ScrollBarVisibility(EVisibility::Collapsed);
		for (int32 I = 0; I < X.Biz.Num(); I++) {
			const FQuvve &Q = X.Biz[I];
			const FQuvveT &T = QuvveT(Q.Nov);
			const bool b = I == Qs;
			const FString Xt = Emeliyyat::Yoxla(X, Q);
			TSharedRef<SHorizontalBox> St = SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Fill)[SNew(SBox).WidthOverride(6.f)[SNew(SImage).Image(Ag1()).ColorAndOpacity(Reng(Q.Nov))]]
				+ SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 3, 0)[Duyme(FString(T.Ad), [this, I] { Qs = Qs == I ? -1 : I; Paneller(); }, 16, false, 0, true, b, true)];
			if (Q.Nov != EQuvve::DESTE) { // başlama vaxtı
				St->AddSlot().AutoWidth()[Duyme(TEXT("−"), [this, I] { Vaxt(I, -10); }, 16, false, 30)];
				St->AddSlot().AutoWidth()[SNew(SBox).WidthOverride(64.f).HAlign(HAlign_Center).VAlign(VAlign_Center)[Yazi(FString::Printf(TEXT("%d:%02d"), int32(Q.T0) / 60, int32(Q.T0) % 60), 16, Ag)]];
				St->AddSlot().AutoWidth().Padding(0, 0, 3, 0)[Duyme(TEXT("+"), [this, I] { Vaxt(I, 10); }, 16, false, 30)];
				St->AddSlot().AutoWidth()[Duyme(TEXT("×"), [this, I] { Sil(I); }, 16, false, 30)];
			}
			TSharedRef<SVerticalBox> Sv = SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[St];
			if (b) {
				Sv->AddSlot().AutoHeight().Padding(8, 4, 0, 2)[Yazi(T.Izah, 14, Boz, false, true)];
				if (Q.Nov == EQuvve::DESTE || Q.Nov == EQuvve::MANQA)
					Sv->AddSlot().AutoHeight().Padding(6, 3, 0, 2)[Secenek({ TEXT("piyada"), TEXT("helikopterlə"), TEXT("paraşütlə") }, int32(Q.Daxil), [this, I](int32 N) { Daxil(I, EDaxil(N)); })];
				if (Nt && !bKohne && Nt->BizItki.IsValidIndex(I) && !T.bHava) Sv->AddSlot().AutoHeight().Padding(8, 3, 0, 2)[Yazi(FString::Printf(TEXT("gözlənilən itki %d%%"), int32(Nt->BizItki[I] * 100)), 14, Nt->BizItki[I] > .5 ? DusmenA : Boz)];
			}
			if (!Xt.IsEmpty()) Sv->AddSlot().AutoHeight().Padding(8, 2, 0, 2)[Yazi(Xt, 14, DusmenA, false, true)];
			Sb->AddSlot().Padding(0, 0, 0, 4)[Sv];
		}
		Str(SNew(SBox).MaxDesiredHeight(400.f)[Sb], 12);
		Str(Cizgi(), 8);
		Str(Yazi(TEXT("Əlavə et"), 16, Boz), 8);
		auto RolD = [&](int32 A, int32 B) { // oyunçu özü hansı bölmədə döyüşür
			TSharedRef<SHorizontalBox> H = SNew(SHorizontalBox);
			for (int32 J = A; J < B; J++) H->AddSlot().FillWidth(1).Padding(0, 0, J + 1 < B ? 3 : 0, 0)[Duyme(RolT(ERol(J)).Ad, [this, J] { E().Rol = ERol(J); Paneller(); }, 14, false, 0, true, E().Rol == ERol(J))];
			return H;
		};
		for (int32 I = 1; I < int32(EQuvve::SAY); I += 2) {
			TSharedRef<SHorizontalBox> H = SNew(SHorizontalBox);
			for (int32 J = I; J < I + 2; J++) {
				if (J >= int32(EQuvve::SAY)) {
					H->AddSlot().FillWidth(1)[SNew(SSpacer)];
					continue;
				}
				const FQuvveT &T = QuvveT(EQuvve(J));
				H->AddSlot().FillWidth(1).Padding(0, 0, J == I ? 4 : 0, 0)[Duyme(FString::Printf(TEXT("%s  (%d)"), T.Ad, T.Qiymet), [this, J] { Elave(EQuvve(J)); }, 15, false, 0, Xl >= T.Qiymet && X.Say(EQuvve(J)) < T.Maks)];
			}
			Str(H, 4);
		}
		Str(Cizgi(), 10);
		Str(Yazi(TEXT("Sən hansı bölmədə döyüşürsən? (döyüşdə Tab ilə dəyişilir)"), 15, Boz, false, true), 6);
		Str(RolD(0, 3), 5);
		Str(RolD(3, int32(ERol::SAY)), 3);
		return V;
	}
	TSharedRef<SWidget> AltPanel() {
		TSharedRef<SVerticalBox> V = SNew(SVerticalBox);
		if (bGoster && Nt) {
			V->AddSlot().AutoHeight().Padding(0, 0, 0, 12)[SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 10, 0)[Duyme(bOynat ? TEXT("dayandır") : TEXT("oynat"), [this] { Oynat(!bOynat); }, 17, false, 110)]
				+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[SNew(SSlider).IsFocusable(false).MinValue(0.f).MaxValue(float(Son())).Value_Lambda([this] { return float(Ot); }).OnValueChanged_Lambda([this](float X) { Ot = X; }).SliderBarColor(FLinearColor(.3f, .33f, .32f)).SliderHandleColor(Vurgu)]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12, 0)[SNew(SBox).WidthOverride(110.f)[SNew(STextBlock).Font(Sr(18, true)).ColorAndOpacity(Ag).Text_Lambda([this] { return FText::FromString(FString::Printf(TEXT("%d:%02d / %d:%02d"), int32(Ot) / 60, int32(Ot) % 60, int32(Son()) / 60, int32(Son()) % 60)); })]]
				+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 3, 0)[Duyme(TEXT("×4"), [this] { Srt = 4; Paneller(); }, 15, false, 50, true, Srt == 4)]
				+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 3, 0)[Duyme(TEXT("×8"), [this] { Srt = 8; Paneller(); }, 15, false, 50, true, Srt == 8)]
				+ SHorizontalBox::Slot().AutoWidth()[Duyme(TEXT("×20"), [this] { Srt = 20; Paneller(); }, 15, false, 50, true, Srt == 20)]];
		}
		FString Xt;
		const bool bOl = Duzgundur(&Xt);
		if (!bGoster) V->AddSlot().AutoHeight().Padding(0, 0, 0, 12)[SNew(SHorizontalBox) // oyunçunun öz silahı
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Yazi(TEXT("Sənin silahın:"), 17, Boz)]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10, 0, 0, 0)[Yazi(Gi->EsasSilah(), 21, Vurgu, true)]
			+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(12, 0, 0, 0)[Yazi(FString::Printf(TEXT("tapança %s"), *Gi->TapancaAd()), 17, Ag)]
			+ SHorizontalBox::Slot().AutoWidth()[Duyme(TEXT("Silah seç"), [this] { Gi->SilahxanaAc(EMenyu::PLAN); }, 19, true, 250)]];
		V->AddSlot().AutoHeight()[SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 8, 0)[Duyme(TEXT("Xəritəyə qayıt"), [this] { Gi->Planla(); }, 19)]
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 8, 0)[Duyme(TEXT("Qərargahın planı"), [this] { Emeliyyat::HazirPlan(E()); Qs = -1; Deyisdi(true); }, 19)]
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 8, 0)[E().bSizma ? SNullWidget::NullWidget : bGoster ? Duyme(TEXT("Plana qayıt"), [this] { bGoster = bOynat = false; Paneller(); }, 19, false, 230) : Duyme(TEXT("Simulyasiyaya bax"), [this] { Goster(); }, 19, false, 230, Nt.IsValid())]
			+ SHorizontalBox::Slot().AutoWidth()[Duyme(TEXT("Döyüşə başla"), [this] { Doyus(); }, 22, true, 250, bOl)]];
		V->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0, 10, 0, 0)[Yazi(!bOl ? Xt : bGoster ? FString(TEXT("nümunə gediş: yüzlərlə hesablamadan ən tipik olanı")) : FString(TEXT("nöqtəni sürüklə: yerini dəyiş     yolun üstünü çək: yeni nöqtə     sağ düymə: fırla, nöqtəni sil     W A S D, təkər: kamera")), 14, bOl ? Boz : DusmenA)];
		return V;
	}

	// ---------- planın dəyişməsi ----------
	double Son() const { return Nt ? FMath::Max((Nt->Kadr.Num() - 1) * Emeliyyat::FNetice::KADR, 2.0) : 2; }
	bool Duzgundur(FString *Niye = nullptr) const {
		if (E().Xerc() > E().Xal()) {
			if (Niye) *Niye = TEXT("Xal çatmır: bir qüvvəni çıxar");
			return false;
		}
		for (const FQuvve &Q : E().Biz)
			if (const FString X = Emeliyyat::Yoxla(E(), Q); !X.IsEmpty()) {
				if (Niye) *Niye = X;
				return false;
			}
		return true;
	}
	void Deyisdi(bool bHamisi = false) {
		if (bHamisi) Izler.Reset();
		bGoster = bOynat = false;
		bKohne = true;
		SimT = .35;
		Paneller();
	}
	void Vaxt(int32 I, double X) {
		if (!E().Biz.IsValidIndex(I)) return;
		E().Biz[I].T0 = FMath::Clamp(E().Biz[I].T0 + X, 0.0, 600.0);
		Deyisdi();
	}
	void Sil(int32 I) {
		if (!E().Biz.IsValidIndex(I) || E().Biz[I].Nov == EQuvve::DESTE) return;
		E().Biz.RemoveAt(I);
		Qs = -1;
		Deyisdi(true);
	}
	void Daxil(int32 I, EDaxil N) {
		FQuvve &Q = E().Biz[I];
		Q.Daxil = N;
		if (N == EDaxil::HELI && !Emeliyyat::EnisOlar(Q.Noqte[0])) Q.Noqte[0] = Emeliyyat::EnisYeri(Q.Noqte[0], 150);
		Emeliyyat::YolYenile(E(), Q);
		Izler.Remove(I);
		Deyisdi();
	}
	void Elave(EQuvve N) {
		FEmr &X = E();
		FQuvve Q;
		Q.Nov = N;
		const FQuvve *Ds = X.Deste();
		const FVector2D Bsl = Ds && Ds->Noqte.Num() ? Ds->Noqte[0] : X.H + Vek(X.Yon) * 450;
		const int32 Sy = X.Say(N);
		if (QuvveT(N).bHava) { // hələ kimsənin nişan almadığı uyğun düşmən
			auto Uy = [N](EDusmen Dn) {
				switch (N) {
					case EQuvve::PUA: return Dn == EDusmen::OSA ? 3 : DusmenT2(Dn).bArxa ? 2 : 1;
					case EQuvve::RSZO: return Dn < EDusmen::TANK ? 3 : Dn == EDusmen::OSA ? 2 : 1;
					case EQuvve::SU25: return Dn == EDusmen::TANK ? 3 : Dn == EDusmen::PDM ? 2 : 1;
					case EQuvve::MI24: return Dn == EDusmen::PDM ? 3 : Dn == EDusmen::TANK ? 2 : Dn == EDusmen::OSA ? 0 : 1;
					default: return Dn == EDusmen::PULEMYOT ? 3 : Dn == EDusmen::RPG || Dn == EDusmen::OSA ? 2 : 1;
				}
			};
			FVector2D H = X.H;
			double En = -1;
			for (const FDusmenQ &Dq : X.Dus) {
				if (!Dq.bBelli) continue;
				double U = Uy(Dq.Nov);
				for (const FQuvve &B : X.Biz)
					if (QuvveT(B.Nov).bHava && B.Noqte.Num() && FVector2D::Distance(B.Noqte.Last(), Dq.P) < 40) U -= 2;
				if (U > En) En = U, H = Dq.P;
			}
			Q.Noqte = { H };
			Q.T0 = N == EQuvve::TOPCU ? 20 : N == EQuvve::RSZO ? 0 : 45;
		} else if (N == EQuvve::MANQA) {
			Q.Noqte = { Bsl + Vek(X.Yon + 90) * (Sy % 2 ? -45 : 45) * (1 + Sy / 2), X.H };
			Q.T0 = 10;
		} else {
			const FVector2D Yn = Vek(X.Yon + 90) * 14 * Sy;
			FVector2D A = X.H + Vek(X.Yon) * 900, B = X.H + Vek(X.Yon) * 190;
			for (const FQuvve &H : Hq.Biz)
				if ((H.Nov == EQuvve::TANK || H.Nov == EQuvve::PDM) && H.Noqte.Num() > 1) {
					A = H.Noqte[0], B = H.Noqte.Last();
					if (H.Nov == N) break;
				}
			Q.Noqte = { A + Yn, B + Yn };
			Q.T0 = 25;
		}
		Emeliyyat::YolYenile(X, Q);
		X.Biz.Add(Q);
		Qs = X.Biz.Num() - 1;
		Deyisdi();
	}
	void Doyus() {
		if (!Duzgundur()) return;
		Gi->Proqnoz = Nt && !bKohne && !E().bSizma ? Nt->Ehtimal : -1;
		Gi->DoyuseBasla();
	}
	void Goster() {
		if (!Nt || E().bSizma) return; // sızmada hücumun simulyasiyası mənasızdır
		bGoster = true;
		Ot = 0;
		Oynat(true);
	}
	void Oynat(bool b) {
		bOynat = b;
		if (b && Ot >= Son() - .1) Ot = 0;
		Paneller();
	}

	// ---------- xəritədən plana ----------
	void Yarat() {
		if (Sec < 0 && !bSerbest) return;
		const FVector2D P = Sec >= 0 ? YerP(Sec) : SerP;
		if (FMath::Max(FMath::Abs(P.X), FMath::Abs(P.Y)) > YARIM - 4000) {
			Xeta = TEXT("Xəritənin kənarına çox yaxındır");
			return Paneller();
		}
		FNoqte N;
		FTorpaq::Al().Yer(P.X, P.Y, 4, &N);
		if (bSerbest && N.bEnli) {
			Xeta = TEXT("Buranı su basır, başqa yer seç");
			return Paneller();
		}
		const double T0 = FPlatformTime::Seconds();
		FEmr X = Emeliyyat::Yeni(P, Gun, Guc, bSizma);
		if (Sec >= 0) {
			const auto &Y = Emeliyyat::Kataloq()[Sec];
			X.No = Sec, X.Ad = Y.Ad, X.Yer = Y.Yer, X.Tesvir = Y.Tesvir;
		}
		UE_LOG(LogTaktiki, Display, TEXT("PLAN: %s quruldu, %.2f s, düşmən mövqeyi %d, qüvvə %d"), *X.Ad, FPlatformTime::Seconds() - T0, X.Dus.Num(), X.Biz.Num());
		Gi->Emr = X;
		PlanaKec();
	}
	static FVector2D YerP(int32 I) {
		const auto &Y = Emeliyyat::Kataloq()[I];
		const FYerAdi *A = FTorpaq::Al().Tap(Y.Yer);
		return (A ? A->P : FVector2D::ZeroVector) + FVector2D(Y.Dx, Y.Dz);
	}
	void PlanaKec() {
		Hal = YUKLENIR;
		bSigdi = false;
		Hq = E();
		Fq = HFq = E().H;
		Yw = HYw = E().Yon + 180; // hücum istiqamətində baxır
		Ms = 2800, HMs = 1250;
		Pt = -70, HPt = -47;
		UWorld *W = Dunya();
		if (AMuhit *M = AMuhit::Al(W)) M->Qur(EGun::Gunduz);
		if (ADunya *X = D()) X->Qur(E().Mk, true);
		K = W->SpawnActor<ACameraActor>();
		K->GetCameraComponent()->SetFieldOfView(FOV);
		K->GetCameraComponent()->bConstrainAspectRatio = false;
		K->GetCameraComponent()->PostProcessSettings.bOverride_MotionBlurAmount = true;
		K->GetCameraComponent()->PostProcessSettings.MotionBlurAmount = 0;
		if (APlayerController *Pc = W->GetFirstPlayerController()) Pc->SetViewTarget(K.Get());
		KamYenile();
		SimT = 0;
		Paneller();
	}

	// ---------- kamera ----------
	static constexpr float FOV = 60;
	FVector Kc = FVector::ZeroVector;
	FRotator Kr = FRotator::ZeroRotator;
	void KamYenile() {
		const ADunya *X = D();
		if (!X || !K.IsValid()) return;
		Kr = FRotator(Pt, Yw, 0);
		Kc = X->Dn(Fq, 0) - Kr.Vector() * Ms * METR;
		Kc.Z = FMath::Max(Kc.Z, (X->Hund(Kc.X / METR, Kc.Y / METR) + 15) * METR);
		K->SetActorLocationAndRotation(Kc, Kr);
	}
	bool bSigdi = false;
	/// Baxış nöqtəsi və məsafə: yerüstü qüvvələrin bütün nöqtələri panellərin arasında qalsın
	void Sigdir(const FVector2D &Ol) {
		const ADunya *X = D();
		if (!X) return;
		TArray<FVector> Nq;
		Nq.Add(X->Dn(E().H, 0));
		for (const FQuvve &Q : E().Biz)
			if (Q.Nov == EQuvve::DESTE || Q.Nov == EQuvve::MANQA)
				for (const TArray<FVector2D> *L : { &Q.Noqte, &Q.Yol })
					for (const FVector2D &P : *L) Nq.Add(X->Dn(P, 0));
		HYw = E().Yon + 180, HPt = -50;
		const FRotator R(HPt, HYw, 0);
		const double F = Ol.X / 2 / FMath::Tan(FMath::DegreesToRadians(FOV / 2.0));
		const FBox2D Sh(FVector2D(480, 90), FVector2D(Ol.X - 520, Ol.Y - 170)); // panellərdən boş qalan yer
		FVector2D M = E().H;
		for (double Uz = 800; Uz <= 3600; Uz *= 1.06) {
			FBox2D B(ForceInit);
			for (int32 T = 0; T < 4; T++) { // mərkəzi boş yerin ortasına gətir
				const FVector C = X->Dn(M, 0) - R.Vector() * Uz * METR;
				B = FBox2D(ForceInit);
				for (const FVector &P : Nq) {
					const FVector V = R.UnrotateVector(P - C);
					B += Ol / 2 + FVector2D(V.Y, -V.Z) / FMath::Max(V.X, 1000.0) * F;
				}
				const FVector2D Sp = B.GetCenter() - Sh.GetCenter();
				M += FVector2D(-Sp.Y / FMath::Sin(FMath::DegreesToRadians(-HPt)), Sp.X).GetRotated(HYw) * Uz / F;
			}
			HFq = M, HMs = Uz;
			if (Sh.IsInside(B)) break;
		}
	}
	/// Dünya nöqtəsi (sm) -> pəncərənin yerli nöqtəsi
	bool Ek(const FVector &P, const FVector2D &Ol, FVector2D &S) const {
		const FVector V = Kr.UnrotateVector(P - Kc);
		if (V.X < 500) return false;
		const double F = Ol.X / 2 / FMath::Tan(FMath::DegreesToRadians(FOV / 2.0));
		S = Ol / 2 + FVector2D(V.Y, -V.Z) / V.X * F;
		return true;
	}
	bool Ek(const FVector2D &Q, const FVector2D &Ol, FVector2D &S, double Ust = 0) const { const ADunya *X = D(); return X && Ek(X->Dn(Q, Ust), Ol, S); }
	/// Siçanın altındakı yer (Qarabağ koordinatı)
	bool Yerde(const FVector2D &S, const FVector2D &Ol, FVector2D &Q) const {
		const ADunya *X = D();
		if (!X) return false;
		const double F = Ol.X / 2 / FMath::Tan(FMath::DegreesToRadians(FOV / 2.0));
		const FVector Yn = Kr.RotateVector(FVector(1, (S.X - Ol.X / 2) / F, -(S.Y - Ol.Y / 2) / F).GetSafeNormal());
		FVector C;
		if (!FTorpaq::Al().Sua(FVector(Kc.X / METR + X->M0.X, Kc.Y / METR + X->M0.Y, Kc.Z / METR + X->H0), Yn, 14000, C)) return false;
		Q = FVector2D(C.X, C.Y);
		return true;
	}

	// ---------- kadr ----------
	virtual void Tick(const FGeometry &G, const double, const float DtF) override {
		const double Dt = FMath::Min(double(DtF), .1);
		const FVector2D Ol(G.GetLocalSize());
		if (!Gi.IsValid() || Ol.Y < 10) return;
		if (Hal == XERITE) {
			if (Xo <= 0) Xo = 2 * YARIM / Ol.Y * .98;
			FVector2D V((Bs.Contains(EKeys::D) || Bs.Contains(EKeys::Right)) - (Bs.Contains(EKeys::A) || Bs.Contains(EKeys::Left)), (Bs.Contains(EKeys::S) || Bs.Contains(EKeys::Down)) - (Bs.Contains(EKeys::W) || Bs.Contains(EKeys::Up)));
			Xm += V * Xo * 900 * Dt;
			XeriteHedd(Ol);
			return;
		}
		if (Hal == YUKLENIR) {
			if (!bSigdi) bSigdi = true, Sigdir(Ol), Ms = HMs * 2, Fq = HFq;
			KamYenile();
			if (D() && D()->Hazirdir()) {
				Hal = PLAN;
				Paneller();
				UE_LOG(LogTaktiki, Display, TEXT("PLAN: ərazi hazırdır"));
			}
			return;
		}
		// plan
		FVector2D V((Bs.Contains(EKeys::W) || Bs.Contains(EKeys::Up)) - (Bs.Contains(EKeys::S) || Bs.Contains(EKeys::Down)), (Bs.Contains(EKeys::D) || Bs.Contains(EKeys::Right)) - (Bs.Contains(EKeys::A) || Bs.Contains(EKeys::Left)));
		if (!V.IsZero()) HFq += V.GetRotated(Yw) * HMs * .9 * Dt;
		HYw += (Bs.Contains(EKeys::E) - Bs.Contains(EKeys::Q)) * 70 * Dt;
		const FVector2D Md = E().Mk;
		HFq = FVector2D(FMath::Clamp(HFq.X, Md.X - 2500, Md.X + 2500), FMath::Clamp(HFq.Y, Md.Y - 2500, Md.Y + 2500));
		const double A = 1 - FMath::Exp(-Dt * 9);
		if (Sur != GEZ) Fq = FMath::Lerp(Fq, HFq, A);
		Ms = FMath::Exp(FMath::Lerp(FMath::Loge(Ms), FMath::Loge(HMs), A));
		Yw += FMath::FindDeltaAngleDegrees(Yw, HYw) * A;
		Pt = FMath::Lerp(Pt, HPt, A);
		KamYenile();
		// yol dəyişibsə, sürükləmə bitəndə və ya arada bir yenidən tapılır
		if (bYolLazim && (YolT -= Dt) <= 0 && E().Biz.IsValidIndex(Qs)) {
			bYolLazim = false;
			Emeliyyat::YolYenile(E(), E().Biz[Qs]);
			Izler.Remove(Qs);
			if (Sur != NOQTE) Deyisdi();
		}
		if (bSim && Sim.IsReady()) {
			bSim = false;
			Nt = MakeShared<Emeliyyat::FNetice>(Sim.Get());
			bKohne = SimT >= 0;
			UE_LOG(LogTaktiki, Display, TEXT("PLAN: simulyasiya: uğur %.0f%%, itki %.1f, texnika %.1f, düşmən %.1f, %.0f s, kadr %d"), Nt->Ehtimal * 100, Nt->Itki, Nt->ItkiTex, Nt->DusmenItki, Nt->Vaxt, Nt->Kadr.Num());
			Paneller();
		}
		if (SimT >= 0 && !bSim && Sur != NOQTE && (SimT -= Dt) < 0) {
			SimT = -1;
			bSim = true;
			Sim = Async(EAsyncExecution::ThreadPool, [X = E()] { return Emeliyyat::Simulyasiya(X); });
		}
		if (bOynat) {
			Ot += Dt * Srt;
			if (Ot >= Son()) Ot = Son(), Oynat(false);
		}
	}
	void XeriteHedd(const FVector2D &Ol) {
		const double En = 2 * YARIM / Ol.Y * 1.02;
		Xo = FMath::Clamp(Xo, 7.0, En);
		const FVector2D Yr(FMath::Max(YARIM - Ol.X * Xo / 2, 0.0), FMath::Max(YARIM - Ol.Y * Xo / 2, 0.0));
		Xm = FVector2D(FMath::Clamp(Xm.X, -Yr.X, Yr.X), FMath::Clamp(Xm.Y, -Yr.Y, Yr.Y));
	}
	FVector2D Xek(const FVector2D &P, const FVector2D &Ol) const { return (P - Xm) / Xo + Ol / 2; }

	// ---------- çəkiliş ----------
	virtual int32 OnPaint(const FPaintArgs &Args, const FGeometry &G, const FSlateRect &Cl, FSlateWindowElementList &O, int32 L, const FWidgetStyle &St, bool bEn) const override {
		const FVector2D Ol(G.GetLocalSize());
		FVereq V{ O, G, L };
		if (Hal == XERITE) XeriteCek(V, Ol);
		else if (Hal == YUKLENIR) {
			V.Qutu(FVector2D::ZeroVector, Ol, Qara);
			V.L++;
			const double P = D() ? D()->Pay() : 0;
			V.Yaz(E().Ad, FVector2D(110, Ol.Y - 250), 64, Ag, 0, true);
			V.Yaz(TEXT("Ərazi hazırlanır: relyef, yollar, binalar, meşə"), FVector2D(113, Ol.Y - 160), 20, Boz);
			V.Qutu(FVector2D(113, Ol.Y - 118), FVector2D(520, 5), FLinearColor(1, 1, 1, .12f));
			V.Qutu(FVector2D(113, Ol.Y - 118), FVector2D(520 * P, 5), Vurgu);
		} else {
			PlanCek(V, Ol);
		}
		return SCompoundWidget::OnPaint(Args, G, Cl, O, V.L + 4, St, bEn);
	}
	void XeriteCek(FVereq &V, const FVector2D &Ol) const {
		V.Qutu(FVector2D::ZeroVector, Ol, FLinearColor(.006f, .009f, .010f));
		if (Xo <= 0) return;
		V.L++;
		if (Peyk) V.Qutu(Xek(FVector2D(-YARIM, -YARIM), Ol), FVector2D(2 * YARIM / Xo, 2 * YARIM / Xo), FLinearColor(.80f, .82f, .80f), Peyk.Get());
		V.L++;
		// kilometr toru
		const double Ad = Xo > 60 ? 20000 : Xo > 25 ? 10000 : 5000;
		for (double X = -YARIM; X <= YARIM; X += Ad) {
			V.Xett(Xek(FVector2D(X, -YARIM), Ol), Xek(FVector2D(X, YARIM), Ol), FLinearColor(0, 0, 0, .22f), 1);
			V.Xett(Xek(FVector2D(-YARIM, X), Ol), Xek(FVector2D(YARIM, X), Ol), FLinearColor(0, 0, 0, .22f), 1);
		}
		V.L++;
		// yaşayış yerləri və zirvələr: üst-üstə düşən adlar atılır
		TArray<FBox2D> Dolu;
		for (int32 I = 0; I < Emeliyyat::Kataloq().Num(); I++) {
			const FVector2D S = Xek(YerP(I), Ol), B = Olcu(Emeliyyat::Kataloq()[I].Ad, Sr(16, true));
			Dolu.Add(FBox2D(S + FVector2D(-10, -12), S + FVector2D(18 + B.X, 12)));
		}
		for (int32 Nv = 0; Nv <= int32(EYer::Asirim); Nv++) {
			const bool bKn = Nv >= 2;
			if ((Nv == 2 && Xo > 62) || (Nv == 3 && Xo > 24) || (Nv == 4) || (Nv >= 5 && Xo > 70)) continue;
			for (const FYerAdi &A : FTorpaq::Al().Ad) {
				if (int32(A.Nov) != Nv) continue;
				const FVector2D S = Xek(A.P, Ol);
				if (S.X < -50 || S.Y < -20 || S.X > Ol.X + 20 || S.Y > Ol.Y + 20) continue;
				const double Px = Nv == 0 ? 19 : Nv == 1 ? 16 : 13;
				const FString Yz = Nv >= 5 ? FString::Printf(TEXT("%s %.0f"), *A.Ad, A.Y) : A.Ad;
				const FBox2D Bx(S + FVector2D(-4, -Px * .7), S + FVector2D(10 + Olcu(Yz, Sr(Px, !bKn)).X, Px * .7));
				bool b = true;
				for (const FBox2D &Q : Dolu) b &= !Q.Intersect(Bx);
				if (!b) continue;
				Dolu.Add(Bx);
				if (Nv >= 5) V.Xett({ FVector2f(S + FVector2D(-5, 4)), FVector2f(S + FVector2D(0, -5)), FVector2f(S + FVector2D(5, 4)), FVector2f(S + FVector2D(-5, 4)) }, FLinearColor(.95f, .90f, .75f), 1.5);
				else V.Noqte(S, bKn ? 2.2 : 3.6, FLinearColor(1, 1, 1, .9f));
				V.Yaz(Yz, S + FVector2D(9, -Px * .68), Px, Nv >= 5 ? FLinearColor(.95f, .90f, .75f, .9f) : bKn ? FLinearColor(.9f, .9f, .9f, .85f) : FLinearColor::White, 0, !bKn);
			}
		}
		V.L++;
		for (int32 I = 0; I < Emeliyyat::Kataloq().Num(); I++) {
			const FVector2D S = Xek(YerP(I), Ol);
			const bool bS = I == Sec, bU = FVector2D::Distance(S, Sican) < 18;
			V.Noqte(S, bS || bU ? 11 : 8, FLinearColor(0, 0, 0, .75f));
			V.Noqte(S, bS || bU ? 8 : 5.5, Vurgu);
			if (bS) V.Cevre(S, 17, Vurgu, 2.5);
			V.Yaz(Emeliyyat::Kataloq()[I].Ad, S + FVector2D(15, -11), 16, bS || bU ? FLinearColor(1, .75f, .35f) : Vurgu, 0, true);
		}
		if (bSerbest) {
			const FVector2D S = Xek(SerP, Ol);
			V.Cevre(S, 15, BizA, 3), V.Noqte(S, 4, BizA);
			V.Yaz(TEXT("öz əməliyyatın"), S + FVector2D(21, -11), 16, BizA, 0, true);
		}
		// miqyas
		double Mq = 1000;
		for (const double X : { 1000.0, 2000.0, 5000.0, 10000.0, 20000.0 })
			if (X / Xo < 190) Mq = X;
		const FVector2D A(40, Ol.Y - 40);
		V.Xett({ FVector2f(A + FVector2D(0, -6)), FVector2f(A), FVector2f(A + FVector2D(Mq / Xo, 0)), FVector2f(A + FVector2D(Mq / Xo, -6)) }, Ag, 2);
		V.Yaz(FString::Printf(TEXT("%.0f km"), Mq / 1000), A + FVector2D(Mq / Xo + 10, -12), 15, Ag);
	}
	/// Yerin üstü ilə gedən xətt: nöqtələr 15 m-dən bir relyefə oturur
	TArray<FVector> Iz(const TArray<FVector2D> &P, double Ust = 1.5) const {
		TArray<FVector> R;
		const ADunya *X = D();
		if (!X) return R;
		for (int32 I = 1; I < P.Num(); I++) {
			const int32 N = FMath::Max(1, FMath::CeilToInt(FVector2D::Distance(P[I - 1], P[I]) / 15));
			for (int32 J = I == 1 ? 0 : 1; J <= N; J++) R.Add(X->Dn(FMath::Lerp(P[I - 1], P[I], double(J) / N), Ust));
		}
		return R;
	}
	void Izle(FVereq &V, const FVector2D &Ol, const TArray<FVector> &P, const FLinearColor &C, double En, int32 Qir = 0) const { ///< Qir: qırıq xətt, neçə nöqtədən bir
		TArray<FVector2f> L;
		for (int32 I = 0; I <= P.Num(); I++) {
			FVector2D S;
			const bool b = P.IsValidIndex(I) && Ek(P[I], Ol, S) && !(Qir && (I / Qir) % 2);
			if (b) L.Add(FVector2f(S));
			if (!b || I == P.Num()) V.Xett(L, C, En), L.Reset();
		}
	}
	void YerDaire(FVereq &V, const FVector2D &Ol, const FVector2D &M, double R, const FLinearColor &C, double En, int32 Qir = 0) const {
		TArray<FVector2D> P;
		for (int32 I = 0; I <= 48; I++) P.Add(M + Vek(I * 7.5) * R);
		Izle(V, Ol, Iz(P), C, En, Qir);
	}
	/// Yerdən qalxan nişan: dirək və adlı lövhə. Qaytarır: lövhənin qutusu
	FBox2D Nisan(FVereq &V, const FVector2D &Ol, const FVector2D &Q, const FString &Ad, const FLinearColor &C, bool bSecili = false, double Gc = -1, double Ust = 0) const {
		FVector2D S, U;
		if (!Ek(Q, Ol, S, 0) || !Ek(Q, Ol, U, Ust + Ms * .018)) return FBox2D(ForceInit);
		const FSlateFontInfo F = Sr(14, true);
		const double En = Olcu(Ad, F).X + 14;
		V.Xett(S, U, Sol(C, .9), 2);
		V.Noqte(S, 3.5, C);
		FVector2D P(U.X - En / 2, U.Y - 24);
		for (int32 I = 0; I < 7; I++) { // dolu yerdədirsə bir pillə yuxarı
			const FBox2D Bx(P - FVector2D(1, 1), P + FVector2D(En + 1, 27));
			const FBox2D *Dl = Lov.FindByPredicate([&](const FBox2D &Q_) { return Q_.Intersect(Bx); });
			if (!Dl) break;
			P.Y = Dl->Min.Y - 30;
		}
		Lov.Add(FBox2D(P, P + FVector2D(En, 27)));
		if (P.Y + 24 < U.Y - 1) V.Xett(U, FVector2D(U.X, P.Y + 24), Sol(C, .9), 2);
		if (bSecili) V.Qutu(P - FVector2D(2, 2), FVector2D(En + 4, 27), Vurgu);
		V.Qutu(P, FVector2D(En, 23), FLinearColor(C.R * .62f, C.G * .62f, C.B * .62f, .95f));
		if (Gc >= 0) V.Qutu(P + FVector2D(0, 23), FVector2D(En, 4), FLinearColor(0, 0, 0, .7f)), V.Qutu(P + FVector2D(0, 23), FVector2D(En * Gc, 4), Gc > .5 ? Yasil : Vurgu);
		V.Yaz(Ad, FVector2D(P.X + En / 2, P.Y + 2), 14, FLinearColor::White, 1, true);
		return FBox2D(P, P + FVector2D(En, 24));
	}
	void PlanCek(FVereq &V, const FVector2D &Ol) const {
		const FEmr &X = E();
		Lov.Reset(), BizLov.Reset();
		// döyüş sahəsi
		const double Sh = Emeliyyat::SAHE;
		Izle(V, Ol, Iz({ X.Mk + FVector2D(-Sh, -Sh), X.Mk + FVector2D(Sh, -Sh), X.Mk + FVector2D(Sh, Sh), X.Mk + FVector2D(-Sh, Sh), X.Mk + FVector2D(-Sh, -Sh) }), FLinearColor(1, 1, 1, .30f), 1.5, 2);
		YerDaire(V, Ol, X.H, X.R, Vurgu, 3);
		const int32 Kd = bGoster && Nt ? FMath::Clamp(int32(Ot / Emeliyyat::FNetice::KADR), 0, FMath::Max(Nt->Kadr.Num() - 1, 0)) : -1;
		const Emeliyyat::FKadr *K0 = Kd >= 0 && Nt->Kadr.IsValidIndex(Kd) ? &Nt->Kadr[Kd] : nullptr, *K1 = K0 && Nt->Kadr.IsValidIndex(Kd + 1) ? &Nt->Kadr[Kd + 1] : K0;
		const double Ku = K0 ? FMath::Frac(Ot / Emeliyyat::FNetice::KADR) : 0;
		V.L++;
		// bizim yollar
		int32 Ys = 0; // yerüstü qüvvənin kadrdakı sırası
		TArray<int32> Sr_;
		for (int32 I = 0; I < X.Biz.Num(); I++) Sr_.Add(!QuvveT(X.Biz[I].Nov).bHava && X.Biz[I].Noqte.Num() ? Ys++ : -1);
		for (int32 I = 0; I < X.Biz.Num(); I++) {
			const FQuvve &Q = X.Biz[I];
			if (!Q.Noqte.Num()) continue;
			const FLinearColor C = Reng(Q.Nov);
			const bool b = I == Qs;
			const double A = K0 ? .35 : Qs >= 0 && !b ? .45 : 1;
			if (QuvveT(Q.Nov).bHava) {
				const FVector2D H = Q.Noqte.Last();
				if (Q.Nov == EQuvve::TOPCU) {
					YerDaire(V, Ol, H, 30, Sol(C, A), 2);
				} else if (Q.Nov == EQuvve::RSZO) {
					YerDaire(V, Ol, H, 75, Sol(C, A), 2);
					if (b) YerDaire(V, Ol, H, 200, Sol(DusmenA, .6), 1.5); // öz adamlarımız üçün təhlükəli sahə
				} else if (Q.Nov == EQuvve::PUA) {
					YerDaire(V, Ol, H, 60, Sol(C, A), 2);
				} else { // yaxınlaşma istiqaməti
					const FVector2D Y = Vek(X.Yon + (Q.Nov == EQuvve::SU25 ? 15 : -8));
					Izle(V, Ol, Iz({ H + Y * 900, H + Y * 25 }, 25), Sol(C, A), b ? 4 : 2.5, 3);
					YerDaire(V, Ol, H, 25, Sol(C, A), 2);
				}
				continue;
			}
			const TArray<FVector> *P = Izler.Find(I);
			if (!P) P = &const_cast<SPlanlama *>(this)->Izler.Add(I, Iz(Q.Yol.Num() > 1 ? Q.Yol : Q.Noqte));
			const bool bYx = Q.Noqte.Num() > 1 && Q.Yol.Num() < 2; // yol tapılmayıb
			Izle(V, Ol, *P, Sol(FLinearColor(0, 0, 0), A * .55), b ? 8 : 5.5);
			Izle(V, Ol, *P, Sol(bYx ? DusmenA : C, A), b ? 4.5 : 3, bYx ? 2 : 0);
			if (P->Num() > 2) { // ox
				FVector2D S0, S1;
				if (Ek(P->Last(1), Ol, S0) && Ek(P->Last(), Ol, S1)) {
					const FVector2D Yn = (S1 - S0).GetSafeNormal();
					V.Xett({ FVector2f(S1 - Yn.GetRotated(28) * 15), FVector2f(S1), FVector2f(S1 - Yn.GetRotated(-28) * 15) }, Sol(C, A), b ? 4.5 : 3);
				}
			}
			if (Q.Daxil != EDaxil::PIYADA) { // desantın gəlişi
				const FVector2D Yn = Vek(X.Yon);
				Izle(V, Ol, Iz({ Q.Noqte[0] + Yn * 900, Q.Noqte[0] + Yn * 20 }, 30), Sol(FLinearColor(.62f, .52f, 1), A), 2.5, 2);
				YerDaire(V, Ol, Q.Noqte[0], Q.Daxil == EDaxil::HELI ? 15 : 40, Sol(FLinearColor(.62f, .52f, 1), A), 2.5);
			}
		}
		V.L++;
		// düşmən
		for (int32 I = 0; I < X.Dus.Num(); I++) {
			const FDusmenQ &Q = X.Dus[I];
			if (!Q.bBelli && !K0) continue;
			const int32 J = Ys + I;
			const double Gc = K0 && K0->Guc.IsValidIndex(J) ? K0->Guc[J] : 1;
			if (Q.Marsrut.Num() > 1 && !K0) Izle(V, Ol, Iz(Q.Marsrut), Sol(Dusmen, .6), 1.5, 2);
			Nisan(V, Ol, Q.P, FString(DusmenT2(Q.Nov).Qisa) + (Q.Say > 1 && Q.Nov < EDusmen::TANK ? FString::Printf(TEXT(" ×%d"), Q.Say) : FString()), Gc <= 0 ? FLinearColor(.25f, .25f, .25f) : Q.bBelli ? Dusmen : FLinearColor(.55f, .20f, .16f), false, K0 ? Gc : -1);
		}
		FVector2D Hs;
		if (Ek(X.H, Ol, Hs)) V.Romb(Hs, 9, Vurgu, 3), V.Yaz(X.bSizma ? TEXT("düşmən qarnizonu") : TEXT("hədəf"), Hs + FVector2D(0, 12), 14, Vurgu, 1, true);
		if (X.bSizma) { // qurğular kəndin ətrafındadır, yerləri bilinmir
			YerDaire(V, Ol, X.H, 300, Sol(Vurgu, .45), 2);
			if (Ek(X.Mus, Ol, Hs)) V.Romb(Hs, 8, Yasil, 3), V.Yaz(TEXT("müşahidə nöqtəsi"), Hs + FVector2D(0, 12), 14, Yasil, 1, true);
			if (Ek(X.Cix, Ol, Hs)) V.Romb(Hs, 8, Yasil, 3), V.Yaz(TEXT("çıxış, helikopter"), Hs + FVector2D(0, 12), 14, Yasil, 1, true);
		}
		V.L++;
		// bizim nişanlar və tutacaqlar
		for (int32 I = 0; I < X.Biz.Num(); I++) {
			const FQuvve &Q = X.Biz[I];
			if (!Q.Noqte.Num()) continue;
			const FLinearColor C = Reng(Q.Nov);
			const FString Ad = QuvveT(Q.Nov).Qisa;
			if (K0) {
				const int32 J = Sr_[I];
				if (J < 0 || !K0->P.IsValidIndex(J)) continue;
				const double Gc = K0->Guc[J];
				if (Gc < 0) { // hələ tərpənməyib
					Nisan(V, Ol, FVector2D(K0->P[J]), Ad, Sol(C, .6));
					continue;
				}
				Nisan(V, Ol, FMath::Lerp(FVector2D(K0->P[J]), FVector2D(K1->P[J]), Ku), Ad, Gc <= 0 ? FLinearColor(.25f, .25f, .25f) : C, false, Gc);
				continue;
			}
			const FString Vx = Q.T0 > 0 ? FString::Printf(TEXT("  %d:%02d"), int32(Q.T0) / 60, int32(Q.T0) % 60) : FString();
			BizLov.Add(I, Nisan(V, Ol, Q.Noqte[0], Ad + Vx, C, I == Qs));
			for (int32 N = 1; N < Q.Noqte.Num(); N++) {
				FVector2D S;
				if (!Ek(Q.Noqte[N], Ol, S, 1.5)) continue;
				const bool bU = FVector2D::Distance(S, Sican) < 15;
				V.Noqte(S, bU ? 10 : I == Qs ? 8 : 6, FLinearColor(0, 0, 0, .8f));
				V.Noqte(S, bU ? 7.5 : I == Qs ? 5.5 : 4, C);
			}
		}
		V.L++;
		if (K0) HadiseCek(V, Ol);
	}
	void HadiseCek(FVereq &V, const FVector2D &Ol) const {
		const double Sn = FMath::Max(Srt, 4.0); // ekranda bir saniyə neçə oyun saniyəsidir
		FString Son_[5];
		int32 Nx = 0;
		for (const Emeliyyat::FHadise &H : Nt->Hadise) {
			const double T = Ot - H.T;
			if (T < 0) continue;
			FVector2D A, B;
			if (H.Nov == 0 && T < Sn * .30) {
				if (Ek(FVector2D(H.A), Ol, A, 3) && Ek(FVector2D(H.B), Ol, B, 2)) V.Xett(A, B, FLinearColor(1, .85f, .35f, float(1 - T / (Sn * .30))), 2);
			} else if (H.Nov == 1 && T < Sn * .8) {
				const double U = T / (Sn * .8);
				if (Ek(FVector2D(H.B), Ol, B, 2)) V.Noqte(B, 6 + 16 * U, FLinearColor(1, float(.75 - .5 * U), .12f, float(.9 * (1 - U))));
			} else if (H.Nov == 2 && T < 24) {
				const double U = T / 24;
				if (const FVector2D P = FMath::Lerp(FVector2D(H.A), FVector2D(H.B), FMath::Min(U * 1.1, 1.0)); Ek(P, Ol, B)) Nisan(V, Ol, P, H.S, FLinearColor(.62f, .52f, 1), false, -1, 70);
			} else if (H.Nov == 3) {
				if (T < Sn * 2.5 && Ek(FVector2D(H.A), Ol, A, 4)) V.Yaz(H.S, A + FVector2D(0, -64 - 14 * T / Sn), 15, Sol(Ag, 1 - T / (Sn * 2.5)), 1, true);
				for (int32 I = 4; I > 0; I--) Son_[I] = Son_[I - 1];
				Son_[0] = FString::Printf(TEXT("%d:%02d   %s"), int32(H.T) / 60, int32(H.T) % 60, *H.S);
				Nx++;
			}
		}
		for (int32 I = 0; I < FMath::Min(Nx, 5); I++) V.Yaz(Son_[I], FVector2D(Ol.X / 2 - 260, 34 + I * 26), 17, Sol(Ag, 1 - I * .17), 0, I == 0);
	}

	// ---------- siçan və klaviatura ----------
	bool Panelde(const FPointerEvent &Ev) const {
		for (const auto &X : Pn)
			if (X && X->GetCachedGeometry().IsUnderLocation(Ev.GetScreenSpacePosition())) return true;
		return false;
	}
	/// Siçanın altındakı nöqtə: qüvvə və nöqtənin sırası
	bool Tut(const FVector2D &M, const FVector2D &Ol, int32 &Q, int32 &N) const {
		double En = 17;
		bool b = false;
		for (int32 I = 0; I < E().Biz.Num(); I++) {
			const FQuvve &X = E().Biz[I];
			for (int32 J = 0; J < X.Noqte.Num(); J++) {
				FVector2D S;
				if (!Ek(X.Noqte[J], Ol, S, 1)) continue;
				double Mf = FVector2D::Distance(S, M) - (I == Qs ? 5 : 0);
				if (const FBox2D *L = J ? nullptr : BizLov.Find(I); L && L->bIsValid && L->IsInside(M)) Mf = FMath::Min(Mf, 3.0); // lövhənin özü
				if (Mf < En) En = Mf, Q = I, N = J, b = true;
			}
		}
		return b;
	}
	virtual FReply OnMouseButtonDown(const FGeometry &G, const FPointerEvent &Ev) override {
		FReply Cv = FReply::Handled().SetUserFocus(AsShared(), EFocusCause::Mouse);
		if (Panelde(Ev) || Hal == YUKLENIR) return Cv;
		const FVector2D M(G.AbsoluteToLocal(Ev.GetScreenSpacePosition())), Ol(G.GetLocalSize());
		const bool bSag = Ev.GetEffectingButton() == EKeys::RightMouseButton;
		SonM = M;
		SurM = 0;
		if (Hal == XERITE) {
			Sur = XGEZ;
			return Cv.CaptureMouse(AsShared());
		}
		int32 Q = -1, N = -1;
		if (!bGoster && Tut(M, Ol, Q, N)) {
			if (bSag) { // ara nöqtəni sil
				if (N > 0 && N < E().Biz[Q].Noqte.Num() - 1) {
					E().Biz[Q].Noqte.RemoveAt(N);
					Qs = Q;
					Emeliyyat::YolYenile(E(), E().Biz[Q]);
					Izler.Remove(Q);
					Sesli(.8);
					Deyisdi();
				}
				return Cv;
			}
			if (Qs != Q) Qs = Q, Paneller();
			Sur = NOQTE, SurN = N;
			Sesli(1.3);
			return Cv.CaptureMouse(AsShared());
		}
		if (!bSag && !bGoster && E().Biz.IsValidIndex(Qs) && !QuvveT(E().Biz[Qs].Nov).bHava) { // yolun üstü: yeni nöqtə
			if (const TArray<FVector> *P = Izler.Find(Qs)) {
				double En = 9, Yr = -1;
				for (int32 I = 1; I < P->Num(); I++) {
					FVector2D A, B;
					if (Ek((*P)[I - 1], Ol, A) && Ek((*P)[I], Ol, B))
						if (const double U = FMath::PointDistToSegment(FVector(M, 0), FVector(A, 0), FVector(B, 0)); U < En) En = U, Yr = I;
				}
				FVector2D Yn;
				if (Yr > 0 && Yerde(M, Ol, Yn)) {
					FQuvve &X = E().Biz[Qs];
					int32 Ss = X.Noqte.Num() - 1; // hansı nöqtələrin arasında: yolda ardıcıllığa görə
					const ADunya *Dn = D();
					for (int32 J = 1; J < X.Noqte.Num(); J++) {
						int32 Yk = 0;
						double Ey = 1e18;
						for (int32 I = 0; I < P->Num(); I++)
							if (const double U = FVector::DistSquared2D((*P)[I], Dn->Dn(X.Noqte[J])); U < Ey) Ey = U, Yk = I;
						if (Yk >= Yr) {
							Ss = J;
							break;
						}
					}
					X.Noqte.Insert(Yn, Ss);
					Sur = NOQTE, SurN = Ss;
					return Cv.CaptureMouse(AsShared());
				}
			}
		}
		Sur = bSag ? FIRLA : GEZ;
		if (Sur == GEZ && !Yerde(M, Ol, TutQ)) Sur = FIRLA;
		return Cv.CaptureMouse(AsShared());
	}
	virtual FReply OnMouseMove(const FGeometry &G, const FPointerEvent &Ev) override {
		const FVector2D M(G.AbsoluteToLocal(Ev.GetScreenSpacePosition())), Ol(G.GetLocalSize()), Dl = M - SonM;
		Sican = Panelde(Ev) ? FVector2D(-100, -100) : M;
		if (Sur == YOX) return FReply::Unhandled();
		SonM = M;
		SurM += Dl.Size();
		if (Sur == XGEZ) {
			if (SurM > 5) Xm -= Dl * Xo, XeriteHedd(Ol);
		} else if (Sur == FIRLA) {
			HYw += Dl.X * .22;
			HPt = FMath::Clamp(HPt - Dl.Y * .16, -86.0, -14.0);
		} else if (Sur == GEZ) { // tutulan yer siçanın altında qalır
			if (FVector2D Q; SurM > 3 && Yerde(M, Ol, Q) && FVector2D::Distance(Q, TutQ) < 4000) Fq += (TutQ - Q).GetClampedToMaxSize(400), HFq = Fq, KamYenile();
		} else if (Sur == NOQTE && E().Biz.IsValidIndex(Qs) && SurM > 3) {
			FQuvve &X = E().Biz[Qs];
			if (FVector2D Q; X.Noqte.IsValidIndex(SurN) && Yerde(M, Ol, Q)) {
				const double Hd = QuvveT(X.Nov).bHava || (X.Nov != EQuvve::DESTE && X.Nov != EQuvve::MANQA) ? 2400 : Emeliyyat::SAHE - 6;
				X.Noqte[SurN] = FVector2D(FMath::Clamp(Q.X, E().Mk.X - Hd, E().Mk.X + Hd), FMath::Clamp(Q.Y, E().Mk.Y - Hd, E().Mk.Y + Hd));
				if (!bYolLazim) YolT = .18;
				bYolLazim = true;
				bKohne = true;
			}
		}
		return FReply::Handled();
	}
	virtual FReply OnMouseButtonUp(const FGeometry &G, const FPointerEvent &) override {
		const ESur S = Sur;
		Sur = YOX;
		if (S == YOX) return FReply::Unhandled();
		const FVector2D Ol(G.GetLocalSize());
		if (S == XGEZ && SurM <= 5) { // xəritəyə basılıb
			int32 En = -1;
			double Mf = 24;
			for (int32 I = 0; I < Emeliyyat::Kataloq().Num(); I++) {
				const FVector2D P = Xek(YerP(I), Ol);
				const double A = FMath::Min(FVector2D::Distance(P, SonM), SonM.X > P.X && SonM.X < P.X + 30 + Olcu(Emeliyyat::Kataloq()[I].Ad, Sr(16, true)).X && FMath::Abs(SonM.Y - P.Y) < 12 ? 10.0 : 1e9);
				if (A < Mf) Mf = A, En = I;
			}
			YerSec(En, (SonM - Ol / 2) * Xo + Xm);
		} else if (S == NOQTE) {
			YolT = 0;
			bYolLazim = true;
			SimT = .2;
			if (SurM <= 3) bYolLazim = false;
		} else if (S == GEZ && SurM <= 3 && Qs >= 0) {
			Qs = -1;
			Paneller();
		}
		return FReply::Handled().ReleaseMouseCapture();
	}
	void YerSec(int32 I, const FVector2D &P) {
		Xeta.Reset();
		Sec = I;
		bSerbest = I < 0;
		SerP = P;
		if (I >= 0) Gun = bSizma ? EGun::Gece : Emeliyyat::Kataloq()[I].Gun, Guc = Emeliyyat::Kataloq()[I].Guc;
		Sesli();
		Paneller();
	}
	virtual FReply OnMouseWheel(const FGeometry &G, const FPointerEvent &Ev) override {
		if (Panelde(Ev)) return FReply::Unhandled();
		const FVector2D M(G.AbsoluteToLocal(Ev.GetScreenSpacePosition())), Ol(G.GetLocalSize());
		const double Km = FMath::Pow(1.22, -double(Ev.GetWheelDelta()));
		if (Hal == XERITE) { // siçanın altındakı yer yerində qalır
			const FVector2D P = (M - Ol / 2) * Xo + Xm;
			Xo *= Km;
			XeriteHedd(Ol);
			Xm = P - (M - Ol / 2) * Xo;
			XeriteHedd(Ol);
		} else {
			HMs = FMath::Clamp(HMs * Km, 120.0, 5000.0);
		}
		return FReply::Handled();
	}
	virtual FReply OnKeyDown(const FGeometry &, const FKeyEvent &Ev) override {
		const FKey Kk = Ev.GetKey();
		if (Kk == EKeys::Escape) {
			if (Hal == PLAN && bGoster) bGoster = bOynat = false, Paneller();
			else if (Hal == PLAN) Gi->Planla();
			else if (Hal == XERITE) Gi->AnaMenyu();
			return FReply::Handled();
		}
		if (Hal == PLAN && Kk == EKeys::Delete && Qs >= 0) Sil(Qs);
		else if (Hal == PLAN && (Kk == EKeys::Home || Kk == EKeys::F)) Sigdir(FVector2D(GetCachedGeometry().GetLocalSize()));
		else if (Hal == PLAN && Kk == EKeys::SpaceBar) bGoster ? Oynat(!bOynat) : Goster();
		else if (Kk == EKeys::Enter && Hal == XERITE) Yarat();
		Bs.Add(Kk);
		return FReply::Handled();
	}
	virtual FReply OnKeyUp(const FGeometry &, const FKeyEvent &Ev) override {
		Bs.Remove(Ev.GetKey());
		return FReply::Handled();
	}
	virtual void OnFocusLost(const FFocusEvent &) override { Bs.Reset(); }

public:
	FString Emr_(const FString &S) {
		FString A, B;
		if (!S.Split(TEXT(" "), &A, &B)) A = S;
		const double X = FCString::Atod(*B);
		if (A == TEXT("yenilə")) Bs.Reset(), Paneller();
		else if (A == TEXT("yer")) YerSec(int32(X), FVector2D::ZeroVector);
		else if (A == TEXT("nöqtə")) {
			FString C, Z;
			B.Split(TEXT(" "), &C, &Z);
			YerSec(-1, FVector2D(FCString::Atod(*C), FCString::Atod(*Z)));
		} else if (A == TEXT("yaxın")) Xo = X, Xm = Sec >= 0 ? YerP(Sec) : SerP;
		else if (A == TEXT("növ")) Gi->bKesf = bSizma = X > 0, Gun = bSizma ? EGun::Gece : Gun, Paneller();
		else if (A == TEXT("planla")) Yarat();
		else if (A == TEXT("hazır?")) return Hal == PLAN && Nt && !bKohne && !bSim && D()->Sakit() && FMath::Abs(Ms - HMs) < 5 ? TEXT("1") : TEXT("0");
		else if (A == TEXT("göstər")) Goster();
		else if (A == TEXT("vaxt")) Oynat(false), Ot = X;
		else if (A == TEXT("elave")) Elave(EQuvve(int32(X)));
		else if (A == TEXT("sec")) Qs = int32(X), Paneller();
		else if (A == TEXT("daxil")) Daxil(0, EDaxil(int32(X)));
		else if (A == TEXT("məsafə")) HMs = X;
		else if (A == TEXT("sığdır")) Sigdir(FVector2D(GetCachedGeometry().GetLocalSize()));
		else if (A == TEXT("meyl")) HPt = X;
		else if (A == TEXT("uğur")) return Nt ? FString::Printf(TEXT("%.3f"), Nt->Ehtimal) : FString();
		else if (A == TEXT("səhv")) { FString Ny; return Duzgundur(&Ny) ? FString() : Ny; }
		else if (A == TEXT("nişan")) { // əməliyyatın nişanı ekranda (mütləq koordinat)
			const FGeometry &G = GetCachedGeometry();
			const FVector2D Q(G.LocalToAbsolute(Xek(YerP(int32(X)), FVector2D(G.GetLocalSize()))));
			return FString::Printf(TEXT("%.1f %.1f"), Q.X, Q.Y);
		} else if (A == TEXT("hal")) return LexToString(int32(Hal));
		else if (A == TEXT("ekran")) { // qüvvənin nöqtəsi ekranda (mütləq koordinat): "ekran 0 1"
			FString C, Z;
			B.Split(TEXT(" "), &C, &Z);
			FVector2D Sn;
			const FGeometry &G = GetCachedGeometry();
			if (Ek(E().Biz[FCString::Atoi(*C)].Noqte[FCString::Atoi(*Z)], FVector2D(G.GetLocalSize()), Sn, 1)) {
				const FVector2D Q(G.LocalToAbsolute(Sn));
				return FString::Printf(TEXT("%.1f %.1f"), Q.X, Q.Y);
			}
		} else if (A == TEXT("döyüş")) Doyus();
		return FString();
	}
};

namespace Planlama {
TSharedRef<SWidget> Yarat(UTaktikiGi *Gi) {
	TSharedRef<SPlanlama> P = SNew(SPlanlama, Gi);
	SPlanlama::Cari = P;
	return P;
}
FString Emr(const FString &S) {
	const TSharedPtr<SPlanlama> P = SPlanlama::Cari.Pin();
	return P ? P->Emr_(S) : FString(TEXT("yoxdur"));
}
}
