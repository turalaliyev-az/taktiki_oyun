#include "Hazirliq.h"
#include "Yazici.h"

#include "Engine/Texture2D.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"

namespace Hazirliq {
FString Menbe;
namespace {
enum class ENov { Reng, Normal, Xetti, XettiA, Hdr }; ///< XettiA: dörd kanallı, xətti, alfa ilə

UTexture2D *Yaz(const FString &Ad, const FImage &I, ENov Nov, int32 Maks, bool bAlfa = false) {
	UTexture2D *T = Yazici::Yeni<UTexture2D>(TEXT("/Game/Tekstur/") + Ad);
	T->Source.Init(I);
	T->SRGB = Nov == ENov::Reng;
	T->MaxTextureSize = Maks;
	switch (Nov) {
		case ENov::Reng: T->CompressionSettings = TC_Default; break;
		case ENov::Normal:
			T->CompressionSettings = TC_Normalmap;
			T->LODGroup = TEXTUREGROUP_WorldNormalMap;
			T->bFlipGreenChannel = true; // mənbələr OpenGL normalıdır
			break;
		case ENov::Xetti: T->CompressionSettings = TC_Masks; break;
		case ENov::XettiA: T->CompressionSettings = TC_BC7; break;
		case ENov::Hdr:
			T->CompressionSettings = TC_HDR_Compressed;
			T->LODGroup = TEXTUREGROUP_Skybox;
			T->AddressX = TA_Wrap;
			T->AddressY = TA_Clamp;
			break;
	}
	if (bAlfa) { // kəsik maska uzaqda itməsin
		T->bDoScaleMipsForAlphaCoverage = true;
		T->AlphaCoverageThresholds = FVector4(0, 0, 0, .35);
	}
	T->UpdateResource();
	T->PostEditChange();
	Yazici::Saxla(T);
	return T;
}
bool Al(const FString &Fayl, const FString &Ad, ENov Nov, int32 Maks = 2048, bool bAlfa = false) {
	static const TArray<FString> Yalniz = [] { // -Yalniz=ad1,ad2: bütün teksturaları yox, yalnız bunları götür
		FString L;
		TArray<FString> A;
		if (FParse::Value(FCommandLine::Get(), TEXT("Yalniz="), L, false)) L.ParseIntoArray(A, TEXT(","));
		return A;
	}();
	if (Yalniz.Num() && !Yalniz.ContainsByPredicate([&](const FString &X) { return Ad.StartsWith(X); })) return true;
	FImage I;
	FString Y = Menbe / Fayl;
	if (!FPaths::FileExists(Y)) Y = FPaths::ProjectDir() / TEXT("../xam/tex") / FPaths::GetCleanFilename(Fayl); // Unreal üçün əlavə götürülənlər
	if (!FImageUtils::LoadImage(*Y, I)) {
		UE_LOG(LogTaktiki, Error, TEXT("Şəkil oxunmadı: %s"), *Y);
		return false;
	}
	Yaz(Ad, I, Nov, Maks, bAlfa);
	return true;
}
/// Döşənə bilən küy: silah səthi, kir və rəng fərqi üçün
void Kuy() {
	const int32 N = 512;
	FImage I;
	I.Init(N, N, ERawImageFormat::BGRA8, EGammaSpace::Linear);
	TArrayView64<FColor> P = I.AsBGRA8();
	auto Qat = [](double X, double Y, int32 Per, uint32 Tox) {
		auto H = [&](int32 A, int32 B) {
			uint32 K = (uint32(A % Per) * 374761393u + uint32(B % Per) * 668265263u) ^ (Tox * 2654435761u);
			K = (K ^ (K >> 13)) * 1274126177u;
			return ((K ^ (K >> 16)) & 0xffff) / 65535.0;
		};
		const int32 X0 = int32(X), Y0 = int32(Y);
		double Fx = X - X0, Fy = Y - Y0;
		Fx = Fx * Fx * Fx * (Fx * (Fx * 6 - 15) + 10);
		Fy = Fy * Fy * Fy * (Fy * (Fy * 6 - 15) + 10);
		return FMath::Lerp(FMath::Lerp(H(X0, Y0), H(X0 + 1, Y0), Fx), FMath::Lerp(H(X0, Y0 + 1), H(X0 + 1, Y0 + 1), Fx), Fy);
	};
	for (int32 Y = 0; Y < N; Y++)
		for (int32 X = 0; X < N; X++) {
			double V[3];
			for (int32 K = 0; K < 3; K++) {
				double S = 0, A = .5, T = 0;
				for (int32 O = 0; O < 6; O++) {
					const int32 Per = 8 << O;
					S += A * Qat(double(X) / N * Per, double(Y) / N * Per, Per, K * 31 + O + 1);
					T += A;
					A *= .55;
				}
				V[K] = FMath::Clamp((S / T - .5) * 1.7 + .5, 0.0, 1.0);
			}
			P[Y * N + X] = FColor(uint8(V[0] * 255), uint8(V[1] * 255), uint8(V[2] * 255), 255);
		}
	Yaz(TEXT("kuy"), I, ENov::Xetti, 512);
}
} // namespace

UTexture2D *Tekstur(const FString &Ad) {
	UTexture2D *T = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/Tekstur/%s.%s"), *Ad, *Ad));
	if (!T) UE_LOG(LogTaktiki, Error, TEXT("Tekstur yoxdur: %s"), *Ad);
	return T;
}

void Teksturlar() {
	for (const TCHAR *A : { TEXT("brick_wall_006"), TEXT("concrete_wall_004"), TEXT("concrete_wall_006"), TEXT("concrete_floor_02"), TEXT("old_planks_02"), TEXT("green_metal_rust"), TEXT("corrugated_iron_02"), TEXT("container_side"), TEXT("hessian_230"), TEXT("worn_corrugated_iron"), TEXT("dirt_floor"), TEXT("forrest_ground_01"), TEXT("grass_path_2"), TEXT("gravel_road"), TEXT("cliff_side"), TEXT("old_stone_wall"), TEXT("painted_plaster_wall"), TEXT("damaged_plaster"),
				 // Şuşa və təbiət (xam/ph2.py yükləyir)
				 TEXT("cobblestone_floor_04"), TEXT("castle_wall_slates"), TEXT("rustic_stone_wall"), TEXT("white_sandstone_bricks_03"), TEXT("clay_roof_tiles_03"), TEXT("leaves_forest_ground"), TEXT("marble_cliff_05"), TEXT("rocky_trail"), TEXT("castle_brick_07"), TEXT("sandstone_blocks_08"), TEXT("medieval_blocks_05"), TEXT("bark_brown_02"),
				 TEXT("qaya0"), TEXT("qaya1"), TEXT("qaya2"), TEXT("qaya3"), TEXT("dasb"), TEXT("kutuk2"), TEXT("cirpi"), TEXT("kuknar_g") }) {
		const FString Y = FString(TEXT("model/tex/")) + A;
		Al(Y + TEXT("_diff.jpg"), FString(A) + TEXT("_d"), ENov::Reng);
		Al(Y + TEXT("_nor.jpg"), FString(A) + TEXT("_n"), ENov::Normal);
		Al(Y + TEXT("_arm.jpg"), FString(A) + TEXT("_a"), ENov::Xetti, 1024);
	}
	Al(TEXT("../unreal/xam/qarabag/yuk/reng.png"), TEXT("qarabag_reng"), ENov::Reng, 8192); // Qarabağın peyk rəngi (xam/qarabag/qur.py)
	Al(TEXT("model/tex/kuknar_t.png"), TEXT("kuknar_t"), ENov::Reng, 2048, true);
	Al(TEXT("model/tex/kolb.png"), TEXT("kolb"), ENov::Reng, 1024, true);
	// əsgər: d dost, e düşmən geyimi
	for (const TCHAR *M : { TEXT("m01"), TEXT("m03"), TEXT("m04") }) {
		const FString Y = FString(TEXT("model/esger/")) + M;
		for (const TCHAR *H : { TEXT("body"), TEXT("equipment"), TEXT("helmet") }) {
			const FString A = FString(M) + TEXT("_") + H, F = Y + TEXT("_") + H;
			if (FString(M) == TEXT("m01")) Al(F + TEXT("_d.jpg"), A + TEXT("_d"), ENov::Reng);
			Al(F + TEXT("_e.jpg"), A + TEXT("_e"), ENov::Reng);
			Al(F + TEXT("_n.jpg"), A + TEXT("_n"), ENov::Normal);
			Al(F + TEXT("_r.jpg"), A + TEXT("_r"), ENov::Xetti, 1024);
		}
		Al(Y + TEXT("_head.jpg"), FString(M) + TEXT("_head_e"), ENov::Reng);
		Al(Y + TEXT("_head_n.jpg"), FString(M) + TEXT("_head_n"), ENov::Normal);
		Al(Y + TEXT("_head_r.jpg"), FString(M) + TEXT("_head_r"), ENov::Xetti, 1024);
	}
	// əşyalar: fayl adları <model>_<mənbə>_diff_1k
	struct FE { const TCHAR *Ad, *Menbe; bool bAlfa; };
	for (const FE &E : { FE{ TEXT("beton_mane"), TEXT("concrete_road_barrier"), false }, { TEXT("celek"), TEXT("Barrel_01_explosive"), false }, { TEXT("das0"), TEXT("boulder_01"), false }, { TEXT("kanistr"), TEXT("metal_jerrycan_green"), false },
				 { TEXT("kol0"), TEXT("shrub_02"), true }, { TEXT("kotuk"), TEXT("tree_stump_01"), false }, { TEXT("ot0"), TEXT("grass_medium_01"), true }, { TEXT("patron_qutusu"), TEXT("ammo_box"), false }, { TEXT("qiji0"), TEXT("fern_02"), true },
				 { TEXT("qutu_herbi"), TEXT("old_military_crate"), false }, { TEXT("qutu_taxta"), TEXT("wooden_military_crate"), false } }) {
		const FString Y = FString::Printf(TEXT("model/esya/%s_%s_"), E.Ad, E.Menbe);
		Al(Y + (E.bAlfa ? TEXT("diff_1k.png") : TEXT("diff_1k.jpg")), FString(E.Ad) + TEXT("_d"), ENov::Reng, 2048, E.bAlfa);
		Al(Y + TEXT("nor_gl_1k.jpg"), FString(E.Ad) + TEXT("_n"), ENov::Normal);
		Al(Y + TEXT("arm_1k.jpg"), FString(E.Ad) + TEXT("_a"), ENov::Xetti);
	}
	for (const TCHAR *A : { TEXT("alov"), TEXT("alov_yan"), TEXT("duman"), TEXT("parca"), TEXT("qan"), TEXT("qan_iz"), TEXT("iz_agac"), TEXT("iz_beton"), TEXT("iz_kerpic"), TEXT("iz_metal"), TEXT("iz_torpaq") })
		Al(FString(TEXT("tekstur/fx/")) + A + TEXT(".png"), A, ENov::Reng);
	// mayenin simulyasiyasından bişirilmiş tüstü, partlayış, alov (8x8 kadr, altı tərəfdən işıq)
	for (const TCHAR *A : { TEXT("partlayis_a"), TEXT("partlayis_b"), TEXT("torpaq_a"), TEXT("torpaq_b"), TEXT("bulud_a"), TEXT("bulud_b"), TEXT("yanma_a"), TEXT("yanma_b") })
		Al(FString(TEXT("tekstur/fx/")) + A + TEXT(".png"), FString(TEXT("fx_")) + A, ENov::XettiA);
	struct FS { const TCHAR *Ad, *Fayl; };
	for (const FS &X : { FS{ TEXT("service_pistol"), TEXT("tapanca_service_pistol") }, { TEXT("bolt_action_rifle_7_62"), TEXT("mosin_bolt_action_rifle_7_62") }, { TEXT("bolt_action_rifle_7_62_accesories"), TEXT("mosin_bolt_action_rifle_7_62_accesories") } }) {
		const FString Y = FString(TEXT("model/silah/")) + X.Fayl;
		Al(Y + TEXT("_diff_2k.jpg"), FString(TEXT("s_")) + X.Ad + TEXT("_d"), ENov::Reng);
		Al(Y + TEXT("_nor_gl_2k.jpg"), FString(TEXT("s_")) + X.Ad + TEXT("_n"), ENov::Normal);
		Al(Y + TEXT("_arm_2k.jpg"), FString(TEXT("s_")) + X.Ad + TEXT("_a"), ENov::Xetti, 1024);
	}
	for (const TCHAR *A : { TEXT("iz_agac_n"), TEXT("iz_beton_n"), TEXT("iz_kerpic_n"), TEXT("iz_metal_n"), TEXT("iz_torpaq_n") })
		Al(FString(TEXT("tekstur/fx/")) + A + TEXT(".png"), A, ENov::Normal);
	Al(TEXT("model/sema.exr"), TEXT("sema_gunduz"), ENov::Hdr, 4096);
	for (const TCHAR *A : { TEXT("seher"), TEXT("qurub"), TEXT("yagis") }) Al(FString::Printf(TEXT("model/sema_%s.exr"), A), FString::Printf(TEXT("sema_%s"), A), ENov::Hdr, 4096);
	Al(TEXT("model/sema_gece.exr"), TEXT("sema_gece"), ENov::Hdr, 4096);
	Kuy();
}

/// Xəritələrin hava şəkli (`-Sinaq=plan` çəkir): təlimat ekranında göstərilir
void Planlar() {
	const FString Q = FPaths::ProjectSavedDir() / TEXT("Sinaq/");
	for (const TCHAR *A : { TEXT("Baza"), TEXT("Kend"), TEXT("Korpu"), TEXT("Susa") }) {
		FImage I;
		const FString F = FString::Printf(TEXT("%splan_%s.png"), *Q, A);
		if (!FPaths::FileExists(F) || !FImageUtils::LoadImage(*F, I)) continue;
		if (I.SizeX != I.SizeY) { // ortadan kvadrat
			const int32 N = FMath::Min(I.SizeX, I.SizeY);
			FImage K;
			K.Init(N, N, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
			I.ChangeFormat(ERawImageFormat::BGRA8, EGammaSpace::sRGB);
			for (int32 Y = 0; Y < N; Y++) FMemory::Memcpy(&K.AsBGRA8()[int64(Y) * N], &I.AsBGRA8()[int64(Y + (I.SizeY - N) / 2) * I.SizeX + (I.SizeX - N) / 2], N * 4);
			I = MoveTemp(K);
		}
		I.ChangeFormat(ERawImageFormat::BGRA8, EGammaSpace::sRGB);
		FImage Y; // saat əqrəbi istiqamətində çevrilmiş nüsxə: şimal sağda
		Y.Init(I.SizeY, I.SizeX, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
		const int32 W = I.SizeX, H = I.SizeY;
		for (int32 R = 0; R < H; R++)
			for (int32 C = 0; C < W; C++) Y.AsBGRA8()[int64(C) * H + (H - 1 - R)] = I.AsBGRA8()[int64(R) * W + C];
		Yaz(FString(TEXT("plan_")) + A, I, ENov::Reng, 2048);
		Yaz(FString(TEXT("plan_")) + A + TEXT("_yan"), Y, ENov::Reng, 2048);
	}
}
} // namespace Hazirliq
