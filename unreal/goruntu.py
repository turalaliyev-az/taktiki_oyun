# Cihaz sınağının şəkillərini yoxlayır: düymə işləsə də, görüntünün özü dəyişməyibsə xəta sayılır.
# İstifadə: python3 -I goruntu.py <qovluq> <ssenari>
import sys, glob, os
from PIL import Image
q, s = sys.argv[1:3]
def ren(ad):
    """Mərkəzdə orta rəng doyması və orta R, G, B"""
    im = Image.open(f"{q}/{s}_{ad}.png").convert("RGB")
    w, h = im.size
    im = im.crop((int(w * .25), int(h * .30), int(w * .75), int(h * .60))).resize((160, 90))
    p = list(im.getdata())
    d = sum(max(x) - min(x) for x in p) / len(p)
    return d, *(sum(x[i] for x in p) / len(p) for i in range(3))
xeta = 0
def yoxla(ad, ok, m):
    global xeta
    xeta += not ok
    print(f"GÖRÜNTÜ {ad}: {'yaxşı' if ok else 'SƏHV'} ({m})")
for ad in ("05_istilik", "06_istilik_nisan", "07_istilik_tustu"):
    d, r, g, b = ren(ad)
    yoxla(ad + " ağ-qara", d < 7 and max(r, g, b) > 15, f"rəng {d:.1f}, parlaqlıq {g:.0f}")
if s in sys.argv[3:] or s in ("girov", "sukut"): # gecə: cihaz yaşıl-ağ göstərir
    d, r, g, b = ren("01_goz")
    yoxla("01_goz gecə görmə", r < g and b < g, f"R {r:.0f} G {g:.0f} B {b:.0f}")
sys.exit(xeta > 0)
