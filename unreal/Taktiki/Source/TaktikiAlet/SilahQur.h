#pragma once
#include "DynamicMesh/DynamicMesh3.h"
#include "MeshQur.h"
#include "Silah.h"

/// Silah modelinin bərk cisimlərdən qurulması. Ölçülər mm: +y lülə istiqaməti, +z yuxarı, +x sağ, lülə oxu z = 0.
/// Profil (kənarları yumru), torna, boru, kəsim; normallar bucağa görə sonda hesablanır.
class FSilahHisse {
public:
	using P2 = FVector2D;
	using P3 = FVector3d;
	enum EOx : uint8 { X, Y, Z };
	struct FCisim { UE::Geometry::FDynamicMesh3 M; };

	FSilahHisse(const TCHAR *InAd, const P3 &InPivot = P3::ZeroVector) : Ad(InAd), Pivot(InPivot) {}
	/// (y, z) profilini x oxu üzrə En qalınlığında çıxarır. Fas: kənarın yumruluğu
	int32 Prof(const TArray<P2> &Pr, double En, const TCHAR *Mt, double Fas = .8, double X0 = 0, int32 Seg = 2);
	/// Yuxarıdan görünən (x, y) profili: z oxu üzrə
	int32 ProfZ(const TArray<P2> &Pr, double Z0, double Z1, const TCHAR *Mt, double Fas = .8);
	/// Kəsikdən görünən (x, z) profili: lülə oxu üzrə y0..y1
	int32 ProfY(const TArray<P2> &Pr, double Y0, double Y1, const TCHAR *Mt, double Fas = .8);
	int32 Kub(const P3 &Mr, const P3 &Ol, const TCHAR *Mt, double Fas = .8, int32 Seg = 2);
	/// Fırlanma cismi: (ox boyunca yer, radius)
	int32 Torna(const TArray<P2> &Pr, const TCHAR *Mt, double A = 0, double B = 0, int32 Seg = 36, EOx Ox = Y);
	int32 Sil(double U0, double U1, double R, const TCHAR *Mt, double A = 0, double B = 0, int32 Seg = 24, EOx Ox = Y); ///< kənarı yonulmuş silindr
	int32 Boru(double Y0, double Y1, double R1, double R0, const TCHAR *Mt, double A = 0, double B = 0, int32 Seg = 40, EOx Ox = Y);
	int32 Yay(const P3 &Mr, double R, double Mil, double U0, double U1, const TCHAR *Mt); ///< (y, z) müstəvisində halqa qövsü (dərəcə)
	int32 Mil(const TArray<P3> &Yol, double R, const TCHAR *Mt, int32 Seg = 12); ///< yol boyunca çubuq
	void Kes(int32 I, int32 Alet); ///< Alet cismini I-dən çıxarır
	void Kes(int32 I, const P3 &Mr, const P3 &Ol, double Fas = 0) { Kes(I, Kub(Mr, Ol, TEXT("metal"), Fas)); }
	void Don(int32 I, EOx Ox, double Dr, const P3 &Mr);
	void Kocur(int32 I, const P3 &D);
	int32 Guzgu(int32 I); ///< x-ə görə əks nüsxə
	int32 Son() const { return C.Num() - 1; }
	void Yaz(const TCHAR *Fayl, const TMap<FName, P3> *Noqte = nullptr) const;

	FString Ad;
	P3 Pivot;

private:
	TArray<FCisim> C;
	static int32 Reng(FName N);
	int32 Cokluq(TArray<P2> Pr, double U0, double U1, const TCHAR *Mt, double Fas, int32 Seg, TFunctionRef<P3(double, double, double)> Yr);
	int32 Elave(UE::Geometry::FDynamicMesh3 &&M);
};

/// Bir silahın bütün hissələri və nöqtələri (agiz, sag_el, sol_el, gilz, daraq_yeri)
struct FSilahModel {
	explicit FSilahModel(const TCHAR *InFayl) : Fayl(InFayl) {}
	FString Fayl;
	FSilahHisse G{ TEXT("govde") };
	TArray<TUniquePtr<FSilahHisse>> H;
	TMap<FName, FVector3d> N;
	FSilahHisse &Hisse(const TCHAR *Ad, const FVector3d &Pivot) { return *H.Add_GetRef(MakeUnique<FSilahHisse>(Ad, Pivot)); }
	void Yaz();
};
