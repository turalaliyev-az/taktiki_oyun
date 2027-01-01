#pragma once
#include "Brushes/SlateColorBrush.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Text/STextBlock.h"

/// Menyuların ümumi görünüşü: rənglər, şrift, mətn
namespace Gorunus {
inline const FLinearColor Ag(.84f, .87f, .84f), Boz(.38f, .42f, .40f), Vurgu(1, .56f, .13f), Yasil(.36f, .80f, .48f), Qirmizi(.95f, .20f, .10f), Qara(.004f, .006f, .006f, 1), Lovhe(.012f, .016f, .016f, .90f), Setir(.030f, .036f, .036f, .85f), SetirUst(.060f, .070f, .068f, .95f);

inline FSlateFontInfo Sr(double Px, bool bQalin = false) {
	static TSharedPtr<FStandaloneCompositeFont> F;
	if (!F) {
		F = MakeShared<FStandaloneCompositeFont>();
		F->DefaultTypeface.AppendFont(TEXT("Regular"), FPaths::ProjectContentDir() / TEXT("Srift/Inter-Regular.otf"), EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
		F->DefaultTypeface.AppendFont(TEXT("Bold"), FPaths::ProjectContentDir() / TEXT("Srift/Inter-Bold.otf"), EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
	}
	return FSlateFontInfo(TSharedPtr<const FCompositeFont>(F), float(Px * .75), bQalin ? TEXT("Bold") : TEXT("Regular"));
}
inline const FSlateBrush *Ag1() {
	static const FSlateColorBrush B(FLinearColor::White);
	return &B;
}
inline const FButtonStyle &Bos() { // görünməz düymə: rəngi içindəki çərçivə verir
	static const FButtonStyle S = FButtonStyle().SetNormal(FSlateNoResource()).SetHovered(FSlateNoResource()).SetPressed(FSlateNoResource()).SetDisabled(FSlateNoResource()).SetNormalPadding(0).SetPressedPadding(0);
	return S;
}
inline TSharedRef<STextBlock> Yazi(const FString &S, double Px, const FLinearColor &C = Ag, bool bQalin = false, bool bSarinsin = false) {
	return SNew(STextBlock).Text(FText::FromString(S)).Font(Sr(Px, bQalin)).ColorAndOpacity(C).AutoWrapText(bSarinsin).LineHeightPercentage(bSarinsin ? 1.18f : 1.f);
}
} // namespace Gorunus
