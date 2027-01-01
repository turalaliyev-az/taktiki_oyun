#pragma once
#include "Engine/LocalPlayer.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "Umumi.h"
#include "Sebeke.generated.h"

class FSocket;
class IVoiceCapture;
class IVoiceDecoder;
class IVoiceEncoder;
class UAudioComponent;
class USoundWaveProcedural;

/// Oyunçunun hesabı: ad mühərrikin öz PlayerName sahəsindədir
UCLASS()
class TAKTIKI_API ATaktikiHesab : public APlayerState {
	GENERATED_BODY()
public:
	ATaktikiHesab() { SetNetUpdateFrequency(10); }
	UPROPERTY(Replicated) uint8 Komanda = 0;
	UPROPERTY(Replicated) int16 Oldurme = 0;
	UPROPERTY(Replicated) int16 Olum = 0;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const override;
};

/// Serverə göndərilən ad: menyuda yazılan addır (mühərrik susmaya görə kompüterin adını göndərir)
UCLASS()
class TAKTIKI_API UTaktikiYerli : public ULocalPlayer {
	GENERATED_BODY()
public:
	virtual FString GetNickname() const override;
};

/// Yalnız serverdə olan nazik qat: qoşulma, yerləşdirmə. Oyunun özü ATaktikiOyun-dadır
UCLASS()
class TAKTIKI_API ATaktikiRejim : public AGameModeBase {
	GENERATED_BODY()
public:
	ATaktikiRejim();
	virtual void StartPlay() override;
	virtual void PreLogin(const FString &Secim, const FString &Unvan, const FUniqueNetIdRepl &Id, FString &Xeta) override;
	virtual FString InitNewPlayer(APlayerController *C, const FUniqueNetIdRepl &Id, const FString &Secim, const FString &Portal) override;
	virtual void HandleStartingNewPlayer_Implementation(APlayerController *C) override;
	virtual void Logout(AController *C) override;
	static constexpr int32 MAKS_BIRGE = 4, MAKS_KOMANDA = 12;
};

/// Oyunçunun şəbəkə kanalı: yazışma, səsli danışıq, həlak olandan sonra müşahidə
UCLASS()
class TAKTIKI_API ATaktikiNezaret : public APlayerController {
	GENERATED_BODY()
public:
	ATaktikiNezaret();
	virtual void PlayerTick(float Dt) override;
	virtual void EndPlay(const EEndPlayReason::Type R) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const override;
	virtual void PreClientTravel(const FString &Url, ETravelType T, bool bSeamless) override;

	double OlumT = -1; ///< serverdə: canlanmaya qalan saniyə
	UPROPERTY(Replicated) uint8 CanlanT = 0;

	UFUNCTION(Server, Reliable) void ServerYazi(const FString &S, bool bKomanda);
	UFUNCTION(Client, Reliable) void KlientYazi(const FString &Kim, const FString &S, uint8 Teref, bool bKomanda);
	UFUNCTION(Server, Unreliable) void ServerSes(const TArray<uint8> &D);
	UFUNCTION(Client, Unreliable) void KlientSes(APlayerState *Kim, const TArray<uint8> &D, bool bRadio);

	bool Danisir() const { return bDanisir; }
	float Seviyye = 0; ///< mikrofonun səviyyəsi 0..1
	bool MikrofonVar() const { return Tutma.IsValid() || !bTutmaCehd; }
	/// Son yarım saniyədə danışanlar
	TArray<FString> Danisanlar() const;
	const AActor *Baxilan() const { return Bax.Get(); }

private:
	struct FDanisan { TSharedPtr<IVoiceDecoder> D; TWeakObjectPtr<UAudioComponent> C; TWeakObjectPtr<USoundWaveProcedural> W; double T = -9; float A = 0, B = 0, X0 = 0; };
	TMap<TWeakObjectPtr<APlayerState>, FDanisan> Gelen;
	TSharedPtr<IVoiceCapture> Tutma;
	TSharedPtr<IVoiceEncoder> Kodla;
	TArray<uint8> Ham;
	bool bDanisir = false, bTutmaCehd = false, bSinaqTon = false;
	double TonT = 0, OluT = 0, YaziT = -9;
	int32 BaxNo = 0;
	UPROPERTY() TObjectPtr<class ACameraActor> Mus;
	TWeakObjectPtr<AActor> Bax;
	void SesTick(float Dt);
	void Musahide(float Dt);
	static constexpr int32 TEZLIK = 16000;
};

/// Yerli şəbəkədə oyun axtarışı: ev sahibi cavab verir, axtaran siyahını yığır (UDP 47777)
UCLASS()
class TAKTIKI_API ULanAxtar : public UGameInstanceSubsystem, public FTickableGameObject {
	GENERATED_BODY()
public:
	struct FOtaq { FString Ad, Unvan, Kod; int32 Say = 0, Maks = 0, Rejim = 0; double T = 0; };
	TArray<FOtaq> Otaqlar;
	void Axtar(bool b);
	virtual void Deinitialize() override { Bagla(); Super::Deinitialize(); }
	virtual void Tick(float Dt) override;
	virtual bool IsTickableWhenPaused() const override { return true; }
	virtual bool IsTickable() const override { return !IsTemplate(); }
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(ULanAxtar, STATGROUP_Tickables); }
	static FString OzUnvan(); ///< bu kompüterin şəbəkə ünvanı

private:
	FSocket *Sk = nullptr;
	bool bAxtar = false, bEv = false;
	double T = 0;
	bool Ac(int32 Port);
	void Bagla();
	static constexpr int32 PORT = 47777;
};
