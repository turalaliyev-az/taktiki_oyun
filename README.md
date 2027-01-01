# Taktiki Oyun

Birinci şəxsdən taktiki döyüş oyunu. Azərbaycan dilindədir, məntiqi tam C++-da yazılıb, Linux üçündür. Güllənin yolu, zədə, təpmə, səs və düşmənin görmə məsafəsi fiziki modeldən hesablanır, "can xalı" yoxdur.

*A tactical first-person shooter for Linux, written in C++: an Unreal Engine 5.9 version (main) and an earlier Godot 4.8 version. The game and its documentation are in Azerbaijani.*

| | |
|---|---|
| ![Əsas menyu: Şuşa meydanı](sekil/menyu.jpg) | ![Şuşa, Cıdır düzü](sekil/susa.jpg) |
| ![Sükut, gecə görmə cihazı ilə](sekil/sukut.jpg) | ![Karvan, dumanlı səhər](sekil/karvan.jpg) |
| ![Ovçu, uzaq atış](sekil/ovcu.jpg) | ![Qala, yağışda müdafiə](sekil/qala.jpg) |
| ![Girov, istilik kamerası tüstünün arxasını göstərir](sekil/termal.jpg) | ![Girov, dronun istilik kamerası](sekil/dron.jpg) |

## İçində nə var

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
3. `unreal/yig.sh` kodu yığır, `unreal/paketle.sh` müstəqil oyun hazırlayır, `unreal/basla.sh` onu açır.

**Godot versiyası**

1. CMake, Ninja və C++20 dəstəkləyən g++ quraşdırın.
2. Godot 4.8-in icra faylını `muherrik/godot` adı ilə qoyun.
3. `./oyna.sh` kodu yığıb oyunu açır.

Düymələr, sınaqlar, kadr sürəti ölçmələri və kodun quruluşu: [OXU.md](OXU.md).

## Lisenziyalar

Oyunun öz kodu üçün açıq lisenziya hələ seçilməyib. Xarici materiallar:

- Əsgər modelləri və hərəkətlər: Microsoft Rocketbox, [MIT](lisenziya/Microsoft-Rocketbox-MIT.txt)
- Şrift: Inter, [SIL OFL 1.1](lisenziya/Inter-OFL.txt)
- `cpp/godot-cpp`: [MIT](cpp/godot-cpp/LICENSE.md)
- İnternet otağının kanalı: cloudflared, [Apache 2.0](lisenziya/cloudflared-Apache-2.0.txt)
- Tekstura, bitki və səma (Poly Haven), əlavə hərəkətlər (Quaternius), səslər (The Free Firearm Sound Library, OpenGameArt): CC0. Mənbələr [OXU.md](OXU.md) faylında sadalanıb.
