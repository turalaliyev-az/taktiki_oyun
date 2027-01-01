# Poly Haven modelləri -> sadə glb (bir obyekt, yerin üstündə, mərkəzdə). blender -b -P tebiet.py -- <giriş> <çıxış> [ad...]
import bpy, sys, os
from mathutils import Vector, Matrix
A=sys.argv[sys.argv.index('--')+1:]; G,C=A[0],A[1]; SEC=A[2:]
os.makedirs(C,exist_ok=True)
def yuk(k):
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=f'{G}/{k}/{k}.gltf')
    return {o.name:o for o in bpy.data.objects if o.type=='MESH'}
def say(o): return sum(len(p.vertices)-2 for p in o.data.polygons)
def cix(ad,o,n=0,olcu=1.0,don=None,bat=0.0):
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active=o
    bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
    t=say(o)
    if n and t>n: d=o.modifiers.new('d','DECIMATE'); d.ratio=n/t; bpy.ops.object.modifier_apply(modifier='d')
    if don: o.data.transform(don)
    c=[v.co for v in o.data.vertices]; x0,x1=min(v.x for v in c),max(v.x for v in c); y0,y1=min(v.y for v in c),max(v.y for v in c); z0=min(v.z for v in c)
    o.data.transform(Matrix.Scale(olcu,4)@Matrix.Translation((-(x0+x1)/2,-(y0+y1)/2,-z0-bat)))
    bpy.ops.export_scene.gltf(filepath=f'{C}/{ad}.glb',use_selection=True,export_yup=True,export_apply=True,export_image_format='NONE',export_materials='EXPORT')
    b=o.dimensions; print('TEBIET',ad,say(o),'üçbucaq',[round(v*olcu,2) for v in (x1-x0,y1-y0)],round(max(v.co.z for v in o.data.vertices),2),[m.name for m in o.data.materials])
def agac(ad,o,n,olcu):
    # ağac: mərkəz gövdənin dibidir, çətirin ortası yox
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active=o; bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
    z0=min(v.co.z for v in o.data.vertices); d=[v.co for v in o.data.vertices if v.co.z<z0+.35]; mx,my=sum(v.x for v in d)/len(d),sum(v.y for v in d)/len(d)
    o.data.transform(Matrix.Scale(olcu,4)@Matrix.Translation((-mx,-my,-z0)))
    bpy.ops.export_scene.gltf(filepath=f'{C}/{ad}.glb',use_selection=True,export_yup=True,export_image_format='NONE',export_materials='EXPORT'); print('TEBIET',ad,say(o),round(max(v.co.z for v in o.data.vertices),2),[m.name for m in o.data.materials])
def sixlas(o,k):
    # iynə budaqcıqları: hər ayrı parça öz mərkəzi ətrafında k dəfə böyüyür, çətir uzaqdan da dolu görünür
    import numpy as np
    me=o.data; ix=[i for i,m in enumerate(me.materials) if m.name.endswith('twigs')][0]; n=len(me.vertices)
    mi=np.empty(len(me.polygons),np.int32); me.polygons.foreach_get('material_index',mi); ls=np.empty(len(me.polygons),np.int32); me.polygons.foreach_get('loop_start',ls); lt=np.empty(len(me.polygons),np.int32); me.polygons.foreach_get('loop_total',lt)
    lv=np.empty(len(me.loops),np.int32); me.loops.foreach_get('vertex_index',lv); assert (lt==3).all(); f=lv[ls[mi==ix][:,None]+np.arange(3)]
    lb=np.arange(n)
    while True: # ən kiçik nömrə qonşulara yayılır
        m=lb[f].min(1); y=lb.copy()
        for j in range(3): np.minimum.at(y,f[:,j],m)
        if (y==lb).all(): break
        lb=y
    co=np.empty(n*3,np.float32); me.vertices.foreach_get('co',co); co=co.reshape(-1,3); v=np.unique(f); l=lb[v]; c=np.zeros((n,3)); s=np.zeros(n); np.add.at(c,l,co[v]); np.add.at(s,l,1); mk=c[l]/s[l][:,None]
    co[v]=mk+(co[v]-mk)*k; me.vertices.foreach_set('co',co.ravel()); me.update(); print('SIX',len(np.unique(l)),'parça')
def ist(a): return not SEC or a in SEC
if ist('kuknar'):
    for i,(h,s) in enumerate((('a',1.28),('b',1.22),('c',1.25))):
        m=yuk('fir_sapling_medium'); o=m[f'fir_sapling_medium_{h}_LOD0']; sixlas(o,1.75); agac(f'kuknar{i}',o,0,s)
if ist('qaya'):
    for ad,k,n in (('qaya0','coastal_cliff_02',260000),('qaya1','namaqualand_cliff_02',120000),('qaya2','mountainside',120000),('qaya3','rock_face_01',0)):
        m=yuk(k); cix(ad,list(m.values())[0],n)
if ist('das'):
    m=yuk('rock_moss_set_02')
    for i,a in enumerate(sorted(m)): cix(f'dasb{i}',m[a])
if ist('kol'):
    for i,h in enumerate('abcde'):
        m=yuk('searsia_lucida'); agac(f'kolb{i}',m[f'searsia_lucida_{h}_LOD0'],0,1.0)
if ist('xirda'):
    m=yuk('dead_tree_trunk_02'); cix('kutuk2',list(m.values())[0],30000)
    for i,h in enumerate('abc'):
        m=yuk('dry_branches_medium_01'); o=m[f'dry_branches_medium_01_{h}']; cix(f'cirpi{i}',o)
