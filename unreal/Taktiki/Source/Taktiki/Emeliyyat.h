#pragma once
#include "Qarabag.h"
#include "Ssenari.h"

/// Qarabağın istənilən yerində əməliyyat: düşmənin yerləşməsi, qüvvələrimiz, planın simulyasiyası.
/// Yerlər Qarabağ koordinatındadır (m), bucaqlar Unreal dərəcəsidir (0 şərq, 90 cənub).
enum class EQuvve : uint8 { DESTE, MANQA, TANK, PDM, MI24, SU25, PUA, TOPCU, RSZO, SAY };
enum class EDaxil : uint8 { PIYADA, HELI, PARASUT };
enum class EDusmen : uint8 { PIYADA, PULEMYOT, RPG, SNAYPER, TANK, PDM, TOP, OSA, RSZO, SAY };
/// Oyunçunun döyüşdüyü bölmə
enum class ERol : uint8 { KOMANDIR, TOPCU, RSZO, MI24, SU25, PUA, SAY };

struct FQuvveT { const TCHAR *Ad, *Qisa, *Izah; int32 Qiymet, Maks; bool bHava; double Suret; };
TAKTIKI_API const FQuvveT &QuvveT(EQuvve Q);
struct FRolT { const TCHAR *Ad, *Izah; };
TAKTIKI_API const FRolT &RolT(ERol R);
struct FDusmenT2 { const TCHAR *Ad, *Qisa; bool bArxa = false; /* arxa mövqedədir: məntəqənin müdafiəsinə sayılmır */ };
TAKTIKI_API const FDusmenT2 &DusmenT2(EDusmen D);

struct FQuvve {
	EQuvve Nov = EQuvve::DESTE;
	EDaxil Daxil = EDaxil::PIYADA;
	TArray<FVector2D> Noqte; ///< komandirin qoyduğu nöqtələr: birincisi başlanğıc, sonuncusu hədəf. Aviasiya və topçuda yalnız hədəf
	TArray<FVector2D> Yol;   ///< yerdən getmək üçün hesablanan yol
	double T0 = 0;           ///< başlama vaxtı (s)
	double Uzunluq() const { double M = 0; for (int32 I = 1; I < Yol.Num(); I++) M += FVector2D::Distance(Yol[I - 1], Yol[I]); return M; }
};
struct FDusmenQ {
	EDusmen Nov = EDusmen::PIYADA;
	FVector2D P = FVector2D::ZeroVector;
	double Yaw = 0;
	int32 Say = 1;
	TArray<FVector2D> Marsrut;
	bool bBelli = true; ///< kəşfiyyat görüb
};
struct FEmr {
	int32 No = -1;         ///< kataloqdakı yeri, -1: xəritədə seçilən nöqtə
	FString Ad, Yer, Tesvir;
	FVector2D H = FVector2D::ZeroVector; ///< ələ keçiriləcək yer
	double R = 55;
	EGun Gun = EGun::Gunduz;
	int32 Guc = 1;         ///< düşmənin gücü 0..2
	double Yon = 0;        ///< hücumun gəldiyi tərəf (hədəfdən başlanğıca, dərəcə)
	FVector2D Mk = FVector2D::ZeroVector; ///< döyüş sahəsinin mərkəzi
	TArray<FQuvve> Biz;
	TArray<FDusmenQ> Dus;
	bool bHazir = false;
	TArray<FVector2D> Mov; ///< artilleriyanın mövqeləri: hər sistem üçün əsas və ehtiyat (döyüş başlayanda hesablanır)
	ERol Rol = ERol::KOMANDIR; ///< döyüşə hansı bölmədə başlayır
	// kəşfiyyat dəstəsinin sızması
	bool bSizma = false;
	FVector2D Mus = FVector2D::ZeroVector; ///< müşahidə nöqtəsi
	FVector2D Cix = FVector2D::ZeroVector; ///< helikopterin götürəcəyi yer
	FVector2D Qrg = FVector2D::ZeroVector; ///< düşmənin qərargah maşını: sənədlər buradadır
	int32 Xal() const { return Guc > 1 ? 27 : 20; } ///< qüvvələr üçün büdcə: güclü düşmənə qarşı artıq verilir
	int32 Xerc() const;
	int32 Say(EQuvve Q) const;
	FQuvve *Deste();
	const FQuvve *Deste() const { return const_cast<FEmr *>(this)->Deste(); }
};

namespace Emeliyyat {
inline constexpr double SAHE = 560; ///< piyadanın döyüş sahəsinin yarım tərəfi (m)
struct FYer { const TCHAR *Ad, *Yer; double Dx, Dz; const TCHAR *Tesvir; EGun Gun; int32 Guc; };
TAKTIKI_API const TArray<FYer> &Kataloq();
TAKTIKI_API FEmr Yeni(int32 No, bool bSizma = false);                   ///< kataloqdan, düşmən və hazır plan ilə
TAKTIKI_API FEmr Yeni(const FVector2D &H, EGun Gun, int32 Guc, bool bSizma = false); ///< xəritədə seçilən nöqtə
TAKTIKI_API void SizmaQur(FEmr &E);                                     ///< kəşfiyyat əməliyyatı: qarnizon, qurğular, müşahidə və çıxış nöqtələri
TAKTIKI_API double SizmaRisk(const FEmr &E, double *Aciq = nullptr);    ///< plandakı yolla gedəndə aşkarlanma ehtimalı; Aciq: görünən yol (m)
TAKTIKI_API void Kesfiyyat(FEmr &E);                                    ///< düşmənin yerləşməsi və hücum tərəfi
TAKTIKI_API void HazirPlan(FEmr &E);                                    ///< qərargahın təklif etdiyi plan
/// Yerdən yol: relyef, meşə, çay, bina; piyada düşmənin gördüyü yerdən qaçır. Alınmasa boşdur
TAKTIKI_API TArray<FVector2D> YolTap(const FEmr &E, const FVector2D &A, const FVector2D &B, bool bMasin);
TAKTIKI_API void YolYenile(const FEmr &E, FQuvve &Q);
/// Helikopter bu yerə enə bilər. Niye: səbəb
TAKTIKI_API bool EnisOlar(const FVector2D &P, FString *Niye = nullptr);
TAKTIKI_API FVector2D EnisYeri(const FVector2D &P, double R);           ///< yaxındakı ən yaxşı meydança
TAKTIKI_API FVector2D BatareyaYeri(const FEmr &E, bool bRszo);          ///< arxada, düşmənin görmədiyi düz yer: haubitsalar və ya reaktiv qurğular
/// Mövqe axtarışı: Mk-dan R0..R1 m aralı, Yn istiqamətindən Yay dərəcə kənara qədər, Silah qurğuluq düz yer
TAKTIKI_API FVector2D MovqeTap(const FEmr &E, const FVector2D &Mk, double R0, double R1, double Yn, int32 Silah, int32 Toxum, double Yay = 180, const TArray<FVector2D> &Tut = {});
TAKTIKI_API void Movqeler(FEmr &E);
TAKTIKI_API FString Yoxla(const FEmr &E, const FQuvve &Q);              ///< plandakı səhv (boş: düzgündür)
TAKTIKI_API bool Gorunur(const FVector2D &A, double Ha, const FVector2D &B, double Hb); ///< relyef və meşə
TAKTIKI_API const FSsenari *Ssenari(const FEmr &E);                     ///< oyunun ssenarisi (ümumi nömrə 50)

// ---------- simulyasiya ----------
struct FKadr { TArray<FVector2f> P; TArray<float> Guc; };               ///< hər elementin yeri və qalan gücü 0..1 (əvvəl biz, sonra düşmən)
struct FHadise { float T; uint8 Nov; FVector2f A, B; FString S; };      ///< Nov: 0 atəş, 1 partlayış, 2 raket, 3 xəbər
struct FNetice {
	double Ehtimal = 0, Itki = 0, ItkiTex = 0, Vaxt = 0; ///< uğur ehtimalı 0..1, orta şəxsi heyət itkisi, texnika itkisi, müddət (s)
	double DusmenItki = 0;
	TArray<double> BizItki, DusTehluke; ///< hər qüvvənin itki payı; hər düşmənin vurduğu zərərin payı
	TArray<FString> Rey;                ///< qərargahın qeydləri
	TArray<FKadr> Kadr;                 ///< nümunə gediş: KADR saniyədən bir
	TArray<FHadise> Hadise;
	int32 Sinaq = 0;
	static constexpr double KADR = 2;
};
TAKTIKI_API FNetice Simulyasiya(const FEmr &E, int32 Say = 240);
}
