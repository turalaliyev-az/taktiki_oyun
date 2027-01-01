import sys; exec(open(sys.argv[1]).read())
K="/home/tural/taktiki_oyun/xam/kenney"
def ox(f): 
    raw=subprocess.run(["ffmpeg","-v","error","-i",f"{K}/{f}.ogg","-ac","1","-ar",str(SR),"-f","f32le","-"],capture_output=True).stdout
    x=np.frombuffer(raw,np.float32).astype(np.float64); e=np.abs(x); i=int(np.argmax(e>e.max()*.12)); return x[max(0,i-60):][:,None]
def zer(uz,sn,lp,hp=30): n=int(uz*SR); t=np.arange(n)/SR; return suz(suz(rng.standard_normal((n,1))*np.exp(-t*sn)[:,None],'low',lp),'high',hp)
def son(x,uz,sn=0): x=x[:int(uz*SR)].copy(); t=np.arange(len(x))/SR; x*=np.exp(-t*sn)[:,None]; q=min(len(x)//3,4000); x[-q:]*=np.linspace(1,0,q)[:,None]; return x
def q1(a,b,g,gec=0): 
    n=max(len(a),len(b)+gec); y=np.zeros((n,1)); y[:len(a)]+=a; y[gec:gec+len(b)]+=b*g; return y
def ton(f,sn,uz): t=np.arange(int(uz*SR))/SR; return (np.sin(2*np.pi*f*t)*np.exp(-t*sn))[:,None]
A="mw/a/"; B="br/a/bfh1_"; S="st/a/"
for i,f in enumerate([A+"metal_hit_01",A+"metal_hit_02",B+"metal_hit_01",B+"metal_hit_03",A+"metal_hit_04"]):   # güllə poladda: qısa sərt şaqqıltı + cisim cingiltisi
    yaz(f"metal{i}",doy(norm(q1(norm(rez(son(ox(f),.8),1.12)),norm(zer(.05,130,12000,900)),.8)),1.8))
for i,(f,g) in enumerate([(B+"rock_hit_01",B+"rock_falling_04"),(B+"rock_breaking_03",B+"rock_falling_06"),(B+"hit_04",B+"rock_falling_08"),(B+"rock_breaking_01",B+"rock_falling_02"),(B+"rock_hit_01",B+"rock_falling_05")]):
    x=q1(norm(zer(.09,75,9000,200)),norm(son(ox(f),.35,7)),.9,30); yaz(f"das{i}",doy(norm(q1(x,norm(suz(son(ox(g),.9,2.5),'high',400)),.35,int(.09*SR))),1.7))
for i,(f,g) in enumerate([(A+"wood_hit_05","wood_breaking_01"),(A+"wood_hit_01","wood_breaking_03"),(A+"wood_hit_09","wood_breaking_02"),(A+"wood_hit_06","wood_breaking_04")]):
    yaz(f"agac{i}",doy(norm(q1(q1(norm(son(ox(f),.4,6)),norm(zer(.04,150,8000,500)),.7),norm(son(ox(B+g),.5,5)),.5,int(.012*SR))),1.6))
for i in range(4): yaz(f"suse{i}",son(ox(B+f"glass_breaking_0{[1,2,4,6][i]}"),1.6))
for i in range(4):   # torpaq: küt zərbə + səpələnən torpaq
    x=q1(norm(zer(.30,24,420,40)),norm(ton(95-i*9,34,.2)),.7); yaz(f"torpaq{i}",doy(norm(q1(q1(x,norm(zer(.05,95,5200,300)),.35),norm(son(ox(S+["leaves01","mud02","gravel","leaves02"][i]),.5,5)),.28,int(.10*SR))),1.7))
for i in range(4):   # bədən
    yaz(f"beden{i}",doy(norm(q1(norm(suz(son(ox(B+["hit_05","hit_09","hit_11","hit_10"][i]),.22,14),'low',2600)),norm(ton(120-i*8,48,.12)),.8)),1.8))
for i,f in enumerate(["leaves01","leaves02","mud02","leaves01"]): yaz(f"addim{i}",son(rez(ox(S+f),[1,1,1,.9][i]),.45),.8)
for i,f in enumerate(["stone01","gravel","stone01","gravel"]): yaz(f"addimb{i}",son(rez(ox(S+f),[1,1,.9,1.1][i]),.45),.8)
for i,f in enumerate(["wood01","wood02","wood03"]): yaz(f"addimt{i}",son(ox(S+f),.45),.8)
# mexanizm: real metal və taxta zərbələrinin sönən hissələri
def sq(w,m,hp,sw,sm,g): return q1(norm(suz(son(ox(A+w),.14,sw),'high',hp)),norm(suz(son(ox(A+m),.12,sm),'high',1500)),g)
C1=sq("wood_hit_05","metal_hit_01",250,38,60,.55); C2=sq("wood_hit_02","metal_hit_05",350,45,48,.8); C3=sq("wood_hit_09","metal_hit_03",500,60,70,1.0)
sur=norm(suz(son(ox(A+"metal_open_01"),.16,8),'high',900))
yaz("daraq_cix",q1(q1(C3*.7,sur,.25,900),C1,.45,int(.11*SR)),.8); yaz("daraq_otur",q1(q1(C1*.55,sur,.15,300),C2,1.0,int(.075*SR)),.9)
yaz("surgu",q1(q1(C3*.6,sur,.3,500),C2,1.0,int(.085*SR)),.9); yaz("surgu_ac",q1(q1(C2*.8,sur,.35,600),C3,.7,int(.10*SR)),.85)
yaz("toxunma",q1(son(suz(ox(S+"leaves02"),'low',2600),.2,14),norm(C1),.12,int(.05*SR)),.5); yaz("klik",son(C3,.06,40),.7)
yaz("daraq_dus",q1(q1(norm(son(ox(A+"metal_falling_02"),.5,7)),norm(son(ox(S+"mud02"),.2,10)),.6),C1,.4,int(.13*SR)),.8)
# partlayış: böyük atəş yazısının 3 dəfə yavaşıdılmışı + zərbə + qaya tökülməsi
def bu(f,k): return rez(norm(kes(f,1.2)[0]).mean(1,keepdims=True),k)
def hs(uz,sn,lp): return aks(uz,sn,lp).mean(1,keepdims=True)
a=bu("Mosin Nagant/M_26P.wav",.34); b=bu("CD/H_16P.wav",.42); n=int(3.6*SR); t=np.arange(n)/SR
z=(np.sin(2*np.pi*(30*t+26*(1-np.exp(-t*14))/14*3))*np.exp(-t*4.2))[:,None]
x=q1(q1(norm(a),norm(b),.8),z,1.1); x=q1(x,norm(zer(.12,45,14000,300)),.8); x=doy(norm(x),3.2); w=signal.fftconvolve(suz(x[:int(.5*SR)],'low',900),hs(3.2,1.7,700),axes=0); x=q1(x,norm(w),.45)
for g,f in enumerate(["rock_falling_01","rock_falling_03","rock_falling_09"]): x=q1(x,norm(ox(B+f)),.16,int((.45+.35*g)*SR))
yaz("partlayis",son(x,4.4,.35)); 
u=suz(x[:int(.7*SR)],'low',380); w=signal.fftconvolve(u,hs(3.6,1.2,420),axes=0); yaz("partlayis_u",son(q1(norm(u),norm(w),.9),4.0,.4))
u=suz(a[:int(.6*SR)],'low',260); w=signal.fftconvolve(u,hs(3.0,1.5,320),axes=0); yaz("top_uzaq",son(q1(norm(u)*.7,norm(w),1.0),3.4,.5))
print({f:round(len(ox(S+f))/SR,2) for f in ["leaves01","leaves02","mud02","gravel","stone01","wood01"]})
