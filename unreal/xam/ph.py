# Poly Haven (CC0) divar teksturaları: diff, nor, arm (2k)
import json,sys,urllib.request,concurrent.futures as cf
H={'User-Agent':'asset-fetch/1.0'}
al=lambda u:urllib.request.urlopen(urllib.request.Request(u,headers=H),timeout=120).read()
def tex(k):
    d=json.loads(al('https://api.polyhaven.com/files/'+k))
    for a,n in (('Diffuse','diff'),('nor_gl','nor'),('arm','arm')):
        if a not in d: print('yox',k,a,list(d)); continue
        b=al(d[a]['2k']['jpg']['url']); open(f'{sys.argv[1]}/{k}_{n}.jpg','wb').write(b); print(k,n,len(b))
with cf.ThreadPoolExecutor(4) as x: list(x.map(tex,sys.argv[2:]))
