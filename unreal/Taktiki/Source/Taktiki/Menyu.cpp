#include "Menyu.h"
#include "MenyuGorunus.h"
#include "Dunya.h"
#include "Planlama.h"

#include "HAL/PlatformApplicationMisc.h"
#include "Kanal.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/AssetManager.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Esger.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameUserSettings.h"
#include "Scalability.h"
#include "GameFramework/PlayerController.h"
#include "Gulle.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Engine/NetDriver.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Oyuncu.h"
#include "Sebeke.h"
#include "Ses.h"
#include "Styling/CoreStyle.h"
#include "TaktikiOyun.h"
#include "Vitrin.h"
#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateImageBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Containers/Ticker.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Widgets/Colors/SComplexGradient.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableText.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

FString Boyuk(const FString &S) {
	static const TCHAR *K = TEXT("iıəşğöüç"), *B = TEXT("İIƏŞĞÖÜÇ");
	FString R;
	for (const TCHAR C : S) {
		const TCHAR *P = FCString::Strchr(K, C);
		R.AppendChar(P && *P ? B[P - K] : FChar::ToUpper(C));
	}
	return R;
}

using namespace Gorunus;
namespace {
FString Ulduzlar(int32 N) {
	FString S;
	for (int32 I = 0; I < 3; I++) S += I < N ? TEXT("★") : TEXT("☆");
	return S;
}
} // namespace

class SMenyu : public SCompoundWidget {
public:
	SLATE_BEGIN_ARGS(SMenyu) {}
	SLATE_END_ARGS()
	void Construct(const FArguments &, UTaktikiGi *InG, EMenyu InS, EMenyu InOn) {
		Gi = InG;
		Sh = InS;
		On = InOn;
		Cur();
	}
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnMouseButtonDown(const FGeometry &, const FPointerEvent &) override { return FReply::Handled(); }
	virtual FReply OnKeyDown(const FGeometry &, const FKeyEvent &E) override {
		const FKey K = E.GetKey();
		if (K == EKeys::Escape) {
			if (Sh == EMenyu::FASILE) Gi->Ac(EMenyu::YOX);
			else if (Sh == EMenyu::SECIM) Gi->Ac(EMenyu::ANA);
			else if (Sh == EMenyu::SILAHXANA) Gi->Ac(Gi->SilahdanGeri);
			else if (Sh == EMenyu::ONLAYN) OnlaynCix();
			else if (Sh == EMenyu::AYAR) AyarCix();
			return FReply::Handled();
		}
		if (K == EKeys::Enter && Sh == EMenyu::SECIM) {
			Gi->Basla(Gi->Secilen);
			return FReply::Handled();
		}
		if (Sh == EMenyu::SECIM && (K == EKeys::Down || K == EKeys::Up)) {
			const int32 N = Ssenariler::Hami().Num();
			Sec((Gi->Secilen + (K == EKeys::Down ? 1 : N - 1)) % N);
			return FReply::Handled();
		}
		return FReply::Unhandled();
	}

private:
	TWeakObjectPtr<UTaktikiGi> Gi;
	EMenyu Sh = EMenyu::ANA, On = EMenyu::ANA;
	TArray<TSharedPtr<FSlateBrush>> Sekiller;

	ATaktikiOyun *Oyun() const { return ATaktikiOyun::Al(Gi.Get()); }
	void Sesli(double Tz = 1) const {
		if (Oyun()) Ses::Ui(Oyun(), TEXT("klik"), -10, Tz);
	}
	void Cur() {
		switch (Sh) {
			case EMenyu::ANA: ChildSlot[Ana()]; break;
			case EMenyu::SECIM: ChildSlot[Secim()]; break;
			case EMenyu::SILAHXANA: ChildSlot[Silahxana()]; break;
			case EMenyu::AYAR: ChildSlot[Ayar()]; break;
			case EMenyu::ONLAYN: ChildSlot[Onlayn()]; break;
			case EMenyu::FASILE: ChildSlot[Fasile()]; break;
			case EMenyu::NETICE: ChildSlot[Netice()]; break;
			default: ChildSlot[Yukle()]; break;
		}
	}
	void Sec(int32 I) {
		if (I == Gi->Secilen) return;
		Gi->Secilen = I;
		Gi->Silah.Reset();
		Sesli();
		Cur();
	}

	// --- hissələr ---
	/// Soldan sağa sönən qaranlıq
	TSharedRef<SWidget> Kolge(double En, double A) const {
		TArray<FLinearColor> C;
		for (int32 I = 0; I <= 8; I++) C.Add(FLinearColor(.003f, .005f, .005f, float(A * (1 - FMath::SmoothStep(.35, 1.0, I / 8.0)))));
		return SNew(SBox).WidthOverride(float(En))[SNew(SComplexGradient).GradientColors(C).Orientation(Orient_Vertical).HasAlphaBackground(false)];
	}
	TSharedRef<SWidget> Duyme(const FString &S, TFunction<void()> F, double Px = 26, bool bEsas = false, double En = 360) const {
		TSharedRef<SButton> B = SNew(SButton).ButtonStyle(&Bos()).ContentPadding(0).OnHovered_Lambda([this] { Sesli(1.5); }).OnClicked_Lambda([this, F] {
			Sesli();
			F();
			return FReply::Handled();
		});
		const TWeakPtr<SButton> Z = B;
		auto Us = [Z] { const auto P = Z.Pin(); return P && P->IsHovered(); };
		B->SetContent(SNew(SBox).WidthOverride(float(En))[
			SNew(SBorder).BorderImage(Ag1()).Padding(FMargin(20, 12)).BorderBackgroundColor_Lambda([=]() -> FSlateColor { return bEsas ? (Us() ? FLinearColor(1, .66f, .22f) : Vurgu) : (Us() ? SetirUst : Setir); })[
				SNew(STextBlock).Text(FText::FromString(S)).Font(Sr(Px, bEsas)).ColorAndOpacity_Lambda([=]() -> FSlateColor { return bEsas ? Qara : (Us() ? Vurgu : Ag); })]]);
		return B;
	}
	/// Yan-yana variantlar: seçilən vurğulanır
	TSharedRef<SWidget> Secenek(const TArray<FString> &V, int32 Cari, TFunction<void(int32)> F, double En = 0) {
		TSharedRef<SHorizontalBox> H = SNew(SHorizontalBox);
		for (int32 I = 0; I < V.Num(); I++) {
			TSharedRef<SButton> B = SNew(SButton).ButtonStyle(&Bos()).ContentPadding(0).OnClicked_Lambda([this, F, I] {
				Sesli();
				F(I);
				Cur();
				return FReply::Handled();
			});
			const TWeakPtr<SButton> Z = B;
			const bool b = I == Cari;
			B->SetContent(SNew(SBorder).BorderImage(Ag1()).Padding(FMargin(16, 8)).HAlign(HAlign_Center).BorderBackgroundColor_Lambda([=]() -> FSlateColor { const auto P = Z.Pin(); return b ? Vurgu : (P && P->IsHovered() ? SetirUst : Setir); })[Yazi(V[I], 17, b ? Qara : Ag, b)]);
			if (En > 0) H->AddSlot().AutoWidth().Padding(0, 0, 3, 0)[SNew(SBox).WidthOverride(float(En))[B]];
			else H->AddSlot().AutoWidth().Padding(0, 0, 3, 0)[B];
		}
		return H;
	}
	static TSharedRef<SWidget> Xett(const FLinearColor &C = FLinearColor(1, 1, 1, .10f)) { return SNew(SBox).HeightOverride(1.f)[SNew(SImage).Image(Ag1()).ColorAndOpacity(C)]; }

	// --- səhifələr ---
	TSharedRef<SWidget> Ana() {
		return SNew(SOverlay)
			+ SOverlay::Slot().HAlign(HAlign_Left)[Kolge(1150, .92)]
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(110, 0, 0, 40)[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[Yazi(TEXT("TAKTİKİ"), 104, Ag, true)]
				+ SVerticalBox::Slot().AutoHeight().Padding(6, 0, 0, 56)[Yazi(TEXT("Bütün Qarabağ. Əvvəl plan, sonra döyüş"), 24, Boz)]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0, 0, 0, 8)[Duyme(TEXT("Qarabağ: planla və döyüş"), [this] { Gi->bKesf = false; Gi->Planla(); }, 28, true, 420)]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0, 0, 0, 8)[Duyme(TEXT("Kəşfiyyat: gizli sızma"), [this] { Gi->bKesf = true; Gi->Planla(); }, 28, false, 420)]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0, 0, 0, 8)[Duyme(TEXT("Hazır əməliyyatlar"), [this] { Gi->Rejim = 0; if (!Ssenariler::Hami().IsValidIndex(Gi->Secilen)) Gi->Secilen = 0; Gi->Ac(EMenyu::SECIM); }, 28, false, 420)]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0, 0, 0, 8)[Duyme(TEXT("Onlayn oyun"), [this] { Gi->Ac(EMenyu::ONLAYN); }, 28, false, 420)]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0, 0, 0, 8)[Duyme(TEXT("Ayarlar"), [this] { Gi->Ac(EMenyu::AYAR); }, 28, false, 420)]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[Duyme(TEXT("Oyundan çıx"), [this] { UKismetSystemLibrary::QuitGame(Gi.Get(), Gi->GetFirstLocalPlayerController(), EQuitPreference::Quit, false); }, 28, false, 420)]
				+ SVerticalBox::Slot().AutoHeight().Padding(6, 44, 0, 0)[Yazi(FString::Printf(TEXT("★  %d / %d"), Gi->CemUlduz(), Ssenariler::Hami().Num() * 3), 22, Vurgu)]];
	}

	TSharedRef<SWidget> Secim() {
		const auto &L = Ssenariler::Hami();
		const FSsenari &S = L[Gi->Secilen];
		TSharedRef<SVerticalBox> Sol = SNew(SVerticalBox);
		for (int32 I = 0; I < L.Num(); I++) {
			const bool b = I == Gi->Secilen;
			const int32 *U = Gi->Sx->Ulduz.Find(L[I].Kod);
			TSharedRef<SButton> B = SNew(SButton).ButtonStyle(&Bos()).ContentPadding(0).OnClicked_Lambda([this, I] { Sec(I); return FReply::Handled(); });
			const TWeakPtr<SButton> Z = B;
			B->SetContent(SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(5)[SNew(SImage).Image(Ag1()).ColorAndOpacity(b ? Vurgu : FLinearColor(0, 0, 0, 0))]]
				+ SHorizontalBox::Slot()[SNew(SBorder).BorderImage(Ag1()).Padding(FMargin(20, 13)).BorderBackgroundColor_Lambda([=]() -> FSlateColor { const auto P = Z.Pin(); return b || (P && P->IsHovered()) ? SetirUst : Setir; })[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().VAlign(VAlign_Center)[SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[Yazi(L[I].Ad, 27, b ? Vurgu : Ag, true)]
						+ SVerticalBox::Slot().AutoHeight()[Yazi(FString::Printf(TEXT("%s.  %s"), L[I].AltAd, L[I].Vaxt), 16, Boz)]]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Yazi(Ulduzlar(U ? *U : 0), 22, U ? Vurgu : Boz)]]]);
			Sol->AddSlot().AutoHeight().Padding(0, 0, 0, 6)[B];
		}
		// sağ: təlimat
		FString Ds;
		for (int32 I = 0; I < FMath::Min(S.Deste, Ssenariler::Deste().Num()); I++) Ds += FString::Printf(TEXT("%s%s (%s)"), I ? TEXT(", ") : TEXT(""), Ssenariler::Deste()[I].Ad, *FString(Ssenariler::Deste()[I].Vezife).ToLower());
		if (Ds.IsEmpty()) Ds = TEXT("Təksən");
		const FSilah &Es = Silahlar::S(Gi->Silah.IsEmpty() ? FString(S.Silah) : Gi->Silah), &Tp = Silahlar::S(Gi->Tapanca.IsEmpty() ? FString(S.Tapanca) : Gi->Tapanca);
		const float *Vx = Gi->Sx->Vaxt.Find(S.Kod);
		auto Bas = [](const TCHAR *T) { return Yazi(T, 17, Vurgu, true); };
		TSharedRef<SVerticalBox> Sag = SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Yazi(S.Ad, 52, Ag, true)]
			+ SVerticalBox::Slot().AutoHeight().Padding(2, 0, 0, 18)[Yazi(FString::Printf(TEXT("%s.  %s%s"), S.AltAd, S.Vaxt, Vx ? *FString::Printf(TEXT(".  Ən yaxşı vaxt %d:%02d"), int32(*Vx) / 60, int32(*Vx) % 60) : TEXT("")), 19, Boz)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 18)[Plan(S)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 18)[SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 36, 0)[SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 5)[Bas(TEXT("Vəziyyət"))]
					+ SVerticalBox::Slot().AutoHeight()[Yazi(S.Tesvir, 17, Ag, false, true)]]
				+ SHorizontalBox::Slot().FillWidth(1)[SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 5)[Bas(TEXT("Plan"))]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)[Yazi(S.Plan, 17, Ag, false, true)]
					+ SVerticalBox::Slot().AutoHeight()[Yazi(FString(TEXT("★  Əlavə: ")) + S.ElaveMetn, 16, Vurgu, false, true)]]]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 14)[Xett()]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)[SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(110)[Bas(TEXT("Silah"))]]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 18, 0)[Yazi(FString::Printf(TEXT("%s  +  %s"), Es.Ad, Tp.Ad), 22, Ag, true)]
				+ SHorizontalBox::Slot().AutoWidth()[Duyme(TEXT("Silahxana"), [this] { Gi->Sinif = 0; Gi->SilahdanGeri = EMenyu::SECIM; Gi->Ac(EMenyu::SILAHXANA); }, 17, false, 150)]]
			+ SVerticalBox::Slot().AutoHeight().Padding(110, 0, 0, 12)[Yazi(FString::Printf(TEXT("%s%s"), Es.Tesvir, S.bSusdurucu && Es.SusOlar() ? TEXT("  Səsboğucu taxılıb.") : TEXT("")), 16, Boz, false, true)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 24)[SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(110)[Bas(TEXT("Dəstə"))]]
				+ SHorizontalBox::Slot()[Yazi(Ds + FString::Printf(TEXT(".  Qumbara %d, tüstü %d, yük %d"), S.Qumbara, S.Tustu, S.Yuk), 17, Ag, false, true)]]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[Duyme(TEXT("Əməliyyata başla"), [this] { Gi->Basla(Gi->Secilen); }, 26, true, 300)];
		return SNew(SOverlay)
			+ SOverlay::Slot()[SNew(SImage).Image(Ag1()).ColorAndOpacity(FLinearColor(.003f, .005f, .005f, .80f))]
			+ SOverlay::Slot().Padding(90, 56, 90, 40)[SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 24)[Yazi(TEXT("Əməliyyatlar"), 34, Ag, true)]
				+ SVerticalBox::Slot().FillHeight(1)[SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(500)[SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[Sol]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0, 18, 0, 0)[Duyme(TEXT("Geri"), [this] { Gi->Ac(EMenyu::ANA); }, 20, false, 160)]]]
					+ SHorizontalBox::Slot().Padding(44, 0, 0, 0)[SNew(SScrollBox) + SScrollBox::Slot()[Sag]]]];
	}
	/// Silahxana: solda bölmələr və silahlar, sağda fırlanan model və göstəricilər
	TSharedRef<SWidget> Silahxana() {
		const FString Es = Gi->EsasSilah(), Tp = Gi->TapancaAd();
		const ESinif Cr = ESinif(Gi->Sinif);
		const FSilah *Gs = &Silahlar::S(Cr == ESinif::Tapanca ? Tp : Es);
		TArray<FString> Bl;
		for (int32 I = 0; I < int32(ESinif::Say); I++) Bl.Add(Silahlar::SinifAd(ESinif(I)));
		TSharedRef<SVerticalBox> Sol = SNew(SVerticalBox);
		for (const FSilah &X : Silahlar::Hami()) {
			if (X.Sinif != Cr) continue;
			const bool b = (X.tapanca ? Tp : Es) == X.Ad;
			TSharedRef<SButton> B = SNew(SButton).ButtonStyle(&Bos()).ContentPadding(0).OnClicked_Lambda([this, &X] {
				(X.tapanca ? Gi->Tapanca : Gi->Silah) = X.Ad;
				Sesli(1.2);
				Cur();
				return FReply::Handled();
			});
			const TWeakPtr<SButton> Z = B;
			B->SetContent(SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(5)[SNew(SImage).Image(Ag1()).ColorAndOpacity(b ? Vurgu : FLinearColor(0, 0, 0, 0))]]
				+ SHorizontalBox::Slot()[SNew(SBorder).BorderImage(Ag1()).Padding(FMargin(18, 9)).BorderBackgroundColor_Lambda([=]() -> FSlateColor { const auto P = Z.Pin(); return b || (P && P->IsHovered()) ? SetirUst : Setir; })[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().VAlign(VAlign_Center)[Yazi(X.Ad, 21, b ? Vurgu : Ag, b)]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Yazi(X.Patron.ToString(), 15, Boz)]]]);
			Sol->AddSlot().AutoHeight().Padding(0, 0, 0, 4)[B];
		}
		AVitrin *Vt = AVitrin::Al(Gi->GetWorld());
		Vt->Goster(*Gs);
		TSharedPtr<FSlateImageBrush> Br = MakeShared<FSlateImageBrush>(static_cast<UObject *>(Vt->Sekil()), FVector2f(AVitrin::EN, AVitrin::HUN));
		Sekiller.Add(Br);
		// göstəricilər: zolaq və rəqəm
		const FPatron &P = Balistika::Patron(Gs->Patron);
		const double En = .5 * P.Say * P.Kutle * P.V0 * P.V0, Tb = Balistika::TepmeImpulsu(Gs->Patron, Gs->qaz) * Gs->qol / Gs->J, Ds = Maneler::Derinlik(P, EMat::Polad, P.V0) * 1000;
		TSharedRef<SVerticalBox> A = SNew(SVerticalBox), B = SNew(SVerticalBox);
		auto Zl = [&](TSharedRef<SVerticalBox> &V, const TCHAR *Ad, double K, const FString &D) {
			const float X = float(FMath::Clamp(K, .02, 1.0));
			V->AddSlot().AutoHeight().Padding(0, 0, 0, 13)[SNew(SBox).WidthOverride(540)[SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)[SNew(SHorizontalBox) + SHorizontalBox::Slot()[Yazi(Ad, 16, Boz)] + SHorizontalBox::Slot().AutoWidth()[Yazi(D, 16, Ag)]]
				+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(5)[SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(X)[SNew(SImage).Image(Ag1()).ColorAndOpacity(Vurgu)]
					+ SHorizontalBox::Slot().FillWidth(1.0001f - X)[SNew(SImage).Image(Ag1()).ColorAndOpacity(Setir)]]]]];
		};
		if (Gs->Mermi == EMermi::Gulle) Zl(A, TEXT("Lülə enerjisi"), FMath::LogX(50.0, En / 200 + 1), FString::Printf(TEXT("%.0f C"), En));
		else Zl(A, TEXT("Partlayıcı"), Gs->Mermi == EMermi::Raket ? 1 : .35, Gs->Mermi == EMermi::Raket ? TEXT("0.65 kq TNT") : TEXT("55 q TNT"));
		Zl(A, TEXT("Polad deşmə"), Gs->Mermi == EMermi::Raket ? 1 : Gs->Mermi == EMermi::Qirxliq ? 0 : Ds / 26, Gs->Mermi == EMermi::Raket ? FString(TEXT("maşın, divar")) : Gs->Mermi == EMermi::Qirxliq ? FString(TEXT("yox")) : FString::Printf(TEXT("%.1f mm"), Ds));
		Zl(A, TEXT("Atış tempi"), FMath::Min(Gs->tempo / 1150.0, 1.0), FString::Printf(TEXT("%d / dəq"), Gs->tempo));
		Zl(B, TEXT("Dəqiqlik"), FMath::Pow(.5 / Gs->moa, .55), FString::Printf(TEXT("%.1f MOA"), Gs->moa));
		Zl(B, TEXT("Təpmə"), Gs->Mermi == EMermi::Raket ? .05 : Tb / (Gs->tapanca ? 6.5 : 1.9), Gs->Mermi == EMermi::Raket ? FString(TEXT("yoxdur")) : FString::Printf(TEXT("%.1f N·s"), Balistika::TepmeImpulsu(Gs->Patron, Gs->qaz)));
		Zl(B, TEXT("Kütlə"), Gs->kutle / 14, FString::Printf(TEXT("%.1f kq"), Gs->kutle));
		const FString Rj = Gs->Mermi != EMermi::Gulle ? FString() : FString::Printf(TEXT("  Rejim: %s."), Gs->surgulu ? TEXT("sürgülü") : Gs->bPompa ? TEXT("pompa") : Gs->avto ? (Gs->Salvo ? TEXT("tək, üçlü, avtomatik") : TEXT("tək, avtomatik")) : (Gs->Salvo ? TEXT("tək, üçlü") : TEXT("tək")));
		const FString Dq = Gs->Tek() ? FString::Printf(TEXT("%d patron, ehtiyat %d."), Gs->daraq, Gs->daraq_say) : FString::Printf(TEXT("%d patron, ehtiyatda %d %s."), Gs->daraq, Gs->daraq_say, Gs->EhtiyatAd());
		return SNew(SOverlay)
			+ SOverlay::Slot()[SNew(SImage).Image(Ag1()).ColorAndOpacity(FLinearColor(.002f, .003f, .003f, .93f))]
			+ SOverlay::Slot().Padding(90, 50, 90, 36)[SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 18)[Yazi(TEXT("Silahxana"), 34, Ag, true)]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 22)[Secenek(Bl, Gi->Sinif, [this](int32 I) { Gi->Sinif = I; })]
				+ SVerticalBox::Slot().FillHeight(1)[SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(430)[SNew(SScrollBox) + SScrollBox::Slot()[Sol]]]
					+ SHorizontalBox::Slot().Padding(40, 0, 0, 0)[SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[SNew(SImage).Image(Br.Get())]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 2)[Yazi(Gs->Ad, 44, Ag, true)]
						+ SVerticalBox::Slot().AutoHeight().Padding(2, 0, 0, 4)[Yazi(FString::Printf(TEXT("%s.  %s%s"), P.Ad, *Dq, *Rj), 17, Vurgu)]
						+ SVerticalBox::Slot().AutoHeight().Padding(2, 0, 0, 20)[SNew(SBox).WidthOverride(1120).HAlign(HAlign_Left)[Yazi(Gs->Tesvir, 18, Ag, false, true)]]
						+ SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth()[A] + SHorizontalBox::Slot().AutoWidth().Padding(50, 0, 0, 0)[B]]]]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 14, 0, 0)[SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth()[Duyme(TEXT("Hazırdır"), [this] { Gi->Ac(Gi->SilahdanGeri); }, 22, true, 240)]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(24, 0, 0, 0)[Yazi(FString::Printf(TEXT("Əsas: %s     Tapança: %s"), *Es, *Tp), 18, Boz)]]];
	}
	/// Hava şəkli: xəritənin yuxarıdan görünüşü, başlanğıc və vəzifə yerləri
	TSharedRef<SWidget> Plan(const FSsenari &S) {
		const FVector Py = Ssenariler::PlanYeri(S.Xerite);
		const double En = 1120, Hn = 330, Gn = Py.Z; // kvadrat şəkildən əməliyyat yerinin zolağı göstərilir
		TArray<FVector2D> N = { S.Bas };
		for (const FHedefT &H : S.Hedefler)
			if (!H.Yer.IsZero()) N.Add(H.Yer);
		if (S.Yol.Num()) N.Add({ 0, -40 });
		// cənubdan şimala uzanan əməliyyatda şəkil yan çevrilir: şimal sağda
		FBox2D Qb(N);
		const FVector2D Ol = Qb.GetSize();
		const bool bYan = FMath::Max(Ol.Y, Ol.X * En / Hn) < FMath::Max(Ol.X, Ol.Y * En / Hn) * .8;
		auto Cv = [bYan](const FVector2D &P) { return bYan ? FVector2D(-P.Y, P.X) : P; };
		UTexture2D *T = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/Tekstur/plan_%s%s.plan_%s%s"), S.Xerite, bYan ? TEXT("_yan") : TEXT(""), S.Xerite, bYan ? TEXT("_yan") : TEXT("")), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!T) return SNew(SSpacer);
		Gi->Referans.AddUnique(T);
		for (FVector2D &P : N) P = Cv(P);
		Qb = FBox2D(N);
		const double G = FMath::Clamp(FMath::Max((Qb.Max.X - Qb.Min.X) * 1.5, (Qb.Max.Y - Qb.Min.Y) * (bYan ? 1.25 : 1.5) * En / Hn), 150.0, Gn), B = G * Hn / En;
		FVector2D M = Qb.GetCenter();
		const FVector2D Or = Cv(FVector2D(Py.X, Py.Y));
		M.X = FMath::Clamp(M.X, Or.X - Gn / 2 + G / 2, Or.X + Gn / 2 - G / 2);
		M.Y = FMath::Clamp(M.Y, Or.Y - Gn / 2 + B / 2, Or.Y + Gn / 2 - B / 2);
		TSharedPtr<FSlateImageBrush> Br = MakeShared<FSlateImageBrush>(static_cast<UObject *>(T), FVector2f(float(En), float(Hn)));
		const FVector2D A = (M - FVector2D(G, B) / 2 - Or) / Gn + FVector2D(.5, .5), Z = (M + FVector2D(G, B) / 2 - Or) / Gn + FVector2D(.5, .5);
		Br->SetUVRegion(FBox2f(FVector2f(A), FVector2f(Z)));
		Sekiller.Add(Br);
		TSharedRef<SOverlay> Ov = SNew(SOverlay) + SOverlay::Slot()[SNew(SImage).Image(Br.Get())];
		auto Qoy = [&](const FVector2D &P, const FString &Ad, const FLinearColor &C) {
			const FVector2D Q = ((Cv(P) - M) / FVector2D(G, B) + FVector2D(.5, .5)) * FVector2D(En, Hn);
			Ov->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(FMargin(float(FMath::Clamp(Q.X, 12.0, En - 190) - 9), float(FMath::Clamp(Q.Y, 14.0, Hn - 20) - 13), 0, 0))[SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Yazi(TEXT("◆"), 20, C)]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(5, 0, 0, 0)[SNew(SBorder).BorderImage(Ag1()).BorderBackgroundColor(FLinearColor(0, 0, 0, .62f)).Padding(FMargin(7, 2))[Yazi(Ad + (Q.Y < 0 ? TEXT("  ↑") : Q.Y > Hn ? TEXT("  ↓") : TEXT("")), 14, Ag)]]];
		};
		Qoy(S.Bas, TEXT("başlanğıc"), Yasil);
		int32 I = 0;
		for (const FHedefT &H : S.Hedefler) {
			I++;
			bool bUst = false; // eyni yerdə bir neçə vəzifə varsa, yalnız sonuncunun adı yazılır
			for (int32 J = I; J < S.Hedefler.Num(); J++) bUst |= FVector2D::Distance(S.Hedefler[J].Yer, H.Yer) < 12;
			if (!H.Yer.IsZero() && !bUst) Qoy(H.Yer, H.Nov == EHedef::CIX && I == S.Hedefler.Num() ? FString(TEXT("çıxış")) : H.Nov == EHedef::BAYRAQ ? FString(TEXT("bayraq")) : FString::Printf(TEXT("vəzifə %d"), I), H.Nov == EHedef::CIX && I == S.Hedefler.Num() ? Yasil : Vurgu);
		}
		Ov->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0, 0, 10, 8)[SNew(SBorder).BorderImage(Ag1()).BorderBackgroundColor(FLinearColor(0, 0, 0, .62f)).Padding(FMargin(7, 2))[Yazi(bYan ? TEXT("şimal →") : TEXT("şimal ↑"), 14, Boz)]];
		return SNew(SBox).WidthOverride(float(En)).HeightOverride(float(Hn)).HAlign(HAlign_Left)[Ov];
	}

	// --- onlayn ---
	TSharedPtr<SVerticalBox> Otaqlar;
	TSharedPtr<SEditableText> AdQ, UnvanQ;
	int32 OtaqHal = -1;
	void OnlaynCix() {
		AdSaxla();
		if (ULanAxtar *L = Gi->GetSubsystem<ULanAxtar>()) L->Axtar(false);
		Gi->Bildiris.Reset();
		Gi->Ac(EMenyu::ANA);
	}
	void AdSaxla() {
		if (!AdQ) return;
		const FString A = AdQ->GetText().ToString().Left(20).TrimStartAndEnd();
		if (!A.IsEmpty()) Gi->Sx->Ad = A;
		Gi->Saxla();
	}
	TSharedRef<SWidget> Sahe(TSharedPtr<SEditableText> &Q, const FString &Ilk, const TCHAR *Ipucu, double En, TFunction<void()> F = nullptr) {
		return SNew(SBox).WidthOverride(float(En))[SNew(SBorder).BorderImage(Ag1()).BorderBackgroundColor(Setir).Padding(FMargin(16, 10))[
			SAssignNew(Q, SEditableText).Text(FText::FromString(Ilk)).HintText(FText::FromString(Ipucu)).Font(Sr(20)).ColorAndOpacity(Ag).OnTextCommitted_Lambda([F](const FText &, ETextCommit::Type T) { if (F && T == ETextCommit::OnEnter) F(); })]];
	}
	virtual void Tick(const FGeometry &Gm, const double T, const float Dt) override {
		SCompoundWidget::Tick(Gm, T, Dt);
		if (Sh == EMenyu::ONLAYN) OtaqYenile();
	}
	void OtaqYenile() {
		const ULanAxtar *L = Gi->GetSubsystem<ULanAxtar>();
		if (!L || !Otaqlar) return;
		int32 H = L->Otaqlar.Num();
		for (const auto &X : L->Otaqlar) H = H * 31 + X.Say * 7 + int32(GetTypeHash(X.Unvan + X.Kod) & 0xFFFF);
		if (H == OtaqHal) return;
		OtaqHal = H;
		Otaqlar->ClearChildren();
		if (!L->Otaqlar.Num()) Otaqlar->AddSlot().AutoHeight().Padding(2, 6)[Yazi(TEXT("Yerli şəbəkədə otaq axtarılır..."), 18, Boz)];
		for (const auto &X : L->Otaqlar) {
			const FSsenari *S = nullptr;
			for (const auto *Sy : { &Ssenariler::Hami(), &Ssenariler::Meydanlar() })
				for (const FSsenari &Y : *Sy)
					if (X.Kod == Y.Kod) S = &Y;
			TSharedRef<SButton> B = SNew(SButton).ButtonStyle(&Bos()).ContentPadding(0).OnClicked_Lambda([this, U = X.Unvan] { AdSaxla(); Gi->Qosul(U); return FReply::Handled(); });
			const TWeakPtr<SButton> Z = B;
			B->SetContent(SNew(SBorder).BorderImage(Ag1()).Padding(FMargin(20, 12)).BorderBackgroundColor_Lambda([=]() -> FSlateColor { const auto P = Z.Pin(); return P && P->IsHovered() ? SetirUst : Setir; })[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().VAlign(VAlign_Center)[SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[Yazi(X.Ad, 23, Ag, true)]
					+ SVerticalBox::Slot().AutoHeight()[Yazi(FString::Printf(TEXT("%s.  %s"), X.Rejim == 2 ? TEXT("Komanda döyüşü") : TEXT("Birgə əməliyyat"), S ? S->Ad : TEXT("?")), 16, Boz)]]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Yazi(FString::Printf(TEXT("%d / %d"), X.Say, X.Maks), 20, X.Say < X.Maks ? Yasil : Qirmizi)]]);
			Otaqlar->AddSlot().AutoHeight().Padding(0, 0, 0, 6)[B];
		}
	}
	/// Onlayn: solda otaq aç, sağda otaqlara qoşul
	TSharedRef<SWidget> Onlayn() {
		if (ULanAxtar *L = Gi->GetSubsystem<ULanAxtar>()) L->Axtar(true);
		if (Gi->Rejim == 0) Gi->Rejim = 1;
		const bool bKm = Gi->Rejim == 2;
		if (bKm != Ssenariler::Meydandir(Gi->Secilen)) Gi->Secilen = bKm ? 100 : 0;
		const FSsenari &S = *Ssenariler::Nomre(Gi->Secilen);
		const FSilah &Es = Silahlar::S(Gi->Silah.IsEmpty() ? FString(S.Silah) : Gi->Silah), &Tp = Silahlar::S(Gi->Tapanca.IsEmpty() ? FString(S.Tapanca) : Gi->Tapanca);
		auto Bas = [](const TCHAR *T) { return Yazi(T, 18, Vurgu, true); };
		TArray<FString> Adlar;
		const TArray<FSsenari> &L = bKm ? Ssenariler::Meydanlar() : Ssenariler::Hami();
		for (const FSsenari &X : L) Adlar.Add(X.Ad);
		TSharedRef<SVerticalBox> Mey = SNew(SVerticalBox);
		for (int32 I = 0; I < Adlar.Num(); I += 3) Mey->AddSlot().AutoHeight().Padding(0, 0, 0, 4)[Secenek(TArray<FString>(&Adlar[I], FMath::Min(3, Adlar.Num() - I)), Gi->Secilen % 100 - I, [this, I, bKm](int32 K) { AdSaxla(); Gi->Secilen = (bKm ? 100 : 0) + I + K; }, 206)];
		OtaqHal = -1;
		TSharedRef<SVerticalBox> Sol = SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)[Bas(TEXT("Adın"))]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0, 0, 0, 24)[Sahe(AdQ, Gi->Sx->Ad, TEXT("Ad"), 420)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)[Bas(TEXT("Otaq aç"))]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)[Secenek({ TEXT("Birgə əməliyyat (2-4)"), TEXT("Komanda döyüşü (2-12)") }, Gi->Rejim - 1, [this](int32 I) { AdSaxla(); Gi->Rejim = I + 1; }, 310)]
			+ SVerticalBox::Slot().AutoHeight()[Mey]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 16)[Yazi(FString::Printf(TEXT("%s, %s.  %s"), S.AltAd, *FString(S.Vaxt).ToLower(), bKm ? S.Tesvir : TEXT("Dostlarınla eyni dəstədə vuruşursan. Həlak olan 20 saniyədən sonra qayıdır.")), 17, Boz, false, true)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 20)[SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 18, 0)[Yazi(FString::Printf(TEXT("%s  +  %s"), Es.Ad, Tp.Ad), 21, Ag, true)]
				+ SHorizontalBox::Slot().AutoWidth()[Duyme(TEXT("Silahxana"), [this] { AdSaxla(); Gi->Sinif = 0; Gi->SilahdanGeri = EMenyu::ONLAYN; Gi->Ac(EMenyu::SILAHXANA); }, 17, false, 150)]]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[Duyme(TEXT("Otağı aç və başla"), [this] { AdSaxla(); Gi->Basla(Gi->Secilen); }, 24, true, 320)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 26, 0, 6)[Bas(TEXT("İnternetdən gələn dost üçün kod"))]
			+ SVerticalBox::Slot().AutoHeight()[KanalQutu()]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 16, 0, 0)[Yazi(FString::Printf(TEXT("Eyni evdə kod lazım deyil: otaq siyahıda özü görünür. Ünvan: %s"), *ULanAxtar::OzUnvan()), 15, Boz, false, true)];
		TSharedRef<SVerticalBox> Sag = SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)[Bas(TEXT("Açıq otaqlar"))]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 26)[SAssignNew(Otaqlar, SVerticalBox)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)[Bas(TEXT("Kodla və ya ünvanla qoşul"))]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)[SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 8, 0)[Sahe(UnvanQ, Gi->Sx->SonUnvan, TEXT("dostunun göndərdiyi kod"), 440, [this] { UnvanaQosul(); })]
				+ SHorizontalBox::Slot().AutoWidth()[Duyme(TEXT("Qoşul"), [this] { UnvanaQosul(); }, 20, false, 150)]]
			+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Font(Sr(18)).ColorAndOpacity(Vurgu).AutoWrapText(true).Text_Lambda([this] { return FText::FromString(Gi->Kanal && !Gi->Kanal->bEv ? Gi->Kanal->Yazi() : FString()); })]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0)[Yazi(Gi->Bildiris, 18, Qirmizi, false, true)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 26, 0, 6)[Bas(TEXT("Rabitə"))]
			+ SVerticalBox::Slot().AutoHeight()[Yazi(TEXT("T (saxla): mikrofonla danış\nEnter: hamıya yaz\nY: öz komandana yaz\nTab: oyunçular və hesab"), 17, Ag, false, true)];
		return SNew(SOverlay)
			+ SOverlay::Slot()[SNew(SImage).Image(Ag1()).ColorAndOpacity(FLinearColor(.003f, .005f, .005f, .84f))]
			+ SOverlay::Slot().Padding(90, 56, 90, 40)[SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 24)[Yazi(TEXT("Onlayn oyun"), 34, Ag, true)]
				+ SVerticalBox::Slot().FillHeight(1)[SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(700)[SNew(SScrollBox) + SScrollBox::Slot()[Sol]]]
					+ SHorizontalBox::Slot().AutoWidth().Padding(70, 0, 0, 0)[SNew(SBox).WidthOverride(640)[Sag]]]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0, 18, 0, 0)[Duyme(TEXT("Geri"), [this] { OnlaynCix(); }, 20, false, 160)]];
	}
	/// Ev sahibinin internet otağı: kod al, köçür, vəziyyət
	TSharedRef<SWidget> KanalQutu() {
		auto Ev = [this] { return Gi->Kanal && Gi->Kanal->bEv ? Gi->Kanal.Get() : nullptr; };
		auto Hz = [Ev] { const FKanal *K = Ev(); return K && K->Hal() == FKanal::EHal::HAZIR; };
		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)[SNew(SBorder).BorderImage(Ag1()).BorderBackgroundColor(Setir).Padding(FMargin(16, 10)).Visibility_Lambda([Hz] { return Hz() ? EVisibility::Visible : EVisibility::Collapsed; })[
				SNew(STextBlock).Font(Sr(22, true)).ColorAndOpacity(Yasil).Text_Lambda([Ev] { const FKanal *K = Ev(); return FText::FromString(K ? K->Kod() : FString()); })]]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).Visibility_Lambda([Ev] { const FKanal *K = Ev(); return !K || K->Hal() == FKanal::EHal::XETA ? EVisibility::Visible : EVisibility::Collapsed; })[Duyme(TEXT("Kod al"), [this] { AdSaxla(); Gi->KanalAc(); }, 20, false, 190)]]
				+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 8, 0)[SNew(SBox).Visibility_Lambda([Hz] { return Hz() ? EVisibility::Visible : EVisibility::Collapsed; })[Duyme(TEXT("Kodu köçür"), [Ev] { if (const FKanal *K = Ev()) FPlatformApplicationMisc::ClipboardCopy(*K->Kod()); }, 20, false, 190)]]
				+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).Visibility_Lambda([Ev] { const FKanal *K = Ev(); return K && K->Hal() != FKanal::EHal::XETA ? EVisibility::Visible : EVisibility::Collapsed; })[Duyme(TEXT("Bağla"), [this] { Gi->KanalBagla(); }, 20, false, 120)]]]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)[SNew(STextBlock).Font(Sr(16)).ColorAndOpacity(Boz).AutoWrapText(true).Text_Lambda([Ev] {
				const FKanal *K = Ev();
				if (!K) return FText::FromString(TEXT("Routerdə heç nə açmaq lazım deyil. Kodu dostuna göndər, sonra otağı aç."));
				return FText::FromString(K->Yazi() + (K->Qonaq() ? FString::Printf(TEXT("  Qoşulan: %d, %s."), K->Qonaq(), K->Birbasa() ? *FString::Printf(TEXT("birbaşa, %d ms"), K->Gecikme()) : TEXT("kanal ilə")) : FString()));
			})];
	}
	void UnvanaQosul() {
		const FString U = UnvanQ ? FKanal::Koddur(UnvanQ->GetText().ToString()) ? FKanal::Temizle(UnvanQ->GetText().ToString()) : UnvanQ->GetText().ToString().TrimStartAndEnd() : FString();
		AdSaxla();
		if (U.IsEmpty()) return;
		Gi->Sx->SonUnvan = U;
		Gi->Saxla();
		Gi->Qosul(U);
	}

	void AyarCix() {
		Gi->Saxla();
		Gi->Ac(On == EMenyu::FASILE ? EMenyu::FASILE : EMenyu::ANA);
	}
	TSharedRef<SWidget> Ayar() {
		UGameUserSettings *U = UGameUserSettings::GetGameUserSettings();
		TSharedRef<SVerticalBox> V = SNew(SVerticalBox);
		auto Bolme = [&](const TCHAR *T) { V->AddSlot().AutoHeight().Padding(0, V->NumSlots() ? 22 : 0, 0, 8)[Yazi(T, 19, Vurgu, true)]; };
		auto Sira = [&](const TCHAR *T, const TSharedRef<SWidget> &W) {
			V->AddSlot().AutoHeight().Padding(0, 0, 0, 7)[SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(330)[Yazi(T, 19)]] + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[W]];
		};
		auto Surus = [&](const TCHAR *T, float Mn, float Mx, float *D, const TCHAR *Bicim) {
			Sira(T, SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(380)[SNew(SSlider).Value((*D - Mn) / (Mx - Mn)).SliderBarColor(FLinearColor(.25f, .28f, .27f)).SliderHandleColor(Vurgu).OnValueChanged_Lambda([=, this](float X) { *D = Mn + X * (Mx - Mn); Gi->Tetbiq(); })]]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(16, 0, 0, 0)[SNew(STextBlock).Font(Sr(18)).ColorAndOpacity(Ag).Text_Lambda([=] { return FText::FromString(FString::Printf(TEXT("%.*f"), FCString::Atoi(Bicim), *D * (Mx <= 1 ? 100 : 1))); })]);
		};
		const TArray<FString> YB = { TEXT("Sönülü"), TEXT("Açıq") };
		auto Kecid = [this, U](TFunction<void()> F, bool bEkran) {
			F();
			bEkran ? U->ApplySettings(false) : U->ApplyNonResolutionSettings();
			U->SaveSettings();
		};
		Bolme(TEXT("Görüntü"));
		Sira(TEXT("Keyfiyyət"), Secenek({ TEXT("Aşağı"), TEXT("Orta"), TEXT("Yüksək"), TEXT("Ən yüksək") }, FMath::Clamp(U->GetOverallScalabilityLevel() >= 0 ? U->GetOverallScalabilityLevel() : U->GetShadowQuality(), 0, 3), [=](int32 I) { Kecid([=] { const float R = U->GetResolutionScaleNormalized(); U->SetOverallScalabilityLevel(I); U->SetResolutionScaleNormalized(R); }, false); }, 130));
		float Rn, Rv, Rmn, Rmx;
		U->GetResolutionScaleInformationEx(Rn, Rv, Rmn, Rmx);
		static const float Rs[] = { 50, 59, 67, 77, 100 };
		int32 Ri = 0;
		for (int32 I = 1; I < 5; I++)
			if (FMath::Abs(Rs[I] - Rv) < FMath::Abs(Rs[Ri] - Rv)) Ri = I;
		Sira(TEXT("Daxili ayırdetmə"), Secenek({ TEXT("50%"), TEXT("59%"), TEXT("67%"), TEXT("77%"), TEXT("100%") }, Ri, [=](int32 I) { Kecid([=] { U->SetResolutionScaleValueEx(Rs[I]); }, false); }, 90));
		const EWindowMode::Type Pm = U->GetFullscreenMode();
		Sira(TEXT("Pəncərə"), Secenek({ TEXT("Tam ekran"), TEXT("Pəncərədə") }, Pm == EWindowMode::Windowed, [=](int32 I) { Kecid([=] { U->SetFullscreenMode(I ? EWindowMode::Windowed : EWindowMode::WindowedFullscreen); U->SetScreenResolution(I ? FIntPoint(1600, 900) : U->GetDesktopResolution()); }, true); }, 150));
		Sira(TEXT("Şaquli sinxron (VSync)"), Secenek(YB, U->IsVSyncEnabled(), [=](int32 I) { Kecid([=] { U->SetVSyncEnabled(I > 0); }, false); }, 110));
		static const float Fl[] = { 60, 90, 120, 0 };
		int32 Fi = 3;
		for (int32 I = 0; I < 3; I++)
			if (FMath::IsNearlyEqual(U->GetFrameRateLimit(), Fl[I], 1.f)) Fi = I;
		Sira(TEXT("FPS həddi"), Secenek({ TEXT("60"), TEXT("90"), TEXT("120"), TEXT("Yoxdur") }, Fi, [=](int32 I) { Kecid([=] { U->SetFrameRateLimit(Fl[I]); }, false); }, 90));
		Surus(TEXT("Görüş bucağı"), 70, 105, &Gi->Sx->Fov, TEXT("0"));
		Bolme(TEXT("İdarə və səs"));
		Surus(TEXT("Siçan həssaslığı"), .2f, 3, &Gi->Sx->Hessas, TEXT("2"));
		Surus(TEXT("Səs"), 0, 1, &Gi->Sx->Ses, TEXT("0"));
		Surus(TEXT("Danışıq səsi"), 0, 1, &Gi->Sx->SesDanisiq, TEXT("0"));
		Sira(TEXT("Mikrofon (T)"), Secenek(YB, Gi->Sx->bMikrofon, [this](int32 I) { Gi->Sx->bMikrofon = I > 0; }, 110));
		Bolme(TEXT("Oyun"));
		Sira(TEXT("Düşmənin bacarığı"), Secenek({ TEXT("Yeni əsgər"), TEXT("Təcrübəli"), TEXT("Peşəkar") }, Gi->Sx->Cetinlik, [this](int32 I) { Gi->Sx->Cetinlik = I; }, 140));
		Sira(TEXT("Nişan hesablayıcısı"), Secenek({ TEXT("Tam"), TEXT("Məsafə və külək"), TEXT("Əl ilə") }, Gi->Sx->NisRejim, [this](int32 I) { Gi->Sx->NisRejim = I; }, 140));
		Sira(TEXT("Düymələr siyahısı (F1)"), Secenek(YB, Gi->Sx->bKomek, [this](int32 I) {
			Gi->Sx->bKomek = I > 0;
			if (Oyun()) Oyun()->bKomek = I > 0;
		}, 110));
		V->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0, 30, 0, 0)[Duyme(TEXT("Saxla və qayıt"), [this] { AyarCix(); }, 22, true, 240)];
		return SNew(SOverlay)
			+ SOverlay::Slot()[SNew(SImage).Image(Ag1()).ColorAndOpacity(FLinearColor(.003f, .005f, .005f, .82f))]
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(110, 0)[SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 22)[Yazi(TEXT("Ayarlar"), 40, Ag, true)]
				+ SVerticalBox::Slot().AutoHeight()[V]];
	}

	TSharedRef<SWidget> Fasile() {
		const ATaktikiOyun *G = Oyun();
		TSharedRef<SVerticalBox> V = SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Yazi(Gi->Onlayn() ? TEXT("Menyu") : TEXT("Fasilə"), 56, Ag, true)]
			+ SVerticalBox::Slot().AutoHeight().Padding(3, 0, 0, 30)[Yazi(G && G->S ? FString::Printf(TEXT("%s.  %s"), G->S->Ad, G->S->AltAd) : FString(), 20, Boz)];
		if (G && G->S)
			for (int32 I = 0; I < G->Hh.Num(); I++) {
				if (G->S->Hedefler[I].Merhele > G->Merhele) continue;
				V->AddSlot().AutoHeight().Padding(3, 0, 0, 6)[Yazi(FString(G->Hh[I].bBitdi ? TEXT("✓  ") : TEXT("◆  ")) + G->S->Hedefler[I].Metn, 19, G->Hh[I].bBitdi ? Yasil : Ag)];
			}
		V->AddSlot().AutoHeight().Padding(0, 34, 0, 8).HAlign(HAlign_Left)[Duyme(TEXT("Davam et"), [this] { Gi->Ac(EMenyu::YOX); }, 26, true)];
		if (!Gi->Onlayn() || Gi->EvSahibi()) V->AddSlot().AutoHeight().Padding(0, 0, 0, 8).HAlign(HAlign_Left)[Duyme(TEXT("Yenidən başla"), [this] { Gi->Basla(Oyun()->SNo); }, 26)];
		if (G && G->SNo == Ssenariler::QARABAG) V->AddSlot().AutoHeight().Padding(0, 0, 0, 8).HAlign(HAlign_Left)[Duyme(TEXT("Planı dəyiş"), [this] { Gi->Planla(true); }, 26)];
		if (Gi->Onlayn() || (G && G->Oyuncu() && G->Oyuncu()->Sagdir())) V->AddSlot().AutoHeight().Padding(0, 0, 0, 8).HAlign(HAlign_Left)[Duyme(TEXT("Silahı dəyiş"), [this] { Gi->SilahxanaAc(EMenyu::FASILE); }, 26)];
		if (Gi->Onlayn()) { // seçilən silah növbəti canlananda verilir
			V->AddSlot().AutoHeight().Padding(3, 0, 0, 12)[Yazi(TEXT("Yeni silah növbəti canlananda verilir"), 16, Boz)];
			if (Gi->EvSahibi()) {
				V->AddSlot().AutoHeight().Padding(3, 8, 0, 6)[Yazi(TEXT("İnternetdən gələn dost üçün kod"), 17, Vurgu, true)];
				V->AddSlot().AutoHeight().Padding(0, 0, 0, 16).HAlign(HAlign_Left)[SNew(SBox).WidthOverride(560)[KanalQutu()]];
			}
		}
		V->AddSlot().AutoHeight().Padding(0, 0, 0, 8).HAlign(HAlign_Left)[Duyme(TEXT("Ayarlar"), [this] { Gi->Ac(EMenyu::AYAR); }, 26)];
		V->AddSlot().AutoHeight().HAlign(HAlign_Left)[Duyme(Gi->Onlayn() ? TEXT("Otaqdan çıx") : TEXT("Əsas menyu"), [this] { Gi->AnaMenyu(); }, 26)];
		return SNew(SOverlay)
			+ SOverlay::Slot()[SNew(SImage).Image(Ag1()).ColorAndOpacity(FLinearColor(0, 0, 0, .35f))]
			+ SOverlay::Slot().HAlign(HAlign_Left)[Kolge(1200, .9)]
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(110, 0)[V];
	}

	TSharedRef<SWidget> Netice() {
		const ATaktikiOyun *G = Oyun();
		if (!G || !G->S) return SNew(SSpacer);
		if (G->Rejim == ATaktikiOyun::KOMANDA) return KomandaNetice(G);
		const bool b = G->Hal == ATaktikiOyun::QELEBE;
		const auto &St = G->GetWorld()->GetSubsystem<UGulleSistemi>()->Stat;
		TSharedRef<SVerticalBox> V = SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Yazi(b ? TEXT("Əməliyyat tamamlandı") : TEXT("Əməliyyat uğursuz"), 54, b ? Ag : Qirmizi, true)]
			+ SVerticalBox::Slot().AutoHeight().Padding(3, 2, 0, 24)[Yazi(FString::Printf(TEXT("%s.  %s%s"), G->S->Ad, G->S->AltAd, G->Sebeb.IsEmpty() ? TEXT("") : *(TEXT(".  ") + G->Sebeb)), 20, Boz)];
		if (b) {
			V->AddSlot().AutoHeight().Padding(0, 0, 0, 10)[Yazi(Ulduzlar(G->Ulduz), 64, Vurgu)];
			auto Bnd = [&](bool x, const FString &S) { V->AddSlot().AutoHeight().Padding(3, 0, 0, 5)[Yazi((x ? TEXT("★  ") : TEXT("☆  ")) + S, 18, x ? Ag : Boz)]; };
			Bnd(true, TEXT("Əməliyyat yerinə yetirilib"));
			Bnd(G->bElave, G->S->ElaveMetn);
			Bnd(G->bSag, TEXT("Ağır yaralanmadan qayıt"));
		}
		auto Say = [&](const TCHAR *Ad, const FString &S) {
			V->AddSlot().AutoHeight().Padding(3, 0, 0, 6)[SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(330)[Yazi(Ad, 18, Boz)]] + SHorizontalBox::Slot().AutoWidth()[Yazi(S, 18, Ag)]];
		};
		V->AddSlot().AutoHeight().Padding(0, 20, 0, 18)[SNew(SBox).WidthOverride(560)[Xett()]];
		Say(TEXT("Vaxt"), FString::Printf(TEXT("%d:%02d"), int32(G->Vaxt) / 60, int32(G->Vaxt) % 60));
		const APlayerController *Pc = Gi->GetFirstLocalPlayerController(); // pay hesabdan götürülür: sonradan qanaxmadan ölən də sayılır
		const ATaktikiHesab *Hs = Pc ? Pc->GetPlayerState<ATaktikiHesab>() : nullptr;
		Say(TEXT("Zərərsizləşdirilən düşmən"), FString::Printf(TEXT("%d / %d, sənin payın %d"), G->DusmenSay - G->Dusmen, G->DusmenSay, Hs ? Hs->Oldurme : 0));
		Say(TEXT("Atış və dəymə"), St.Atis ? FString::Printf(TEXT("%d / %d (%d%%)"), St.Atis, St.Deyen, St.Deyen * 100 / St.Atis) : FString(TEXT("0")));
		Say(TEXT("Ən uzaq dəymə"), FString::Printf(TEXT("%.0f m"), St.Uzaq));
		if (G->S->Deste) Say(TEXT("Dəstədə itki"), FString::FromInt(G->Itki));
		const bool bQb = G->SNo == Ssenariler::QARABAG;
		if (bQb && Gi->Proqnoz >= 0) Say(TEXT("Planlamada uğur ehtimalı"), FString::Printf(TEXT("%d%%"), FMath::RoundToInt32(Gi->Proqnoz * 100)));
		TSharedRef<SHorizontalBox> D = SNew(SHorizontalBox);
		if (Gi->Onlayn() && !Gi->EvSahibi()) { // otağın sahibi davam etdirir
			V->AddSlot().AutoHeight().Padding(3, 30, 0, 16)[Yazi(TEXT("Otağın sahibi növbəti əməliyyatı seçir..."), 19, Vurgu)];
			V->AddSlot().AutoHeight().HAlign(HAlign_Left)[Duyme(TEXT("Otaqdan çıx"), [this] { Gi->AnaMenyu(); }, 22, false, 210)];
			return NeticeYeri(V);
		}
		const int32 Nv = G->SNo + 1;
		if (b && Nv < Ssenariler::Hami().Num()) D->AddSlot().AutoWidth().Padding(0, 0, 8, 0)[Duyme(FString::Printf(TEXT("Növbəti: %s"), Ssenariler::Hami()[Nv].Ad), [this, Nv] { Gi->Secilen = Nv; Gi->Silah.Reset(); Gi->Ac(EMenyu::SECIM); }, 22, true, 290)];
		if (bQb) {
			if (b) D->AddSlot().AutoWidth().Padding(0, 0, 8, 0)[Duyme(TEXT("Başqa əməliyyat"), [this] { Gi->Planla(); }, 22, true, 240)];
			D->AddSlot().AutoWidth().Padding(0, 0, 8, 0)[Duyme(TEXT("Planı dəyiş"), [this] { Gi->Planla(true); }, 22, !b, 210)];
		}
		D->AddSlot().AutoWidth().Padding(0, 0, 8, 0)[Duyme(TEXT("Yenidən"), [this] { Gi->Basla(Oyun()->SNo); }, 22, !b && !bQb, 190)];
		D->AddSlot().AutoWidth()[Duyme(TEXT("Əsas menyu"), [this] { Gi->AnaMenyu(); }, 22, false, 210)];
		V->AddSlot().AutoHeight().Padding(0, 34, 0, 0)[D];
		return NeticeYeri(V);
	}
	TSharedRef<SWidget> KomandaNetice(const ATaktikiOyun *G) {
		const int32 Tr = G->Terefim(), Fr = (G->Xal[0] - G->Xal[1]) * (Tr ? -1 : 1);
		TSharedRef<SVerticalBox> V = SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Yazi(Fr > 0 ? TEXT("Qələbə") : (Fr < 0 ? TEXT("Məğlubiyyət") : TEXT("Heç-heçə")), 54, Fr >= 0 ? Ag : Qirmizi, true)]
			+ SVerticalBox::Slot().AutoHeight().Padding(3, 2, 0, 24)[Yazi(FString::Printf(TEXT("%s.   %d : %d"), G->S->Ad, G->Xal[Tr], G->Xal[1 - Tr]), 26, Vurgu, true)];
		auto Str = [&](const FString &A, const FString &B, const FString &C, const FLinearColor &R) {
			V->AddSlot().AutoHeight().Padding(3, 0, 0, 7)[SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(320)[Yazi(A, 19, R)]] + SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(150)[Yazi(B, 19, R)]] + SHorizontalBox::Slot().AutoWidth()[Yazi(C, 19, R)]];
		};
		Str(TEXT("Oyunçu"), TEXT("vurub"), TEXT("həlak olub"), Boz);
		TArray<ATaktikiHesab *> L;
		for (APlayerState *P : G->PlayerArray)
			if (ATaktikiHesab *H = Cast<ATaktikiHesab>(P)) L.Add(H);
		L.Sort([](const ATaktikiHesab &A, const ATaktikiHesab &B) { return A.Oldurme > B.Oldurme; });
		for (const ATaktikiHesab *H : L) Str(H->GetPlayerName(), FString::FromInt(H->Oldurme), FString::FromInt(H->Olum), H->Komanda == Tr ? Yasil : Qirmizi);
		TSharedRef<SHorizontalBox> D = SNew(SHorizontalBox);
		if (Gi->EvSahibi()) D->AddSlot().AutoWidth().Padding(0, 0, 8, 0)[Duyme(TEXT("Yenidən"), [this] { Gi->Basla(Oyun()->SNo); }, 22, true, 190)];
		D->AddSlot().AutoWidth()[Duyme(TEXT("Otaqdan çıx"), [this] { Gi->AnaMenyu(); }, 22, false, 210)];
		V->AddSlot().AutoHeight().Padding(0, 30, 0, 0)[D];
		return NeticeYeri(V);
	}
	TSharedRef<SWidget> NeticeYeri(const TSharedRef<SVerticalBox> &V) const {
		return SNew(SOverlay)
			+ SOverlay::Slot()[SNew(SImage).Image(Ag1()).ColorAndOpacity(FLinearColor(0, 0, 0, .45f))]
			+ SOverlay::Slot().HAlign(HAlign_Left)[Kolge(1400, .92)]
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(110, 0)[V];
	}

	TSharedRef<SWidget> Yukle() {
		const FSsenari &S = *Ssenariler::Nomre(Gi->Secilen);
		const bool bQb = !Gi->bAnaya && Gi->Secilen == Ssenariler::QARABAG;
		TSharedRef<SWidget> Zolaq = SNew(SBox).HeightOverride(5.f).WidthOverride(520.f).Visibility(bQb ? EVisibility::Visible : EVisibility::Collapsed)[SNew(SOverlay)
			+ SOverlay::Slot()[SNew(SImage).Image(Ag1()).ColorAndOpacity(FLinearColor(1, 1, 1, .12f))]
			+ SOverlay::Slot().HAlign(HAlign_Left)[SNew(SBox).WidthOverride_Lambda([G = TWeakObjectPtr<UTaktikiGi>(Gi)] { // ərazinin hazırlığı
				const ADunya *Dn = G.IsValid() ? ADunya::Al(G->GetWorld()) : nullptr;
				return FOptionalSize(float(520 * (Dn ? Dn->Pay() : 0)));
			})[SNew(SImage).Image(Ag1()).ColorAndOpacity(Vurgu)]]];
		return SNew(SOverlay)
			+ SOverlay::Slot()[SNew(SImage).Image(Ag1()).ColorAndOpacity(Qara)]
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(110, 90)[SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[Yazi(Gi->bAnaya ? TEXT("TAKTİKİ") : S.Ad, 72, Ag, true)]
				+ SVerticalBox::Slot().AutoHeight().Padding(3, 0, 0, 20)[Yazi(Gi->bAnaya ? FString() : FString::Printf(TEXT("%s.  %s"), S.AltAd, S.Vaxt), 22, Vurgu)]
				+ SVerticalBox::Slot().AutoHeight().Padding(3, 0, 0, 0)[Yazi(bQb ? TEXT("Ərazi hazırlanır: relyef, yollar, binalar, meşə") : TEXT("Yüklənir..."), 18, Boz)]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(3, 12, 0, 0)[Zolaq]];
	}
};

/// Ekranın altında yazışma sətri
class SYazisma : public SCompoundWidget {
public:
	SLATE_BEGIN_ARGS(SYazisma) {}
	SLATE_END_ARGS()
	TSharedPtr<SEditableText> Q;
	void Construct(const FArguments &, UTaktikiGi *InG, bool bKomanda) {
		const TWeakObjectPtr<UTaktikiGi> Gi = InG;
		SetVisibility(EVisibility::SelfHitTestInvisible);
		ChildSlot.HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0, 0, 24, 262)[SNew(SBox).WidthOverride(550)[SNew(SBorder).BorderImage(Ag1()).BorderBackgroundColor(Lovhe).Padding(FMargin(14, 9))[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 12, 0)[Yazi(bKomanda ? TEXT("komanda") : TEXT("hamı"), 17, bKomanda ? Yasil : Vurgu, true)]
			+ SHorizontalBox::Slot().VAlign(VAlign_Center)[SAssignNew(Q, SEditableText).Font(Sr(19)).ColorAndOpacity(Ag).ClearKeyboardFocusOnCommit(false)
				.OnTextCommitted_Lambda([Gi, bKomanda](const FText &T, ETextCommit::Type N) {
					if (!Gi.IsValid()) return;
					if (N == ETextCommit::OnEnter)
						if (auto *C = Cast<ATaktikiNezaret>(Gi->GetFirstLocalPlayerController()); C && !T.IsEmptyOrWhitespace()) C->ServerYazi(T.ToString(), bKomanda);
					Gi->YaziBagla();
				})
				.OnKeyDownHandler_Lambda([Gi](const FGeometry &, const FKeyEvent &E) {
					if (E.GetKey() != EKeys::Escape || !Gi.IsValid()) return FReply::Unhandled();
					Gi->YaziBagla();
					return FReply::Handled();
				})]]]];
	}
};

// ---------- oyun nümunəsi ----------
bool UTaktikiGi::EvSahibi() const { return GetWorld() && GetWorld()->GetNetMode() == NM_ListenServer; }
bool UTaktikiGi::Onlayn() const { return GetWorld() && GetWorld()->GetNetMode() != NM_Standalone; }
void UTaktikiGi::YaziAc(bool bKomanda) {
	UGameViewportClient *V = GetGameViewportClient();
	APlayerController *C = GetFirstLocalPlayerController();
	if (!V || !C || YaziV) return;
	const TSharedRef<SYazisma> Y = SNew(SYazisma, this, bKomanda);
	YaziV = Y;
	V->AddViewportWidgetContent(Y, 50);
	if (const ATaktikiOyun *G = ATaktikiOyun::Al(this); G && G->Oyuncu()) G->Oyuncu()->bIdare = false;
	C->SetInputMode(FInputModeUIOnly().SetWidgetToFocus(Y->Q).SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways));
	FSlateApplication::Get().SetKeyboardFocus(Y->Q);
}
void UTaktikiGi::YaziBagla() {
	if (!YaziV) return;
	// yazı sahəsinin öz hadisəsinin içindən silinmir: növbəti kadrda bağlanır
	const TSharedPtr<SWidget> K = YaziV;
	YaziV.Reset();
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this, [this, K](float) {
		if (UGameViewportClient *V = GetGameViewportClient()) V->RemoveViewportWidgetContent(K.ToSharedRef());
		if (Sh == EMenyu::YOX && !YaziV) {
			if (APlayerController *C = GetFirstLocalPlayerController()) C->SetInputMode(FInputModeGameOnly()), C->FlushPressedKeys();
			if (const ATaktikiOyun *G = ATaktikiOyun::Al(this); G && G->Oyuncu()) G->Oyuncu()->bIdare = true;
		}
		return false;
	}));
}
void UTaktikiGi::KanalAc() {
	if (Kanal && Kanal->bEv && Kanal->Hal() != FKanal::EHal::XETA) return;
	Kanal.Reset();
	bKanalQos = false;
	Kanal = FKanal::EvAc();
}
/// İnternet otağının gedişi: ev sahibində oyunun portu bildirilir, dostda kanal hazır olan kimi oyuna keçilir
bool UTaktikiGi::KanalTik(float) {
	if (static const bool bSn = FParse::Param(FCommandLine::Get(), TEXT("KanalEv")); bSn) { // sınaq: kod özü alınır və fayla yazılır
		static bool bYz = false;
		if (!Kanal) KanalAc();
		if (Kanal && !bYz && Kanal->Hal() == FKanal::EHal::HAZIR) bYz = FFileHelper::SaveStringToFile(Kanal->Kod(), *(FPaths::ProjectSavedDir() / TEXT("Sinaq/kanal_kod.txt")));
	}
	if (!Kanal) return true;
	if (Kanal->bEv) {
		const ATaktikiOyun *G = ATaktikiOyun::Al(this);
		Kanal->OyunPort = EvSahibi() && G && G->S && G->HasActorBegunPlay() ? GetWorld()->URL.Port : 0;
	} else if (bKanalQos && Kanal->Hal() == FKanal::EHal::HAZIR) {
		bKanalQos = false;
		Qosul(FString::Printf(TEXT("127.0.0.1:%d"), Kanal->YerliPort()));
	} else if (bKanalQos && Kanal->Hal() == FKanal::EHal::XETA) {
		Bildiris = Kanal->Yazi();
		KanalBagla();
		if (Sh == EMenyu::ONLAYN) Ac(EMenyu::ONLAYN);
	}
	return true;
}
void UTaktikiGi::Shutdown() {
	KanalBagla();
	Super::Shutdown();
}
/// Başqasının otağına qoşul
void UTaktikiGi::Qosul(const FString &Un) {
	FString U = Un.TrimStartAndEnd();
	if (FKanal::Koddur(U)) { // kod: əvvəl kanal qurulur, menyu açıq qalır
		Bildiris.Reset();
		Kanal.Reset();
		Kanal = FKanal::Qosul(U);
		bKanalQos = true;
		return;
	}
	if (!U.Contains(TEXT(":"))) U += TEXT(":7777");
	Bildiris.Reset();
	bAnaya = true;
	if (ULanAxtar *L = GetSubsystem<ULanAxtar>()) L->Axtar(false);
	Ac(EMenyu::YUKLE);
	const FString Url = U;
	UE_LOG(LogTaktiki, Display, TEXT("QOŞULUR %s"), *Url);
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this, [this, Url](float) {
		if (APlayerController *C = GetFirstLocalPlayerController()) C->ClientTravel(Url, TRAVEL_Absolute);
		return false;
	}), .15f);
}
void UTaktikiGi::Init() {
	Super::Init();
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UTaktikiGi::KanalTik), .1f);
	{
		IAssetRegistry &R = FAssetRegistryModule::GetRegistry();
		const TArray<FString> Q = { TEXT("/Game/Silah"), TEXT("/Game/Ses"), TEXT("/Game/Model"), TEXT("/Game/Esger") };
		R.ScanPathsSynchronous(Q);
		TArray<FSoftObjectPath> Y;
		for (const FString &A : Q) {
			TArray<FAssetData> L;
			R.GetAssetsByPath(FName(*A), L, true);
			for (const FAssetData &X : L) Y.Add(X.GetSoftObjectPath());
		}
		const double T0 = FPlatformTime::Seconds();
		Yuklenen = UAssetManager::GetStreamableManager().RequestAsyncLoad(Y, [T0, N = Y.Num()] { UE_LOG(LogTaktiki, Display, TEXT("YÜKLƏNDİ: %d fayl, %.1f s"), N, FPlatformTime::Seconds() - T0); });
	}
	if (GEngine) {
		GEngine->OnNetworkFailure().AddWeakLambda(this, [this](UWorld *, UNetDriver *, ENetworkFailure::Type T, const FString &M) {
			UE_LOG(LogTaktiki, Warning, TEXT("ŞƏBƏKƏ XƏTASI %s: %s"), ENetworkFailure::ToString(T), *M);
			if (EvSahibi()) return; // bir oyunçunun qopması otağı bağlamır
			if (Bildiris == TEXT("Otaq doludur")) return;
			Bildiris = M == TEXT("Otaq doludur") ? M : T == ENetworkFailure::ConnectionLost || T == ENetworkFailure::ConnectionTimeout ? FString(TEXT("Bağlantı kəsildi. Otaq bağlanıb və ya şəbəkə yoxdur.")) : FString(TEXT("Otağa qoşulmaq alınmadı."));
		});
		GEngine->OnTravelFailure().AddWeakLambda(this, [this](UWorld *, ETravelFailure::Type T, const FString &M) {
			UE_LOG(LogTaktiki, Warning, TEXT("KEÇİD XƏTASI %s: %s"), ETravelFailure::ToString(T), *M);
			Bildiris = TEXT("Otağa qoşulmaq alınmadı. Ünvanı yoxla.");
			if (Sh == EMenyu::YUKLE) Ac(EMenyu::ONLAYN);
		});
	}
	Sx = Cast<UTaktikiSaxla>(UGameplayStatics::LoadGameFromSlot(TEXT("gedis"), 0));
	if (!Sx) Sx = NewObject<UTaktikiSaxla>(this);
	FParse::Value(FCommandLine::Get(), TEXT("Ad="), Sx->Ad); // sınaq: iki proqram eyni saxlanmış adı oxuyur
	Ses::Ana = Sx->Ses;
	if (UGameUserSettings *U = GEngine ? GEngine->GetGameUserSettings() : nullptr) {
		const bool bSinaq = FParse::Param(FCommandLine::Get(), TEXT("unattended"));
		if (int32 Kf = -1; FParse::Value(FCommandLine::Get(), TEXT("Keyfiyyet="), Kf)) { // sınaq: 0..3, yadda saxlanmır
			Scalability::FQualityLevels Q = Scalability::GetQualityLevels();
			Q.SetFromSingleQualityLevel(Kf);
			FParse::Value(FCommandLine::Get(), TEXT("Miqyas="), Q.ResolutionQuality); // sınaq: daxili ayırdetmə, faizlə
			Scalability::SetQualityLevels(Q);
		} else if (!bSinaq && !Sx->bEkranQuruldu) { // ilk açılış: tam ekran, 60 FPS-ə uyğun keyfiyyət
			Sx->bEkranQuruldu = true;
			const FIntPoint Ek = U->GetDesktopResolution();
			U->SetOverallScalabilityLevel(2);
			U->SetTextureQuality(3);
			U->SetResolutionScaleValueEx(Ek.Y > 1440 ? 50 : Ek.Y > 1080 ? 59 : 77);
			U->SetFullscreenMode(EWindowMode::WindowedFullscreen);
			U->SetScreenResolution(Ek);
			Scalability::FQualityLevels Q; // mühərrik hələ tam açılmayıb: ApplySettings keyfiyyəti bu anda tətbiq etmir
			Q.SetFromSingleQualityLevel(2);
			Q.TextureQuality = 3;
			Q.ResolutionQuality = U->GetResolutionScaleNormalized() * 100;
			Scalability::SetQualityLevels(Q);
			U->ApplySettings(false);
			Saxla();
		}
	}
	for (int32 I = 0; I < Ssenariler::Hami().Num(); I++)
		if (!Sx->Ulduz.Contains(Ssenariler::Hami()[I].Kod)) { // davam etmək üçün ilk bitməmiş əməliyyat seçili olsun
			Secilen = I;
			break;
		}
}
void UTaktikiGi::Saxla() { UGameplayStatics::SaveGameToSlot(Sx, TEXT("gedis"), 0); }
int32 UTaktikiGi::CemUlduz() const {
	int32 N = 0;
	for (const FSsenari &S : Ssenariler::Hami())
		if (const int32 *U = Sx->Ulduz.Find(S.Kod)) N += *U;
	return N;
}
void UTaktikiGi::NeticeYaz(const FString &Kod, int32 U, double V) {
	int32 &A = Sx->Ulduz.FindOrAdd(Kod);
	A = FMath::Max(A, U);
	float &B = Sx->Vaxt.FindOrAdd(Kod);
	B = B > 0 ? FMath::Min(B, float(V)) : float(V);
	Saxla();
}
void UTaktikiGi::Tetbiq() {
	Ses::Ana = Sx->Ses;
	if (const ATaktikiOyun *G = ATaktikiOyun::Al(this); G && G->Oyuncu()) {
		G->Oyuncu()->Hessas = Sx->Hessas;
		G->Oyuncu()->BazaFov = Sx->Fov;
		G->Oyuncu()->NisRejim = FMath::Clamp(Sx->NisRejim, 0, 2);
	}
}
FString UTaktikiGi::EsasSilah() const {
	static const FSsenari Adi{};
	const FSsenari *S = Ssenariler::Nomre(Secilen);
	return Silah.IsEmpty() ? FString((S ? S : &Adi)->Silah) : Silah;
}
FString UTaktikiGi::TapancaAd() const {
	static const FSsenari Adi{};
	const FSsenari *S = Ssenariler::Nomre(Secilen);
	return Tapanca.IsEmpty() ? FString((S ? S : &Adi)->Tapanca) : Tapanca;
}
void UTaktikiGi::SilahxanaAc(EMenyu Geri) {
	const ATaktikiOyun *G = ATaktikiOyun::Al(this);
	if (Geri == EMenyu::PLAN) Secilen = Ssenariler::QARABAG;
	else if (G && G->S) Secilen = G->SNo;
	Sinif = FMath::Max(0, int32(Silahlar::S(EsasSilah()).Sinif)); // əldəki silahın bölməsi açılır
	SilahdanGeri = Geri;
	Ac(EMenyu::SILAHXANA);
}
void UTaktikiGi::Ac(EMenyu S) {
	UGameViewportClient *V = GetGameViewportClient();
	APlayerController *C = GetFirstLocalPlayerController();
	if (!V) return;
	const EMenyu On = Sh;
	if (Vid) V->RemoveViewportWidgetContent(Vid.ToSharedRef());
	if (On == EMenyu::PLAN && S == EMenyu::SILAHXANA) PlanVid = Vid;
	Vid.Reset();
	Sh = S;
	if (S != EMenyu::YOX) YaziBagla();
	const ATaktikiOyun *G = ATaktikiOyun::Al(this);
	const bool bOyunda = G && G->S;
	if (G && G->Oyuncu()) G->Oyuncu()->bIdare = S == EMenyu::YOX;
	if (bOyunda && !Onlayn()) UGameplayStatics::SetGamePaused(this, S == EMenyu::FASILE || S == EMenyu::AYAR || S == EMenyu::NETICE || S == EMenyu::SILAHXANA);
	if (On == EMenyu::SILAHXANA && S != EMenyu::SILAHXANA) {
		if (GetWorld()) AVitrin::Al(GetWorld())->Destroy();
		if (Secilen == Ssenariler::QARABAG && Sx && (Sx->Silah != Silah || Sx->Tapanca != Tapanca)) Sx->Silah = Silah, Sx->Tapanca = Tapanca, Saxla();
		if (bOyunda && !Onlayn() && G->Oyuncu()) G->Oyuncu()->SilahDeyis(EsasSilah(), TapancaAd()); // onlayn oyunda növbəti canlananda verilir
	}
	if (S == EMenyu::YOX) {
		if (C) {
			C->bShowMouseCursor = false;
			C->SetInputMode(FInputModeGameOnly());
			C->FlushPressedKeys();
		}
		return;
	}
	const bool bDavam = S == EMenyu::PLAN && On == EMenyu::SILAHXANA && PlanVid;
	TSharedRef<SWidget> M = bDavam ? PlanVid.ToSharedRef() : S == EMenyu::PLAN ? Planlama::Yarat(this) : StaticCastSharedRef<SWidget>(SNew(SMenyu, this, S, On));
	if (S != EMenyu::SILAHXANA) PlanVid.Reset();
	if (bDavam) Planlama::Emr(TEXT("yenilə"));
	Vid = M;
	V->AddViewportWidgetContent(M, 100);
	if (C) {
		C->bShowMouseCursor = S != EMenyu::YUKLE;
		C->SetInputMode(FInputModeUIOnly().SetWidgetToFocus(M).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
	}
}
void UTaktikiGi::Kec(const FString &Xerite, const FString &Sc) {
	Ac(EMenyu::YUKLE);
	// yükləmə ekranı bir neçə kadr çəkilsin, sonra xəritə açılır (açılış müddətində son kadr ekranda qalır)
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this, [this, Xerite, Sc](float) {
		UGameplayStatics::SetGamePaused(this, false); // Vid burada sıfırlanmır: mühərrik səhifəni özü silmir, yeni xəritədə Ac() ekrandan götürür
		UGameplayStatics::OpenLevel(this, FName(*(TEXT("/Game/Xerite/") + Xerite)), true, Sc);
		return false;
	}), .15f);
}
void UTaktikiGi::Basla(int32 No) {
	const FSsenari *S = Ssenariler::Nomre(No);
	if (!S) return;
	Secilen = No;
	bAnaya = false;
	if (Ssenariler::Meydandir(No)) Rejim = 2;
	if (EvSahibi()) { // otaqdakılar da yeni xəritəyə gedir
		const ATaktikiOyun *G = ATaktikiOyun::Al(this);
		const int32 Rj = Ssenariler::Meydandir(No) ? 2 : 1;
		(void)G;
		Ac(EMenyu::YUKLE);
		const FString Url = FString::Printf(TEXT("/Game/Xerite/%s?listen?Rejim=%d?Ssenari=%s"), S->Xerite, Rj, S->Kod);
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this, [this, Url](float) {
			if (UWorld *W = GetWorld()) W->ServerTravel(Url, true);
			return false;
		}), .15f);
		return;
	}
	Kec(S->Xerite, (Rejim ? FString::Printf(TEXT("listen?Rejim=%d?"), Rejim) : FString()) + FString::Printf(TEXT("Ssenari=%s"), S->Kod));
}
void UTaktikiGi::Planla(bool bDavam) {
	bAnaya = true;
	if (Silah.IsEmpty() && Tapanca.IsEmpty() && Sx) Silah = Sx->Silah, Tapanca = Sx->Tapanca; // əvvəlki oyunda seçilən
	bPlanDavam = bDavam && Emr.bHazir;
	Rejim = 0;
	Kec(TEXT("Qarabag"), TEXT("Ssenari=qarabag_plan"));
}
void UTaktikiGi::DoyuseBasla() {
	Emr.bHazir = true;
	bAnaya = false;
	Rejim = 0;
	Secilen = Ssenariler::QARABAG;
	Kec(TEXT("Qarabag"), FString(TEXT("Ssenari=")) + Emeliyyat::Ssenari(Emr)->Kod);
}
void UTaktikiGi::AnaMenyu() {
	if (Kanal && !Kanal->bEv) KanalBagla();
	bAnaya = true;
	Rejim = 0;
	Kec(TEXT("Susa"), TEXT("Menyu"));
}
