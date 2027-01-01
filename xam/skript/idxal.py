# Şəkillərin idxal qaydası: VRAM sıxılması + mipmap (yaddaş 4-8 dəfə az). İstifadə: python3 idxal.py OYUN_QOVLUĞU
import sys, os, glob, re
R=sys.argv[1]
for f in glob.glob(R+'/model/**/*',recursive=True):
    e=f.rsplit('.',1)[-1].lower()
    if e not in ('jpg','png','hdr'): continue
    n=1 if re.search(r'(_n|_nor|_nor_gl\w*|normal)\w*\.(jpg|png)$',f) else 2 if e!='hdr' else 0
    p=f+'.import'; d3='true' if n!=0 else 'false'
    if os.path.exists(p):
        s=open(p).read(); y=re.sub(r'compress/mode=\d','compress/mode=2',s); y=re.sub(r'mipmaps/generate=\w+','mipmaps/generate=true',y); y=re.sub(r'compress/normal_map=\d',f'compress/normal_map={n}',y); y=re.sub(r'detect_3d/compress_to=\d','detect_3d/compress_to=0',y)
        if y!=s: open(p,'w').write(y); print('dəyişdi',os.path.basename(f))
    else:
        open(p,'w').write(f'[remap]\n\nimporter="texture"\ntype="CompressedTexture2D"\n\n[deps]\n\nsource_file="res://{os.path.relpath(f,R)}"\n\n[params]\n\ncompress/mode=2\ncompress/high_quality=false\ncompress/hdr_compression=1\ncompress/normal_map={n}\nmipmaps/generate=true\nroughness/mode=0\ndetect_3d/compress_to=0\n')
