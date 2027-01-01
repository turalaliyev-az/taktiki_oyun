# Blender: real ölçülü silah modelləri (mm). +Y lülə istiqaməti, +Z yuxarı, lülə oxu z=0.
import bpy, math, sys, os
from mathutils import Vector
OUT=sys.argv[sys.argv.index('--')+1]; os.makedirs(OUT,exist_ok=True); FOTO='foto' in sys.argv
R=math.radians
MAT={'metal':((.030,.031,.033),.85,.40),'metal_k':((.16,.16,.165),1,.30),'alum':((.026,.027,.030),.55,.48),'alum_k':((.13,.13,.135),.8,.38),
 'polimer':((.022,.022,.021),0,.62),'polimer_k':((.045,.045,.043),0,.5),'tan':((.235,.175,.105),.1,.6),'tan_k':((.33,.26,.17),.2,.5),
 'taxta':((.115,.040,.014),0,.36),'taxta_k':((.19,.075,.027),0,.36),'mis':((.72,.44,.16),1,.28),'parlaq':((.42,.42,.43),1,.24),'rezin':((.012,.012,.012),0,.85),'suse':((.05,.08,.12),.2,.04),'ucluq':((.55,.24,.10),1,.32)}
def mat(n):
    m=bpy.data.materials.get(n)
    if not m:
        m=bpy.data.materials.new(n); m.use_nodes=True; b=next(x for x in m.node_tree.nodes if x.type=='BSDF_PRINCIPLED'); c,me,r=MAT[n]
        b.inputs['Base Color'].default_value=(*c,1); b.inputs['Metallic'].default_value=me; b.inputs['Roughness'].default_value=r
    return m
class Hisse:
    """bir hərəkətli hissə: çoxlu primitivdən bir obyekt"""
    def __init__(s,ad,pivot=(0,0,0)): s.ad=ad; s.o=[]; s.p=Vector(pivot)
    def _son(s,o,m,bev,seg=2,buc=30):
        o.data.materials.append(mat(m)); k=m+'_k'
        if k in MAT: o.data.materials.append(mat(k))
        if bev>0:
            b=o.modifiers.new('b','BEVEL'); b.width=bev; b.segments=seg; b.limit_method='ANGLE'; b.angle_limit=R(buc); b.miter_outer='MITER_ARC'
            if k in MAT and bev<2.6: b.material=1
        s.o.append(o); return o
    def _mesh(s,v,f):
        me=bpy.data.meshes.new('m'); me.from_pydata([Vector(x) for x in v],[],f); me.update(); o=bpy.data.objects.new('o',me); bpy.context.collection.objects.link(o)
        import bmesh; bm=bmesh.new(); bm.from_mesh(me); bmesh.ops.recalc_face_normals(bm,faces=bm.faces); bm.to_mesh(me); bm.free(); return o
    def prof(s,pts,w,m,bev=1.0,x=0,seg=2,w2=None):
        """(y,z) profilini x oxu üzrə w enində çıxart"""
        n=len(pts); a=w/2; v=[(x-a,y,z) for y,z in pts]+[(x+a,y,z) for y,z in pts]
        f=[tuple(range(n)),tuple(range(2*n-1,n-1,-1))]+[(i,(i+1)%n,(i+1)%n+n,i+n) for i in range(n)]
        return s._son(s._mesh(v,f),m,bev,seg)
    def kub(s,c,d,m,bev=.8,seg=2): 
        y,z=c[1],c[2]; return s.prof([(y-d[1]/2,z-d[2]/2),(y+d[1]/2,z-d[2]/2),(y+d[1]/2,z+d[2]/2),(y-d[1]/2,z+d[2]/2)],d[0],m,bev,c[0],seg)
    def torna(s,pr,m,x=0,z=0,seg=40,bev=0,ox='y',c=0):
        """fırlanma cismi: [(ox boyunca, radius)]"""
        v=[];f=[];n=len(pr)
        for y,r in pr:
            for i in range(seg):
                a=2*math.pi*i/seg; p,q=r*math.cos(a),r*math.sin(a)
                v.append((x+p,y,z+q) if ox=='y' else ((y,x+p,z+q) if ox=='x' else (x+p,c+q,y)))
        for j in range(n-1):
            for i in range(seg): f.append((j*seg+i,j*seg+(i+1)%seg,(j+1)*seg+(i+1)%seg,(j+1)*seg+i))
        if pr[0][1]>0: f.append(tuple(range(seg)))
        if pr[-1][1]>0: f.append(tuple(range((n-1)*seg,n*seg)))
        return s._son(s._mesh(v,f),m,bev)
    def boru(s,y0,y1,r1,r0,m,x=0,z=0,seg=44):
        v=[];f=[]
        for y,r in ((y0,r1),(y1,r1),(y1,r0),(y0,r0)):
            for i in range(seg): a=2*math.pi*i/seg; v.append((x+r*math.cos(a),y,z+r*math.sin(a)))
        for j in range(4):
            for i in range(seg): f.append((j*seg+i,j*seg+(i+1)%seg,((j+1)%4)*seg+(i+1)%seg,((j+1)%4)*seg+i))
        return s._son(s._mesh(v,f),m,.5)
    def kes(s,o,alet):
        """alet obyektini o-dan çıxart"""
        if alet in s.o: s.o.remove(alet)
        for md in list(alet.modifiers): alet.modifiers.remove(md)
        b=o.modifiers.new('k','BOOLEAN'); b.object=alet; b.operation='DIFFERENCE'; b.solver='EXACT'
        o.modifiers.move(len(o.modifiers)-1,0); bpy.context.view_layer.objects.active=o; bpy.ops.object.modifier_apply(modifier='k'); bpy.data.objects.remove(alet)
        return o
    def don(s,o,ox,buc,mer):
        from mathutils import Matrix
        M=Matrix.Translation(mer)@Matrix.Rotation(R(buc),4,ox)@Matrix.Translation(-Vector(mer)); o.data.transform(M); return o
    def bitir(s,kok):
        for o in s.o:
            bpy.context.view_layer.objects.active=o
            for md in list(o.modifiers): bpy.ops.object.modifier_apply(modifier=md.name)
        bpy.ops.object.select_all(action='DESELECT')
        for o in s.o: o.select_set(True)
        bpy.context.view_layer.objects.active=s.o[0]; bpy.ops.object.join(); o=bpy.context.object; o.name=s.ad; o.data.name=s.ad
        o.data.transform(__import__('mathutils').Matrix.Translation(-s.p)); o.location=s.p; o.parent=kok
        o.data.polygons.foreach_set('use_smooth',[True]*len(o.data.polygons)); o.data.set_sharp_from_angle(angle=R(32)); return o
def nokte(kok,ad,p): e=bpy.data.objects.new(ad,None); bpy.context.collection.objects.link(e); e.location=p; e.parent=kok
def pikatinni(h,y0,y1,z,m='alum',x=0):
    h.prof([(y0,z-3),(y1,z-3),(y1,z+3.2),(y0,z+3.2)],15.6,m,.3,x); y=y0+2.5
    while y+5<y1: h.kub((x,y+2.3,z+5),(21.2,4.75,5.2),m,.7,1); y+=10
def patron(h,p,L,d,m2='ucluq',boyun=None,egim=0):
    """üfüqi patron: gilz + güllə, +Y"""
    x,y,z=p; g=L*.66; b=boyun or d*.66
    a=h.torna([(y,d*.5),(y+1.2,d*.5),(y+1.4,d*.43),(y+2.2,d*.43),(y+2.6,d*.5),(y+g*.78,d*.47),(y+g*.88,b*.5+.3),(y+g,b*.5+.3)],'mis',x,z,20)
    c=h.torna([(y+g-.5,b*.5),(y+g+(L-g)*.35,b*.49),(y+g+(L-g)*.7,b*.33),(y+L,b*.06)],m2,x,z,20)
    if egim: h.don(a,'X',egim,(x,y,z)); h.don(c,'X',egim,(x,y,z))
def durbin(h,y,z,L,r,ro,re,m='metal'):
    h.torna([(y-L*.5,re*.82),(y-L*.5+4,re),(y-L*.5+42,re),(y-L*.5+58,r),(y+L*.5-85,r),(y+L*.5-60,ro),(y+L*.5-3,ro),(y+L*.5,ro*.96)],m,0,z,48)
    h.torna([(y+L*.5+.3,0.01),(y+L*.5+.35,ro*.88)],'suse',0,z,40); h.torna([(y-L*.5-.35,re*.74),(y-L*.5-.3,0.01)],'suse',0,z,40)
    yc=y-6; h.torna([(yc-19,r+2.5),(yc-17,r+4),(yc+17,r+4),(yc+19,r+2.5)],m,0,z,40)
    h.torna([(z+r,11),(z+r+9,11),(z+r+9,12.5),(z+r+20,12.5),(z+r+21,11.5)],m,0,0,36,0,'z',yc); h.torna([(r,11),(r+8,11),(r+8,12.5),(r+18,12.5),(r+19,11.5)],m,yc,z,36,0,'x'); h.torna([(-r-15,11),(-r-14,12),(-r,12)],m,yc,z,36,0,'x')
def halqa(h,y,z,r,zr,m='alum'):
    h.torna([(y-9,r+.2),(y-9,r+4),(y+9,r+4),(y+9,r+.2)],m,0,z,40); h.kub((0,y,(z-r+zr)/2+3),(18,18,z-r-zr+6),m,1.2); h.kub((0,y,zr+4),(30,20,9),m,1); 
    for k in (-1,1): h.torna([(k*(r+1)-4,2.6),(k*(r+1)+4,2.6)],'metal',y,z,12,0,'x')
def kolimator(h,y,z,zr):
    h.boru(y-24,y+24,20.2,18.0,'alum',0,z); h.boru(y-26,y-20,21.2,18.4,'alum',0,z); h.boru(y+19,y+27,21.4,18.4,'alum',0,z)
    h.prof([(y-20,zr-1),(y+20,zr-1),(y+16,z-16),(y-16,z-16)],17,'alum',1.2); h.kub((0,y,zr+3.5),(31,42,10),'alum',1.2); h.torna([(14,4.2),(21,4.2)],'metal',y,zr+3.5,20,0,'x')
    h.torna([(z+18,7.5),(z+26,7.5),(z+27,6.5)],'alum',0,0,28,0,'z',y-8); h.torna([(18,7.5),(27,7.5),(28,6.5)],'alum',y-8,z,28,0,'x')
    s=h.torna([(y+16,0.01),(y+16.4,17.9)],'suse',0,z,40)

def ar(ad,k,lule,qund_r,dq,opt,renk='alum',pol='polimer'):
    """AR tipli tüfəng. k: qəbuledici miqyası, lule: ağız y, dq: 'stanag' | 'sr'"""
    kok=bpy.data.objects.new(ad,None); bpy.context.collection.objects.link(kok); g=Hisse('govde'); K=lambda pts:[(y*k,z*k) for y,z in pts]
    u=g.prof(K([(-134,-14),(-134,11),(-127,20),(-118,23.5),(62,23.5),(62,-14)]),34*k,renk,2.2,0,3)
    c=g.kub((17*k,-8*k,6.5*k),(16*k,66*k,17*k),renk,0); g.kes(u,c)
    pikatinni(g,-126*k,62*k,24.8*k)
    lo=g.prof(K([(-137,-14.4),(-137,-26),(-126,-35),(-98,-38),(-90,-43),(-36,-43),(-33,-74),(35,-81),(38,-70),(38,-20),(58,-20),(60,-14.4)]),30*k,renk,2.0,0,3)
    g.prof(K([(-34,-44),(-32,-79),(37,-86),(37,-60),(36,-44)]),35*k,renk,2.2,0,3)   # daraq yuvası
    g.torna([(-139*k,18.5*k),(-137*k,19.5*k),(-124*k,19.5*k),(-122*k,18*k)],renk,0,-1*k,40)
    for y,z in ((-122,-20),(48,-19),(-66,-28),(-88,-26)): g.torna([(-15.8*k,3*k),(15.8*k,3*k)],'metal',y*k,z*k,16,0,'x')
    g.prof(K([(-92,-43),(-90,-66),(-84,-70),(-42,-70),(-34,-62),(-34,-58),(-43,-66.6),(-83,-66.6),(-87,-63),(-88,-43)]),11*k,renk,.6)    # tətik qoruyucusu
    for sx in (-1,1):   # seçici
        g.torna([(sx*15,5.2),(sx*18.2,5.2)],'metal',-88*k,-26*k,20,0,'x'); g.kub((sx*(18.2),-80*k,-26*k),(2.4,20,5),'metal',.7)
    g.kub((17*k,-40*k,-31*k),(4,9,9),'metal',1.2); g.prof(K([(-28,-24),(-14,-22),(-14,-33),(-24,-36)]),4,'metal',.8,-16.5*k)   # daraq düyməsi, sürgü dayağı
    fa=g.torna([(0,6),(15,6),(15,7.2),(21,7.2)],'metal',0,0,24); fa.data.transform(__import__('mathutils').Matrix.Translation((17*k,-98*k,7*k))@__import__('mathutils').Matrix.Rotation(R(152),4,'Z'))
    g.prof(K([(-56,1),(-44,1),(-44,16),(-54,16)]),7,renk,1.4,18.5*k)   # gilz yönləndirici
    g.prof(K([(-40,-3.5),(26,-3.5),(26,-5.5),(-40,-5.5)]),13,'metal',.4,23*k)  # açıq toz qapağı
    # tutacaq
    gr=g.prof(K([(-100,-36),(-68,-43),(-71,-58),(-78,-74),(-92,-131),(-96,-134),(-126,-127),(-128,-122),(-117,-84),(-118,-66),(-126,-52),(-122,-42)]),27*k,pol,7,0,4)
    for i in range(6): g.kub((0,(-99-i*3.0)*k,(-78-i*8)*k),(28.2*k,24*k,1.6),pol,.5,1)
    # qundaq
    g.torna([(-300*k,14.5),(-137*k,14.5)],renk,0,-1,32)
    st=g.prof([(-196*k,17),(-206*k,20),(-322*k,20),(-331*k,14),(-333*k,-104),(-326*k,-112),(-306*k,-112),(-296*k,-100),(-262*k,-46),(-232*k,-30),(-196*k,-24)],40,pol,6,0,4)
    c=g.prof([(-312*k,-34),(-268*k,-24),(-268*k,-32),(-300*k,-84),(-312*k,-90)],60,pol,0); g.kes(st,c); g.prof([(-331*k,16),(-338*k,14),(-340*k,-106),(-333*k,-110)],36,'rezin',2.5,0,3)
    # lülə, qaz borusu, ön hissə
    y0=62*k; g.torna([(y0,12.5),(y0+30,12),(y0+34,9.4),(qund_r-20,9.4),(qund_r,8.6),(lule-2,8.6),(lule,8)],'metal',0,0,36)
    hg=g.torna([(y0,23),(y0+3,24.5),(qund_r-3,24.5),(qund_r,23)],renk,0,-1,8); g.don(hg,'Y',22.5,(0,0,-1))
    pikatinni(g,y0+1,qund_r-2,24.8*k)
    y=y0+34
    while y+34<qund_r-6:
        for a in (0,180,270):
            t=g.kub((25.5,y+16,-1),(5,32,7),'rezin',2.4); g.don(t,'Y',a,(0,0,-1))
        y+=42
    # alov söndürən
    fh=g.torna([(lule-4,9),(lule-2,11),(lule+8,11),(lule+10,10.6),(lule+42,10.6),(lule+44,9.8)],'metal',0,0,32); 
    for i in range(5): c=g.kub((9,lule+26,0),(8,26,2.6),'metal',0); g.don(c,'Y',-90+(i-2)*50 -180,(0,0,0)); g.kes(fh,c)
    c=g.torna([(lule+16,4),(lule+50,4)],'metal',0,0,20); g.kes(fh,c)
    if opt=='kolimator':
        kolimator(g,14,68,28); g.kub((0,qund_r-52,38),(34,70,15),'tan',2.5,3); g.torna([(qund_r-17,5),(qund_r-13,5)],'suse',8,38,20); g.torna([(qund_r-17,3.5),(qund_r-13,3.5)],'suse',-8,38,20); h=68
        g.prof([(-122*k,28),(-108*k,28),(-108*k,33),(-120*k,34)],24,'alum',1)
    else:
        durbin(g,-20,76,300,15,27,20); halqa(g,-72,76,15,28); halqa(g,30,76,15,28); h=76
        for s in (-1,1): t=g.torna([(qund_r-20,6),(qund_r-150,5),(qund_r-156,8),(qund_r-170,8)][::-1],'metal',s*17,-34,20)
        g.kub((0,qund_r-18,-30),(46,22,14),'metal',2)
    g.bitir(kok)
    # daraq
    d=Hisse('daraq',(2*k,0,-60*k))
    if dq=='stanag':
        n=16; on=[];ar_=[]
        for i in range(n+1):
            t=i/n; z=-36-152*t; e=26*max(0,t-.18)**1.6; ar_.append((-29.5+e,z-2*t)); on.append((31+e,z-11*t))
        d.prof(ar_+on[::-1],22.6,'alum',1.6,0,3); e0,e1=ar_[-1],on[-1]; d.prof([(e0[0]-2,e0[1]+1),(e0[0]-2,e0[1]-6),(e1[0]+3,e1[1]-6),(e1[0]+3,e1[1]+1)],26,'metal',1.4)
        for q in (.33,.66):
            r=[(a[0]+(b[0]-a[0])*q-3,a[1]+(b[1]-a[1])*q) for a,b in zip(ar_[4:],on[4:])]; d.prof(r+[(y+6,z) for y,z in r[::-1]],24.2,'alum',.6)
        for j in range(3): patron(d,((-1)**j*5,-27,-29.5-j*5.5),57,9.5,'ucluq',5.9)
    else:
        d.prof([(-38,-40),(-36,-168),(42,-172),(42,-40)],25.5,'alum',2,0,3); d.prof([(-41,-166),(-41,-174),(46,-178),(46,-170)],29,'metal',1.5)
        for q in (-14,14): d.prof([(q-4,-90),(q-4,-160),(q+4,-160),(q+4,-90)],27,'alum',.7)
        for j in range(3): patron(d,((-1)**j*5.5,-33,-33-j*7),71,11.9,'ucluq',7.8)
    d.bitir(kok)
    b=Hisse('surgu',(0,0,0)); b.torna([(-100*k,11.6*k),(26*k,11.6*k)],'parlaq',0,2*k,32); b.kub((9*k,-20*k,8*k),(5,24,3),'metal',.6); b.bitir(kok)
    c=Hisse('cekme',(0,0,0)); c.kub((0,-139*k,17*k),(44*k,9,8),renk,1.8,3); c.kub((0,-110*k,20*k),(12,60,4),renk,.5); c.kub((-18*k,-140*k,17*k),(12,13,9),'metal',1.5); c.bitir(kok)
    t=Hisse('tetik',(0,-62*k,-42*k)); t.prof(K([(-66,-40),(-58,-40),(-58,-52),(-54,-62),(-56,-64),(-62,-56)]),7,'metal',1.2); t.bitir(kok)
    for n,p in (('agiz',(0,lule+46,0)),('nisan',(0,-60,h)),('sag_el',(0,-96*k,-72*k)),('sol_el',(0,min(qund_r-70,y0+130),-26)),('gilz',(22*k,-10*k,7*k)),('daraq_yeri',(2,0,-60*k))): nokte(kok,n,p)
    return kok

def akm():
    kok=bpy.data.objects.new('akm',None); bpy.context.collection.objects.link(kok); g=Hisse('govde')
    r=g.prof([(-178,-46),(-178,2),(72,2),(72,-30),(66,-44),(44,-48),(-36,-48),(-60,-46)],33,'metal',1.6,0,3)
    # qapaq
    n=12; v=[(-16.5+0,0)]; 
    cp=g.torna([(-172,17.5),(-168,18.6),(26,18.6),(30,17)],'metal',0,3.5,40)
    for y in (-150,-128,-106,-84,-62,-40): g.torna([(y-3,18.4),(y-1.5,19.8),(y+1.5,19.8),(y+3,18.4)],'metal',0,3.5,40)
    c=g.kub((16,-22,8),(12,86,13),'metal',0); g.kes(cp,c)
    g.torna([(-176,5),(-170,5)],'metal',0,14,20)
    # seçici qolu
    s=g.prof([(-96,-6),(-90,2),(-80,2),(20,-3),(20,-9),(-84,-14),(-94,-12)],2.2,'metal',.6,18); g.torna([(16,7),(19.6,7)],'metal',-88,-6,24,0,'x'); g.kub((20.5,14,-8),(5,8,9),'metal',1.2)
    for y,z in ((-60,-22),(-34,-20),(-88,-24),(58,-14),(58,-34),(-160,-16),(-160,-34),(30,-14)): g.torna([(-17.6,3),(-16.4,3.4),(16.4,3.4),(17.6,3)],'metal',y,z,16,0,'x')
    dm=g.torna([(-17.4,8),(-16.4,8)],'metal',20,-26,24,0,'x')
    # daraq kilidi, tətik qoruyucusu
    g.prof([(-40,-48),(-36,-72),(-31,-74),(-29,-48)],9,'metal',1); g.prof([(-96,-47),(-94,-72),(-88,-76),(-46,-76),(-40,-70),(-40,-66),(-47,-72.6),(-87,-72.6),(-91,-70),(-92,-47)],12,'metal',.5)
    # tutacaq (bakelit)
    g.prof([(-100,-46),(-72,-46),(-74,-62),(-84,-88),(-97,-140),(-102,-144),(-131,-136),(-132,-130),(-118,-88),(-117,-70),(-122,-54)],29,'taxta',7,0,4)
    # taxta qundaq
    g.prof([(-176,-1),(-196,1),(-230,-6),(-412,-26),(-418,-32),(-421,-146),(-414,-152),(-300,-92),(-236,-60),(-200,-46),(-176,-43)],37,'taxta',9,0,5); g.prof([(-416,-27),(-423,-29),(-426,-150),(-418,-153)],34,'metal',1.8)
    # nişan bloku, lülə, qaz
    g.prof([(70,-10),(70,20),(76,34),(112,34),(120,18),(120,-10)],25,'metal',2,0,3); g.prof([(74,34),(74,40),(108,45),(146,39),(146,35),(112,35)],15,'metal',.8)
    a=g.kub((0,78,44),(15,5,10),'metal',.5); c=g.kub((0,78,50),(2.6,9,6.5),'metal',0); g.kes(a,c)
    g.torna([(60,14),(72,14),(74,10.5),(120,10.2),(280,8.2),(300,8.2),(414,7.6)],'metal',0,0,36); g.torna([(116,8.5),(284,8.5)],'metal',0,24,28)
    # taxta sinə: alt və üst
    lw=g.prof([(80,-6),(80,-26),(92,-33),(150,-35),(212,-29),(218,-22),(218,-6)],46,'taxta',8,0,5); g.prof([(78,3),(78,-30),(84,-30),(84,3)],40,'metal',1.5); g.prof([(216,8),(216,-27),(224,-27),(224,8)],36,'metal',1.5)
    uw=g.torna([(122,17.5),(128,19.5),(204,19),(212,16.5)],'taxta',0,21,24)
    for y in (140,160,180): 
        for sx in (-1,1): g.kub((sx*18,y,24),(8,9,4),'rezin',1.6)
    g.prof([(264,-9),(264,8),(280,34),(296,34),(304,10),(304,-9)],20,'metal',2.2,0,3)
    # ön nişan
    g.prof([(364,-10),(364,12),(376,30),(392,30),(398,12),(398,-10)],19,'metal',2,0,3); g.torna([(26,2),(48,2),(48.6,1.6)],'metal',0,0,12,0,'z',383)
    for sx in (-1,1): t=g.prof([(376,28),(379,50),(383,54),(387,50),(390,28)],3,'metal',.8,sx*8.4); g.don(t,'Y',sx*-8,(sx*8,383,28))
    g.torna([(222,2.6),(406,2.6),(410,3.6),(416,3.6)],'metal',0,-15,12)
    # əyri alov kompensatoru
    fh=g.torna([(410,11),(412,11.4),(444,11.4)],'metal',0,0,32); c=g.prof([(420,14),(450,14),(450,-6)],40,'metal',0); g.kes(fh,c); c=g.torna([(418,7),(460,7)],'metal',0,0,20); g.kes(fh,c)
    g.bitir(kok)
    d=Hisse('daraq',(6,0,-50)); n=20; on=[];ar_=[]
    for i in range(n+1):
        t=i/n; a=R(4+38*t); rr=330; yc=-28+rr*(math.cos(R(4))-math.cos(a))*1.0; zc=-34-(math.sin(a)-math.sin(R(4)))*rr; w=66
        ar_.append((yc,zc)); on.append((yc+w*math.cos(a),zc+w*math.sin(a)*.62-w*.0))
    on=[(y,min(z,-32)) for y,z in on]
    d.prof(ar_+on[::-1],26,'metal',2,0,3); e0,e1=ar_[-1],on[-1]; d.prof([(e0[0]-3,e0[1]+3),(e0[0]-1,e0[1]-5),(e1[0]+5,e1[1]-6),(e1[0]+3,e1[1]+3)],29,'metal',1.4)
    for q in (.18,.42,.66,.86):
        rr=[(a[0]+(b[0]-a[0])*q-2.6,a[1]+(b[1]-a[1])*q) for a,b in zip(ar_[6:-1],on[6:-1])]; d.prof(rr+[(y+5.2,z+1.6) for y,z in rr[::-1]],27.8,'metal',.7)
    for j in range(3): patron(d,((-1)**j*5.5,-24,-30-j*7),56,11.3,'ucluq',8.4,2)
    d.bitir(kok)
    b=Hisse('surgu',(0,0,0)); b.torna([(-66,14.5),(22,14.5)],'parlaq',0,5,32); b.torna([(14,4.2),(38,4.6),(41,6),(46,6),(47,4)],'metal',8,8,20,0,'x'); b.kub((15,6,8),(10,18,9),'parlaq',1.5); b.bitir(kok)
    t=Hisse('tetik',(0,-64,-47)); t.prof([(-68,-45),(-60,-45),(-61,-56),(-57,-68),(-59,-70),(-65,-62)],7,'metal',1.2); t.bitir(kok)
    for n,p in (('agiz',(0,446,0)),('nisan',(0,-60,47.5)),('sag_el',(0,-101,-82)),('sol_el',(0,150,-36)),('gilz',(20,-10,8)),('daraq_yeri',(6,0,-50))): nokte(kok,n,p)
    return kok

def snayper():
    kok=bpy.data.objects.new('awm',None); bpy.context.collection.objects.link(kok); g=Hisse('govde')
    ac=g.torna([(-128,17.5),(-124,18.5),(96,18.5),(98,17)],'metal',0,0,44); c=g.kub((15,-14,6),(24,92,17),'metal',0); g.kes(ac,c)
    g.torna([(96,17),(150,16.5),(210,14.2),(690,11),(694,11)],'metal',0,0,40)
    fh=g.torna([(690,12),(694,17),(770,17),(774,15.5)],'metal',0,0,36)
    for y in (708,728,748): c=g.kub((0,y,0),(50,9,17),'metal',0); g.kes(fh,c)
    c=g.torna([(696,5),(790,5)],'metal',0,0,20); g.kes(fh,c)
    b=g.prof([(-150,-6),(-150,-34),(-118,-46),(-52,-50),(-46,-62),(66,-66),(76,-54),(150,-46),(360,-34),(372,-26),(372,-4),(340,-2)],50,'tan',5,0,4); c=g.torna([(-160,19.5),(400,19.5)],'tan',0,0,32); g.kes(b,c)
    for y in range(130,340,42):
        for sx in (-1,1): g.kub((sx*25,y,-22),(3,30,8),'rezin',2)
    pikatinni(g,-116,190,21)
    # qundaq (baş barmaq yuvalı)
    s=g.prof([(-148,8),(-170,14),(-290,14),(-300,10),(-424,10),(-430,4),(-432,-112),(-424,-120),(-380,-120),(-330,-74),(-250,-62),(-216,-66),(-196,-124),(-162,-128),(-134,-58),(-134,-34),(-148,-20)],44,'tan',7,0,4)
    c=g.prof([(-172,-6),(-158,-18),(-166,-48),(-186,-52),(-206,-44),(-214,-20),(-200,-6)],80,'tan',0); g.kes(s,c); g.kub((0,-300,24),(38,130,16),'tan',5,4); g.prof([(-430,6),(-444,2),(-446,-112),(-430,-118)],40,'rezin',4,0,3)
    g.prof([(-136,-46),(-132,-72),(-126,-76),(-72,-76),(-60,-66),(-60,-62),(-72,-72),(-125,-72),(-128,-70),(-131,-46)],12,'metal',.6)
    durbin(g,-10,82,360,17,33,22.5); halqa(g,-62,82,17,24); halqa(g,52,82,17,24)
    for sx in (-1,1):
        t=g.torna([(150,7),(290,6.5),(296,9),(330,9),(334,7)],'metal',sx*25,-52,20)
    g.kub((0,336,-46),(60,26,18),'metal',3); g.bitir(kok)
    d=Hisse('daraq',(10,0,-64)); d.prof([(-40,-44),(-38,-112),(62,-114),(62,-44)],30,'metal',2.4,0,3); d.prof([(-43,-110),(-43,-118),(66,-120),(66,-112)],34,'polimer',2.5)
    for j in range(2): patron(d,((-1)**j*5,-37,-38-j*9),93,14.9,'ucluq',8.6)
    d.bitir(kok)
    b=Hisse('surgu',(0,-100,0)); b.torna([(-160,11),(-156,13),(-138,13),(-136,10.5),(40,10.5)],'parlaq',0,0,32)
    h=b.torna([(8,5),(34,4.4),(48,5),(54,11),(66,12),(72,8)],'metal',-112,0,24,0,'x'); b.don(h,'Y',28,(0,-112,0)); b.bitir(kok)
    t=Hisse('tetik',(0,-96,-48)); t.prof([(-100,-46),(-92,-46),(-93,-58),(-89,-68),(-92,-70),(-98,-60)],7,'metal',1.2); t.bitir(kok)
    for n,p in (('agiz',(0,776,0)),('nisan',(0,-190,82)),('sag_el',(0,-166,-84)),('sol_el',(0,150,-46)),('gilz',(22,-10,7)),('daraq_yeri',(10,0,-64))): nokte(kok,n,p)
    return kok

def patronlar():
    for ad,L,d,b in (('p556',57,9.6,5.7),('p762x39',56,11.3,7.9),('p762x51',71,11.9,7.8),('p338',93,14.9,8.6),('p9',29.7,9.9,9.0)):
        kok=bpy.data.objects.new(ad,None); bpy.context.collection.objects.link(kok); h=Hisse('gilz'); g=L*(.66 if ad!='p9' else .64)
        h.torna([(-g/2,d*.5),(-g/2+1.2,d*.5),(-g/2+1.4,d*.43),(-g/2+2.2,d*.43),(-g/2+2.6,d*.5),(g*.28,d*.47),(g*.38,b*.5+.35),(g*.5,b*.5+.35),(g*.5,b*.5-.1),(g*.4,b*.4)],'mis',0,0,20); h.bitir(kok); yield ad,kok

def ixrac(ad,kok):
    kok.scale=(.001,)*3; bpy.context.view_layer.update(); bpy.ops.object.select_all(action='DESELECT'); kok.select_set(True)
    for c in kok.children: c.select_set(True)
    bpy.context.view_layer.objects.active=kok
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    for c in kok.children:
        c.select_set(True)
    bpy.ops.export_scene.gltf(filepath=f'{OUT}/{ad}.glb',use_selection=True,export_apply=True,export_yup=True,export_materials='EXPORT')
    print(ad,sum(len(c.data.polygons) for c in kok.children if c.type=='MESH'),'üz')
def tem(): bpy.ops.wm.read_factory_settings(use_empty=True)
def foto(ad,L=.9,yb=.02):
    sc=bpy.context.scene; sc.render.engine='CYCLES'; sc.cycles.samples=24; sc.cycles.use_denoising=True; sc.render.resolution_x=1300; sc.render.resolution_y=560; w=bpy.data.worlds.new('w'); sc.world=w; w.use_nodes=True; w.node_tree.nodes['Background'].inputs[0].default_value=(.55,.6,.66,1); w.node_tree.nodes['Background'].inputs[1].default_value=.9
    for p,e,s in (((1.2,-.4,1.6),40,1),((-.5,1.2,.9),14,.6),((1.0,.9,-.3),10,.8)):
        l=bpy.data.lights.new('l','AREA'); l.energy=e; l.size=s; o=bpy.data.objects.new('l',l); o.location=p; o.rotation_euler=(-Vector(p)).to_track_quat('-Z','Y').to_euler(); sc.collection.objects.link(o)
    c=bpy.data.cameras.new('c'); c.type='ORTHO'; c.ortho_scale=L; o=bpy.data.objects.new('c',c); o.location=(1.0,yb-.45,.32); o.rotation_euler=(Vector((0,yb,-.03))-o.location).to_track_quat('-Z','Y').to_euler(); sc.collection.objects.link(o); sc.camera=o
    sc.view_settings.view_transform='AgX'; sc.render.filepath=f'{OUT}/foto_{ad}.png'; bpy.ops.render.render(write_still=True)
hansi=[a for a in sys.argv[sys.argv.index('--')+2:] if a!='foto'] or ['m4','akm','m110','awm','patron']
for a in hansi:
    tem()
    if a=='patron':
        for ad,k in patronlar(): ixrac(ad,k)
        continue
    k={'m4':lambda:ar('m4',1.0,400,300,'stanag','kolimator'),'m110':lambda:ar('m110',1.12,560,385,'sr','durbin','tan','tan'),'akm':akm,'awm':snayper}[a]()
    ixrac(a,k)
    if FOTO: foto(a,{'m4':.92,'akm':1.0,'m110':1.08,'awm':1.38}[a],{'m4':.05,'akm':0,'m110':.1,'awm':.16}[a])
