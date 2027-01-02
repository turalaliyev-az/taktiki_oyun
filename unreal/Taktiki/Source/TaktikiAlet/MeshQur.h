#pragma once
#include "Umumi.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"

class UStaticMesh;
class UMaterialInterface;

/// Kodla mesh qurur və statik mesh faylı kimi yazır. Nöqtələr santimetrdədir.
class FMeshQur {
public:
	FMeshQur();
	/// N: tərəflərin normalı. Üçbucağın istiqaməti normala görə özü düzəldilir.
	void Ucbucaq(const FVector (&P)[3], const FVector (&N)[3], const FVector2D (&UV)[3], FName Mat, const FVector4f &Reng = FVector4f(1, 1, 1, 1)) { UcbucaqR(P, N, UV, Mat, { Reng, Reng, Reng }); }
	void UcbucaqR(const FVector (&P)[3], const FVector (&N)[3], const FVector2D (&UV)[3], FName Mat, const FVector4f (&Reng)[3], const FVector4f *Ek = nullptr); ///< hər təpənin öz rəngi. Ek: ikinci və üçüncü uv (çarx və tırtılın hərəkəti)
	void Dord(const FVector (&P)[4], const FVector &N, FName Mat);
	/// Kənarları yonulmuş qutu. Faska < 0: ölçüyə görə seçilir
	void Qutu(const FVector &Merkez, const FVector &Olcu, FName Mat, double Faska = -1, const FQuat &Don = FQuat::Identity);
	/// İki nöqtə arasında tir (kvadrat kəsik)
	void Tir(const FVector &A, const FVector &B, double Q, FName Mat);
	/// Silindr/konus. R0: aşağı, R1: yuxarı radius
	void Silindr(const FVector &A, const FVector &B, double R0, double R1, int32 Teref, FName Mat, double UvMetr = 1.0);
	/// Yumşaq qum kisəsi
	void Kise(const FVector &Merkez, const FVector &Olcu, double Yaw, FName Mat);
	/// Başqa qurucunun üçbucaqlarını yerdəyişmə ilə əlavə et
	void Elave(const FMeshQur &B, const FTransform &T);
	/// Dağıntı üçün: qurulan hissələrin siyahısı (qutular və ayrıca üçbucaqlar). bQeyd açıq olanda yığılır
	struct FKub { FVector C, O; FName Mat; double F; FQuat Don; };
	struct FUc { FVector P[3], N[3]; FVector2D U[3]; FName Mat; FVector4f R[3]; };
	TArray<FKub> Kublar;
	TArray<FUc> Ucler;
	static inline bool bQeyd = false;
	bool Bos() const { return D.Triangles().Num() == 0; }
	int32 Say() const { return D.Triangles().Num(); }
	/// Gövdənin oxu: hər Ad sm-də mərkəz və radius (W). Olsun: hansı materiallar gövdədir
	TArray<FVector4> Ox(double Ad, double Hund, TFunctionRef<bool(FName)> Olsun) const;

	struct FSecim {
		bool bNanite = true, bToqqusma = true;
		bool bNazik = false; ///< nazik yarpaqlar: Nanite uzaqda sadələşdirəndə ümumi sahəni qoruyur
		TFunction<void(class UBodySetup *)> Forma; ///< verilibsə: sadə toqquşma forması (mesh üçbucaqları əvəzinə)
	};
	UStaticMesh *Yaz(const FString &Paket, TFunctionRef<UMaterialInterface *(FName)> Material, const FSecim &S);
	UStaticMesh *Yaz(const FString &Paket, TFunctionRef<UMaterialInterface *(FName)> Material) { return Yaz(Paket, Material, FSecim()); }

private:
	FMeshDescription D;
	FStaticMeshAttributes A;
	bool bEk = false;
	int32 Ic = 0; ///< qutunun öz üçbucaqları ayrıca yazılmasın
	TMap<FName, FPolygonGroupID> Qrup;
	TMap<FIntVector, FVertexID> Tepe;
	FVertexID TepeAl(const FVector &P);
};

/// GLB faylının oxunması: mesh-lər, düyün yerləri. Unreal fəzasına (x, z, y)·100 ilə keçir.
class FGlb {
public:
	struct FDuyun { FString Ad; int32 Mesh = -1; FVector Yer = FVector::ZeroVector; FQuat4d Don = FQuat4d::Identity; }; ///< Don: glTF fəzasında
	TArray<FDuyun> Duyunler;
	bool Oxu(const FString &Fayl);
	/// Mesh-i qurucuya əlavə edir. bYer: düyünün yerini tətbiq et
	void Elave(FMeshQur &Q, const FDuyun &N, bool bYer, double Miqyas = 1.0) const;

private:
	TSharedPtr<class FJsonObject> J;
	TArray<uint8> Bin;
	TArray<double> Ededler(int32 Accessor, int32 &Komponent) const;
};
