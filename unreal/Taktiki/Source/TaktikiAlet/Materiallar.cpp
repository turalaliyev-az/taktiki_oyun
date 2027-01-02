#include "Hazirliq.h"
#include "Yazici.h"

#include "Engine/Texture2D.h"
#include "MaterialEditingLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionCollectionParameter.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionCameraVectorWS.h"
#include "Materials/MaterialExpressionDepthFade.h"
#include "Materials/MaterialExpressionEyeAdaptationInverse.h"
#include "Materials/MaterialExpressionLocalPosition.h"
#include "Materials/MaterialExpressionPerInstanceCustomData.h"
#include "Materials/MaterialExpressionPerInstanceRandom.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionSceneDepth.h"
#include "Materials/MaterialExpressionSceneTexture.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionTextureObjectParameter.h"
#include "Materials/MaterialExpressionTextureSampleParameter2D.h"
#include "Materials/MaterialExpressionTime.h"
#include "Materials/MaterialExpressionConstant3Vector.h"
#include "Materials/MaterialExpressionTransform.h"
#include "Materials/MaterialExpressionTransformPosition.h"
#include "Materials/MaterialExpressionTruncateLWC.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "Materials/MaterialExpressionVertexNormalWS.h"
#include "Materials/MaterialExpressionWorldPosition.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Materials/MaterialParameterCollection.h"
#include "PhysicalMaterials/PhysicalMaterial.h"

namespace Hazirliq {
namespace {
/// Material qrafikini kodla quran köməkçi
struct FQraf {
	UMaterial *M;
	int32 Y = 0;
	using FGir = TPair<const TCHAR *, UMaterialExpression *>;

	explicit FQraf(const TCHAR *Ad) { M = Yazici::Yeni<UMaterial>(FString(TEXT("/Game/Material/")) + Ad); }
	template <class T> T *E() { return CastChecked<T>(UMaterialEditingLibrary::CreateMaterialExpression(M, T::StaticClass(), -900, Y += 130)); }
	UMaterialExpression *S(const TCHAR *Ad, float V) {
		auto *X = E<UMaterialExpressionScalarParameter>();
		X->ParameterName = Ad;
		X->DefaultValue = V;
		return X;
	}
	UMaterialExpression *V(const TCHAR *Ad, const FLinearColor &C) {
		auto *X = E<UMaterialExpressionVectorParameter>();
		X->ParameterName = Ad;
		X->DefaultValue = C;
		return X;
	}
	UMaterialExpression *TObj(const TCHAR *Ad, const TCHAR *Tx, EMaterialSamplerType St) {
		auto *X = E<UMaterialExpressionTextureObjectParameter>();
		X->ParameterName = Ad;
		X->Texture = Tekstur(Tx);
		X->SamplerType = St;
		return X;
	}
	UMaterialExpressionCustom *Kod(const TCHAR *Kd, ECustomMaterialOutputType Cix, std::initializer_list<FGir> Gir, std::initializer_list<TPair<const TCHAR *, ECustomMaterialOutputType>> Elave = {}) {
		auto *X = CastChecked<UMaterialExpressionCustom>(UMaterialEditingLibrary::CreateMaterialExpression(M, UMaterialExpressionCustom::StaticClass(), -400, Y));
		X->Code = Kd;
		X->OutputType = Cix;
		X->Inputs.Reset();
		for (const FGir &G : Gir) {
			FCustomInput I;
			I.InputName = G.Key;
			I.Input.Expression = G.Value;
			// rəng parametrlərində 4 kanallı çıxış lazımdır
			I.Input.OutputIndex = 0;
			X->Inputs.Add(I);
		}
		for (const auto &O : Elave) {
			FCustomOutput C;
			C.OutputName = O.Key;
			C.OutputType = O.Value;
			X->AdditionalOutputs.Add(C);
		}
		X->RebuildOutputs();
		return X;
	}
	void Q(UMaterialExpression *X, const TCHAR *Cix, EMaterialProperty P) {
		// tək çıxışlı kod düyünündə çıxışın adı boş olur
		if (!UMaterialEditingLibrary::ConnectMaterialProperty(X, Cix, P) && !UMaterialEditingLibrary::ConnectMaterialProperty(X, TEXT(""), P)) UE_LOG(LogTaktiki, Error, TEXT("%s: %s çıxışı qoşulmadı"), *M->GetName(), Cix);
	}
	/// Bütün materialların ortaq hava parametri (MPC_Hava)
	UMaterialExpression *Hava(const TCHAR *Ad) {
		auto *X = E<UMaterialExpressionCollectionParameter>();
		X->Collection = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/Material/MPC_Hava.MPC_Hava"));
		X->ParameterName = Ad;
		X->ParameterId = X->Collection ? X->Collection->GetParameterId(Ad) : FGuid();
		return X;
	}
	UMaterial *Bitir() {
		M->PreEditChange(nullptr);
		M->PostEditChange();
		Yazici::Saxla(M);
		return M;
	}
};
constexpr auto F1 = CMOT_Float1;
constexpr auto F2 = CMOT_Float2;
constexpr auto F3 = CMOT_Float3;

UMaterialExpression *DunyaYeri(FQraf &G) {
	auto *W = G.E<UMaterialExpressionWorldPosition>();
	auto *T = G.E<UMaterialExpressionTruncateLWC>();
	T->Input.Expression = W;
	return T;
}

/// Modelin (və ya çoxaldılmış nüsxənin) dayaq nöqtəsinin dünya yeri
UMaterialExpression *NusxeYeri(FQraf &G) {
	auto *S = G.E<UMaterialExpressionConstant3Vector>();
	auto *X = G.E<UMaterialExpressionTransformPosition>();
	X->TransformSourceType = TRANSFORMPOSSOURCE_Instance;
	X->TransformType = TRANSFORMPOSSOURCE_World;
	X->Input.Expression = S;
	auto *T = G.E<UMaterialExpressionTruncateLWC>();
	T->Input.Expression = X;
	return T;
}

/// Tikili səthi: dünya fəzasında üç müstəvidən tekstura, iri ləkələr, aşağıda palçıq
void MUc() {
	FQraf G(TEXT("M_Uc"));
	auto *K = G.Kod(TEXT(R"(
float3 n = normalize(Parameters.TangentToWorld[2]);
float3 w = pow(abs(n), 6.0); w /= w.x + w.y + w.z;
float3 q = P / (Metr * 100.0);
float2 ux = float2(q.y, -q.z), uy = float2(q.x, -q.z), uz = float2(q.x, q.y);
float3 dx = ddx(q), dy = ddy(q);
float3 c = 0, a = 0, d = 0;
[branch] if (w.x > 0.02) { float2 gx = float2(dx.y, -dx.z), gy = float2(dy.y, -dy.z); c += w.x * D.SampleGrad(DSampler, ux, gx, gy).rgb; a += w.x * A.SampleGrad(ASampler, ux, gx, gy).rgb; float3 t = UnpackNormalMap(N.SampleGrad(NSampler, ux, gx, gy)).xyz; d += w.x * float3(0, t.x, -t.y); }
[branch] if (w.y > 0.02) { float2 gx = float2(dx.x, -dx.z), gy = float2(dy.x, -dy.z); c += w.y * D.SampleGrad(DSampler, uy, gx, gy).rgb; a += w.y * A.SampleGrad(ASampler, uy, gx, gy).rgb; float3 t = UnpackNormalMap(N.SampleGrad(NSampler, uy, gx, gy)).xyz; d += w.y * float3(t.x, 0, -t.y); }
[branch] if (w.z > 0.02) { c += w.z * D.SampleGrad(DSampler, uz, dx.xy, dy.xy).rgb; a += w.z * A.SampleGrad(ASampler, uz, dx.xy, dy.xy).rgb; float3 t = UnpackNormalMap(N.SampleGrad(NSampler, uz, dx.xy, dy.xy)).xyz; d += w.z * float3(t.x, t.y, 0); }
float2 mu = (abs(n.z) > 0.7 ? P.xy : float2(P.x + P.y, P.z * 0.6)) / 100.0;
float iri = Kuy.Sample(KuySampler, mu / 9.0).r, orta = Kuy.Sample(KuySampler, mu / 2.3 + 0.37).g;
c *= Reng.rgb * lerp(0.80, 1.14, iri);
float ks = 0;
if (Kir > 0) {
	float h = (P.z - (Dunya > 0.5 ? Pv.z : 0.0)) / 100.0 - BazaZ;
	ks = Kir * saturate(1.0 - h / (0.35 + 0.75 * orta)) * (1.0 - saturate(abs(n.z) * 1.4 - 0.4)) * 0.85;           // yerdən sıçrayan palçıq
	ks = max(ks, Kir * 0.55 * smoothstep(0.55, 0.82, Kuy.Sample(KuySampler, float2(mu.x / 1.1, mu.y / 11.0)).b) * (1.0 - abs(n.z))); // yağışın axıtdığı ləkə
	c = lerp(c, c * 0.45 + float3(0.050, 0.038, 0.024), ks);
}
Rough = saturate(a.g * KobudK + ks * 0.15 + (iri - 0.5) * 0.10);
Metal = a.b * MetalK + MetalD;
Metal *= 1.0 - ks;
if (Yas > 0.0) { // yağış: üfüqi səthlərdə su təbəqəsi, divarda axın zolaqları
	float ya = Yas * saturate(max(n.z, 0.0) * 1.2 + 0.45 * smoothstep(0.35, 0.65, Kuy.Sample(KuySampler, float2(mu.x / 1.7, mu.y / 9.0)).b));
	c *= lerp(1.0, 0.62, ya);
	Rough = lerp(Rough, lerp(0.34, 0.07, saturate(n.z) * smoothstep(0.45, 0.70, orta)), ya);
	d *= 1.0 - 0.6 * ya;
}
Ao = a.r;
Nor = normalize(n + d * NormK);
return c;
)"), F3,
			{ { TEXT("P"), DunyaYeri(G) }, { TEXT("D"), G.TObj(TEXT("D"), TEXT("concrete_wall_004_d"), SAMPLERTYPE_Color) }, { TEXT("N"), G.TObj(TEXT("N"), TEXT("concrete_wall_004_n"), SAMPLERTYPE_Normal) }, { TEXT("A"), G.TObj(TEXT("A"), TEXT("concrete_wall_004_a"), SAMPLERTYPE_Masks) },
					{ TEXT("Kuy"), G.TObj(TEXT("Kuy"), TEXT("kuy"), SAMPLERTYPE_Masks) }, { TEXT("Reng"), G.V(TEXT("Reng"), FLinearColor::White) }, { TEXT("Metr"), G.S(TEXT("Metr"), 3) }, { TEXT("NormK"), G.S(TEXT("NormK"), 1) }, { TEXT("KobudK"), G.S(TEXT("KobudK"), 1) },
					{ TEXT("MetalK"), G.S(TEXT("MetalK"), 0) }, { TEXT("MetalD"), G.S(TEXT("MetalD"), 0) }, { TEXT("Kir"), G.S(TEXT("Kir"), 0) }, { TEXT("BazaZ"), G.S(TEXT("BazaZ"), 0) }, { TEXT("Yas"), G.Hava(TEXT("Yas")) }, { TEXT("Dunya"), G.Hava(TEXT("Dunya")) }, { TEXT("Pv"), NusxeYeri(G) } },
			{ { TEXT("Rough"), F1 }, { TEXT("Metal"), F1 }, { TEXT("Ao"), F1 }, { TEXT("Nor"), F3 } });
	G.M->bTangentSpaceNormal = false;
	G.Q(K, TEXT("return"), MP_BaseColor);
	G.Q(K, TEXT("Rough"), MP_Roughness);
	G.Q(K, TEXT("Metal"), MP_Metallic);
	G.Q(K, TEXT("Ao"), MP_AmbientOcclusion);
	G.Q(K, TEXT("Nor"), MP_Normal);
	G.M->SetUsageByFlag(MATUSAGE_Nanite, true);
	G.M->SetUsageByFlag(MATUSAGE_InstancedStaticMeshes, true);
	G.Bitir();
}

/// Yer: çəmən, meşə döşəməsi, torpaq, çınqıl. Dörd təbəqə relyef parlaqlığına görə qarışır, təkər izləri və gölməçələr var
void MZemin() {
	FQraf G(TEXT("M_Zemin"));
	auto *K = G.Kod(TEXT(R"(
struct FZ { static float3 T(float3 c, float3 t, float d) { return lerp(dot(c, float3(0.30, 0.59, 0.11)).xxx, c, d) * t; } };
float2 p = P.xy / 100.0;
float iri = Kuy.Sample(KuySampler, p / 41.0).r, orta = Kuy.Sample(KuySampler, p / 7.3).g, xir = Kuy.Sample(KuySampler, p / 1.9).b, ince = Kuy.Sample(KuySampler, p / 0.53).r;
float m = length(max(abs(p - float2(0, -40)) - float2(50, 40), 0.0));                             // hasardan məsafə
float baza = 1.0 - smoothstep(0.5, 16.0, m + (orta - 0.5) * 11.0 + (xir - 0.5) * 4.0);
float yan = abs(p.x + (iri - 0.5) * 1.6);
float yol = (1.0 - smoothstep(2.0, 4.6, yan + (orta - 0.5) * 2.0 + (xir - 0.5) * 1.2)) * step(-6.0, p.y);  // darvazadan gələn yol
if (Xr > 0.5) { // kənd və körpü: maska təpə rəngindən gəlir
	float3 v = pow(abs(V.rgb), 2.2);
	yan = v.b * 8.0 + (iri - 0.5) * 0.5;
	baza = saturate((v.r + (orta - 0.5) * 0.9 + (xir - 0.5) * 0.35 - 0.5) * 2.2 + 0.5) * step(0.02, v.r);
	yol = saturate((v.g + (orta - 0.5) * 0.7 + (xir - 0.5) * 0.4 - 0.5) * 2.6 + 0.5) * step(0.02, v.g);
	m = 70.0 * (1.0 - saturate(v.r * 1.5 + v.g));
}
float Isl = max(Islaq, Yas * 1.25);
float g_yo = max(yol, baza * smoothstep(0.42, 0.66, iri * 0.45 + orta * 0.55 + (ince - 0.5) * 0.25) * 0.95);
float acq = smoothstep(0.60, 0.74, orta * 0.6 + iri * 0.4);
float g_to = max(max(baza, yol), acq * 0.8), g_me = smoothstep(0.38, 0.62, iri + (xir - 0.5) * 0.22);
float2 u1 = p / 2.6, u2 = float2(p.y, -p.x) / 4.3;                                              // iki ölçü: təkrar gözə dəymir
float3 c4 = FZ::T(lerp(D4.Sample(D4Sampler, u1).rgb, D4.Sample(D4Sampler, u2).rgb, 0.45), float3(0.30, 0.39, 0.19), 0.80);
float3 c1 = FZ::T(lerp(D1.Sample(D1Sampler, u1).rgb, D1.Sample(D1Sampler, u2).rgb, 0.45), float3(0.46, 0.48, 0.35), 0.70);
float3 c2 = FZ::T(lerp(D2.Sample(D2Sampler, u1 * 1.1).rgb, D2.Sample(D2Sampler, u2).rgb, 0.40), float3(0.50, 0.46, 0.38), 0.45);
float3 c3 = FZ::T(lerp(D3.Sample(D3Sampler, u1 * 1.15).rgb, D3.Sample(D3Sampler, u2 * 1.1).rgb, 0.40), float3(0.62, 0.62, 0.57), 0.26);
float l4 = dot(c4, 0.33), l1 = dot(c1, 0.33), l2 = dot(c2, 0.33), l3 = dot(c3, 0.33), q = (ince - 0.5) * 0.55;
float k1 = saturate((g_me + (l1 - l4) * 1.6 + q - 0.5) * 2.2 + 0.5), k2 = saturate((g_to + (l2 - l1) * 1.6 + q - 0.5) * 2.2 + 0.5), k3 = saturate((g_yo + (l3 - l2) * 1.6 + q - 0.5) * 2.2 + 0.5);
float3 c = lerp(lerp(lerp(c4, c1, k1), c2, k2), c3, k3);
float2 n4 = UnpackNormalMap(N4.Sample(N4Sampler, u1)).xy, n1 = UnpackNormalMap(N1.Sample(N1Sampler, u1)).xy, n2 = UnpackNormalMap(N2.Sample(N2Sampler, u1 * 1.1)).xy, n3 = UnpackNormalMap(N3.Sample(N3Sampler, u1 * 1.15)).xy;
float2 t = lerp(lerp(lerp(n4, n1, k1), n2, k2), n3, k3);
float iz = exp(-pow((yan - 0.92) / 0.24, 2.0)) * max(yol, baza * step(-34.0, p.y) * step(p.y, 0.0) * 0.8 * (1.0 - Xr)) * smoothstep(0.25, 0.55, orta * 0.5 + iri * 0.5);  // təkər izləri
float su = saturate(Isl) * smoothstep(0.62 - Yas * 0.10, 0.74 - Yas * 0.08, Kuy.Sample(KuySampler, p / 13.0 + 0.21).g + iz * 0.10) * saturate(max(baza, yol) * 1.5);  // çuxurlarda gölməçə
float yas = (1.0 - k2);
c = lerp(c, c * float3(1.10, 1.02, 0.74), yas * smoothstep(0.40, 0.70, iri * 0.6 + orta * 0.4));           // quru ot zolaqları
c = lerp(c, float3(0.040, 0.050, 0.020) * (0.7 + 0.8 * orta), yas * smoothstep(40.0, 150.0, m) * 0.55);    // uzaqda bitki örtüyü sıxdır
c *= lerp(1.0, 0.70, yas);
c *= lerp(0.74, 1.12, iri) * lerp(0.86, 1.10, xir) * lerp(1.0, 0.66, saturate(Isl * 0.6)) * (1.0 - su * 0.40) * (1.0 - iz * 0.28);
Rough = lerp(lerp(0.94, lerp(0.74, 0.50, Yas), saturate(Isl * (1.0 - yas * 0.7))), 0.05, su);
float3 n = normalize(Parameters.TangentToWorld[2]);
Nor = normalize(n + float3(t, 0) * (1.0 - su) * (1.0 - iz * 0.5));
float dik = smoothstep(0.84, 0.70, n.z + (orta - 0.5) * 0.16 + (xir - 0.5) * 0.08);   // dik yamac: çılpaq qaya
[branch] if (dik > 0.01) {
	float2 w = pow(abs(n.xy), 3.0); w /= w.x + w.y + 1e-4;
	float3 q = P / 420.0;
	float3 dx = ddx(q), dy = ddy(q);
	float3 r = w.x * D5.SampleGrad(D5Sampler, float2(q.y, -q.z), float2(dx.y, -dx.z), float2(dy.y, -dy.z)).rgb + w.y * D5.SampleGrad(D5Sampler, float2(q.x, -q.z) + 0.37, float2(dx.x, -dx.z), float2(dy.x, -dy.z)).rgb;
	float3 tx = UnpackNormalMap(N5.SampleGrad(N5Sampler, float2(q.y, -q.z), float2(dx.y, -dx.z), float2(dy.y, -dy.z))).xyz, ty = UnpackNormalMap(N5.SampleGrad(N5Sampler, float2(q.x, -q.z) + 0.37, float2(dx.x, -dx.z), float2(dy.x, -dy.z))).xyz;
	float3 dn = w.x * float3(0, tx.x, -tx.y) + w.y * float3(ty.x, 0, -ty.y);
	float lay = Kuy.Sample(KuySampler, float2((p.x + p.y) / 60.0, P.z / 620.0)).r;
	r *= Qaya.rgb * lerp(0.68, 1.22, lay) * lerp(0.85, 1.1, iri);
	r = lerp(r, c * 0.9, 0.35 * smoothstep(0.52, 0.75, orta) * smoothstep(0.45, 0.75, n.z));                       // çatlarda ot
	c = lerp(c, r, dik);
	Rough = lerp(Rough, 0.86 - 0.3 * Yas, dik);
	Nor = normalize(lerp(Nor, normalize(n + dn * 1.5), dik));
}
return c;
)"), F3,
			{ { TEXT("P"), DunyaYeri(G) }, { TEXT("D1"), G.TObj(TEXT("D1"), TEXT("forrest_ground_01_d"), SAMPLERTYPE_Color) }, { TEXT("D2"), G.TObj(TEXT("D2"), TEXT("dirt_floor_d"), SAMPLERTYPE_Color) }, { TEXT("D3"), G.TObj(TEXT("D3"), TEXT("gravel_road_d"), SAMPLERTYPE_Color) }, { TEXT("D4"), G.TObj(TEXT("D4"), TEXT("grass_path_2_d"), SAMPLERTYPE_Color) },
					{ TEXT("N1"), G.TObj(TEXT("N1"), TEXT("forrest_ground_01_n"), SAMPLERTYPE_Normal) }, { TEXT("N2"), G.TObj(TEXT("N2"), TEXT("dirt_floor_n"), SAMPLERTYPE_Normal) }, { TEXT("N3"), G.TObj(TEXT("N3"), TEXT("gravel_road_n"), SAMPLERTYPE_Normal) }, { TEXT("N4"), G.TObj(TEXT("N4"), TEXT("grass_path_2_n"), SAMPLERTYPE_Normal) },
					{ TEXT("D5"), G.TObj(TEXT("D5"), TEXT("marble_cliff_05_d"), SAMPLERTYPE_Color) }, { TEXT("N5"), G.TObj(TEXT("N5"), TEXT("marble_cliff_05_n"), SAMPLERTYPE_Normal) }, { TEXT("Qaya"), G.V(TEXT("Qaya"), FLinearColor(.95f, .92f, .84f)) },
					{ TEXT("Kuy"), G.TObj(TEXT("Kuy"), TEXT("kuy"), SAMPLERTYPE_Masks) }, { TEXT("Islaq"), G.S(TEXT("Islaq"), .55f) }, { TEXT("V"), G.E<UMaterialExpressionVertexColor>() }, { TEXT("Xr"), G.S(TEXT("Xr"), 0) }, { TEXT("Yas"), G.Hava(TEXT("Yas")) } },
			{ { TEXT("Rough"), F1 }, { TEXT("Nor"), F3 } });
	G.M->bTangentSpaceNormal = false;
	G.Q(K, TEXT("return"), MP_BaseColor);
	G.Q(K, TEXT("Rough"), MP_Roughness);
	G.Q(K, TEXT("Nor"), MP_Normal);
	G.M->SetUsageByFlag(MATUSAGE_Nanite, true);
	G.M->PhysMaterial = FizMat(EMat::Torpaq);
	G.Bitir();
}

/// Qarabağ torpağı. Uzaqda peykdən çəkilmiş rəng, yaxında ot, meşə döşəməsi, torpaq, çınqıl və qaya; aradakı keçid hamardır.
/// Təpə rəngi: r çılpaq torpaq, g çınqıl, b yolun oxuna məsafə / 8 m, a meşə. İkinci uv: x əkin, y su
void MDunya() {
	FQraf G(TEXT("M_Dunya"));
	auto *Uv0 = G.E<UMaterialExpressionTextureCoordinate>();
	auto *Uv1 = G.E<UMaterialExpressionTextureCoordinate>();
	Uv1->CoordinateIndex = 1;
	auto *K = G.Kod(TEXT(R"(
struct FZ { static float3 T(float3 c, float3 t, float d) { return lerp(dot(c, float3(0.30, 0.59, 0.11)).xxx, c, d) * t; } };
float2 p = P.xy / 100.0;
float uz = length(Parameters.WorldPosition_CamRelative) / 100.0;
float yx = 1.0 - smoothstep(25.0, 380.0, uz);
float3 s = Peyk.Sample(PeykSampler, U).rgb;
float iri = Kuy.Sample(KuySampler, p / 41.0).r, orta = Kuy.Sample(KuySampler, p / 7.3).g, xir = Kuy.Sample(KuySampler, p / 1.9).b, dag = Kuy.Sample(KuySampler, p / 230.0).g;
float3 n = normalize(Parameters.TangentToWorld[2]);
float mese = Parameters.VertexColor.a, ekin = W.x, suu = W.y;
// uzaq görünüş: peyk rəngi, üstündə təbii ləkələr
float3 uzaq = s * lerp(0.80, 1.20, iri * 0.55 + dag * 0.45) * lerp(0.90, 1.10, orta);
float mg = smoothstep(0.25, 0.7, mese + (orta - 0.5) * 0.3);
float tac = Kuy.Sample(KuySampler, p / 27.0 + 0.13).b;
uzaq = lerp(uzaq, uzaq * float3(0.80, 0.98, 0.66) * lerp(0.45, 1.25, tac * 0.6 + orta * 0.4), mg);
float3 c = uzaq;
float2 t = 0;
float kob = 0.92;
float dik = smoothstep(0.82, 0.66, n.z + (orta - 0.5) * 0.16 + (xir - 0.5) * 0.08);
[branch] if (yx > 0.003) {
	float ince = Kuy.Sample(KuySampler, p / 0.53).r;
	float yan = V.b * 8.0 + (iri - 0.5) * 0.4;
	float baza = saturate((V.r + (orta - 0.5) * 0.9 + (xir - 0.5) * 0.35 - 0.5) * 2.2 + 0.5) * step(0.02, V.r);
	float yol = saturate((V.g + (orta - 0.5) * 0.6 + (xir - 0.5) * 0.4 - 0.5) * 2.6 + 0.5) * step(0.02, V.g);
	float acq = smoothstep(0.60, 0.74, orta * 0.6 + iri * 0.4);
	float g_to = max(max(baza, yol), max(acq * 0.7 * (1.0 - mese), ekin * (0.45 + 0.35 * xir)));
	float g_me = saturate(smoothstep(0.38, 0.62, iri + (xir - 0.5) * 0.22) * 0.6 + mg);
	float2 u1 = p / 2.6, u2 = float2(p.y, -p.x) / 4.3;
	float3 c4 = FZ::T(lerp(D4.Sample(D4Sampler, u1).rgb, D4.Sample(D4Sampler, u2).rgb, 0.45), float3(0.30, 0.37, 0.18), 0.80);
	float3 c1 = FZ::T(lerp(D1.Sample(D1Sampler, u1).rgb, D1.Sample(D1Sampler, u2).rgb, 0.45), float3(0.46, 0.45, 0.33), 0.70);
	float3 c2 = FZ::T(lerp(D2.Sample(D2Sampler, u1 * 1.1).rgb, D2.Sample(D2Sampler, u2).rgb, 0.40), float3(0.50, 0.46, 0.38), 0.45);
	float3 c3 = FZ::T(lerp(D3.Sample(D3Sampler, u1 * 1.15).rgb, D3.Sample(D3Sampler, u2 * 1.1).rgb, 0.40), float3(0.62, 0.62, 0.57), 0.26);
	float l4 = dot(c4, 0.33), l1 = dot(c1, 0.33), l2 = dot(c2, 0.33), l3 = dot(c3, 0.33), q = (ince - 0.5) * 0.55;
	float k1 = saturate((g_me + (l1 - l4) * 1.6 + q - 0.5) * 2.2 + 0.5), k2 = saturate((g_to + (l2 - l1) * 1.6 + q - 0.5) * 2.2 + 0.5), k3 = saturate((yol + (l3 - l2) * 1.6 + q - 0.5) * 2.2 + 0.5);
	float3 y = lerp(lerp(lerp(c4, c1, k1), c2, k2), c3, k3);
	float2 n4 = UnpackNormalMap(N4.Sample(N4Sampler, u1)).xy, n1 = UnpackNormalMap(N1.Sample(N1Sampler, u1)).xy, n2 = UnpackNormalMap(N2.Sample(N2Sampler, u1 * 1.1)).xy, n3 = UnpackNormalMap(N3.Sample(N3Sampler, u1 * 1.15)).xy;
	t = lerp(lerp(lerp(n4, n1, k1), n2, k2), n3, k3) * yx;
	float iz = exp(-pow((yan - 0.85) / 0.24, 2.0)) * max(yol, baza) * step(V.b, 0.97) * smoothstep(0.25, 0.55, orta * 0.5 + iri * 0.5);
	float yas = 1.0 - k2;
	y = lerp(y, y * float3(1.10, 1.02, 0.74), yas * smoothstep(0.40, 0.70, iri * 0.6 + orta * 0.4));
	y *= lerp(0.80, 1.14, iri) * lerp(0.88, 1.10, xir) * (1.0 - iz * 0.28);
	// yaxın rəng peyk rənginə uyğunlaşır: eyni yer uzaqdan və yaxından eyni görünür
	float3 h = s / max(dot(s, 0.3333), 0.02);
	y = lerp(y, dot(y, 0.3333) * h, 0.55 * (1.0 - k3)) * lerp(1.0, clamp(dot(s, 0.3333) / 0.095, 0.65, 1.7), 0.7);
	float zo = sin(dot(p, normalize(float2(0.8, 0.6) * (dag > 0.5 ? 1.0 : -1.0) + float2(0.0, step(0.5, dag)))) * 8.4) * 0.5 + 0.5; // şum zolaqları
	y *= 1.0 - ekin * 0.16 * zo * smoothstep(90.0, 20.0, uz);
	float h1 = saturate(Yas * 1.25);
	kob = lerp(lerp(0.94, 0.66, k3 * 0.3), 0.45, h1 * (0.3 + 0.5 * k2));
	y *= lerp(1.0, 0.66, h1 * 0.6);
	c = lerp(uzaq, y, yx);
}
float3 Nn = normalize(n + float3(t, 0));
[branch] if (dik > 0.01) {
	float2 w = pow(abs(n.xy), 3.0); w /= w.x + w.y + 1e-4;
	float3 q = P / 620.0;
	float3 dx = ddx(q), dy = ddy(q);
	float3 r = w.x * D5.SampleGrad(D5Sampler, float2(q.y, -q.z), float2(dx.y, -dx.z), float2(dy.y, -dy.z)).rgb + w.y * D5.SampleGrad(D5Sampler, float2(q.x, -q.z) + 0.37, float2(dx.x, -dx.z), float2(dy.x, -dy.z)).rgb;
	float3 tx = UnpackNormalMap(N5.SampleGrad(N5Sampler, float2(q.y, -q.z), float2(dx.y, -dx.z), float2(dy.y, -dy.z))).xyz, ty = UnpackNormalMap(N5.SampleGrad(N5Sampler, float2(q.x, -q.z) + 0.37, float2(dx.x, -dx.z), float2(dy.x, -dy.z))).xyz;
	float3 dn = w.x * float3(0, tx.x, -tx.y) + w.y * float3(ty.x, 0, -ty.y);
	float lay = Kuy.Sample(KuySampler, float2((p.x + p.y) / 60.0, P.z / 620.0)).r;
	r *= 0.80 * lerp(0.68, 1.22, lay) * lerp(0.85, 1.1, iri) * lerp(1.0, clamp(dot(s, 0.3333) / 0.11, 0.6, 1.5), 0.7);
	r = lerp(r, c, max(0.35 * smoothstep(0.52, 0.75, orta), mg * 0.75));
	c = lerp(c, r, dik);
	kob = lerp(kob, 0.86 - 0.3 * Yas, dik);
	Nn = normalize(lerp(Nn, normalize(n + dn * 1.5 * (1.0 - smoothstep(300.0, 2500.0, uz))), dik));
}
float ss = smoothstep(0.55, 0.9, suu);
c = lerp(c, lerp(c * 0.55, c * 0.35 + float3(0.008, 0.014, 0.014), smoothstep(100.0, 900.0, uz)), ss);
kob = lerp(kob, lerp(0.45, 0.12, smoothstep(100.0, 900.0, uz)), ss);
Rough = kob;
Nor = lerp(Nn, n, ss * smoothstep(100.0, 900.0, uz));
return c * Parlaq;
)"), F3,
			{ { TEXT("P"), DunyaYeri(G) }, { TEXT("U"), Uv0 }, { TEXT("W"), Uv1 }, { TEXT("V"), G.E<UMaterialExpressionVertexColor>() }, { TEXT("Peyk"), G.TObj(TEXT("Peyk"), TEXT("qarabag_reng"), SAMPLERTYPE_Color) },
					{ TEXT("D1"), G.TObj(TEXT("D1"), TEXT("leaves_forest_ground_d"), SAMPLERTYPE_Color) }, { TEXT("D2"), G.TObj(TEXT("D2"), TEXT("dirt_floor_d"), SAMPLERTYPE_Color) }, { TEXT("D3"), G.TObj(TEXT("D3"), TEXT("gravel_road_d"), SAMPLERTYPE_Color) }, { TEXT("D4"), G.TObj(TEXT("D4"), TEXT("grass_path_2_d"), SAMPLERTYPE_Color) },
					{ TEXT("N1"), G.TObj(TEXT("N1"), TEXT("leaves_forest_ground_n"), SAMPLERTYPE_Normal) }, { TEXT("N2"), G.TObj(TEXT("N2"), TEXT("dirt_floor_n"), SAMPLERTYPE_Normal) }, { TEXT("N3"), G.TObj(TEXT("N3"), TEXT("gravel_road_n"), SAMPLERTYPE_Normal) }, { TEXT("N4"), G.TObj(TEXT("N4"), TEXT("grass_path_2_n"), SAMPLERTYPE_Normal) },
					{ TEXT("D5"), G.TObj(TEXT("D5"), TEXT("marble_cliff_05_d"), SAMPLERTYPE_Color) }, { TEXT("N5"), G.TObj(TEXT("N5"), TEXT("marble_cliff_05_n"), SAMPLERTYPE_Normal) }, { TEXT("Kuy"), G.TObj(TEXT("Kuy"), TEXT("kuy"), SAMPLERTYPE_Masks) }, { TEXT("Yas"), G.Hava(TEXT("Yas")) }, { TEXT("Parlaq"), G.S(TEXT("Parlaq"), 1) } },
			{ { TEXT("Rough"), F1 }, { TEXT("Nor"), F3 } });
	G.M->bTangentSpaceNormal = false;
	G.Q(K, TEXT("return"), MP_BaseColor);
	G.Q(K, TEXT("Rough"), MP_Roughness);
	G.Q(K, TEXT("Nor"), MP_Normal);
	G.M->PhysMaterial = FizMat(EMat::Torpaq);
	G.Bitir();
}
/// Asfalt lenti: çatlar, yamaqlar, solğun cizgilər, ovulmuş kənar. uv0: eninə -1..1, uzununa m; uv1: növ, yarım en
void MYol() {
	FQraf G(TEXT("M_Yol"));
	G.M->BlendMode = BLEND_Masked;
	auto *Uv0 = G.E<UMaterialExpressionTextureCoordinate>();
	auto *Uv1 = G.E<UMaterialExpressionTextureCoordinate>();
	Uv1->CoordinateIndex = 1;
	auto *K = G.Kod(TEXT(R"(
float2 p = P.xy / 100.0;
float uz = length(Parameters.WorldPosition_CamRelative) / 100.0;
float iri = Kuy.Sample(KuySampler, p / 23.0).r, orta = Kuy.Sample(KuySampler, p / 4.1).g, xir = Kuy.Sample(KuySampler, p / 0.9).b;
float en = W.y, x = U.x * en, kn = en - abs(x);
float3 d = D.Sample(DSampler, p / 2.1).rgb;
float3 c = lerp(float3(0.060, 0.059, 0.057), float3(0.115, 0.112, 0.105), iri * 0.6 + orta * 0.4) * lerp(0.75, 1.25, d.g * 1.6);
float cat = smoothstep(0.035, 0.0, abs(Kuy.Sample(KuySampler, p / 6.7 + 0.31).b - 0.5)) * smoothstep(0.45, 0.62, iri);
c *= 1.0 - 0.55 * cat;
c = lerp(c, float3(0.035, 0.034, 0.033), smoothstep(0.66, 0.69, Kuy.Sample(KuySampler, p / 11.0 + 0.7).r) * 0.7);           // yamaq
float iz = exp(-pow((abs(abs(x) - en * 0.5) - 0.75) / 0.30, 2.0));
c *= 1.0 - 0.16 * iz;
c = lerp(c, float3(0.20, 0.165, 0.12), smoothstep(0.9, 0.0, kn + (orta - 0.5) * 0.9) * 0.75);                                  // kənarda toz
float sol = smoothstep(0.30, 0.62, xir * 0.5 + orta * 0.5);
float cz = (1.0 - smoothstep(0.05, 0.08, abs(x))) * (W.x < 0.5 ? 1.0 : step(frac(U.y / 9.0), 0.38)) + (W.x < 0.5 ? 1.0 - smoothstep(0.05, 0.08, abs(kn - 0.45)) : 0.0);
c = lerp(c, float3(0.50, 0.49, 0.46), saturate(cz) * sol * 0.75 * (en > 2.9 ? 1.0 : 0.0));
if (W.x > 4.0) { c = float3(0.26, 0.25, 0.23) * lerp(0.7, 1.15, orta); kn = 1.0; }                                            // körpünün betonu
Mask = W.x > 4.0 ? 1.0 : smoothstep(0.0, 0.12, kn - 0.30 * xir * xir);
Rough = lerp(0.88, 0.22, saturate(Yas * 1.2) * (0.5 + 0.5 * orta));
Nor = normalize(float3(UnpackNormalMap(N.Sample(NSampler, p / 2.1)).xy * 0.6, 1.0));
return c * lerp(1.0, 0.6, Yas);
)"), F3,
			{ { TEXT("P"), DunyaYeri(G) }, { TEXT("U"), Uv0 }, { TEXT("W"), Uv1 }, { TEXT("D"), G.TObj(TEXT("D"), TEXT("concrete_floor_02_d"), SAMPLERTYPE_Color) }, { TEXT("N"), G.TObj(TEXT("N"), TEXT("concrete_floor_02_n"), SAMPLERTYPE_Normal) }, { TEXT("Kuy"), G.TObj(TEXT("Kuy"), TEXT("kuy"), SAMPLERTYPE_Masks) }, { TEXT("Yas"), G.Hava(TEXT("Yas")) } },
			{ { TEXT("Rough"), F1 }, { TEXT("Mask"), F1 }, { TEXT("Nor"), F3 } });
	G.Q(K, TEXT("return"), MP_BaseColor);
	G.Q(K, TEXT("Rough"), MP_Roughness);
	G.Q(K, TEXT("Mask"), MP_OpacityMask);
	G.Q(K, TEXT("Nor"), MP_Normal);
	G.M->PhysMaterial = FizMat(EMat::Beton);
	G.Bitir();
}

/// Uzaq dağlar: ətəkdə meşə, dikdə qaya, zirvədə qar
void MDag() {
	FQraf G(TEXT("M_Dag"));
	auto *K = G.Kod(TEXT(R"(
float3 n = normalize(Parameters.TangentToWorld[2]), p = P / 100.0;
float a = Kuy.Sample(KuySampler, p.xy / 410.0).r, b = Kuy.Sample(KuySampler, p.xy / 97.0).g, x = Kuy.Sample(KuySampler, p.xy / 23.0).b, z = Kuy.Sample(KuySampler, p.xy / 7.0).r;
float3 m = lerp(Mese1.rgb, Mese2.rgb, saturate(smoothstep(0.35, 0.65, a * 0.6 + b * 0.4) + (x - 0.5) * 0.5)) * lerp(0.55, 1.35, z) * lerp(0.75, 1.2, x);
float3 c = lerp(m, Cemen.rgb * lerp(0.7, 1.2, x), smoothstep(0.50, 0.66, b * 0.45 + a * 0.35 + p.z / 1100.0));
float2 w = abs(n.xy) + 1e-3; w /= w.x + w.y;
float3 q = float3(p.xy / 62.0, p.z / 48.0);
float3 r = (w.x * D.Sample(DSampler, q.yz).rgb + w.y * D.Sample(DSampler, q.xz).rgb) * Qaya.rgb * lerp(0.7, 1.15, b);
float dk = smoothstep(0.80, 0.68, n.z + (x - 0.5) * 0.16 + (a - 0.5) * 0.12 - saturate((p.z - 150.0) / 900.0) * 0.16);
c = lerp(c, r, dk);
float qr = smoothstep(Qar - 60.0, Qar + 110.0, p.z + (b - 0.5) * 170.0) * smoothstep(0.66, 0.80, n.z + (x - 0.5) * 0.22);
c = lerp(c, float3(0.52, 0.55, 0.60), qr);
Rough = lerp(0.95, 0.75, qr);
Nor = normalize(n + float3(x - 0.5, z - 0.5, 0) * 0.55);
return c;
)"), F3,
			{ { TEXT("P"), DunyaYeri(G) }, { TEXT("Kuy"), G.TObj(TEXT("Kuy"), TEXT("kuy"), SAMPLERTYPE_Masks) }, { TEXT("D"), G.TObj(TEXT("D"), TEXT("marble_cliff_05_d"), SAMPLERTYPE_Color) }, { TEXT("Mese1"), G.V(TEXT("Mese1"), FLinearColor(.020f, .034f, .014f)) }, { TEXT("Mese2"), G.V(TEXT("Mese2"), FLinearColor(.042f, .060f, .020f)) },
					{ TEXT("Cemen"), G.V(TEXT("Cemen"), FLinearColor(.060f, .070f, .028f)) }, { TEXT("Qaya"), G.V(TEXT("Qaya"), FLinearColor(.25f, .245f, .235f)) }, { TEXT("Qar"), G.S(TEXT("Qar"), 560) } },
			{ { TEXT("Rough"), F1 }, { TEXT("Nor"), F3 } });
	G.M->bTangentSpaceNormal = false;
	G.Q(K, TEXT("return"), MP_BaseColor);
	G.Q(K, TEXT("Rough"), MP_Roughness);
	G.Q(K, TEXT("Nor"), MP_Normal);
	G.M->SetUsageByFlag(MATUSAGE_Nanite, true);
	G.Bitir();
}

/// Çəmən: həndəsi ot yarpaqları (tekstura kəsiyi yoxdur). Rəng: hündürlük, topa və yer ləkəsinə görə yaşıldan quruya
void MCemen() {
	FQraf G(TEXT("M_Cemen"));
	auto *K = G.Kod(TEXT(R"(
float2 p = P.xy / 100.0;
float iri = Kuy.Sample(KuySampler, p / 41.0).r, orta = Kuy.Sample(KuySampler, p / 7.3).g;
float q = saturate(smoothstep(0.38, 0.72, iri * 0.5 + orta * 0.5) * 0.8 + (V.g - 0.5) * 0.9);
float3 c = lerp(float3(0.056, 0.104, 0.020), float3(0.168, 0.146, 0.060), q) * lerp(0.75, 1.30, V.b);
c *= lerp(0.62, 1.15, V.r);
Alt = c * float3(0.95, 1.0, 0.55) * V.r;
return c;
)"), F3, { { TEXT("P"), DunyaYeri(G) }, { TEXT("Kuy"), G.TObj(TEXT("Kuy"), TEXT("kuy"), SAMPLERTYPE_Masks) }, { TEXT("V"), G.E<UMaterialExpressionVertexColor>() } }, { { TEXT("Alt"), F3 } });
	auto *Kl = G.Kod(TEXT("float f = P.x * 0.006 + P.y * 0.004; float s = sin(T * 2.1 + f) * 0.6 + sin(T * 5.3 + f * 4.0 + V.g * 6.0) * 0.4; return float3(1.0, 0.5, -0.2) * s * V.r * V.r * 5.0;"), F3, { { TEXT("P"), DunyaYeri(G) }, { TEXT("T"), G.E<UMaterialExpressionTime>() }, { TEXT("V"), G.E<UMaterialExpressionVertexColor>() } });
	G.M->TwoSided = true;
	G.M->SetShadingModel(MSM_TwoSidedFoliage);
	G.M->SetUsageByFlag(MATUSAGE_Nanite, true);
	G.M->SetUsageByFlag(MATUSAGE_InstancedStaticMeshes, true);
	G.Q(K, TEXT("return"), MP_BaseColor);
	G.Q(K, TEXT("Alt"), MP_SubsurfaceColor);
	G.Q(G.S(TEXT("Kobud"), .7f), TEXT(""), MP_Roughness);
	G.Q(G.S(TEXT("Parilti"), .2f), TEXT(""), MP_Specular);
	G.Q(Kl, TEXT("return"), MP_WorldPositionOffset);
	G.Bitir();
}

/// Öz uv-si olan model: əşya və ya əsgər. bArm: a teksturası (ao, kobudluq, metal), yoxsa yalnız kobudluq
void MModel(const TCHAR *Ad, bool bArm, bool bSkelet, bool bDeri) {
	FQraf G(Ad);
	auto *Uv = G.E<UMaterialExpressionTextureCoordinate>();
	auto *K = G.Kod(bArm ? TEXT("float4 a = A.Sample(ASampler, U); Rough = a.g * KobudK; Metal = a.b; Ao = a.r; Nor = UnpackNormalMap(N.Sample(NSampler, U)).xyz; return D.Sample(DSampler, U).rgb * Reng.rgb;")
						 : TEXT("float4 a = A.Sample(ASampler, U); Rough = saturate(a.r * KobudK); Metal = 0; Ao = 1; Nor = UnpackNormalMap(N.Sample(NSampler, U)).xyz; return D.Sample(DSampler, U).rgb * Reng.rgb;"),
			F3, { { TEXT("U"), Uv }, { TEXT("D"), G.TObj(TEXT("D"), bArm ? TEXT("qutu_taxta_d") : TEXT("m01_body_e"), SAMPLERTYPE_Color) }, { TEXT("N"), G.TObj(TEXT("N"), bArm ? TEXT("qutu_taxta_n") : TEXT("m01_body_n"), SAMPLERTYPE_Normal) }, { TEXT("A"), G.TObj(TEXT("A"), bArm ? TEXT("qutu_taxta_a") : TEXT("m01_body_r"), SAMPLERTYPE_Masks) }, { TEXT("Reng"), G.V(TEXT("Reng"), FLinearColor::White) }, { TEXT("KobudK"), G.S(TEXT("KobudK"), 1) } },
			{ { TEXT("Rough"), F1 }, { TEXT("Metal"), F1 }, { TEXT("Ao"), F1 }, { TEXT("Nor"), F3 } });
	G.Q(K, TEXT("return"), MP_BaseColor);
	G.Q(K, TEXT("Rough"), MP_Roughness);
	G.Q(K, TEXT("Metal"), MP_Metallic);
	G.Q(K, TEXT("Ao"), MP_AmbientOcclusion);
	G.Q(K, TEXT("Nor"), MP_Normal);
	if (bDeri) {
		G.M->SetShadingModel(MSM_PreintegratedSkin);
		G.Q(G.V(TEXT("DeriAlti"), FLinearColor(.17f, .065f, .040f)), TEXT(""), MP_SubsurfaceColor);
	}
	G.M->SetUsageByFlag(MATUSAGE_SkeletalMesh, bSkelet);
	G.M->SetUsageByFlag(MATUSAGE_Nanite, !bSkelet);
	G.M->SetUsageByFlag(MATUSAGE_InstancedStaticMeshes, !bSkelet);
	G.Bitir();
}

/// Yarpaq, ot: kəsikli, işıq keçirən, küləkdə yellənən
void MYarpaq() {
	FQraf G(TEXT("M_Yarpaq"));
	auto *Uv = G.E<UMaterialExpressionTextureCoordinate>();
	auto *K = G.Kod(TEXT("float4 c = D.Sample(DSampler, U); Op = lerp(c.a, 1.0, Dolu); float3 r = c.rgb * lerp(Reng.rgb, Reng2.rgb, saturate(Rn + (Kuy.Sample(KuySampler, P.xz / 420.0).g - 0.5) * 0.7)) * lerp(0.85, 1.12, Kuy.Sample(KuySampler, P.xy / 900.0).r) * V.r; Alt = r * float3(0.75, 0.85, 0.30) * 0.9; return r;"), F3,
			{ { TEXT("U"), Uv }, { TEXT("P"), DunyaYeri(G) }, { TEXT("D"), G.TObj(TEXT("D"), TEXT("kol0_d"), SAMPLERTYPE_Color) }, { TEXT("Kuy"), G.TObj(TEXT("Kuy"), TEXT("kuy"), SAMPLERTYPE_Masks) }, { TEXT("Reng"), G.V(TEXT("Reng"), FLinearColor::White) }, { TEXT("Reng2"), G.V(TEXT("Reng2"), FLinearColor::White) }, { TEXT("Rn"), G.E<UMaterialExpressionPerInstanceRandom>() }, { TEXT("Dolu"), G.S(TEXT("Dolu"), 0) }, { TEXT("V"), G.E<UMaterialExpressionVertexColor>() } },
			{ { TEXT("Op"), F1 }, { TEXT("Alt"), F3 } });
	auto *Kl = G.Kod(TEXT("float h = saturate(L.z / (Hund * 100.0)); float f = P.x * 0.004 + P.y * 0.003; float s = sin(T * 1.7 + f) * 0.6 + sin(T * 4.1 + f * 3.1) * 0.25 + sin(T * 9.0 + L.x * 0.05 + L.y * 0.07) * 0.15; return float3(1.0, 0.45, 0) * s * h * h * Kulek;"), F3,
			{ { TEXT("P"), DunyaYeri(G) }, { TEXT("L"), G.E<UMaterialExpressionLocalPosition>() }, { TEXT("T"), G.E<UMaterialExpressionTime>() }, { TEXT("Hund"), G.S(TEXT("Hund"), 1) }, { TEXT("Kulek"), G.S(TEXT("Kulek"), 4) } });
	G.M->BlendMode = BLEND_Masked;
	G.M->OpacityMaskClipValue = .38f;
	G.M->TwoSided = true;
	G.M->SetShadingModel(MSM_TwoSidedFoliage);
	G.M->SetUsageByFlag(MATUSAGE_Nanite, true);
	G.M->SetUsageByFlag(MATUSAGE_InstancedStaticMeshes, true);
	G.Q(K, TEXT("return"), MP_BaseColor);
	G.Q(K, TEXT("Op"), MP_OpacityMask);
	G.Q(K, TEXT("Alt"), MP_SubsurfaceColor);
	G.Q(G.S(TEXT("Kobud"), .75f), TEXT(""), MP_Roughness);
	G.Q(G.S(TEXT("Parilti"), .25f), TEXT(""), MP_Specular);
	G.Q(Kl, TEXT("return"), MP_WorldPositionOffset);
	G.Bitir();
}

/// Silah səthi: obyekt fəzasında mikrorelyef, faskada metal çılpaqlaşır, taxtada damar
void MSilah() {
	FQraf G(TEXT("M_Silah"));
	auto *Nw = G.E<UMaterialExpressionVertexNormalWS>();
	auto *Nl = G.E<UMaterialExpressionTransform>();
	Nl->Input.Expression = Nw;
	Nl->TransformSourceType = TRANSFORMSOURCE_World;
	Nl->TransformType = TRANSFORM_Local;
	auto *K = G.Kod(TEXT(R"(
struct FU { static float3 Uc(Texture2D T, SamplerState S, float3 q, float3 a) { return T.Sample(S, q.yz).rgb * a.x + T.Sample(S, q.xz).rgb * a.y + T.Sample(S, q.xy).rgb * a.z; } };
float3 p = L.xzy / 100.0, n0 = normalize(On.xzy), a = pow(abs(n0), 4.0); a /= a.x + a.y + a.z;
float iri = FU::Uc(Kuy, KuySampler, p * 5.0, a).r, orta = FU::Uc(Kuy, KuySampler, p * 14.0 + 0.7, a).r; float3 x3 = FU::Uc(Kuy, KuySampler, p * 34.0 + 0.3, a); float xir = x3.r;
float s = Kenar * Asinma * smoothstep(0.44, 0.62, orta * 0.6 + xir * 0.4);
float c = (1.0 - Kenar) * Asinma * 0.032 * smoothstep(0.62, 0.84, FU::Uc(Kuy, KuySampler, p * float3(110.0, 110.0, 7.0), a).r);
float3 r = Reng.rgb * (0.72 + 0.34 * iri) * (0.94 + 0.12 * xir);
if (Damar > 0.0) { float d = FU::Uc(Kuy, KuySampler, float3(p.x * 26.0, p.y * 26.0, p.z * 1.6), a).r, d2 = FU::Uc(Kuy, KuySampler, float3(p.x * 90.0, p.y * 90.0, p.z * 5.0) + 0.5, a).r; r *= lerp(1.0, 0.45 + 1.1 * d, Damar) * lerp(1.0, 0.75 + 0.5 * d2, Damar); }
float w = max(s, c);
Metal = lerp(MetalD, MetalD > 0 ? 0.85 : 0.0, w);
Rough = clamp(lerp(Kobud + (xir - 0.5) * 0.24 + (iri - 0.5) * 0.18, 0.36, s * 0.8), 0.08, 1.0);
float3 g = float3(x3.g - 0.5, x3.b - 0.5, x3.r - 0.5); g -= n0 * dot(g, n0);
Meyl = g.xzy * 0.16 * Dene;
return lerp(r, Alt.rgb, w);
)"), F3,
			{ { TEXT("L"), G.E<UMaterialExpressionLocalPosition>() }, { TEXT("On"), Nl }, { TEXT("Kuy"), G.TObj(TEXT("Kuy"), TEXT("kuy"), SAMPLERTYPE_Masks) }, { TEXT("Reng"), G.V(TEXT("Reng"), FLinearColor(.05f, .05f, .05f)) }, { TEXT("Alt"), G.V(TEXT("Alt"), FLinearColor(.35f, .35f, .35f)) },
					{ TEXT("MetalD"), G.S(TEXT("MetalD"), 0) }, { TEXT("Kobud"), G.S(TEXT("Kobud"), .5f) }, { TEXT("Dene"), G.S(TEXT("Dene"), .3f) }, { TEXT("Asinma"), G.S(TEXT("Asinma"), .5f) }, { TEXT("Damar"), G.S(TEXT("Damar"), 0) }, { TEXT("Kenar"), G.S(TEXT("Kenar"), 0) } },
			{ { TEXT("Metal"), F1 }, { TEXT("Rough"), F1 }, { TEXT("Meyl"), F3 } });
	auto *Mw = G.E<UMaterialExpressionTransform>();
	Mw->Input.Expression = K;
	Mw->Input.OutputIndex = 3;
	Mw->TransformSourceType = TRANSFORMSOURCE_Local;
	Mw->TransformType = TRANSFORM_World;
	auto *N = G.Kod(TEXT("return normalize(normalize(Parameters.TangentToWorld[2]) + G);"), F3, { { TEXT("G"), Mw } });
	G.M->bTangentSpaceNormal = false;
	G.Q(K, TEXT("return"), MP_BaseColor);
	G.Q(K, TEXT("Metal"), MP_Metallic);
	G.Q(K, TEXT("Rough"), MP_Roughness);
	G.Q(N, TEXT("return"), MP_Normal);
	G.M->SetUsageByFlag(MATUSAGE_Nanite, true);
	G.M->SetUsageByFlag(MATUSAGE_InstancedStaticMeshes, true); // gilizlər
	G.Bitir();
}

/// Döyüş texnikası: kamuflyaj ləkələri, toz, yanıq izi. Çarx və tırtıl bəndləri ikinci/üçüncü uv-dəki məlumatla təpə şeyderində hərəkət edir.
/// Nüsxə məlumatı: 0 yanıq payı, 1 getdiyi yol (m), 2 ləkə rəngi (0 bizim, 1 düşmən)
void MZireh() {
	FQraf G(TEXT("M_Zireh"));
	auto Nm = [&G](const TCHAR *Ad, int32 No) {
		auto *X = G.E<UMaterialExpressionScalarParameter>();
		X->ParameterName = Ad;
		X->bUseCustomPrimitiveData = true;
		X->PrimitiveDataIndex = uint8(No);
		return X;
	};
	auto *Uv1 = G.E<UMaterialExpressionTextureCoordinate>();
	auto *Uv2 = G.E<UMaterialExpressionTextureCoordinate>();
	Uv1->CoordinateIndex = 1, Uv2->CoordinateIndex = 2;
	auto *Nl = G.E<UMaterialExpressionTransform>();
	Nl->Input.Expression = G.E<UMaterialExpressionVertexNormalWS>();
	Nl->TransformSourceType = TRANSFORMSOURCE_World;
	Nl->TransformType = TRANSFORM_Local;
	auto *K = G.Kod(TEXT(R"(
struct FU { static float4 Uc(Texture2D T, SamplerState S, float3 q, float3 a) { return T.Sample(S, q.yz) * a.x + T.Sample(S, q.xz) * a.y + T.Sample(S, q.xy) * a.z; } };
float3 p = L / 100.0, n0 = normalize(On), a = pow(abs(n0), 4.0); a /= a.x + a.y + a.z;
float3 k1 = FU::Uc(Kuy, KuySampler, p * 0.17 + 0.13, a).rgb, k2 = FU::Uc(Kuy, KuySampler, p * 1.1, a).rgb, k3 = FU::Uc(Kuy, KuySampler, p * 5.3 + 0.4, a).rgb;
float3 m2 = lerp(Reng2.rgb, Reng2.rgb * float3(0.62, 0.66, 0.60), Dus), m3 = lerp(Reng3.rgb, float3(0.085, 0.060, 0.036), Dus);
float l = k1.r + (k2.g - 0.5) * 0.14, q = k1.b + (k2.r - 0.5) * 0.14;
float3 c = Reng.rgb;
c = lerp(c, m2, smoothstep(0.535, 0.550, l) * Kamu);
c = lerp(c, m3, smoothstep(0.575, 0.590, q) * Kamu);
c *= (0.80 + 0.40 * k2.b) * (0.92 + 0.16 * k3.g);
float cz = smoothstep(0.66, 0.80, k3.r * 0.55 + k2.b * 0.45) * 0.55 * Asinma;
c = lerp(c, float3(0.16, 0.15, 0.14), cz);
float ust = saturate(Parameters.TangentToWorld[2].z);
float tz = Toz * saturate(smoothstep(0.30, 0.72, k2.g * 0.5 + k1.g * 0.5) * (0.35 + 0.5 * ust) + smoothstep(1.1, 0.25, p.z) * 0.75 * smoothstep(0.25, 0.6, k2.r));
c = lerp(c, float3(0.245, 0.200, 0.140) * (0.85 + 0.3 * k3.b), tz);
float yn = saturate(Yan * (0.55 + 0.9 * k2.r));
c = lerp(c, lerp(float3(0.012, 0.011, 0.010), float3(0.11, 0.045, 0.020), smoothstep(0.52, 0.72, k2.g) * 0.7), yn);
Metal = lerp(MetalD, 0.0, max(tz, yn));
Rough = clamp(lerp(lerp(Kobud + (k3.b - 0.5) * 0.2, 0.94, tz), 0.92, yn) - Yas * 0.25, 0.05, 1.0);
float3 g = float3(k3.g - 0.5, k3.b - 0.5, k3.r - 0.5); g -= n0 * dot(g, n0);
Meyl = g * 0.10;
return c * lerp(1.0, 0.72, Yas);
)"), F3,
			{ { TEXT("L"), G.E<UMaterialExpressionLocalPosition>() }, { TEXT("On"), Nl }, { TEXT("Kuy"), G.TObj(TEXT("Kuy"), TEXT("kuy"), SAMPLERTYPE_Masks) }, { TEXT("Reng"), G.V(TEXT("Reng"), FLinearColor(.095f, .105f, .055f)) }, { TEXT("Reng2"), G.V(TEXT("Reng2"), FLinearColor(.24f, .20f, .12f)) }, { TEXT("Reng3"), G.V(TEXT("Reng3"), FLinearColor(.030f, .034f, .024f)) },
					{ TEXT("Kamu"), G.S(TEXT("Kamu"), 1) }, { TEXT("MetalD"), G.S(TEXT("MetalD"), 0) }, { TEXT("Kobud"), G.S(TEXT("Kobud"), .7f) }, { TEXT("Asinma"), G.S(TEXT("Asinma"), 1) }, { TEXT("Toz"), G.S(TEXT("Toz"), .8f) }, { TEXT("Yan"), Nm(TEXT("Yan"), 0) }, { TEXT("Dus"), Nm(TEXT("Dus"), 2) }, { TEXT("Yas"), G.Hava(TEXT("Yas")) } },
			{ { TEXT("Metal"), F1 }, { TEXT("Rough"), F1 }, { TEXT("Meyl"), F3 } });
	auto *Mw = G.E<UMaterialExpressionTransform>();
	Mw->Input.Expression = K;
	Mw->Input.OutputIndex = 3;
	Mw->TransformSourceType = TRANSFORMSOURCE_Local;
	Mw->TransformType = TRANSFORM_World;
	auto *N = G.Kod(TEXT("return normalize(normalize(Parameters.TangentToWorld[2]) + G);"), F3, { { TEXT("G"), Mw } });
	auto *H = G.Kod(TEXT(R"(
if (B.x > 1.5) return float3(-A.x, 0.0, -A.y) * frac(Yol / B.y) * B.y * 100.0;
if (B.x > 0.5) {
	float s, c; sincos(Yol * B.y, s, c);
	float2 d = L.xz - A * 100.0;
	return float3(d.x * c + d.y * s - d.x, 0.0, d.y * c - d.x * s - d.y);
}
return float3(0.0, 0.0, 0.0);
)"), F3, { { TEXT("L"), G.E<UMaterialExpressionLocalPosition>() }, { TEXT("A"), Uv1 }, { TEXT("B"), Uv2 }, { TEXT("Yol"), Nm(TEXT("Yol"), 1) } });
	auto *Hw = G.E<UMaterialExpressionTransform>();
	Hw->Input.Expression = H;
	Hw->TransformSourceType = TRANSFORMSOURCE_Local;
	Hw->TransformType = TRANSFORM_World;
	G.M->bTangentSpaceNormal = false;
	G.Q(K, TEXT("return"), MP_BaseColor);
	G.Q(K, TEXT("Metal"), MP_Metallic);
	G.Q(K, TEXT("Rough"), MP_Roughness);
	G.Q(N, TEXT("return"), MP_Normal);
	G.Q(Hw, TEXT(""), MP_WorldPositionOffset);
	G.Bitir();
}

/// Sadə rəng, işıqlanma ilə
/// Azərbaycan bayrağı: üç zolaq, ağ aypara və səkkizguşəli ulduz. Ölçülər 72x36 vahidlikdir, parça küləkdə dalğalanır
void MBayraq() {
	FQraf G(TEXT("M_Bayraq"));
	static const TCHAR *Dalga = TEXT(R"(
float u = U.x, v = U.y, a = 26.0 * pow(u, 0.75);
float f1 = u * 10.5 - T * 6.2 + v * 0.9, f2 = u * 5.3 - T * 3.7 - v * 1.7;
float w = a * (sin(f1) * 0.62 + sin(f2) * 0.55);
)");
	auto *Uv = G.E<UMaterialExpressionTextureCoordinate>();
	auto *Vx = G.E<UMaterialExpressionTime>();
	auto *K = G.Kod(*(FString(Dalga) + TEXT(R"(
float2 p = U * float2(72.0, 36.0);
float e = max(fwidth(p.x), fwidth(p.y)) + 0.02;
float3 mavi = float3(0.0, 0.287, 0.503), qirmizi = float3(0.776, 0.0, 0.024), yasil = float3(0.0, 0.429, 0.133);
float3 c = lerp(mavi, qirmizi, smoothstep(12.0 - e, 12.0 + e, p.y));
c = lerp(c, yasil, smoothstep(24.0 - e, 24.0 + e, p.y));
float ay = max(length(p - float2(35.0, 18.0)) - 5.4, 4.5 - length(p - float2(36.5, 18.0)));
float2 q = p - float2(41.0, 18.0);
float b = atan2(q.y, q.x) / 0.7853982, r = length(q);
b = abs(frac(b) - 0.5) * 2.0;
float2 s = r * float2(cos((1.0 - b) * 0.3926991), sin((1.0 - b) * 0.3926991));
float2 A = float2(3.0, 0.0), B = 2.0 * float2(0.9238795, 0.3826834), D = B - A;
float ul = dot(s - A, normalize(float2(D.y, -D.x)) * sign(D.y));
c = lerp(c, float3(0.90, 0.90, 0.88), 1.0 - smoothstep(-e, e, min(ay, ul)));
float dw = a * (cos(f1) * 0.62 * 10.5 + cos(f2) * 0.55 * 5.3) / 340.0;
Nor = normalize(float3(-dw, 0.02 * sin(p.x * 40.0), 1.0));
c *= 0.86 + 0.14 * saturate(0.5 - dw * 0.6);
Alt = c * 0.75;
return c * 0.85;
)")), F3, { { TEXT("U"), Uv }, { TEXT("T"), Vx } }, { { TEXT("Alt"), F3 }, { TEXT("Nor"), F3 } });
	auto *Kl = G.Kod(*(FString(Dalga) + TEXT("return float3(-a * 0.10 * (1.0 - cos(f1)), w, -u * u * 16.0 - sin(f2) * a * 0.18);")), F3, { { TEXT("U"), Uv }, { TEXT("T"), Vx } });
	auto *Dn = G.E<UMaterialExpressionTransform>();
	Dn->Input.Expression = Kl;
	Dn->TransformSourceType = TRANSFORMSOURCE_Local;
	Dn->TransformType = TRANSFORM_World;
	G.M->TwoSided = true;
	G.M->SetShadingModel(MSM_TwoSidedFoliage);
	G.Q(K, TEXT("return"), MP_BaseColor);
	G.Q(K, TEXT("Alt"), MP_SubsurfaceColor);
	G.Q(K, TEXT("Nor"), MP_Normal);
	G.Q(G.S(TEXT("Kobud"), .8f), TEXT(""), MP_Roughness);
	G.Q(G.S(TEXT("Parilti"), .2f), TEXT(""), MP_Specular);
	G.Q(Dn, TEXT(""), MP_WorldPositionOffset);
	G.Bitir();
}

void MSade() {
	FQraf G(TEXT("M_Sade"));
	auto *R = G.V(TEXT("Reng"), FLinearColor(.1f, .1f, .1f));
	auto *I = G.Kod(TEXT("return R.rgb * I;"), F3, { { TEXT("R"), R }, { TEXT("I"), G.S(TEXT("Isiq"), 0) } });
	G.Q(R, TEXT(""), MP_BaseColor);
	G.Q(I, TEXT("return"), MP_EmissiveColor);
	G.Q(G.S(TEXT("Kobud"), .6f), TEXT(""), MP_Roughness);
	G.Q(G.S(TEXT("MetalD"), 0), TEXT(""), MP_Metallic);
	G.M->SetUsageByFlag(MATUSAGE_Nanite, true);
	G.M->SetUsageByFlag(MATUSAGE_SkeletalMesh, true);
	G.M->SetUsageByFlag(MATUSAGE_InstancedStaticMeshes, true);
	G.Bitir();
}

void MGoy() {
	FQraf G(TEXT("M_Goy"));
	auto *K = G.Kod(TEXT("float3 d = -normalize(C); float2 uv = float2(atan2(d.y, d.x) / 6.2831853 + Don, acos(clamp(d.z, -1.0, 1.0)) / 3.14159265); float3 c = T.SampleLevel(TSampler, uv, 0).rgb; return c * Reng.rgb * Guc;"), F3,
			{ { TEXT("C"), G.E<UMaterialExpressionCameraVectorWS>() }, { TEXT("T"), G.TObj(TEXT("T"), TEXT("sema_gece"), SAMPLERTYPE_LinearColor) }, { TEXT("Don"), G.S(TEXT("Don"), 0) }, { TEXT("Guc"), G.S(TEXT("Guc"), 1) }, { TEXT("Reng"), G.V(TEXT("Reng"), FLinearColor::White) } });
	G.M->SetShadingModel(MSM_Unlit);
	G.M->bIsSky = true;
	G.M->TwoSided = true;
	G.Q(K, TEXT("return"), MP_EmissiveColor);
	G.Bitir();
}

/// Hissəcik: hər nüsxənin rəngi, şəffaflığı, kadrı və parlaqlığı C++-dan gəlir. bAlov: işıq saçan, toplanan
void MZerre(const TCHAR *Ad, const TCHAR *Tx, bool bAlov, bool bKesik, int32 Sut, int32 Set) {
	FQraf G(Ad);
	auto Ic = [&](int32 I) {
		auto *X = G.E<UMaterialExpressionPerInstanceCustomData>();
		X->DataIndex = I;
		return X;
	};
	auto *Uv = G.E<UMaterialExpressionTextureCoordinate>();
	auto *K = G.Kod(*FString::Printf(TEXT("float f = floor(F + 0.5); float2 u = (clamp(U, 0.01, 0.99) + float2(fmod(f, %d.0), floor(f / %d.0))) / float2(%d.0, %d.0); float4 c = T.Sample(TSampler, u); Op = saturate(c.a * A * %s); return c.rgb * float3(R, Y, B)%s;"), Sut, Sut, Sut, Set, bKesik ? TEXT("1.0") : TEXT("Df"), bAlov ? TEXT(" * c.a * A * Guc") : TEXT("")), F3,
			{ { TEXT("U"), Uv }, { TEXT("T"), G.TObj(TEXT("T"), Tx, SAMPLERTYPE_Color) }, { TEXT("R"), Ic(0) }, { TEXT("Y"), Ic(1) }, { TEXT("B"), Ic(2) }, { TEXT("A"), Ic(3) }, { TEXT("F"), Ic(4) }, { TEXT("Guc"), G.S(TEXT("Guc"), 1) }, { TEXT("Df"), bKesik ? G.S(TEXT("Df"), 1) : (UMaterialExpression *)G.E<UMaterialExpressionDepthFade>() } },
			{ { TEXT("Op"), F1 } });
	if (!bKesik)
		for (UMaterialExpression *X : UMaterialEditingLibrary::GetMaterialExpressions(G.M))
			if (auto *D = Cast<UMaterialExpressionDepthFade>(X)) D->FadeDistanceDefault = 25;
	G.M->TwoSided = true;
	G.M->SetUsageByFlag(MATUSAGE_InstancedStaticMeshes, true);
	if (bAlov) {
		G.M->BlendMode = BLEND_Additive;
		G.M->SetShadingModel(MSM_Unlit);
		G.Q(K, TEXT("return"), MP_EmissiveColor);
	} else {
		G.M->BlendMode = bKesik ? BLEND_Masked : BLEND_Translucent;
		if (!bKesik) G.M->TranslucencyLightingMode = TLM_VolumetricNonDirectional;
		G.Q(K, TEXT("return"), MP_BaseColor);
		G.Q(G.S(TEXT("Kobud"), 1), TEXT(""), MP_Roughness);
	}
	G.Q(K, TEXT("Op"), bKesik ? MP_OpacityMask : MP_Opacity);
	G.Bitir();
}

/// Tüstü, toz, partlayış, alov: 8x8 kadr, altı tərəfdən əvvəlcədən hesablanmış işıq (Godot: tustu.gdshader)
/// nüsxə məlumatı: rəng (rgb), şəffaflıq, kadr, alovun gücü, yumşalma (sm), güzgü
void MFx() {
	FQraf G(TEXT("M_Fx"));
	auto Ic = [&](int32 I) {
		auto *X = G.E<UMaterialExpressionPerInstanceCustomData>();
		X->DataIndex = I;
		return X;
	};
	auto *W = G.E<UMaterialExpressionWorldPosition>();
	W->WorldPositionShaderOffset = WPT_CameraRelative;
	auto *K = G.Kod(TEXT(R"(
float2 Uv = U;
float2 u = clamp(float2(Gz > 0.5 ? 1.0 - Uv.x : Uv.x, Uv.y), 0.012, 0.988), dx = ddx(Uv) / 8.0, dy = ddy(Uv) / 8.0;
float f = floor(F), k = F - f, f2 = fmod(f + 1.0, 64.0);
float2 u0 = (u + float2(fmod(f, 8.0), floor(f / 8.0))) / 8.0, u1 = (u + float2(fmod(f2, 8.0), floor(f2 / 8.0))) / 8.0;
float4 a = lerp(Ta.SampleGrad(TaSampler, u0, dx, dy), Ta.SampleGrad(TaSampler, u1, dx, dy), k), b = lerp(Tb.SampleGrad(TbSampler, u0, dx, dy), Tb.SampleGrad(TbSampler, u1, dx, dy), k);
if (Gz > 0.5) a.rg = a.gr;
float3 px = ddx(P), py = ddy(P); float2 ux = ddx(Uv), uy = ddy(Uv); float dt = ux.x * uy.y - uy.x * ux.y; dt = abs(dt) < 1e-12 ? 1e-12 : dt;
float3 sag = normalize((px * uy.y - py * ux.y) / dt), ust = -normalize((py * ux.x - px * uy.x) / dt), on = -normalize(P);
float der = Parameters.ScreenPosition.w, s = smoothstep(0.0, 1.0, saturate((Sd - der) / max(Ym, 1.0))) * smoothstep(Yaxin * 0.4, Yaxin, der);
s *= smoothstep(0.015, 0.09, Uv.y) * smoothstep(0.01, 0.07, Uv.x) * smoothstep(0.99, 0.93, Uv.x); // lövhənin kənarı və qonşu kadr görünməsin
if (Yanir > 0.5) s *= smoothstep(1.0, 0.86, Uv.y) * lerp(1.0, smoothstep(0.42, 0.20, abs(Uv.x - 0.5)), smoothstep(0.80, 0.97, Uv.y)); // alovun düz alt kənarı görünməsin
float al = a.a * A * s;
float3 L = normalize(GunesYon.xyz); float x = dot(L, sag), y = dot(L, ust), z = dot(L, on);
float i = (x > 0.0 ? a.r : a.g) * x * x + (y > 0.0 ? a.b : b.r) * y * y + (z > 0.0 ? b.b : b.g) * z * z;
i *= 1.0 + 0.9 * pow(saturate(-z), 5.0);                                                                                                  // işığa qarşı baxanda kənarlar parlayır
float ao = saturate(a.b * 0.55 + (a.r + a.g + b.g + b.b) * 0.10 + b.r * 0.05);
float3 c = float3(R, Y, B) * (i * GunesReng.rgb / 3.14159 + ao * GoyReng.rgb) * al;
float h = b.a * b.a;
c += float3(1.0, 0.62 * smoothstep(0.0, 0.7, h) + 0.17, 0.42 * h * h + 0.02) * h * Isti * AlovK * smoothstep(0.0, 0.04, h) * s * A;
Op = al;
return c;
)"), F3,
			{ { TEXT("U"), G.E<UMaterialExpressionTextureCoordinate>() }, { TEXT("P"), W }, { TEXT("Ta"), G.TObj(TEXT("Ta"), TEXT("fx_bulud_a"), SAMPLERTYPE_Masks) }, { TEXT("Tb"), G.TObj(TEXT("Tb"), TEXT("fx_bulud_b"), SAMPLERTYPE_Masks) }, { TEXT("R"), Ic(0) }, { TEXT("Y"), Ic(1) }, { TEXT("B"), Ic(2) }, { TEXT("A"), Ic(3) }, { TEXT("F"), Ic(4) }, { TEXT("Isti"), Ic(5) }, { TEXT("Ym"), Ic(6) }, { TEXT("Gz"), Ic(7) },
					{ TEXT("Sd"), G.E<UMaterialExpressionSceneDepth>() }, { TEXT("GunesYon"), G.V(TEXT("GunesYon"), FLinearColor(0, 0, 1)) }, { TEXT("GunesReng"), G.V(TEXT("GunesReng"), FLinearColor(3, 3, 3)) }, { TEXT("GoyReng"), G.V(TEXT("GoyReng"), FLinearColor(.5f, .5f, .5f)) }, { TEXT("AlovK"), G.S(TEXT("AlovK"), 1) }, { TEXT("Yaxin"), G.S(TEXT("Yaxin"), 60) }, { TEXT("Yanir"), G.S(TEXT("Yanir"), 0) } },
			{ { TEXT("Op"), F1 } });
	G.M->BlendMode = BLEND_AlphaComposite;
	G.M->SetShadingModel(MSM_Unlit);
	G.M->TwoSided = true;
	G.M->SetUsageByFlag(MATUSAGE_InstancedStaticMeshes, true);
	G.Q(K, TEXT("return"), MP_EmissiveColor);
	G.Q(K, TEXT("Op"), MP_Opacity);
	G.Bitir();
}

/// Partlayışın yerdə qoyduğu his: şüalı, kənarı dişli ləkə
void MHis() {
	FQraf G(TEXT("M_His"));
	auto *K = G.Kod(TEXT("float2 q = (U - 0.5) * 2.0; float l = length(q), a = atan2(q.y, q.x); float sua = Kuy.Sample(KuySampler, float2(cos(a), sin(a)) * 0.21 + 0.5).r, n = Kuy.Sample(KuySampler, U * 0.8).g; float i = 1.0 - smoothstep(0.0, 0.30, l); Op = saturate((1.0 - smoothstep(0.10, 0.45 + 0.55 * sua, l)) * (0.55 + 0.6 * n) * 1.15) * 0.96; return float3(0.030, 0.025, 0.020) + float3(0.05, 0.042, 0.032) * n * (1.0 - i);"), F3,
			{ { TEXT("U"), G.E<UMaterialExpressionTextureCoordinate>() }, { TEXT("Kuy"), G.TObj(TEXT("Kuy"), TEXT("kuy"), SAMPLERTYPE_Masks) } }, { { TEXT("Op"), F1 } });
	G.M->MaterialDomain = MD_DeferredDecal;
	G.M->BlendMode = BLEND_Translucent;
	G.Q(K, TEXT("return"), MP_BaseColor);
	G.Q(K, TEXT("Op"), MP_Opacity);
	G.Q(G.S(TEXT("Kobud"), .95f), TEXT(""), MP_Roughness);
	G.Bitir();
}

/// Güllə izi, lazer xətti: işıq saçan, toplanan
void MIsiqli() {
	FQraf G(TEXT("M_Isiqli"));
	auto *K = G.Kod(TEXT("return R.rgb * I;"), F3, { { TEXT("R"), G.V(TEXT("Reng"), FLinearColor(1, .5f, .2f)) }, { TEXT("I"), G.S(TEXT("Isiq"), 20) } });
	G.M->BlendMode = BLEND_Additive;
	G.M->SetShadingModel(MSM_Unlit);
	G.M->SetUsageByFlag(MATUSAGE_InstancedStaticMeshes, true);
	G.Q(K, TEXT("return"), MP_EmissiveColor);
	G.Bitir();
}

/// Lazer: ekrandakı parlaqlığı ekspozisiyadan asılı deyil. 0-cı fərdi ədəd: bu hissənin gücü
void MLazer() {
	FQraf G(TEXT("M_Lazer"));
	auto *P = G.E<UMaterialExpressionPerInstanceCustomData>();
	P->DataIndex = 0;
	P->ConstDefaultValue = 1;
	auto *K = G.Kod(TEXT("return R.rgb * (P * I);"), F3, { { TEXT("R"), G.V(TEXT("Reng"), FLinearColor(1, .04f, .02f)) }, { TEXT("P"), P }, { TEXT("I"), G.S(TEXT("Isiq"), 1) } });
	auto *E = G.E<UMaterialExpressionEyeAdaptationInverse>();
	E->LightValueInput.Expression = K;
	G.M->BlendMode = BLEND_Additive;
	G.M->SetShadingModel(MSM_Unlit);
	G.M->TwoSided = false;
	G.M->bUseTranslucencyVertexFog = false;
	G.M->SetUsageByFlag(MATUSAGE_InstancedStaticMeshes, true);
	G.Q(E, TEXT(""), MP_EmissiveColor);
	G.Bitir();
}

/// Yağış damcıları: hər lövhə kameranın ətrafındakı qutuda düşür və sərhəddə qutunun o biri tərəfindən qayıdır
void MYagis() {
	FQraf G(TEXT("M_Yagis"));
	auto *Uv = G.E<UMaterialExpressionTextureCoordinate>();
	auto *L = G.E<UMaterialExpressionLocalPosition>();
	auto *V = G.Kod(TEXT(R"(
float3 C = LWCToFloat(ResolvedView.TranslatedWorldCameraOrigin), K = Kam, B = float3(1600.0, 1600.0, 1200.0);
float3 b = L - float3(U, 0);
float h = frac(dot(floor(b * 0.37), float3(0.137, 0.271, 0.513)));
float3 v = float3(Kulek.xy * 100.0, -(820.0 + 260.0 * h));
float3 p = b + v * T - K;
p = (frac(p / B + 0.5) - 0.5) * B;                       // kameraya nisbətən yer
float3 o = normalize(v), y = normalize(cross(o, normalize(p + 0.001)));
p += y * (U.x - 0.5) * (0.35 + length(p) * 0.0011) + o * (U.y - 0.5) * 46.0;
return p + C - Dy;
)"), F3, { { TEXT("L"), L }, { TEXT("U"), Uv }, { TEXT("T"), G.E<UMaterialExpressionTime>() }, { TEXT("Kam"), G.V(TEXT("Kam"), FLinearColor(0, 0, 0)) }, { TEXT("Kulek"), G.V(TEXT("Kulek"), FLinearColor(1, .5f, 0)) }, { TEXT("Dy"), [&] { auto *W = G.E<UMaterialExpressionWorldPosition>(); W->WorldPositionShaderOffset = WPT_CameraRelative; return W; }() } });
	auto *K = G.Kod(TEXT("float d = length(P); Op = smoothstep(0.0, 0.25, U.y) * smoothstep(1.0, 0.7, U.y) * smoothstep(Yaxin, Yaxin + 60.0, d) * smoothstep(800.0, 420.0, d) * 0.30; return Reng.rgb;"), F3,
			{ { TEXT("U"), Uv }, { TEXT("P"), [&] { auto *W = G.E<UMaterialExpressionWorldPosition>(); W->WorldPositionShaderOffset = WPT_CameraRelative; return W; }() }, { TEXT("Reng"), G.V(TEXT("Reng"), FLinearColor(.5f, .55f, .6f)) }, { TEXT("Yaxin"), G.S(TEXT("Yaxin"), 40) } }, { { TEXT("Op"), F1 } });
	G.M->BlendMode = BLEND_Translucent;
	G.M->SetShadingModel(MSM_Unlit);
	G.M->TwoSided = true;
	G.Q(K, TEXT("return"), MP_EmissiveColor);
	G.Q(K, TEXT("Op"), MP_Opacity);
	G.Q(V, TEXT("return"), MP_WorldPositionOffset);
	G.Bitir();
}

/// Çay: tutqun dağ suyu, axın boyunca iki qat dalğa, yağışda damcı izləri
void MSu() {
	FQraf G(TEXT("M_Su"));
	auto *K = G.Kod(TEXT(R"(
float2 p = P.xy / 100.0;
float2 a = float2(p.x / 2.6, p.y / 5.5 - T * 0.16), b = float2(p.x / 1.1 + 0.3, p.y / 2.2 - T * 0.34);
float e = 0.012;
float h0 = Kuy.Sample(KuySampler, a).g, hx = Kuy.Sample(KuySampler, a + float2(e, 0)).g, hy = Kuy.Sample(KuySampler, a + float2(0, e)).g;
float k0 = Kuy.Sample(KuySampler, b).r, kx = Kuy.Sample(KuySampler, b + float2(e, 0)).r, ky = Kuy.Sample(KuySampler, b + float2(0, e)).r;
float2 n = float2(h0 - hx, h0 - hy) * 1.5 + float2(k0 - kx, k0 - ky) * (1.1 + Yas * 2.0);
Nor = normalize(float3(n, 1.0));
float kop = smoothstep(0.66, 0.80, h0 * 0.55 + k0 * 0.45);
Rough = lerp(0.05, 0.45, kop);
return lerp(float3(0.016, 0.026, 0.020), float3(0.20, 0.22, 0.20), kop * 0.45);
)"), F3, { { TEXT("P"), DunyaYeri(G) }, { TEXT("T"), G.E<UMaterialExpressionTime>() }, { TEXT("Kuy"), G.TObj(TEXT("Kuy"), TEXT("kuy"), SAMPLERTYPE_Masks) }, { TEXT("Yas"), G.Hava(TEXT("Yas")) } }, { { TEXT("Rough"), F1 }, { TEXT("Nor"), F3 } });
	G.M->bTangentSpaceNormal = false;
	G.Q(K, TEXT("return"), MP_BaseColor);
	G.Q(K, TEXT("Rough"), MP_Roughness);
	G.Q(K, TEXT("Nor"), MP_Normal);
	G.M->PhysMaterial = FizMat(EMat::Su);
	G.Bitir();
}

void MIz() {
	FQraf G(TEXT("M_Iz"));
	auto *Uv = G.E<UMaterialExpressionTextureCoordinate>();
	auto *K = G.Kod(TEXT("float4 c = D.Sample(DSampler, U); Op = c.a; Nor = UnpackNormalMap(N.Sample(NSampler, U)).xyz; return c.rgb * Reng.rgb;"), F3,
			{ { TEXT("U"), Uv }, { TEXT("D"), G.TObj(TEXT("D"), TEXT("iz_beton"), SAMPLERTYPE_Color) }, { TEXT("N"), G.TObj(TEXT("N"), TEXT("iz_beton_n"), SAMPLERTYPE_Normal) }, { TEXT("Reng"), G.V(TEXT("Reng"), FLinearColor::White) } }, { { TEXT("Op"), F1 }, { TEXT("Nor"), F3 } });
	G.M->MaterialDomain = MD_DeferredDecal;
	G.M->BlendMode = BLEND_Translucent;
	G.Q(K, TEXT("return"), MP_BaseColor);
	G.Q(K, TEXT("Op"), MP_Opacity);
	G.Q(K, TEXT("Nor"), MP_Normal);
	G.Q(G.S(TEXT("Kobud"), .9f), TEXT(""), MP_Roughness);
	G.Bitir();
}

void MSuse() {
	FQraf G(TEXT("M_Suse"));
	G.M->BlendMode = BLEND_Translucent;
	G.M->TranslucencyLightingMode = TLM_Surface;
	G.M->PhysMaterial = FizMat(EMat::Suse);
	G.Q(G.V(TEXT("Reng"), FLinearColor(.03f, .05f, .05f)), TEXT(""), MP_BaseColor);
	G.Q(G.S(TEXT("Sef"), .28f), TEXT(""), MP_Opacity);
	G.Q(G.S(TEXT("Kobud"), .06f), TEXT(""), MP_Roughness);
	G.Bitir();
}

/// Gecə görmə cihazı: fosfor rəngi, işıq halqası, dənə, iki borunun görüş dairəsi; hər iki halda zədə və basdırılma.
/// İstilik kamerası: görüntü işıqdan yox, səthlərdən qurulur (G-bufer), isti cisimlərin temperaturu stensildədir. Tüstü bu buferdə olmadığı üçün onun içindən görür.
void MCihaz() {
	FQraf G(TEXT("M_Cihaz"));
	auto Sh = [&G](ESceneTextureId N) {
		auto *X = G.E<UMaterialExpressionSceneTexture>();
		X->SceneTextureId = N;
		return X;
	};
	auto *Sc = Sh(PPI_PostProcessInput0);
	auto *K = G.Kod(TEXT(R"(
struct FH {
	static float h(float2 p) { p = frac(p * float2(123.34, 456.21)); p += dot(p, p + 45.32); return frac(p.x * p.y); }
	static float2 isti(float2 g, float4 gun) { // x: temperatur, y: göydür
		float d = SceneTextureLookup(g, PPI_SceneDepth, false).r, cd = SceneTextureLookup(g, PPI_CustomDepth, false).r, st = SceneTextureLookup(g, PPI_CustomStencil, false).r;
		float3 n = SceneTextureLookup(g, PPI_WorldNormal, false).xyz;
		float lum = dot(SceneTextureLookup(g, PPI_BaseColor, false).rgb, float3(0.30, 0.59, 0.11)), goy = step(400000.0, d);
		float t = 0.10 + 0.34 * sqrt(saturate(lum)) + 0.045 * n.z + gun.w * saturate(dot(n, gun.xyz));
		t = lerp(0.20, t, exp(-d / 70000.0)) * (1.0 - goy) + 0.015 * goy;
		if (st > 0.5 && cd <= d * 1.0006 + 12.0) t = st / 255.0 * lerp(0.74, 1.0, saturate(-dot(n, ResolvedView.ViewForward) * 1.15)) * (0.90 + 0.5 * saturate(lum));
		return float2(t, goy);
	}
};
float2 uv = GetDefaultSceneTextureUV(Parameters, PPI_PostProcessInput0), px = View.ViewSizeAndInvSize.zw, buf = View.BufferSizeAndInvSize.zw;
float2 vp = GetViewportUV(Parameters), m = (vp - 0.5) * float2(px.y / px.x, 1.0);
if (Parazit > 0.0) { // dronun rabitəsi zəifləyəndə sətirlər sürüşür
	float s = floor(vp.y / px.y / 3.0), q = FH::h(float2(floor(vp.y * 26.0), floor(T * 19.0)));
	uv = ClampSceneTextureUV(uv + float2((FH::h(float2(s, floor(T * 60.0))) - 0.5) * Parazit * 0.018 + step(1.0 - Parazit * 0.45, q) * (q - 0.5) * 0.10 * Parazit, 0), PPI_PostProcessInput0);
}
float3 c = SceneTextureLookup(uv, PPI_PostProcessInput0, false).rgb; float r2 = dot(vp - 0.5, vp - 0.5) * 2.0;
if (Istilik > 0.5) { // ağ: isti
	float2 b1 = View.BufferSizeAndInvSize.zw, g = GetDefaultSceneTextureUV(Parameters, PPI_SceneDepth) + View.TemporalAAJitter.xy * float2(0.5, -0.5) * View.ViewSizeAndInvSize.xy * b1, or = 0;
	float4 gun = float4(GunYon.xyz, GunG); float2 o = FH::isti(g, gun); or += o;
	[loop] for (int i = 0; i < 6; i++) or += FH::isti(g + float2(cos(i * 1.0472), sin(i * 1.0472)) * b1 * (i % 2 ? 0.6 : 1.1), gun);
	or /= 7.0;
	float l = or.x + (o.x - or.x) * 0.35;
	float od = saturate((c.r - 0.80) * 6.0) * saturate((c.r - c.b - 0.38) * 5.0) * (1.0 - or.y); // alov
	float t = floor(T * 30.0);
	l = saturate((l - 0.02) * 1.34);
	l = max(l, od) + (FH::h(floor(vp / px * 0.5) + frac(t * 0.173) * 97.0) - 0.5) * 0.030 + (FH::h(float2(floor(vp.x / px.x * 0.5), 3.0)) - 0.5) * 0.012;
	c = saturate(l) * float3(0.97, 1.0, 0.985);
} else if (Cihaz > 0.5) {
	float3 gc = float3(0.56, 0.39, 0.05); // fotokatod qırmızıya və yaxın infraqırmızıya daha həssasdır
	float a = dot(c, gc), g = 0, g2 = 0;
	for (int i = 0; i < 12; i++) { float2 o = float2(cos(i * 2.399), sin(i * 2.399)) * sqrt(i + 0.7); g += dot(SceneTextureLookup(ClampSceneTextureUV(uv + o * buf * 2.2, PPI_PostProcessInput0), PPI_PostProcessInput0, true).rgb, gc); g2 += dot(SceneTextureLookup(ClampSceneTextureUV(uv + o * buf * 9.0, PPI_PostProcessInput0), PPI_PostProcessInput0, true).rgb, gc); }
	g /= 12.0; g2 /= 12.0;
	float l = a * 0.62 + g * 0.32 + max(g2 - 0.45, 0.0) * 0.28, t = floor(T * 45.0); l -= 0.55 * l * (1.0 - min(l, 1.0)) * smoothstep(0.25, 0.75, l); // parlaq yerlər ağarmasın: lazer seçilsin
	 float2 sp = floor(vp / px * 0.62);
	float n = FH::h(sp + frac(t * 0.173) * 97.0) - 0.5, p = step(0.9990, FH::h(floor(vp / px * 0.4) + frac(t * 0.37) * 71.0));
	l = l * (1.0 + n * 0.17) + n * 0.040 + p * 0.30 * (1.0 - l); l = clamp(l, 0.0, 1.2);
	c = lerp(float3(0.006, 0.016, 0.014), float3(0.74, 1.0, 0.88), l);
	float2 g1 = float2(max(abs(m.x) - 0.27, 0.0), m.y); c *= lerp(0.04, 1.0, smoothstep(0.535, 0.485, length(g1))) * (1.0 - 0.55 * dot(g1, g1));
}
if (Optika > 0.0) { // optik nişangahın görüş dairəsi
	float q = length((vp - 0.5) * float2(px.y / px.x, 1.0));
	c *= lerp(1.0, (1.0 - smoothstep(0.452, 0.468, q)) * (1.0 - 0.35 * smoothstep(0.30, 0.46, q)), Optika);
}
if (Parazit > 0.0) c = lerp(c, FH::h(floor(vp / px * 0.5) + frac(floor(T * 50.0) * 0.137) * 83.0).xxx * 0.8, saturate(Parazit * Parazit * 0.9));
float ly = dot(c, float3(0.30, 0.59, 0.11));
c = lerp(c, ly, saturate(Solgun * 0.8 + Basqi * 0.25));
c *= 1.0 - r2 * (0.16 + 0.60 * Basqi + 0.5 * Solgun);
c = lerp(c, float3(0.30, 0.01, 0.0) * (0.3 + ly), saturate(Zerbe * r2 * 1.6));
return c * Isiq;
)"), F3,
			{ { TEXT("Bagli"), Sc }, { TEXT("T"), G.E<UMaterialExpressionTime>() }, { TEXT("Cihaz"), G.S(TEXT("Cihaz"), 0) }, { TEXT("Solgun"), G.S(TEXT("Solgun"), 0) }, { TEXT("Basqi"), G.S(TEXT("Basqi"), 0) }, { TEXT("Zerbe"), G.S(TEXT("Zerbe"), 0) }, { TEXT("Isiq"), G.S(TEXT("Isiq"), 1) }, { TEXT("Optika"), G.S(TEXT("Optika"), 0) },
				{ TEXT("Istilik"), G.S(TEXT("Istilik"), 0) }, { TEXT("Parazit"), G.S(TEXT("Parazit"), 0) }, { TEXT("GunYon"), G.V(TEXT("GunYon"), FLinearColor(0, 0, 1, 0)) }, { TEXT("GunG"), G.S(TEXT("GunG"), 0) },
				{ TEXT("B1"), Sh(PPI_SceneDepth) }, { TEXT("B2"), Sh(PPI_CustomDepth) }, { TEXT("B3"), Sh(PPI_CustomStencil) }, { TEXT("B4"), Sh(PPI_BaseColor) }, { TEXT("B5"), Sh(PPI_WorldNormal) } });
	G.M->MaterialDomain = MD_PostProcess;
	G.M->BlendableLocation = BL_SceneColorAfterTonemapping;
	G.Q(K, TEXT("return"), MP_EmissiveColor);
	G.Bitir();
}

// ---------- nüsxələr ----------
struct FNus {
	UMaterialInstanceConstant *I;
	FNus(const FString &Ad, const TCHAR *Esas, EMat Fiz) {
		I = Yazici::Yeni<UMaterialInstanceConstant>(TEXT("/Game/Material/") + Ad);
		I->SetParentEditorOnly(Mat(Esas));
		I->PhysMaterial = FizMat(Fiz);
	}
	FNus &T(const TCHAR *P, const FString &Tx) { I->SetTextureParameterValueEditorOnly(FMaterialParameterInfo(P), Tekstur(Tx)); return *this; }
	FNus &Kesiksiz() { // yarpaq həndəsidir: kəsik maska lazım deyil, Nanite iki dəfə tez çəkir
		I->BasePropertyOverrides.bOverride_BlendMode = true;
		I->BasePropertyOverrides.BlendMode = BLEND_Opaque;
		return *this;
	}
	FNus &S(const TCHAR *P, float V) { I->SetScalarParameterValueEditorOnly(FMaterialParameterInfo(P), V); return *this; }
	FNus &V(const TCHAR *P, const FLinearColor &C) { I->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(P), C); return *this; }
	~FNus() {
		I->PostEditChange();
		Yazici::Saxla(I);
	}
};
FLinearColor Srgb(double R, double G, double B) { return FLinearColor(FColor(uint8(FMath::Clamp(R, 0., 1.) * 255), uint8(FMath::Clamp(G, 0., 1.) * 255), uint8(FMath::Clamp(B, 0., 1.) * 255))); }
} // namespace

UPhysicalMaterial *FizMat(EMat M) {
	const FString Ad = FString(TEXT("PM_")) + Maneler::M(M).Kod, Yol = TEXT("/Game/Material/") + Ad;
	if (auto *P = LoadObject<UPhysicalMaterial>(nullptr, *(Yol + TEXT(".") + Ad), nullptr, LOAD_NoWarn | LOAD_Quiet)) return P;
	auto *P = Yazici::Yeni<UPhysicalMaterial>(Yol);
	P->SurfaceType = EPhysicalSurface(int32(M) + 1);
	P->Friction = M == EMat::Polad ? .5f : .8f;
	P->Restitution = .2f;
	Yazici::Saxla(P);
	return P;
}
UMaterialInterface *Mat(const FString &Ad) {
	auto *M = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Material/%s.%s"), *Ad, *Ad));
	if (!M) UE_LOG(LogTaktiki, Error, TEXT("Material yoxdur: %s"), *Ad);
	return M;
}

void Materiallar() {
	for (int32 I = 0; I < int32(EMat::Say); I++) FizMat(EMat(I));
	{ // hava: Yas 0 quru, 1 yağış
		auto *C = Yazici::Yeni<UMaterialParameterCollection>(TEXT("/Game/Material/MPC_Hava"));
		FCollectionScalarParameter X;
		X.ParameterName = TEXT("Yas");
		X.DefaultValue = 0;
		C->ScalarParameters.Add(X);
		FCollectionScalarParameter Dy; // 1: açıq dünya, evlərin dibi sıfır hündürlükdə deyil
		Dy.ParameterName = TEXT("Dunya");
		Dy.DefaultValue = 0;
		C->ScalarParameters.Add(Dy);
		C->PostEditChange();
		Yazici::Saxla(C);
	}
	MUc();
	MZemin();
	MDunya();
	MZireh();
	MYol();
	MModel(TEXT("M_Esya"), true, false, false);
	MModel(TEXT("M_Esger"), false, true, false);
	MModel(TEXT("M_Deri"), false, true, true);
	MYarpaq();
	MCemen();
	MDag();
	MSilah();
	MSade();
	MBayraq();
	MGoy();
	MZerre(TEXT("M_Duman"), TEXT("duman"), false, false, 2, 2);
	MZerre(TEXT("M_Qan"), TEXT("qan"), false, false, 2, 2);
	MZerre(TEXT("M_Parca"), TEXT("parca"), false, true, 2, 2);
	MZerre(TEXT("M_Alov"), TEXT("alov"), true, false, 2, 2);
	MZerre(TEXT("M_AlovYan"), TEXT("alov_yan"), true, false, 1, 2);
	MFx();
	MHis();
	MIsiqli();
	MLazer();
	MIz();
	MSu();
	MYagis();
	MSuse();
	MCihaz();

	auto Uc = [](const TCHAR *Ad, const TCHAR *Tx, float Metr, const FLinearColor &R, EMat Fiz, float Metal = 0, float Norm = 1, float Kir = 1, float Kobud = 1) {
		const FString X = Tx;
		FNus(Ad, TEXT("M_Uc"), Fiz).T(TEXT("D"), X + TEXT("_d")).T(TEXT("N"), X + TEXT("_n")).T(TEXT("A"), X + TEXT("_a")).S(TEXT("Metr"), Metr).V(TEXT("Reng"), R).S(TEXT("MetalD"), Metal).S(TEXT("NormK"), Norm).S(TEXT("Kir"), Kir).S(TEXT("KobudK"), Kobud);
	};
	Uc(TEXT("beton"), TEXT("concrete_wall_004"), 3.0f, Srgb(.92, .92, .90), EMat::Beton);
	Uc(TEXT("beton2"), TEXT("concrete_wall_006"), 3.0f, Srgb(.80, .80, .78), EMat::Beton);
	Uc(TEXT("beton3"), TEXT("concrete_floor_02"), 2.0f, Srgb(.78, .78, .76), EMat::Beton);
	Uc(TEXT("kerpic"), TEXT("brick_wall_006"), 2.4f, FLinearColor::White, EMat::Kerpic, 0, 1.2f);
	Uc(TEXT("agac"), TEXT("old_planks_02"), 2.2f, Srgb(.95, .90, .84), EMat::Agac);
	Uc(TEXT("polad"), TEXT("green_metal_rust"), 2.0f, Srgb(.80, .86, .78), EMat::Polad, .6f, 1, .6f);
	Uc(TEXT("anbar"), TEXT("corrugated_iron_02"), 2.4f, Srgb(.86, .88, .86), EMat::Polad, .7f);
	Uc(TEXT("konteyner"), TEXT("container_side"), 2.6f, Srgb(.55, .62, .52), EMat::Polad, .3f);
	Uc(TEXT("polad2"), TEXT("container_side"), 2.6f, Srgb(.72, .30, .22), EMat::Polad, .3f);
	Uc(TEXT("qum"), TEXT("hessian_230"), .55f, Srgb(.98, .90, .74), EMat::Qum, 0, 1.4f, .5f);
	Uc(TEXT("dam"), TEXT("worn_corrugated_iron"), 2.6f, Srgb(.80, .80, .78), EMat::Polad, .6f, 1, 0);
	Uc(TEXT("doseme"), TEXT("concrete_floor_02"), 2.6f, FLinearColor::White, EMat::Beton, 0, 1, 0);
	Uc(TEXT("boya"), TEXT("green_metal_rust"), 2.6f, Srgb(.50, .56, .40), EMat::Polad, .15f, 1, .8f);
	Uc(TEXT("brezent"), TEXT("hessian_230"), 1.1f, Srgb(.40, .42, .28), EMat::Agac, 0, .9f, .4f);
	Uc(TEXT("cerceve"), TEXT("green_metal_rust"), 1.4f, Srgb(.62, .64, .62), EMat::Polad, .4f, 1, 0);
	// kənd: suvaq, çay daşı, rəngli dam, küləş
	Uc(TEXT("suvaq"), TEXT("painted_plaster_wall"), 3.0f, FLinearColor(1.18f, 1.10f, .90f), EMat::Kerpic, 0, 1);
	Uc(TEXT("suvaq2"), TEXT("painted_plaster_wall"), 2.6f, FLinearColor(.62f, .92f, .94f), EMat::Kerpic, 0, 1, .5f);
	Uc(TEXT("suvaq3"), TEXT("damaged_plaster"), 2.6f, FLinearColor(1.15f, 1.12f, 1.05f), EMat::Kerpic, 0, 1.2f, .7f);
	Uc(TEXT("tavan"), TEXT("painted_plaster_wall"), 2.8f, FLinearColor(1.28f, 1.30f, 1.26f), EMat::Kerpic, 0, .8f, 0);
	Uc(TEXT("das"), TEXT("old_stone_wall"), 2.1f, FLinearColor(1.05f, 1.05f, 1.02f), EMat::Beton, 0, 1.4f, .5f);
	Uc(TEXT("dam_q"), TEXT("worn_corrugated_iron"), 2.6f, FLinearColor(1.05f, .36f, .25f), EMat::Polad, .25f, 1, 0);
	Uc(TEXT("kules"), TEXT("hessian_230"), .9f, FLinearColor(1.5f, 1.15f, .55f), EMat::Qum, 0, 1.6f, .3f);
	FNus(TEXT("zemin2"), TEXT("M_Zemin"), EMat::Torpaq).S(TEXT("Xr"), 1).S(TEXT("Islaq"), .25f);
	FNus(TEXT("qarabag_yer"), TEXT("M_Dunya"), EMat::Torpaq);
	FNus(TEXT("qarabag_yol"), TEXT("M_Yol"), EMat::Beton);
	FNus(TEXT("dag"), TEXT("M_Dag"), EMat::Torpaq);
	FNus(TEXT("dag_p"), TEXT("M_Dag"), EMat::Torpaq).V(TEXT("Mese1"), FLinearColor(.055f, .030f, .012f)).V(TEXT("Mese2"), FLinearColor(.090f, .058f, .016f)).V(TEXT("Cemen"), FLinearColor(.085f, .072f, .034f));
	// Şuşa: payız yarpağı, dağ cığırı, əhəngdaşı qaya
	FNus(TEXT("zemin3"), TEXT("M_Zemin"), EMat::Torpaq).S(TEXT("Xr"), 1).S(TEXT("Islaq"), .35f).T(TEXT("D1"), TEXT("leaves_forest_ground_d")).T(TEXT("N1"), TEXT("leaves_forest_ground_n")).T(TEXT("D3"), TEXT("rocky_trail_d")).T(TEXT("N3"), TEXT("rocky_trail_n")).V(TEXT("Qaya"), FLinearColor(1.02f, 1.0f, .94f));
	Uc(TEXT("das_yol"), TEXT("cobblestone_floor_04"), 2.3f, FLinearColor(.80f, .78f, .74f), EMat::Beton, 0, 1.5f, 0);
	Uc(TEXT("qala_das"), TEXT("castle_wall_slates"), 2.8f, FLinearColor(.95f, .92f, .85f), EMat::Beton, 0, 1.5f, .7f);
	Uc(TEXT("ev_das"), TEXT("rustic_stone_wall"), 2.5f, FLinearColor(1.05f, 1.0f, .92f), EMat::Beton, 0, 1.4f, .7f);
	Uc(TEXT("ev_das2"), TEXT("white_sandstone_bricks_03"), 2.6f, FLinearColor(.92f, .88f, .80f), EMat::Beton, 0, 1.2f, .8f);
	Uc(TEXT("ev_das3"), TEXT("medieval_blocks_05"), 2.6f, FLinearColor(1.0f, .98f, .95f), EMat::Beton, 0, 1.4f, .7f);
	Uc(TEXT("hamar_das"), TEXT("sandstone_blocks_08"), 2.6f, FLinearColor(1.02f, .98f, .90f), EMat::Beton, 0, 1.1f, .5f);
	Uc(TEXT("qaya_d"), TEXT("marble_cliff_05"), 3.4f, FLinearColor(1.0f, .97f, .90f), EMat::Beton, 0, 1.5f, 0);
	Uc(TEXT("firuze"), TEXT("painted_plaster_wall"), 1.2f, FLinearColor(.10f, .55f, .62f), EMat::Kerpic, 0, .6f, 0, .45f);
	// öz uv-si olan səthlər
	auto Uvli = [](const TCHAR *Ad, const TCHAR *Tx, const FLinearColor &R, EMat Fiz) { const FString X = Tx; FNus(Ad, TEXT("M_Esya"), Fiz).T(TEXT("D"), X + TEXT("_d")).T(TEXT("N"), X + TEXT("_n")).T(TEXT("A"), X + TEXT("_a")).V(TEXT("Reng"), R); };
	Uvli(TEXT("kiremit"), TEXT("clay_roof_tiles_03"), FLinearColor(.72f, .66f, .62f), EMat::Kerpic);
	Uvli(TEXT("minare"), TEXT("castle_brick_07"), FLinearColor(1.0f, .88f, .74f), EMat::Kerpic);
	Uvli(TEXT("qabiq2"), TEXT("bark_brown_02"), FLinearColor(.80f, .78f, .74f), EMat::Agac);
	Uvli(TEXT("qaya0"), TEXT("qaya0"), FLinearColor(1.15f, 1.10f, 1.0f), EMat::Beton);
	Uvli(TEXT("qaya1"), TEXT("qaya1"), FLinearColor(.92f, 1.02f, 1.08f), EMat::Beton);
	Uvli(TEXT("qaya2"), TEXT("qaya2"), FLinearColor(1.25f, 1.30f, 1.30f), EMat::Beton);
	Uvli(TEXT("qaya3"), TEXT("qaya3"), FLinearColor(.98f, .98f, .95f), EMat::Beton);
	Uvli(TEXT("dasb"), TEXT("dasb"), FLinearColor(1.0f, .98f, .94f), EMat::Beton);
	Uvli(TEXT("kutuk2"), TEXT("kutuk2"), FLinearColor::White, EMat::Agac);
	Uvli(TEXT("cirpi"), TEXT("cirpi"), FLinearColor::White, EMat::Agac);
	Uvli(TEXT("kuknar_g"), TEXT("kuknar_g"), FLinearColor(.85f, .80f, .75f), EMat::Agac);
	Uc(TEXT("qabiq"), TEXT("old_planks_02"), 1.0f, Srgb(.50, .42, .36), EMat::Agac, 0, 1.6f, 0);

	auto Esya = [](const TCHAR *Ad, EMat Fiz) {
		const FString X = Ad;
		FNus(X, TEXT("M_Esya"), Fiz).T(TEXT("D"), X + TEXT("_d")).T(TEXT("N"), X + TEXT("_n")).T(TEXT("A"), X + TEXT("_a"));
	};
	for (const TCHAR *A : { TEXT("qutu_taxta"), TEXT("qutu_herbi"), TEXT("kotuk") }) Esya(A, EMat::Agac);
	for (const TCHAR *A : { TEXT("celek"), TEXT("kanistr"), TEXT("patron_qutusu") }) Esya(A, EMat::Polad);
	for (const TCHAR *A : { TEXT("beton_mane"), TEXT("das0") }) Esya(A, EMat::Beton);

	auto Yarpaq = [](const TCHAR *Ad, const TCHAR *Tx, float Hund, float Kulek, const FLinearColor &R) { FNus(Ad, TEXT("M_Yarpaq"), EMat::Agac).T(TEXT("D"), Tx).S(TEXT("Hund"), Hund).S(TEXT("Kulek"), Kulek).V(TEXT("Reng"), R).V(TEXT("Reng2"), R); };
	Yarpaq(TEXT("ot"), TEXT("ot0_d"), .5f, 3, Srgb(.88, .92, .80));
	Yarpaq(TEXT("kol"), TEXT("kol0_d"), 1.2f, 3, Srgb(.74, .78, .66));
	Yarpaq(TEXT("meyve"), TEXT("kol0_d"), 4, 7, FLinearColor(.62f, .80f, .42f));
	Yarpaq(TEXT("payiz"), TEXT("kol0_d"), 4, 7, FLinearColor(1.25f, .80f, .28f));
	Yarpaq(TEXT("qiji"), TEXT("qiji0_d"), .7f, 3, Srgb(.62, .66, .52));
	auto Yarpaq2 = [](const TCHAR *Ad, const TCHAR *Tx, float Hund, float Kulek, const FLinearColor &A, const FLinearColor &B, bool bKesik) {
		FNus X(Ad, TEXT("M_Yarpaq"), EMat::Agac);
		X.T(TEXT("D"), Tx).S(TEXT("Hund"), Hund).S(TEXT("Kulek"), Kulek).V(TEXT("Reng"), A).V(TEXT("Reng2"), B);
		if (!bKesik) X.S(TEXT("Dolu"), 1).Kesiksiz();
	};
	Yarpaq2(TEXT("kuknar_t"), TEXT("kuknar_t"), 11, 12, FLinearColor(.62f, .88f, .60f), FLinearColor(.95f, 1.10f, .66f), true);
	Yarpaq2(TEXT("kolb"), TEXT("kolb"), 2, 4, FLinearColor(.46f, .62f, .32f), FLinearColor(.72f, .72f, .38f), true);
	Yarpaq2(TEXT("kolb_p"), TEXT("kolb"), 2, 4, FLinearColor(.90f, .55f, .20f), FLinearColor(.62f, .60f, .30f), true);
	// iri yarpaqlı ağaclar: yay və payız
	Yarpaq2(TEXT("yarpaq_y"), TEXT("kol0_d"), 12, 12, FLinearColor(.46f, .78f, .26f), FLinearColor(.82f, .98f, .38f), false);
	Yarpaq2(TEXT("yarpaq_q"), TEXT("kol0_d"), 12, 12, FLinearColor(.34f, .47f, .17f), FLinearColor(.66f, .62f, .24f), false); // Qarabağ: payızın əvvəli
	Yarpaq2(TEXT("yarpaq_p"), TEXT("kol0_d"), 12, 12, FLinearColor(1.55f, .62f, .16f), FLinearColor(1.35f, 1.12f, .30f), false);

	// silah səthləri (cpp/src/silah_model.cpp cədvəli)
	struct FSeth { const TCHAR *Ad; double R, G, B; float Metal, Kobud, Dene, Asinma, Damar; double Ar, Ag, Ab; };
	for (const FSeth &Q : { FSeth{ TEXT("metal"), .235, .235, .240, .45f, .42f, .15f, .75f, 0, .62, .62, .63 }, { TEXT("metal_k"), .44, .44, .45, .85f, .34f, .1f, .5f, 0, .72, .72, .72 }, { TEXT("alum"), .212, .214, .219, .15f, .50f, .25f, .62f, 0, .60, .60, .61 },
				 { TEXT("alum_k"), .36, .36, .37, .5f, .42f, .2f, .5f, 0, .68, .68, .68 }, { TEXT("polimer"), .200, .200, .196, 0, .66f, .9f, .10f, 0, .34, .34, .33 }, { TEXT("polimer_k"), .255, .255, .25, 0, .56f, .7f, .1f, 0, .36, .36, .35 },
				 { TEXT("rezin"), .15, .15, .15, 0, .85f, .8f, 0, 0, .3, .3, .3 }, { TEXT("tan"), .55, .475, .37, .05f, .60f, .6f, .28f, 0, .64, .60, .53 }, { TEXT("tan_k"), .62, .55, .44, .1f, .52f, .4f, .3f, 0, .66, .62, .56 }, { TEXT("taxta"), .46, .245, .125, 0, .38f, .1f, .30f, 1, .60, .40, .24 },
				 { TEXT("taxta_k"), .52, .32, .18, 0, .38f, .1f, .3f, 1, .62, .44, .28 }, { TEXT("lam"), .36, .17, .10, 0, .40f, .2f, .2f, .5f, .55, .32, .2 }, { TEXT("lam_k"), .42, .22, .14, 0, .40f, .2f, .2f, .5f, .58, .36, .24 }, { TEXT("yasil"), .30, .32, .23, 0, .64f, .8f, .2f, 0, .5, .52, .4 }, { TEXT("yasil_k"), .36, .38, .28, 0, .58f, .6f, .25f, 0, .52, .54, .44 },
				 { TEXT("nikel"), .60, .59, .57, .9f, .34f, .05f, .05f, 0, .74, .74, .73 }, { TEXT("nikel_k"), .70, .69, .67, .95f, .28f, .05f, .05f, 0, .8, .8, .79 }, { TEXT("qirmizi"), .58, .13, .11, 0, .45f, .2f, .1f, 0, .7, .3, .28 }, { TEXT("boz"), .38, .38, .37, .2f, .55f, .4f, .4f, 0, .6, .6, .6 }, { TEXT("boz_k"), .48, .48, .47, .5f, .48f, .3f, .4f, 0, .68, .68, .67 },
				 { TEXT("mis"), .72, .52, .24, .95f, .30f, .1f, .1f, 0, .80, .62, .34 }, { TEXT("ucluq"), .62, .36, .22, .95f, .32f, .1f, .1f, 0, .75, .48, .32 }, { TEXT("parlaq"), .75, .75, .76, .95f, .18f, 0, 0, 0, .8, .8, .8 } })
		FNus(FString(TEXT("S_")) + Q.Ad, TEXT("M_Silah"), EMat::Polad).V(TEXT("Reng"), Srgb(Q.R, Q.G, Q.B)).V(TEXT("Alt"), Srgb(Q.Ar, Q.Ag, Q.Ab)).S(TEXT("MetalD"), Q.Metal).S(TEXT("Kobud"), Q.Kobud).S(TEXT("Dene"), Q.Dene).S(TEXT("Asinma"), Q.Asinma).S(TEXT("Damar"), Q.Damar).S(TEXT("Kenar"), FString(Q.Ad).EndsWith(TEXT("_k")) ? 1.f : 0.f);
	// foto-taramadan gələn silahlar
	for (const TCHAR *A : { TEXT("service_pistol"), TEXT("bolt_action_rifle_7_62"), TEXT("bolt_action_rifle_7_62_accesories") }) {
		const FString X = FString(TEXT("s_")) + A;
		FNus(FString(TEXT("S_")) + A, TEXT("M_Esya"), EMat::Polad).T(TEXT("D"), X + TEXT("_d")).T(TEXT("N"), X + TEXT("_n")).T(TEXT("A"), X + TEXT("_a"));
	}
	FNus(TEXT("S_bolt_action_rifle_7_62_accesories_glass"), TEXT("M_Suse"), EMat::Suse).S(TEXT("Sef"), .10f).S(TEXT("Kobud"), .08f);
	struct FFx { const TCHAR *Ad; float Yaxin, Yanir; };
	for (const FFx &X : { FFx{ TEXT("partlayis"), 150, 0 }, { TEXT("torpaq"), 150, 0 }, { TEXT("bulud"), 90, 0 }, { TEXT("yanma"), 90, 1 } })
		FNus(FString(TEXT("fx_")) + X.Ad, TEXT("M_Fx"), EMat::Suse).T(TEXT("Ta"), FString(TEXT("fx_")) + X.Ad + TEXT("_a")).T(TEXT("Tb"), FString(TEXT("fx_")) + X.Ad + TEXT("_b")).S(TEXT("Yaxin"), X.Yaxin).S(TEXT("Yanir"), X.Yanir);
	auto Tx = [](const TCHAR *Ad, const FLinearColor &R, float Kamu, float Kobud, float Metal = 0, float Toz = .8f, float Asinma = 1, bool bIki = false) {
		FNus X(FString(TEXT("tx_")) + Ad, TEXT("M_Zireh"), EMat::Polad);
		X.I->BasePropertyOverrides.bOverride_TwoSided = bIki;
		X.I->BasePropertyOverrides.TwoSided = bIki;
		X.V(TEXT("Reng"), R).S(TEXT("Kamu"), Kamu).S(TEXT("Kobud"), Kobud).S(TEXT("MetalD"), Metal).S(TEXT("Toz"), Toz).S(TEXT("Asinma"), Asinma);
	};
	Tx(TEXT("zireh"), FLinearColor(.095f, .105f, .055f), 1, .72f);
	Tx(TEXT("hava_boya"), FLinearColor(.105f, .125f, .075f), 1, .62f, 0, .15f, .3f);
	Tx(TEXT("hava_alt"), FLinearColor(.28f, .36f, .42f), 0, .60f, 0, .1f, .2f);
	Tx(TEXT("pua"), FLinearColor(.50f, .52f, .54f), 0, .50f, 0, .05f, .1f);
	Tx(TEXT("metal"), FLinearColor(.040f, .040f, .042f), 0, .48f, .6f, .6f);
	Tx(TEXT("teker"), FLinearColor(.022f, .022f, .023f), 0, .90f, 0, 1.1f, 0);
	Tx(TEXT("suse"), FLinearColor(.012f, .018f, .022f), 0, .06f, .1f, .25f, 0);
	Tx(TEXT("fara"), FLinearColor(.62f, .62f, .58f), 0, .15f, .1f, .5f, 0);
	Tx(TEXT("perv"), FLinearColor(.035f, .036f, .038f), 0, .55f, 0, .1f, .2f);
	Tx(TEXT("bomba"), FLinearColor(.085f, .105f, .062f), 0, .55f, 0, .2f, .5f);
	Tx(TEXT("brezent"), FLinearColor(.13f, .14f, .09f), 0, .9f);
	Tx(TEXT("qirmizi_u"), FLinearColor(.35f, .03f, .02f), 0, .5f);
	Tx(TEXT("ip"), FLinearColor(.25f, .25f, .22f), 0, .8f, 0, 0, 0);
	Tx(TEXT("parca"), FLinearColor(.16f, .19f, .11f), 0, .85f, 0, 0, 0, true);
	FNus(TEXT("suse"), TEXT("M_Suse"), EMat::Suse);
	FNus(TEXT("S_suse"), TEXT("M_Suse"), EMat::Suse).S(TEXT("Sef"), .10f).S(TEXT("Kobud"), .08f);

	// əsgərin hissələri
	for (const TCHAR *M : { TEXT("m01"), TEXT("m03"), TEXT("m04") })
		for (const TCHAR *H : { TEXT("body"), TEXT("head"), TEXT("helmet"), TEXT("equipment") }) {
			const FString X = FString(M) + TEXT("_") + H;
			FNus(X, FString(H) == TEXT("head") ? TEXT("M_Deri") : TEXT("M_Esger"), EMat::Et).T(TEXT("D"), X + TEXT("_e")).T(TEXT("N"), X + TEXT("_n")).T(TEXT("A"), X + TEXT("_r"));
		}
	FNus(TEXT("m01_body_dost"), TEXT("M_Esger"), EMat::Et).T(TEXT("D"), TEXT("m01_body_d")).T(TEXT("N"), TEXT("m01_body_n")).T(TEXT("A"), TEXT("m01_body_r"));

	auto Sade = [](const TCHAR *Ad, const FLinearColor &R, float Kobud, EMat Fiz, float Metal = 0, float Isiq = 0) { FNus(Ad, TEXT("M_Sade"), Fiz).V(TEXT("Reng"), R).S(TEXT("Kobud"), Kobud).S(TEXT("MetalD"), Metal).S(TEXT("Isiq"), Isiq); };
	Sade(TEXT("S_direk"), FLinearColor(.62f, .63f, .64f), .35f, EMat::Polad, .6f);
	Sade(TEXT("qara"), Srgb(.16, .16, .165), .65f, EMat::Polad);
	Sade(TEXT("teker"), Srgb(.105, .105, .105), .95f, EMat::Agac);
	Sade(TEXT("sasi"), Srgb(.15, .15, .15), .7f, EMat::Polad, .3f);
	Sade(TEXT("fara"), Srgb(.8, .8, .78), .1f, EMat::Suse, .2f);
	Sade(TEXT("lampa"), FLinearColor(1, .72f, .42f), .3f, EMat::Suse, 0, 60);
	Sade(TEXT("lampa_sonuk"), Srgb(.4, .38, .34), .3f, EMat::Suse);
	Sade(TEXT("gosterici"), FLinearColor(1, .10f, .04f), .4f, EMat::Suse, 0, 25);
	Sade(TEXT("qumbara_q"), Srgb(.24, .27, .17), .55f, EMat::Polad, .2f);
	Sade(TEXT("tustu_q"), Srgb(.40, .42, .38), .5f, EMat::Polad, .3f);
	Sade(TEXT("yanmis"), Srgb(.075, .065, .06), .92f, EMat::Polad, .2f);
	Sade(TEXT("sened_q"), Srgb(.30, .20, .12), .6f, EMat::Agac);
	Sade(TEXT("yuk_q"), Srgb(.42, .40, .27), .7f, EMat::Agac);
	for (const TCHAR *A : { TEXT("agac"), TEXT("beton"), TEXT("kerpic"), TEXT("metal"), TEXT("torpaq") })
		FNus(FString(TEXT("iz_")) + A, TEXT("M_Iz"), EMat::Beton).T(TEXT("D"), FString(TEXT("iz_")) + A).T(TEXT("N"), FString(TEXT("iz_")) + A + TEXT("_n"));
	FNus(TEXT("iz_qan"), TEXT("M_Iz"), EMat::Beton).T(TEXT("D"), TEXT("qan_iz")).S(TEXT("Kobud"), .25f);
	FNus(TEXT("izli"), TEXT("M_Isiqli"), EMat::Suse).V(TEXT("Reng"), FLinearColor(1, .5f, .15f)).S(TEXT("Isiq"), 30);
	FNus(TEXT("lazer"), TEXT("M_Lazer"), EMat::Suse).V(TEXT("Reng"), FLinearColor(1, .030f, .018f)).S(TEXT("Isiq"), 1);
	FNus(TEXT("lazer_iq"), TEXT("M_Lazer"), EMat::Suse).V(TEXT("Reng"), FLinearColor(1, 1, 1)).S(TEXT("Isiq"), 1);
	Sade(TEXT("isiq_r"), FLinearColor(1, .86f, .62f), .4f, EMat::Suse, 0, 900);
	FNus(TEXT("per"), TEXT("M_Suse"), EMat::Suse).V(TEXT("Reng"), FLinearColor(.012f, .012f, .013f)).S(TEXT("Sef"), .16f).S(TEXT("Kobud"), .6f);
}
} // namespace Hazirliq
