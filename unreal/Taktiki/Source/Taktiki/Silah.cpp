#include "Silah.h"

namespace Silahlar {
namespace {
/// Modeli kodla qurulan silahlar (TaktikiAlet/Silahlar*.cpp). Kütlə, tempo, lülə sürəti həqiqi nümunələrə uyğundur.
void Elaveler(TArray<FSilah> &L) {
	struct FQ { const TCHAR *Patron, *Ses, *Gilz; double Tz, Db; };
	static const FQ P556{ TEXT("5.56"), TEXT("5_56"), TEXT("p556"), 1, 0 }, P545{ TEXT("5.45x39"), TEXT("5_56"), TEXT("p545"), 1.09, -.5 }, P739{ TEXT("7.62x39"), TEXT("7_62x39"), TEXT("p762x39"), 1, 0 }, P751{ TEXT("7.62x51"), TEXT("7_62x51"), TEXT("p762x51"), 1, 0 }, P754{ TEXT("7.62x54R"), TEXT("7_62x54R"), TEXT("p762x54"), 1, 0 },
		P919{ TEXT("9x19"), TEXT("9x19"), TEXT("p9"), 1, 0 }, P45{ TEXT(".45"), TEXT("9x19"), TEXT("p45"), .84, 0 }, P57{ TEXT("5.7x28"), TEXT("5_56"), TEXT("p57"), 1.24, -4 }, P46{ TEXT("4.6x30"), TEXT("5_56"), TEXT("p46"), 1.32, -5 }, P939{ TEXT("9x39"), TEXT("9x19"), TEXT("p939"), .8, -8 },
		P12{ TEXT("12/70"), TEXT("7_62x51"), TEXT("p12"), .70, 2 }, P127{ TEXT(".50 BMG"), TEXT("338"), TEXT("p127"), .74, 4 }, P50{ TEXT(".50 AE"), TEXT("7_62x39"), TEXT("p50ae"), .84, -1 }, P918{ TEXT("9x18"), TEXT("9x19"), TEXT("p9"), 1.12, -1 }, P357{ TEXT(".357"), TEXT("9x19"), TEXT(""), .78, 2 }, P40{ TEXT("40x46"), TEXT("qumbaraatan"), TEXT(""), 1, 0 }, PG7{ TEXT("PG-7V"), TEXT("raket"), TEXT(""), 1, 0 };
	auto E = [&L](ESinif Sn, const TCHAR *Ad, const TCHAR *Fayl, const FQ &Q, double Kutle, int32 Tempo, int32 Dq, int32 Say, double Moa, double Nh, double Goz, double J, double Qol, double Qaz, double Dol, double Bos) -> FSilah & {
		FSilah &X = L.AddDefaulted_GetRef();
		X.Sinif = Sn, X.Ad = Ad, X.Fayl = Fayl, X.Patron = Q.Patron, X.Ses = Q.Ses, X.GilzAd = Q.Gilz, X.SesTz = Q.Tz, X.SesDb = Q.Db;
		X.kutle = Kutle, X.tempo = Tempo, X.daraq = Dq, X.daraq_say = Say, X.moa = Moa, X.nh = Nh, X.goz = Goz, X.J = J, X.qol = Qol, X.qaz = Qaz, X.doldur = Dol, X.bos = Bos;
		X.Optik = EOptik::Mexaniki;
		X.bKod = true;
		return X;
	};
	using S = ESinif;
	auto Ak = [](FSilah &X) -> FSilah & { X.Cek = ECek::Sag, X.bTutucu = false; return X; };
	// --- avtomatlar ---
	{ FSilah &X = E(S::Avtomat, TEXT("M16A4"), TEXT("m16"), P556, 3.5, 800, 30, 6, 1.6, .062, .20, .38, .038, .9, 2.3, 2.8); X.avto = false, X.Salvo = 3, X.Tesvir = TEXT("Uzun lüləli tüfəng, tək və üçlü növbə. Mexaniki nişangah, dəqiq və yumşaq."); }
	{ FSilah &X = E(S::Avtomat, TEXT("HK416"), TEXT("hk416"), P556, 3.6, 850, 30, 6, 1.6, .066, .145, .36, .039, .8, 2.2, 2.7); X.Optik = EOptik::Kolimator, X.Tesvir = TEXT("Porşenli karabin, kollimator. Sürətli atəş, etibarlı mexanizm."); }
	{ FSilah &X = Ak(E(S::Avtomat, TEXT("AK-74"), TEXT("ak74"), P545, 3.4, 650, 30, 6, 2.6, .0475, .225, .35, .046, .42, 2.5, 3.2)); X.Tesvir = TEXT("5.45 mm avtomat. Lülə əyləci təpməni demək olar yox edir."); }
	{ FSilah &X = Ak(E(S::Avtomat, TEXT("AKS-74U"), TEXT("aks74u"), P545, 2.7, 700, 30, 6, 4.0, .042, .22, .28, .047, .8, 2.4, 3.1)); X.Tesvir = TEXT("Qısa avtomat. Binada rahatdır, 150 metrdən sonra zəifləyir."); }
	{ FSilah &X = Ak(E(S::Avtomat, TEXT("AK-12"), TEXT("ak12"), P545, 3.5, 700, 30, 6, 1.9, .056, .20, .36, .042, .42, 2.3, 3.0)); X.Salvo = 3, X.Tesvir = TEXT("Yeni nəsil 5.45 mm avtomat: diopter nişangah, tək, üçlü növbə və avtomatik atəş."); }
	{ FSilah &X = E(S::Avtomat, TEXT("FAL"), TEXT("fal"), P751, 4.3, 680, 20, 6, 2.2, .055, .26, .43, .046, .75, 2.5, 3.0); X.Cek = ECek::Sol, X.Tesvir = TEXT("7.62 mm döyüş tüfəngi. Ağır güllə, sərt təpmə, 500 metrdə də güclüdür."); }
	{ FSilah &X = E(S::Avtomat, TEXT("SCAR-L"), TEXT("scar"), P556, 3.3, 600, 30, 6, 1.7, .074, .22, .37, .038, .8, 2.2, 2.7); X.Optik = EOptik::Kolimator, X.Tesvir = TEXT("Yüngül karabin, kollimator. Yavaş tempo, asan idarə olunur."); }
	{ FSilah &X = E(S::Avtomat, TEXT("G3A3"), TEXT("g3"), P751, 4.4, 550, 20, 6, 2.0, .054, .285, .44, .046, .85, 2.7, 3.4); X.Cek = ECek::Sol, X.bTutucu = false, X.Tesvir = TEXT("Yarımsərbəst sürgülü 7.62 mm tüfəng. Dəqiq, ağır, kəskin təpmə."); }
	{ FSilah &X = E(S::Avtomat, TEXT("G36"), TEXT("g36"), P556, 3.6, 750, 30, 6, 1.8, .084, .20, .37, .038, .8, 2.2, 2.8); X.Optik = EOptik::Kolimator, X.Cek = ECek::Sol, X.Tesvir = TEXT("Polimer gövdəli avtomat, şəffaf daraq, yuxarıda kollimator."); }
	{ FSilah &X = E(S::Avtomat, TEXT("FAMAS"), TEXT("famas"), P556, 3.8, 950, 25, 7, 2.2, .097, .185, .33, .042, .9, 2.6, 3.2); X.Salvo = 3, X.Cek = ECek::Sol, X.bTutucu = false, X.Tesvir = TEXT("Bulpap, çox yüksək tempo. Qısa, üçlü növbəsi sıx düşür."); }
	{ FSilah &X = E(S::Avtomat, TEXT("AUG"), TEXT("aug"), P556, 3.6, 700, 30, 6, 1.6, .078, .20, .33, .038, .8, 2.6, 3.2); X.Optik = EOptik::Kolimator, X.Cek = ECek::Sol, X.Tesvir = TEXT("Bulpap avtomat: uzun lülə qısa silahda. Kollimator nişangah."); }
	// --- tapança-pulemyotlar ---
	{ FSilah &X = E(S::Pp, TEXT("MP5A3"), TEXT("mp5"), P919, 2.9, 800, 30, 6, 2.8, .050, .27, .28, .038, .7, 2.3, 2.9); X.Cek = ECek::Sol, X.bTutucu = false, X.yol = .05, X.Tesvir = TEXT("Qapalı sürgülü, dəqiq və sakit. Otaq döyüşünün klassikası."); }
	{ FSilah &X = E(S::Pp, TEXT("UMP45"), TEXT("ump"), P45, 2.5, 600, 25, 6, 3.2, .050, .28, .27, .040, .8, 2.2, 2.8); X.Cek = ECek::Sol, X.yol = .05, X.Tesvir = TEXT("Ağır .45 güllə, yavaş tempo. Yaxında dayandırıcı gücü yüksəkdir."); }
	{ FSilah &X = E(S::Pp, TEXT("P90"), TEXT("p90"), P57, 2.9, 900, 50, 4, 2.6, .088, .115, .26, .036, .8, 2.7, 3.3); X.Optik = EOptik::Kolimator, X.Dq = EDaraq::Ust, X.Cek = ECek::Sol, X.bTutucu = false, X.yol = .05, X.Tesvir = TEXT("50 patronluq üfüqi daraq, çox sürətli. Xırda güllə jileti deşir."); }
	{ FSilah &X = E(S::Pp, TEXT("Uzi"), TEXT("uzi"), P919, 3.5, 600, 32, 6, 4.0, .044, .28, .26, .040, .9, 2.0, 2.6); X.Cek = ECek::Sol, X.bTutucu = X.bArtiq = false, X.yol = .06, X.Tesvir = TEXT("Açıq sürgülü, ağır və sabit. Daraq tutacağın içindədir."); }
	{ FSilah &X = E(S::Pp, TEXT("MP7A1"), TEXT("mp7"), P46, 2.1, 950, 40, 5, 2.6, .070, .16, .24, .036, .8, 2.0, 2.5); X.Optik = EOptik::Kolimator, X.yol = .05, X.Tesvir = TEXT("Kiçik və çox sürətli. 4.6 mm güllə dəbilqəni deşir, yarası kiçikdir."); }
	{ FSilah &X = Ak(E(S::Pp, TEXT("Vityaz"), TEXT("vityaz"), P919, 2.9, 750, 30, 6, 3.0, .0475, .22, .28, .040, .8, 2.3, 3.0)); X.yol = .05, X.Tesvir = TEXT("AK sxemli 9 mm silah. Sadə, möhkəm, rahat idarə olunur."); }
	{ FSilah &X = Ak(E(S::Pp, TEXT("Bizon"), TEXT("bizon"), P919, 2.5, 700, 64, 4, 3.4, .0475, .22, .30, .040, .8, 2.9, 3.6)); X.yol = .05, X.Tesvir = TEXT("Lülənin altında 64 patronluq şnek daraq. Uzun müddət dayanmadan atır."); }
	// --- pulemyotlar ---
	{ FSilah &X = Ak(E(S::Pulemyot, TEXT("RPK"), TEXT("rpk"), P739, 4.8, 600, 75, 4, 2.4, .0475, .24, .50, .048, .8, 3.4, 4.1)); X.Tesvir = TEXT("Ağır lüləli əl pulemyotu, 75 patronluq disk. Avtomat kimi daşınır."); }
	{ FSilah &X = E(S::Pulemyot, TEXT("M249"), TEXT("m249"), P556, 7.5, 850, 200, 2, 2.6, .056, .245, .62, .040, .8, 5.6, 6.4); X.Cek = ECek::Sag, X.bTutucu = X.bArtiq = false, X.Tesvir = TEXT("200 patronluq lent. Basdırma atəşi üçün: sıx, uzun, sabit."); }
	{ FSilah &X = E(S::Pulemyot, TEXT("PKM"), TEXT("pkm"), P754, 7.5, 700, 100, 3, 2.4, .054, .265, .66, .044, .85, 5.8, 6.6); X.Cek = ECek::Sag, X.bTutucu = X.bArtiq = false, X.Tesvir = TEXT("7.62×54R lentli pulemyot. Divarı və yüngül örtüyü deşir."); }
	{ FSilah &X = E(S::Pulemyot, TEXT("MG3"), TEXT("mg3"), P751, 10.5, 1150, 120, 2, 3.0, .052, .265, .80, .044, 1, 6.0, 6.8); X.Cek = ECek::Sag, X.bTutucu = X.bArtiq = false, X.Tesvir = TEXT("Dəqiqədə 1150 atış. Ağır, çox güclü, patronu tez bitirir."); }
	// --- snayper tüfəngləri ---
	{ FSilah &X = E(S::Snayper, TEXT("SVD"), TEXT("svd"), P754, 4.4, 300, 10, 6, 1.5, .072, .28, .50, .046, .8, 2.6, 3.3); X.avto = false, X.Optik = EOptik::Optika, X.boyut = 4, X.sifir = 200, X.Cek = ECek::Sag, X.Tesvir = TEXT("Yarımavtomat, 4x optika. 600 metrə qədər sürətli dəqiq atəş."); }
	{ FSilah &X = E(S::Snayper, TEXT("VSS"), TEXT("vss"), P939, 3.2, 700, 20, 5, 1.8, .070, .28, .36, .042, .5, 2.4, 3.1); X.Optik = EOptik::Optika, X.boyut = 4, X.bSusqun = true, X.Cek = ECek::Sag, X.bTutucu = false, X.Tesvir = TEXT("Səssiz snayper: ağır səsaltı güllə, 4x optika. 200 metrdən sonra güllə çox düşür."); }
	{ FSilah &X = E(S::Snayper, TEXT("M24"), TEXT("m24"), P751, 5.4, 42, 5, 6, .7, .072, .26, .60, .042, .6, 2.9, 4.0); X.avto = false, X.surgulu = true, X.Optik = EOptik::Optika, X.boyut = 10, X.sifir = 200, X.yol = .085, X.Tesvir = TEXT("Sürgülü 7.62 mm, 10x optika. 800 metrə qədər çox dəqiq."); }
	{ FSilah &X = E(S::Snayper, TEXT("M82A1"), TEXT("m82"), P127, 14, 200, 10, 3, 1.4, .092, .31, 1.75, .050, .25, 3.6, 4.5); X.avto = false, X.Optik = EOptik::Optika, X.boyut = 10, X.sifir = 300, X.Cek = ECek::Sag, X.Tesvir = TEXT("12.7 mm. Kərpici, maşın mühərrikini və örtüyü deşir. Çox ağırdır, uzanıb at."); }
	// --- ov tüfəngləri ---
	{ FSilah &X = E(S::Ov, TEXT("R870"), TEXT("r870"), P12, 3.4, 72, 7, 35, 4, .0375, .22, .40, .048, 1, .58, .58); X.avto = false, X.bPompa = true, X.Dq = EDaraq::Tek, X.yol = .088, X.sifir = 50, X.Tesvir = TEXT("Pompalı tüfəng, 9 qırma. 25 metrə qədər bir atış kifayətdir. Patronlar tək-tək yüklənir."); }
	{ FSilah &X = E(S::Ov, TEXT("M1014"), TEXT("m1014"), P12, 3.8, 260, 7, 35, 4, .0375, .20, .42, .046, .8, .55, .55); X.avto = false, X.Dq = EDaraq::Tek, X.sifir = 50, X.Tesvir = TEXT("Yarımavtomat ov tüfəngi: qapıdan girəndə ən sürətli çoxqırmalı atəş."); }
	{ FSilah &X = Ak(E(S::Ov, TEXT("Saiga-12"), TEXT("saiqa"), P12, 3.6, 300, 8, 6, 5, .0475, .225, .40, .048, .8, 2.6, 3.3)); X.avto = false, X.sifir = 50, X.Tesvir = TEXT("AK sxemli ov tüfəngi, 8 patronluq daraq. Tez doldurulur, sərt təpir."); }
	// --- ağır silahlar ---
	{ FSilah &X = E(S::Agir, TEXT("M32"), TEXT("m32"), P40, 5.3, 100, 6, 3, 8, .082, .22, .55, .046, 1, 6.5, 6.5); X.avto = false, X.Optik = EOptik::Kolimator, X.Dq = EDaraq::Baraban, X.Mermi = EMermi::Qirxliq, X.bTutucu = X.bArtiq = false, X.Tesvir = TEXT("Altı atışlı 40 mm qumbaraatan. Mərmi 14 metrdən sonra işə düşür."); }
	{ FSilah &X = E(S::Agir, TEXT("RPG-7"), TEXT("rpg7"), PG7, 6.3, 20, 1, 5, 6, .092, .20, .70, .03, 0, 4.2, 4.2); X.avto = false, X.Dq = EDaraq::Raket, X.Mermi = EMermi::Raket, X.bTutucu = X.bArtiq = false, X.Tesvir = TEXT("Raketli qumbaraatan. Maşın və divar üçün. Arxandakı adam alovdan yanır."); }
	// --- tapançalar ---
	auto T = [&](const TCHAR *Ad, const TCHAR *Fayl, const FQ &Q, double Kutle, int32 Dq, int32 Say, double Moa, double Nh, double J, double Goz) -> FSilah & {
		FSilah &X = E(S::Tapanca, Ad, Fayl, Q, Kutle, 420, Dq, Say, Moa, Nh, Goz, J, .05, 1, 1.6, 2.0);
		X.avto = false, X.tapanca = true, X.sifir = 50, X.yol = .035;
		return X;
	};
	T(TEXT("Glock 17"), TEXT("glock"), P919, .9, 17, 4, 4.5, .0205, .060, .43).Tesvir = TEXT("17 patron, polimer gövdə. Sadə və etibarlı.");
	T(TEXT("M9"), TEXT("m9"), P919, 1.1, 15, 4, 4, .0205, .066, .43).Tesvir = TEXT("15 patron, ağır gövdə, yumşaq təpmə.");
	T(TEXT("M1911"), TEXT("m1911"), P45, 1.25, 8, 5, 4, .0215, .068, .43).Tesvir = TEXT("Ağır .45 güllə, 8 patron.");
	T(TEXT("PM"), TEXT("pm"), P918, .8, 8, 4, 6, .0195, .054, .43).Tesvir = TEXT("Kiçik və yüngül, 8 patron. Yalnız son çarə.");
	{ FSilah &X = T(TEXT("Desert Eagle"), TEXT("deagle"), P50, 2.1, 7, 4, 3.5, .0312, .090, .45); X.qol = .055, X.yol = .045, X.tempo = 260, X.Tesvir = TEXT(".50 kalibr: çox güclü, çox sərt təpmə, 7 patron."); }
	{ FSilah &X = T(TEXT(".357 Revolver"), TEXT("r357"), P357, 1.3, 6, 5, 3, .025, .072, .43); X.Dq = EDaraq::Baraban, X.bArtiq = X.bTutucu = false, X.tempo = 240, X.doldur = X.bos = 2.7, X.Tesvir = TEXT("Altı atışlı baraban. Dəqiq və güclü, doldurması yavaşdır."); }
}
} // namespace

const TCHAR *SinifAd(ESinif Sn) {
	static const TCHAR *A[] = { TEXT("Avtomat"), TEXT("Tapança-pulemyot"), TEXT("Pulemyot"), TEXT("Snayper"), TEXT("Ov tüfəngi"), TEXT("Ağır silah"), TEXT("Tapança") };
	return A[int32(Sn)];
}
const TArray<FSilah> &Hami() {
	using gd::V;
	static const TArray<FSilah> T = [] {
		TArray<FSilah> L;
		L.Reserve(64);
		FSilah M4;
		M4.Tesvir = TEXT("Avtomat, kollimator nişangah. Yüngül və dəqiq, zəif təpmə.");
		L.Add(M4);
		FSilah A;
		A.Ad = TEXT("AKM"), A.Fayl = TEXT("akm"), A.Patron = "7.62x39", A.Ses = TEXT("7_62x39"), A.GilzAd = TEXT("p762x39");
		A.kutle = 3.7, A.tempo = 600, A.moa = 3.2, A.Optik = EOptik::Mexaniki, A.J = .34, A.qol = .057, A.qaz = .8;
		A.nh = .0475, A.goz = .23, A.but = .42, A.yol = .075, A.doldur = 2.6, A.bos = 3.3, A.Cek = ECek::Sag, A.bTutucu = false, A.bCekme = false;
		A.sag_el = V(0, -.082, .101), A.sol_el = V(0, -.036, -.15), A.gilz = V(.02, .008, .01), A.daraq_yeri = A.daraq0 = V(.006, -.05, 0), A.tetik0 = V(0, -.047, .064);
		A.Tesvir = TEXT("Avtomat, mexaniki nişangah. Güclü təpmə, taxta və kərpici yaxşı deşir.");
		L.Add(A);
		FSilah M;
		M.Sinif = ESinif::Snayper, M.Ad = TEXT("M110"), M.Fayl = TEXT("m110"), M.Patron = "7.62x51", M.Ses = TEXT("7_62x51"), M.GilzAd = TEXT("p762x51");
		M.kutle = 4.9, M.tempo = 600, M.daraq = 20, M.daraq_say = 5, M.moa = 1, M.Optik = EOptik::Optika, M.boyut = 6, M.J = .46, M.qol = .045, M.qaz = .8, M.avto = false;
		M.sifir = 200, M.nh = .076, M.goz = .17, M.but = .38, M.yol = .075, M.doldur = 2.5, M.bos = 3.0;
		M.agiz = V(0, 0, -.606), M.sag_el = V(0, -.0806, .1075), M.gilz = V(.0246, .0078, .0112), M.daraq_yeri = V(.002, -.0672, 0), M.daraq0 = V(.0022, -.0672, 0), M.tetik0 = V(0, -.047, .0694);
		M.Tesvir = TEXT("Yarımavtomat, 6x optika. 800 m-ə qədər dəqiq.");
		L.Add(M);
		FSilah W;
		W.Sinif = ESinif::Snayper, W.Ad = TEXT("AWM"), W.Fayl = TEXT("awm"), W.Patron = ".338", W.Ses = TEXT("338"), W.GilzAd = TEXT("p338");
		W.kutle = 6.9, W.tempo = 40, W.daraq = 5, W.daraq_say = 6, W.moa = .5, W.Optik = EOptik::Optika, W.boyut = 12, W.J = .75, W.qol = .04, W.qaz = .45, W.avto = false, W.surgulu = true;
		W.sifir = 300, W.nh = .082, W.goz = .24, W.but = .44, W.yol = .095, W.doldur = 3.0, W.bos = 4.2, W.bCekme = false;
		W.agiz = V(0, 0, -.776), W.sag_el = V(0, -.084, .166), W.sol_el = V(0, -.046, -.15), W.daraq_yeri = W.daraq0 = V(.01, -.064, 0), W.surgu0 = V(0, 0, .1), W.tetik0 = V(0, -.048, .096);
		W.Tesvir = TEXT("Snayper tüfəngi, sürgülü, 12x optika. 1200 m və daha uzaq.");
		L.Add(W);
		FSilah Z;
		Z.Sinif = ESinif::Snayper, Z.Ad = TEXT("Mosin"), Z.Fayl = TEXT("mosin"), Z.Patron = "7.62x54R", Z.Ses = TEXT("7_62x54R"), Z.GilzAd = TEXT("p762x51");
		Z.kutle = 4.3, Z.tempo = 34, Z.daraq = 5, Z.daraq_say = 5, Z.moa = 1.6, Z.Optik = EOptik::Optika, Z.boyut = 3.5, Z.J = .55, Z.qol = .05, Z.qaz = 1, Z.avto = false, Z.surgulu = Z.mosin = true;
		Z.sifir = 200, Z.nh = .034, Z.goz = .20, Z.but = .44, Z.yol = .08, Z.doldur = 3.2, Z.bos = 4.4, Z.bCekme = false;
		Z.agiz = V(0, 0, -.79), Z.sag_el = V(0, -.05, .175), Z.sol_el = V(0, -.035, -.17), Z.gilz = V(.02, .012, 0), Z.daraq_yeri = Z.daraq0 = V(0, -.075, .01), Z.surgu0 = V(0, -.0003, .0471), Z.tetik0 = V(0, -.1106, .3742);
		Z.Tesvir = TEXT("Köhnə sürgülü tüfəng, 3.5x optika.");
		L.Add(Z);
		FSilah P;
		P.Sinif = ESinif::Tapanca, P.Ad = TEXT("P38"), P.Fayl = TEXT("tapanca"), P.Patron = "9x19", P.Ses = TEXT("9x19"), P.GilzAd = TEXT("p9");
		P.kutle = .96, P.tempo = 420, P.daraq = 8, P.daraq_say = 3, P.moa = 5, P.Optik = EOptik::Mexaniki, P.J = .062, P.qol = .05, P.qaz = 1, P.avto = false, P.tapanca = true;
		P.sifir = 50, P.nh = .0155, P.goz = .43, P.but = .05, P.yol = .035, P.doldur = 1.7, P.bos = 2.1, P.bCekme = false;
		P.agiz = V(0, 0, -.176), P.sag_el = V(0, -.068, .012), P.sol_el = V(0, -.082, .002), P.gilz = V(.012, .012, -.03), P.daraq_yeri = V(0, -.10, .005), P.daraq0 = V(0, -.0635, 0), P.surgu0 = V(0, -.0005, -.0302), P.tetik0 = V(0, -.0257, -.0512);
		P.Tesvir = TEXT("Tapança, 8 patron.");
		L.Add(P);
		Elaveler(L);
		return L;
	}();
	return T;
}
int32 No(const TCHAR *Ad) {
	const TArray<FSilah> &L = Hami();
	for (int32 I = 0; I < L.Num(); I++)
		if (FCString::Strcmp(L[I].Ad, Ad) == 0) return I;
	return 0;
}
const FSilah &S(const FString &Ad) {
	for (const FSilah &X : Hami())
		if (Ad == X.Ad) return X;
	UE_LOG(LogTaktiki, Error, TEXT("Naməlum silah: %s"), *Ad);
	return Hami()[0];
}
} // namespace Silahlar
