# 6x6 hərbi yük maşını (kabina mühərrikin üstündə), ölçülər mm, +Y ön. Material adları oyunda PBR ilə əvəz olunur.
import sys, os, math
src=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'silah.py')).read().split("def pikatinni")[0]
sys.argv=[a for a in sys.argv]; exec(src)
MAT.update({'boya':((.10,.12,.07),.2,.6),'sasi':((.03,.03,.03),.3,.6),'teker':((.02,.02,.02),0,.9),'brezent':((.13,.14,.09),0,.95),'fara':((.7,.7,.65),.2,.15)})
bpy.ops.wm.read_factory_settings(use_empty=True); kok=bpy.data.objects.new('masin',None); bpy.context.collection.objects.link(kok); g=Hisse('govde')
W=2400
# kabina: yan profil (y,z), ön +Y. y=1050..3450
kab=[(1050,900),(1050,2700),(1180,2790),(2900,2790),(3060,2700),(3400,1850),(3450,1780),(3450,900),(3300,760),(3080,760),(3000,1120),(2700,1290),(2300,1290),(2010,1120),(1930,760),(1050,760)]
k=g.prof(kab,W,'boya',28,0,3)
for x in (-1,1):   # yan pəncərə oyuğu + şüşə, qapı xətti, tutacaq, güzgü, pillə
    a=g.prof([(1900,1900),(1900,2560),(2860,2560),(3130,1900)],60,'boya',0,x*W/2); g.kes(k,a); g.prof([(1905,1905),(1905,2555),(2855,2555),(3125,1905)],8,'suse',0,x*(W/2-24))
    for y0,z0,dy,dz in ((1840,1700,14,1780),(3150,1500,14,560)): g.kub((x*(W/2+2),y0,z0),(10,dy,dz),'sasi',1)
    g.kub((x*(W/2+16),2050,1760),(26,190,34),'sasi',5); g.kub((x*(W/2+150),3080,2250),(150,46,330),'sasi',14); g.kub((x*(W/2+70),3080,2380),(190,18,18),'sasi',3); g.kub((x*(W/2+40),2550,660),(170,460,50),'sasi',8)
    g.torna([(3440,0),(3440,125),(3475,120),(3482,0)],'fara',x*880,1150,28); g.torna([(3430,150),(3470,150),(3474,126),(3444,126)],'sasi',x*880,1150,28); g.kub((x*1120,3462,1400),(110,20,60),'fara',6)
a=g.prof([(3020,1900),(3600,1900),(3300,2600),(2700,2600)],2060,'boya',0); g.kes(k,a); g.prof([(3376,1905),(3390,1905),(3098,2595),(3084,2595)],2056,'suse',0); g.kub((0,3240,2240),(40,40,20),'sasi',4)
g.prof([(3368,1870),(3420,1870),(3130,2640),(3078,2640)],36,'boya',4)   # orta dirək
for i in range(9): g.kub((0,3458,1330+i*48),(1450,26,20),'sasi',4)     # barmaqlıq
g.kub((0,3560,760),(2440,190,270),'boya',30); g.kub((0,3665,720),(300,40,60),'sasi',6)
for x in (-1,1): g.kub((x*700,3660,880),(90,60,130),'sasi',12)
g.kub((0,2100,2840),(1500,600,60),'boya',16)
# şassi
for x in (-1,1): g.kub((x*420,-250,830),(90,6700,190),'sasi',6)
for y in (-3300,-1500,200,1500): g.kub((0,y,830),(840,110,150),'sasi',6)
g.torna([(-420,0),(-420,300),(500,300),(500,0)],'boya',-980,800,30,20); g.kub((960,60,800),(420,760,470),'boya',24)   # yanacaq çəni, alət qutusu
g.torna([(700,0),(700,90),(1500,90),(1500,0)],'sasi',760,1200,20,10)
# bort
Z=1180
g.kub((0,-1450,Z),(2440,4700,70),'agac_d',4) if 'agac_d' in MAT else g.kub((0,-1450,Z),(2440,4700,70),'boya',4)
for x in (-1,1):
    g.kub((x*1215,-1450,Z+330),(36,4700,600),'boya',6)
    for i in range(7): g.kub((x*1240,870-i*775,Z+320),(34,70,640),'boya',6)
    for z in (Z+90,Z+330,Z+570): g.kub((x*1238,-1450,z),(22,4690,34),'boya',5)
for y in (900,-3800): g.kub((0,y,Z+330),(2440,36,600),'boya',6)
for i in range(4): g.kub((-900+i*600,-3822,Z+320),(60,30,600),'boya',5)
# brezent dam: yumru profil (x,z) uzununa
b=Hisse('brezent'); n=26; pr=[]
for i in range(n+1):
    t=math.pi*i/n; pr.append((1228*(abs(math.cos(t))**.42)*(1 if math.cos(t)>=0 else -1),Z+560+1130*(max(0.0,math.sin(t))**.45)))
v=[];f=[];M=36
for j in range(M+1):
    y=905-4710*j/M; s=.985+.015*abs(math.sin(math.pi*j/6.0)); 
    for x,z in pr: v.append((x*s,y,Z+560+(z-Z-560)*(s-.0)))
for j in range(M):
    for i in range(n): q=j*(n+1)+i; f.append((q,q+1,q+n+2,q+n+1))
f.append(tuple(range(n+1))); f.append(tuple(range(M*(n+1),(M+1)*(n+1))))
b._son(b._mesh(v,f),'brezent',0)
# təkərlər
t=Hisse('teker'); R0=610
for y in (2520,-1650,-3050):
    for x in (-1,1):
        cx=x*1010; q=x
        g=1 if cx>0 else -1 # sol təkər sağın güzgüsüdür: bağlı üz həmişə içəri baxır
        t.torna([(cx+g*q,r) for q,r in ((-190,340),(-190,480),(-165,570),(-120,R0-12),(120,R0-12),(165,570),(190,480),(190,340),(150,330),(-150,330))],'teker',y,R0,48,0,'x')
        t.torna([(cx+q*40,0),(cx+q*40,120),(cx+q*70,330),(cx+q*185,345),(cx+q*178,300),(cx+q*90,250),(cx+q*85,130),(cx+q*170,110),(cx+q*176,0)],'boya',y,R0,32,0,'x')
        for i in range(24):
            a=2*math.pi*i/24
            for s in (-1,1): o=t.kub((cx+s*68,y,R0+R0-8),(120,58,34),'teker',4,1); t.don(o,'X',math.degrees(a+(0 if s>0 else math.pi/24)),(cx,y,R0))
        for i in range(8): a=2*math.pi*i/8; o=t.kub((cx+q*96,y,R0+185),(30,26,26),'sasi',3,1); t.don(o,'X',math.degrees(a),(cx,y,R0))
for h in (g,b,t): h.bitir(kok)
S=__import__('mathutils').Matrix.Scale(.001,4)
for o in bpy.data.objects:
    if o.type=='MESH': o.data.transform(S); o.location*=.001
OUT=sys.argv[sys.argv.index('--')+1]
print('MASIN üçbucaq',sum(len(p.vertices)-2 for o in bpy.data.objects if o.type=='MESH' for p in o.data.polygons)); bpy.ops.object.select_all(action='SELECT'); bpy.ops.export_scene.gltf(filepath=OUT+'/masin.glb',use_selection=True,export_yup=True,export_apply=True)
