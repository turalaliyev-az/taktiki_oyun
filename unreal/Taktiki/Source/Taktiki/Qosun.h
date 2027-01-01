#pragma once
#include "Async/Future.h"
#include "Emeliyyat.h"
#include "GameFramework/Actor.h"
#include "Qosun.generated.h"

class AOyuncu;
class AEsger;
class ATexnika;
class AHava;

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
	enum EDestek : uint8 { D_TOPCU, D_SU25, D_PUA, D_MI24, D_SAY };
	int32 Qalan[D_SAY] = {};
	int32 Secilen = 0;
	static const TCHAR *DestekAd(int32 I);
	bool DestekVar() const;
	int32 Say(int32 I) const;                ///< dəstəkdən neçə dəfə qalıb
	void Novbeti();                          ///< növbəti mövcud dəstəyi seç
	bool Cagir(AOyuncu *O, const FVector &P); ///< sm
	UPROPERTY() TArray<TObjectPtr<ATexnika>> Texnika;
	UPROPERTY() TObjectPtr<AHava> Desant;
	UPROPERTY() TObjectPtr<AHava> Pua;

private:
	FEmr E;
	double T = 0, TopT = 30, YenT = 0, PuaT = -1;
	FVector2D PuaP = FVector2D::ZeroVector;
	bool bTopXeber = false;
	struct FManqa { TArray<TWeakObjectPtr<AEsger>> L; TArray<FVector2D> Yol; int32 Yi = 0; bool bGedir = false; };
	TMap<int32, FManqa> Manqa;                    ///< plandakı sıra -> manqa
	TMap<int32, TWeakObjectPtr<ATexnika>> Maslar; ///< plandakı sıra -> maşın
	TFuture<TArray<FVector2D>> DalgaYol[2];
	TArray<uint8> Cixib;
	struct FBomba { FVector P; double T; bool bFit; double Tnt, Polad; };
	TArray<FBomba> Bombalar;
	void Cixar(int32 I);
	void TopAt(const FVector2D &P, int32 Say, double Yay, double T0, double Tnt, double Polad); ///< yerli m
	FVector2D Uzaq(double Sap, double M) const; ///< bizim tərəfdən
};
