#!/usr/bin/env python3
"""Portraits d'Angel et d'Elior, dessinés avec l'outil du jeu DS de DidiKaria.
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
Y0=P.yeux; P.yeux=yeux
def yeux_elior(t,p,r,expr,etat,couleur_sort=None):       # yeux vairons : droit jaune, gauche vert
    q=P.parametres_yeux(p,r,expr)
    for s in(-1,1): P.oeil(t,dict(p,yeux=(242,212,40) if s<0 else (60,190,96)),r,q,50+s*9.6,s,etat,couleur_sort)
    return q
el=next(dict(q) for q in P.PG.PERSOS if q["nom"]=="Elior")
ho=dict(el,veste_ouverte=(28,92,130),haut=(34,142,104))
def calot(t):
    t.forme([(36,19),(38,8),(64,8),(67,19),(52,22)],(24,74,104),ep=1.0); t.forme([(36,19),(36.6,15.5),(66.2,15.5),(67,19),(52,22)],(40,150,108),ep=.8); t.ellipse(52,14,2.2,2.6,(232,180,70),ep=.7)
im=Image.new("RGBA",(1024,128))                       # 2 rangées de 16 cases
for i,(e,b) in enumerate((("neutre",0),("colere",0),("inquiet",0),("neutre",2))):
    x=P.portrait(p,e,0,b); x=x[0] if isinstance(x,tuple) else x
    if i==0: print(x.size,x.mode); x.convert("RGB").resize((512,512)).save("/tmp/p.png")
    im.paste(x.convert("RGBA").resize((64,64),Image.LANCZOS),(i*64,0))
P.yeux=yeux_elior
for j,(q,av) in enumerate(((el,None),(ho,calot))):
    for i,(e,b) in enumerate((("neutre",0),("colere",0),("inquiet",0),("neutre",2))):
        x=P.portrait(q,e,0,b,avant_fn=av); im.paste(x.convert("RGBA").resize((64,64),Image.LANCZOS),((4+j*4+i)*64,0))
an=next((dict(q) for q in P.PG.PERSOS if q["nom"]=="Ancienne"))
an.update(haut=(92,66,82))
def fichu(t):                                             # Vera (PROPOSITION) : fichu rouge noué sous le menton
    c=(158,38,48); b=P.lisse([(50,13),(67,18),(75,34),(74,52),(66,68),(56,75),(62,66),(68,52),(66,36),(58,27),(50,25),(42,27),(34,36),(32,52),(38,66),(44,75),(34,68),(26,52),(25,34),(33,18)],6)
    t.forme(b,c,ep=1.0); t.forme(P.lisse([(44,73),(56,73),(60,84),(50,79),(40,84)],5),c,ep=.9)
    for x,y in((38,20),(50,17),(62,20),(29,36),(71,36),(28,50),(72,50)): t.ellipse(x,y,1.3,1.3,(236,190,96),contour=None)
P.yeux=Y0
for i,(e,b) in enumerate((("neutre",0),("colere",0),("inquiet",0),("neutre",2))):
    x=P.portrait(an,e,0,b,avant_fn=fichu); im.paste(x.convert("RGBA").resize((64,64),Image.LANCZOS),((12+i)*64,0))
mo=next(dict(q) for q in P.PG.PERSOS if q["nom"]=="Homme")
mo.update(peau=(240,210,190),peau_ombre=(214,176,156),cheveux=(136,138,150),reflet=(190,194,208),yeux=(150,196,226),haut=(30,28,36),chemise=(30,28,36),manteau=(38,34,44),manteau_bord=(172,30,42),pantalon=(30,28,36),boutons=(226,180,80),sourire=False)
def casquette(t):                                         # commandant Morozov (PROPOSITION)
    t.forme(P.lisse([(22,22),(28,9),(50,4),(72,9),(78,22),(68,27),(50,25),(32,27)],6),(38,34,44),ep=1.1)
    t.forme([(28,22),(50,19.5),(72,22),(73,29),(50,27),(27,29)],(164,26,38),ep=.9); t.forme(P.lisse([(27,28.5),(50,26.5),(73,28.5),(66,34),(50,33),(34,34)],6),(20,18,24),ep=1.0)
    
    for s in(-1,1): t.forme([(50+s*7,88),(50+s*22,84),(50+s*24,100),(50+s*4,100)],(164,26,38),ep=.9)
    t.ellipse(50,18,3.2,3.4,(226,180,80),ep=.8); t.trait([(37,38),(35,46),(36.5,55)],(176,92,84),1.3)          # cicatrice
for i,(e,b) in enumerate((("neutre",0),("colere",0),("inquiet",0),("neutre",2))):
    x=P.portrait(mo,e,0,b,avant_fn=casquette); im.paste(x.convert("RGBA").resize((64,64),Image.LANCZOS),(i*64,64))
gh=next(dict(q) for q in P.PG.PERSOS if q["nom"]=="Habitant")
gh.update(peau=(255,222,204),peau_ombre=(232,186,166),cheveux=(222,224,234),reflet=(250,250,255),yeux=(250,196,30),haut=(178,181,194),ceinture=(70,48,36),pantalon=(60,58,64),sourire=False)
def tenue(t):                                             # Ghost : écharpe rouge et harnais (fiche validée)
    t.forme(P.lisse([(33,75),(50,80),(67,75),(71,84),(50,92),(29,84)],6),(156,24,36),ep=1.0); t.forme(P.lisse([(60,84),(68,83),(71,99),(62,100)],5),(136,20,32),ep=.9)
    t.forme([(26,90),(32,87),(36,100),(29,100)],(76,52,38),ep=.8)
for i,(e,b) in enumerate((("neutre",0),("colere",0),("inquiet",0),("neutre",2))):
    x=P.portrait(gh,e,0,b,avant_fn=tenue); x=x[0] if isinstance(x,tuple) else x; im.paste(x.convert("RGBA").resize((64,64),Image.LANCZOS),((4+i)*64,64))
im.resize((2048,256)).convert("RGB").save("/tmp/p.png")
im.save(R+"/gfx/portraits.png")
