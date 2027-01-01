# Texnika modelləri üçün ortaq alətlər (Blender). Ölçü metr, +Y qabaq, +X sağ, +Z yuxarı. Materiallar oyunda ad ilə əvəz olunur.
import bpy, bmesh, math
from mathutils import Vector, Matrix
R=math.radians
RENG={'zireh':(.12,.13,.07,.75,0),'hava_boya':(.15,.18,.14,.6,0),'hava_alt':(.35,.42,.47,.6,0),'pua':(.55,.57,.58,.5,0),'tx_metal':(.035,.035,.037,.45,.7),'tx_suse':(.02,.03,.035,.05,.2),'teker':(.02,.02,.02,.9,0),'fara':(.7,.7,.65,.2,.1),'perv':(.03,.03,.03,.6,0),'bomba':(.09,.11,.08,.6,0),'brezent':(.13,.14,.09,.9,0),'qirmizi_u':(.4,.03,.02,.5,0)}
def mat(n):
    m=bpy.data.materials.get(n)
    if not m:
        m=bpy.data.materials.new(n); m.use_nodes=True; b=next(x for x in m.node_tree.nodes if x.type=='BSDF_PRINCIPLED'); c=RENG[n]
        b.inputs['Base Color'].default_value=(*c[:3],1); b.inputs['Roughness'].default_value=c[3]; b.inputs['Metallic'].default_value=c[4]
    return m
class H:
    """bir hissə; pivot: öz fırlanma nöqtəsi"""
    def __init__(s,ad,p=(0,0,0)): s.ad=ad; s.p=Vector(p); s.o=[]
    def mesh(s,v,f,m,bev=0,seg=2,buc=30):
        me=bpy.data.meshes.new('m'); me.from_pydata([Vector(x) for x in v],[],f); me.update(); o=bpy.data.objects.new('o',me); bpy.context.collection.objects.link(o)
        b=bmesh.new(); b.from_mesh(me); bmesh.ops.remove_doubles(b,verts=b.verts,dist=1e-5); bmesh.ops.recalc_face_normals(b,faces=b.faces); b.to_mesh(me); b.free()
        me.materials.append(mat(m))
        if bev>0:
            d=o.modifiers.new('b','BEVEL'); d.width=bev; d.segments=seg; d.limit_method='ANGLE'; d.angle_limit=R(buc); d.use_clamp_overlap=True
        s.o.append(o); return o
    def prof(s,pts,w,m,bev=.012,x=0,ust=None,seg=2):
        """(y,z) profili x üzrə w enində. ust: {nöqtə nömrəsi: en əmsalı}"""
        n=len(pts); a=w/2; ust=ust or {}
        v=[(x-a*ust.get(i,1),y,z) for i,(y,z) in enumerate(pts)]+[(x+a*ust.get(i,1),y,z) for i,(y,z) in enumerate(pts)]
        f=[tuple(range(n)),tuple(range(2*n-1,n-1,-1))]+[(i,(i+1)%n,(i+1)%n+n,i+n) for i in range(n)]
        return s.mesh(v,f,m,bev,seg)
    def kesik(s,pts,z0,z1,m,bev=.012,k=1,c=(0,0)):
        """(x,y) konturu z0..z1 hündürlükdə; yuxarısı k dəfə kiçik"""
        n=len(pts); v=[(x,y,z0) for x,y in pts]+[(c[0]+(x-c[0])*k,c[1]+(y-c[1])*k,z1) for x,y in pts]
        f=[tuple(range(n)),tuple(range(2*n-1,n-1,-1))]+[(i,(i+1)%n,(i+1)%n+n,i+n) for i in range(n)]
        return s.mesh(v,f,m,bev)
    def kub(s,c,d,m,bev=.008,don=None,seg=1):
        o=s.mesh([(x*d[0]/2,y*d[1]/2,z*d[2]/2) for x in (-1,1) for y in (-1,1) for z in (-1,1)],[(0,1,3,2),(4,6,7,5),(0,4,5,1),(2,3,7,6),(0,2,6,4),(1,5,7,3)],m,min(bev,min(d)*.45),seg)
        M=Matrix.Translation(c)
        if don: M=M@Matrix.Rotation(R(don[2]),4,'Z')@Matrix.Rotation(R(don[1]),4,'Y')@Matrix.Rotation(R(don[0]),4,'X')
        o.data.transform(M); return o
    def torna(s,pr,m,c=(0,0,0),ox='y',seg=28,bev=0,ell=1,halqa=False):
        """fırlanma: [(ox boyunca, radius)]. ell: ikinci oxun sıxılması"""
        if halqa: pr=list(pr)+[pr[0]] # deşik qalır
        v=[];f=[];n=len(pr)
        for t,r in pr:
            for i in range(seg):
                a=2*math.pi*i/seg; p,q=r*math.cos(a),r*math.sin(a)*ell
                v.append((c[0]+p,c[1]+t,c[2]+q) if ox=='y' else ((c[0]+t,c[1]+p,c[2]+q) if ox=='x' else (c[0]+p,c[1]+q,c[2]+t)))
        for j in range(n-1):
            for i in range(seg): f.append((j*seg+i,j*seg+(i+1)%seg,(j+1)*seg+(i+1)%seg,(j+1)*seg+i))
        if pr[0][1]>1e-4 and not halqa: f.append(tuple(range(seg)))
        if pr[-1][1]>1e-4 and not halqa: f.append(tuple(range((n-1)*seg,n*seg)))
        return s.mesh(v,f,m,bev)
    def tir(s,a,b,r,m,r2=None,seg=10):
        a,b=Vector(a),Vector(b); d=b-a; o=s.torna([(0,r),(d.length,r2 if r2 is not None else r)],m,ox='z',seg=seg)
        o.data.transform(Matrix.Translation(a)@d.to_track_quat('Z','Y').to_matrix().to_4x4()); return o
    def loft(s,ks,m,seg=32,ust=None):
        """gövdə: ks = [(y, mərkəz z, en/2, hünd/2, üstəl, mərkəz x)]; ust(y,x,z)->material"""
        v=[];f=[];n=len(ks)
        for k in ks:
            y,cz,a,b=k[:4]; e=2/(k[4] if len(k)>4 else 2); cx=k[5] if len(k)>5 else 0
            for i in range(seg):
                t=2*math.pi*i/seg; c,q=math.cos(t),math.sin(t); v.append((cx+a*math.copysign(abs(c)**e,c),y,cz+b*math.copysign(abs(q)**e,q)))
        for j in range(n-1):
            for i in range(seg): f.append((j*seg+i,j*seg+(i+1)%seg,(j+1)*seg+(i+1)%seg,(j+1)*seg+i))
        f.append(tuple(range(seg))); f.append(tuple(range((n-1)*seg,n*seg)))
        o=s.mesh(v,f,m)
        if ust:
            for x in ust.__defaults__[0]:
                if x!=m: o.data.materials.append(mat(x))
            ix={x.name:i for i,x in enumerate(o.data.materials)}
            for p in o.data.polygons: p.material_index=ix.get(ust(*p.center),0)
        return o
    def qanad(s,a,b,ca,cb,qa,qb,m,seg=9,ac=0):
        """qanad: a,b kök və uc (ön kənar), ca,cb xordlar (geriyə -Y), q qalınlıq payı. ox şaquli və ya üfüqi özü tapılır"""
        a,b=Vector(a),Vector(b); N=(b-a).cross(Vector((0,1,0))); N.normalize(); v=[];f=[]
        pr=[]
        for i in range(seg+1): x=(1-math.cos(math.pi*i/seg))/2; pr.append((x,5*(.2969*math.sqrt(x)-.126*x-.3516*x*x+.2843*x**3-.1015*x**4)))
        k=pr+[(x,-t) for x,t in pr[-2:0:-1]]; n=len(k)
        for p,c,q in ((a,ca,qa),(b,cb,qb)):
            for x,t in k: v.append(p+Vector((0,-x*c,0))+N*(t*q*c))
        for i in range(n): f.append((i,(i+1)%n,(i+1)%n+n,i+n))
        f+= [tuple(range(n)),tuple(range(2*n-1,n-1,-1))]
        return s.mesh(v,f,m)
    def kes(s,o,al):
        s.o.remove(al)
        for x in (o,al):
            for md in list(x.modifiers):
                if x is al: x.modifiers.remove(md)
        b=o.modifiers.new('k','BOOLEAN'); b.object=al; b.operation='DIFFERENCE'; b.solver='EXACT'; o.modifiers.move(len(o.modifiers)-1,0)
        bpy.context.view_layer.objects.active=o; bpy.ops.object.modifier_apply(modifier='k'); bpy.data.objects.remove(al); return o
    def guzgu(s,i0):
        """i0-dan sonra qurulanları x üzrə əks tərəfə təkrarla"""
        for o in list(s.o[i0:]):
            for md in list(o.modifiers):
                bpy.context.view_layer.objects.active=o; bpy.ops.object.modifier_apply(modifier=md.name)
            c=o.copy(); c.data=o.data.copy(); bpy.context.collection.objects.link(c); c.data.transform(Matrix.Scale(-1,4,(1,0,0))); c.data.flip_normals(); s.o.append(c)
    def don(s,o,ox,buc,mer): o.data.transform(Matrix.Translation(mer)@Matrix.Rotation(R(buc),4,ox)@Matrix.Translation(-Vector(mer))); return o
    def bitir(s,kok):
        for o in s.o:
            bpy.context.view_layer.objects.active=o
            for md in list(o.modifiers): bpy.ops.object.modifier_apply(modifier=md.name)
        bpy.ops.object.select_all(action='DESELECT')
        for o in s.o: o.select_set(True)
        bpy.context.view_layer.objects.active=s.o[0]
        if len(s.o)>1: bpy.ops.object.join()
        o=bpy.context.object; o.name=s.ad; o.data.name=s.ad; o.data.transform(Matrix.Translation(-s.p)); o.location=s.p; o.parent=kok
        o.data.polygons.foreach_set('use_smooth',[True]*len(o.data.polygons)); o.data.set_sharp_from_angle(angle=R(34)); return o
def nokte(ad,p):
    e=bpy.data.objects.new(ad,None); bpy.context.collection.objects.link(e); e.location=p; return e
