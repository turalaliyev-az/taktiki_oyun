# OpenStreetMap-dan oyun sahəsinin yolları, çayları, gölləri, məntəqələri, binaları -> yuk/osm.pkl (koordinatlar: oyun metri, x şərq, z cənub)
import osmium,pickle,math,os,sys,collections
D=os.path.join(os.path.dirname(os.path.abspath(__file__)),'yuk')
K=6371000*math.pi/180; C=math.cos(math.radians(39.65)); H=92160+2000
def xz(lon,lat): return ((lon-46.65)*K*C,-(lat-39.65)*K)
def ic(p): return any(-H<x<H and -H<z<H for x,z in p)
class Q(osmium.SimpleHandler):
    def __init__(s):
        super().__init__(); s.yol=[];s.su=[];s.gol=[];s.yer=[];s.bina=[];s.xett=[];s.say=collections.Counter();s.sahe=[]
    def node(s,n):
        t=n.tags
        if 'place' in t and t['place'] in('city','town','village','hamlet','suburb','neighbourhood','isolated_dwelling','locality'):
            x,z=xz(n.location.lon,n.location.lat)
            if abs(x)<H and abs(z)<H: s.yer.append((t['place'],t.get('name:az') or '',t.get('name') or '',x,z,t.get('population') or '', {k.k:k.v for k in t if 'name' in k.k}))
        elif t.get('natural') in('peak','saddle') or t.get('mountain_pass')=='yes':
            x,z=xz(n.location.lon,n.location.lat)
            if abs(x)<H and abs(z)<H: s.yer.append((t.get('natural') or 'pass',t.get('name:az') or '',t.get('name') or '',x,z,t.get('ele') or '',{}))
    def way(s,w):
        t=w.tags
        if not('highway' in t or 'waterway' in t or 'railway' in t or 'aeroway' in t or t.get('power')=='line'): return
        try: p=[xz(n.location.lon,n.location.lat) for n in w.nodes if n.location.valid()]
        except Exception: return
        if len(p)<2 or not ic(p): return
        if 'highway' in t: s.yol.append((t['highway'],t.get('surface') or '',t.get('name:az') or t.get('name') or '',t.get('ref') or '',t.get('bridge') or '',t.get('tunnel') or '',p)); s.say['y_'+t['highway']]+=1
        elif 'waterway' in t: s.su.append((t['waterway'],t.get('name:az') or t.get('name') or '',t.get('width') or '',t.get('intermittent') or '',p)); s.say['su_'+t['waterway']]+=1
        else: s.xett.append((t.get('railway') or t.get('aeroway') or 'power',p)); s.say['x_'+(t.get('railway') or t.get('aeroway') or 'power')]+=1
    def area(s,a):
        t=a.tags
        n='bina' if 'building' in t else 'gol' if t.get('natural')=='water' or t.get('landuse')=='reservoir' or t.get('waterway')=='riverbank' else None
        if not n and t.get('landuse') in('residential','industrial','military','cemetery','orchard','vineyard') : n='sahe'
        if not n: return
        for o in a.outer_rings():
            try: p=[xz(k.lon,k.lat) for k in o if k.location.valid()]
            except Exception: continue
            if len(p)<4 or not ic(p): continue
            if n=='bina': s.bina.append((t['building'],t.get('building:levels') or '',t.get('name:az') or t.get('name') or '',p[:-1])); s.say['bina']+=1
            elif n=='sahe': s.sahe.append((t['landuse'],p)); s.say['sahe_'+t['landuse']]+=1
            else:
                ic_=[[xz(k.lon,k.lat) for k in i] for i in a.inner_rings(o)]
                s.gol.append((t.get('water') or '',t.get('name:az') or t.get('name') or '',p,ic_)); s.say['gol']+=1
q=Q(); q.apply_file(f'{D}/osm.pbf',locations=True,idx='flex_mem')
pickle.dump({'yol':q.yol,'su':q.su,'gol':q.gol,'yer':q.yer,'bina':q.bina,'xett':q.xett,'sahe':q.sahe},open(f'{D}/osm.pkl','wb'))
for k,v in sorted(q.say.items()): print(k,v)
print(collections.Counter(y[0] for y in q.yer))
print([ (y[0],y[1],y[2]) for y in q.yer if y[0] in('city','town')])
