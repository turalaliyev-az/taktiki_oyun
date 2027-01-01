#include "Sebeke.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Esger.h"
#include "Gulle.h"
#include "Interfaces/VoiceCapture.h"
#include "Interfaces/VoiceCodec.h"
#include "IPAddress.h"
#include "Kismet/GameplayStatics.h"
#include "Menyu.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Net/UnrealNetwork.h"
#include "Oyuncu.h"
#include "Ses.h"
#include "SocketSubsystem.h"
#include "Sockets.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWaveProcedural.h"
#include "TaktikiOyun.h"
#include "VoiceModule.h"

// ---------- hesab ----------
void ATaktikiHesab::GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const {
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ATaktikiHesab, Komanda);
	DOREPLIFETIME(ATaktikiHesab, Oldurme);
	DOREPLIFETIME(ATaktikiHesab, Olum);
}

FString UTaktikiYerli::GetNickname() const {
	const UTaktikiGi *G = Cast<UTaktikiGi>(GetGameInstance());
	FString A = G && G->Sx ? G->Sx->Ad : FString();
	for (const TCHAR *X : { TEXT("?"), TEXT("="), TEXT("&") }) A = A.Replace(X, TEXT(""));
	return A.TrimStartAndEnd().IsEmpty() ? FString(TEXT("Oyunçu")) : A;
}

// ---------- rejim ----------
ATaktikiRejim::ATaktikiRejim() {
	GameStateClass = ATaktikiOyun::StaticClass();
	PlayerControllerClass = ATaktikiNezaret::StaticClass();
	PlayerStateClass = ATaktikiHesab::StaticClass();
	HUDClass = ATaktikiHud::StaticClass();
	DefaultPawnClass = nullptr;
}
void ATaktikiRejim::StartPlay() {
	Super::StartPlay();
	if (ATaktikiOyun *G = GetGameState<ATaktikiOyun>()) G->Basla(OptionsString);
}
void ATaktikiRejim::PreLogin(const FString &Secim, const FString &Unvan, const FUniqueNetIdRepl &Id, FString &Xeta) {
	Super::PreLogin(Secim, Unvan, Id, Xeta);
	const bool bKm = UGameplayStatics::ParseOption(OptionsString, TEXT("Rejim")) == TEXT("2");
	if (Xeta.IsEmpty() && GetNumPlayers() >= (bKm ? MAKS_KOMANDA : MAKS_BIRGE)) Xeta = TEXT("Otaq doludur");
}
/// Oyunçunun adı (Name) mühərrikdə qoyulur; burada komanda seçilir: az olan tərəfə
FString ATaktikiRejim::InitNewPlayer(APlayerController *C, const FUniqueNetIdRepl &Id, const FString &Secim, const FString &Portal) {
	const FString X = Super::InitNewPlayer(C, Id, Secim, Portal);
	ATaktikiHesab *H = C->GetPlayerState<ATaktikiHesab>();
	if (!H) return X;
	if (const UTaktikiGi *G = GetGameInstance<UTaktikiGi>(); G && C->IsLocalController()) H->SetPlayerName(G->Sx->Ad);
	FString Ad = H->GetPlayerName().Left(20).TrimStartAndEnd();
	H->SetPlayerName(Ad.IsEmpty() ? FString(TEXT("Oyunçu")) : Ad);
	int32 N[2] = {};
	for (const APlayerState *P : GameState->PlayerArray)
		if (const ATaktikiHesab *D = Cast<ATaktikiHesab>(P); D && D != H) N[D->Komanda & 1]++;
	H->Komanda = UGameplayStatics::ParseOption(OptionsString, TEXT("Rejim")) == TEXT("2") && N[1] < N[0] ? 1 : 0;
	return X;
}
void ATaktikiRejim::HandleStartingNewPlayer_Implementation(APlayerController *C) {
	ATaktikiOyun *G = GetGameState<ATaktikiOyun>();
	if (!G) return;
	G->OyuncuGeldi(C);
	if (!C->IsLocalController() && C->PlayerState) ATaktikiOyun::Mesaj(G, FString::Printf(TEXT("%s qoşuldu"), *C->PlayerState->GetPlayerName()));
}
void ATaktikiRejim::Logout(AController *C) {
	if (C && C->PlayerState && !C->IsLocalController()) ATaktikiOyun::Mesaj(this, FString::Printf(TEXT("%s ayrıldı"), *C->PlayerState->GetPlayerName()));
	Super::Logout(C);
}

// ---------- oyunçunun kanalı ----------
ATaktikiNezaret::ATaktikiNezaret() { bShouldPerformFullTickWhenPaused = true; }
void ATaktikiNezaret::GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const {
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(ATaktikiNezaret, CanlanT, COND_OwnerOnly);
}
void ATaktikiNezaret::EndPlay(const EEndPlayReason::Type R) {
	if (Tutma) Tutma->Stop(), Tutma->Shutdown();
	Tutma.Reset();
	Super::EndPlay(R);
}
/// Ev sahibi başqa xəritəyə keçir: yükləmə ekranı
void ATaktikiNezaret::PreClientTravel(const FString &Url, ETravelType T, bool bSeamless) {
	Super::PreClientTravel(Url, T, bSeamless);
	if (UTaktikiGi *G = GetGameInstance<UTaktikiGi>(); G && IsLocalController() && GetNetMode() == NM_Client) G->Ac(EMenyu::YUKLE);
}
void ATaktikiNezaret::PlayerTick(float Dt) {
	Super::PlayerTick(Dt);
	if (!IsLocalController()) return;
	UTaktikiGi *G = GetGameInstance<UTaktikiGi>();
	const ATaktikiOyun *Oy = ATaktikiOyun::Al(this);
	if (!G || !Oy || !Oy->S) return;
	if (GetNetMode() != NM_Standalone) {
		if (G->Sehife() == EMenyu::YOX && !G->Yazir()) {
			if (WasInputKeyJustPressed(EKeys::Enter)) G->YaziAc(false);
			else if (WasInputKeyJustPressed(EKeys::Y)) G->YaziAc(true);
		}
		SesTick(Dt);
	}
	Musahide(Dt);
}
/// Həlak olanda yoldaşın arxasından baxış. Sol düymə növbəti yoldaşa keçirir
void ATaktikiNezaret::Musahide(float Dt) {
	const AOyuncu *P = Cast<AOyuncu>(GetPawn());
	const ATaktikiOyun *Oy = ATaktikiOyun::Al(this);
	if (!P || P->Sagdir() || Oy->Hal != ATaktikiOyun::GEDIR || GetNetMode() == NM_Standalone) {
		OluT = 0;
		Bax = nullptr;
		return;
	}
	if ((OluT += Dt) < 3.5) return;
	TArray<ACanli *> L;
	for (ACanli *K : ACanli::Hami(GetWorld())) {
		const AEsger *E = Cast<AEsger>(K);
		if (K != P && K->Teref == P->Teref && K->Sagdir() && (!E || E->Doyuscu())) L.Add(K);
	}
	if (!L.Num()) return;
	L.Sort([](const ACanli &A, const ACanli &B) { return A.bOyuncu != B.bOyuncu ? A.bOyuncu : A.GetUniqueID() < B.GetUniqueID(); });
	if (WasInputKeyJustPressed(EKeys::LeftMouseButton)) BaxNo++;
	ACanli *H = L[BaxNo % L.Num()];
	const bool bYeni = Bax.Get() != H;
	Bax = H;
	if (!Mus) {
		Mus = GetWorld()->SpawnActor<ACameraActor>();
		Mus->GetCameraComponent()->SetFieldOfView(80);
		Mus->GetCameraComponent()->bConstrainAspectRatio = false;
	}
	const FVector A = H->Ayaq() + FVector(0, 0, 165), Ar = A - H->GetActorForwardVector() * 260 + H->GetActorRightVector() * 45 + FVector(0, 0, 35);
	FHitResult X;
	FCollisionQueryParams Q(NAME_None, false, H);
	const FVector Yer = GetWorld()->LineTraceSingleByChannel(X, A, Ar, KANAL_BAXIS, Q) ? FVector(X.ImpactPoint) + (A - Ar).GetSafeNormal() * 15 : Ar;
	const FRotator R(-6, H->GetActorRotation().Yaw, 0);
	Mus->SetActorLocationAndRotation(bYeni ? Yer : FMath::VInterpTo(Mus->GetActorLocation(), Yer, Dt, 9), bYeni ? R : FMath::RInterpTo(Mus->GetActorRotation(), R, Dt, 6));
	if (GetViewTarget() != Mus) SetViewTarget(Mus);
}

// ---------- yazışma ----------
void ATaktikiNezaret::ServerYazi_Implementation(const FString &S, bool bKomanda) {
	const double T = GetWorld()->GetTimeSeconds();
	const ATaktikiHesab *H = GetPlayerState<ATaktikiHesab>();
	const FString M = S.Left(160).Replace(TEXT("\n"), TEXT(" ")).TrimStartAndEnd();
	if (M.IsEmpty() || !H || T - YaziT < .4) return; // ardıcıl göndərişin qarşısı
	YaziT = T;
	for (FConstPlayerControllerIterator I = GetWorld()->GetPlayerControllerIterator(); I; ++I) {
		ATaktikiNezaret *C = Cast<ATaktikiNezaret>(I->Get());
		const ATaktikiHesab *D = C ? C->GetPlayerState<ATaktikiHesab>() : nullptr;
		if (D && (!bKomanda || D->Komanda == H->Komanda)) C->KlientYazi(H->GetPlayerName(), M, H->Komanda, bKomanda);
	}
}
void ATaktikiNezaret::KlientYazi_Implementation(const FString &Kim, const FString &S, uint8 Teref, bool bKomanda) {
	if (ATaktikiOyun *G = ATaktikiOyun::Al(this)) G->YaziElave(Kim, S, Teref, bKomanda);
}

// ---------- səsli danışıq ----------
/// T saxlanan müddətdə mikrofon yazılır, Opus ilə sıxılır və serverə gedir
void ATaktikiNezaret::SesTick(float Dt) {
	static const bool bSinaqSes = FParse::Param(FCommandLine::Get(), TEXT("SinaqSes"));
	const UTaktikiGi *G = GetGameInstance<UTaktikiGi>();
	bSinaqTon = bSinaqSes && FMath::Fmod(GetWorld()->GetTimeSeconds(), 8.0) < 3; // mikrofonsuz sınaq: süni ton
	if (bSinaqSes && !bTutmaCehd) { // sınaq: mikrofon cihazı tapılırmı (yazmağa başlamır)
		bTutmaCehd = true;
		Tutma = FVoiceModule::Get().CreateVoiceCapture(TEXT(""), TEZLIK, 1);
		UE_LOG(LogTaktiki, Display, TEXT("SƏS mikrofon cihazı: %s"), Tutma ? TEXT("var") : TEXT("yoxdur"));
		if (Tutma) Tutma->Shutdown(), Tutma.Reset();
	}
	const bool b = bSinaqTon || (G->Sx->bMikrofon && G->Sehife() == EMenyu::YOX && !G->Yazir() && IsInputKeyDown(EKeys::T));
	if (b && !Kodla) Kodla = FVoiceModule::Get().CreateVoiceEncoder(TEZLIK, 1, EAudioEncodeHint::VoiceEncode_Voice);
	if (b && !bSinaqTon && !Tutma && !bTutmaCehd) {
		bTutmaCehd = true;
		Tutma = FVoiceModule::Get().CreateVoiceCapture(TEXT(""), TEZLIK, 1);
		if (!Tutma) ATaktikiOyun::MesajY(this, TEXT("Mikrofon tapılmadı"));
	}
	if (b != bDanisir) {
		bDanisir = b;
		if (Tutma) b ? (void)Tutma->Start() : Tutma->Stop();
		Ses::Ui(this, TEXT("klik"), -14, b ? 1.5 : 1.2);
		Ham.Reset();
	}
	Seviyye = FMath::Max(Seviyye - Dt * 3, 0.f);
	if (!b || !Kodla) return;
	if (bSinaqTon) {
		const int32 N = FMath::Min(int32(Dt * TEZLIK), 3200);
		for (int32 I = 0; I < N; I++) {
			TonT += 1.0 / TEZLIK;
			const int16 X = int16(9000 * FMath::Sin(TonT * 440 * UE_DOUBLE_TWO_PI) * (.6 + .4 * FMath::Sin(TonT * 21)));
			Ham.Append(reinterpret_cast<const uint8 *>(&X), 2);
		}
	} else if (Tutma) {
		uint32 Var = 0;
		if (Tutma->GetCaptureState(Var) == EVoiceCaptureState::Ok && Var > 0) {
			const int32 K = Ham.Num();
			uint32 Alindi = 0;
			Ham.AddUninitialized(int32(Var));
			if (Tutma->GetVoiceData(Ham.GetData() + K, Var, Alindi) != EVoiceCaptureState::Ok) Alindi = 0;
			Ham.SetNum(K + int32(Alindi));
		}
	}
	const int16 *P = reinterpret_cast<const int16 *>(Ham.GetData());
	for (int32 I = 0; I < Ham.Num() / 2; I += 8) Seviyye = FMath::Max(Seviyye, FMath::Abs(P[I]) / 32768.f);
	if (Ham.Num() < 1280) return; // 40 ms yığılsın
	uint8 Cx[1024];
	uint32 Uz = sizeof(Cx);
	const int32 Parca = FMath::Min(Ham.Num(), 3840), Qalan = Kodla->Encode(Ham.GetData(), uint32(Parca), Cx, Uz);
	Ham.RemoveAt(0, Parca - Qalan);
	if (Ham.Num() > TEZLIK) Ham.Reset(); // geriyə düşübsə köhnəni at
	if (Uz > 0) ServerSes(TArray<uint8>(Cx, int32(Uz)));
}
/// Komanda yoldaşları rabitə ilə hər yerdə, qarşı komanda isə yalnız 35 m-də eşidir
void ATaktikiNezaret::ServerSes_Implementation(const TArray<uint8> &D) {
	const ATaktikiHesab *H = GetPlayerState<ATaktikiHesab>();
	if (!H || D.Num() > 1100) return;
	for (FConstPlayerControllerIterator I = GetWorld()->GetPlayerControllerIterator(); I; ++I) {
		ATaktikiNezaret *C = Cast<ATaktikiNezaret>(I->Get());
		const ATaktikiHesab *X = C && C != this ? C->GetPlayerState<ATaktikiHesab>() : nullptr;
		if (!X) continue;
		const bool bYoldas = X->Komanda == H->Komanda;
		if (bYoldas || (GetPawn() && C->GetPawn() && FVector::Dist(GetPawn()->GetActorLocation(), C->GetPawn()->GetActorLocation()) < 3500)) C->KlientSes(PlayerState, D, bYoldas);
	}
}
void ATaktikiNezaret::KlientSes_Implementation(APlayerState *Kim, const TArray<uint8> &D, bool bRadio) {
	const UTaktikiGi *G = GetGameInstance<UTaktikiGi>();
	if (!Kim || !G) return;
	FDanisan &X = Gelen.FindOrAdd(Kim);
	if (!X.D) X.D = FVoiceModule::Get().CreateVoiceDecoder(TEZLIK, 1);
	if (!X.D) return;
	TArray<uint8> Pcm;
	Pcm.SetNumUninitialized(TEZLIK);
	uint32 Uz = uint32(Pcm.Num());
	X.D->Decode(D.GetData(), uint32(D.Num()), Pcm.GetData(), Uz);
	if (!Uz) return;
	const double T = GetWorld()->GetTimeSeconds();
	int16 *P = reinterpret_cast<int16 *>(Pcm.GetData());
	const int32 N = int32(Uz) / 2;
	double Kv = 0;
	for (int32 I = 0; I < N; I++) {
		float S = P[I] / 32768.f;
		Kv += S * S;
		if (bRadio) { // rabitə: 350-3200 Hs zolaq, yüngül boğulma və xışıltı
			X.A += (S - X.A) * .13f;
			const float Y = S - X.A;
			X.B += (Y - X.B) * .72f;
			S = FMath::Tanh(X.B * 3.2f) * .62f + FMath::FRandRange(-.004f, .004f);
		}
		P[I] = int16(FMath::Clamp(S, -1.f, 1.f) * 32000);
	}
	static double Jt = -9;
	if (T - Jt > 2) {
		Jt = T;
		UE_LOG(LogTaktiki, Display, TEXT("SƏS %s: paket %d bayt, %d nümunə, səviyyə %.3f"), *Kim->GetPlayerName(), D.Num(), N, FMath::Sqrt(Kv / FMath::Max(N, 1)));
	}
	if (!X.W.IsValid() || !X.C.IsValid()) {
		auto *W = NewObject<USoundWaveProcedural>(this);
		W->SetSampleRate(TEZLIK);
		W->NumChannels = 1;
		W->Duration = INDEFINITELY_LOOPING_DURATION;
		W->SoundGroup = SOUNDGROUP_Voice;
		W->bLooping = false;
		auto *C = NewObject<UAudioComponent>(this);
		C->SetSound(W);
		C->bAutoDestroy = false;
		C->bIsUISound = true;
		C->bAllowSpatialization = false;
		C->RegisterComponent();
		X.W = W;
		X.C = C;
	}
	X.T = T;
	if (X.W->GetAvailableAudioByteCount() > TEZLIK) X.W->ResetAudio(); // yarım saniyədən çox gecikmə yığılmasın
	X.W->QueueAudio(Pcm.GetData(), int32(Uz));
	double Gc = G->Sx->SesDanisiq;
	if (!bRadio) { // qarşı komanda: məsafəyə görə zəifləyir
		const APawn *A = Kim->GetPawn();
		Gc *= A ? FMath::Clamp(1 - FVector::Dist(A->GetActorLocation(), Ses::Dinleyici(GetWorld())) / 3500, 0.0, 1.0) : .3;
	}
	X.C->SetVolumeMultiplier(float(Gc * 1.5));
	if (!X.C->IsPlaying()) X.C->Play();
}
TArray<FString> ATaktikiNezaret::Danisanlar() const {
	TArray<FString> L;
	for (const auto &X : Gelen)
		if (X.Key.IsValid() && GetWorld()->GetTimeSeconds() - X.Value.T < .5) L.Add(X.Key->GetPlayerName());
	return L;
}

// ---------- yerli şəbəkədə axtarış ----------
bool ULanAxtar::Ac(int32 Port) {
	Bagla();
	ISocketSubsystem *S = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
	Sk = S ? S->CreateSocket(NAME_DGram, TEXT("taktiki_lan"), FNetworkProtocolTypes::IPv4) : nullptr;
	if (!Sk) return false;
	Sk->SetReuseAddr(true);
	Sk->SetNonBlocking(true);
	Sk->SetBroadcast(true);
	TSharedRef<FInternetAddr> A = S->CreateInternetAddr(FNetworkProtocolTypes::IPv4);
	A->SetAnyAddress();
	A->SetPort(Port);
	if (Sk->Bind(*A)) return true;
	Bagla();
	return false;
}
void ULanAxtar::Bagla() {
	if (!Sk) return;
	Sk->Close();
	if (ISocketSubsystem *S = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)) S->DestroySocket(Sk);
	Sk = nullptr;
}
void ULanAxtar::Axtar(bool b) {
	if (b == bAxtar) return;
	bAxtar = b;
	T = 0;
	Otaqlar.Reset();
	if (b) Ac(0);
	else if (!bEv) Bagla();
}
/// Bu kompüterin IPv4 ünvanları (host sırası ilə), ev şəbəkəsi (192.168) birinci
static TArray<uint32> OzUnvanlar() {
	TArray<uint32> L;
	TArray<TSharedPtr<FInternetAddr>> A;
	ISocketSubsystem *S = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
	if (!S || !S->GetLocalAdapterAddresses(A)) return L;
	for (const TSharedPtr<FInternetAddr> &X : A) {
		if (!X || X->GetProtocolType() != FNetworkProtocolTypes::IPv4) continue;
		uint32 I = 0;
		X->GetIp(I);
		if (I && I >> 24 != 127) L.AddUnique(I);
	}
	L.StableSort([](uint32 X, uint32 Y) { return X >> 16 == 0xC0A8 && Y >> 16 != 0xC0A8; });
	return L;
}
FString ULanAxtar::OzUnvan() {
	const TArray<uint32> L = OzUnvanlar();
	return L.Num() ? FString::Printf(TEXT("%u.%u.%u.%u"), L[0] >> 24, L[0] >> 16 & 255, L[0] >> 8 & 255, L[0] & 255) : FString();
}
void ULanAxtar::Tick(float Dt) {
	const UWorld *W = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	const bool bE = W && W->GetNetMode() == NM_ListenServer;
	if (bE != bEv) {
		bEv = bE;
		if (bE) bAxtar = false, Ac(PORT);
		else if (!bAxtar) Bagla();
	}
	if (!Sk) return;
	ISocketSubsystem *S = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
	auto At = [&](const FString &M, const FInternetAddr &A) {
		const FTCHARToUTF8 U(*M);
		int32 G = 0;
		Sk->SendTo(reinterpret_cast<const uint8 *>(U.Get()), U.Length(), G, A);
	};
	if (bAxtar && (T -= Dt) <= 0) {
		T = 1;
		for (const TCHAR *Ip : { TEXT("255.255.255.255"), TEXT("127.0.0.1") }) {
			TSharedRef<FInternetAddr> A = S->CreateInternetAddr(FNetworkProtocolTypes::IPv4);
			bool b = false;
			A->SetIp(Ip, b);
			A->SetPort(PORT);
			if (b) At(TEXT("TAKTIKI?1"), *A);
		}
		for (const uint32 I : OzUnvanlar()) { // ümumi yayım yalnız bir karta (məsələn, VPN-ə) gedir, ona görə hər şəbəkəyə ayrıca
			TSharedRef<FInternetAddr> A = S->CreateInternetAddr(FNetworkProtocolTypes::IPv4);
			A->SetIp(I | 255);
			A->SetPort(PORT);
			At(TEXT("TAKTIKI?1"), *A);
		}
		const double I = FPlatformTime::Seconds();
		Otaqlar.RemoveAll([I](const FOtaq &X) { return I - X.T > 4; });
	}
	uint32 Var = 0;
	uint8 D[512];
	for (int32 K = 0; K < 8 && Sk->HasPendingData(Var); K++) {
		int32 Oxu = 0;
		TSharedRef<FInternetAddr> Kim = S->CreateInternetAddr(FNetworkProtocolTypes::IPv4);
		if (!Sk->RecvFrom(D, sizeof(D) - 1, Oxu, *Kim) || Oxu <= 0) break;
		D[Oxu] = 0;
		const FString M = UTF8_TO_TCHAR(reinterpret_cast<const char *>(D));
		if (bEv && M.StartsWith(TEXT("TAKTIKI?1"))) {
			const ATaktikiOyun *G = W->GetGameState<ATaktikiOyun>();
			const UTaktikiGi *Gi = Cast<UTaktikiGi>(GetGameInstance());
			if (!G || !G->S || !Gi) continue;
			At(FString::Printf(TEXT("TAKTIKI!1|%s|%s|%d|%d|%d|%d"), *Gi->Sx->Ad.Replace(TEXT("|"), TEXT("")), G->S->Kod, G->PlayerArray.Num(), G->Rejim == ATaktikiOyun::KOMANDA ? ATaktikiRejim::MAKS_KOMANDA : ATaktikiRejim::MAKS_BIRGE, int32(G->Rejim), W->URL.Port), *Kim);
		} else if (bAxtar && M.StartsWith(TEXT("TAKTIKI!1|"))) {
			TArray<FString> H;
			M.ParseIntoArray(H, TEXT("|"), false);
			if (H.Num() < 7) continue;
			FOtaq X;
			X.Ad = H[1].Left(20), X.Kod = H[2].Left(16), X.Say = FCString::Atoi(*H[3]), X.Maks = FCString::Atoi(*H[4]), X.Rejim = FCString::Atoi(*H[5]);
			X.Unvan = FString::Printf(TEXT("%s:%d"), *Kim->ToString(false), FCString::Atoi(*H[6]));
			X.T = FPlatformTime::Seconds();
			FOtaq *E = Otaqlar.FindByPredicate([&](const FOtaq &Y) { return Y.Unvan == X.Unvan || (Y.Ad == X.Ad && Y.Kod == X.Kod && Y.Say == X.Say); });
			if (E) E->T = X.T, E->Say = X.Say, E->Kod = X.Kod, E->Ad = X.Ad;
			else if (Otaqlar.Num() < 30) {
				UE_LOG(LogTaktiki, Display, TEXT("OTAQ TAPILDI: %s, %s, %d/%d, %s"), *X.Ad, *X.Kod, X.Say, X.Maks, *X.Unvan);
				Otaqlar.Add(X);
			}
		}
	}
}
