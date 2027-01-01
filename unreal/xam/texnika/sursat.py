# uçan raket (3.1 m) və bomba (1.9 m): mərkəz ağırlıq nöqtəsidir, qabaq +Y
from alet import *
def raket():
    g=H('govde'); g.torna([(-1.5,.05),(-1.5,.10),(-1.35,.115),(.9,.115),(1.15,.10),(1.42,.05),(1.55,0)],'bomba',(0,0,0),'y',18)
    for a in (45,135,225,315):
        c,s=math.cos(math.radians(a)),math.sin(math.radians(a))
        g.kub((c*.24,-1.22,s*.24),(.30,.34,.014),'bomba',.002,(0,-a,0)); g.kub((c*.17,.75,s*.17),(.16,.16,.012),'tx_metal',.002,(0,-a,0))
    return [g],{}
def bomba():
    g=H('govde'); g.torna([(-.95,.03),(-.95,.10),(-.55,.15),(-.30,.163),(.45,.163),(.72,.13),(.90,.06),(.96,0)],'bomba',(0,0,0),'y',20)
    for a in (45,135,225,315):
        c,s=math.cos(math.radians(a)),math.sin(math.radians(a)); g.kub((c*.17,-.72,s*.17),(.20,.40,.014),'bomba',.002,(0,-a,0))
    return [g],{}
