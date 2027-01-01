#include "Kanal.h"

#include "Async/Async.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/RunnableThread.h"
#include "Interfaces/ISslCertificateManager.h"
#include "Interfaces/ISslManager.h"
#include "IPAddress.h"
#include "Misc/Base64.h"
#include "Misc/CommandLine.h"
#include "Misc/Guid.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/ScopeLock.h"
#include "Misc/SecureHash.h"
#include "SocketSubsystem.h"
#include "Sockets.h"
#include "SslModule.h"

THIRD_PARTY_INCLUDES_START
#define UI UI_ST
#include <openssl/err.h>
#include <openssl/rand.h>
#include <openssl/ssl.h>
#include <openssl/x509v3.h>
#undef UI
THIRD_PARTY_INCLUDES_END

namespace {
const TCHAR *DOMEN = TEXT("trycloudflare.com");
constexpr int32 PAKET = 2048, NAVBAT = 96 * 1024; ///< ən böyük oyun paketi; kanalda yığılan bayt bundan çoxdursa paket atılır
double Saat() { return FPlatformTime::Seconds(); }
ISocketSubsystem *Alt() { return ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM); }

struct FUnvan {
	uint32 Ip = 0; ///< host sırası
	int32 Port = 0;
	bool operator==(const FUnvan &) const = default;
	TSharedRef<FInternetAddr> A() const {
		TSharedRef<FInternetAddr> X = Alt()->CreateInternetAddr(FNetworkProtocolTypes::IPv4);
		X->SetIp(Ip);
		X->SetPort(Port);
		return X;
	}
	static FUnvan Den(const FInternetAddr &X) {
		FUnvan U;
		X.GetIp(U.Ip);
		U.Port = X.GetPort();
		return U;
	}
};
constexpr uint32 YERLI = 0x7F000001;

FUnvan Tap(const TCHAR *Ad, int32 Port, uint32 Ehtiyat = 0) {
	const FAddressInfoResult R = Alt()->GetAddressInfo(Ad, nullptr, EAddressInfoFlags::Default, FNetworkProtocolTypes::IPv4, ESocketType::SOCKTYPE_Datagram);
	for (const FAddressInfoResultData &X : R.Results)
		if (X.Address->GetProtocolType() == FNetworkProtocolTypes::IPv4) {
			FUnvan U = FUnvan::Den(*X.Address);
			U.Port = Port;
			return U;
		}
	return { Ehtiyat, Port };
}
void Sil(FSocket *&S) {
	if (!S) return;
	S->Close();
	Alt()->DestroySocket(S);
	S = nullptr;
}
/// UDP soketi: bütün kartlarda və ya yalnız bu kompüterdə
struct FUdp {
	FSocket *S = nullptr;
	int32 Port = 0;
	~FUdp() { Sil(S); }
	bool Ac(bool bYerli) {
		S = Alt()->CreateSocket(NAME_DGram, TEXT("taktiki_kanal"), FNetworkProtocolTypes::IPv4);
		if (!S) return false;
		int32 N = 0;
		S->SetNonBlocking(true);
		S->SetReceiveBufferSize(1 << 19, N);
		S->SetSendBufferSize(1 << 19, N);
		TSharedRef<FInternetAddr> A = Alt()->CreateInternetAddr(FNetworkProtocolTypes::IPv4);
		if (bYerli) A->SetIp(YERLI);
		else A->SetAnyAddress();
		A->SetPort(0);
		if (!S->Bind(*A)) return false;
		Port = S->GetPortNo();
		return true;
	}
	void At(const uint8 *D, int32 N, const FUnvan &U) const {
		int32 G = 0;
		if (U.Port) S->SendTo(D, N, G, *U.A());
	}
	int32 Al(uint8 *D, int32 N, FUnvan &Kim) const {
		uint32 V = 0;
		if (!S->HasPendingData(V)) return 0;
		int32 O = 0;
		TSharedRef<FInternetAddr> A = Alt()->CreateInternetAddr(FNetworkProtocolTypes::IPv4);
		if (!S->RecvFrom(D, N, O, *A)) return 0;
		Kim = FUnvan::Den(*A);
		return O;
	}
};

/// Xarici ünvan (STUN, RFC 5389)
struct FStun {
	FUnvan Sv[2], Xarici;
	uint8 No[12] = {};
	double T = 0;
	void Hazirla() {
		Sv[0] = Tap(TEXT("stun.cloudflare.com"), 3478);
		Sv[1] = Tap(TEXT("stun.l.google.com"), 19302);
		RAND_bytes(No, 12);
	}
	void Sorus(const FUdp &U) { // tapılana qədər tez-tez, sonra routerin yaddaşı silinməsin deyə hərdən
		if (Saat() < T) return;
		T = Saat() + (Xarici.Port ? 12 : .5);
		uint8 D[20] = { 0, 1, 0, 0, 0x21, 0x12, 0xA4, 0x42 };
		FMemory::Memcpy(D + 8, No, 12);
		for (const FUnvan &X : Sv) U.At(D, 20, X);
	}
	bool Cavab(const uint8 *D, int32 N) {
		if (N < 20 || D[0] != 1 || D[1] != 1 || FMemory::Memcmp(D + 8, No, 12)) return false;
		for (int32 I = 20; I + 4 <= N;) {
			const int32 Y = D[I] << 8 | D[I + 1], L = D[I + 2] << 8 | D[I + 3];
			if (Y == 0x20 && L >= 8 && I + 12 <= N && D[I + 5] == 1) {
				Xarici.Port = (D[I + 6] << 8 | D[I + 7]) ^ 0x2112;
				Xarici.Ip = (uint32(D[I + 8]) << 24 | uint32(D[I + 9]) << 16 | uint32(D[I + 10]) << 8 | D[I + 11]) ^ 0x2112A442;
			}
			I += 4 + (L + 3) / 4 * 4;
		}
		return true;
	}
};

/// TLS müştərisi: şifrələnmiş baytları soketdən özümüz keçiririk
struct FTls {
	SSL_CTX *C = nullptr;
	SSL *S = nullptr;
	BIO *G = nullptr, *Cx = nullptr;
	~FTls() {
		if (S) SSL_free(S);
		if (C) SSL_CTX_free(C);
	}
	bool Hazirla(const FString &Ev) {
		C = SSL_CTX_new(TLS_client_method()); // mühərrikin öz funksiyası modullu yığımda boş qaytarır
		if (!C) return false;
		SSL_CTX_set_min_proto_version(C, TLS1_2_VERSION);
		bool bSert = false; // etibarlı mərkəzlərin siyahısı sistemdən götürülür
#if PLATFORM_LINUX
		for (const char *Y : { "/etc/ssl/certs/ca-certificates.crt", "/etc/pki/tls/certs/ca-bundle.crt", "/etc/ssl/ca-bundle.pem", "/etc/ssl/cert.pem" })
			if (!bSert && SSL_CTX_load_verify_locations(C, Y, nullptr) == 1) bSert = true;
#else
		FSslModule::Get().GetCertificateManager().AddCertificatesToSslContext(C);
		bSert = true;
#endif
		if (!bSert) {
			UE_LOG(LogTaktiki, Warning, TEXT("KANAL: sistemin sertifikat siyahısı tapılmadı"));
			return false;
		}
		S = SSL_new(C);
		G = BIO_new(BIO_s_mem()), Cx = BIO_new(BIO_s_mem());
		SSL_set_bio(S, G, Cx);
		SSL_set_connect_state(S);
		const FTCHARToUTF8 U(*Ev);
		SSL_set_tlsext_host_name(S, U.Get());
		SSL_set1_host(S, U.Get());
		SSL_set_verify(S, SSL_VERIFY_PEER, nullptr);
		return true;
	}
};

/// WebSocket axını: bir TCP soketi, lazım olanda TLS ilə
struct FAxin {
	FSocket *S = nullptr;
	TUniquePtr<FTls> Tls;
	TArray<uint8> Gl, Gd;
	bool bMaske = false, bAciq = false, bQirildi = false;
	FString Basliq, Id;
	double SonT = Saat();
	~FAxin() { Sil(S); }
	void Yaz(const uint8 *D, int32 N) {
		if (!Tls) {
			Gd.Append(D, N);
			return;
		}
		SSL_write(Tls->S, D, N);
		Bosalt();
	}
	void Yaz(const FString &M) {
		const FTCHARToUTF8 U(*M);
		Yaz(reinterpret_cast<const uint8 *>(U.Get()), U.Length());
	}
	void Bosalt() { // TLS-in çıxışı soket növbəsinə
		uint8 B[4096];
		for (int32 N; Tls && (N = BIO_read(Tls->Cx, B, sizeof(B))) > 0;) Gd.Append(B, N);
	}
	void Cerceve(uint8 Op, const uint8 *D, int32 N) {
		TArray<uint8, TInlineAllocator<PAKET + 32>> F;
		F.Add(0x80 | Op);
		const uint8 M = bMaske ? 128 : 0;
		if (N < 126) F.Add(uint8(N) | M);
		else F.Add(126 | M), F.Add(uint8(N >> 8)), F.Add(uint8(N));
		if (bMaske) {
			uint8 K[4];
			RAND_bytes(K, 4);
			F.Append(K, 4);
			for (int32 I = 0; I < N; I++) F.Add(D[I] ^ K[I & 3]);
		} else {
			F.Append(D, N);
		}
		Yaz(F.GetData(), F.Num());
	}
	/// Kanalda növbə uzanıbsa oyun paketi atılır: köhnə məlumat lazım deyil
	void Gonder(uint8 Nv, const uint8 *D, int32 N) {
		if (!bAciq || bQirildi || (Nv == 'D' && Gd.Num() > NAVBAT)) return;
		TArray<uint8, TInlineAllocator<PAKET + 1>> X;
		X.Add(Nv);
		X.Append(D, N);
		Cerceve(2, X.GetData(), X.Num());
	}
	/// Soketi işlət. Hər tam mesaj üçün F(növ, məlumat, uzunluq) çağırılır
	void Islet(TFunctionRef<void(uint8, const uint8 *, int32)> F, TFunctionRef<void(const FString &)> BasliqGeldi) {
		if (bQirildi) return;
		uint8 B[16384];
		for (int32 K = 0; K < 16; K++) {
			int32 N = 0;
			if (!S->Recv(B, sizeof(B), N)) {
				bQirildi = true;
				break;
			}
			if (N <= 0) break;
			SonT = Saat();
			if (Tls) BIO_write(Tls->G, B, N);
			else Gl.Append(B, N);
		}
		if (Tls) {
			if (!SSL_is_init_finished(Tls->S)) {
				const int32 R = SSL_do_handshake(Tls->S);
				if (R != 1 && SSL_get_error(Tls->S, R) != SSL_ERROR_WANT_READ) {
					UE_LOG(LogTaktiki, Warning, TEXT("KANAL TLS xətası: %s"), ANSI_TO_TCHAR(ERR_reason_error_string(ERR_get_error())));
					Bosalt();
					bQirildi = true;
				}
			}
			if (SSL_is_init_finished(Tls->S))
				for (int32 N; (N = SSL_read(Tls->S, B, sizeof(B))) > 0;) Gl.Append(B, N);
			Bosalt();
		}
		if (!bAciq && Gl.Num()) {
			for (int32 I = 3; I < Gl.Num(); I++)
				if (Gl[I] == '\n' && Gl[I - 1] == '\r' && Gl[I - 2] == '\n' && Gl[I - 3] == '\r') {
					TArray<uint8> Y(Gl.GetData(), I + 1);
					Y.Add(0);
					Gl.RemoveAt(0, I + 1);
					BasliqGeldi(UTF8_TO_TCHAR(reinterpret_cast<const char *>(Y.GetData())));
					break;
				}
			if (Gl.Num() > 65536) bQirildi = true;
		}
		while (bAciq && Gl.Num() >= 2) {
			const int32 Op = Gl[0] & 15, L0 = Gl[1] & 127, Bs = L0 == 126 ? 4 : 2, Mk = Gl[1] & 128 ? 4 : 0;
			if (L0 == 127) { // belə uzun mesaj göndərmirik
				bQirildi = true;
				break;
			}
			if (Gl.Num() < Bs + Mk) break;
			const int32 N = L0 == 126 ? Gl[2] << 8 | Gl[3] : L0, Cm = Bs + Mk + N;
			if (Gl.Num() < Cm) break;
			uint8 *D = Gl.GetData() + Bs + Mk;
			if (Mk)
				for (int32 I = 0; I < N; I++) D[I] ^= Gl[Bs + (I & 3)];
			if (Op == 2 && N > 0) F(D[0], D + 1, N - 1);
			else if (Op == 9) Cerceve(10, D, N);
			else if (Op == 8) bQirildi = true;
			Gl.RemoveAt(0, Cm, EAllowShrinking::No);
		}
		int32 At = 0;
		while (At < Gd.Num()) {
			int32 N = 0;
			if (!S->Send(Gd.GetData() + At, Gd.Num() - At, N)) {
				const ESocketErrors X = Alt()->GetLastErrorCode();
				if (X != SE_EWOULDBLOCK && X != SE_NO_ERROR) bQirildi = true;
				break;
			}
			if (N <= 0) break;
			At += N;
		}
		if (At) Gd.RemoveAt(0, At, EAllowShrinking::No);
	}
};

/// Dostla birbaşa yol. Paket: [8 bayt açar][növ][məlumat]; P yoxlama, Q cavab, D oyun
struct FDuz {
	uint8 Acar[8] = {};
	bool bAcar = false, bAciq = false;
	TArray<FUnvan> Namized;
	FUnvan Dost;
	double T = 0, SonT = -9;
	int32 Ms = 0;
	void At(const FUdp &U, uint8 Nv, const uint8 *D, int32 N, const FUnvan &Kime) const {
		uint8 B[PAKET + 16];
		if (N > PAKET) return;
		FMemory::Memcpy(B, Acar, 8);
		B[8] = Nv;
		FMemory::Memcpy(B + 9, D, N);
		U.At(B, N + 9, Kime);
	}
	void Yoxla(const FUdp &U) {
		const double S = Saat();
		if (bAciq && S - SonT > 4) bAciq = false;
		if (!bAcar || S < T) return;
		T = S + (bAciq ? 1 : .15);
		if (bAciq) At(U, 'P', reinterpret_cast<const uint8 *>(&S), 8, Dost);
		else
			for (const FUnvan &X : Namized) At(U, 'P', reinterpret_cast<const uint8 *>(&S), 8, X);
	}
	/// Paket bu dostundursa işlə; oyun məlumatı gələndə true
	bool Geldi(const FUdp &U, const uint8 *D, int32 N, const FUnvan &Kim, bool &bMenim) {
		bMenim = bAcar && N >= 9 && !FMemory::Memcmp(D, Acar, 8);
		if (!bMenim) return false;
		if (D[8] == 'P' && N == 17) {
			At(U, 'Q', D + 9, 8, Kim);
			Namized.AddUnique(Kim);
		} else if (D[8] == 'Q' && N == 17) {
			double Gt;
			FMemory::Memcpy(&Gt, D + 9, 8);
			if (!bAciq) UE_LOG(LogTaktiki, Display, TEXT("KANAL: birbaşa bağlantı quruldu, %.0f ms"), (Saat() - Gt) * 1000);
			bAciq = true;
			Dost = Kim;
			SonT = Saat();
			Ms = FMath::Max(1, FMath::RoundToInt32((Saat() - Gt) * 1000));
		}
		return D[8] == 'D';
	}
};
/// Ünvan siyahısı: xarici və ev şəbəkəsindəki
TArray<uint8> UnvanYaz(const FUdp &U, const FUnvan &Xarici) {
	TArray<FUnvan> L;
	if (Xarici.Port) L.Add(Xarici);
	TArray<TSharedPtr<FInternetAddr>> A;
	Alt()->GetLocalAdapterAddresses(A);
	for (const auto &X : A) {
		uint32 I = 0;
		if (X && X->GetProtocolType() == FNetworkProtocolTypes::IPv4) X->GetIp(I);
		if (I && I >> 24 != 127 && L.Num() < 6) L.Add({ I, U.Port });
	}
	TArray<uint8> B;
	if (FParse::Param(FCommandLine::Get(), TEXT("KanalRele"))) L.Reset(); // sınaq: yalnız kanalın özü ilə
	for (const FUnvan &X : L) B.Append({ uint8(X.Ip >> 24), uint8(X.Ip >> 16), uint8(X.Ip >> 8), uint8(X.Ip), uint8(X.Port >> 8), uint8(X.Port) });
	return B;
}
void UnvanOxu(const uint8 *D, int32 N, TArray<FUnvan> &L) {
	for (int32 I = 0; I + 6 <= N && I < 48; I += 6) L.AddUnique({ uint32(D[I]) << 24 | uint32(D[I + 1]) << 16 | uint32(D[I + 2]) << 8 | D[I + 3], D[I + 4] << 8 | D[I + 5] });
	if (L.Num() > 12) L.RemoveAt(0, L.Num() - 12);
}
/// Sınaq: -KanalYerli=port  Cloudflare olmadan, kanal bu kompüterin içindən keçir
int32 YerliSinaq() {
	static const int32 P = [] { int32 X = 0; FParse::Value(FCommandLine::Get(), TEXT("KanalYerli="), X); return X; }();
	return P;
}
/// Cloudflare-in ən yaxın qovşağına TLS ilə qoşul. Otağın adı DNS-dən soruşulmur: təzə ad hələ yayılmayıbsa "yoxdur" cavabı uzun müddət yadda qalır
TUniquePtr<FAxin> Zeng(const FString &Kod, const TCHAR *Yol) {
	TUniquePtr<FAxin> X = MakeUnique<FAxin>();
	const int32 Yr = YerliSinaq();
	const FUnvan U = Yr ? FUnvan{ YERLI, Yr } : Tap(DOMEN, 443, 0x6810E684);
	X->S = Alt()->CreateSocket(NAME_Stream, TEXT("taktiki_kanal"), FNetworkProtocolTypes::IPv4);
	if (!X->S) return nullptr;
	X->S->SetNonBlocking(true);
	X->S->SetNoDelay(true);
	X->S->Connect(*U.A());
	if (!X->S->Wait(ESocketWaitConditions::WaitForWrite, FTimespan::FromSeconds(4)) || X->S->GetConnectionState() != SCS_Connected) return nullptr;
	const FString Ev = Kod + TEXT(".") + DOMEN;
	X->bMaske = true;
	if (!Yr) {
		X->Tls = MakeUnique<FTls>();
		if (!X->Tls->Hazirla(Ev)) return nullptr;
		SSL_do_handshake(X->Tls->S);
		X->Bosalt();
	}
	uint8 K[16];
	RAND_bytes(K, 16);
	const FString Sg = FString::Printf(TEXT("GET %s HTTP/1.1\r\nHost: %s\r\nUser-Agent: taktiki\r\nConnection: Upgrade\r\nUpgrade: websocket\r\nSec-WebSocket-Version: 13\r\nSec-WebSocket-Key: %s\r\n\r\n"), Yol, *Ev, *FBase64::Encode(K, 16));
	const double T = Saat();
	bool bYazildi = false;
	while (Saat() - T < 6 && !X->bQirildi && X->Basliq.IsEmpty()) {
		X->Islet([](uint8, const uint8 *, int32) {}, [&](const FString &B) { X->Basliq = B, X->bAciq = B.StartsWith(TEXT("HTTP/1.1 101")); });
		if (!bYazildi && (Yr || SSL_is_init_finished(X->Tls->S))) {
			X->Yaz(Sg);
			bYazildi = true;
		}
		FPlatformProcess::SleepNoStats(.004f);
	}
	return X;
}
FString AletYeri() { // paketdə oyunun yanında, yoxdursa sistemdə
	const TCHAR *Ad = PLATFORM_WINDOWS ? TEXT("cloudflared.exe") : TEXT("cloudflared");
	IPlatformFile &F = FPlatformFileManager::Get().GetPlatformFile();
	for (const FString &Y : { FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("../alet") / Ad), FString(TEXT("/usr/local/bin/")) + Ad, FString(TEXT("/usr/bin/")) + Ad })
		if (F.FileExists(*Y)) return Y;
	return FString();
}
} // namespace

bool FKanal::Koddur(const FString &S) {
	const FString T = Temizle(S);
	int32 Tr = 0;
	for (const TCHAR C : T) {
		if (C == '-') Tr++;
		else if (!((C >= 'a' && C <= 'z') || (C >= '0' && C <= '9'))) return false;
	}
	return Tr >= 1 && T.Len() > 5 && T.Len() < 64;
}
FString FKanal::Temizle(const FString &S) {
	FString T = S.TrimStartAndEnd().ToLower();
	T.RemoveFromStart(TEXT("https://"));
	T.RemoveFromStart(TEXT("http://"));
	T.RemoveFromEnd(TEXT("/"));
	T.RemoveFromEnd(FString(TEXT(".")) + DOMEN);
	return T.Replace(TEXT(" "), TEXT("-"));
}
FString FKanal::Kod() const {
	const FScopeLock L(&Kl);
	return KodS;
}
FString FKanal::Yazi() const {
	const FScopeLock L(&Kl);
	return YaziS;
}
void FKanal::De(const FString &S, EHal Hl) {
	{
		const FScopeLock L(&Kl);
		if (YaziS == S && H == uint8(Hl)) return;
		YaziS = S;
	}
	H = uint8(Hl);
	UE_LOG(LogTaktiki, Display, TEXT("KANAL %s: %s"), bEv ? TEXT("ev") : TEXT("dost"), *S);
}
void FKanal::Baslat() {
	FSslModule::Get().GetSslManager().InitializeSsl();
	Sap = FRunnableThread::Create(this, TEXT("TaktikiKanal"), 0, TPri_AboveNormal);
}
TSharedPtr<FKanal> FKanal::EvAc() {
	TSharedPtr<FKanal> K(new FKanal());
	K->bEv = true;
	K->De(TEXT("Kod hazırlanır, 10-20 saniyə çəkir..."), EHal::QURULUR);
	const FString Al = YerliSinaq() ? FString(TEXT("/")) : AletYeri();
	ISocketSubsystem *A = Alt();
	K->Din = A ? A->CreateSocket(NAME_Stream, TEXT("taktiki_kanal_d"), FNetworkProtocolTypes::IPv4) : nullptr;
	FUnvan U{ YERLI, YerliSinaq() };
	if (Al.IsEmpty() || !K->Din || !K->Din->Bind(*U.A()) || !K->Din->Listen(16)) {
		K->De(Al.IsEmpty() ? TEXT("Kanal proqramı (cloudflared) tapılmadı") : TEXT("Kanal açıla bilmədi"), EHal::XETA);
		return K;
	}
	K->Din->SetNonBlocking(true);
	K->Tp = K->Din->GetPortNo();
	if (YerliSinaq()) {
		K->KodS = TEXT("yerli-sinaq");
		K->Baslat();
		return K;
	}
	FPlatformProcess::CreatePipe(K->Oxu, K->Yz);
	FString Pq = Al, Ar = FString::Printf(TEXT("tunnel --config %s --no-autoupdate --url http://127.0.0.1:%d"), PLATFORM_WINDOWS ? TEXT("NUL") : TEXT("/dev/null"), K->Tp);
#if PLATFORM_LINUX
	if (FPlatformFileManager::Get().GetPlatformFile().FileExists(TEXT("/usr/bin/setpriv"))) Ar = TEXT("--pdeathsig KILL \"") + Al + TEXT("\" ") + Ar, Pq = TEXT("/usr/bin/setpriv"); // oyun qəfil bağlansa kanal açıq qalmasın
#endif
	K->Pr = FPlatformProcess::CreateProc(*Pq, *Ar, false, true, true, nullptr, 0, nullptr, K->Yz, nullptr);
	if (!K->Pr.IsValid()) {
		K->De(TEXT("Kanal proqramı işə düşmədi"), EHal::XETA);
		return K;
	}
	K->Baslat();
	return K;
}
TSharedPtr<FKanal> FKanal::Qosul(const FString &Kd) {
	TSharedPtr<FKanal> K(new FKanal());
	K->KodS = Temizle(Kd);
	K->De(TEXT("Otaq axtarılır..."), EHal::QURULUR);
	K->Baslat();
	return K;
}
FKanal::~FKanal() {
	bDayan = true;
	if (Sap) {
		Sap->WaitForCompletion();
		delete Sap;
		FSslModule::Get().GetSslManager().ShutdownSsl();
	}
	if (Pr.IsValid()) {
		FPlatformProcess::TerminateProc(Pr, true);
		FPlatformProcess::CloseProc(Pr);
	}
	if (Oxu || Yz) FPlatformProcess::ClosePipe(Oxu, Yz);
	Sil(Din);
}
uint32 FKanal::Run() {
	bEv ? EvIsi() : DostIsi();
	return 0;
}

// ---------- ev sahibi ----------
void FKanal::EvIsi() {
	struct FQonaq {
		TUniquePtr<FAxin> A;
		FDuz D;
		FUdp Y; ///< oyun serverinin gördüyü ünvan: hər dostun öz portu
		FString Id;
		double T = 0, SonT = Saat();
	};
	TArray<TUniquePtr<FQonaq>> L;
	TArray<TUniquePtr<FAxin>> Yeni;
	FUdp U;
	FStun St;
	if (!U.Ac(false)) return De(TEXT("Şəbəkə soketi açılmadı"), EHal::XETA);
	St.Hazirla();
	FString Cx;
	double YoxT = 0, PrT = 0;
	const TSharedRef<std::atomic<int32>> Yox = MakeShared<std::atomic<int32>>(0); ///< özümüzə zəng: 0 yox, 1 gedir, 2 alındı
	const double T0 = Saat();
	bool bQeyd = false;
	uint8 B[PAKET + 64];
	TArray<uint8> Unv;
	double UnvT = 0;
	while (!bDayan) {
		bool bIs = false;
		const double S = Saat();
		// kanal proqramının yazdıqları: kod və hazır olması
		if (YerliSinaq()) bQeyd = true;
		else if (S > PrT) {
			PrT = S + .1;
			const FString P = FPlatformProcess::ReadPipe(Oxu);
			if (Hal() == EHal::QURULUR) {
				Cx += P;
				if (Kod().IsEmpty()) {
					const int32 J = Cx.Find(FString(TEXT(".")) + DOMEN, ESearchCase::CaseSensitive), I = J > 0 ? Cx.Find(TEXT("https://"), ESearchCase::CaseSensitive, ESearchDir::FromEnd, J) : -1;
					if (I >= 0 && J - I < 90 && Cx.Mid(I + 8, J - I - 8) != TEXT("api")) {
						const FScopeLock Lk(&Kl);
						KodS = Cx.Mid(I + 8, J - I - 8);
					}
				}
				bQeyd |= Cx.Contains(TEXT("Registered tunnel connection"));
				if (S - T0 > 45 || !FPlatformProcess::IsProcRunning(Pr)) {
					UE_LOG(LogTaktiki, Warning, TEXT("KANAL proqramı (işləyir: %d, qeyd: %d): %s"), FPlatformProcess::IsProcRunning(Pr), bQeyd, *Cx.Right(1500));
					De(Cx.Contains(TEXT("429")) ? TEXT("Qısa müddətdə çox otaq açılıb. 10-15 dəqiqə gözlə və yenidən kod al.") : TEXT("Kanal açılmadı. İnternet bağlantısını yoxla və təkrar cəhd et."), EHal::XETA);
				}
			} else if (Hal() == EHal::HAZIR && !FPlatformProcess::IsProcRunning(Pr)) {
				De(TEXT("Kanal bağlandı. Yeni kod al."), EHal::XETA);
			}
		}
		if (bQeyd && Hal() == EHal::QURULUR && !Kod().IsEmpty() && S > YoxT) { // kod yalnız dost həqiqətən qoşula biləndə göstərilir
			YoxT = S + 1;
			if (*Yox == 2) {
				De(TEXT("Kod hazırdır. Dostuna göndər."), EHal::HAZIR);
			} else if (*Yox == 0) { // cavabı bu sap verir, ona görə yoxlama ayrıca sapda gedir
				*Yox = 1;
				Async(EAsyncExecution::Thread, [Kd = Kod(), Yox] {
					const TUniquePtr<FAxin> X = Zeng(Kd, TEXT("/yoxla"));
					*Yox = X && X->Basliq.StartsWith(TEXT("HTTP/1.1 404")) ? 2 : 0;
				});
			}
		}
		St.Sorus(U);
		if (S > UnvT) UnvT = S + 2, Unv = UnvanYaz(U, St.Xarici);
		// yeni gələnlər
		bool bGl = false;
		while (Din->HasPendingConnection(bGl) && bGl) {
			FSocket *X = Din->Accept(TEXT("taktiki_kanal_q"));
			if (!X) break;
			X->SetNonBlocking(true);
			X->SetNoDelay(true);
			TUniquePtr<FAxin> A = MakeUnique<FAxin>();
			A->S = X;
			if (Yeni.Num() + L.Num() < 24) Yeni.Add(MoveTemp(A));
		}
		for (int32 I = Yeni.Num() - 1; I >= 0; I--) {
			FAxin &A = *Yeni[I];
			A.Islet([](uint8, const uint8 *, int32) {}, [&A](const FString &X) {
				const FString Ac_ = TEXT("sec-websocket-key:");
				const int32 K = X.Find(Ac_, ESearchCase::IgnoreCase);
				if (!X.StartsWith(TEXT("GET /oyun/")) || K < 0) {
					A.Yaz(TEXT("HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close\r\n\r\n"));
					A.SonT = Saat() - 8; // cavab getsin, iki saniyədən sonra bağlanır
					return;
				}
				FString V = X.Mid(K + Ac_.Len());
				V = V.Left(V.Find(TEXT("\r\n"))).TrimStartAndEnd() + TEXT("258EAFA5-E914-47DA-95CA-C5AB0DC85B11");
				const FTCHARToUTF8 Q(*V);
				FSHA1 H1;
				H1.Update(reinterpret_cast<const uint8 *>(Q.Get()), Q.Length());
				H1.Final();
				uint8 Hs[20];
				H1.GetHash(Hs);
				A.Yaz(FString::Printf(TEXT("HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: %s\r\n\r\n"), *FBase64::Encode(Hs, 20)));
				A.Id = X.Mid(10, 32);
				A.bAciq = true;
			});
			if (A.bAciq) {
				const FString Id = A.Id;
				if (TUniquePtr<FQonaq> *E = L.FindByPredicate([&](const TUniquePtr<FQonaq> &X) { return X->Id == Id; })) { // kanalı qırılıb qayıdan dost: oyundakı yeri itmir
					(*E)->A = MoveTemp(Yeni[I]);
					(*E)->T = 0, (*E)->SonT = S;
					Yeni.RemoveAt(I);
					continue;
				}
				TUniquePtr<FQonaq> Q = MakeUnique<FQonaq>();
				Q->Id = Id;
				Q->A = MoveTemp(Yeni[I]);
				RAND_bytes(Q->D.Acar, 8);
				Q->D.bAcar = true;
				if (Q->Y.Ac(true)) L.Add(MoveTemp(Q));
				Yeni.RemoveAt(I);
				De(TEXT("Dost kanala qoşuldu"), EHal::HAZIR);
			} else if (A.bQirildi || S - A.SonT > 10) {
				Yeni.RemoveAt(I);
			}
		}
		// dostların məlumatı
		const FUnvan Oyun{ YERLI, OyunPort };
		int32 Br = 0, Mm = 0;
		for (int32 I = L.Num() - 1; I >= 0; I--) {
			FQonaq &Q = *L[I];
			Q.A->Islet([&](uint8 Nv, const uint8 *D, int32 N) {
				bIs = true;
				Q.SonT = S;
				if (Nv == 'D') Q.Y.At(D, N, Oyun);
				else if (Nv == 'S') UnvanOxu(D, N, Q.D.Namized);
			}, [](const FString &) {});
			if (S > Q.T) { // açar, oyunun başlaması və ünvanlarımız
				Q.T = S + 1;
				TArray<uint8> C(Q.D.Acar, 8);
				C.Add(Oyun.Port ? 1 : 0);
				C.Append(Unv);
				Q.A->Gonder('C', C.GetData(), C.Num());
			}
			Q.D.Yoxla(U);
			if (Q.D.bAciq) Q.SonT = S, Br++, Mm = FMath::Max(Mm, Q.D.Ms);
			FUnvan Kim;
			for (int32 K = 0, N; K < 64 && (N = Q.Y.Al(B, PAKET, Kim)) > 0; K++) { // oyun serverindən dosta
				bIs = true;
				if (Q.D.bAciq) Q.D.At(U, 'D', B, N, Q.D.Dost);
				else Q.A->Gonder('D', B, N);
			}
			if (S - Q.SonT > 15) {
				L.RemoveAt(I);
				De(TEXT("Dost kanaldan ayrıldı"), EHal::HAZIR);
			}
		}
		FUnvan Kim;
		for (int32 K = 0, N; K < 256 && (N = U.Al(B, sizeof(B), Kim)) > 0; K++) {
			if (St.Cavab(B, N)) continue;
			for (const auto &Q : L) {
				bool bM = false;
				if (Q->D.Geldi(U, B, N, Kim, bM)) bIs = true, Q->Y.At(B + 9, N - 9, Oyun);
				if (bM) break;
			}
		}
		Qn = L.Num();
		bBir = L.Num() && Br == L.Num();
		Ms = Mm;
		if (!bIs) FPlatformProcess::SleepNoStats(.001f);
	}
}

// ---------- dost ----------
void FKanal::DostIsi() {
	FUdp U, Y;
	FStun St;
	FDuz D;
	if (!U.Ac(false) || !Y.Ac(true)) return De(TEXT("Şəbəkə soketi açılmadı"), EHal::XETA);
	St.Hazirla();
	TUniquePtr<FAxin> A;
	const FString Kd = Kod(), Yol = TEXT("/oyun/") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
	FUnvan Oyun; // oyunun bu kompüterdəki ünvanı
	uint8 B[PAKET + 64];
	double T0 = Saat(), T = 0, ZT = 0;
	bool bBirDefe = false;
	while (!bDayan) {
		const double S = Saat();
		bool bIs = false;
		if (!A && S > ZT && !D.bAciq) {
			A = Zeng(Kd, *Yol);
			if (!A || !A->bAciq) {
				const bool bCavab = A && !A->Basliq.IsEmpty();
				UE_LOG(LogTaktiki, Display, TEXT("KANAL dost: cavab %s"), bCavab ? *A->Basliq.Left(24).Replace(TEXT("\r"), TEXT(" ")).Replace(TEXT("\n"), TEXT(" ")) : TEXT("yoxdur"));
				A.Reset();
				ZT = Saat() + 1.2;
				if (Saat() - T0 > (bBirDefe ? 30 : 25)) return De(bBirDefe ? TEXT("Otaqla bağlantı kəsildi") : bCavab ? TEXT("Belə otaq yoxdur. Kodu yoxla və dostundan oyunu açıq saxlamasını xahiş et.") : TEXT("İnternet bağlantısı yoxdur"), EHal::XETA);
				continue;
			}
			bBirDefe = true;
			T = 0;
			if (Hal() == EHal::QURULUR) De(TEXT("Otaq tapıldı, dostunun oyunu başlatması gözlənilir..."), EHal::QURULUR);
		}
		St.Sorus(U);
		if (A) {
			A->Islet([&](uint8 Nv, const uint8 *X, int32 N) {
				bIs = true;
				T0 = S;
				if (Nv == 'D') Y.At(X, N, Oyun);
				else if (Nv == 'C' && N >= 9) {
					FMemory::Memcpy(D.Acar, X, 8);
					D.bAcar = true;
					bOyun = X[8] != 0;
					UnvanOxu(X + 9, N - 9, D.Namized);
					if (bOyun && Hal() == EHal::QURULUR) {
						Lp = Y.Port;
						De(TEXT("Oyuna qoşulur..."), EHal::HAZIR);
					}
				}
			}, [](const FString &) {});
			if (S > T) {
				T = S + 1;
				const TArray<uint8> Un = UnvanYaz(U, St.Xarici);
				A->Gonder('S', Un.GetData(), Un.Num());
			}
			if (A->bQirildi) {
				A.Reset();
				ZT = S + .5;
			}
		}
		D.Yoxla(U);
		if (D.bAciq) T0 = S;
		FUnvan Kim;
		for (int32 K = 0, N; K < 128 && (N = Y.Al(B, PAKET, Kim)) > 0; K++) { // oyundan ev sahibinə
			bIs = true;
			Oyun = Kim;
			if (D.bAciq) D.At(U, 'D', B, N, D.Dost);
			else if (A) A->Gonder('D', B, N);
		}
		for (int32 K = 0, N; K < 256 && (N = U.Al(B, sizeof(B), Kim)) > 0; K++) {
			bool bM = false;
			if (!St.Cavab(B, N) && D.Geldi(U, B, N, Kim, bM)) bIs = true, Y.At(B + 9, N - 9, Oyun);
		}
		Qn = A || D.bAciq ? 1 : 0;
		bBir = D.bAciq;
		Ms = D.Ms;
		if (!bIs) FPlatformProcess::SleepNoStats(.001f);
	}
}
