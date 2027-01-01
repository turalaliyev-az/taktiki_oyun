#include "HazirlaCommandlet.h"
#include "AssetCompilingManager.h"
#include "Hazirliq.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

UHazirlaCommandlet::UHazirlaCommandlet() {
	IsClient = true; // yoxsa material düyünləri diskdən yüklənmir
	IsEditor = true;
	LogToConsole = true;
}

int32 UHazirlaCommandlet::Main(const FString &P) {
	using namespace Hazirliq;
	if (!FParse::Value(*P, TEXT("Menbe="), Menbe)) {
		UE_LOG(LogTaktiki, Error, TEXT("-Menbe=<Godot layihəsinin oyun qovluğu> lazımdır"));
		return 1;
	}
	FString Is = TEXT("tekstur,material,model,texnika,esger,oz,beden,mocap,ses,xerite");
	FParse::Value(*P, TEXT("Is="), Is, false);
	TArray<FString> Hisse;
	Is.ParseIntoArray(Hisse, TEXT(","));
	auto Et = [&](const TCHAR *Ad, TFunctionRef<void()> F) {
		if (!Hisse.Contains(Ad)) return;
		const double T = FPlatformTime::Seconds();
		F();
		FAssetCompilingManager::Get().FinishAllCompilation();
		CollectGarbage(RF_Standalone);
		UE_LOG(LogTaktiki, Display, TEXT("=== %s hazırdır: %.1f s"), Ad, FPlatformTime::Seconds() - T);
	};
	bool b = true;
	Et(TEXT("tekstur"), [] { Teksturlar(); });
	Et(TEXT("material"), [] { Materiallar(); });
	Et(TEXT("model"), [] { Modeller(); });
	Et(TEXT("bayraq"), [] { Bayraq(); });
	Et(TEXT("tebiet"), [] { Tebiet(); });
	Et(TEXT("silah"), [] { Silahlar(); });
	Et(TEXT("texnika"), [] { Texnika(); });
	Et(TEXT("esger"), [&] { b = Esgerler(); });
	if (b) Et(TEXT("oz"), [&] { b = OzGovdeler(); });
	if (b) Et(TEXT("beden"), [&] { b = BedenFizikasi(); });
	if (b) Et(TEXT("mocap"), [&] { b = Mocap(); });
	Et(TEXT("ses"), [] { Sesler(); });
	Et(TEXT("plan"), [] { Planlar(); });
	FString Xr = TEXT("Baza,Kend,Korpu,Susa,Qarabag");
	FParse::Value(*P, TEXT("Xerite="), Xr, false);
	TArray<FString> Xl;
	Xr.ParseIntoArray(Xl, TEXT(","));
	for (const FString &A : Xl) Et(TEXT("xerite"), [&] { Xerite(A); });
	return b ? 0 : 1;
}
