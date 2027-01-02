# Texnika səsləri: sintez. Dövri səslərin əvvəli və sonu qarışdırılır ki, tikiş eşidilməsin.
import numpy as np, wave, os
from scipy.signal import butter, sosfilt
F=44100; CX=os.path.join(os.path.dirname(os.path.abspath(__file__)),'ses'); G=np.random.default_rng(7)
def sz(x,a=None,b=None,n=2):
    if a and b: s=butter(n,[a,b],'band',fs=F,output='sos')
    elif a: s=butter(n,a,'high',fs=F,output='sos')
    else: s=butter(n,b,'low',fs=F,output='sos')
    return sosfilt(s,x)
def yaz(ad,x,guc=.8,dovr=0):
    if dovr:
        k=int(.35*F); n=int(dovr*F); w=np.linspace(0,1,k); y=x[:n].copy(); y[:k]=x[:k]*np.sqrt(w)+x[n:n+k]*np.sqrt(1-w); x=y
    x=np.tanh(x/np.max(np.abs(x))*1.25); x=x/np.max(np.abs(x))*guc
    with wave.open(f'{CX}/{ad}.wav','wb') as f: f.setnchannels(1); f.setsampwidth(2); f.setframerate(F); f.writeframes((x*32767).astype('<i2').tobytes())
k=lambda t: G.standard_normal(int(t*F))
def impulslar(L,hz,cix,tit=.02,nov=8):
    """dövri partlayışlar (silindr, pər): hər biri bir az fərqli"""
    n=int(L*F); y=np.zeros(n+F); t=0; i=0; g=.75+.25*G.random(nov)
    while t<L: a=int(t*F); q=cix(i); y[a:a+len(q)]+=q*g[i%nov]; t+=1/hz*(1+tit*G.standard_normal()); i+=1
    return y[:n]
# dizel: 12 silindr, 800 dövr/dəq -> 80 Hz
L=4.4; m=int(.03*F); tt=np.arange(m)/F
d=impulslar(L,80,lambda i:np.sin(2*np.pi*(64+6*(i%3))*tt)*np.exp(-tt*120)+.5*G.standard_normal(m)*np.exp(-tt*260),.03,12)
d=sz(d,b=900)*1.0+sz(k(L),60,240)*.10+sz(k(L),900,3200)*.018
yaz('tx_dizel',d,.8,4.0)
# tırtıl: metal bəndlərin şaqqıltısı
m=int(.07*F); tt=np.arange(m)/F
c=impulslar(L,15,lambda i:sum(a*np.sin(2*np.pi*f*(1+.02*G.standard_normal())*tt)*np.exp(-tt*q) for a,f,q in ((1,410,60),(.7,1130,80),(.5,2370,110),(.3,3900,150)))+.8*G.standard_normal(m)*np.exp(-tt*90),.10,7)
yaz('tx_tirtil',sz(c,120,5200)+sz(k(L),80,500)*.12,.7,4.0)
# helikopter: əsas pərin şappıltısı 16 Hz, quyruq pəri, turbin
m=int(.055*F); tt=np.arange(m)/F
h=impulslar(L,16,lambda i:(np.sin(2*np.pi*46*tt)*np.exp(-tt*55)*2.2+G.standard_normal(m)*np.hanning(m)*.55),.006,5)
t=np.arange(int(L*F))/F; h=sz(h,b=1500)+sz(k(L),300,1900)*(.10+.10*np.maximum(0,np.sin(2*np.pi*16*t)))+.05*np.sign(np.sin(2*np.pi*92*t))*.6+.022*np.sin(2*np.pi*3150*t+2*np.sin(2*np.pi*3*t))
yaz('tx_heli',h,.85,4.0)
yaz('tx_heli_ic',sz(h,b=420)+.10*np.sin(2*np.pi*182*t)+.06*np.sin(2*np.pi*731*t)+sz(k(L),b=180)*.5,.8,4.0)
# reaktiv
r=sz(k(L),b=420)*1.6+sz(k(L),500,3800)*.5; r*=1+.25*sz(k(L),b=9)/.02*.02
yaz('tx_reaktiv',r+.03*np.sin(2*np.pi*2100*t),.85,4.0)
# pervaneli pua
p=sum(np.sin(2*np.pi*f*t*(j+1)+j)/(j+1) for j in range(7) for f in (92,)) ; yaz('tx_pua',sz(p,b=1600)+sz(k(L),200,1400)*.12,.6,4.0)
# 125 mm top: yaxın
for v in (0,1):
    L2=3.2; t=np.arange(int(L2*F))/F; x=sz(k(L2),b=5000)*np.exp(-t*26)*2.2+sz(k(L2),b=190+20*v)*np.exp(-t*3.2)*6+np.sin(2*np.pi*np.cumsum(38+70*np.exp(-t*16))/F)*np.exp(-t*4.5)*2.6+sz(k(L2),b=700)*np.exp(-t*2.1)*.9
    x*=np.minimum(t/.0006,1); yaz(f'tx_top_y{v+1}',x,.97)
    L2=4.5; t=np.arange(int(L2*F))/F; x=sz(k(L2),b=150)*np.exp(-t*1.5)*6+np.sin(2*np.pi*np.cumsum(34+30*np.exp(-t*9))/F)*np.exp(-t*2.6)*1.6+sz(k(L2),b=420)*np.exp(-t*3)*1.0; x*=np.minimum(t/.012,1); yaz(f'tx_top_u{v+1}',x,.9)
for v in range(3):
    L2=.9; t=np.arange(int(L2*F))/F; x=sz(k(L2),b=6500)*np.exp(-t*60)*2.4+sz(k(L2),b=420)*np.exp(-t*13)*3.6+np.sin(2*np.pi*np.cumsum(70+120*np.exp(-t*40))/F)*np.exp(-t*17)*1.9; x*=np.minimum(t/.0004,1); yaz(f'tx_otuz_y{v+1}',x,.94)
    L2=1.6; t=np.arange(int(L2*F))/F; x=sz(k(L2),b=300)*np.exp(-t*6)*4+np.sin(2*np.pi*60*t)*np.exp(-t*9); x*=np.minimum(t/.006,1); yaz(f'tx_otuz_u{v+1}',x,.85)
# raket buraxılışı
L2=2.4; t=np.arange(int(L2*F))/F; x=sz(k(L2),b=2600)*np.exp(-t*9)*2.4+(sz(k(L2),500,5200)*1.5+sz(k(L2),b=260)*2.4)*np.minimum(t/.05,1)*np.exp(-t*1.7); yaz('tx_raket_y1',x,.94)
# qüllə mühərriki və paraşüt
L=4.4; t=np.arange(int(L*F))/F; yaz('tx_qulle',sum(np.sin(2*np.pi*f*t+f)*a for f,a in ((212,1),(424,.5),(1272,.35),(2544,.16)))+sz(k(L),900,3000)*.3,.5,4.0)
yaz('tx_kulek',sz(k(L),180,900)*(1+.35*np.sin(2*np.pi*.5*t))+sz(k(L),b=120)*1.4,.7,4.0)
L2=1.1; t=np.arange(int(L2*F))/F; yaz('tx_gunbez1',sz(k(L2),b=900)*(np.exp(-((t-.25)/.09)**2)*3+np.exp(-((t-.5)/.16)**2)*1.2),.9)
print('səslər',len(os.listdir(CX)))
# yaylım qurğusunun raketi: qısa partlayış və uzaqlaşan ulama
for v in range(3):
    L2=2.1; t=np.arange(int(L2*F))/F; f=np.cumsum(620*np.exp(-t*1.1)+140+22*v)/F
    x=sz(k(L2),b=3400)*np.exp(-t*16)*3.0+(sz(k(L2),420,4200)*1.7+sz(k(L2),b=240)*2.6)*np.minimum(t/.03,1)*np.exp(-t*2.3)+np.sin(2*np.pi*f+1.6*sz(k(L2),b=60)*6)*np.exp(-t*2.6)*.22
    x*=np.minimum(t/.0015,1); yaz(f'tx_rszo_y{v+1}',x,.93)
    L2=2.8; t=np.arange(int(L2*F))/F; x=(sz(k(L2),b=330)*3.2+sz(k(L2),180,900)*.9)*np.minimum(t/.09,1)*np.exp(-t*1.7); yaz(f'tx_rszo_u{v+1}',x,.85)
# zərbə xəbərdarlığı: iki tonlu siqnal; radar tutması: qısa fit
def ton(L2,fs,bir): # bir: bir tonun müddəti
    t=np.arange(int(L2*F))/F; y=np.zeros_like(t)
    for i,f in enumerate(fs):
        u=t-i*bir; m=(u>=0)&(u<bir); z=np.minimum(np.minimum(u/.008,(bir-u)/.02),1)*m; y+=z*(np.sin(2*np.pi*f*u)+.35*np.sin(6*np.pi*f*u)+.15*np.sin(10*np.pi*f*u))
    return sz(y,300,4200)
yaz('tx_siren1',ton(.56,(960,720,960,720),.13),.7)
yaz('tx_kilid1',ton(.13,(2350,),.11),.6)
# binanın uçması: çatlama, divarların tökülməsi, uzanan uğultu
L2=5.2; t=np.arange(int(L2*F))/F; x=sz(k(L2),b=170)*np.minimum(t/.25,1)*np.exp(-t*.75)*7+sz(k(L2),180,1500)*np.minimum(t/.12,1)*np.exp(-t*1.0)*1.1
for i in range(70):
    a=int((.05+2.9*G.random()**1.4)*F); m=int((.05+.16*G.random())*F); u=np.arange(m)/F; b=sz(G.standard_normal(m),b=300+1900*G.random())*np.exp(-u*(18+30*G.random()))*(1.2+3.2*G.random()); x[a:a+m]+=b[:len(x)-a]
x*=np.minimum(t/.004,1)*np.minimum((L2-t)/.6,1); yaz('tx_ucqun1',x,.95)
