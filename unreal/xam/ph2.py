# Poly Haven (CC0): Qarabağ xəritəsi və təbiət üçün modellər, səthlər. İstifadə: python3 -I ph2.py
import json,os,urllib.request,concurrent.futures as cf
K='/media/tural/D/UnrealLayihe/xam/ph2'; H={'User-Agent':'asset-fetch/1.0'}
def al(u,o):
    if os.path.exists(o) and os.path.getsize(o)>0: return
    os.makedirs(os.path.dirname(o),exist_ok=True); s=None
    for i in range(3):
        try:
            d=urllib.request.urlopen(urllib.request.Request(u,headers=H),timeout=200).read(); open(o,'wb').write(d); return
        except Exception as e: s=e
    print('SEHV',u,s)
def fayl(k): return json.load(urllib.request.urlopen(urllib.request.Request('https://api.polyhaven.com/files/'+k,headers=H),timeout=60))
TEX='cobblestone_floor_04 castle_wall_slates rustic_stone_wall white_sandstone_bricks_03 clay_roof_tiles_03 leaves_forest_ground marble_cliff_05 rocky_trail castle_brick_07 sandstone_blocks_08 medieval_blocks_05 aerial_grass_rock'.split()
MDL={'fir_sapling_medium':'2k','searsia_lucida':'1k','coastal_cliff_02':'2k','namaqualand_cliff_02':'2k','rock_face_01':'2k','rock_moss_set_02':'2k','mountainside':'2k','shrub_04':'1k','dead_tree_trunk_02':'1k','dry_branches_medium_01':'1k'}
isl=[]
def tex(k):
    d=fayl(k)
    for a,n in (('Diffuse','diff'),('nor_gl','nor'),('arm','arm')):
        if a in d: isl.append((d[a]['2k']['jpg']['url'],f'{K}/tex/{k}_{n}.jpg'))
        else: print('yox',k,a,list(d))
def mdl(k):
    r=MDL[k]; g=fayl(k)['gltf'][r]['gltf']; b=os.path.basename
    isl.append((g['url'],f'{K}/{k}/{k}.gltf'))
    for n,v in g['include'].items():
        if '..' in n or n.startswith('/'): raise SystemExit('pis yol '+n)
        isl.append((v['url'],f'{K}/{k}/{n}'))
with cf.ThreadPoolExecutor(8) as x:
    list(x.map(tex,TEX)); list(x.map(mdl,MDL)); list(x.map(lambda a:al(*a),isl))
print('bitdi',len(isl))
