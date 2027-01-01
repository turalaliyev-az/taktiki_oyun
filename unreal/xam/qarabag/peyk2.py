# Peyk rənginin dəqiq qatı (20 m) yalnız oyun sahəsi üçün: yuk/p2_<plitə>.npz
import os,numpy as np,rasterio
from rasterio.windows import from_bounds
from concurrent.futures import ThreadPoolExecutor
os.environ.update(GDAL_DISABLE_READDIR_ON_OPEN='EMPTY_DIR',CPL_VSIL_CURL_ALLOWED_EXTENSIONS='.tif',GDAL_HTTP_MULTIRANGE='YES',GDAL_HTTP_MAX_RETRY='5',GDAL_HTTP_RETRY_DELAY='2')
D=os.path.join(os.path.dirname(os.path.abspath(__file__)),'yuk')
B=(45.56,38.81,47.74,40.49)
def al(t):
    N,E=t; c=f'{D}/p2_N{N}E{E}.npz'
    if os.path.exists(c): return f'hazır {c}'
    u=f'/vsicurl/https://esa-worldcover-s2.s3.amazonaws.com/rgbnir/2021/N{N}/ESA_WorldCover_10m_2021_v200_N{N}E0{E}_S2RGBNIR.tif'
    with rasterio.open(u) as r:
        b=(max(B[0],E),max(B[1],N),min(B[2],E+1),min(B[3],N+1))
        w=from_bounds(*b,transform=r.transform).round_offsets().round_lengths()
        a=r.read([1,2,3,4],window=w,out_shape=(4,int(w.height)//2,int(w.width)//2)); q=r.window_bounds(w)
    np.savez(c+'.yarim.npz',a=a,b=np.array(q)); os.replace(c+'.yarim.npz',c)
    return f'{c} {a.shape}'
with ThreadPoolExecutor(5) as e:
    for s in e.map(al,[(39,46),(39,45),(39,47),(40,46),(38,46),(40,45),(40,47),(38,45),(38,47)]): print(s,flush=True)
print('BITDI')
