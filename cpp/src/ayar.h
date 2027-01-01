#pragma once
class Esas;

/// Qrafika keyfiyyəti. Seçim user://ayar.cfg faylında qalır; sınaqlar həmişə "yüksək" ilə işləyir.
namespace Ayar {
enum Keyfiyyet { ASAGI, ORTA, YUKSEK, KEYFIYYET_SAY };
int keyfiyyet();
void sec(int k, Esas *oyun);
void tetbiq(Esas *oyun);
} // namespace Ayar
