#pragma once
#include "HAL/Runnable.h"
#include "HAL/PlatformProcess.h"
#include "Umumi.h"
#include <atomic>

/// İnternet otağı: routerdə heç nə açmadan dostla oyun.
/// Ev sahibi cloudflared kanalı açır və kod alır. Dost kodu yazır, kanalla tanış olurlar, sonra iki kompüter bir-birinə birbaşa UDP "deşik" açır.
/// Birbaşa alınmasa, oyun paketləri kanalın özü ilə gedir. Oyunun şəbəkəsi yalnız bu kompüterdəki 127.0.0.1 portunu görür.
class TAKTIKI_API FKanal : public FRunnable {
public:
	enum class EHal : uint8 { QURULUR, HAZIR, XETA };
	static TSharedPtr<FKanal> EvAc();                     ///< ev sahibi: kod alır
	static TSharedPtr<FKanal> Qosul(const FString &Kod);  ///< dost: kodla qoşulur
	static bool Koddur(const FString &S);                 ///< "söz-söz-söz" və ya tam keçid
	static FString Temizle(const FString &S);
	virtual ~FKanal() override;

	EHal Hal() const { return EHal(H.load()); }
	FString Kod() const;                 ///< dosta göndərilən söz
	FString Yazi() const;                ///< vəziyyətin izahı
	int32 Qonaq() const { return Qn; }   ///< kanala qoşulu dostların sayı
	bool Birbasa() const { return bBir; } ///< hamısı birbaşa bağlıdır
	int32 Gecikme() const { return Ms; } ///< gediş-gəliş, ms (birbaşa bağlantıda)
	int32 YerliPort() const { return Lp; } ///< dostda: oyun 127.0.0.1-in bu portuna qoşulur
	bool OyunVar() const { return bOyun; } ///< dostda: ev sahibi oyunu başladıb
	std::atomic<int32> OyunPort{ 0 };    ///< ev sahibində: oyunun UDP portu (0: hələ başlamayıb)
	bool bEv = false;

	virtual uint32 Run() override;
	virtual void Stop() override { bDayan = true; }

private:
	FKanal() = default;
	void Baslat();
	void De(const FString &S, EHal Hl);
	void EvIsi();
	void DostIsi();
	FRunnableThread *Sap = nullptr;
	FProcHandle Pr;
	void *Oxu = nullptr, *Yz = nullptr;
	std::atomic<uint8> H{ 0 };
	std::atomic<int32> Qn{ 0 }, Ms{ 0 }, Lp{ 0 };
	std::atomic<bool> bDayan{ false }, bBir{ false }, bOyun{ false };
	mutable FCriticalSection Kl;
	FString KodS, YaziS;
	int32 Tp = 0; ///< kanalın gəldiyi TCP portu
	class FSocket *Din = nullptr;
};
