# Taktiki Oyun (iş adı)

Orijinal taktiki döyüş oyunu. Əsas qayda: **zərər, səs, təpmə və rabitə fiziki modeldən hesablanır, əl ilə yazılmış "can xalı" yoxdur.**

Başlatmaq: `./oyna.sh`   Sınaqlar: `./sina.sh cedvel nisangah silah oyuncu rol plan`   Şəkilli sınaqlar: `./sina.sh deste qol esger olum muhit`   Seriya atəşinin yayılması: `./sina.sh seri_M4A1 seri_AKM`   Davranış izi: `./sina.sh beyin_1_on`   Xəritə və poza xülasəsi: `./sina.sh xerite poza`   Uzun döyüş, donma və ilişmə yoxlaması: `./sina.sh hussuz donma_1 donma_2 donma_3`   Hava və gecə: aşağıdakı bölmə

`sina.sh` hamısı keçəndə 0, biri keçməyəndə 1 qaytarır.

Versiya: 0.4 (vaxt və hava, gecə döyüşü, yeni tüstü və partlayışlar, qrafika keyfiyyəti; oyun kodu tam C++-dadır)

## Vaxt və hava

Plan otağında seçilir: gündüz, səhər dumanı, qürub, yağış, gecə. Seçim yalnız görüntü deyil, düşmənin görmə və eşitmə məsafəsini də dəyişir.

| Hava | Oyuna təsiri |
|---|---|
| Səhər dumanı | görünüş təxminən 900 m-də itir, uzaqdan atəş çətinləşir |
| Yağış | addım və atəş yarı məsafədən eşidilir, yer və divarlar islanır, damcılar dam altına düşmür, şimşək çaxır |
| Gecə | düşmən lampa, fənər və raket işığından kənarda bizi zəif görür |

Bazanın 18 lampası güllə və ya yaxın partlayışla sönür. Tüstü pərdəsi görünüşü hesablamada da bağlayır: düşmən arxasını görmür. Yanacaqlı yük maşını yaxın partlayışdan alışır.

## Gecə döyüşü

| Düymə | Vasitə | Necə işləyir |
|---|---|---|
| K | gecə görmə cihazı | gecə əməliyyatında başdan taxılıdır, zəif işığı gücləndirir, tüstünün arxasını göstərmir |
| J | istilik kamerası | insan və alov ağ görünür, adi tüstünün arxasını göstərir, dronda da işləyir |
| U | infraqırmızı blok | sönük, lazer, lazer və işıqlandırıcı. Yalnız gecə cihazı ilə görünür |

Dörd düşməndə (iki qüllə atıcısı, kənar gəzintidən iki nəfər) gecə cihazı var. Onlar qaranlıqda uzağı görür və sizin infraqırmızı lazerinizi də görür. Döyüş başlayanda düşmən işıqlandırıcı raket atır: raketin altında gecə gündüz kimi olur.

## Qrafika

Plan otağında və ya fasilədə (Esc, sonra 1, 2, 3) aşağı, orta, yüksək seçilir. Seçim yadda qalır.
Tüstü və partlayış şəkilləri `cpp/alet/tustu_bisir.cpp` maye simulyatorunda hazırlanır. Onları yenidən hesablamaq üçün: `./tustu.sh`.

Sınaqlar (`N`: 0 gündüz, 1 səhər, 2 qürub, 3 yağış, 4 gecə):

- `./sina.sh gece tekrar reb`: gecə vasitələrinin məntiqi, havalar arasında yenidən başlama, REB-in söndürülməsi və qələbə
- `./sina.sh h1n4 donma_21_hava=4`: verilmiş havada döyüş və uzun oyun
- `./sina.sh hava_N effekt_N gece_sekil`: şəkillər və FPS
- `./sina.sh ilk_N`: hər effekt ilk dəfə görünəndə ən uzun kadr

## Kod və qurma

Oyunun bütün məntiqi və sınaqları C++20-dədir (`cpp/src`) və Godot 4.8-ə GDExtension kitabxanası kimi qoşulur: `oyun/bin/libtaktiki.so`.

- Qurmaq: `./qur.sh` (lazımdır: cmake, ninja, g++ 13 və ya yenisi). Sıfırdan bir-iki dəqiqə, sonrakı dəyişikliklər bir neçə saniyə çəkir.
- `./oyna.sh` və `./sina.sh` kod dəyişibsə özü qurur. Godot redaktorundan başladanda əvvəlcə `./qur.sh` işlədin.
- `cpp/godot-cpp` Godot-un rəsmi C++ bağlamasıdır, dəyişdirilmir.
- `oyun/seyder/*.gdshader` GPU dilindədir. `xam/skript/*.py` model və tekstura hazırlayan köməkçi alətlərdir, oyuna daxil deyil.
- `kohne_gdscript` əvvəlki GDScript versiyasıdır, oyun ondan istifadə etmir.

Oyun yarım saniyədən çox donsa, jurnala `DONMA: ...` sətri yazılır: `~/.local/share/godot/app_userdata/Taktiki Oyun/logs/godot.log`.
Oyun gedəndə hər 10 saniyədən bir `HAL ...` sətri də yazılır: FPS, ən uzun kadr, hava, düşmən sayı, yer, video yaddaş. Sınaqlar bu qovluğa yazmır.

Yeni sinif əlavə edəndə onu `cpp/src/qeydiyyat.cpp`-də qeydiyyatdan keçirin. Azərbaycan hərfli mətnlər `"..."_s` ilə yazılmalıdır, yoxsa hərflər pozulur.

## 10 tələbin vəziyyəti

| # | Tələb | Vəziyyət |
|---|---|---|
| 1 | Plan, kəşfiyyat, müzakirə | Var: 3 kəşfiyyat mənbəyi, 1-5 nəfərlik dəstə (3D görünüş, 6 rol), 4 sızma nöqtəsi, görünüş xəttindən hesablanan risk |
| 2 | Topçu: koordinat, lazer, dron, peyk | Var: 155 mm, uçuş ~25 s, səpələnmə və düzəliş. Peyk yalnız plan mərhələsində şəkil verir |
| 3 | Dəniz, desant, təyyarə, vertolyot | **Yoxdur.** Yalnız sahildən başlama nöqtəsi var |
| 4 | Snayper | Var: 1200 m-ə qədər sıfırlama, külək, mil şkalası, atəş kartı |
| 5 | Real fizika | Var: aşağıdakı cədvəl |
| 6 | Fərdi və komanda, səsli əlaqə | Qismən: tək və ya kompüter idarəli dəstə ilə. **Onlayn və səsli əlaqə yoxdur** |
| 7 | Divar və dəmir deşmə | Var: 12 material, rikoşet, dağılan divarlar |
| 8 | Təpmə və anatomiya | Var: impulsdan iki mərhələli təpmə (qaz, sonra sürgü), orqan və arteriyalar, qan itkisi, zireh, reqdoll |
| 9 | Səslər | Var: 114 real yazı faylı (atəş yaxın/orta/uzaq, dəymə, addım, partlayış), 340 m/s gecikmə, maneə arxasında boğulma, otaq əks-sədası. Su, rikoşet, gilz, radio və dron hələ sintezdir |
| 10 | REB və radio kəşfiyyat | Var: maneə stansiyası, pelenq, düşmənin bizi pelenqləməsi |

## İdarə

| Düymə | İş |
|---|---|
| WASD, Shift, C, Z, Q/E | hərəkət, qaçış, çöməlmə, uzanma, əyilmə |
| Sağ düymə | nişan: saxlayın, və ya bir dəfə basın və nişanda qalsın |
| Təkər | nişanda sıfırlama, başqa vaxt silah dəyişmə |
| R / X / B | daraq dəyiş / güllə növü (adi, zirehdeşən) / avto-tək |
| 1 / 2 / F / G / 3 | tüfəng / tapança / yerdən silah və daraq götür / qumbara / tüstü qumbarası |
| K / J / U | gecə görmə cihazı / istilik kamerası / infraqırmızı lazer və işıq |
| 4 / H / L / T / V / N | partlayıcı yük / yaranı sar / lazer / topçu / dron / pelenq |
| 5-9 | arxamca / dur / ora get / basdır / atəş icazəsi |
| F saxlamaq | REB aparatının yanında stansiyanı söndürür (güllə və ya yüklə dağıtmaq da olar) |
| M, F1, F11, Esc | xəritə, kömək, tam ekran, fasilə (fasilədə 1/2/3 qrafika) |

## Silahlar

M4A1, AKM, M110, AWM, Mosin, P38. Lülədəki patron ayrıca sayılır, yarımçıq daraq atılmır, boş silahda sürgü çəkilir.

## Dəstə rolları

| Rol | Silah | Oyundakı təsiri |
|---|---|---|
| Hücumçu | M4A1 | yaxın döyüş |
| Nişançı | M110 | 300-600 m-dən qoruma |
| Snayper | AWM | uzaq qüllələr |
| Tibbçi | M4A1 | yaralının yanına gedir, qanaxmanı saxlayır |
| Rabitəçi | M4A1 | 15 m yaxında maneəni 10 dB zəiflədir |
| İstehkamçı | AKM | 3 əlavə partlayıcı yük |

## Əsgərlərin davranışı

Hər iki tərəf eyni qayda ilə döyüşür: diksinir, bədəninə yaxın örtük seçir, ora qaçır, gizlənir, kənardan və ya üstdən qısa müddətə çıxıb atır, geri çəkilir, yerini dəyişir.
Dəstə növbə ilə irəliləyir: biri atır, digəri qaçır. Qumbaradan qaçırlar, yaxındakı yoldaşına səslə xəbər verirlər, tibbçi yaralını sarıyır, sıxışdırılan düşmən təslim ola bilər.
Qələbə üçün iki şərt var: döyüşən düşmən qalmamalı və REB stansiyası susdurulmalıdır. Yalnız REB qalanda onun istiqaməti kompasda və xəritədə göstərilir.
Komandir həlak olanda dərhal, huşunu itirəndə isə 4 saniyədən sonra idarə döyüşə yararlı yoldaşa keçir. Yoldaş qalmayıbsa, əməliyyat hesabatla bitir.

## Fizikanın real rəqəmlərlə müqayisəsi

| Ölçü | Oyun | İstinad |
|---|---|---|
| .338 Scenar sürəti, 900 m | 512 m/s | 513 m/s (Lapua kataloqu, 2011) |
| .338 Scenar düşməsi, 1200 m | 13.72 m | 13.72 m (Lapua kataloqu, 2011) |
| M80 polad deşmə, 620 m | 2.9 mm | 3.45 mm (NATO lövhəsi) |
| M4 seriyasının yayılması, ayaq üstə | 14.6 mrad | 14.7 mil (ABŞ ordusu, M16, ADA002556) |
| M4 seriyasının yayılması, uzanaraq | 10.6 mrad | 10.2 mil (eyni mənbə) |
| 155 mm maksimal məsafə | 14.6 km | 14.6 km (əmsal bu rəqəmə uyğunlaşdırılıb) |

Kataloqda məsafə sütunları oxunaqlı çıxarılmamışdı, 0-1500 m bölgüsü sürət və düşmənin birgə uyğunluğundan müəyyən edilib.
Seriya yayılmasında qundağın yay tezliyi və qolu bu iki rəqəmə uyğunlaşdırılıb. Mənbədən yalnız xülasə oxunub: seriyanın 3 güllə olması bizim fərziyyəmizdir. AKM üçün ölçülmüş rəqəm tapılmayıb (oyunda ayaq üstə 21-23 mrad).
Kərpic, beton, taxta, qum və toxuma əmsalları təxminidir, ayrıca mənbə ilə yoxlanmayıb.

## Fayllar (`cpp/src`)

`balistika` uçuş, `maneler` deşmə, `gulle_sistemi` güllələr, `beden` anatomiya, `govde` skelet, `topcu` artilleriya və partlayış,
`reb` radio, `esger` süni intellekt, `oyuncu` idarə, `xerite` ərazi, `plan` müzakirə otağı, `deste_ekran` dəstə bölməsi, `silah_model` silahlar, `tutus` və `skelet` əllər və bədən, `muhit` ot və ağaclar, `esas` oyunun axını,
`hava` vaxt, hava və lampalar, `gece` gecə vasitələri, `tustu` tüstü və alov, `ekran_fx` göz və kamera effektləri, `ayar` qrafika keyfiyyəti,
`umumi` ortaq alətlər (coroutine, vektor köməkçiləri), `sinaq` və `sinaq_foto` avtomatik sınaqlar, `cedvel_sinagi` fizika cədvəlinin yoxlanması, `qeydiyyat` siniflərin Godot-a tanıdılması.

## Növbəti mərhələlər

1. Onlayn 2-5 nəfər və məsafəyə, maneəyə tabe olan səsli radio
2. Dəniz: gəmi, desant qayığı, gəmi topu
3. Vertolyot və təyyarə dəstəyi
4. İnsan səsi ilə əmrlər və qışqırıqlar, üz mimikası, daha çox xəritə və silah

## Xarici materialların mənbəyi

- Əsgər modelləri və hərəkət yazıları: Microsoft Rocketbox (MIT lisenziyası)
- Teksturalar, bitkilər, daşlar, əşyalar, səma: Poly Haven (CC0). Səhər, qürub, yağış və gecə göyləri: `kloppenheim_06_puresky`, `belfast_sunset_puresky`, `overcast_soil_puresky`, `kloppenheim_02_puresky`
- Əlavə hərəkətlər: [Universal Animation Library](https://opengameart.org/content/universal-animation-library) və [2](https://opengameart.org/content/universal-animation-library-2), Quaternius (CC0)
- Tüfənglə yeriş, qaçış, çömbələrək yeriş və zərbə hərəkətləri: Unreal Engine 5.9-un öz nümunə faylları (Epic Games, yalnız Unreal oyununun içində istifadə olunur). GitHub-a göndərilmir, `unreal/hazirla.sh mocap` onları quraşdırılmış mühərrikdən götürür
- Atəş səsləri: [The Free Firearm Sound Library](https://opengameart.org/content/the-free-firearm-sound-library) (CC0)
- Addım və dəymə səsləri: [addımlar](https://opengameart.org/content/different-steps-on-wood-stone-leaves-gravel-and-mud), [metal və taxta](https://opengameart.org/content/100-cc0-metal-and-wood-sfx), [sınma və düşmə](https://opengameart.org/content/75-cc0-breaking-falling-hit-sfx) (CC0)
- Şuşa xəritəsi, küknarlar, kollar, qayalar, daş divarlar: Poly Haven (CC0), siyahı `unreal/xam/ph2.py` və `unreal/xam/tebiet.py` fayllarındadır
- İnternet otağının kanalı: [cloudflared](https://github.com/cloudflare/cloudflared) (Apache 2.0), paketin içində gedir
- M4A1, AKM, M110, AWM, yük maşını: bu layihədə Blender skriptləri ilə qurulub (`xam/skript`)

## Unreal Engine

`./unreal_qur.sh` Epic-in saytından yüklənmiş Linux arxivini tapır, boş yeri yoxlayır, qoşulmuş diskdəki `UnrealEngine` qovluğuna açır (sistem diski boş qalsın deyə) və redaktoru başladır. Arxivi https://www.unrealengine.com/linux səhifəsindən Epic hesabı ilə yükləmək lazımdır. Arxiv qoşulmuş başqa diskdə də ola bilər; açılma bir neçə prosesdə gedir və sonda fayl sayı yoxlanır. Unreal quraşdırılıbsa, skript yalnız redaktoru sınaq layihəsi ilə açır.

### Unreal versiyası (`unreal/`)

`unreal` qovluğu `/media/tural/D/UnrealLayihe`-yə keçiddir: layihə, keş, şəkillər və hazır paket yalnız D diskindədir. Bütün məntiq C++-dadır (`unreal/Taktiki/Source/Taktiki`).

**Oyunu başlatmaq:** proqramlar menyusunda "Taktiki Oyun" və ya `./unreal/basla.sh`. Bu, hazır paketdir (`unreal/paket/Linux`), Unreal redaktoru lazım deyil. Kod dəyişəndən sonra paket `unreal/paketle.sh` ilə yenilənir (3-4 dəqiqə). Jurnal: `unreal/paket/Linux/Taktiki/Saved/Logs/Taktiki.log`.

**Dosta vermək üçün:** `unreal/buraxilis/Taktiki-Linux.tar.gz` arxivini göndərin. İçində oyun, kanal proqramı və qısa təlimat (`OXU.txt`) var. Arxiv iki əmrlə yenilənir: `unreal/paketle.sh Shipping`, sonra `unreal/dosta.sh`. Bu variant jurnal yazmır və yalnız Linux üçündür.

İlk açılışda qrafika özü qurulur: tam ekran, "Yüksək" keyfiyyət, daxili ayırdetmə 77%. RTX 4050 noutbukda hazır paketin 1920×1080-də ölçülən orta kadr sürəti (35 saniyəlik döyüş, ən uzun kadr 23 ms, 1 yanvar 2027-də yeni təbiətlə ölçülüb; komanda döyüşü sətri köhnə ölçmədir):

| Yer | Yüksək | Ən yüksək |
|---|---|---|
| Şuşa | 96 FPS | ölçülməyib |
| Karvan | 76 FPS | ölçülməyib |
| Şimşək | 90 FPS | ölçülməyib |
| Qala (yağış) | 102 FPS | ölçülməyib |
| Girov (gecə, gecə görmə ilə) | 85 FPS | ölçülməyib |
| Kənd, 12 nəfərlik komanda döyüşü | 106 FPS | 73 FPS |

Hazır əməliyyatlar: yeddi əməliyyat, dörd xəritə (Baza, Kənd, Körpü, Şuşa):

| Əməliyyat | Yer, vaxt | Vəzifə |
|---|---|---|
| Sükut | Baza, gecə | tək, səssiz: maneə stansiyasını sıradan çıxar, geri çəkil |
| Girov | Kənd, gecə | dəstə ilə girovu tap və çıxar |
| Karvan | Körpü, dumanlı səhər | yük karvanını dayandır, sənədi götür |
| Ovçu | Körpü, gündüz | uzaqdan komandiri vur |
| Qala | Kənd, yağış | dörd dalğanı dəf et |
| Şimşək | Baza, qürub | bazaya hücum, anbarları partlat |
| Şuşa | Şuşa, dumanlı səhər | Vətən müharibəsi, 2020: qayaya dırmaş, səngərləri keç, sursat və yanacağı partlat, meydanda üç dalğanı dəf et, bayrağı qaldır |

### Qarabağ: planla və döyüş

Əsas menyuda birinci düymə. Bütün Qarabağ və ətrafı (184 × 184 km) real relyefi, çayları, yolları, kəndləri və meşələri ilə oyunun içindədir. Hər yerdə döyüş qurmaq olur.

**1. Xəritə.** Narıncı nişanlar 16 hazır əməliyyatdır (Füzuli, Cəbrayıl, Xudafərin, Zəngilan, Qubadlı, Laçın, Hadrut, Şuşa, Daşaltı, Xocavənd, Ağdam, Xocalı, Suqovuşan, Talış, Kəlbəcər, Mincivan). Xəritənin başqa yerinə basanda öz əməliyyatın qurulur. Əməliyyatın növü (**hücum** və ya **kəşfiyyat: gizli sızma**), günün vaxtı və düşmənin gücü seçilir. Qüvvələrin sayı və düşmənin yerləşməsi uydurmadır, tarixi döyüşlərin eyni deyil.

**2. Planlama.** Ərazi üçölçülü görünür, kəşfiyyatın tapdığı düşmən qırmızı ilə göstərilir (hamısı tapılmır). Qərargah 10 variantı simulyasiyada yoxlayıb ən yaxşısını təklif edir, onu dəyişmək olar.

| Qüvvə | Xal | Nə edir |
|---|---|---|
| Sənin dəstən | 0 | sən və dörd döyüşçü: piyada, helikopterlə və ya paraşütlə |
| Piyada manqası | 2 | altı əsgər, pulemyot və qumbaraatan: piyada, helikopterlə və ya paraşütlə |
| Tank | 4 | göstərilən mövqeyə qədər gedir, düşmənin texnikasını və atəş nöqtələrini vurur. İçinə minmək olar |
| Piyada döyüş maşını | 3 | 30 mm top, piyadaya yaxın dəstək. İçinə minmək olar |
| Mi-24 cütü | 4 | raket və top, bir neçə gediş |
| Su-25 | 4 | iki bomba gedişi |
| Zərbə PUA-sı | 4 | uzaqdakı haubitsanı, zeniti və tankı dəqiq vurur |
| Topçu zərbəsi | 1 | 152 mm-lik batareyadan altı mərmi, uçuş 10-15 saniyə |
| Reaktiv artilleriya | 3 | iyirmi raketlik yaylım, böyük sahəni tutur. Hədəfdən 200 m aralı dur |

Büdcə 20 xaldır, güclü düşmənə qarşı 27.

Aşağıdakı lövhədə **öz silahını** seçirsən ("Silah seç"), onu döyüşdə I ilə və ya fasilədə "Silahı dəyiş" ilə də dəyişmək olur. Sağdakı lövhədə **döyüşə hansı bölmədə başlayacağını** seçirsən: komandir, artilleriya, reaktiv artilleriya, Mi-24, Su-25 və ya PUA.

| Hərəkət | İş |
|---|---|
| nöqtəni sürüklə | başlanğıcı, dönüşü və ya hədəfi dəyiş. Yol relyefə, çaya, binaya və düşmənin görüşünə görə özü tapılır |
| seçilmiş yolun üstünü çək | yeni dönüş nöqtəsi |
| sağ düymə nöqtədə | dönüş nöqtəsini sil |
| sağ düymə boş yerdə, Q / E | kameranı fırlat |
| W A S D, təkər | kameranı gəzdir, yaxınlaşdır |
| F | bütün planı kadra sığdır |
| siyahıda − / + | başlama vaxtı, 10 saniyə addımla |
| Delete | seçilmiş qüvvəni çıxar |
| Boşluq | simulyasiyanı oynat, dayandır |

**3. Simulyasiya.** Hər dəyişiklikdən sonra döyüş arxa planda 240 dəfə hesablanır: uğur ehtimalı, gözlənilən itki, müddət və qərargahın qeydləri çıxır. "Simulyasiyaya bax" ən tipik gedişi xəritədə vaxt xətti ilə göstərir. Ehtimal təxminidir: real döyüş sənin hərəkətindən asılıdır. Qərargahın dəyişilməmiş planı 16 yerdə orta hesabla zəif düşmənə qarşı 92%, ortaya qarşı 60%, güclüyə qarşı 33% uğur verir (2 yanvar 2027, `hesab` sınağı).

**4. Döyüş.** Qüvvələr plandakı vaxtda hərəkətə başlayır. Məntəqəni tutandan sonra əks-hücumu dəf etmək və bayrağı qaldırmaq lazımdır. Fasilədə və sonda "Planı dəyiş" həmin planla planlama otağına qaytarır.

| Düymə | İş |
|---|---|
| F | tanka, maşına, helikopterə min və düş; təyyarədə yaşıl işıqda atıl; paraşütü aç |
| N, sonra 1-7, sonra N | dəstək çağır: topçu, Su-25, PUA, Mi-24, Qrad, minaatan, TOS-1A (plandan qalanlar) |
| 5 | səkkizqat durbin: məsafə, istiqamət, bucaq bölgüləri. Durbinlə baxıb N ilə artilleriya çağırmaq olur |
| M | taktiki xəritə: planın yolları, bizim texnika, aviasiya, görünən düşmən, zərbə zonaları |
| O | yuxarı sağdakı kompas-xəritənin miqyası |
| I | silahxana: əsas silah və tapança (oyun dayanır, patronun payı saxlanır) |
| Tab | bölmə seç: artilleriya, reaktiv artilleriya, Mi-24, Su-25, PUA, yenə komandir |

**Kompas-xəritə** yuxarı sağda dairədir. Baxdığın tərəf həmişə yuxarıdadır, haşiyədə cəhətlər (Şm, Ş, C, Q) fırlanır. Yaşıl bizimkilər, qırmızı görünən düşmən, sarı romb vəzifə, dairələr zərbə zonalarıdır.

**Öz atəşimizdən xəbərdarlıq.** Artilleriya, raket, bomba və PUA atəş açan kimi ekranın yuxarısında onun vaxtı və məsafəsi yazılır, zona yerdə və xəritədə dairə ilə göstərilir. Zonanın içindəsənsə, qırmızı "ZƏRBƏ ZONASI: QAÇ!" lövhəsi, sirena, qalan saniyə və çıxış istiqaməti görünür. Dəstən və maşınlar zonadan özləri çıxır. Özünə çox yaxın yerə atəş istəyəndə oyun ikinci təsdiq istəyir.

**Başqa bölmədə döyüş.** Tab ilə keçəndə dəstən planı özü davam etdirir: irəliləyir, yeri tutur, bayrağı qaldırır. Dəstə itirilsə, üç dəfəyə qədər altı nəfərlik ehtiyat dəstə gəlir. Onlar da itsə, iki dəqiqə ərzində komandirə qayıtmaq lazımdır, yoxsa əməliyyat uğursuz bitir. Texnikanı və gəmini itirəndə komandirə qayıdırsan.

| Bölmə | İdarə |
|---|---|
| Artilleriya: 2S12 minaatan, D-30, 2S1, 2S3 | siçan və W A S D müşahidə dronu, **Q / E batareyanı seç**, 1 / 2 / 3 qəlpəli, tüstü, işıq mərmisi, sol düymə yaylım, **sağ düymə sınaq mərmisi, G atəş rejimi, R mövqeni dəyiş, C mərminin ardınca bax**, T tapşırığa bax, V silahların yanından bax |
| Reaktiv artilleriya: BM-21 Qrad, TOS-1A, Smerç | eynidir, 1 / 2 / 3 yaylımdakı raketlərin sayı |
| Mi-24 | siçan istiqamət, W S A D, Boşluq / Ctrl hündürlük, sağ düymə nişangah, 1 top, 2 S-8, 3 idarə olunan raket, G istilik tələsi |
| Su-25 | siçan istiqamət, W S sürət, 1 top, 2 raket, 3 bomba (düşəcəyi yer ekranda görünür), G istilik tələsi |
| PUA | siçan kamera, W A S D dövrənin yeri, təkər yaxınlaşdırma, J istilik kamerası, sol düymə idarə olunan bomba |

**Artilleriya necə işləyir**

- **Uçuş.** Hər mərmi və raket havanın müqaviməti ilə öz trayektoriyasını uçur, dağa dəyə bilər. Batareya doldurmanı və bucağı özü seçir ki, mərmi dağın üstündən aşsın. Raketin mühərriki yanır, arxasınca tüstü izi qalır.
- **Düzəliş.** Yeni hədəfə ilk atış bir az yan düşür. Sınaq mərmisi at (sağ düymə), müşahidəçi "40 m yaxın, 15 m sola" kimi düzəliş deyir, sonra yaylım dəqiq düşür. Komandirin N ilə çağırdığı atəş də belə gedir.
- **Atəş rejimləri (G).** Yaylım; dörd yaylım ardıcıl; **eyni anda düşmə** (bir silahın mərmiləri müxtəlif bucaqla atılıb birlikdə düşür); tək sınaq mərmisi.
- **Aşkarlanma.** Atdıqca mövqe aşkarlanır (siyahıdakı zolaq). Dolanda düşmən əks-batareya zərbəsi göndərir, xəbərdarlıq və qalan vaxt yazılır. **R** basıb ikinci mövqeyə keç: özüyeriyənlər tez yığılır, D-30 və minaatanı yük maşını aparır. Düşmənin özüyeriyənləri də atəşdən sonra yerini dəyişir.
- **Tapşırıqlar.** Döyüşün gedişindən tapşırıq gəlir: düşmən batareyasını sustur, zirehli texnikanı vur, atəş nöqtəsini bas, tüstü pərdəsi qoy, gecə işıqlandır, əks-hücumun qabağını kəs. Yerinə yetirəndə sursat verilir.
- **Texnikaya təsiri.** Qəlpələr radarı, lüləni, raketləri və yüngül zirehi zədələyir, yaxına düşən mərmi qurğunu birbaşa dəymədən də sıradan çıxarır.

Sistemlərin çəkisi, mərminin kütləsi və atəş sürəti açıq mənbələrdəki göstəricilərə yaxındır. Mövqelər döyüş sahəsinin yaxınlığında (1-3,5 km) yerləşir, doldurma, yığılma və açılma vaxtı oyun üçün qısaldılıb.

| Sistem | Mərmi | Oyundakı batareya |
|---|---|---|
| 2S12 minaatan | 120 mm | 3 minaatan |
| D-30 haubitsa | 122 mm | 3 haubitsa, qoşqulu |
| 2S1 Qvozdika | 122 mm | 3 özüyeriyən |
| 2S3 Akatsiya | 152 mm | 2 özüyeriyən |
| BM-21 Qrad | 122 mm raket | 2 qurğu, 40 raket |
| TOS-1A | 220 mm, termobarik | 1 qurğu, 24 raket |
| Smerç | 300 mm raket | 1 qurğu, 12 raket |

**Binalar dağılır (Qarabağ xəritəsi).** Qumbara, mərmi, bomba və partlayıcı yük evi əvvəl zədələyir (divar və dam uçur, dəlikdən görmək və atmaq olur), sonra uçurur: toz buludu qalxır, yerində xaraba qalır. İçindəkilər uçqunun altında qalır. Köhnə xəritələrdə (Baza, Kənd, Körpü, Şuşa) binalar hələ dağılmır.

### Kəşfiyyat dəstəsinin sızması

Əsas menyuda ikinci düymədir, planlama xəritəsindəki "Əməliyyatın növü" ilə də dəyişir. 16 yerin hamısında və öz seçdiyin nöqtədə işləyir. Dörd nəfərsiniz, silahlar səsboğuculudur, adətən gecədir. Məqsəd yeri tutmaq deyil: görünmədən girib üç qurğunu (zenit kompleksi, top, reaktiv qurğu) sıradan çıxarmaq və sənədləri götürməkdir.

1. **Müşahidə nöqtəsinə çıx.** Planlamada yolu çəkib dəyişmək olur, solda aşkarlanma ehtimalı hesablanır.
2. **Qurğuları tap.** Yerləri dəqiq bilinmir. Durbini (5) və ya dronu (V) üstündə saxla: nişanlanır, koordinat topçuya gedir.
3. **Sıradan çıxar.** Qurğuya yük qoy (4), uzaqlaş, partlat (B). Nişanlanmış hədəfə artilleriya da çağırmaq olur (N): sınaq mərmisi lazım olmur.
4. **Sənədləri götür**, qərargah maşınının yanındadır.
5. **Çıxış nöqtəsinə çəkil**, helikopter enib götürür.

| Yuxarıdakı yazı | Nə baş verir |
|---|---|
| Görünmürsən | qarovul öz işindədir |
| Şübhələnirlər | səs eşidiblər və ya nəsə görüblər, yoxlayırlar |
| Radio ilə xəbər verir | səni və ya cəsədi gördülər. 7-9 saniyə var: onları sustursan, xəbər getmir |
| Həyəcan | axtarış dəstəsi çıxır, gecə işıq raketi atılır, gördükləri yerə artilleriya vurur |
| Səni axtarırlar | izi itiriblər. Bir müddət görünməsən, axtarış dayanır |

Ekranın ortasındakı qövs kimin səni seçdiyini göstərir: dolanda görünürsən. Çömbəlmək, uzanmaq, yavaş getmək və qaranlıq kömək edir. Dəstə atəşi saxlayır, hərə özünə ayrıca hədəf götürür və **sən atanda eyni anda atır**. F9 sərbəst atəş icazəsidir. Ulduz üçün qurğular vurulana qədər həyəcan qalxmamalıdır: yükün partlayışı sayılmır, görünmək sayılır.

Topçunun və PUA-nın sursatı qurtaranda arxadan yenisi gəlir. Helikopter və təyyarə sursatı arxa zonaya uçub doldurur.

Texnikanın içində: W A S D sür, Boşluq əyləc, siçan qüllə, sağ düymə nişangah, təkər böyütmə, 1 / 2 / 3 mərmi növü, sol düymə top, E pulemyot, G tüstü pərdəsi, F düş. Düymələrin siyahısı F1-də maşına görə dəyişir.

Hələlik bu rejim tək oyunçu üçündür, onlayn deyil.

**Ərazinin mənbələri** (hazırlayan skriptlər: `unreal/xam/qarabag`, ardıcıllıq: `yukle.sh`, `peyk.py`, `peyk2.py`, `osm.py`, `qur.py`):

- Relyef: SRTM 1 arc-second, NASA / USGS (ictimai mülkiyyət)
- Meşə, əkin, su, yaşayış yerləri: © ESA WorldCover project 2021, contains modified Copernicus Sentinel data (2021) processed by ESA WorldCover consortium (CC BY 4.0)
- Yerin rəngi: ESA WorldCover Sentinel-2 mozaikası, contains modified Copernicus Sentinel data 2021 (CC BY 4.0)
- Yollar, çaylar, binalar, yer adları: © OpenStreetMap iştirakçıları ([ODbL](https://www.openstreetmap.org/copyright)). Çevrilmiş məlumat `unreal/Taktiki/Content/Qarabag/vektor.bin` faylındadır və ODbL şərtləri ilə verilir
- Tank, maşın, helikopter və təyyarə modelləri bu layihədə Blender skriptləri ilə qurulub (`unreal/xam/texnika`)

Onlayn oyun (əsas menyu → Onlayn oyun):

- **Birgə əməliyyat** (2-4 oyunçu): yeddi əməliyyatın hamısı, həlak olan 20 saniyədən sonra qayıdır.
- **Komanda döyüşü** (2-12 oyunçu): dörd meydan, 40 xal və ya 12 dəqiqə. Boş yerləri kompüter döyüşçüləri doldurur.
- **İnternetdən, kodla:** otaq açan "Kod al" basır, çıxan kodu dostuna göndərir, dostu onu "Kodla və ya ünvanla qoşul" sahəsinə yazır. Routerdə heç nə açmaq lazım deyil. Kod oyun açıq olduğu müddətdə işləyir, fasilə menyusunda da görünür.
- Eyni şəbəkədə otaq siyahıda özü görünür, kod lazım deyil.
- Hər iki kompüterdə oyunun eyni yığımı olmalıdır.
- Firewall işləyirsə: `sudo ufw allow 7777/udp` və `sudo ufw allow 47777/udp`.

| Skript | Nə edir |
|---|---|
| `unreal/basla.sh` | Hazır oyunu (paketi) başladır |
| `unreal/oyna.sh` | Oyunu Unreal mühərriki ilə, son yığılmış kodla başladır (paketləmədən yoxlamaq üçün) |
| `unreal/yig.sh` | C++ kodunu yığır |
| `unreal/paketle.sh [Shipping]` | Mühərriksiz açılan müstəqil oyun hazırlayır: `unreal/paket/Linux`, `Shipping` ilə `unreal/buraxilis/Linux` |
| `unreal/fps.sh <saniyə> "<ssenari> <keyfiyyət 0-3> <daxili %>" ...` | Paketin kadr sürətini pəncərəsiz ölçür |
| `unreal/hazirla.sh material,model,xerite` | Mərhələləri yenidən hazırlayır: `tekstur,material,model,tebiet,bayraq,silah,esger,oz,beden,mocap,ses,plan,xerite`. Bir xəritə üçün: `xerite -Xerite=Susa`. `mocap` mühərrikin nümunə fayllarındakı aktyor hərəkətlərini əsgərin skeletinə köçürür (`Content/Mocap`), `oz` oyunçunun aşağı baxanda gördüyü gövdəni hazırlayır |
| `unreal/sina.sh <sınaq> [saniyə] [açarlar]` | Avtomatik yoxlama: `foto doyus olum giris silah gez yol plan menyu vitrin dronatesi hereket ozum axin`. `ozum` öz gözündən hərəkətin seriya şəkillərini çəkir (aşağı baxış, başlama, qaçış, dayanma). `yol` nöqtələr arasında yolun açıq olduğunu yoxlayır: `"-Yol=x,z;x,z"`. Şəkillər `unreal/Taktiki/Saved/Sinaq`, nəticə `unreal/log/sinaq_*.log` |
| `unreal/ardicil.sh "<mərhələlər\|yox>" "<sınaq> <saniyə> [açarlar]" ...` | Bir neçə yoxlama arxa planda ardıcıl. Yekun: `unreal/log/ardicil.log`. Dayandırmaq: `systemctl --user stop sinaq` |
| `unreal/yeris.sh [yan\|on\|arxa] [-Hal=yan_sag+don] [-Model=m03] [-SilahAd=AK-74M]` | Əsgərin 24 hərəkətini kənardan göstərir (yeriş, qaçış, yana, geri, çömbəlmə, başlama, dayanma, dönmə, zərbə, yıxılma): hər birinə 8 şəkil və yerə basan ayağın sürüşməsi (sm/s). Şəkillər `Saved/Sinaq/yeris`, nəticə `unreal/log/yeris_<tərəf>.log` |
| `unreal/zerbe.sh` | Oyunçuya əsl güllə dəyir (bud, baldır, onurğa, bazu, zireh, ağciyər, baş, qan itkisi, dronda ikən), sonra əsl düymələrlə yerimə, atəş, sarğı və qaçış yoxlanır. 10 hal, 1 dəqiqə, nəticə `unreal/log/zerbe.log` |
| `unreal/olumlu.sh <saniyə> <ssenari> ...` | Bot ölümlü oyunçu ilə döyüşür. Nəticə `unreal/log/olumlu.log` |
| `unreal/cihaz.sh <ssenari> ...` | Termal kamera, lazer, dron, xəritə, topçu və işıq raketini əsl düymələrlə yoxlayır, görüntünün özünü də ölçür. Sonda `NƏTİCƏ: YAXŞI` yazılmalıdır |
| `unreal/bolme.sh <hissələr>` | Bölmələrin, kompas-xəritənin, zərbə xəbərdarlığının və silah dəyişmənin sınağı: 1 piyada, 2 artilleriya, 3 reaktiv, 4 Mi-24, 5 Su-25, 6 PUA, 7 qayıdış, 8 bütün döyüş bir bölmədən (`-Rol=1`-`5`), 9 artilleriyada düzəliş, mərmi kamerası, eyni anda düşmə və yerdəyişmə. `SAKIT=1` şəkilsiz işləyir. Sonda `səhv 0` yazılmalıdır |
| `unreal/paralel.sh <saniyə> <ssenari> ...` | Əməliyyatları şəkilsiz, üç-üç eyni vaxtda başdan-axıra oynadır. `CELD=1` ilə oyun vaxtı kompüterin gücü çatdığı qədər sürətli gedir. Yekun: `unreal/log/paralel.log` |
| `unreal/sina.sh planla 100 -Ssenari=qarabag_plan -Yer=0` | Planlama otağı başdan-axıra: xəritə, plan, əsl siçanla sürükləmə, simulyasiya, helikopter desantı, döyüşə keçid. `meydan 200 -Ssenari=qarabag_0 -Bolme=123456789` texnika, aviasiya və desantın şəkilləri, `-Bolme=B` binaların dağılması, `hesab 60 -Ssenari=qarabag_plan` 16 yerin simulyasiya cədvəli. `planla` ilə `-Kesf`: kəşfiyyat əməliyyatının planı |
| `unreal/sina.sh nisan 400 -Ssenari=qarabag_0 -Silahlar=AWM,SVD -Atis=4` | Nişanın dəqiqliyi: xaç 50-1000 m-dəki hədəfin üstünə qoyulur, atılır, güllənin xaçdan nə qədər kənara düşdüyü cədvəldə yazılır. `-Silahlar=hami` bütün silahlar, `-Suretli` gedən hədəf, `-Ortuk` qabaqda alçaq divar, `-Termal` istilik kamerası, `-NisRejim=2` əl ilə sıfırlama, `-Tank` və `-Pdm` texnikanın topu. Sonda `NİŞAN NƏTİCƏ: YAXŞI` |
| `unreal/sina.sh derinlik 240 -Ssenari=qarabag_0 -Say=500` | Görünən ilə güllənin yolu eynidirmi: təsadüfi istiqamətlərdə ekranın dərinliyi güllənin dayandığı yerlə tutuşdurulur. `GÖRÜNMƏZ MANEƏ` sətri gülləni boş yerdə saxlayan modelin adını göstərir. Xəritəyə yeni model qoyulanda işlədin (ekran kartı lazımdır) |
| `unreal/sina.sh sizma 400 -Ssenari=qarabag_kesf_0` | Kəşfiyyat əməliyyatı əvvəldən axıra: nişanlama, qarovulun görməsi və susdurulması, yük, artilleriya, sənədlər, helikopterlə çıxış. Sonda `səhv 0` yazılmalıdır. `SAKIT=1 LOGAD=ad` ekran kartı olmadan və ayrıca log faylı ilə işlədir, `-benchmark -fps=40` sürətləndirir |
| `unreal/sina.sh sizma 60 -Ssenari=qarabag_kesf_0 -Yerler` | 16 kəndin hamısında qurğuların və müşahidə nöqtəsinin yerləşməsi: yalnız hesab, `görünən qurğu 111` üçünün də göründüyünü bildirir |
| `unreal/internet.sh <saniyə> <ssenari> <1\|2> [-KanalRele]` | İnternet otağının sınağı: biri kod alır, o biri kodla qoşulur. `-KanalRele` birbaşa yolu bağlayır, `YERLI=29990` Cloudflare olmadan yoxlayır, `PAKET=1` hazır paketi yoxlayır. Cloudflare bir ünvandan qısa müddətdə çox otaq açmağa icazə vermir, ona görə arada 15 dəqiqə gözləyin |
| `unreal/dosta.sh` | Dosta göndəriləcək arxivi hazırlayır: `unreal/buraxilis/Taktiki-Linux.tar.gz` |
| `unreal/cut_arxa.sh <saniyə> <ssenari> <1\|2>` | Şəbəkə yoxlaması: iki proqram, biri otaq açır, o biri qoşulur. Nəticə: `unreal/cut_bax.sh`. `PAKET=1` ilə hazır paket yoxlanır |

Xəritə dəyişəndən sonra `yol` sınağı ilə qapıların və cığırların açıq qaldığını yoxlayın (`-YolXerite` nöqtənin ətrafını çəkir). Yol şəbəkəsinin dəqiqliyi `DefaultEngine.ini`-də `NavMeshResolutionParams` ilə verilir, köhnə `CellSize` açarını mühərrik oxumur. Hava şəkilləri yenilənəndə: `EN=3640 HUND=2048 unreal/sina.sh plan 16 -Ssenari=susa` (Kənd üçün `qala`, Körpü üçün `karvan`, Baza üçün `simsek`), sonra `unreal/hazirla.sh plan`.

`axin` sınağı oyunu əsl oyunçu kimi keçir: menyuda düymələri siçanla basır, hər əməliyyatı açır, yeriyir, fasilə edir, menyuya qayıdır, otaq açır. Paket dosta verilməmişdən və ya GitHub-a göndərilməmişdən əvvəl hazır oyunda da işə salınmalıdır: `./unreal/basla.sh -RenderOffscreen -windowed -Sinaq=axin -UserDir=/tmp/axin_u -unattended -stdout -FullStdOutLogOutput` (`-UserDir` oyunçunun öz ulduzlarına və silah seçiminə toxunmamaq üçündür), sonda `AXIN NƏTİCƏ: YAXŞI` yazılmalıdır.

**GitHub:** https://github.com/turalaliyev-az/taktiki_oyun. Dəyişiklikləri göndərmək: `./github.sh "nə dəyişdi"`. Mühərrik, yığım nəticələri və xam materiallar göndərilmir, siyahı `.gitignore` fayllarındadır.

Yoxlamalar pəncərəsiz işləyir, ekrana heç nə çıxmır. Görmək üçün `sina.sh`-ə `-Pencere`, kadr sürətini təmiz ölçmək üçün `-Sekilsiz` əlavə edin.

Hərəkət: W A S D yerimək, Shift qaçmaq (nişanda nəfəs tutmaq), Alt (saxla) səssiz addım, C çömbəlmək, Ctrl (saxla) çömbəlmək, Z uzanmaq, Q/E əyilmək, Boşluq tullanmaq. Maneənin qabağında Boşluq onun üstündən aşır və ya üstünə dırmaşır. Qaçarkən C yerlə sürüşmək, qaçarkən Z özünü yerə atmaqdır.

Hərəkətin qaydaları:
- **Ətalət.** Silah ağır olduqca sürət yığmaq, istiqamət dəyişmək və dayanmaq çox vaxt aparır. Yana gedən 15%, geri gedən 30% yavaşdır. Yerindən tərpənəndə baş və silah geri qalır, dayananda irəli gedir.
- **Silahın sabitliyi.** Qaçandan və ya kəskin dönəndən sonra nişan bir az vaxta sakitləşir, pulemyotda avtomatdan gec.
- **Addım.** Səs, kameranın yellənməsi və görünən ayaqlar eyni andadır. Yerə basan ayaq yerindən tərpənmir.
- **Əsgərlər.** Səkkiz istiqamətdə aktyor yazısı ilə yeriyir və qaçır, güllə dəyəndə səksənir, hündürdən enəndə dizlərini bükür. Ölən adamın əzələsi dərhal boşalmır: dizlər bükülür, qaçan adam irəli yıxılır, başından vurulan dərhal düşür.

Atəşin qaydaları:
- **Xaç haradadırsa, güllə oradadır.** Optikada xaç, qırmızı nöqtə, arpacıq və termal görüntü eyni xəttdən hesablanır. Silahın titrəməsi və təpməsi gizli deyil, xaçın özündə görünür.
- **Hesablayıcı** (Ayarlar, "Nişan hesablayıcısı"). *Tam*: məsafə, yoxuş, külək və hədəfin hərəkəti özü hesablanır, xaçı hədəfin üstünə qoymaq kifayətdir. *Məsafə və külək*: gedən hədəfin qabağına özünüz nişan alırsınız, dairə yerini göstərir. *Əl ilə*: təkərlə sıfırlama, küləyi özünüz nəzərə alırsınız.
- **Zirehə dəyən güllə** sarı nişan və "zireh" yazısı ilə bildirilir: hədəfə dəyib, amma deşməyib.
- **Yarpaq** düşmənin görüşünü bağlayır, gülləni saxlamır. Ağacın gövdəsi saxlayır.

Qalan düymələr: sol düymə atəş, sağ düymə nişan, R daraq, X atəş rejimi, 1/2 silah, G qumbara, 3 tüstü, 4 yük, B partlat, 5 durbin, L məsafəölçən, K gecə görmə, J istilik kamerası, U lazer, V dron, N topçu atəşi, M taktiki xəritə, H sarğı, F istifadə, F5-F9 dəstə əmrləri, F1 kömək, F3 FPS, Esc menyu. Onlayn: T (saxla) mikrofon, Enter hamıya yaz, Y komandaya yaz, Tab hesab.

### İnternet otağı necə işləyir (`Kanal.cpp`)

1. "Kod al" basanda oyun `cloudflared` proqramını başladır. O, Cloudflare-in pulsuz xidmətində təsadüfi adlı ünvan açır. Kod həmin adın özüdür, hesab lazım deyil.
2. Dostun oyunu bu koda şifrəli (TLS) qoşulur və iki kompüter öz internet ünvanlarını bir-birinə verir.
3. Hər ikisi eyni anda bir-birinə paket göndərir, routerlər yolu açır və oyun birbaşa (UDP) gedir. Bu alınmasa, oyun Cloudflare kanalından keçir: gecikmə artır (ölçülən təxminən 170 ms), amma oynamaq olur.
4. Oyun bağlananda ünvan itir, növbəti dəfə kod başqa olur.

Kodu bilən hər kəs otağa girə bilər, ona görə onu yalnız dostunuza göndərin. Birbaşa bağlantıda iki kompüter bir-birinin internet ünvanını görür. Pulsuz xidmətə Cloudflare zəmanət vermir: kod alınmasa, 10-15 dəqiqə gözləmək lazımdır.

### Yaralanma (Unreal)

- Yara oyunçunu yavaşladır, amma yerində dondurmur. Ekranın ortasında hansı yerdən yaralandığın və nə etməli olduğun yazılır.
- **H** basılı (yara başına 3.5 saniyə): yaranı sarıyır. Yaxındakı tibbçi də özü gəlib sarıyır.
- Ayaqdan, çanaqdan və ya onurğadan vurulan axsayır (1.4 m/s), qaça və tullana bilmir. Sarınandan təxminən 10 saniyə sonra yenidən qaçır.
- Qan 2.9 litrdən aşağı düşəndə huşunu itirir: ekran qaralır, düşmən ona atmır. 60 m-də ayaq üstə yoldaş varsa, 5 saniyəyə yaranı sarıyıb ayıldır (bir canda 2 dəfə). Yoxdursa, 5 saniyədən sonra həlak olur.
- Baş, ürək və boyun fəqərələri zədələri ölümcüldür. Sarınandan sonra qan yavaş-yavaş bərpa olunur.

### Kəşfiyyat və dəstək vasitələri (Unreal)

| Düymə | Vasitə | Necə işləyir |
|---|---|---|
| J | istilik kamerası | isti cisimlər ağ görünür: insan, mühərrik, alov, atılmış silahın lüləsi. Adi tüstünün arxasını göstərir, divarın arxasını göstərmir. Dronda da işləyir |
| U | lazer nişangah | birinci basış qırmızı lazer, gecə ikinci basış infraqırmızı lazer (yalnız gecə cihazı ilə görünür), sonra sönür. Gecə lazeri yandıranı düşmən daha asan görür |
| V | dron | birinci basış buraxır, sonrakılar dronla öz gözün arasında keçirir. Dron havada asılı qalır |
| M | taktiki xəritə | sol düymə dəstəni göndərir, sağ düymə öz nişanını qoyur, N kursorun yerinə topçu çağırır |
| N | topçu atəşi | 155 mm, 6 mərmi. Birinci N hədəfi göstərir, 5 saniyə içində ikinci N təsdiqləyir. Yaxında (60 m) özününkülər varsa, atəş açılmır. Yalnız Karvan, Qala, Şimşək və Şuşa əməliyyatlarında |

Dronu idarə etmək: W A S D uçuş, Boşluq və Ctrl hündürlük, Shift sürətli, siçan baxış, təkər yaxınlaşdırma, sol düymə qumbara (sarı dairə düşəcəyi yeri göstərir), J istilik, N baxdığı yerə topçu, G geri qaytarır.

- Dronun gördüyü düşmən xəritədə, kompasda və ekranda işarələnir, bütün komanda görür.
- Düşmən vızıltını eşidir və atır. Sınaqda 16 m-də asılı qalan dron 4-7 saniyəyə vuruldu, 40 m-də 45 saniyə sağ qaldı. Ona görə 30 m-dən yuxarı uçmaq lazımdır.
- "Sükut"da düşmənin maneə stansiyası rabitəni zəiflədir, siqnal itəndə dron özü qayıdır. Batareya 8 dəqiqədir.
- Gecə döyüş başlayanda düşmən paraşütlü işıq raketi atır: təxminən 35 saniyə ətraf işıqlanır və sizi görürlər.
