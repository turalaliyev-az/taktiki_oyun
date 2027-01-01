# Poly Haven şəkilləri: şəffaflıq kanalı ilə birləşdirir, oyun üçün sadə adlarla xam/tex-ə yığır. python3 -I alfa2.py
import json,os,shutil,urllib.request,numpy as np
from PIL import Image, ImageFilter
P='/media/tural/D/UnrealLayihe/xam'; H={'User-Agent':'asset-fetch/1.0'}; T=P+'/tex'
def al(u,o):
    if not (os.path.exists(o) and os.path.getsize(o)): open(o,'wb').write(urllib.request.urlopen(urllib.request.Request(u,headers=H),timeout=120).read())
def fayl(k): return json.load(urllib.request.urlopen(urllib.request.Request('https://api.polyhaven.com/files/'+k,headers=H),timeout=60))
def rgba(d,a,o,olcu):
    a=np.asarray(Image.open(a)).astype(np.float32); a=a[...,0] if a.ndim==3 else a; a=a/(65535 if a.max()>255 else 255); d=Image.open(d).convert('RGB').resize(a.shape[::-1])
    c=np.asarray(d).astype(np.float32); m=(a>.5)[...,None]; ort=(c*m).sum((0,1))/m.sum(); x=np.where(m,c,ort)
    for r in (24,8,3): y=np.asarray(Image.fromarray(x.clip(0,255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(r))).astype(np.float32); x=np.where(m,c,y)
    Image.fromarray(np.dstack([x.clip(0,255),a*255]).astype(np.uint8),'RGBA').resize((olcu,olcu),Image.LANCZOS).save(o); print(os.path.basename(o),'orta rəng',ort.round(),'örtük %.2f'%a.mean())
f=fayl('fir_sapling_medium'); al(f['twigs_alpha']['2k']['png']['url'],P+'/ph2/fir_alfa.png')
s=fayl('searsia_lucida'); al(s['Alpha']['1k']['png']['url'],P+'/ph2/searsia_alfa.png')
b=fayl('bark_brown_02')
for a,n in (('Diffuse','diff'),('nor_gl','nor'),('arm','arm')): al(b[a]['2k']['jpg']['url'],f'{P}/ph2/tex/bark_brown_02_{n}.jpg')
F=P+'/ph2/fir_sapling_medium/textures/fir_sapling_medium_'
rgba(F+'twigs_diff_2k.jpg',P+'/ph2/fir_alfa.png',T+'/kuknar_t.png',2048); rgba(P+'/ph2/searsia_lucida/textures/searsia_lucida_diff_1k.jpg',P+'/ph2/searsia_alfa.png',T+'/kolb.png',1024)
def uc(y,ad,r):
    for a,n in (('diff','diff'),('nor_gl','nor'),('arm','arm')):
        q=f'{y}_{a}_{r}.jpg'
        if not os.path.exists(q) and a=='arm': # yalnız kobudluq verilib: ao=1, metal=0
            g=Image.open(f'{y}_rough_{r}.jpg').convert('L'); Image.merge('RGB',(Image.new('L',g.size,255),g,Image.new('L',g.size,0))).save(f'{T}/{ad}_arm.jpg',quality=92); continue
        shutil.copyfile(q,f'{T}/{ad}_{n}.jpg')
uc(F+'branches','kuknar_g','2k')
for k,ad,r in (('coastal_cliff_02','qaya0','2k'),('namaqualand_cliff_02','qaya1','2k'),('mountainside','qaya2','2k'),('rock_face_01','qaya3','2k'),('rock_moss_set_02','dasb','2k'),('dead_tree_trunk_02','kutuk2','1k'),('dry_branches_medium_01','cirpi','1k')): uc(f'{P}/ph2/{k}/textures/{k}',ad,r)
for x in os.listdir(P+'/ph2/tex'): shutil.copyfile(f'{P}/ph2/tex/{x}',f'{T}/{x}')
print(len(os.listdir(T)),'fayl')
