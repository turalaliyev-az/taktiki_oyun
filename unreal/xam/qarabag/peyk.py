# Sentinel-2 peyk rəngi (ESA WorldCover kompoziti, 2021, CC BY 4.0). Böyük faylın yalnız kiçildilmiş qatı oxunur: 30 m-lik RGB -> yuk/peyk_<plitə>.npz
import os,sys,numpy as np,rasterio
from concurrent.futures import ThreadPoolExecutor
os.environ.update(GDAL_DISABLE_READDIR_ON_OPEN='EMPTY_DIR',CPL_VSIL_CURL_ALLOWED_EXTENSIONS='.tif',GDAL_HTTP_MULTIRANGE='YES',GDAL_HTTP_MAX_RETRY='4',GDAL_HTTP_RETRY_DELAY='2')
D=os.path.join(os.path.dirname(os.path.abspath(__file__)),'yuk')
def al(t):
    N,E=t; c=f'{D}/peyk_N{N}E{E}.npz'
    if os.path.exists(c): return f'hazır {c}'
    u=f'/vsicurl/https://esa-worldcover-s2.s3.amazonaws.com/rgbnir/2021/N{N}/ESA_WorldCover_10m_2021_v200_N{N}E0{E}_S2RGBNIR.tif'
    with rasterio.open(u) as r:
        k=4 if 4 in r.overviews(1) else r.overviews(1)[0]
        a=r.read([1,2,3],out_shape=(3,r.height//k,r.width//k)); b=r.bounds
    np.savez_compressed(c+'.yarim.npz',a=a,b=np.array([b.left,b.bottom,b.right,b.top])); os.replace(c+'.yarim.npz',c)
    return f'{c} {a.shape} {a.dtype} bölmə {k} orta {a.mean(axis=(1,2))}'
with ThreadPoolExecutor(3) as e:
    for s in e.map(al,[(n,x) for n in (38,39,40) for x in (45,46,47)]): print(s,flush=True)
print('BITDI')
