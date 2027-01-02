#pragma once
#include "Async/Future.h"
#include "Emeliyyat.h"
#include "GameFramework/Actor.h"
#include "Qosun.generated.h"

class AOyuncu;
class AEsger;
class ATexnika;
class AHava;
class ABolme;

/// Döyüş rəhbəri: plandakı qüvvələri vaxtında meydana çıxarır, düşmənin texnikasını və əks-hücumunu idarə edir
UCLASS()
class TAKTIKI_API AQosun : public AActor {
	GENERATED_BODY()
public:
	AQosun();
	static AQosun *Al(const UObject *W);
	void Qur(const FEmr &E);                 ///< oyunçu və dəstə yerləşəndən sonra
	void Dalga(int32 No, int32 Say);         ///< əks-hücumun texnikası
	virtual void Tick(float Dt) override;
	const FEmr &Emr() const { return E; }
	FVector2D Yerli(const FVector2D &Q) const { return Q - E.Mk; }
	bool DesantGozlenir() const;             ///< oyunçu hələ helikopterdədir

	// döyüş zamanı çağırılan dəstək
	enum EDestek : uint8 { D_TOPCU, D_SU25, D_PUA, D_MI24, D_RSZO, D_MINA, D_TOS, D_SAY };
	int32 Qalan[D_SAY] = {};
	int32 Secilen = 0;
	static const TCHAR *DestekAd(int32 I);
	bool DestekVar() const;
	int32 Say(int32 I) const;                ///< dəstəkdən neçə dəfə qalıb
	void Novbeti();                          ///< növbəti mövcud dəstəyi seç
	bool Cagir(AOyuncu *O, const FVector &P); ///< sm
	static double DestekR(int32 I);          ///< dəstəyin öz adamlarımız üçün təhlükəli radiusu (m)
	static double DestekMin(int32 I);        ///< bundan yaxına atəş açılmır (m)

	UPROPERTY() TObjectPtr<class AArtilleriya> Art; ///< hər iki tərəfin artilleriyası
	UPROPERTY() TObjectPtr<ABolme> Bolme;    ///< oyunçunun başqa bölmədə döyüşməsi
	UPROPERTY() TArray<TObjectPtr<ATexnika>> Texnika;
	UPROPERTY() TObjectPtr<AHava> Desant;
	UPROPERTY() TObjectPtr<AHava> Pua;

private:
	FEmr E;
	double T = 0, TopT = 30, YenT = 0, PuaT = -1;
	FVector2D PuaP = FVector2D::ZeroVector;
	struct FManqa { TArray<TWeakObjectPtr<AEsger>> L; TArray<FVector2D> Yol; int32 Yi = 0; bool bGedir = false; };
	TMap<int32, FManqa> Manqa;                    ///< plandakı sıra -> manqa
	TMap<int32, TWeakObjectPtr<ATexnika>> Maslar; ///< plandakı sıra -> maşın
	TFuture<TArray<FVector2D>> DalgaYol[2];
	TArray<uint8> Cixib;
	struct FGozlenen { int32 I; double T; bool bDedi = false; };
	TArray<FGozlenen> Saxlanan;  ///< öz adamlarımız zonada olduğuna görə saxlanan plan zərbələri
	void Cixar(int32 I);
	FVector2D Uzaq(double Sap, double M) const; ///< bizim tərəfdən
};
