#pragma once
#include "GameFramework/Actor.h"
#include "Sinaq.generated.h"

class ATaktikiOyun;

/// Avtomatik sınaq: `-Sinaq=foto` nöqtələrdən şəkil və sürət ölçüsü, `-Sinaq=doyus` süni oyunçu ilə döyüş.
UCLASS()
class TAKTIKI_API ASinaq : public AActor {
	GENERATED_BODY()
public:
	ASinaq();
	void Basla(const FString &Nov, ATaktikiOyun *G);
	virtual void Tick(float Dt) override;

private:
	struct FNokte { const TCHAR *Ad; double X, Y, Z, Yaw, Pitch; bool bGece, bCihaz, bLazer, bNisan; double Muddet; };
	FString Nov, Qovluq;
	ATaktikiOyun *G = nullptr;
	int32 No = -1;
	double T = 0, Cem = 0, En = 0, Muddet = 70, AtesT = 0;
	int32 Kadr = 0;
	bool bSekil = false;
	TArray<double> Vaxtlar;
	void Foto(float Dt);
	void Gez(float Dt);   ///< cari xəritənin nöqtələri
	void Plan();
	void Dunya(float Dt); ///< DunyaSinaq.cpp: Qarabağın müxtəlif yerlərindən şəkil və sürət
	void Yol();          ///< hava şəkli
	bool bHesab = false;
	void Hesab();     ///< QosunSinaq.cpp: bütün əməliyyatların simulyasiyası, cədvəl
	void PlanOtagi(); ///< QosunSinaq.cpp: xəritə, planlama, simulyasiya, əsl siçanla sürükləmə, döyüşə keçid
	void SizmaYoxla(float Dt); ///< SizmaSinaq.cpp: kəşfiyyat dəstəsinin sızması, əvvəldən axıra
	void Bolmeler(float Dt); ///< BolmeSinaq.cpp: dairəvi xəritə, zərbə xəbərdarlığı, artilleriya və pilot
	void Meydan(float Dt); ///< QosunSinaq.cpp: texnika, aviasiya, desant: şəkil
	void Menyu();         ///< menyu səhifələrinin şəkli
	void Vitrin();        ///< hər silah modelinin yandan şəkli
	UPROPERTY() TArray<TObjectPtr<AActor>> Vt;
	TArray<FString> VtAd;
	bool bOlmez = false;
	double YukT = -1;
	double TixT = 0, IlT = 0, NisT = 0, KecT = 0, DestekT = 0;
	bool bTutS = false;
	int32 SonD = 0;
	static inline int32 Seans = 0; ///< proqram açılandan neçənci oyundur
	bool bKecdi = false;
	double NtT = 0; ///< nəticədən sonra keçən vaxt (oyun dayansa da gedir)
	void Olum(float Dt);
	void Giris();
	void Hereketler(float Dt); ///< yerimə, qaçış, sürüşmə, maneədən aşma, pilləkən, düşmə: əsl düymələrlə, göydəki sınaq meydançasında
	void DronAtesi(); ///< düşmənlər başlarının üstündəki dronu eşidib vururmu: -Hund= metr
	void Cihazlar(float Dt); ///< istilik kamerası, lazer, dron, xəritə, topçu, işıq raketi: əsl düymələrlə
	void Derinlikler(float Dt); ///< DerinlikSinaq.cpp: görünən səthlə güllənin dayandığı yer eynidirmi
	void Nisanlar(float Dt); ///< NisanSinaq.cpp: hər silahla 50-1000 m: xaç hara baxır, güllə hara düşür
	void Axin(float Dt); ///< əsl istifadəçi kimi: menyuda siçanla düymə basır, yeriyir, fasilə edir, menyuya qayıdır
	void Silahlar(float Dt); ///< hər silahın şəkli, partlayış, tüstü, yanğın
	void Zerbeler(float Dt); ///< oyunçuya əsl güllə dəyir, sonra əsl düymələrlə yerimə, atəş, sarğı, qaçış yoxlanır
	void Ozum(float Dt);     ///< Manken.cpp: öz gözündən hərəkət: aşağı baxış, başlama, dayanma, qaçış
	void Yerisler(float Dt); ///< Manken.cpp: yeriş, qaçış, yana, geri, dönmə: seriya şəkil və ayaq sürüşməsi
	int32 Pis = 0;
	double OnYaw = 0;
	FVector OnYer = FVector::ZeroVector;
	TWeakObjectPtr<class AEsger> Hd;
	void Doyus(float Dt);
	void Sekil(const FString &Ad);
	void Hesabat(const TCHAR *Ad);
	void Bitir();
};
