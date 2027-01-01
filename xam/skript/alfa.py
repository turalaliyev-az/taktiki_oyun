# Bitki şəkillərini rəng + şəffaflıq kimi birləşdirir, kənarların qara qalmaması üçün rəngi yayır
import numpy as np, sys
from PIL import Image, ImageFilter
P=sys.argv[1]
for k,ad in (('grass_medium_01','ot_d'),('shrub_02','kol_d'),('fern_02','qiji_d')):
    d=Image.open(f'{P}/xam/ph/{k}/textures/{k}_diff_1k.jpg').convert('RGB'); a=np.asarray(Image.open(f'{P}/xam/ph/alfa/{k}.png')).astype(np.float32); a=a/(65535 if a.max()>255 else 255)
    c=np.asarray(d).astype(np.float32); m=(a>.5)[...,None]; ort=(c*m).sum((0,1))/m.sum(); x=np.where(m,c,ort)
    for r in (24,8,3): y=np.asarray(Image.fromarray(x.clip(0,255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(r))).astype(np.float32); x=np.where(m,c,y)
    Image.fromarray(np.dstack([x.clip(0,255),a*255]).astype(np.uint8),'RGBA').save(f'{P}/oyun/model/tex/{ad}.png'); print(ad,'orta rəng',ort)
