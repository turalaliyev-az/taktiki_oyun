# blender -b --factory-startup -P qur.py -- <çıxış> [ad,...] [foto]
import sys, os
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from alet import *
import yer, hava, sursat, art
A=sys.argv[sys.argv.index('--')+1:]; CX=A[0]; SEC=A[1].split(',') if len(A)>1 and A[1]!='hamisi' else ['tank','pdm','osa','top','rszo','mi17','mi24','su25','pua','raket','bomba','s1','s3','mina','yuk','tos','smerc','mermi','minam']; FOTO='foto' in A
os.makedirs(CX,exist_ok=True)
for ad in SEC:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    P,N=getattr(next(m for m in (yer,hava,sursat,art) if hasattr(m,ad)),ad)()
    for h in P: h.bitir(None)
    for k,v in N.items(): nokte(k,v)
    u=sum(len(p.vertices)-2 for o in bpy.data.objects if o.type=='MESH' for p in o.data.polygons)
    bpy.ops.object.select_all(action='SELECT'); bpy.ops.export_scene.gltf(filepath=f'{CX}/{ad}.glb',use_selection=True,export_yup=True,export_apply=True,export_animations=False)
    print('MODEL',ad,u,'üçbucaq',[o.name for o in bpy.data.objects if o.type=='MESH'],flush=True)
    if FOTO:
        sc=bpy.context.scene; w=bpy.data.worlds.new('w'); sc.world=w; w.use_nodes=True; w.node_tree.nodes['Background'].inputs[0].default_value=(.55,.62,.72,1); w.node_tree.nodes['Background'].inputs[1].default_value=.8
        l=bpy.data.lights.new('g','SUN'); l.energy=3.5; l.angle=.02; o=bpy.data.objects.new('g',l); sc.collection.objects.link(o); o.rotation_euler=(R(48),R(12),R(35))
        k=max(max(abs(c) for c in (x.matrix_world@Vector(b))) for x in bpy.data.objects if x.type=='MESH' and x.name not in ('perv',) for b in x.bound_box)
        bpy.ops.mesh.primitive_plane_add(size=200); bpy.context.object.data.materials.append(mat('brezent'))
        cm=bpy.data.cameras.new('k'); cm.lens=42; co=bpy.data.objects.new('k',cm); sc.collection.objects.link(co); sc.camera=co
        sc.render.engine='CYCLES'; sc.cycles.samples=24; sc.cycles.use_denoising=True; sc.cycles.device='CPU'; sc.render.threads_mode='FIXED'; sc.render.threads=12; sc.render.resolution_x=900; sc.render.resolution_y=560; sc.view_settings.exposure=.6
        for i,(x,y,z) in enumerate(((1.5,1.9,.75),(-1.9,-1.5,1.0))):
            d=k*1.25; co.location=(x*d*.62,y*d*.62,z*d*.55); co.rotation_euler=(Vector((0,0,1.4))-co.location).to_track_quat('-Z','Y').to_euler(); sc.render.filepath=f'{CX}/foto/{ad}_{i}.png'; bpy.ops.render.render(write_still=True)
