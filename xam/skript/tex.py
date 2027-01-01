import numpy as np
from scipy import ndimage as nd
from PIL import Image
O="/home/tural/taktiki_oyun/oyun/tekstur/fx/"; R=np.random.default_rng(11)
def fbm(n,b,okt=5,p=.55):
    y=np.zeros((n,n)); a=1; s=0
    for o in range(okt):
        k=max(2,int(b*2**o)); z=R.standard_normal((k+3,k+3)); u=nd.zoom(z,n/k,order=3)[:n,:n]; u=(u-u.mean())/(u.std()+1e-9); y+=u*a; s+=a; a*=p
    return y/s
def rad(n): g=(np.arange(n)-n/2+.5)/(n/2); x,y=np.meshgrid(g,g); return x,y,np.hypot(x,y),np.arctan2(y,x)
def sak(f,g=2): return np.block([[f(),f()],[f(),f()]]) if False else np.concatenate([np.concatenate([f() for _ in range(g)],1) for _ in range(g)],0)
def yaz(a,im): Image.fromarray((np.clip(im,0,1)*255).astype(np.uint8)).save(O+a+".png",optimize=True)
def ss(a,b,x): t=np.clip((x-a)/(b-a),0,1); return t*t*(3-2*t)
def duman(n=256):   # qıvrım-qıvrım toz buludu, yuxarıdan işıqlanan
    x,y,r,_=rad(n); w=fbm(n,2,3); h=fbm(n,3,5,.5); d=r+.16*w-.10*h; a=ss(.92,.12,d)*np.clip(.62+.42*h,0,1); a*=ss(1,.86,r); g=nd.gaussian_filter(h,3); gy,gx=np.gradient(g); l=np.clip(.86-gy*4.2+gx*1.4,.62,1.0); return np.dstack([l,l,l,a])
yaz("duman",sak(duman))
def parca(n=128):   # qırıqlar: küncləri olan kiçik daşlar
    im=np.zeros((n,n,4)); im[...,:3]=.8; X,Y=np.meshgrid(np.arange(n),np.arange(n))
    for _ in range(R.integers(2,5)):
        c=R.uniform(.25,.75,2)*n; s=R.uniform(.05,.15)*n; m=np.ones((n,n),bool)
        for a in np.sort(R.uniform(0,2*np.pi,6)): m&=((X-c[0])*np.cos(a)+(Y-c[1])*np.sin(a))<s*R.uniform(.45,1)
        l=R.uniform(.55,1); im[m]=[l,l,l,1]
    im[...,3]=nd.gaussian_filter(im[...,3],.7); return im
yaz("parca",sak(parca))
def alov(n=256):   # qabaqdan: nizamsız ulduz, ağ nüvə, narıncı kənar
    x,y,r,t=rad(n); k=R.integers(4,7); ph=R.uniform(0,6.28); sua=np.zeros_like(r)+.36
    for i in range(k): a=ph+i*2*np.pi/k+R.normal(0,.22); d=np.abs(np.angle(np.exp(1j*(t-a)))); sua+=R.uniform(.25,.62)*np.exp(-(d/R.uniform(.10,.22))**2)
    v=np.clip(1-r/(sua*(1+.22*fbm(n,5,4))),0,1); return np.dstack([v**.45,v**.95*.92,v**2.1*.75,np.clip(v*1.6,0,1)])
yaz("alov",sak(alov))
def yan(w=256,h=128):   # yandan: dilim-dilim qaz şırnağı
    x=np.linspace(0,1,w)[None,:].repeat(h,0); y=np.linspace(-1,1,h)[:,None].repeat(w,1); e=.10+.55*np.sin(np.clip(x*1.15,0,1)*np.pi)**.8*(1-x)**.45; n=fbm(256,5,5)[:h,:w]; v=np.clip(1-np.abs(y)/(e*(1+.35*n)+1e-3),0,1)*ss(1,.45,x+.12*n)*ss(0,.04,x); return np.dstack([v**.5,v**1.05*.88,v**2.2*.7,np.clip(v*1.5,0,1)])
yaz("alov_yan",np.concatenate([yan(),yan()],0))
def qan(n=128):
    x,y,r,_=rad(n); im=np.zeros((n,n)); X,Y=np.meshgrid(np.arange(n),np.arange(n))
    for _ in range(26): c=n/2+R.normal(0,.17*n,2); s=abs(R.normal(0,.022))*n+1.0; im=np.maximum(im,np.clip(1.4-np.hypot(X-c[0],Y-c[1])/s,0,1))
    im=np.maximum(im,.38*ss(.75,.1,r+.22*fbm(n,4,4))); l=np.ones((n,n))*.9; return np.dstack([l,l,l,im])
yaz("qan",sak(qan))
def ucurum(n,des,ring,qir,reng_ic,reng_hal,leke):   # güllə izi: dəlik, qopmuş halqa, çatlar, his
    x,y,r,t=rad(n); w=fbm(n,4,4); k=fbm(n,14,3); q=np.interp(t,np.linspace(-np.pi,np.pi,33),np.append(z:=nd.gaussian_filter1d(R.standard_normal(32),.8,mode='wrap'),z[0])); e=ring*(1+.22*q+.12*w); ic=ss(des*1.15,des*.75,r+.02*w); hal=ss(e,e*.86,r); a=np.maximum(hal,leke*ss(1,.2,r+.2*w)*.6)
    cat=np.zeros_like(r)
    for _ in range(qir): a0=R.uniform(-np.pi,np.pi); L=R.uniform(.55,.95); d=np.abs(np.angle(np.exp(1j*(t-a0-.10*np.sin(r*9+a0)))))*r; cat=np.maximum(cat,ss(.018,.004,d)*ss(L,L*.7,r)*(r>des))
    c=np.array(reng_hal)[None,None]*(1+.16*k+.14*w)[...,None]; c=c*(1-.55*ss(e*.75,des,r))[...,None]; c=np.where(hal[...,None]>.05,c,np.array([.12,.11,.10])[None,None]); c=c*(1-ic[...,None])+np.array(reng_ic)[None,None]*ic[...,None]; c=c*(1-.7*cat[...,None]); a=np.maximum(a,cat*.8); a=np.maximum(a,ic)*ss(1,.9,r)
    H=-1.0*ss(e,des*.4,r)*(1+.25*k)-1.2*ic-.4*cat; H=nd.gaussian_filter(H,.8); gy,gx=np.gradient(H); s=n*.045; N=np.dstack([-gx*s,gy*s,np.ones_like(H)]); N/=np.linalg.norm(N,axis=2,keepdims=True); return np.dstack([c,a]),np.dstack([N*.5+.5,a])
for ad,ar in {"beton":(.22,.62,5,[.04,.04,.04],[.80,.78,.74],.45),"kerpic":(.22,.60,3,[.05,.04,.03],[.70,.42,.32],.2),"metal":(.36,.62,0,[.01,.01,.01],[.62,.62,.63],.55),"agac":(.30,.55,2,[.03,.02,.01],[.72,.55,.36],.15),"torpaq":(.30,.80,0,[.07,.05,.04],[.20,.15,.11],.3)}.items():
    a,b=ucurum(128,*ar); yaz("iz_"+ad,a); yaz("iz_"+ad+"_n",b)
def qan_iz(n=256):
    x,y,r,t=rad(n); w=fbm(n,4,5); im=ss(.42,.30,r+.16*w); X,Y=np.meshgrid(np.arange(n),np.arange(n))
    for _ in range(60): c=n/2+R.normal(0,.21*n,2); s=abs(R.normal(0,.016))*n+.8; im=np.maximum(im,np.clip(1.5-np.hypot(X-c[0],Y-c[1])/s,0,1))
    c=np.array([.17,.012,.010])[None,None]*(1+.25*w[...,None]); return np.dstack([np.broadcast_to(c,(n,n,3)),im*ss(1,.85,r)*.92])
yaz("qan_iz",qan_iz())
# baxış vərəqi
L=["duman","parca","alov","alov_yan","qan","iz_beton","iz_kerpic","iz_metal","iz_agac","iz_torpaq","qan_iz"]; W=Image.new("RGB",(230*6,460),(96,110,120))
for i,a in enumerate(L): im=Image.open(O+a+".png").convert("RGBA").resize((220,220)); W.paste(im,(230*(i%6)+5,230*(i//6)+5),im)
W.save("/tmp/claude-1000/s/852114509039/scratchpad/fx/v.png")
