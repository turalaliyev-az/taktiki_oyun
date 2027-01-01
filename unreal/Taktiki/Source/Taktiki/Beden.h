#pragma once
#include "Umumi.h"

/// Bədən hissəsinin növü
enum class EHisse : uint8 { Bas, Boyun, Sine, Qarin, Bazu, Said, Bud, Baldir, Say };

/// Zərbə zonaları: 0-3 mərkəz, sonra sol (4-7) və sağ (8-11) ətraflar
namespace Zona {
inline constexpr int32 SAY = 12, YOX = -1;
inline constexpr EHisse Hisse(int32 Z) { return EHisse(Z < 8 ? Z : Z - 4); }
inline constexpr int32 Teref(int32 Z) { return Z < 4 ? 0 : (Z < 8 ? -1 : 1); }
}

struct FYara {
	EHisse Hisse;
	TArray<const TCHAR *> Organ;
	double Axin = 0; ///< qan itkisi, l/dəq
	bool bSarildi = false;
};

/// İnsan anatomiyası: orqanlar bədən zonasının daxilində həndəsi olaraq yerləşir (parça + radius, metr).
/// Zona fəzası: +x sağ, +y yuxarı, -z ön.
class TAKTIKI_API FBeden {
public:
	double Qan = 5.0;
	TArray<FYara> Yaralar;
	double Agri = 0, Sok = 0;
	double UrekT = -1; ///< ürək zədəsindən sonra huşun qaldığı saniyələr
	bool bOlu = false, bHussuz = false, bIflic = false;
	double Ayaq = 1, Qol = 1, Nefes = 1;
	FString Sebeb;
	double Qulaq = 0; ///< müvəqqəti karlıq (s)
	bool bOlmez = false; ///< sınaq rejimi
	/// Oyunçunun bədəni: yara onu yavaşladır, amma yerində dondurmur. Sarınandan sonra sağalır, huşunu itirəndə bir neçə saniyəyə ya ayılır, ya ölür
	bool bOyuncu = false;
	double AyilT = -1; ///< huşsuz oyunçunun taleyi həll olunana qədər qalan saniyələr
	int32 Ayilma = 0;  ///< neçə dəfə ayıldıb
	bool bKomek = false; ///< huşsuz ikən yaxında kömək edən var
	static constexpr double AYAQ_MIN = .45, HUS_T = 5;

	static const TCHAR *HisseAdi(EHisse H);
	/// Lokal kanal A->B (m), verilən enerji (J) -> zədələnmiş orqanların adları
	TArray<const TCHAR *> Yarala(EHisse H, const FVector &A, const FVector &B, double Enerji, double Cap, double K = 1.0);
	void ZireheDeydi(double Enerji);
	void Dalga(double Kpa); ///< partlayış təzyiqi
	void Oldur(const FString &S);
	double Axin() const;
	void Yenile(double Dt);
	/// Döyüş qabiliyyəti 0..1
	double Gucu() const;
	/// Ən çox qanaxan sarınmamış yara (yoxdursa nullptr)
	FYara *Sarinacaq();
	void Sari(FYara &Y);
	void Ayilt(bool bSari); ///< özünə gəldi; bSari: yoldaşı yaralarını sarıdı
	bool SarinmamisAyaq() const;
};
