#pragma once
#include "SilahQur.h"
/// Silah modellərinin ortaq hissələri (mm)
namespace Sq {
using P2 = FVector2D;
using P3 = FVector3d;
using L2 = TArray<P2>;
using Hs = FSilahHisse;
inline const TCHAR *METAL = TEXT("metal"), *ALUM = TEXT("alum"), *POL = TEXT("polimer"), *TAN_ = TEXT("tan"), *TAXTA = TEXT("taxta"), *LAM = TEXT("lam"), *PARLAQ = TEXT("parlaq"), *REZ = TEXT("rezin"), *SUSE = TEXT("suse"), *MIS = TEXT("mis"), *UCLUQ = TEXT("ucluq"), *YASIL = TEXT("yasil"), *NIKEL = TEXT("nikel"), *QIRMIZI = TEXT("qirmizi"), *BOZ = TEXT("boz");

L2 Miq(L2 P, double K);
/// z: reyin oturacağı, y0..y1
void Pika(Hs &H, double Z, double Y0, double Y1, const TCHAR *M = ALUM, double X = 0);
/// Yan/alt rey: Bucaq 90 sağ, 180 alt, 270 sol; R: lülə oxundan məsafə, Oz: oxun z-i
void PikaYan(Hs &H, double Bucaq, double R, double Y0, double Y1, const TCHAR *M = ALUM, double Oz = 0);
void Pin(Hs &H, double En, double Y, double Z, double R = 3, const TCHAR *M = METAL); ///< yandan görünən mil
void Patron(Hs &H, const P3 &P, double L, double D, double B, const TCHAR *M = UCLUQ, double Egim = 0);
void Durbin(Hs &H, double Y, double Z, double L, double R, double Ro, double Re, const TCHAR *M = METAL);
void Halqa(Hs &H, double Y, double Z, double R, double Zr, const TCHAR *M = ALUM);
void Kolimator(Hs &H, double Y, double Z, double Zr);
void Holo(Hs &H, double Y, double Z, double Zr); ///< açıq pəncərəli nişangah
/// Lülə: pilləli, ağzı oyuq
void Lule(Hs &H, const L2 &Pr, double Ic, const TCHAR *M = METAL, double Z = 0, int32 Seg = 32);
void Alovsonduren(Hs &H, double Y, double R = 10.8, double L = 44, int32 Yariq = 5);
void Tutacaq(Hs &H, double Y, double Z, const TCHAR *M = POL, double En = 28, double Hund = 92, double Egim = 26, bool bBarmaq = false);
void Qoruyucu(Hs &H, double Y0, double Y1, double Z0, double Z1, double En = 11, const TCHAR *M = METAL); ///< tətik halqası
void Tetik(FSilahModel &S, double Y, double Z, const TCHAR *M = METAL);
void Ikiayaq(Hs &H, double Y, double Z, double L, bool bQatli, const TCHAR *M = METAL);
/// Əyri daraq: Yr radius (0: düz), En qalınlıq, W dərinlik
void Daraq(FSilahModel &S, double Y, double Z, double W, double H, double En, double Egim, double Ayri, const TCHAR *M, int32 Qabirga = 2, const TCHAR *Dib = nullptr);
void ArxaNisan(Hs &H, double Y, double Z0, double Zn, double En = 12, const TCHAR *M = METAL, double Yarq = 3.2); ///< yarıqlı
void OnNisan(Hs &H, double Y, double Z0, double Zn, double Qn = 16, const TCHAR *M = METAL);   ///< mil və yan qulaqlar
} // namespace Sq

void SilahlarAr(), SilahlarAk(), SilahlarHk(), SilahlarTufeng(), SilahlarPp(), SilahlarPulemyot(), SilahlarSnayper(), SilahlarOv(), SilahlarTapanca(), SilahlarAgir();
