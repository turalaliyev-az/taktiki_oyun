#!/bin/bash
# Açıq lisenziyalı xam modelləri yükləyir: Microsoft Rocketbox (MIT), Blender (GPL alət)
P="$(cd "$(dirname "$0")/.." && pwd)"
( cd $P/alet; B=https://download.blender.org/release/Blender5.3; curl -sSLO $B/blender-5.3.1-linux-x64.tar.xz; curl -sSLO $B/blender-5.3.1.sha256
  grep linux-x64.tar.xz blender-5.3.1.sha256 | sha256sum -c - && tar xJf blender-5.3.1-linux-x64.tar.xz && mv blender-5.3.1-linux-x64 blender && rm blender-5.3.1-linux-x64.tar.xz blender-5.3.1.sha256; echo "blender bitdi" ) &
( cd $P/xam/esger; R=https://raw.githubusercontent.com/microsoft/Microsoft-Rocketbox/master; curl -sSL $R/LICENSE.md -o LICENSE.md
  python3 -I - "$P/xam/rb.json" > url.txt <<'PY'
import json,sys,re
t=[x['path'] for x in json.load(open(sys.argv[1]))['tree']]
for p in t:
    if re.search(r'Assets/Avatars/Professions/Military_Male_0[134]/(Export/Military_Male_0\d\.fbx|Textures/.*(body|head|helmet|equipment)_(color|color_acu|normal|specular)\.tga|Military_Male_0\d\.png)$',p): print(p)
an='m_idle_neutral_01 m_idle_breathe_01 m_idle_look_around_01 m_crouch_idle m_walk_neutral m_walk_neutral_01 m_walk_fast_01 m_walk_slow_01 m_run_neutral m_run_neutral_01 m_run_slow_01 m_run_fast_01 m_run_injured m_walk_bruised'.split()
for p in t:
    if 'Assets/Animations/' in p and p.split('/')[-1].replace('.max.fbx','') in an: print(p)
PY
  xargs -P 8 -I{} sh -c 'f=$(basename "{}"); case "{}" in *Animations*) o=../anim/$f;; *Military_Male_01*) o=m01_$f;; *Male_03*) o=m03_$f;; *) o=m04_$f;; esac; curl -sSL --retry 3 "'$R'/{}" -o $o' < url.txt; echo "əsgərlər bitdi" ) &
wait
