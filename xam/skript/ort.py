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
