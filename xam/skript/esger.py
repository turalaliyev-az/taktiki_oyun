# Rocketbox əsgəri + mocap -> glb. Dönmələr dünya fəzasında köçürülür, sümük uzunluqları hədəfinkidir.
import bpy, sys, os, math
from mathutils import Matrix, Vector, Quaternion
P=sys.argv[sys.argv.index('--')+1]; M=sys.argv[sys.argv.index('--')+2]; NO={'m01':1,'m03':3,'m04':4}[M]; OUT=P+'/oyun/model/esger'
AN={'dur':('m_idle_neutral_01',150),'bax':('m_idle_look_around_01',999),'yeri':('m_walk_neutral',999),'yeri_tez':('m_walk_fast_01',999),'qac':('m_run_neutral',999),'qac_tez':('m_run_fast_01',999),'qac_yavas':('m_run_slow_01',999),'axsa':('m_walk_bruised',999),'dur2':('m_idle_neutral_02',240),'dur3':('m_idle_neutral_04',240),'bax2':('m_idle_look_around_02',240),'esebi':('m_idle_nervous_01',240),'gozle':('m_idle_waiting_01',240),'danis':('m_gestic_talk_neutral_01',240),'danis2':('m_gestic_talk_neutral_02',240),'dinle':('m_gestic_listen_neutral_01',240)}
# Quaternius Universal Animation Library (CC0): döyüş hərəkətləri
UAL={'comel_yeri':(1,'Crouch_Fwd_Loop'),'comel_dur':(1,'Crouch_Idle_Loop'),'zerbe_sine':(1,'Hit_Chest'),'zerbe_bas':(1,'Hit_Head'),'geri_at':(2,'Hit_Knockback'),'qalx':(2,'LayToIdle'),'at':(2,'OverhandThrow'),'sarima':(1,'Fixing_Kneeling')}
bpy.ops.wm.read_factory_settings(use_empty=True); sc=bpy.context.scene; sc.render.fps=30
bpy.ops.import_scene.fbx(filepath=f'{P}/xam/esger/{M}_Military_Male_0{NO}.fbx')
arm=next(o for o in bpy.data.objects if o.type=='ARMATURE'); me=next(o for o in bpy.data.objects if o.type=='MESH')
for o in list(bpy.data.objects):
    if o not in (arm,me): bpy.data.objects.remove(o)
arm.animation_data_clear(); 
for pb in arm.pose.bones: pb.matrix_basis=Matrix()
bpy.context.view_layer.update(); bpy.ops.object.select_all(action='SELECT'); bpy.context.view_layer.objects.active=arm
if me.parent!=arm: print('valideyn',me.parent)
bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
for a in list(bpy.data.actions): bpy.data.actions.remove(a)
arm.name='Skelet'; me.name='beden'; B=arm.data.bones; h=lambda n:(arm.matrix_world@B[n].head_local)
print('boy',max((me.matrix_world@v.co).z for v in me.data.vertices),'pelvis',h('Bip01 Pelvis'),'ayaq istiqamet',h('Bip01 L Toe0')-h('Bip01 L Foot') if 'Bip01 L Toe0' in B else None,'sol el x',h('Bip01 L Hand'))
ISTE=[b.name for b in B if not any(q in b.name for q in ('Finger','Eye','Mouth','Lip','lip','Jaw','Tongue','Masseter','Caninus','Cheek','Nose','brow'))]; print(len(ISTE),ISTE)
rest={b.name:b.matrix_local.copy() for b in B}; par={b.name:b.parent.name if b.parent else None for b in B}
def kocur(ad,fayl,maks):
    evvel=set(bpy.data.objects); bpy.ops.import_scene.fbx(filepath=f'{P}/xam/anim/{fayl}.max.fbx'); yeni=[o for o in bpy.data.objects if o not in evvel]
    src=next(o for o in yeni if o.type=='ARMATURE'); hel=[o for o in yeni if 'MotionExtraction' in o.name]
    f0,f1=src.animation_data.action.frame_range; f0=int(f0); f1=min(int(f1),f0+maks); act=bpy.data.actions.new(ad); arm.animation_data_create(); arm.animation_data.action=act
    sc.frame_set(f0); hq0=None; p0=hel[0].matrix_world.translation.copy() if hel else Vector()
    for f in range(f0,f1+1):
        sc.frame_set(f); W=src.matrix_world; dunya={}
        for n in ISTE:
            sp=src.pose.bones.get(n)
            if not sp: continue
            q=(W@sp.matrix).to_quaternion(); pr=par[n]
            if pr is None:
                z=(W@sp.matrix).translation
                if hq0 is None: hq0=src.data.bones[n]; 
                loc=Vector((z.x-hx(hel),z.y-hy(hel),z.z)) if hel else z
                m=Matrix.LocRotScale(loc,q,None)
            else:
                b=dunya.get(pr,None)
                if b is None: b=rest[pr]
                loc=(b@(rest[pr].inverted()@rest[n])).translation; m=Matrix.LocRotScale(loc,q,None)
            dunya[n]=m; pm=(dunya.get(pr) if pr else None); yer=(pm@(rest[pr].inverted()@rest[n])) if pr else rest[n]
            bas=yer.inverted()@m; t=arm.pose.bones[n]; t.rotation_mode='QUATERNION'; q=bas.to_quaternion()
            if f>f0 and q.dot(t.rotation_quaternion)<0: q.negate()
            t.rotation_quaternion=q; t.keyframe_insert('rotation_quaternion',frame=f-f0)
            if pr is None: t.location=bas.translation; t.keyframe_insert('location',frame=f-f0)
    p1=hel[0].matrix_world.translation.copy() if hel else Vector(); sn=(f1-f0)/30; print('ANIM',ad,'müddət %.2f s, sürət %.2f m/s'%(sn,(p1-p0).length/max(sn,.01)),'pelvis z %.2f'%z.z)
    act.use_fake_user=True; arm.animation_data.action=None
    for o in yeni: bpy.data.objects.remove(o)
    for a in list(bpy.data.actions):
        if a.name not in AN and a.name not in UAL: bpy.data.actions.remove(a)
def hx(h): return h[0].matrix_world.translation.x
def hy(h): return h[0].matrix_world.translation.y
for ad,(f,m) in AN.items(): kocur(ad,f,m)

AD1={'Pelvis':'DEF-hips','Spine':'DEF-spine.001','Spine1':'DEF-spine.002','Spine2':'DEF-spine.003','Neck':'DEF-neck','Head':'DEF-head'}
AD2={'Pelvis':'pelvis','Spine':'spine_01','Spine1':'spine_02','Spine2':'spine_03','Neck':'neck_01','Head':'Head'}
for k,a,b in (('L','L','l'),('R','R','r')):
    for t,x,y in (('Clavicle','shoulder','clavicle'),('UpperArm','upper_arm','upperarm'),('Forearm','forearm','lowerarm'),('Hand','hand','hand'),('Thigh','thigh','thigh'),('Calf','shin','calf'),('Foot','foot','foot'),('Toe0','toe','ball')):
        AD1[f'{k} {t}']=f'DEF-{x}.{a}'; AD2[f'{k} {t}']=f'{y}_{b}'
USAQ={'Clavicle':'UpperArm','UpperArm':'Forearm','Forearm':'Hand','Thigh':'Calf','Calf':'Foot','Foot':'Toe0'}
def ual(no,kl):
    fn={1:'u/Animation Library[Standard]/Godot/AnimationLibrary_Godot_Standard.glb',2:'u_2/Universal Animation Library 2 [Standard]/Unreal-Godot/UAL2_Standard.glb'}[no]; AD={1:AD1,2:AD2}[no]
    evvel=set(bpy.data.objects); ea=set(bpy.data.actions); bpy.ops.import_scene.gltf(filepath=f'{P}/xam/ual/{fn}'); yeni=[o for o in bpy.data.objects if o not in evvel]; ac={a.name:a for a in bpy.data.actions if a not in ea}
    src=next(o for o in yeni if o.type=='ARMATURE'); src.animation_data_create()
    for t in list(src.animation_data.nla_tracks): src.animation_data.nla_tracks.remove(t)
    def qoy(a):
        src.animation_data.action=a
        if hasattr(a,'slots') and len(a.slots): src.animation_data.action_slot=a.slots[0]
    W=src.matrix_world; qoy(ac['A_TPose']); sc.frame_set(0); bpy.context.view_layer.update(); T={n:(W@src.pose.bones[AD[n]].matrix) for n in AD}; hr=T['Pelvis'].translation.copy(); 
    d=lambda m,a,b:(m[b].translation-m[a].translation).normalized(); RT={n:arm.matrix_world@rest['Bip01 '+n] for n in AD}
    print('üz',no,'mənbə',tuple(round(x,2) for x in d(T,'L Foot','L Toe0')),'hədəf',tuple(round(x,2) for x in d(RT,'L Foot','L Toe0'))); A={}
    for n in AD:
        k=n.split(' ')
        if len(k)==2 and k[1] in USAQ: A[n]=d(RT,n,k[0]+' '+USAQ[k[1]]).rotation_difference(d(T,n,k[0]+' '+USAQ[k[1]]))
        elif len(k)==2 and k[1]=='Hand': A[n]=A[k[0]+' Forearm'].copy()
        elif len(k)==2 and k[1]=='Toe0': A[n]=A[k[0]+' Foot'].copy()
        else: A[n]=Quaternion()
    ol=RT['Pelvis'].translation.z/hr.z
    for ad,ka in kl:
        a=ac[ka]; f0,f1=a.frame_range; f0=int(round(f0)); f1=int(round(f1)); qoy(a); act=bpy.data.actions.new(ad); arm.animation_data_create(); arm.animation_data.action=act; ev={}
        for f in range(f0,f1+1):
            sc.frame_set(f); dunya={}
            for n in ISTE:
                kn=n.replace('Bip01 ',''); pr=par[n]
                if kn not in AD:
                    if pr is None: dunya[n]=None
                    continue
                m=W@src.pose.bones[AD[kn]].matrix; q=(m.to_quaternion()@T[kn].to_quaternion().inverted())@A[kn]@rest[n].to_quaternion(); b=dunya.get(pr)
                if pr is None:   # çanaq kök sümükdür: yerdəyişməni də daşıyır
                    mm=Matrix.LocRotScale(RT['Pelvis'].translation+(m.translation-hr)*ol,q,None); dunya[n]=mm; bs=rest[n].inverted()@mm; t=arm.pose.bones[n]; t.rotation_mode='QUATERNION'; q2=bs.to_quaternion()
                    if n in ev and q2.dot(ev[n])<0: q2.negate()
                    ev[n]=q2; t.rotation_quaternion=q2; t.location=bs.translation; t.keyframe_insert('rotation_quaternion',frame=f-f0); t.keyframe_insert('location',frame=f-f0); continue
                yer=b@(rest[pr].inverted()@rest[n]); mm=Matrix.LocRotScale(yer.translation,q,None); dunya[n]=mm; bs=yer.inverted()@mm; t=arm.pose.bones[n]; t.rotation_mode='QUATERNION'; q2=bs.to_quaternion()
                if n in ev and q2.dot(ev[n])<0: q2.negate()
                ev[n]=q2; t.rotation_quaternion=q2; t.keyframe_insert('rotation_quaternion',frame=f-f0)
        act.use_fake_user=True; arm.animation_data.action=None; print('UAL',ad,'%.2f s'%((f1-f0)/30))
    for o in yeni: bpy.data.objects.remove(o)
    for a in list(bpy.data.actions):
        if a.name not in AN and a.name not in UAL: bpy.data.actions.remove(a)
for no in (1,2): ual(no,[(a,k) for a,(n,k) in UAL.items() if n==no])
for pb in arm.pose.bones: pb.matrix_basis=Matrix()
def cix(fn,anim):
    bpy.ops.export_scene.gltf(filepath=fn,use_selection=True,export_animations=anim,export_animation_mode='ACTIONS',export_materials='PLACEHOLDER',export_skins=True,export_yup=True,export_def_bones=False,export_optimize_animation_size=False,export_all_influences=False)
bpy.ops.object.select_all(action='SELECT'); cix(f'{OUT}/{M}.glb',True)
if M=='m01':
    # birinci şəxs üçün yalnız qollar
    import bmesh
    gi={g.index for g in me.vertex_groups if any(q in g.name for q in ('Arm','arm','Hand','Finger'))}; bm=bmesh.new(); bm.from_mesh(me.data); dl=bm.verts.layers.deform.active
    sil=[v for v in bm.verts if sum(w for g,w in v[dl].items() if g in gi)<.55]; bmesh.ops.delete(bm,geom=sil,context='VERTS'); bm.to_mesh(me.data); print('qol üzləri',len(bm.faces),[m.name for m in me.data.materials]); bm.free(); cix(f'{OUT}/qollar.glb',False)
print('BİTDİ',M)
