# Poly Haven əşyaları: üz sayını azalt, bir obyektə topla, glb
import bpy, sys, os, math
from mathutils import Vector, Matrix
P=sys.argv[sys.argv.index('--')+1]; OUT=P+'/oyun/model'
def tem(): bpy.ops.wm.read_factory_settings(use_empty=True)
def yuk(k): tem(); bpy.ops.import_scene.gltf(filepath=f'{P}/xam/ph/{k}/{k}.gltf'); return {o.name:o for o in bpy.data.objects if o.type=='MESH'}
def az(o,n):
    t=sum(len(p.vertices)-2 for p in o.data.polygons)
    if t>n: bpy.context.view_layer.objects.active=o; d=o.modifiers.new('d','DECIMATE'); d.ratio=n/t; bpy.ops.object.modifier_apply(modifier='d')
def kicik(px):
    for i in bpy.data.images:
        if i.size[0]>px: i.scale(px,int(px*i.size[1]/i.size[0]))
def cix(ad,obs,sifir=True,q='esya'):
    bpy.ops.object.select_all(action='DESELECT')
    for o in obs: o.select_set(True)
    bpy.ops.export_scene.gltf(filepath=f'{OUT}/{q}/{ad}.glb',use_selection=True,export_yup=True,export_apply=True,export_image_format='JPEG',export_jpeg_quality=88)
    print(ad,sum(len(p.vertices)-2 for o in obs for p in o.data.polygons),'üçbucaq')
def bir(obs,ad):
    bpy.ops.object.select_all(action='DESELECT')
    for o in obs: o.data=o.data.copy(); o.select_set(True)
    bpy.context.view_layer.objects.active=obs[0]; bpy.ops.object.join(); o=bpy.context.object; o.name=ad; bpy.ops.object.transform_apply(location=True,rotation=True,scale=True); return o
def sade(k,secim,n,ad,px=1024,merkez=True):
    m=yuk(k); obs=[o for a,o in m.items() if secim(a)]; o=bir(obs,ad); az(o,n)
    if merkez: c=[o.matrix_world@Vector(v) for v in o.bound_box]; o.data.transform(Matrix.Translation((-(min(v.x for v in c)+max(v.x for v in c))/2,-(min(v.y for v in c)+max(v.y for v in c))/2,-min(v.z for v in c))))
    kicik(px); cix(ad,[o])
if 'silah' in sys.argv:
    # tapança: +X lülədir -> +Y-ə çevir. Hissələr ayrıca qalır
    m=yuk('service_pistol'); D=Matrix.Rotation(math.pi/2,4,'Z'); kok=bpy.data.objects.new('tapanca',None); bpy.context.collection.objects.link(kok)
    ad={'service_pistol_pistol_a':'govde','service_pistol_slide_a':'surgu','service_pistol_trigger_a':'tetik','service_pistol_hammer_a':'cekic','service_pistol_magazine_loaded':'daraq'}; Z=.0615; sax=[kok]
    for n,o in m.items():
        if n not in ad: bpy.data.objects.remove(o); continue
        mw=o.matrix_world.copy()
        if ad[n]=='daraq': 
            c=[mw@Vector(v) for v in o.bound_box]; print('daraq',[round(min(v[i] for v in c),3) for i in range(3)],[round(max(v[i] for v in c),3) for i in range(3)])
        o.name=ad[n]; o.parent=None; o.data.transform(Matrix.Diagonal(Vector((*mw.to_scale(),1)))); o.matrix_world=D@Matrix.Translation((0,0,-Z))@Matrix.LocRotScale(mw.translation,mw.to_quaternion(),None); o.parent=kok; sax.append(o); az(o,5200)
    for a in m.values():
        try:
            if a.name=='govde': c=[a.matrix_world@Vector(v) for v in a.bound_box]; print('gövdə',[round(min(v[i] for v in c),3) for i in range(3)],[round(max(v[i] for v in c),3) for i in range(3)])
        except ReferenceError: pass
    bpy.ops.object.select_all(action='DESELECT'); [o.select_set(True) for o in sax]; bpy.ops.export_scene.gltf(filepath=OUT+'/silah/tapanca.glb',use_selection=True,export_yup=True,export_image_format='JPEG')
    m=yuk('bolt_action_rifle_7_62'); kok=bpy.data.objects.new('mosin',None); bpy.context.collection.objects.link(kok); sax=[kok]
    ad={'bolt_action_rifle_7_62':'govde','bolt_action_rifle_7_62_bolt_a':'surgu','bolt_action_rifle_7_62_scope':'optika','bolt_action_rifle_7_62_trigger':'tetik'}
    for n,o in m.items():
        if n not in ad: bpy.data.objects.remove(o); continue
        mw=o.matrix_world.copy(); c=[mw@Vector(v) for v in o.bound_box]; print(n,[round(min(v[i] for v in c),3) for i in range(3)],[round(max(v[i] for v in c),3) for i in range(3)])
        o.name=ad[n]; o.parent=None; o.data.transform(Matrix.Diagonal(Vector((*mw.to_scale(),1)))); o.matrix_world=D@Matrix.Translation((.19,0,-.051))@Matrix.LocRotScale(mw.translation,mw.to_quaternion(),None); o.parent=kok; sax.append(o)
    kicik(1024); bpy.ops.object.select_all(action='DESELECT'); [o.select_set(True) for o in sax]; bpy.ops.export_scene.gltf(filepath=OUT+'/silah/mosin.glb',use_selection=True,export_yup=True,export_image_format='JPEG')
elif 'agac' in sys.argv:
    m=yuk('fir_sapling_medium'); o=m['fir_sapling_medium_a_LOD0']; [bpy.data.objects.remove(x) for n,x in m.items() if x is not o]
    import bmesh, numpy as np
    me=o.data; co=np.empty(len(me.vertices)*3,np.float32); me.vertices.foreach_get('co',co); co=co.reshape(-1,3); r=np.hypot(co[:,0],co[:,1]); an=np.degrees(np.arctan2(co[:,1],co[:,0]))
    en=[]
    for z0 in np.arange(1.2,4.2,.3):
        for a in range(-180,180,20):
            d=np.abs((an-a+180)%360-180); s=(d<17)&(co[:,2]>z0)&(co[:,2]<z0+.75)&(r>.12); 
            if s.sum()>2500: en.append((np.percentile(r[s],99.5)*np.sqrt(s.sum()),z0,a,float(np.percentile(r[s],99.5)),int(s.sum())))
    en.sort(reverse=True); print(en[:6]); sec=[en[0]]; 
    for e in en: 
        if len(sec)<3 and all(abs(e[1]-q[1])>.25 or abs((e[2]-q[2]+180)%360-180)>50 for q in sec): sec.append(e)
    sc=bpy.context.scene; sc.render.engine='CYCLES'; sc.cycles.samples=16; sc.render.film_transparent=True; sc.view_settings.view_transform='Standard'; sc.render.resolution_x=sc.render.resolution_y=1024; sc.render.image_settings.color_mode='RGBA'
    for mt in bpy.data.materials:
        if not mt.use_nodes: continue
        nt=mt.node_tree; b=next((n for n in nt.nodes if n.type=='BSDF_PRINCIPLED'),None)
        if not b: continue
        e=nt.nodes.new('ShaderNodeEmission'); L=b.inputs['Base Color'].links; 
        if L: nt.links.new(L[0].from_socket,e.inputs[0])
        cx=e.outputs[0]; al=b.inputs['Alpha'].links
        if al: x=nt.nodes.new('ShaderNodeMixShader'); t=nt.nodes.new('ShaderNodeBsdfTransparent'); nt.links.new(al[0].from_socket,x.inputs[0]); nt.links.new(t.outputs[0],x.inputs[1]); nt.links.new(e.outputs[0],x.inputs[2]); cx=x.outputs[0]
        nt.links.new(cx,next(n for n in nt.nodes if n.type=='OUTPUT_MATERIAL').inputs[0])
    for i,(_,z0,a,rm,ns) in enumerate(sec):
        c=o.copy(); c.hide_render=False; c.data=o.data.copy(); bpy.context.collection.objects.link(c); bm=bmesh.new(); bm.from_mesh(c.data); d=np.abs((an-a+180)%360-180); s=(d<40)&(co[:,2]>z0-.1)&(co[:,2]<z0+.75)&(r>.05); bm.verts.ensure_lookup_table()
        bmesh.ops.delete(bm,geom=[v for v in bm.verts if not s[v.index]],context='VERTS'); bm.to_mesh(c.data); bm.free(); c.data.transform(Matrix.Rotation(math.radians(90-a),4,'Z')); o.hide_render=True
        W=rm*1.12; cam=bpy.data.cameras.new('c'); cam.type='ORTHO'; cam.ortho_scale=W; k=bpy.data.objects.new('c',cam); k.location=(0,W/2,20); sc.collection.objects.link(k); sc.camera=k; sc.render.filepath=f'{OUT}/tex/budaq{i}.png'; bpy.ops.render.render(write_still=True); print('budaq',i,'uzunluq %.2f'%W,ns); bpy.data.objects.remove(c)
elif 'otkart' in sys.argv:
    # ot topalarından yan görünüş kartı (şəffaf fon): uzaq ot üçün 2 üçbucaq
    import random
    m=yuk('grass_medium_01'); obs=list(m.values()); sc=bpy.context.scene; sc.render.engine='CYCLES'; sc.cycles.samples=16; sc.render.film_transparent=True; sc.view_settings.view_transform='Standard'; sc.render.resolution_x=1024; sc.render.resolution_y=384; sc.render.image_settings.color_mode='RGBA'
    for o in obs: o.hide_render=True; bpy.context.view_layer.objects.active=o; o.select_set(True)
    bpy.ops.object.transform_apply(location=False,rotation=True,scale=True)
    for mt in bpy.data.materials:
        if not mt.use_nodes: continue
        nt=mt.node_tree; b=next((n for n in nt.nodes if n.type=='BSDF_PRINCIPLED'),None)
        if not b: continue
        e=nt.nodes.new('ShaderNodeEmission'); ti=nt.nodes.new('ShaderNodeTexImage'); ti.image=bpy.data.images.load(OUT+'/tex/ot_d.png'); nt.links.new(ti.outputs[0],e.inputs[0]); cx=e.outputs[0]; al=1
        if al: x=nt.nodes.new('ShaderNodeMixShader'); t=nt.nodes.new('ShaderNodeBsdfTransparent'); nt.links.new(ti.outputs[1],x.inputs[0]); nt.links.new(t.outputs[0],x.inputs[1]); nt.links.new(e.outputs[0],x.inputs[2]); cx=x.outputs[0]
        nt.links.new(cx,next(n for n in nt.nodes if n.type=='OUTPUT_MATERIAL').inputs[0])
    cam=bpy.data.cameras.new('c'); cam.type='ORTHO'; cam.ortho_scale=1.0; k=bpy.data.objects.new('c',cam); k.location=(0,-5,.1875); k.rotation_euler=(math.pi/2,0,0); sc.collection.objects.link(k); sc.camera=k
    uz=[o for o in obs if 'tall' in o.name or 'mid' in o.name]; print('ot obyektləri',[(o.name,[round(d,2) for d in o.dimensions]) for o in obs])
    for v in range(2):
        random.seed(v+3); yeni=[]
        for i in range(46 if v==0 else 34):
            c=random.choice(uz).copy(); c.hide_render=False; b=random.uniform(.7,1.15); c.scale=(b,b,b); c.rotation_euler=(0,0,random.uniform(0,6.28)); mb=sum((Vector(q) for q in c.bound_box),Vector())/8; x=random.triangular(-.42,.42,0); c.location=(x,random.uniform(-.15,.15),0); c.location-=Matrix.Rotation(c.rotation_euler.z,3,'Z')@Vector((mb.x*b,mb.y*b,min(q[2] for q in c.bound_box)*b)); bpy.context.collection.objects.link(c); yeni.append(c)
        sc.render.filepath=f'{OUT}/tex/ot_kart{v}.png'; bpy.ops.render.render(write_still=True); [bpy.data.objects.remove(c) for c in yeni]
elif 'esya' in sys.argv:
    sade('wooden_military_crate',lambda a:True,5000,'qutu_taxta'); sade('old_military_crate',lambda a:a.endswith('_a') and 'cloth' not in a,5000,'qutu_herbi'); sade('Barrel_01',lambda a:True,2700,'celek'); sade('metal_jerrycan_green',lambda a:True,3500,'kanistr'); sade('ammo_box',lambda a:True,3000,'patron_qutusu'); sade('concrete_road_barrier',lambda a:True,3500,'beton_mane'); sade('vintage_radio_transceiver',lambda a:True,9000,'radio')
elif 'dash' in sys.argv:
    sade('boulder_01',lambda a:True,5000,'das0'); 
    for i in (1,3,4): sade('rock_moss_set_01',lambda a:a.endswith('rock0%d'%i),3200,'das%d'%i)
    sade('tree_stump_01',lambda a:True,3000,'kotuk')
elif 'bitki' in sys.argv:
    for i,(a,n) in enumerate((('tall_a',290),('tall_b',310),('tall_c',340),('mid_b',620),('small_a',420))): sade('grass_medium_01',lambda q:a in q,n,'ot%d'%i,1024)
    for i,(a,n) in enumerate((('a',2600),('b',2400),('d',2200))): sade('shrub_02',lambda q:q.endswith('_'+a),n,'kol%d'%i,1024)
    for i,(a,n) in enumerate((('b',900),('d',500))): sade('fern_02',lambda q:q.endswith('_'+a),n,'qiji%d'%i,1024)
