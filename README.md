# Taktiki Oyun

Birinci şəxsdən taktiki döyüş oyunu. Azərbaycan dilindədir, məntiqi tam C++-da yazılıb, Linux üçündür. Güllənin yolu, zədə, təpmə, səs və düşmənin görmə məsafəsi fiziki modeldən hesablanır, "can xalı" yoxdur.

*A tactical first-person shooter for Linux, written in C++: an Unreal Engine 5.9 version (main) and an earlier Godot 4.8 version. The game and its documentation are in Azerbaijani.*

| | |
|---|---|
| ![Planlama otağı: Füzuli istiqaməti, simulyasiyanın proqnozu](sekil/planlama.jpg) | ![Tank atəş açır](sekil/tank.jpg) |
| ![Kəşfiyyat dəstəsi gecə, səsboğuculu silahla](sekil/sizma.jpg) | ![Mərmi evi dağıdır](sekil/dagilma.jpg) |
| ![Smerç atəş açır](sekil/smerc.jpg) | ![Özüyeriyən haubitsalar mövqeyini dəyişir](sekil/haubitsa.jpg) |
| ![Helikopter desantı](sekil/helikopter.jpg) | ![Paraşüt desantı](sekil/parasut.jpg) |
| ![Reaktiv yaylım, batareyanın yanından](sekil/rszo.jpg) | ![Mi-24 oyunçunun idarəsində](sekil/mi24.jpg) |
| ![Əsas menyu: Şuşa meydanı](sekil/menyu.jpg) | ![Şuşa, Cıdır düzü](sekil/susa.jpg) |
| ![Sükut, gecə görmə cihazı ilə](sekil/sukut.jpg) | ![Karvan, dumanlı səhər](sekil/karvan.jpg) |
| ![Ovçu, uzaq atış](sekil/ovcu.jpg) | ![Qala, yağışda müdafiə](sekil/qala.jpg) |
| ![Girov, istilik kamerası tüstünün arxasını göstərir](sekil/termal.jpg) | ![Girov, dronun istilik kamerası](sekil/dron.jpg) |

## İçində nə var

- **Qarabağ: planla və döyüş.** Bütün Qarabağ real relyefi, yolları və kəndləri ilə (184 × 184 km). Xəritədə yer seçilir, tank, piyada döyüş maşını, helikopter və paraşüt desantı, Su-25, Mi-24, PUA və topçu yerləşdirilir, plan simulyasiyada yoxlanır, sonra döyüş həmin planla gedir
- **Kəşfiyyat dəstəsinin sızması.** Planlama otağında əməliyyatın ikinci növü: dörd nəfərlik səssiz dəstə düşmən kəndinə sızır, durbinlə üç qurğunu (zenit kompleksi, top, reaktiv qurğu) tapıb nişanlayır, sənədləri götürür və helikopterlə çıxır. Görən qarovul radio ilə xəbər verməyə 7-9 saniyə sərf edir, susdurulsa, həyəcan qalxmır. Nişanlanmış hədəfə artilleriya sınaqsız atır
- **Artilleriya.** 120 mm-lik minaatan, D-30, 2S1, 2S3, BM-21 Qrad, TOS-1A və Smerç. Hər mərmi və raket hesablanan yolla uçur, qalibrə görə səs, krater və qəlpə fərqlidir. Sınaq mərmisi və düzəliş, batareya yaylımı, eyni anda düşən atəş, mövqe dəyişmək, düşmən batareyasının cavab atəşi və qərargahın tapşırıqları var. Məsafələr və hazırlıq vaxtı oyun üçün qısaldılıb
- **Aviasiyada və batareyada döyüş.** Döyüşün içində Tab ilə haubitsa batareyasına, reaktiv yaylım qurğularına, Mi-24-ə, Su-25-ə və ya PUA-ya keçmək olur, dəstə planı özü davam etdirir. Öz atəşimiz barədə xəbərdarlıq və zərbə zonaları göstərilir
- **Dağılan binalar** (Qarabağ xəritələrində): mərmi divarda deşik açır, damı və mərtəbəni uçurur, ev toz içində xarabalığa çevrilir
- **Dəqiq atış**: xaç haradadırsa, güllə oradadır. Məsafə, yoxuş, külək və hədəfin hərəkəti hesablanır (ayarlarda hesablayıcını zəiflətmək və ya söndürmək olur), 50-1000 m-də bütün silahlar avtomatik sınaqla yoxlanır
- Kompas-xəritə: fırlanan dairəvi xəritədə bizimkilər, görünən düşmən, vəzifə və zərbə zonaları
- Yeddi əməliyyat, dörd xəritə: gecə təxribatı, girovun xilası, karvana pusqu, uzaq atış, müdafiə, bazaya hücum və Şuşanın azad edilməsi (Vətən müharibəsi, 2020)
- Gecə görmə cihazı, istilik kamerası, görünən və infraqırmızı lazer, tüstü, qumbara, partlayıcı yük, dəstəyə əmrlər
- Kəşfiyyat dronu (istilik kamerası, düşmən işarələmə, qumbara), taktiki xəritə, 155 mm topçu atəşi
- Onlayn: 2-4 nəfərlik birgə əməliyyat və 2-12 nəfərlik komanda döyüşü, səsli danışıq, yazışma. İnternetdən kodla qoşulmaq olur, routerdə port açmaq lazım deyil

| Qovluq | Nədir |
|---|---|
| `unreal/` | Əsas versiya, Unreal Engine 5.9. Kod: `unreal/Taktiki/Source` |
| `oyun/`, `cpp/` | Əvvəlki versiya, Godot 4.8 və C++ (GDExtension) |
| `xam/skript/` | Model, tekstura və səsləri hazırlayan Blender və Python skriptləri |
| `kohne_gdscript/` | İlk GDScript variantı, yalnız arxiv üçün |

## Yığmaq

Repoda hazır oyun yoxdur, onu mənbədən yığmaq lazımdır.

**Unreal versiyası**

1. [Unreal Engine 5.9-un Linux arxivini](https://www.unrealengine.com/linux) yükləyib açın (Epic hesabı lazımdır).
2. `unreal/*.sh` skriptlərində yollar müəllifin kompüterinə görə yazılıb. `/media/tural/D/UnrealLayihe` əvəzinə `unreal` qovluğunun, `/media/tural/D/UnrealEngine/Linux_Unreal_Engine_5.9.0` əvəzinə mühərrikin yerini yazın.
3. Peyk şəkli böyük olduğu üçün repoda yoxdur: `unreal/xam/qarabag` qovluğunda `yukle.sh`, `peyk.py`, `peyk2.py`, `osm.py`, `qur.py`, sonra `unreal/hazirla.sh tekstur` işlədin. Onsuz ərazi düz rəngdə görünür.
4. `unreal/yig.sh` kodu yığır, `unreal/paketle.sh` müstəqil oyun hazırlayır, `unreal/basla.sh` onu açır.

**Godot versiyası**

1. CMake, Ninja və C++20 dəstəkləyən g++ quraşdırın.
2. Godot 4.8-in icra faylını `muherrik/godot` adı ilə qoyun.
3. `./oyna.sh` kodu yığıb oyunu açır.

Düymələr, sınaqlar, kadr sürəti ölçmələri və kodun quruluşu: [OXU.md](OXU.md).

## Lisenziyalar

Oyunun öz kodu üçün açıq lisenziya hələ seçilməyib. Xarici materiallar:

- Qarabağın ərazisi (ətraflı: [OXU.md](OXU.md)):
  - relyef: SRTM, NASA / USGS, ictimai mülkiyyət
  - örtük və peyk rəngi: © ESA WorldCover project 2021, contains modified Copernicus Sentinel data (2021) processed by ESA WorldCover consortium, [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)
  - yollar, çaylar, binalar, yer adları: © [OpenStreetMap](https://www.openstreetmap.org/copyright) iştirakçıları, ODbL
- Əsgər modelləri və hərəkətlər: Microsoft Rocketbox, [MIT](lisenziya/Microsoft-Rocketbox-MIT.txt)
- Şrift: Inter, [SIL OFL 1.1](lisenziya/Inter-OFL.txt)
- `cpp/godot-cpp`: [MIT](cpp/godot-cpp/LICENSE.md)
- İnternet otağının kanalı: cloudflared, [Apache 2.0](lisenziya/cloudflared-Apache-2.0.txt)
- Tekstura, bitki və səma (Poly Haven), əlavə hərəkətlər (Quaternius), səslər (The Free Firearm Sound Library, OpenGameArt): CC0. Mənbələr [OXU.md](OXU.md) faylında sadalanıb.
