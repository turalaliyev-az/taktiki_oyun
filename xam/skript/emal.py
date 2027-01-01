# Real silah yazıları -> oyun səsləri. ses/<patron>_{y,o,u}N.wav : yaxın (stereo), orta, uzaq (mono)
import os, subprocess, numpy as np
from scipy import signal
from scipy.io import wavfile
R="/home/tural/taktiki_oyun/xam/ff/a/Prepared SFX Library"; O="/home/tural/taktiki_oyun/oyun/ses"; os.makedirs(O,exist_ok=True); SR=44100
rng=np.random.default_rng(7)
def oxu(f):
    raw=subprocess.run(["ffmpeg","-v","error","-i",os.path.join(R,f),"-ac","2","-ar",str(SR),"-f","f32le","-"],capture_output=True).stdout
    return np.frombuffer(raw,np.float32).reshape(-1,2).astype(np.float64)
def kes(f,uz,ara=1.2):   # ayrı-ayrı atəşlər
    x=oxu(f); w=int(.001*SR); e=np.abs(x).max(1); e=e[:len(e)//w*w].reshape(-1,w).max(1); pk=e.max(); on=[]; son=-1e9
    for i,v in enumerate(e):
        if v>pk*.30:
            if i-son>ara*1000: on.append(i)
            son=i
    out=[]
    for k,i in enumerate(on):
        a=max(0,(i-3)*w); b=min(len(x),a+int(uz*SR)); 
        if k+1<len(on): b=min(b,(on[k+1]-15)*w)
        y=x[a:b].copy(); n=int(.18*SR); y[-n:]*=np.linspace(1,0,n)[:,None]**1.5; out.append(y)
    return out
def suz(x,tip,f,o=2): return signal.sosfilt(signal.butter(o,f,tip,fs=SR,output='sos'),x,axis=0)
def rez(x,k): return signal.resample(x,int(len(x)/k),axis=0)   # k<1: alçaq ton
def norm(x,p=.95): return x/np.abs(x).max()*p
def doy(x,g): return np.tanh(x*g)/np.tanh(g)      # yumşaq doyma: qulağın/mikrofonun real sıxılması
def qar(a,b,gb,gec=0):
    n=max(len(a),len(b)+gec); y=np.zeros((n,a.shape[1])); y[:len(a)]+=a; y[gec:gec+len(b)]+=b*gb; return y
def zerb(f0,sn,uz,g):    # lülə təzyiqinin alçaq tezlikli zərbəsi
    t=np.arange(int(uz*SR))/SR; s=np.sin(2*np.pi*(f0*t+f0*.9*(1-np.exp(-t*28))/28))*np.exp(-t*sn)*np.minimum(1,t*900); return np.stack([s,s],1)*g
def aks(uz,sn,lp):        # açıq sahə əks-sədası: seyrək əkslər + diffuz quyruq
    n=int(uz*SR); t=np.arange(n)/SR; h=rng.standard_normal((n,2))*np.exp(-t*sn)[:,None]*np.minimum(1,t*9)[:,None]*.05
    for _ in range(9): i=int(rng.uniform(.06,.75)*SR); h[i:i+30]+=rng.uniform(-.5,.5,(1,2))*np.exp(-i/SR*3)
    return suz(h,'low',lp)
def yaz(ad,x,p=.95):
    x=norm(x,p); 
    if x.shape[1]==1: x=x[:,0]
    wavfile.write(f"{O}/{ad}.wav",SR,(x*32767).astype(np.int16))
P={ # patron: yaxın, orta, ton, zərbə(f, sönmə, güc), doyma
 "5.56":(["AR-15/D_32P.wav"],["AR-15/D_24P.wav"],1.0,(78,24,.34),2.2),
 "7.62x39":(["AK-47/C_28P.wav"],["AK-47/C_31P.wav","SKS/U_19P.wav"],1.0,(66,20,.42),2.3),
 "7.62x51":(["Tikka/W_29P.wav","1917/B_24P.wav"],["Tikka/W_24P.wav","1917/B_16P.wav"],1.02,(60,17,.46),2.3),
 "7.62x54R":(["Mosin Nagant/M_21P.wav"],["Mosin Nagant/M_26P.wav"],1.0,(58,16,.46),2.4),
 ".338":(["1917/B_24P.wav","Tikka/W_29P.wav"],["1917/B_16P.wav","Mosin Nagant/M_26P.wav"],.86,(44,11,.62),2.6),
 "9x19":(["Walther PPQ/X_39P.wav"],["Walther PPQ/X_31P.wav"],1.0,(105,34,.25),2.0)}
for ad,(ya,om,k,z,g) in P.items():
    Y=[rez(q,k) for f in ya for q in kes(f,1.9)]; M=[rez(q,k) for f in om for q in kes(f,2.4)]
    n=0
    for i in range(4):
        a=norm(suz(Y[i%len(Y)],'high',32)); m=norm(suz(M[i%len(M)],'high',60)); a=rez(a,1+[-.0,.012,-.014,.02][i])
        x=qar(a,suz(m,'low',5200),.34,int(.004*SR)); x=qar(x,zerb(*z[:2],.35,z[2]),1.0,int(.0015*SR)); x=doy(norm(x),g); x=x[:int(1.7*SR)]; q=int(.5*SR); x[-q:]*=np.linspace(1,0,q)[:,None]**2; yaz(f"{ad.lstrip(chr(46))}_y{i}",x)
    for i in range(3):
        m=norm(suz(M[i%len(M)],'high',45)); m=rez(m,1+[0,.015,-.018][i]); x=qar(m,zerb(z[0]*.9,z[1]*.8,.4,z[2]*.6),1.0,40); x=doy(norm(x),1.8)[:int(2.1*SR)]; q=int(.6*SR); x[-q:]*=np.linspace(1,0,q)[:,None]**2; yaz(f"{ad.lstrip(chr(46))}_o{i}",x.mean(1,keepdims=True))
    for i in range(3):   # uzaq: hava yüksək tezlikləri udur, relyefdən əks-səda gəlir
        m=norm(M[(i+1)%len(M)])[:int(.35*SR)]; m[-2000:]*=np.linspace(1,0,2000)[:,None]; d=suz(m,'low',1500); h=aks(2.8,2.3,900); w=signal.fftconvolve(suz(m,'low',1000),h,axes=0); x=qar(norm(d),norm(w),.55); x=qar(x,zerb(z[0]*.8,z[1]*.45,.7,.5),1.0,30); x=x[:int(3.0*SR)]; q=int(.8*SR); x[-q:]*=np.linspace(1,0,q)[:,None]**2; yaz(f"{ad.lstrip(chr(46))}_u{i}",x.mean(1,keepdims=True))
    print(ad,len(Y),len(M))
# səsüstü güllənin şaqqıltısı: N-dalğa + yer əksi + qısa əks-səda
for i in range(4):
    n=int(.55*SR); x=np.zeros((n,2)); d=[13,16,19,15][i]; N=1-2*np.arange(d)/(d-1); x[4:4+d]+=N[:,None]; g=int([.0021,.0034,.0046,.0028][i]*SR); x[4+g:4+g+d]-=N[:,None]*.55
    h=aks(.55,9,5200); w=signal.fftconvolve(x,h,axes=0)[:n]; x=norm(suz(x,'low',13000))+norm(w)*.42; yaz(f"saqqilti{i}",x.mean(1,keepdims=True))
# fit: çox yaxından keçən güllə
for i in range(3):
    t=np.arange(int(.32*SR))/SR; z=rng.standard_normal(len(t)); f=np.interp(t,[0,.09,.32],[6500,3800,1500]); y=np.zeros_like(z); a=b=0.0
    for j in range(len(t)):
        w=2*np.pi*f[j]/SR; r=.965; c=2*r*np.cos(w)*a-r*r*b+z[j]; b=a; a=c; y[j]=c
    yaz(f"fit{i}",(y*np.exp(-((t-.07)/.055)**2))[:,None],.8)
