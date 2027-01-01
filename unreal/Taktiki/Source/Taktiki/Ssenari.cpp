#include "Ssenari.h"

namespace Ssenariler {
const TArray<FVector2D> &KorpuYolu() {
	static const TArray<FVector2D> Y = [] {
		const TArray<FVector2D> N = { { 185, -70 }, { 140, -58 }, { 100, -45 }, { 62, -40 }, { 22, -40 }, { -22, -40 }, { -62, -41 }, { -100, -52 }, { -140, -78 }, { -185, -98 } };
		TArray<FVector2D> C; // Katmull-Rom: hamar döngə
		for (int32 I = 0; I + 1 < N.Num(); I++) {
			const FVector2D &A = N[FMath::Max(I - 1, 0)], &B = N[I], &D = N[I + 1], &E = N[FMath::Min(I + 2, N.Num() - 1)];
			for (int32 K = 0; K < 5; K++) {
				const double T = K / 5.0;
				C.Add((B * 2 + (D - A) * T + (A * 2 - B * 5 + D * 4 - E) * T * T + (B * 3 - A - D * 3 + E) * T * T * T) * .5);
			}
		}
		C.Add(N.Last());
		return C;
	}();
	return Y;
}
double SusaQirag(double X) { return 44 + 7 * FMath::Sin((X + 20) / 31) + 3.5 * FMath::Sin(X / 11 + 1); }
FVector PlanYeri(const FString &X) {
	if (X == TEXT("Susa")) return FVector(0, -6, 400);
	if (X == TEXT("Kend")) return FVector(-12, 4, 250);
	if (X == TEXT("Qarabag")) return FVector(0, 0, 1240);
	if (X == TEXT("Korpu")) return FVector(-70, 50, 380);
	return FVector(0, -32, 250);
}
const TArray<FYoldas> &Deste() {
	static const TArray<FYoldas> D = {
		{ TEXT("Elçin"), TEXT("Hücumçu"), TEXT("HK416"), false },
		{ TEXT("Rəşad"), TEXT("Tibbçi"), TEXT("M4A1"), true },
		{ TEXT("Nurlan"), TEXT("Nişançı"), TEXT("M110"), false },
		{ TEXT("Orxan"), TEXT("Pulemyotçu"), TEXT("M249"), false },
	};
	return D;
}

const TArray<FSsenari> &Hami() {
	using O = FObyektT;
	static const TArray<FSsenari> S = [] {
		TArray<FSsenari> L;
		const double P = UE_DOUBLE_PI;
		// bazanın adi qarovulu
		const TArray<FDusmenT> Qarovul = {
			{ .X = -45, .Z = -5, .Yaw = 2.6, .Y = 4.6, .bSabit = true }, { .X = 45, .Z = -75, .Yaw = -.8, .Silah = TEXT("SVD"), .Y = 4.6, .bSabit = true }, { .X = -7, .Z = -7, .Yaw = 2 * P }, { .X = 8, .Z = -7, .Yaw = 2 * P }, { .X = 40, .Z = -47, .Yaw = -P },
			{ .X = -30, .Z = -10, .Marsrut = { { -30, -10 }, { 30, -6 }, { 34, -34 }, { -4, -38 } }, .bFener = true },
			{ .X = 60, .Z = 10, .Marsrut = { { 60, 10 }, { -60, 10 }, { -60, -92 }, { 60, -92 } }, .bFener = true },
			{ .X = -31, .Z = -60, .Yaw = 2 * P, .Y = .1 }, { .X = -21, .Z = -62, .Yaw = P, .Y = .1 }, { .X = 18, .Z = -66, .Yaw = 2 * P, .Y = .1 }, { .X = 29, .Z = -67, .Y = .1 }, { .X = -34, .Z = -22, .Yaw = -P, .Y = .1 },
		};
		{
			FSsenari &X = L.AddDefaulted_GetRef();
			X.Kod = TEXT("sukut"), X.Ad = TEXT("Sükut"), X.AltAd = TEXT("Gecə təxribatı"), X.Xerite = TEXT("Baza"), X.Gun = EGun::Gece, X.Vaxt = TEXT("Gecə, 02:40");
			X.Tesvir = TEXT("Düşmən bazasındakı radio maneə stansiyası (REB) bütün sektorda rabitəni və dronları susdurub. Stansiya işlədikcə hücum mümkün deyil.\n\nTək gedirsən. Səsboğucu, gecə görmə cihazı və iki partlayıcı yükün var. Qarovul yuxuludur, amma fənər işığına düşsən və ya kimsə qaça bilsə, kazarma ayağa qalxacaq.");
			X.Plan = TEXT("1. Cənub yolundan darvazaya yaxınlaş, qarovulun marşrutunu izlə.\n2. Bunkerin yanındakı stansiyanı partlat və ya atəşlə sıradan çıxar.\n3. Şimal hasarındakı boşluqdan meşəyə çəkil.");
			X.Bas = { -3, 46 };
			X.Hedefler = { { .Nov = EHedef::DAGIT, .Metn = TEXT("Maneə stansiyasını sıradan çıxar"), .Yer = { -26, -20 }, .Merhele = 0 }, { .Nov = EHedef::CIX, .Metn = TEXT("Şimal meşəsindəki görüş yerinə çəkil"), .Yer = { -32, -118 }, .R = 8, .Merhele = 1 } };
			X.Dusmenler = Qarovul;
			X.bReb = true;
			X.Yuk = 2, X.bSusdurucu = true, X.Elave = FSsenari::GIZLI, X.ElaveMetn = TEXT("Stansiya dağılana qədər həyəcan qaldırma");
		}
		{
			FSsenari &X = L.AddDefaulted_GetRef();
			X.Kod = TEXT("girov"), X.Ad = TEXT("Girov"), X.AltAd = TEXT("Xilasetmə"), X.Xerite = TEXT("Kend"), X.Gun = EGun::Gece, X.Vaxt = TEXT("Gecə, 23:15");
			X.Tesvir = TEXT("Jurnalist Leyla Əhmədova üç gündür girovdur. Kəşfiyyat onu kəndin mərkəzindəki məktəb binasında görüb. Səhər onu sərhəddən keçirəcəklər.\n\nDəstə ilə kəndə gir, girovu sağ çıxar. Məktəbə qumbara atma: divarın o tərəfində girov var.");
			X.Plan = TEXT("1. Qərb bağlarından kəndə gir.\n2. Məktəbin otaqlarını təmizlə, girovu azad et (F).\n3. Girovla birlikdə cənub yolundakı maşına çat.");
			X.Bas = { -92, 34 }, X.BasYaw = -P * .5;
			X.Hedefler = { { .Nov = EHedef::XILAS, .Metn = TEXT("Məktəbdəki girovu tap və azad et"), .Yer = { 12, -30 }, .Merhele = 0 }, { .Nov = EHedef::CIX, .Metn = TEXT("Girovu çıxış nöqtəsinə apar"), .Yer = { -6, 92 }, .R = 9, .Merhele = 1 } };
			X.Dusmenler = {
				{ .X = 8, .Z = -28.6, .Yaw = P, .Y = .2 }, { .X = 23, .Z = -32, .Yaw = P * .5, .Y = .2 }, { .X = 15, .Z = -38, .Yaw = -P * .5, .Y = .2 }, { .X = 15, .Z = -18, .Yaw = P, .bFener = true },
				{ .X = -8, .Z = -6, .Marsrut = { { -8, -6 }, { -50, 2 }, { -50, 24 }, { -4, 26 } }, .bFener = true }, { .X = 30, .Z = 2, .Marsrut = { { 30, 2 }, { 58, -2 }, { 50, -44 }, { 24, -44 } }, .bFener = true },
				{ .X = -28, .Z = 12, .Yaw = P * .5 }, { .X = 2, .Z = 8, .Yaw = P }, { .X = 4, .Z = 46, .Yaw = P, .Silah = TEXT("PKM") }, { .X = -38, .Z = -22, .Yaw = P * .6, .Silah = TEXT("SVD") }, { .X = 40, .Z = -18, .Yaw = P * .5 }, { .X = -2, .Z = -52, .Yaw = P },
			};
			X.Silah = TEXT("HK416"), X.Deste = 3, X.bGirov = true, X.Girov = FVector(23.4, .2, -36.6), X.ElaveMetn = TEXT("Dəstədən heç kim həlak olmasın");
		}
		{
			FSsenari &X = L.AddDefaulted_GetRef();
			X.Kod = TEXT("karvan"), X.Ad = TEXT("Karvan"), X.AltAd = TEXT("Pusqu"), X.Xerite = TEXT("Korpu"), X.Gun = EGun::Seher, X.Vaxt = TEXT("Səhər, 06:20, duman");
			X.Tesvir = TEXT("Üç yük maşını dağ yolu ilə sursat aparır. Duman dağılmamış körpüdən keçəcəklər: başqa yol yoxdur.\n\nKörpüyə və ya yola partlayıcı yük qoy, gözlə. Başdakı maşında qərargahın xəritələri var, onu partlayışdan sonra götür.");
			X.Plan = TEXT("1. Karvan gələnə qədər körpüdə və ya döngədə yükləri qoy.\n2. Üç maşının hamısını dayandır.\n3. Sənədləri götür və qərb yamacındakı cığıra çəkil.");
			X.Bas = { -66, -14 }, X.BasYaw = -P * .5;
			X.Hedefler = { { .Nov = EHedef::KARVAN, .Metn = TEXT("Karvanın maşınlarını dayandır"), .Yer = { 0, -40 }, .Say = 3, .Merhele = 0 }, { .Nov = EHedef::SENED, .Metn = TEXT("Başdakı maşından sənədləri götür"), .Merhele = 1 }, { .Nov = EHedef::CIX, .Metn = TEXT("Qərb cığırına çəkil"), .Yer = { -104, 18 }, .R = 9, .Merhele = 2 } };
			X.Dusmenler = { { .X = 30, .Z = -47, .Yaw = P * .5 }, { .X = 33, .Z = -33, .Yaw = P * .5 }, { .X = -30, .Z = -34, .Marsrut = { { -30, -34 }, { 26, -38 }, { 30, -50 }, { -28, -46 } }, .bFener = true } };
			X.Silah = TEXT("SCAR-L"), X.Deste = 3, X.Masin = 3, X.Yuk = 4, X.Qumbara = 4, X.Topcu = 1, X.KarvanT = 75, X.Yol = Ssenariler::KorpuYolu();
			X.ElaveMetn = TEXT("Dəstədən heç kim həlak olmasın");
		}
		{
			FSsenari &X = L.AddDefaulted_GetRef();
			X.Kod = TEXT("ovcu"), X.Ad = TEXT("Ovçu"), X.AltAd = TEXT("Uzaq atış"), X.Xerite = TEXT("Korpu"), X.Gun = EGun::Gunduz, X.Vaxt = TEXT("Gündüz, 11:05");
			X.Tesvir = TEXT("Düşmən briqadasının komandiri körpüdəki postu yoxlayır. Başında dəbilqə yoxdur, yanında mühafizəçilər gəzir.\n\nCənub-qərb zirvəsindəki daşların arasındasan. Məsafə 300 metrdən çoxdur: külək gülləni yana aparır, məsafəni ölç (V) və nişangahı sıfırla (təkər).");
			X.Plan = TEXT("1. Komandiri seç: dəbilqəsizdir, postun qabağında gəzir.\n2. Məsafəni ölç, nəfəsini tut (Shift), at.\n3. Səni tapmamış arxa yamacla çəkil.");
			X.Bas = { -190, 165 }, X.BasYaw = -.845;
			X.Hedefler = { { .Nov = EHedef::OLDUR, .Metn = TEXT("Düşmən komandirini zərərsizləşdir"), .Yer = { 38, -40 }, .Merhele = 0 }, { .Nov = EHedef::CIX, .Metn = TEXT("Arxa yamacdakı çıxış nöqtəsinə çəkil"), .Yer = { -232, 206 }, .R = 9, .Merhele = 1 } };
			X.Dusmenler = { { .X = 36, .Z = -44, .Marsrut = { { 36, -44 }, { 50, -44 }, { 44, -30 }, { 30, -36 }, { 29, -44 } }, .bZabit = true }, { .X = 34, .Z = -46, .Marsrut = { { 34, -46 }, { 52, -42 }, { 42, -28 }, { 27, -38 } } }, { .X = 30, .Z = -47, .Yaw = P * .5 }, { .X = 33, .Z = -33, .Yaw = P * .5 },
				{ .X = 57, .Z = -29, .Yaw = P * .5, .Silah = TEXT("SVD"), .Y = 4.6, .bSabit = true }, { .X = 56, .Z = -34, .Yaw = P }, { .X = -30, .Z = -34, .Marsrut = { { -30, -34 }, { 26, -38 }, { 30, -50 }, { -28, -46 } } }, { .X = 44, .Z = -60, .Yaw = P }, { .X = -34, .Z = -46, .Yaw = P * .5 } };
			X.Silah = TEXT("AWM"), X.Qumbara = 1, X.Elave = FSsenari::BIR_GULLE, X.ElaveMetn = TEXT("Komandiri ilk güllə ilə vur");
		}
		{
			FSsenari &X = L.AddDefaulted_GetRef();
			X.Kod = TEXT("qala"), X.Ad = TEXT("Qala"), X.AltAd = TEXT("Müdafiə"), X.Xerite = TEXT("Kend"), X.Gun = EGun::Yagis, X.Vaxt = TEXT("Axşamüstü, yağış");
			X.Tesvir = TEXT("Kəndi götürdük, amma əks-hücum gəlir. Məktəb binasında yaralılar var, kömək yağışda gecikir.\n\nDörd dalğanı dəf et. Dalğaların arasında məktəbin qabağındakı qutudan sursat götür (F), yükləri küçələrə düz.");
			X.Plan = TEXT("1. Dəstəni küçələrə yerləşdir (F7 ilə nöqtə göstər).\n2. Qutudan sursat və yük götür, yolları minala.\n3. Məktəbi kömək gələnə qədər saxla.");
			X.Bas = { 14.5, -12 }, X.BasYaw = P; // qum kisələrinin arasındakı keçid
			X.Hedefler = { { .Nov = EHedef::MUDAFIE, .Metn = TEXT("Məktəbi saxla: dalğaları dəf et"), .Yer = { 14, -20 }, .Say = 4, .Merhele = 0 } };
			X.Obyektler = { { O::SURSAT, 6, -19, .3 }, { O::SURSAT, 22, -17.5, -.2 } };
			X.Merkez = { 14, -18 };
			X.Dalgalar = { { 25, 6, { { -84, 8 }, { -80, 16 } } }, { 30, 8, { { 86, -4 }, { 4, 88 } } }, { 30, 9, { { -84, 8 }, { 2, -92 } }, 1 }, { 35, 12, { { 86, -4 }, { -84, 8 }, { 4, 88 } }, 2 } };
			X.Silah = TEXT("M249"), X.Deste = 4, X.Qumbara = 5, X.Tustu = 3, X.Yuk = 4, X.Topcu = 2, X.Dron = 2, X.ElaveMetn = TEXT("Dəstədən heç kim həlak olmasın");
		}
		{
			FSsenari &X = L.AddDefaulted_GetRef();
			X.Kod = TEXT("simsek"), X.Ad = TEXT("Şimşək"), X.AltAd = TEXT("Hücum"), X.Xerite = TEXT("Baza"), X.Gun = EGun::Qurub, X.Vaxt = TEXT("Qürub, 19:30");
			X.Tesvir = TEXT("Maneə stansiyası susub, artıq gizlənmək lazım deyil. Bazanı götürürük.\n\nDəmir anbardakı sursat yığını və həyətdəki yanacaq çənləri düşmənin bütün cəbhəsini saxlayır. Onları partlat, qarovulu məhv et.");
			X.Plan = TEXT("1. Dəstəni cənub yolu ilə darvazaya gətir, tüstü ilə örtün.\n2. Anbarı və yanacaq çənlərini partlat.\n3. Bazada bir nəfər də qalmasın.");
			X.Bas = { -3, 46 };
			X.Hedefler = { { .Nov = EHedef::DAGIT, .Metn = TEXT("Sursat anbarını və yanacağı partlat"), .Yer = { 23, -22 }, .Say = 2, .Merhele = 0 }, { .Nov = EHedef::TEMIZLE, .Metn = TEXT("Bazanı düşməndən təmizlə"), .Yer = { 0, -40 }, .Merhele = 0 } };
			X.Dusmenler = Qarovul;
			X.Dusmenler.Append({ { .X = 23, .Z = -33, .Yaw = P }, { .X = -14, .Z = -48, .Yaw = P }, { .X = 2, .Z = -30, .Yaw = P }, { .X = 30, .Z = -58, .Yaw = P, .Silah = TEXT("PKM") }, { .X = -8, .Z = -70, .Yaw = P, .Marsrut = { { -8, -70 }, { 10, -74 }, { 38, -60 }, { 6, -56 } } } });
			X.Obyektler = { { O::ANBAR, 23.5, -22.5, .2 }, { O::CEN, -12, -60, 1.1 } };
			X.Deste = 4, X.Qumbara = 4, X.Tustu = 3, X.Yuk = 3, X.Topcu = 1, X.Dron = 2, X.ElaveMetn = TEXT("Dəstədən heç kim həlak olmasın");
		}
		{
			FSsenari &X = L.AddDefaulted_GetRef();
			X.Kod = TEXT("susa"), X.Ad = TEXT("Şuşa"), X.AltAd = TEXT("Vətən müharibəsi"), X.Xerite = TEXT("Susa"), X.Gun = EGun::Seher, X.Vaxt = TEXT("Noyabr 2020, səhər, duman");
			X.Tesvir = TEXT("Şuşa sıldırım qayanın üstündədir. Yollar minalanıb, texnika qalxa bilmir. Qalır bir yol: gecə meşə ilə gəlib, yüngül silahla qayaya dırmaşmaq.\n\nDərənin dibindəsən, duman hələ qalxmayıb. Yuxarıda Cıdır düzü, səngərlər və iki atəş nöqtəsi var, onun arxasında şəhər.");
			X.Plan = TEXT("1. Qayadakı cığırla və ya kəndir asılmış pillələrlə (Boşluq) Cıdır düzünə qalx.\n2. Sursat və yanacaq həyətlərini partlat, meydana çıx.\n3. Əks-hücumu dəf et, meydanda bayrağı qaldır (F).");
			X.Bas = { -74, 108 }, X.BasYaw = -.5;
			X.Hedefler = {
				{ .Nov = EHedef::CIX, .Metn = TEXT("Qayaya dırmaş, Cıdır düzünə çıx"), .Yer = { 14, 33 }, .R = 9, .Merhele = 0 },
				{ .Nov = EHedef::DAGIT, .Metn = TEXT("Sursat yığınını və yanacağı partlat"), .Yer = { -36, -24 }, .Say = 2, .Merhele = 1 },
				{ .Nov = EHedef::CIX, .Metn = TEXT("Şəhərin meydanına çat"), .Yer = { 1, -60 }, .R = 9, .Merhele = 2 },
				{ .Nov = EHedef::MUDAFIE, .Metn = TEXT("Meydanı saxla: əks-hücumu dəf et"), .Yer = { 1, -63 }, .Say = 3, .Merhele = 3 },
				{ .Nov = EHedef::BAYRAQ, .Metn = TEXT("Meydanda bayrağı qaldır"), .Yer = { 6, -65 }, .Merhele = 4 },
			};
			X.Dusmenler = {
				{ .X = -20, .Z = 36.9, .Yaw = P, .Silah = TEXT("PKM"), .bSabit = true }, { .X = 53, .Z = 42.9, .Yaw = P, .Silah = TEXT("PKM"), .bSabit = true },
				{ .X = -40, .Z = 31, .Marsrut = { { -40, 31 }, { -8, 33 }, { 4, 27 }, { -12, 26 } } }, { .X = 24, .Z = 33, .Marsrut = { { 24, 33 }, { 46, 36 }, { 62, 31 }, { 34, 28 } } },
				{ .X = -22, .Z = 18.2, .Yaw = P }, { .X = -3, .Z = 20.7, .Yaw = P }, { .X = 43, .Z = 21.2, .Yaw = P, .Silah = TEXT("RPK") },
				{ .X = 3, .Z = -8, .Marsrut = { { 3, -8 }, { 8, 6 }, { 11, 14 }, { -6, 4 } } },
				{ .X = -33, .Z = -21, .Yaw = P }, { .X = -41, .Z = -29, .Yaw = P * .5 }, { .X = 29, .Z = -21, .Yaw = P }, { .X = 41, .Z = -28, .Yaw = -P * .5 },
				{ .X = 17, .Z = -39.9, .Yaw = P, .Silah = TEXT("SVD"), .Y = 4.6, .bSabit = true },
				{ .X = -50, .Z = -42, .Marsrut = { { -50, -42 }, { -50, -88 }, { -20, -94 }, { -4, -94 }, { -48, -92 } } }, { .X = 46, .Z = -42, .Marsrut = { { 46, -42 }, { 46, -88 }, { 12, -94 }, { 44, -92 } } },
				{ .X = 6, .Z = -57, .Yaw = P }, { .X = -7, .Z = -74, .Yaw = P }, { .X = 2.5, .Z = -111, .Yaw = P },
			};
			X.Obyektler = { { O::ANBAR, -36, -24.5, .2 }, { O::CEN, 34, -25, 1.1 }, { O::SURSAT, 10.5, 19, .3 }, { O::SURSAT, -10, -56, .2 }, { O::SURSAT, 11.5, -69, -.3 }, { O::BAYRAQ, 6, -65 } };
			X.Merkez = { 1, -63 };
			X.Dalgalar = { { 25, 7, { { 2, -130 }, { -41, -128 } } }, { 30, 9, { { 76, -34 }, { -76, -96 } }, 1 }, { 30, 11, { { 2, -130 }, { 76, -34 }, { -41, -128 } }, 2 } };
			X.Silah = TEXT("HK416"), X.bSusdurucu = true, X.Deste = 4, X.Qumbara = 4, X.Tustu = 3, X.Yuk = 3, X.Topcu = 1, X.Dron = 2, X.ElaveMetn = TEXT("Dəstədən heç kim həlak olmasın");
		}
		// silahı göstərilməyən düşmənlər qarışıq silahlanır
		static const TCHAR *Qr[8] = { TEXT("AK-74"), TEXT("AKM"), TEXT("AK-74"), TEXT("AKS-74U"), TEXT("RPK"), TEXT("AK-74"), TEXT("Vityaz"), TEXT("Saiga-12") };
		for (int32 N = 0; N < L.Num(); N++)
			for (int32 I = 0; I < L[N].Dusmenler.Num(); I++)
				if (!L[N].Dusmenler[I].Silah) L[N].Dusmenler[I].Silah = L[N].Dusmenler[I].bZabit ? TEXT("PM") : Qr[(I * 3 + N) % 8];
		return L;
	}();
	return S;
}
const TArray<FSsenari> &Meydanlar() {
	static const TArray<FSsenari> L = [] {
		TArray<FSsenari> R;
		auto E = [&R](const TCHAR *Kod, const TCHAR *Ad, const TCHAR *Xerite, EGun Gun, const TCHAR *Vaxt, const TCHAR *Tesvir, FVector2D A, double Yaw, FVector2D Bz) {
			FSsenari &X = R.AddDefaulted_GetRef();
			X.Kod = Kod, X.Ad = Ad, X.AltAd = TEXT("Komanda döyüşü"), X.Xerite = Xerite, X.Gun = Gun, X.Vaxt = Vaxt, X.Tesvir = Tesvir;
			X.Plan = TEXT("1. Komandanla birlikdə hərəkət et, tək qalma.\n2. Hər zərərsizləşdirilən düşmən bir xaldır.\n3. 40 xala birinci çatan və ya 12 dəqiqədə öndə olan qalib gəlir.");
			X.Bas = A, X.BasYaw = Yaw, X.Merkez = Bz, X.Yuk = 2, X.ElaveMetn = TEXT("");
			X.Elave = FSsenari::YOX;
		};
		const double P = UE_DOUBLE_PI;
		E(TEXT("m_kend"), TEXT("Kənd döyüşü"), TEXT("Kend"), EGun::Gunduz, TEXT("Gündüz, 13:20"), TEXT("İki komanda kəndin əks uclarından girir. Dar küçələr, həyət divarları və iki mərtəbəli evlər yaxın döyüş üçündür."), { -84, 12 }, -P * .5, { 84, -4 });
		E(TEXT("m_baza"), TEXT("Baza döyüşü"), TEXT("Baza"), EGun::Qurub, TEXT("Qürub, 19:40"), TEXT("Cənub yolu və şimal meşəsi üz-üzə. Ortada anbar, kazarma və qüllələr var."), { -3, 46 }, 0, { 6, -84 });
		E(TEXT("m_korpu"), TEXT("Körpü döyüşü"), TEXT("Korpu"), EGun::Gunduz, TEXT("Gündüz, 10:30"), TEXT("Çayın iki sahili. Körpü qısadır, amma açıqdır: uzaq silah burada güclüdür."), { -66, -14 }, -P * .5, { 62, -40 });
		E(TEXT("m_susa"), TEXT("Şuşa döyüşü"), TEXT("Susa"), EGun::Gunduz, TEXT("Gündüz, 12:10"), TEXT("Bir komanda Cıdır düzündən, o biri qala qapısından girir. Ortada daş küçələr və şəhərin meydanı var."), { 14, 30 }, 0, { 0, -108 });
		return R;
	}();
	return L;
}
const FSsenari *Nomre(int32 No) {
	if (No == QARABAG) return Umumi;
	const TArray<FSsenari> &L = Meydandir(No) ? Meydanlar() : Hami();
	return L.IsValidIndex(No % 100) ? &L[No % 100] : nullptr;
}
} // namespace Ssenariler
