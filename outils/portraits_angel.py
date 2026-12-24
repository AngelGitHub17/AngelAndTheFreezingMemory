#!/usr/bin/env python3
"""Portraits d'Angel, dessinés avec l'outil du jeu DS de DidiKaria.
Usage : portraits_angel.py chemin/vers/AngelAndTheLifeBroken
Angel a déjà perdu un œil : son œil gauche est électronique, mais DISSIMULÉ (même couleur que l'autre,
un anneau très fin et un point de lumière). Personne n'en parle dans le jeu."""
import os,sys,inspect
from PIL import Image
DS=os.path.abspath(sys.argv[1]); sys.path.insert(0,DS+"/outils")
import portraits as P
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
p=next(dict(q) for q in P.PG.PERSOS if q["nom"]=="Angel (démon)") if hasattr(P,"PG") else None
def yeux(t,p,r,expr,etat,couleur_sort=None):
    q=P.parametres_yeux(p,r,expr)
    for s in(-1,1): P.oeil(t,p,r,q,50+s*9.6,s,etat,couleur_sort)
    if etat<2:
        cx,cy=59.9,(q["haut"]+q["bas"])/2+.6
        t.trait(P.ellipse_pts(cx,cy,2.5,2.9,20),(255,176,170),.40); t.ellipse(cx,cy,.8,.8,(236,250,255),contour=None)
    return q
P.yeux=yeux
im=Image.new("RGBA",(256,64))
for i,(e,b) in enumerate((("neutre",0),("colere",0),("inquiet",0),("neutre",2))):
    x=P.portrait(p,e,0,b); x=x[0] if isinstance(x,tuple) else x
    if i==0: print(x.size,x.mode); x.convert("RGB").resize((512,512)).save("/tmp/p.png")
    im.paste(x.convert("RGBA").resize((64,64),Image.LANCZOS),(i*64,0))
im.save(R+"/gfx/portraits.png")
