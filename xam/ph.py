# Poly Haven (CC0) materialları, modelləri və səma
import json,os,sys,urllib.request,concurrent.futures as cf
K=os.path.join(os.path.dirname(os.path.abspath(__file__)),'ph'); H={'User-Agent':'asset-fetch/1.0'}
def al(u,o):
    if os.path.exists(o) and os.path.getsize(o)>0: return
    os.makedirs(os.path.dirname(o),exist_ok=True)
    for i in range(3):
        try:
            d=urllib.request.urlopen(urllib.request.Request(u,headers=H),timeout=120).read(); open(o,'wb').write(d); return
        except Exception as e: s=e
    print('SEHV',u,s)
def fayl(k): return json.load(urllib.request.urlopen(urllib.request.Request('https://api.polyhaven.com/files/'+k,headers=H),timeout=60))
TEX='forrest_ground_01 grass_path_2 dirt_floor coast_sand_01 cliff_side concrete_wall_004 concrete_wall_006 brick_wall_006 old_planks_02 corrugated_iron_02 container_side green_metal_rust hessian_230 concrete_floor_02 worn_corrugated_iron gravel_road'.split()
M2='bolt_action_rifle_7_62 service_pistol'.split()
M1='wooden_military_crate old_military_crate boulder_01 rock_moss_set_01 concrete_road_barrier metal_jerrycan_green Barrel_01 vintage_radio_transceiver ammo_box grass_medium_01 grass_medium_02 shrub_02 shrub_04 fern_02 fir_sapling_medium tree_stump_01'.split()
isl=[]
def tex(k):
    d=fayl(k)
    for a,n in (('Diffuse','diff'),('nor_gl','nor'),('arm','arm')):
        if a in d: isl.append((d[a]['2k']['jpg']['url'],f'{K}/tex/{k}_{n}.jpg'))
        else: print('yox',k,a,list(d))
def mdl(k,r):
    g=fayl(k)['gltf'][r]['gltf']; isl.append((g['url'],f'{K}/{k}/{k}.gltf'))
    for n,v in g['include'].items(): isl.append((v['url'],f'{K}/{k}/{n}'))
with cf.ThreadPoolExecutor(8) as x:
    list(x.map(tex,TEX)); list(x.map(lambda k:mdl(k,'2k'),M2)); list(x.map(lambda k:mdl(k,'1k'),M1))
    h=fayl('kloofendal_48d_partly_cloudy_puresky'); isl.append((h['hdri']['4k']['hdr']['url'],f'{K}/sema.hdr'))
    list(x.map(lambda a:al(*a),isl))
print('ph bitdi',len(isl))
