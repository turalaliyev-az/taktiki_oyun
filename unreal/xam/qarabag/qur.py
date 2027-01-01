# Yüklənmiş mənbələrdən oyunun məlumat fayllarını qurur -> Taktiki/Content/Qarabag/{relyef,ortuk,vektor}.bin və xam/qarabag/yuk/reng.png
# Torpaq 184.32 x 184.32 km, 30 m-lik şəbəkə, mərkəz 39.65N 46.65E. Oyun metri: x şərq, z cənub
import numpy as np,gzip,math,os,pickle,struct,sys,time
from scipy import ndimage as nd
import rasterio
from rasterio.windows import from_bounds
from PIL import Image
Image.MAX_IMAGE_PIXELS=None
B=os.path.dirname(os.path.abspath(__file__)); D=B+'/yuk'; CX=os.path.realpath(B+'/../../Taktiki/Content')+'/Qarabag'; os.makedirs(CX,exist_ok=True)
K=6371000*math.pi/180; C=math.cos(math.radians(39.65)); H=92160.; N=6144; A=30.
def lon(x): return 46.65+x/(K*C)
def lat(z): return 39.65-z/K
t0=time.time()
def de(*a): print(f'{time.time()-t0:5.1f}',*a,flush=True)
# ---- relyef: düyünlər xananın küncündədir, N+1 düyün
def relyef():
    S=3600; g=np.zeros((3*S+1,3*S+1),np.float32)
    for i,n in enumerate((40,39,38)):
        for j,e in enumerate((45,46,47)):
            a=np.frombuffer(gzip.open(f'{D}/N{n}E0{e}.hgt.gz').read(),'>i2').reshape(S+1,S+1).astype(np.float32)
            g[i*S:i*S+S+1,j*S:j*S+S+1]=a
    bos=g<-500; de('boşluq',bos.sum())
    if bos.any(): ix=nd.distance_transform_edt(bos,return_distances=False,return_indices=True); g=g[tuple(ix)]; g=np.where(bos,nd.gaussian_filter(g,6),g)
    # radar küyü: düz yerdə güclü, yamacda zəif hamarlama
    h1,h2=nd.gaussian_filter(g,.55),nd.gaussian_filter(g,2.6); my=nd.gaussian_filter(np.hypot(*np.gradient(h2))/28,3)
    w=np.clip((my-.02)/.10,0,1); g=h2*(1-w)+h1*w
    v=np.arange(N+1)*A-H; r=(41-lat(v))*S; c=(lon(v)-45)*S
    r0,c0=np.floor(r).astype(int),np.floor(c).astype(int); fr,fc=(r-r0)[:,None].astype(np.float32),(c-c0)[None].astype(np.float32)
    p=lambda a,b:g[np.ix_(r0+a,c0+b)]
    return (p(0,0)*(1-fr)+p(1,0)*fr)*(1-fc)+(p(0,1)*(1-fr)+p(1,1)*fr)*fc
Y=np.load(f'{D}/Y.npy') if os.path.exists(f'{D}/Y.npy') else relyef(); np.save(f'{D}/Y.npy',Y); de('relyef',Y.shape,Y.min(),Y.max())
# ---- örtük: 10 m -> 30 m, sinif (aşağı 4 bit) və meşə sıxlığı (yuxarı 4 bit)
def ortuk():
    p=[]
    for f in ('ortuk_N39.tif','ortuk_N36.tif'):
        with rasterio.open(f'{D}/{f}') as r:
            b=r.bounds; w=from_bounds(45.5,max(b.bottom,38.7),47.8,min(b.top,40.6),r.transform).round_offsets().round_lengths(); p.append(r.read(1,window=w)); q=r.window_bounds(w)
            p[-1]=(p[-1],q)
    a=np.vstack([x[0] for x in p]); q=(p[0][1][0],p[1][1][1],p[0][1][2],p[0][1][3]); de('örtük',a.shape,q)
    dx=(q[2]-q[0])/a.shape[1]; dy=(q[3]-q[1])/a.shape[0]
    m=(np.arange(N)+.5)*A-H; c=((lon(m)-q[0])/dx).astype(int); r=((q[3]-lat(m))/dy).astype(int)
    s=a[np.ix_(r,c)]; ag=nd.uniform_filter((a==10).astype(np.float32),(3,4))[np.ix_(r,c)]
    T=np.zeros(256,np.uint8); T[[10,20,30,40,50,60,70,80,90,95,100]]=[1,2,3,4,5,6,7,8,9,9,3]
    k=T[s]; de('siniflər %',[(i,round(100*(k==i).mean(),1)) for i in range(10)])
    return k|(np.round(ag*15).astype(np.uint8)<<4)
if not os.path.exists(CX+'/ortuk.bin'): ortuk().tofile(CX+'/ortuk.bin')
# ---- peyk rəngi: 8192 x 8192
def reng():
    R=8192; Cx=np.zeros((R,R,3),np.float32); m=(np.arange(R)+.5)*(2*H/R)-H; lo,la=lon(m),lat(m)
    for n in (40,39,38):
        for e in (45,46,47):
            z=np.load(f'{D}/p2_N{n}E{e}.npz'); a=z['a'][:3].astype(np.float32); b=z['b']
            j=np.where((lo>=e)&(lo<e+1))[0]; i=np.where((la>n)&(la<=n+1))[0]
            cc=np.clip((lo[j]-b[0])/(b[2]-b[0])*a.shape[2]-.5,0,a.shape[2]-1.001); rr=np.clip((b[3]-la[i])/(b[3]-b[1])*a.shape[1]-.5,0,a.shape[1]-1.001)
            c0,r0=cc.astype(int),rr.astype(int); fc,fr=(cc-c0)[None,:,None].astype(np.float32),(rr-r0)[:,None,None].astype(np.float32); a=a.transpose(1,2,0)
            g=lambda u,v:a[np.ix_(r0+u,c0+v)]
            Cx[i[0]:i[-1]+1,j[0]:j[-1]+1]=(g(0,0)*(1-fr)+g(1,0)*fr)*(1-fc)+(g(0,1)*(1-fr)+g(1,1)*fr)*fc
    de('rəng faiz',np.percentile(Cx,[1,50,99]))
    l=np.clip(Cx/10000*1.25,0,1); s=np.where(l<.0031308,l*12.92,1.055*np.power(np.maximum(l,1e-6),1/2.4)-.055)
    Image.fromarray((s*255+.5).astype(np.uint8)).save(f'{D}/reng.png',compress_level=1)
if not os.path.exists(f'{D}/reng.png'): reng()
de('rəng hazır')
# ---- vektorlar
V=pickle.load(open(f'{D}/osm.pkl','rb'))
def hun(x,z):
    return nd.map_coordinates(Y,[np.atleast_1d((np.asarray(z)+H)/A),np.atleast_1d((np.asarray(x)+H)/A)],order=1,mode='nearest')
def six(p,ad):
    o=[p[0]]
    for a,b in zip(p,p[1:]):
        n=max(1,int(math.ceil(math.dist(a,b)/ad)))
        o+=[(a[0]+(b[0]-a[0])*i/n,a[1]+(b[1]-a[1])*i/n) for i in range(1,n+1)]
    return np.array(o)
def hamar(y,n):
    if len(y)<3: return y
    w=min(n,len(y)//2*2-1); return nd.uniform_filter1d(nd.uniform_filter1d(y,w,mode='nearest'),w,mode='nearest')
def sade(p,e):
    from shapely.geometry import LineString
    return list(LineString(p).simplify(e).coords)
# yol növü: 0 magistral, 1 asfalt, 2 kənd yolu (çınqıl), 3 torpaq cığır; yarım eni (m)
NOV={'motorway':(0,5.5),'trunk':(0,5.5),'trunk_link':(0,3.5),'primary':(1,4),'primary_link':(1,3.2),'secondary':(1,3.5),'secondary_link':(1,3),'tertiary':(1,3),'tertiary_link':(1,3),'unclassified':(2,2.6),'residential':(2,2.6),'living_street':(2,2.3),'service':(2,1.9),'track':(3,1.5),'construction':(2,3.5),'path':(4,.6),'footway':(4,.7)}
ASF=('asphalt','paved','concrete'); TOR=('unpaved','ground','dirt','gravel','compacted','earth','fine_gravel','sand')
yol=[]
for n,s,ad,ref,kor,tun,p in V['yol']:
    if n not in NOV or tun=='yes': continue
    k,e=NOV[n]
    if s in ASF and k in(2,3): k=1
    if s in TOR and k in(0,1): k=2
    q=six(sade(p,1.5),20 if k<2 else 30); yol.append((k,e,ad or ref,1 if kor else 0,q))
# hündürlük: düyünlər birləşən yerdə eyni qalsın deyə əvvəlcə hamarlanmış relyefdən götürülür
Ys=nd.gaussian_filter(Y,1.2)
def hs(q): return nd.map_coordinates(Ys,[(q[:,1]+H)/A,(q[:,0]+H)/A],order=1,mode='nearest')
def ucsabit(y,n):
    h=hamar(y,n); m=len(y)
    if m<3: return y
    w=np.minimum(np.arange(m),np.arange(m)[::-1])/max(1,min(n,m/2)); w=np.clip(w,0,1); return y*(1-w)+h*w
de('yollar',len(yol),sum(len(y[4]) for y in yol))
su=[]
for n,ad,en,mov,p in V['su']:
    if n not in('river','stream','canal'): continue
    if n=='stream' and mov=='yes': continue
    e={'river':7.,'stream':1.3,'canal':2.5}[n]
    try: e=max(e*.5,min(40,float(en.split()[0])/2))
    except Exception: pass
    q=six(sade(p,2.0),20); y=hamar(hs(q),5)
    if n!='canal': # axın istiqamətində su yalnız enir
        if y[0]<y[-1]-3: q=q[::-1]; y=y[::-1]
        y=np.minimum.accumulate(y)
    su.append((0 if n=='river' else 1 if n=='stream' else 2,e,ad,q,y))
de('çaylar',len(su))
gol=[]
from shapely.geometry import Polygon
for n,ad,p,ic in V['gol']:
    try: g=Polygon(p).buffer(0).simplify(4)
    except Exception: continue
    for h in (g.geoms if hasattr(g,'geoms') else [g]):
        if h.area<400: continue
        q=np.array(h.exterior.coords)[:-1]; hh=hun(q[:,0],q[:,1]); y=float(np.percentile(hh,15)); cay=n in('river','stream','canal') or (np.percentile(hh,90)-np.percentile(hh,10)>5 and max(np.ptp(q[:,0]),np.ptp(q[:,1]))>600)
        gol.append((1 if cay else 0,y,ad,q))
de('göllər',len(gol))
import re
def latin(s): return s if s and re.fullmatch(r"[0-9A-Za-zƏəÇçĞğİıÖöŞşÜüXxQq' .\-–/()]+",s) else ''
TY={'city':0,'town':1,'village':2,'hamlet':3,'suburb':3,'neighbourhood':3,'isolated_dwelling':3,'locality':4,'peak':5,'saddle':6,'pass':6}
yer=[]
for t,az,ad,x,z,sy,_ in V['yer']:
    s=latin(az) or latin(ad)
    if not s or t not in TY or abs(x)>H or abs(z)>H: continue
    k=TY[t]
    yer.append((k,s,x,z,float(hun(x,z)[0])))
de('yerlər',len(yer))
bina=[]
from shapely.geometry import MultiPoint
for t,l,ad,p in V['bina']:
    g=Polygon(p)
    if g.area<12 or max(abs(p[0][0]),abs(p[0][1]))>H-50: continue
    r=g.minimum_rotated_rectangle; 
    if r.geom_type!='Polygon': continue
    c=list(r.exterior.coords); a,b=math.dist(c[0],c[1]),math.dist(c[1],c[2]); u=math.atan2(c[1][1]-c[0][1],c[1][0]-c[0][0])
    if b>a: a,b=b,a; u+=math.pi/2
    m=r.centroid
    try: kat=int(float(l))
    except Exception: kat=0
    nv=1 if t in('ruins','collapsed','destroyed') else 2 if t in('industrial','warehouse','hangar','greenhouse','farm_auxiliary','barn','garage','garages') else 3 if t in('apartments','hospital','school','public','hotel','office','commercial','government','university','kindergarten') else 4 if t in('mosque','church','chapel','monastery','cathedral') else 0
    # konturun düzbucaqlıdan fərqi böyükdürsə də qutu ilə verilir
    bina.append((nv,kat,m.x,m.y,a,b,(u+math.pi/2)%math.pi-math.pi/2,g.area/max(1,r.area)))
de('binalar',len(bina),'orta ölçü',np.median([b[4] for b in bina]),np.median([b[5] for b in bina]))
sahe=[]
for t,p in V['sahe']:
    g=Polygon(p).buffer(0).simplify(5)
    for h in (g.geoms if hasattr(g,'geoms') else [g]):
        if h.area<600: continue
        sahe.append(({'residential':0,'industrial':1,'military':2,'cemetery':3,'orchard':4,'vineyard':5}[t],np.array(h.exterior.coords)[:-1]))
xett=[({'rail':0,'power':1,'runway':2,'taxiway':3}[t],six(sade(p,2),25)) for t,p in V['xett'] if t in('rail','power','runway','taxiway')]
# ---- yazmaq. hər şey little-endian
def sb(s): b=s.encode('utf-8')[:255]; return struct.pack('<B',len(b))+b
def xt(q,y=None): 
    q=np.asarray(q,np.float32); a=q if y is None else np.column_stack([q[:,0],q[:,1],np.asarray(y,np.float32)])
    return struct.pack('<i',len(a))+a.astype('<f4').tobytes()
o=[b'QRB1']
o.append(struct.pack('<i',len(yol)))
for k,e,ad,kor,q in yol: o+= [struct.pack('<BfB',k,e,kor),sb(ad),xt(q,ucsabit(hs(q),7 if k<2 else 5 if k<3 else 3))]
o.append(struct.pack('<i',len(su)))
for k,e,ad,q,y in su: o+=[struct.pack('<Bf',k,e),sb(ad),xt(q,y)]
o.append(struct.pack('<i',len(gol)))
for k,y,ad,q in gol: o+=[struct.pack('<Bf',k,y),sb(ad),xt(q)]
o.append(struct.pack('<i',len(yer)))
for k,s,x,z,y in yer: o+=[struct.pack('<B3f',k,x,z,y),sb(s)]
o.append(struct.pack('<i',len(bina)))
for nv,kat,x,z,a,b,u,d in bina: o.append(struct.pack('<BB6f',nv,max(0,min(kat,30)),x,z,a,b,u,d))
o.append(struct.pack('<i',len(sahe)))
for k,q in sahe: o+=[struct.pack('<B',k),xt(q)]
o.append(struct.pack('<i',len(xett)))
for k,q in xett: o+=[struct.pack('<B',k),xt(q,hs(q))]
open(CX+'/vektor.bin','wb').write(b''.join(o))
# enli çaylar: kontur 10 m-lik şəbəkədə çəkilir, payı 30 m-ə yığılır; relyef həmin yerdə 2.2 m çökür, suyun səthi oyunda buradan tapılır
from rasterio.features import rasterize
from rasterio.transform import Affine
ms=np.zeros((N+1,N+1),np.float32)
cy=[q for k,y,ad,q in gol if k==1]
bm=rasterize([({'type':'Polygon','coordinates':[[(float(a),float(b)) for a,b in q]+[(float(q[0][0]),float(q[0][1]))]]},1) for q in cy],out_shape=((N+1)*3,(N+1)*3),transform=Affine(A/3,0,-H-A/2,0,A/3,-H-A/2),dtype=np.uint8)
ms=nd.gaussian_filter(bm.reshape(N+1,3,N+1,3).mean(axis=(1,3)).astype(np.float32),.45)
(ms*255+.5).astype(np.uint8).tofile(CX+'/su.bin')
Yk=nd.spline_filter(Y-2.2*ms,order=3).astype(np.float32) # B-splayn əmsalları: oyundakı əyri ölçülmüş nöqtələrin özündən keçir
np.clip(np.round((Yk+100)*10),0,65535).astype('<u2').tofile(CX+'/relyef.bin') # 0.1 m, -100 m-dən
de('yazıldı',{f:os.path.getsize(f'{CX}/{f}')>>20 for f in os.listdir(CX)})
# ---- baxış üçün kiçik xəritə
if 1:
    im=np.asarray(Image.open(f'{D}/reng.png').resize((1536,1536),Image.LANCZOS)).astype(np.float32); y=nd.zoom(Y[:-1,:-1],.25,order=1); gy,gx=np.gradient(y,120); sh=np.clip((1+(gx+gy)*-1.6)*.9,.3,1.7)
    im=np.clip(im*1.5*sh[...,None],0,255).astype(np.uint8); I=Image.fromarray(im)
    from PIL import ImageDraw,ImageFont
    d=ImageDraw.Draw(I); f=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf',13); s=lambda v:(v+H)/(2*H)*1536
    for k,e,ad,kor,q in yol:
        if k<2: d.line([(s(a),s(b)) for a,b in q],fill=(255,210,120) if k==0 else (240,240,230),width=1)
    for k,e,ad,q,y in su:
        if k==0: d.line([(s(a),s(b)) for a,b in q],fill=(90,170,255),width=1)
    for k,n,x,z,y in yer:
        if k<=1: d.ellipse([s(x)-2,s(z)-2,s(x)+2,s(z)+2],fill=(255,80,60)); d.text((s(x)+4,s(z)-7),n,font=f,fill=(255,255,255),stroke_width=2,stroke_fill=(0,0,0))
    I.save(f'{D}/baxis.jpg',quality=88)
de('BITDI')
