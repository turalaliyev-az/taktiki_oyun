#pragma once
// Ortaq alətlər. Fizika SI vahidlərindədir (metr, kq, saniyə), Unreal fəzası isə santimetrdir.
#include "CoreMinimal.h"

TAKTIKI_API DECLARE_LOG_CATEGORY_EXTERN(LogTaktiki, Log, All);

/// İki nöqtə arasında yol (sm), tapılmasa boş. FindPathToLocationSynchronously işlədilmir: onun hər yolu yaddaşda qalır və yol toru dəyişəndə yenidən hesablanıb oyunu dondurur
TAKTIKI_API TArray<FVector> YolTap(class UWorld *W, const FVector &A, const FVector &B, const AActor *Kim);

/// Bir kadrı ləngidən işi jurnala yazır: funksiyanın əvvəlində `FUzunIs Is(TEXT("ad"));`
struct FUzunIs {
	const TCHAR *Ad;
	double T = FPlatformTime::Seconds();
	explicit FUzunIs(const TCHAR *A) : Ad(A) {}
	~FUzunIs() {
		if (const double D = FPlatformTime::Seconds() - T; D > .010) UE_LOG(LogTaktiki, Display, TEXT("UZUN %s: %.1f ms"), Ad, D * 1000);
	}
};

inline constexpr double METR = 100.0; ///< 1 m = 100 Unreal vahidi

/// Godot versiyasının koordinatı (x sağ, y yuxarı, -z ön; metr) -> Unreal nöqtəsi (sm)
inline FVector GV(double X, double Y, double Z) { return FVector(X, Z, Y) * METR; }
/// Eyni çevirmə, ölçüsüz istiqamət üçün
inline FVector GY(double X, double Y, double Z) { return FVector(X, Z, Y); }

inline double Hamar(double A, double B, double X) { return FMath::SmoothStep(A, B, X); }
/// Normal paylanma
inline double Qauss(double Orta, double Sapma) {
	const double U = FMath::Max(FMath::FRand(), 1e-7f), V = FMath::FRand();
	return Orta + Sapma * FMath::Sqrt(-2.0 * FMath::Loge(U)) * FMath::Cos(2.0 * UE_DOUBLE_PI * V);
}
inline double Ixtiyari(double A, double B) { return A + (B - A) * FMath::FRand(); }
