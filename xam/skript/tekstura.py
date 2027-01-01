# Əsgər teksturaları: ABŞ nişanlarını sil, iki tərəf üçün kamuflyaj. Mühit teksturalarını köçür.
import numpy as np, os, sys, shutil
from PIL import Image, ImageFilter
K=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); C=os.path.join(K,'..','oyun','model')
Q=2048/700
YAMA={'m01':[((90,362,150,450),(0,92)),((553,364,615,450),(0,92))],'m03':[((92,338,156,418),(-70,-150)),((553,344,612,418),(40,-150))],'m04':[((88,362,150,450),(0,92)),((548,364,615,450),(0,92))]}
PAL={'d':[(.0,(.035,.040,.028)),(.22,(.10,.115,.065)),(.42,(.215,.225,.125)),(.60,(.34,.325,.205)),(.80,(.47,.44,.32)),(1,(.60,.57,.45))],
     'e':[(.0,(.035,.032,.028)),(.22,(.115,.095,.075)),(.42,(.235,.19,.14)),(.60,(.36,.30,.225)),(.80,(.49,.425,.33)),(1,(.60,.54,.44))]}
def hsv(a):
    mx=a.max(2); mn=a.min(2); d=mx-mn+1e-6; s=d/(mx+1e-6); r,g,b=a[...,0],a[...,1],a[...,2]
    h=np.where(mx==r,((g-b)/d)%6,np.where(mx==g,(b-r)/d+2,(r-g)/d+4))*60; return h,s,mx
def rengle(im,p):
    a=np.asarray(im.convert('RGB'),np.float32)/255; h,s,v=hsv(a); L=a@np.array([.3,.59,.11],np.float32); L=np.clip(L*1.12,0,1)
    xs=[x for x,_ in PAL[p]]; ram=np.stack([np.interp(L,xs,[c[i] for _,c in PAL[p]]) for i in range(3)],2)**.80   # sRGB-yə yaxın
    bas=(h<50)|(h>340); deri=np.clip((s-.42)/.08,0,1)*bas; cekme=np.clip((s-.19)/.06,0,1)*bas*(1-deri)
    qara=np.clip((.17-v)/.06,0,1)*np.clip((.2-s)/.1,0,1)
    o=ram*(1-deri[...,None]-cekme[...,None])+a*deri[...,None]*np.array([.86,.80,.78])+(a*np.array([.50,.42,.34]))*cekme[...,None]; o=o*(1-qara[...,None])+a*qara[...,None]
    return Image.fromarray((np.clip(o,0,1)*255).astype('uint8'))
def yama(im,m):
    im=im.convert('RGB')
    for (x0,y0,x1,y1),(dx,dy) in YAMA[m]:
        b=[int(v*Q) for v in (x0,y0,x1,y1)]; sx,sy=int(dx*Q),int(dy*Q); src=im.crop((b[0]+sx,b[1]+sy,b[2]+sx,b[3]+sy)); w=Image.new('L',src.size,0); w.paste(255,(14,14,src.width-14,src.height-14)); im.paste(src,b[:2],w.filter(ImageFilter.GaussianBlur(7)))
    return im
os.makedirs(C+'/esger',exist_ok=True); os.makedirs(C+'/tex',exist_ok=True)
for m,s in (('m01','sm002'),('m03','sm004'),('m04','sm005')):
    f=lambda k:Image.open(f'{K}/esger/{m}_{s}_{k}.tga')
    for k in ('body','helmet','equipment'):
        im=f(k+'_color_acu'); im=yama(im,m) if k=='body' else im
        for p in 'de': rengle(im,p).save(f'{C}/esger/{m}_{k}_{p}.jpg',quality=92)
    f('head_color').convert('RGB').save(f'{C}/esger/{m}_head.jpg',quality=92)
    for k in ('body','helmet','equipment','head'):
        n=f(k+'_normal').convert('RGB')
        if k=='body': n=yama(n,m)
        n.save(f'{C}/esger/{m}_{k}_n.jpg',quality=93)
        sp=np.asarray(f(k+'_specular').convert('L'),np.float32)/255; r=np.clip(.96-sp*(.75 if k!='head' else .9),.38,.98); Image.fromarray((r*255).astype('uint8')).resize((1024,max(256,int(1024*n.height/n.width)))).save(f'{C}/esger/{m}_{k}_r.jpg',quality=88)
for t in os.listdir(K+'/ph/tex'): shutil.copy(f'{K}/ph/tex/{t}',f'{C}/tex/{t}')
shutil.copy(K+'/ph/sema.hdr',C+'/sema.hdr'); print('tekstura bitdi')
