#!/usr/bin/env python3
"""Textures, modèles 3D et décor de « Angel and the Freezing Memory ».
Tout est créé de zéro. Produit gfx/atlas.png, gfx/carte.png, romfs/modeles.bin, romfs/monde.bin"""
import math, random, struct, os
import numpy as np
from PIL import Image, ImageDraw
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
rnd=random.Random(1983)
# ---------------------------------------------------------------- atlas 256x256, cases de 32
T={}
atlas=Image.new("RGBA",(256,256),(255,255,255,255))
def case(nom,img):
    i=len(T); x,y=(i%8)*32,(i//8)*32; atlas.paste(img,(x,y)); T[nom]=(x,y)
def bruit(base,amp,g=1,seed=0):
    r=random.Random(seed); im=Image.new("RGBA",(32,32)); p=im.load()
    for y in range(0,32,g):
        for x in range(0,32,g):
            v=max(0,min(255,base+r.randint(-amp,amp)))
            for a in range(g):
                for b in range(g): p[x+a,y+b]=(v,v,v,255)
    return im
case("blanc",Image.new("RGBA",(32,32),(255,255,255,255)))
im=bruit(244,9,2,1); d=ImageDraw.Draw(im)
for _ in range(9): x,y=rnd.randint(1,28),rnd.randint(1,29); d.line((x,y,x+2,y),fill=(214,216,232,255)); 
case("neige",im)
im=bruit(225,20,2,2); d=ImageDraw.Draw(im)
for _ in range(12): x,y=rnd.randint(1,26),rnd.randint(1,28); d.rectangle((x,y,x+3,y+1),fill=(176,168,176,255))
case("piste",im)
im=bruit(215,18,1,3); d=ImageDraw.Draw(im)
for x in range(2,32,5):
    d.line((x,0,x+rnd.randint(-2,2),31),fill=(130,130,130,255))
case("ecorce",im)
im=bruit(205,16,2,4); d=ImageDraw.Draw(im)
for y in range(3,32,7):
    for x in range(0,32,4): d.line((x,y,x+2,y+3),fill=(135,135,135,255))
case("sapin",im)
im=bruit(215,15,1,5); d=ImageDraw.Draw(im)
for j,y in enumerate(range(0,32,8)):
    d.line((0,y,31,y),fill=(110,105,105,255))
    for x in range((j%2)*8,40,16): d.line((x,y,x,y+7),fill=(110,105,105,255))
case("brique",im)
im=bruit(220,8,1,6); d=ImageDraw.Draw(im)
for x in range(0,32,8): d.line((x,0,x,31),fill=(120,120,120,255))
for x,y in((3,5),(12,24),(20,9),(27,27)): d.point((x,y),fill=(70,70,70,255))
case("bois",im)
im=bruit(210,10,2,7); d=ImageDraw.Draw(im); d.rectangle((0,0,31,31),outline=(110,110,115,255))
for x in(3,28):
    for y in(3,28): d.point((x,y),fill=(255,255,255,255))
d.line((8,20,13,25),fill=(150,140,140,255)); d.line((20,8,24,10),fill=(150,140,140,255))
case("metal",im)
im=bruit(228,9,1,8); d=ImageDraw.Draw(im)
for i in range(-32,32,6): d.line((i,31,i+31,0),fill=(205,205,205,255))
case("tissu",im)
# visage d'Angel (forme démon) : peau claire, yeux rouges, lunettes
def visage():
    S=(255,222,204,255); im=Image.new("RGBA",(32,32),S); d=ImageDraw.Draw(im)
    d.rectangle((0,0,31,4),fill=(196,30,48,255))
    for x0,s in((5,1),(19,-1)):
        d.rectangle((x0,13,x0+8,20),fill=(255,250,250,255))
        d.rectangle((x0+2+ (1 if s>0 else 0),13,x0+5+(1 if s>0 else 0),20),fill=(210,24,34,255))
        d.rectangle((x0+3+(1 if s>0 else 0),15,x0+4+(1 if s>0 else 0),18),fill=(70,4,14,255))
        d.point((x0+3+(1 if s>0 else 0),14),fill=(255,255,255,255))
        d.line((x0,12,x0+8,12),fill=(30,10,20,255))
        d.rectangle((x0-1,11,x0+9,21),outline=(58,52,66,255))
        d.line((x0+(0 if s>0 else 2),8,x0+(6 if s>0 else 8),9 if s>0 else 8),fill=(130,16,40,255))
    # œil gauche électronique, dissimulé : fin anneau et point de lumière
    for X,Y in((21,14),(21,19),(24,14),(24,19)): d.point((X,Y),fill=(255,150,146,255))
    d.point((22,16),fill=(236,250,255,255)); d.point((23,16),fill=(236,250,255,255))
    d.line((15,15,17,15),fill=(58,52,66,255)); d.point((16,22),fill=(226,170,152,255))
    d.line((13,26,19,26),fill=(150,70,70,255)); d.point((12,25),fill=(150,70,70,255))
    d.rectangle((3,22,5,23),fill=(250,196,184,255)); d.rectangle((27,22,29,23),fill=(250,196,184,255))
    return im
case("visage",visage())
def masque(oeil):
    im=bruit(66,6,2,9); d=ImageDraw.Draw(im)
    d.rectangle((0,0,31,5),fill=(48,46,50,255))
    for x in(4,18):
        d.ellipse((x,9,x+9,18),fill=(20,18,22,255)); d.ellipse((x+1,10,x+8,17),fill=oeil)
        d.rectangle((x+2,11,x+4,12),fill=(255,220,210,255))
    d.rectangle((11,20,20,29),fill=(38,36,40,255)); 
    for y in(22,24,26): d.line((13,y,18,y),fill=(104,100,106,255))
    return im
case("masque",masque((226,30,34,255))); case("masque2",masque((255,150,40,255)))
def symb(k):
    im=bruit(205,14,2,20+k); d=ImageDraw.Draw(im); c=(190,16,26,255)
    if k==0: d.ellipse((7,3,24,20),outline=c,width=4)
    if k==1: d.line((16,3,6,20,25,20,16,3),fill=c,width=4)
    if k==2: d.rectangle((7,4,24,20),outline=c,width=4)
    return im
for k,n in enumerate(("cercle","triangle","carre")):
    case("s_"+n,symb(k))
def symb2(k):
    im=symb(k); d=ImageDraw.Draw(im)
    for i in range(k+1): x=16-k*3+i*6; d.rectangle((x-1,24,x,30),fill=(190,16,26,255))
    return im
for k,n in enumerate(("cercle","triangle","carre")): case("i_"+n,symb2(k))
im=Image.new("RGBA",(32,32),(0,0,0,0)); d=ImageDraw.Draw(im)
for i in range(0,32,8): d.line((i,10,i+8,22),fill=(150,140,145,255)); d.line((i,22,i+8,10),fill=(150,140,145,255)); d.line((i+3,13,i+5,19),fill=(220,214,220,255))
case("barbele",im)
im=Image.new("RGBA",(32,32)); p=im.load()
for y in range(32):
    for x in range(32):
        r=math.hypot(x-15.5,y-15.5)/15.5; p[x,y]=(255,255,255,int(255*max(0,1-r)**1.2))
case("halo",im)
im=Image.new("RGBA",(32,32),(255,255,255,0)); d=ImageDraw.Draw(im); d.ellipse((6,6,25,25),fill=(255,255,255,255)); case("rond",im)
im=bruit(235,10,1,11); d=ImageDraw.Draw(im)
for a,b in(((0,24),(20,0)),((12,31),(31,8)),((4,0),(31,28))): d.line((a,b),fill=(255,255,255,255)); d.line((a[0]+1,a[1],b[0]+1,b[1]),fill=(180,180,190,255))
case("glace",im)
im=bruit(200,20,2,12); d=ImageDraw.Draw(im); d.rectangle((6,5,25,31),fill=(16,10,14,255)); d.line((15,5,15,31),fill=(120,112,112,255)); d.line((6,17,25,17),fill=(120,112,112,255)); d.rectangle((6,5,25,31),outline=(120,112,112,255)); case("fenetre",im)
im=bruit(238,6,2,13); d=ImageDraw.Draw(im)
for x in range(1,32,4): d.line((x,0,x+rnd.randint(-1,1),31),fill=(196,196,200,255))
case("cheveux",im)
def visage2(yeux,pup,chev,sourc,froid=False):
    S=(252,220,204,255); im=Image.new("RGBA",(32,32),S); d=ImageDraw.Draw(im); d.rectangle((0,0,31,4),fill=chev)
    for x0,s in((5,1),(19,-1)):
        k=1 if s>0 else 0; h=14 if froid else 13
        d.rectangle((x0,h,x0+8,20),fill=(255,250,250,255)); d.rectangle((x0+2+k,h,x0+5+k,20),fill=yeux[0 if s>0 else 1]); d.rectangle((x0+3+k,15,x0+4+k,18),fill=pup)
        d.point((x0+3+k,14),fill=(255,255,255,255)); d.line((x0,h-1,x0+8,h-1),fill=(30,16,24,255)); d.line((x0+1,21,x0+7,21),fill=(214,164,150,255))
        d.line((x0+(0 if s>0 else 1),9,x0+(7 if s>0 else 8),9),fill=sourc)
    d.point((16,22),fill=(226,170,152,255)); d.line((13,26,18,26),fill=(150,74,74,255))
    if not froid: d.point((19,25),fill=(150,74,74,255))
    return im
case("v_elior",visage2(((244,206,40,255),(48,190,92,255)),(40,36,14,255),(132,146,136,255),(92,106,96,255)))
case("v_ghost",visage2(((250,196,30,255),)*2,(66,36,8,255),(224,226,236,255),(150,152,166,255),True))
im=bruit(205,14,2,31); d=ImageDraw.Draw(im); c_=(190,16,26,255); d.line((8,4,23,19),fill=c_,width=4); d.line((23,4,8,19),fill=c_,width=4); case("s_croix",im)
im=bruit(200,14,1,32); d=ImageDraw.Draw(im); d.rectangle((6,6,25,27),fill=(255,186,84,255)); d.rectangle((9,9,22,24),fill=(255,214,130,255)); d.line((15,6,15,27),fill=(110,70,50,255)); d.line((6,16,25,16),fill=(110,70,50,255)); d.rectangle((6,6,25,27),outline=(110,70,50,255)); case("f_lum",im)
im=bruit(190,14,1,33); d=ImageDraw.Draw(im); d.rectangle((3,0,28,31),fill=(120,92,84,255))
for x in range(3,29,6): d.line((x,0,x,31),fill=(66,44,44,255))
d.rectangle((3,6,28,8),fill=(70,66,72,255)); d.rectangle((3,23,28,25),fill=(70,66,72,255)); d.rectangle((23,14,25,17),fill=(230,190,90,255)); case("porte",im)
im=visage2(((120,150,176,255),)*2,(40,50,66,255),(150,40,52,255),(170,166,170,255),True); d=ImageDraw.Draw(im)
for a_ in((4,22,8,24),(23,24,27,22),(6,7,12,6),(19,6,25,7)): d.line(a_,fill=(222,176,160,255))
case("v_vera",im)
im=visage2(((168,206,232,255),)*2,(36,52,70,255),(38,34,44,255),(120,122,132,255),True); d=ImageDraw.Draw(im)
d.line((8,8,7,24),fill=(186,104,94,255)); d.line((9,9,8,23),fill=(222,160,146,255)); d.rectangle((0,22,31,31),fill=(134,134,144,255)); d.rectangle((9,21,22,22),fill=(134,134,144,255)); d.rectangle((0,18,2,24),fill=(134,134,144,255)); d.rectangle((29,18,31,24),fill=(134,134,144,255))
d.rectangle((11,24,20,27),fill=(236,204,188,255)); d.line((12,26,19,26),fill=(120,60,62,255))
case("v_moro",im)
im=visage2(((158,122,226,255),)*2,(52,30,92,255),(34,38,72,255),(60,62,104,255)); d=ImageDraw.Draw(im)      # silhouette du souvenir
for x0,s in((5,1),(19,-1)): d.line((x0-(1 if s>0 else 0),12,x0-(1 if s>0 else 0),13) if s>0 else (x0+9,12,x0+9,13),fill=(30,16,24,255))
for x in(4,26): d.rectangle((x,22,x+2,23),fill=(246,184,176,255))
d.line((14,26,18,26),fill=(190,70,84,255)); d.point((16,27),fill=(190,70,84,255)); case("v_n",im)
# fleuve gelé : glace solide, glace noire et fine
im=bruit(226,7,2,41); d=ImageDraw.Draw(im); r_=random.Random(41)
for _ in range(7): X,Y=r_.randint(0,26),r_.randint(4,30); l=r_.randint(4,12); d.line((X,Y,X+l,Y-l//2),fill=(250,252,255,255))
for _ in range(3): X,Y=r_.randint(2,28),r_.randint(2,28); d.line((X,Y,X+3,Y+1),fill=(190,196,212,255))
case("glace_f",im)
im=bruit(150,10,2,42); d=ImageDraw.Draw(im); r_=random.Random(43)
for a0 in range(5):
    a=a0*1.257+.3; X,Y=16.,15.
    for k in range(5): u=a+r_.uniform(-.5,.5); X2,Y2=X+4.4*math.cos(u),Y+4.4*math.sin(u); d.line((X,Y,X2,Y2),fill=(238,246,255,255)); X,Y=X2,Y2
    if a0%2: d.line((16+8*math.cos(a),15+8*math.sin(a),16+9*math.cos(a+.8),15+9*math.sin(a+.8)),fill=(214,228,250,255))
case("fissure",im)
atlas.save(R+"/gfx/atlas.png")
# ---------------------------------------------------------------- maillages
SK=(1,.87,.8); ROUGE=(.72,.09,.16); VIOLET=(.50,.20,.72); BORD=(.40,.05,.13); OR=(.90,.68,.25); NOIR=(.13,.10,.14)
class M:
    def __init__(s): s.t=[]            # triangles : [(p,uv)*3, normale, couleur]
    def tri(s,a,b,c,ua,ub,uc,col,n=None):
        a,b,c=map(np.array,(a,b,c))
        if n is None:
            n=np.cross(b-a,c-a); l=np.linalg.norm(n)
            if l<1e-9: return
            n=n/l
        s.t.append([(a,ua),(b,ub),(c,uc),n,col])
    def quad(s,a,b,c,d,tex="blanc",col=(1,1,1),r=(0,0,1,1)):   # a bas-g, b bas-d, c haut-d, d haut-g
        U=lambda u,v:uv(tex,u,v)
        x0,y0,x1,y1=r
        ua,ub,uc,ud=U(x0,y0),U(x1,y0),U(x1,y1),U(x0,y1)
        s.tri(a,b,c,ua,ub,uc,col); s.tri(a,c,d,ua,uc,ud,col)
    def add(s,o,m=None,teinte=None):
        for a,b,c,n,col in o.t:
            if teinte: col=tuple(col[i]*teinte[i] for i in range(3))
            if m is None: s.t.append([a,b,c,n,col])
            else:
                f=lambda p:(m[:3,:3]@p[0]+m[:3,3],p[1]); A,B,C=f(a),f(b),f(c)
                s.tri(A[0],B[0],C[0],a[1],b[1],c[1],col)
        return s
    def contour(s,e=.018,col=(.03,.01,.03)):
        acc={}
        for a,b,c,n,_ in s.t:
            for p,_u in(a,b,c):
                k=tuple(np.round(p,4)); L=acc.setdefault(k,[])
                if not any(np.dot(n,q)>.98 for q in L): L.append(n)
        def dep(p):
            v=sum(acc[tuple(np.round(p,4))]); l=np.linalg.norm(v); return p+(v/l*e if l>1e-6 else 0)
        u=uv("blanc",.5,.5)
        for a,b,c,n,_ in list(s.t): s.t.append([(dep(a[0]),u),(dep(c[0]),u),(dep(b[0]),u),np.array([0.,1,0]),col])
        return s
def uv(t,u,v):
    x,y=T[t]; return ((x+.6+u*30.8)/256, 1-(y+.6+(1-v)*30.8)/256)
def loft(anneaux,ch=.3,tex="blanc",col=(1,1,1),face=None,bas=True,haut=True,m=None):
    """anneaux : (y, demi-largeur, demi-profondeur, cx, cz[, couleur]) — section carrée aux coins coupés"""
    m=m or M(); P=[]
    for a in anneaux:
        y,w,d,cx,cz=a[:5]; k=min(w,d)*ch
        P.append([(cx-w+k,y,cz+d),(cx+w-k,y,cz+d),(cx+w,y,cz+d-k),(cx+w,y,cz-d+k),(cx+w-k,y,cz-d),(cx-w+k,y,cz-d),(cx-w,y,cz-d+k),(cx-w,y,cz+d-k)])
    for i in range(len(P)-1):
        c=anneaux[i][5] if len(anneaux[i])>5 else col
        v0=i/(len(P)-1); v1=(i+1)/(len(P)-1)
        for j in range(8):
            a,b=P[i][j],P[i][(j+1)%8]; c2,d2=P[i+1][(j+1)%8],P[i+1][j]
            if face and j in(7,0,1):
                H=anneaux[-1][0]-anneaux[0][0]; mw=max(q[1] for q in anneaux); U=lambda p:uv(face,.5+(p[0]-anneaux[0][3])/(2*mw)*.98,min(1,max(0,(p[1]-anneaux[0][0])/H)))
                m.tri(a,b,c2,U(a),U(b),U(c2),(1,1,1)); m.tri(a,c2,d2,U(a),U(c2),U(d2),(1,1,1)); continue
            large=j%2==0; m.quad(a,b,c2,d2,tex,c,(0,v0,1 if large else .3,v1))
    cb=anneaux[0][5] if len(anneaux[0])>5 else col; ct=anneaux[-1][5] if len(anneaux[-1])>5 else col; z=uv("blanc",.5,.5)
    if bas:
        for j in range(1,7): m.tri(P[0][0],P[0][j+1],P[0][j],z,z,z,cb)
    if haut:
        for j in range(1,7): m.tri(P[-1][0],P[-1][j],P[-1][j+1],z,z,z,ct)
    return m
def cone(n,r,y0,y1,tex,col,cx=0,cz=0,rot=0,r1=0,m=None,base=True):
    m=m or M(); p=[(cx+r*math.sin(rot+2*math.pi*i/n),y0,cz+r*math.cos(rot+2*math.pi*i/n)) for i in range(n)]
    q=[(cx+r1*math.sin(rot+2*math.pi*i/n),y1,cz+r1*math.cos(rot+2*math.pi*i/n)) for i in range(n)]
    for i in range(n):
        k=(i+1)%n
        if r1>0: m.quad(p[i],p[k],q[k],q[i],tex,col)
        else: m.tri(p[i],p[k],(cx,y1,cz),uv(tex,0,0),uv(tex,1,0),uv(tex,.5,1),col)
    if base:
        for i in range(1,n-1): m.tri(p[0],p[i+1],p[i],*[uv("blanc",.5,.5)]*3,col)
    return m
def pointe(m,base,dirv,larg,col,tex="cheveux"):
    b=np.array(base,float); d=np.array(dirv,float); u=np.cross(d,(0,1,0)); 
    if np.linalg.norm(u)<1e-3: u=np.array([1.,0,0])
    u=u/np.linalg.norm(u)*larg; v=np.cross(u,d); v=v/np.linalg.norm(v)*larg*.7; t=b+d
    P=[b+u,b+v,b-u,b-v]
    for i in range(4):
        A,B=P[i],P[(i+1)%4]; n=np.cross(B-A,t-A)
        if np.dot(n,(A+B)/2-b)<0: A,B=B,A
        m.tri(A,B,t,uv(tex,0,0),uv(tex,1,0),uv(tex,.5,1),col)
def boite(x0,y0,z0,x1,y1,z1,tex="blanc",col=(1,1,1),m=None,rep=0,texs=None):
    m=m or M(); tx=lambda k:(texs or {}).get(k,tex)
    def face(o,ux,vy,L,H,t):
        nx=max(1,round(L/rep)) if rep else 1; ny=max(1,round(H/rep)) if rep else 1
        o,ux,vy=map(np.array,(o,ux,vy))
        for i in range(nx):
            for j in range(ny):
                a=o+ux*(i/nx)+vy*(j/ny); m.quad(a,a+ux/nx,a+ux/nx+vy/ny,a+vy/ny,t,col)
    X,Y,Z=x1-x0,y1-y0,z1-z0
    face((x0,y0,z1),(X,0,0),(0,Y,0.),X,Y,tx("av")); face((x1,y0,z0),(-X,0,0),(0,Y,0.),X,Y,tx("ar"))
    face((x1,y0,z1),(0,0,-Z),(0,Y,0.),Z,Y,tx("d")); face((x0,y0,z0),(0,0,Z),(0,Y,0.),Z,Y,tx("g"))
    face((x0,y1,z1),(X,0,0),(0,0,-Z),X,Z,tx("h"))
    return m
def mat(x=0,y=0,z=0,ry=0,s=1,rx=0,rz=0):
    c,k=math.cos(ry),math.sin(ry); A=np.eye(4); A[:3,:3]=np.array([[c,0,k],[0,1,0],[-k,0,c]])
    c,k=math.cos(rx),math.sin(rx); A[:3,:3]=A[:3,:3]@np.array([[1,0,0],[0,c,-k],[0,k,c]])
    c,k=math.cos(rz),math.sin(rz); A[:3,:3]=A[:3,:3]@np.array([[c,-k,0],[k,c,0],[0,0,1]])*s
    A[:3,3]=(x,y,z); return A
MOD={}
ST=1.16
def perso(p,peau,haut_,manche,main,pant,botte,garde,tete,larg=1.,e=.018):
    MOD[p+"torse"]=haut_.contour(e); MOD[p+"tete"]=(M().add(tete,mat(s=ST))).contour(e)
    MOD[p+"bras"]=loft([(-.29,.062*larg,.068*larg,0,0),(0,.085*larg,.09*larg,0,0),(.05,.06*larg,.07*larg,0,0)],.5,"tissu",manche).contour(e)
    a=loft([(-.24,.072*larg,.078*larg,0,0,garde),(-.19,.075*larg,.08*larg,0,0,manche),(.02,.062*larg,.066*larg,0,0)],.5,"tissu",manche)
    loft([(-.37,.035,.045,0,.01),(-.31,.052,.058,0,.01),(-.23,.042,.05,0,0)],.5,"blanc",main,m=a); MOD[p+"avant"]=a.contour(e)
    MOD[p+"cuisse"]=loft([(-.45,.078*larg,.085*larg,0,0),(0,.105*larg,.115*larg,0,0),(.05,.08*larg,.09*larg,0,0)],.45,"tissu",pant).contour(e)
    a=loft([(-.40,.075*larg,.08*larg,0,0),(-.12,.088*larg,.092*larg,0,0),(.03,.075*larg,.082*larg,0,0,pant)],.45,"tissu",botte)
    loft([(-.47,.078*larg,.15*larg,0,.05),(-.40,.074*larg,.125*larg,0,.035),(-.34,.07*larg,.08*larg,0,0)],.4,"blanc",botte,m=a); MOD[p+"tibia"]=a.contour(e)
# --- Angel
t=loft([(-.04,.17,.115,0,0),(.14,.155,.105,0,0),(.38,.215,.13,0,0),(.52,.20,.11,0,0),(.58,.08,.07,0,0)],.45,"tissu",BORD)
boite(-.055,-.02,.10,.055,.50,.138,"tissu",NOIR,t)                              # chemise noire
for s in(-1,1): boite(min(s*.055,s*.082),-.03,.10,max(s*.055,s*.082),.52,.146,"blanc",OR,t)
loft([(-.035,.18,.122,0,0),(.025,.176,.12,0,0)],.45,"blanc",(.10,.07,.10),m=t); boite(-.035,-.035,.12,.035,.03,.155,"blanc",OR,t)
for s in(-1,1):                                                              # grand col + épaulettes
    loft([(.46,.075,.10,s*.225,0),(.55,.05,.075,s*.215,0)],.5,"blanc",OR,m=t)
    t.quad((s*.03,.50,-.10),(s*.17,.50,.05),(s*.20,.70,.03),(s*.05,.72,-.15),"tissu",ROUGE); t.quad((s*.17,.50,.05),(s*.03,.50,-.10),(s*.05,.72,-.15),(s*.20,.70,.03),"tissu",BORD)
h=loft([(0,.115,.105,0,.0),(.06,.165,.15,0,.01),(.24,.19,.175,0,0),(.40,.185,.17,0,0)],.5,"blanc",SK,face="visage")
loft([(-.06,.055,.055,0,-.01),(.03,.055,.055,0,-.01)],.5,"blanc",SK,m=h,bas=False,haut=False)
loft([(.08,.186,.10,0,-.09),(.17,.208,.135,0,-.062),(.27,.216,.165,0,-.036),(.36,.218,.20,0,-.012),(.44,.18,.17,0,-.01),(.49,.09,.09,0,-.01)],.55,"cheveux",ROUGE,m=h)
r2=random.Random(5)
for i in range(30):
    a=r2.uniform(0,2*math.pi); el=r2.uniform(.02,.98); y=.30+.17*el; rr=.20*(1-.45*el)
    if math.cos(a)>.35 and y<.40: continue
    b=(rr*math.sin(a),y,rr*.9*math.cos(a)-.01); d=(math.sin(a)*.10,.03+.09*el,math.cos(a)*.09-.03)
    pointe(h,b,d,.055,VIOLET if math.sin(a)>.25 and r2.random()<.8 else ROUGE)
for i in range(6):                                                           # mèches de la frange
    x=-.15+i*.06; pointe(h,(x,.42,.155),(r2.uniform(-.03,.03),-.115-(i%2)*.035,.04),.04,VIOLET if i>=4 else ROUGE)
for q_ in(-1,1):
    for z_,l_ in((.09,.20),(.03,.17),(-.05,.15)): pointe(h,(q_*.195,.31,z_),(q_*.012,-l_,.015),.05,VIOLET if q_>0 and z_>0 else ROUGE)
for i in range(7): x=-.16+i*.053; pointe(h,(x,.17,-.16),(x*.2,-.13,-.02),.045,VIOLET if i>=5 else (.66,.09,.16))
perso("a_",SK,t,BORD,SK,(.17,.14,.20),(.09,.07,.09),OR,h)
c=M()                                                                        # pans du manteau (pivot à la taille)
def pan(m,x0,x1,y,z,l0,l1,col,bord):
    for dz,fl in((0,0),(-.02,1)):
        A=(x0,y,z+dz);B=(x1,y,z+dz);C=(x1*1.35,y-l0,z+dz-.10);D=(x0*1.35,y-l1,z+dz-.10); H=.07
        q=[D,C,B,A] if not fl else [C,D,A,B]
        m.quad(*q,"tissu",col)
    A=(x0*1.35,y-l1,z+.004-.10);B=(x1*1.35,y-l0,z+.004-.10); m.quad((A[0],A[1]-.0,A[2]),(B[0],B[1],B[2]),(B[0]*.985,B[1]+H,B[2]+.012),(A[0]*.985,A[1]+H,A[2]+.012),"blanc",bord)
c1=M(); loft([(-.70,.25,.02,0,-.10),(-.62,.245,.022,0,-.085),(0,.172,.045,0,.0)],.2,"tissu",BORD,m=c1); 
loft([(-.71,.253,.024,0,-.101),(-.655,.250,.026,0,-.092)],.2,"blanc",OR,m=c1); boite(-.012,-.66,-.13,.012,-.05,-.045,"blanc",(.25,.02,.08),c1); MOD["a_pan"]=c1.contour(.014)
c2=M(); loft([(-.64,.075,.10,.03,0),(0,.05,.10,0,0)],.2,"tissu",BORD,m=c2); loft([(-.65,.078,.103,.031,0),(-.60,.076,.103,.028,0)],.2,"blanc",OR,m=c2); MOD["a_cote"]=c2.contour(.014)
s=M(); loft([(-.10,.022,.022,0,0),(.05,.022,.022,0,0)],.4,"tissu",(.2,.05,.1),m=s); loft([(.05,.10,.028,0,0),(.085,.08,.026,0,0)],.3,"blanc",OR,m=s)
loft([(.085,.036,.012,0,0),(.75,.03,.010,0,0),(.92,.002,.002,0,0)],.6,"blanc",(.84,.78,.90),m=s); boite(-.006,.09,-.0135,.006,.72,.0135,"blanc",(.85,.10,.20),s); e=M(); e.add(s,mat(rx=math.pi/2)); e.contour(.012); MOD["epee"]=e
p=M(); boite(-.022,-.30,-.03,.022,.0,.035,"metal",(.35,.32,.38),p); boite(-.02,-.06,-.11,.02,.02,-.03,"bois",(.35,.12,.14),p); boite(-.024,-.31,-.012,.024,-.27,.03,"blanc",OR,p); p.quad((-.022,-.3,.035),(-.022,-.3,-.03),(.022,-.3,-.03),(.022,-.3,.035),"blanc",(.05,.05,.05)); MOD["pistolet"]=p.contour(.01)
# --- Elior (fiche DS : cheveux gris-vert assez longs, yeux jaunes, boucles d'oreilles, pierre verte) et ses deux tenues
def tete_base(face,cb,cd,graine,n,longue):
    h=loft([(0,.115,.105,0,.0),(.06,.165,.15,0,.01),(.24,.19,.175,0,0),(.40,.185,.17,0,0)],.5,"blanc",SK,face=face); r=random.Random(graine)
    loft([(-.06,.055,.055,0,-.01),(.03,.055,.055,0,-.01)],.5,"blanc",SK,m=h,bas=False,haut=False)
    loft([(.08,.186,.10,0,-.09),(.17,.208,.135,0,-.062),(.27,.216,.165,0,-.036),(.36,.218,.20,0,-.012),(.44,.18,.17,0,-.01),(.49,.09,.09,0,-.01)],.55,"cheveux",cb,m=h)
    for i in range(n):
        a=r.uniform(0,2*math.pi); el=r.uniform(.3,.98); y=.30+.17*el; rr=.20*(1-.45*el)
        if math.cos(a)>.35 and y<.42: continue
        k=.35 if longue else 1; pointe(h,(rr*math.sin(a),y,rr*.9*math.cos(a)-.01),(math.sin(a)*.09*k+.02,(.02+.07*el)*k,math.cos(a)*.08*k-.04),.05,cd if r.random()<.35 else cb)
    for i in range(6): x=-.15+i*.06; pointe(h,(x,.42,.155),(r.uniform(-.05,.05),-.13-(i%2)*.04,.04),.042,cd if i in(1,4) else cb)
    return h
GV,GV2=(.56,.62,.57),(.44,.62,.48)
def tete_elior(calot):
    h=tete_base("v_elior",GV,GV2,12,16,True)
    loft([(-.10,.17,.030,0,-.150),(-.02,.195,.05,0,-.140),(.20,.205,.09,0,-.10)],.5,"cheveux",GV,m=h)          # longueur dans le dos
    for i in range(7): x=-.165+i*.055; pointe(h,(x,-.07,-.150),(x*.12,-.15-.05*((i*3)%4)/3,-.012),.045,GV2 if i in(1,4) else GV)
    for i in range(5): x=-.14+i*.07; pointe(h,(x,.16,-.175),(x*.1,-.20,-.022),.045,GV2 if i==2 else (.50,.56,.52))
    for s in(-1,1):
        loft([(-.17,.020,.045,s*.198,.05),(.05,.030,.065,s*.206,.05),(.32,.034,.075,s*.196,.05)],.4,"cheveux",GV2 if s>0 else GV,m=h)
        pointe(h,(s*.198,-.16,.05),(0,-.09,0),.035,GV); boite(s*.205-.010,.055,.118,s*.205+.010,.105,.135,"blanc",(.85,.87,.92),h)   # boucles
    if calot:
        loft([(.415,.145,.135,.03,0),(.53,.15,.14,.03,0)],.6,"tissu",(.07,.27,.38),m=h); loft([(.42,.151,.141,.03,0),(.45,.151,.141,.03,0)],.6,"blanc",(.13,.56,.40),m=h); boite(.01,.455,.13,.05,.51,.148,"blanc",OR,h)
    return h
def pierre(t,z):
    boite(-.075,.50,z-.012,.075,.512,z+.004,"blanc",(.80,.82,.86),t); boite(-.022,.43,z-.01,.022,.495,z+.018,"glace",(.15,.86,.42),t)
VS=(.15,.15,.18)
t=loft([(-.06,.17,.115,0,0),(.14,.16,.108,0,0),(.38,.212,.13,0,0),(.52,.195,.11,0,0),(.58,.08,.07,0,0)],.45,"tissu",VS)
boite(-.07,-.03,.10,.07,.52,.136,"tissu",(.46,.46,.48),t); boite(-.035,-.02,.12,.035,.44,.142,"tissu",(.30,.31,.33),t)      # vêtements superposés
for s in(-1,1): boite(min(s*.07,s*.115),.28,.10,max(s*.07,s*.115),.54,.146,"tissu",(.23,.23,.27),t)
loft([(.50,.115,.10,0,-.01),(.60,.12,.11,0,-.015)],.5,"tissu",(.23,.23,.27),m=t,haut=False); pierre(t,.148)
perso("e_",SK,t,VS,SK,(.27,.27,.30),(.08,.07,.08),(.23,.23,.27),tete_elior(False))
c=M(); loft([(-.17,.205,.150,0,0),(0,.178,.125,0,0)],.45,"tissu",VS,bas=False,m=c); MOD["e_pan"]=c.contour(.016)
BL,VE=(.08,.33,.47),(.12,.52,.38)
t=loft([(-.06,.172,.118,0,0),(.12,.158,.108,0,0),(.38,.214,.132,0,0),(.52,.198,.112,0,0),(.58,.09,.08,0,0)],.45,"tissu",BL)
boite(-.10,.02,.10,.10,.50,.140,"tissu",VE,t)
for s in(-1,1):
    for k in range(4): boite(s*.075-.014,.08+k*.115,.13,s*.075+.014,.112+k*.115,.152,"blanc",OR,t)
    loft([(.49,.075,.10,s*.225,0),(.545,.05,.075,s*.215,0)],.5,"blanc",OR,m=t)
loft([(-.05,.180,.124,0,0),(.0,.176,.121,0,0)],.45,"blanc",OR,m=t); loft([(.54,.095,.09,0,-.005),(.615,.09,.085,0,-.005)],.5,"tissu",VE,m=t); pierre(t,.150)
perso("h_",SK,t,BL,(.92,.92,.95),(.10,.16,.24),(.07,.07,.09),OR,tete_elior(True))
c=M(); loft([(-.13,.205,.148,0,0),(0,.18,.128,0,0)],.45,"tissu",BL,bas=False,m=c); loft([(-.135,.208,.151,0,0),(-.10,.204,.148,0,0)],.45,"blanc",VE,bas=False,m=c); MOD["h_pan"]=c.contour(.016)
# --- Ghost (présentation : militaire, cheveux blancs, yeux jaunes, tireur, potions)
BN,BR=(.70,.71,.76),(.27,.19,.14)
t=loft([(-.08,.195,.14,0,0),(.12,.175,.128,0,0),(.38,.222,.148,0,0),(.52,.20,.12,0,0),(.58,.08,.07,0,0)],.45,"tissu",BN)
loft([(.0,.186,.138,0,0),(.055,.184,.136,0,0)],.45,"blanc",BR,m=t); boite(-.03,-.005,.12,.03,.06,.155,"blanc",(.82,.62,.2),t)
for s in(-1,1): boite(s*.12-.022,.05,.10,s*.12+.022,.54,.158,"blanc",BR,t); boite(s*.12-.022,.05,-.158,s*.12+.022,.54,-.10,"blanc",BR,t)
for k,cl in enumerate(((.92,.16,.18),(1,.55,.14),(.18,.82,.36))):                                                   # potions : rouge, orange, vert
    x=-.055+k*.055; boite(x-.019,.24,.135,x+.019,.33,.172,"glace",cl,t); boite(x-.009,.33,.145,x+.009,.355,.163,"bois",(.6,.42,.28),t)
boite(-.085,.225,.13,.085,.262,.178,"blanc",BR,t); boite(-.15,.10,-.26,.15,.44,-.13,"tissu",(.36,.34,.32),t)
loft([(.47,.17,.15,0,-.03),(.56,.185,.165,0,-.05),(.62,.14,.12,0,-.06)],.55,"tissu",(.60,.61,.67),m=t,haut=False)                # capuche baissée
loft([(.51,.115,.108,0,.01),(.61,.118,.112,0,.01)],.5,"tissu",(.52,.07,.12),m=t)                                         # écharpe
h=tete_base("v_ghost",(.86,.87,.92),(.72,.74,.83),21,34,False)
for q_ in(-1,1):
    for z_,l_ in((.09,.15),(.0,.12)): pointe(h,(q_*.195,.31,z_),(q_*.012,-l_,.015),.05,(.80,.82,.88))
for i in range(7): x=-.16+i*.053; pointe(h,(x,.17,-.16),(x*.2,-.11,-.02),.045,(.80,.82,.88))
perso("g_",SK,t,BN,(.16,.14,.15),(.52,.53,.58),(.15,.12,.12),(.40,.40,.45),h,1.03)
c=M(); loft([(-.20,.225,.172,0,0),(0,.196,.142,0,0)],.45,"tissu",BN,bas=False,m=c); MOD["g_pan"]=c.contour(.016)
f=M(); boite(-.022,-.05,-.30,.022,.03,.16,"bois",(.36,.22,.16),f); boite(-.024,-.11,-.46,.024,.025,-.26,"bois",(.32,.19,.14),f); boite(-.013,.0,.14,.013,.026,.86,"metal",(.30,.29,.34),f); boite(-.02,.05,-.12,.02,.09,.16,"metal",(.22,.21,.25),f); boite(-.016,.054,.155,.016,.086,.165,"blanc",(1,.7,.2),f); boite(-.008,.02,-.05,.008,.055,.10,"metal",(.3,.3,.34),f)
for z_ in(-.38,.05,.45): boite(-.026,-.06 if z_<.3 else -.005,z_,.026,.032,z_+.05,"tissu",(.80,.80,.85),f)
MOD["fusil_g"]=f.contour(.012)
# --- Vera, vieille habitante du village (PROPOSITION)
t=loft([(-.06,.21,.17,0,0),(.14,.19,.15,0,0),(.38,.20,.14,0,0),(.52,.17,.11,0,0),(.58,.08,.07,0,0)],.5,"tissu",(.34,.24,.30))
for s in(-1,1): boite(min(s*.02,s*.13),.06,.10,max(s*.02,s*.13),.50,.165,"tissu",(.52,.44,.42),t)
loft([(.40,.225,.165,0,-.01),(.56,.15,.12,0,-.01)],.5,"tissu",(.60,.16,.20),m=t)
h=loft([(0,.115,.105,0,.0),(.06,.165,.15,0,.01),(.24,.19,.175,0,0),(.40,.185,.17,0,0)],.5,"blanc",SK,face="v_vera")
loft([(-.04,.16,.12,0,-.05),(.10,.205,.15,0,-.035),(.30,.222,.195,0,-.012),(.43,.18,.165,0,-.02),(.47,.09,.09,0,-.03)],.55,"tissu",(.62,.14,.18),m=h); pointe(h,(0,.02,-.17),(0,-.16,-.06),.10,(.62,.14,.18),"tissu")
for i in range(4): pointe(h,(-.09+i*.06,.41,.15),(.01,-.07,.03),.035,(.80,.80,.84))
perso("v_",SK,t,(.34,.24,.30),SK,(.2,.16,.2),(.12,.09,.10),(.52,.44,.42),h,1.02)
c=M(); loft([(-.80,.30,.25,0,0),(-.70,.29,.24,0,0),(0,.20,.16,0,0)],.5,"tissu",(.28,.22,.32),bas=False,m=c); loft([(-.805,.303,.253,0,0),(-.72,.295,.246,0,0)],.5,"blanc",(.62,.14,.18),bas=False,m=c); MOD["v_pan"]=c.contour(.016)
def cloche(R_,col,m=None):
    m=m or M(); P_=[(0,1.0),(.10,.94),(.35,.66),(.75,.52),(1.0,.30)]
    for (y0,r0),(y1,r1) in zip(P_,P_[1:]): cone(10,r0*R_,-R_*1.3*(1-y0),-R_*1.3*(1-y1),"metal",col,r1=r1*R_,m=m,base=False)
    cone(10,.30*R_,0,.10*R_,"metal",col,r1=.10*R_,m=m,base=False); cone(10,.93*R_,-R_*1.28,-R_*1.27,"blanc",(.10,.06,.05),r1=.9*R_,m=m); cone(6,.16*R_,-R_*1.48,-R_*1.22,"blanc",(.2,.16,.16),r1=.12*R_,m=m); return m
MOD["cloche"]=cloche(.42,(.86,.62,.26)).contour(.018); MOD["bourdon"]=cloche(1.05,(.70,.50,.24)).contour(.03)
g=M(); boite(-.03,-.03,-.45,.03,.03,1.0,"bois",(.36,.18,.13),g); q=M(); q.add(cloche(.34,(.62,.44,.24)),mat(0,.0,1.25,0,1,rx=-math.pi/2)); g.add(q); MOD["masse"]=g.contour(.016)
m=M(); cone(4,.11,0,.24,"glace",(1,.35,.45),r1=.15,m=m,base=False); cone(4,.15,.24,.50,"glace",(1,.5,.62),m=m); q=M(); cone(4,.11,0,.16,"glace",(.8,.2,.32),m=q); m.add(q,mat(rx=math.pi)); MOD["eclat"]=m.contour(.014,(.3,0,.1))
g=M(); boite(-.035,-.035,-.45,.035,.035,.75,"bois",(.30,.17,.14),g); boite(-.30,-.03,-.40,.30,.03,-.33,"metal",(.40,.36,.42),g); boite(-.12,-.12,.70,.12,.12,.92,"metal",(.46,.40,.46),g)      # tarière à glace du Foreur
q=M()
for i in range(7): cone(8,.25-.022*i,.92+i*.13,.99+i*.13,"metal",(.72,.76,.86) if i%2 else (.44,.46,.56),rot=i*.6,r1=.13-.01*i,m=q)
cone(6,.09,1.80,2.15,"glace",(.86,.92,1),m=q); g.add(q,mat(rx=math.pi/2)); MOD["tariere"]=g.contour(.016)
g=M(); boite(-.05,.34,-.05,.05,2.2,.05,"metal",(.34,.30,.36),g)                                             # verrou suspendu : la cible de Ghost
for k in range(5): boite(-.09,.45+k*.34,-.03,.09,.60+k*.34,.03,"metal",(.52,.48,.56),g)
loft([(-.42,.20,.20,0,0),(-.30,.34,.34,0,0),(.22,.34,.34,0,0),(.36,.16,.16,0,0)],.35,"metal",(.30,.24,.30),m=g); loft([(-.24,.355,.355,0,0),(.14,.355,.355,0,0)],.35,"blanc",(1,.20,.18),m=g); MOD["verrou"]=g.contour(.02)
g=M(); q=M(); cone(5,.02,0,.24,"blanc",(.50,.72,.66),m=q); g.add(q)                                         # fleur de givre : l'ingrédient des potions
for i in range(6): pointe(g,(0,.20,0),(.16*math.sin(i*1.047),.10,.16*math.cos(i*1.047)),.035,(.80,.93,1) if i%2 else (.62,.82,1),"glace")
pointe(g,(0,.20,0),(0,.20,0),.04,(1,.92,.62),"glace"); MOD["givre"]=g.contour(.010,(.10,.16,.34))
# --- habitant de Tikhaïa : bonnet, écharpe, manteau (PROPOSITION)
HB=(.36,.30,.22); t=loft([(-.06,.20,.14,0,0),(.14,.18,.13,0,0),(.38,.215,.14,0,0),(.52,.18,.115,0,0),(.58,.08,.07,0,0)],.5,"tissu",HB)
boite(-.014,-.02,.12,.014,.42,.155,"blanc",(.16,.12,.12),t); loft([(.43,.205,.16,0,.0),(.60,.15,.13,0,.0)],.5,"tissu",(.24,.44,.52),m=t); boite(-.15,.12,.12,-.05,.50,.175,"tissu",(.24,.44,.52),t)
h=loft([(0,.115,.105,0,.0),(.06,.165,.15,0,.01),(.24,.19,.175,0,0),(.40,.185,.17,0,0)],.5,"blanc",SK,face="v_vera")
loft([(.02,.17,.10,0,-.085),(.30,.205,.15,0,-.045)],.5,"tissu",(.30,.22,.20),m=h); loft([(.29,.215,.20,0,0),(.37,.225,.21,0,0)],.5,"tissu",(.62,.56,.50),m=h); loft([(.37,.21,.20,0,0),(.50,.17,.16,0,-.01),(.56,.06,.06,0,-.01)],.5,"tissu",(.40,.26,.20),m=h)
perso("p_",SK,t,HB,(.20,.15,.15),(.18,.15,.17),(.12,.09,.10),(.52,.44,.42),h,1.04)
c=M(); loft([(-.52,.27,.21,0,0),(0,.19,.145,0,0)],.5,"tissu",HB,bas=False,m=c); loft([(-.525,.273,.213,0,0),(-.46,.266,.208,0,0)],.5,"blanc",(.52,.44,.42),bas=False,m=c); MOD["p_pan"]=c.contour(.016)
g=M(); boite(-.30,-.28,-.30,.30,.28,.24,"metal",(.34,.30,.36),g); boite(-.36,-.34,.22,.36,.34,.32,"metal",(.46,.40,.46),g); boite(-.28,-.26,.31,.28,.26,.36,"blanc",(1,.96,.74),g); boite(-.05,-.62,-.05,.05,-.28,.05,"metal",(.30,.26,.32),g); MOD["projo"]=g.contour(.02)   # projecteur : la cible de Ghost
g=M()                                                                                                       # grille d'une cellule
for i in range(6): boite(-.62+i*.236,0,-.04,-.56+i*.236,2.0,.04,"metal",(.44,.40,.48),g)
for y in(.25,1.0,1.75): boite(-.66,y,-.05,.66,y+.09,.05,"metal",(.38,.34,.42),g)
boite(.30,.86,.04,.62,1.24,.16,"metal",(.86,.62,.26),g); MOD["grille"]=g.contour(.014)
def roue(R_,l):                              # axe le long de x
    c_=M(); cone(8,R_,-l/2,l/2,"blanc",(.10,.08,.10),r1=R_,m=c_); q=M(); q.add(c_,mat(0,0,0,0,1,rz=math.pi/2))
    for sg in(-1,1): boite(sg*(l/2+.01)-.02,-R_*.5,-R_*.5,sg*(l/2+.01)+.02,R_*.5,R_*.5,"metal",(.34,.30,.33),q)
    return q
# --- le Blindé (PROPOSITION) : une autochenille avec une lame à l'avant ; l'avant est vers +z
VB=(.30,.31,.27); g=M(); boite(-1.15,.55,-2.5,1.15,1.35,2.0,"metal",VB,g,1.1); boite(-1.05,1.35,-2.4,1.05,1.95,.9,"metal",(.34,.35,.30),g,1.1)
g.quad((-1.05,1.35,1.95),(1.05,1.35,1.95),(1.05,1.95,.9),(-1.05,1.95,.9),"metal",(.38,.39,.33)); g.quad((-.75,1.52,1.68),(.75,1.52,1.68),(.75,1.72,1.33),(-.75,1.72,1.33),"blanc",(.06,.05,.07))
for sg in(-1,1):
    boite(sg*1.33-.24,.10,-2.35,sg*1.33+.24,.86,.75,"metal",(.17,.15,.17),g,.5)
    for i in range(4): g.add(roue(.30,.10),mat(sg*1.60,.42,-1.95+i*.78))
    g.add(roue(.46,.34),mat(sg*1.25,.46,1.55)); boite(sg*.82-.14,.95,2.0,sg*.82+.14,1.2,2.08,"blanc",(1,.93,.66),g); boite(sg*1.33-.30,.86,-2.45,sg*1.33+.30,.95,.95,"metal",(.40,.41,.35),g,1)
    boite(sg*.45-.06,1.95,-2.2,sg*.45+.06,2.5,-2.06,"metal",(.24,.20,.22),g)
g.quad((-1.7,.12,2.75),(1.7,.12,2.75),(1.7,1.02,2.45),(-1.7,1.02,2.45),"metal",(.52,.46,.48)); g.quad((1.7,.12,2.70),(-1.7,.12,2.70),(-1.7,1.02,2.40),(1.7,1.02,2.40),"metal",(.30,.26,.29))
for sg in(-1,1): boite(sg*.9-.07,.5,1.9,sg*.9+.07,.66,2.6,"metal",(.26,.22,.25),g)
boite(-.80,.72,-2.56,.80,1.28,-2.5,"blanc",(1,.36,.12),g); [boite(-.86,.76+i*.14,-2.60,.86,.80+i*.14,-2.54,"metal",(.20,.17,.19),g) for i in range(4)]       # le moteur, à l'arrière
boite(-1.17,1.05,-2.0,1.17,1.18,1.0,"blanc",(.62,.12,.16),g); boite(-1.0,1.95,-1.9,1.0,2.02,-.9,"neige",(.80,.77,.88),g); MOD["blinde"]=g.contour(.03)
g=M(); loft([(0,.62,.62,0,0),(.42,.52,.52,0,0),(.50,.34,.34,0,0)],.5,"metal",(.40,.41,.35),m=g); boite(-.07,.16,.4,.07,.30,1.55,"metal",(.20,.18,.21),g); boite(-.11,.12,1.45,.11,.34,1.70,"metal",(.30,.27,.30),g); MOD["tourelle"]=g.contour(.022)
# --- le tramway : il barre la rue tant que le courant est coupé
TR=(.60,.15,.17); g=M(); boite(-4.2,.42,-1.15,4.2,1.35,1.15,"metal",TR,g,1.4); boite(-4.22,1.0,-1.17,4.22,1.12,1.17,"blanc",(.90,.78,.56),g)
for i in range(7): X=-4.2+i*1.2; f_="f_lum" if i in(1,4,5) else "fenetre"; boite(X,1.35,-1.15,X+1.2,2.5,1.15,"metal",(.52,.13,.16),g,0,{"av":f_,"ar":f_,"d":"fenetre","g":"fenetre"})
boite(-4.3,2.5,-1.22,4.3,2.72,1.22,"metal",(.40,.12,.15),g,2); boite(-4.2,2.72,-1.1,4.2,2.90,1.1,"neige",(.80,.77,.88),g,2)
for X in(-2.7,2.7): boite(X-.9,.14,-1.0,X+.9,.44,1.0,"metal",(.16,.13,.15),g); [g.add(roue(.34,.12),mat(X+a*.55,.34,b*.98,math.pi/2)) for a in(-1,1) for b in(-1,1)]
boite(-.05,2.9,-.05,.05,4.1,.05,"metal",(.30,.26,.30),g); boite(-.05,4.05,-.6,.05,4.13,.6,"metal",(.30,.26,.30),g)
for X in(-1.1,0,1.1): boite(X-.20,2.72,-1.30,X+.20,3.12,-1.12,"metal",(.20,.17,.20),g)            # trois lampes témoins
MOD["tram"]=g.contour(.024)
g=M(); boite(-.42,0,-.24,.42,1.55,.24,"metal",(.34,.40,.42),g,.8); boite(-.46,1.55,-.28,.46,1.62,.28,"neige",(.80,.77,.88),g); boite(-.32,.25,.24,.32,1.40,.27,"metal",(.46,.52,.54),g); m_=M(); m_.quad((-.16,1.0,.275),(.16,1.0,.275),(0,1.32,.275),(0,1.32,.275),"blanc",(1,.80,.20)); g.add(m_); MOD["armoire"]=g.contour(.016)
g=M(); boite(-.05,-.05,0,.05,.05,.34,"metal",(.30,.26,.30),g); boite(-.09,-.09,.30,.09,.09,.46,"blanc",(.95,.20,.18),g); MOD["manette"]=g.contour(.010)
# --- l'usine (PROPOSITION) : presse, cuve de métal en fusion, et le Colosse
FO=(1,.46,.12); g=M(); boite(-1.38,0,-1.0,1.38,.85,1.0,"metal",(.46,.40,.42),g,1); boite(-1.40,.0,-1.02,1.40,.16,1.02,"metal",(.24,.20,.22),g,1); boite(-.24,.85,-.24,.24,5.2,.24,"metal",(.62,.56,.58),g,.8)
for i in range(5): X=-1.12+i*.56; g.quad((X-.14,.26,-1.02),(X-.26,.62,-1.02),(X+.02,.62,-1.02),(X+.14,.26,-1.02),"blanc",(.95,.72,.16))
MOD["presse"]=g.contour(.024)
g=M(); loft([(0,.70,.70,0,0),(.35,.95,.95,0,0),(1.35,1.10,1.10,0,0),(1.5,1.18,1.18,0,0)],.5,"metal",(.34,.27,.28),m=g); loft([(1.50,1.02,1.02,0,0),(1.53,1.0,1.0,0,0)],.5,"blanc",FO,m=g)
for sg in(-1,1): boite(sg*1.14-.09,.9,-.12,sg*1.14+.09,3.4,.12,"metal",(.26,.21,.23),g,.6)
boite(-1.25,3.3,-.14,1.25,3.52,.14,"metal",(.30,.25,.27),g,1); boite(-.06,3.5,-.06,.06,5.0,.06,"metal",(.40,.35,.38),g,.5); MOD["cuve"]=g.contour(.024)
KF,KG=(.36,.31,.34),(.52,.44,.42); g=M(); loft([(-.04,.20,.15,0,0),(.12,.27,.19,0,0),(.44,.31,.21,0,0),(.58,.20,.15,0,0)],.45,"metal",KF,m=g); boite(-.15,.10,.17,.15,.36,.215,"blanc",FO,g)
for i in range(4): boite(-.15+i*.09,.09,.21,-.12+i*.09,.37,.235,"metal",(.18,.15,.17),g)
for sg in(-1,1): boite(sg*.30-.10,.44,-.13,sg*.30+.10,.62,.13,"metal",KG,g,.5); boite(sg*.12-.04,.4,-.27,sg*.12+.04,.92,-.19,"metal",(.24,.20,.22),g,.5)
boite(-.27,.02,-.16,.27,.07,.20,"blanc",(.62,.12,.16),g); MOD["k_torse"]=g.contour(.013)
g=M(); loft([(-.02,.10,.09,0,.02),(.03,.145,.13,0,.03),(.15,.13,.12,0,.03),(.20,.07,.07,0,.03)],.45,"metal",KG,m=g); boite(-.09,.06,.145,.09,.10,.172,"blanc",(1,.78,.26),g); MOD["k_tete"]=g.contour(.011)
g=M(); boite(-.075,-.30,-.075,.075,.07,.075,"metal",KF,g,.4); MOD["k_bras"]=g.contour(.011)
g=M(); loft([(-.52,.13,.13,0,.01),(-.44,.155,.155,0,.01),(-.24,.145,.145,0,.01),(-.20,.09,.09,0,0),(.03,.075,.075,0,0)],.5,"metal",KG,m=g); boite(-.15,-.36,-.145,.15,-.31,.165,"blanc",(.62,.12,.16),g); MOD["k_avant"]=g.contour(.012)
g=M(); boite(-.09,-.46,-.09,.09,.05,.09,"metal",KF,g,.4); MOD["k_cuisse"]=g.contour(.011)
g=M(); loft([(-.47,.15,.20,0,.04),(-.38,.145,.18,0,.03),(-.33,.10,.11,0,0),(-.04,.115,.12,0,0),(.05,.08,.08,0,0)],.5,"metal",KG,m=g); MOD["k_tibia"]=g.contour(.012)
g=M(); boite(-.19,-.17,-.14,.19,.03,.15,"metal",(.26,.22,.25),g,.5); MOD["k_pan"]=g.contour(.011)
# --- commandant Morozov : celui qui a menti à Angel
GR=(.17,.15,.20)
t=loft([(-.06,.185,.125,0,0),(.12,.170,.115,0,0),(.38,.232,.140,0,0),(.52,.21,.118,0,0),(.58,.09,.08,0,0)],.42,"tissu",GR)
boite(-.012,.02,.11,.012,.52,.150,"blanc",(.62,.09,.14),t)
for s in(-1,1):
    for k in range(4): boite(s*.085-.015,.10+k*.105,.11,s*.085+.015,.130+k*.105,.156,"blanc",OR,t)
    loft([(.48,.085,.115,s*.235,0),(.56,.06,.085,s*.225,0)],.4,"blanc",OR,m=t); boite(min(s*.02,s*.12),.44,.10,max(s*.02,s*.12),.56,.152,"tissu",(.62,.09,.14),t)
loft([(-.035,.190,.130,0,0),(.03,.186,.127,0,0)],.42,"blanc",(.10,.08,.09),m=t); boite(-.04,-.035,.12,.04,.03,.150,"blanc",OR,t); loft([(.52,.115,.105,0,-.01),(.62,.115,.105,0,-.01)],.5,"tissu",GR,m=t,haut=False)
h=loft([(0,.120,.110,0,.0),(.06,.168,.152,0,.01),(.24,.19,.175,0,0),(.40,.185,.17,0,0)],.42,"blanc",SK,face="v_moro")
loft([(-.06,.055,.055,0,-.01),(.03,.055,.055,0,-.01)],.5,"blanc",SK,m=h,bas=False,haut=False)
loft([(.10,.180,.09,0,-.095),(.24,.205,.13,0,-.062),(.36,.208,.17,0,-.03)],.5,"cheveux",(.52,.53,.58),m=h)
loft([(.315,.205,.195,0,0),(.375,.21,.20,0,0)],.5,"blanc",(.62,.09,.14),m=h); loft([(.375,.215,.205,0,0),(.46,.285,.265,0,0),(.50,.25,.23,0,-.01),(.52,.10,.09,0,-.01)],.55,"tissu",GR,m=h)
boite(-.15,.300,.15,.15,.322,.30,"blanc",(.06,.05,.07),h); boite(-.035,.385,.20,.035,.455,.262,"blanc",OR,h)
perso("m_",SK,t,GR,(.07,.06,.08),(.12,.11,.14),(.06,.05,.07),(.62,.09,.14),h,1.05)
c=M(); loft([(-.74,.275,.215,0,-.02),(-.66,.27,.21,0,-.015),(0,.19,.135,0,0)],.42,"tissu",GR,bas=False,m=c); loft([(-.745,.278,.218,0,-.02),(-.69,.274,.214,0,-.018)],.42,"blanc",(.62,.09,.14),bas=False,m=c); MOD["m_pan"]=c.contour(.016)
# --- la personne du souvenir oublié (PROPOSITION)
NU,NU2,IV=(.17,.19,.38),(.92,.72,.34),(.93,.89,.84)
t=loft([(-.06,.150,.105,0,0),(.12,.128,.092,0,0),(.30,.165,.128,0,.012),(.40,.178,.125,0,.006),(.52,.165,.10,0,0),(.58,.07,.065,0,0)],.5,"tissu",IV)
loft([(.09,.137,.10,0,0),(.15,.134,.098,0,0)],.5,"blanc",OR,m=t); loft([(.49,.172,.108,0,0),(.535,.155,.098,0,0)],.5,"blanc",OR,m=t); boite(-.02,.085,.09,.02,.155,.112,"glace",(.62,.48,.90),t)
for s in(-1,1): boite(min(s*.035,s*.060),.17,.095,max(s*.035,s*.060),.50,.150,"blanc",OR,t)
h=tete_base("v_n",NU,(.26,.29,.54),44,12,True)
loft([(-.62,.10,.030,0,-.175),(-.40,.185,.045,0,-.170),(-.05,.205,.055,0,-.150),(.20,.208,.09,0,-.10)],.5,"cheveux",NU,m=h)      # très longs
for i in range(7): x=-.15+i*.05; pointe(h,(x,-.52,-.175),(x*.1,-.20-.05*((i*3)%4)/3,-.01),.045,NU2 if i in(1,5) else NU)
for s in(-1,1):
    loft([(-.34,.018,.036,s*.186,.075),(-.10,.028,.055,s*.204,.06),(.32,.034,.075,s*.196,.05)],.4,"cheveux",NU2 if s>0 else NU,m=h); pointe(h,(s*.186,-.33,.075),(0,-.12,0),.03,NU2 if s>0 else NU)
    loft([(.40,.030,.032,s*.125,.05),(.50,.026,.028,s*.165,.03),(.58,.018,.020,s*.175,-.02),(.63,.004,.004,s*.160,-.06)],.5,"blanc",OR,m=h)          # petites cornes dorées
perso("n_",SK,t,IV,(.95,.78,.46),IV,(.80,.62,.30),OR,h,.80)
c=M(); loft([(-.80,.30,.27,0,-.02),(-.70,.28,.25,0,-.015),(-.35,.215,.18,0,0),(0,.150,.112,0,0)],.5,"tissu",IV,bas=False,m=c); loft([(-.805,.304,.274,0,-.02),(-.72,.288,.257,0,-.016)],.5,"blanc",OR,bas=False,m=c); MOD["n_pan"]=c.contour(.014)
# --- soldats (masque, long manteau, chapka)
def soldat(px,man,pant,oeil,larg,col2,lourd=False):
    t=loft([(-.10,.20*larg,.15*larg,0,0),(.12,.175*larg,.135*larg,0,0),(.38,.225*larg,.155*larg,0,0),(.52,.20*larg,.12*larg,0,0),(.58,.08,.07,0,0)],.45,"tissu",man)
    loft([(.03,.186*larg,.146*larg,0,0),(.09,.186*larg,.146*larg,0,0)],.45,"blanc",(.22,.13,.08),m=t); boite(-.035,.025,.10*larg,.035,.095,.16*larg,"blanc",(.62,.55,.40),t)
    boite(-.012,.10,.10,.012,.52,.158*larg,"blanc",tuple(x*.6 for x in man),t)
    boite(-.13,.12,-.27,.13,.46,-.10*larg,"tissu",(.30,.24,.18),t)
    loft([(.50,.12,.11,0,0),(.60,.11,.10,0,0)],.5,"tissu",col2,m=t)
    if lourd:
        boite(-.20,.10,.10,.20,.48,.225,"metal",(.38,.34,.38),t)
        for s in(-1,1): loft([(.38,.13,.15,s*.33,0),(.56,.08,.10,s*.30,0)],.5,"metal",(.42,.36,.40),m=t)
    h=loft([(0,.115,.105,0,0),(.06,.16,.15,0,.01),(.24,.18,.17,0,0),(.38,.175,.16,0,0)],.5,"blanc",(.2,.19,.21),face=oeil)
    loft([(.02,.05,.05,0,.17),(.10,.055,.06,0,.17)],.5,"metal",(.30,.28,.32),m=h)
    if lourd:
        loft([(.27,.235,.225,0,0),(.33,.225,.215,0,0),(.44,.17,.16,0,0),(.49,.07,.07,0,0)],.55,"metal",(.40,.34,.38),m=h); boite(-.03,.32,.2,.03,.40,.232,"blanc",ROUGE,h)
    else:
        loft([(.26,.21,.20,0,-.005),(.36,.22,.21,0,-.005),(.44,.18,.17,0,-.005)],.5,"tissu",(.30,.27,.27),m=h); boite(-.10,.28,.18,.10,.40,.215,"tissu",(.22,.19,.20),h); boite(-.032,.31,.2,.032,.375,.228,"blanc",ROUGE,h)
        for s in(-1,1): loft([(.05,.035,.075,s*.195,-.01),(.30,.04,.09,s*.195,-.01)],.4,"tissu",(.24,.21,.22),m=h)
    perso(px,SK,t,man,(.16,.13,.14),pant,(.08,.07,.08),tuple(x*.6 for x in man),h,larg)
    c=M(); loft([(-.52,.255*larg,.19*larg,0,0),(-.45,.25*larg,.185*larg,0,0),(0,.19*larg,.145*larg,0,0)],.45,"tissu",man,bas=False,m=c); MOD[px+"pan"]=c.contour(.016)
soldat("s_",(.40,.39,.34),(.24,.23,.22),"masque",1.,ROUGE)
soldat("f_",(.33,.33,.40),(.20,.20,.25),"masque",1.,(.55,.10,.14))
soldat("b_",(.30,.10,.13),(.15,.12,.14),"masque2",1.2,(.12,.09,.11),True)
f=M(); boite(-.02,-.05,-.28,.02,.03,.12,"bois",(.42,.24,.15),f); boite(-.022,-.10,-.42,.022,.02,-.24,"bois",(.36,.2,.13),f); boite(-.014,.0,.1,.014,.03,.62,"metal",(.35,.33,.37),f); boite(-.006,-.02,.6,.006,.02,.86,"blanc",(.85,.82,.88),f); MOD["fusil"]=f.contour(.012)
k=M(); boite(-.02,-.012,-.10,.02,.012,.03,"tissu",(.2,.12,.1),k); boite(-.05,-.015,.03,.05,.015,.05,"metal",(.5,.48,.5),k); loft([(0,.03,.01,0,0),(.42,.028,.01,0,0),(.55,.002,.002,0,0)],.5,"blanc",(.80,.78,.84),m=(q:=M())); k.add(q,mat(z=.05,rx=math.pi/2)); MOD["sabre"]=k.contour(.012)
g=M(); boite(-.03,-.03,-.45,.03,.03,1.0,"bois",(.36,.18,.13),g); boite(-.17,-.24,.9,.17,.24,1.22,"metal",(.44,.36,.40),g); boite(-.175,-.06,.89,.175,.06,1.23,"blanc",ROUGE,g); MOD["marteau"]=g.contour(.016)
# --- objets animés
def cristal(cols,n,seed,ec=.35,h0=.5):
    m=M(); r=random.Random(seed)
    for i in range(n):
        a=2*math.pi*i/n+r.uniform(-.3,.3); hh=h0*r.uniform(.6,1.25); q=M(); cone(5,.10*r.uniform(.8,1.3),0,hh*.7,"glace",r.choice(cols),r1=.12*r.uniform(.7,1.1),m=q); cone(5,.12,hh*.7,hh,"glace",r.choice(cols),m=q)
        m.add(q,mat(ec*math.sin(a),-.05,ec*math.cos(a),a,1,rx=.35))
    return m
MOD["cristaux"]=cristal([(1,.35,.45),(.75,.35,1),(1,.55,.8)],9,3,.42,.95).contour(.014,(.25,0,.12))
m=M(); cone(6,.28,.0,.75,"glace",(1,.25,.35),r1=.42,m=m,base=False); cone(6,.42,.75,1.6,"glace",(1,.40,.55),m=m); q=M(); cone(6,.28,0,.45,"glace",(.8,.15,.3),m=q); m.add(q,mat(rx=math.pi)); q_=M(); boite(-.55,0,-.32,.55,.42,.32,"metal",(.30,.32,.27),q_,.6); boite(-.57,.42,-.34,.57,.52,.34,"metal",(.36,.38,.32),q_,.6); boite(-.12,.16,.32,.12,.36,.35,"blanc",ROUGE,q_)
for s in(-1,1): boite(s*.36-.04,-.01,-.345,s*.36+.04,.53,.345,"blanc",(.14,.12,.12),q_)
boite(-.24,.52,-.16,.20,.545,.14,"blanc",(.86,.80,.66),q_); boite(-.20,.545,-.10,.24,.56,.18,"blanc",(.95,.92,.84),q_); MOD["coffre"]=q_.contour(.016)
MOD["memoire"]=m.contour(.02,(.3,0,.1))
for k,n in enumerate(("cercle","triangle","carre")):
    m=M(); loft([(0,.36,.36,0,0),(.12,.30,.30,0,0),(.75,.24,.24,0,0),(.85,.34,.34,0,0)],.25,"brique",(.62,.56,.60),m=m); cone(8,.22,.85,1.12,"metal",(.40,.33,.36),r1=.42,m=m,base=False)
    cone(8,.38,1.04,1.07,"blanc",(.10,.05,.06),r1=.36,m=m)
    for a in range(4): q=M(); q.quad((-.22,.18,.315),(.22,.18,.315),(.21,.66,.275),(-.21,.66,.275),"s_"+n,(1,1,1)); m.add(q,mat(ry=a*math.pi/2))
    MOD["brasero%d"%k]=m.contour(.02)
m=M()
for i in range(5): a=i*1.256; cone(4,.13,0,.42+.12*(i%2),"blanc",(1,.35+.1*(i%3),.08),.13*math.sin(a),.13*math.cos(a),a,m=m)
cone(5,.13,.05,.75,"blanc",(1,.82,.35),m=m); MOD["flamme"]=m
m=M(); boite(-2.4,0,-.12,0,3.3,.12,"bois",(.44,.27,.24),m,1.1)
for y in(.4,1.6,2.8): boite(-2.4,y,-.17,0,y+.22,.17,"metal",(.35,.28,.32),m,1.2)
boite(-.5,1.25,-.2,-.3,1.45,.2,"blanc",ROUGE,m); MOD["battant"]=m.contour(.02)
m=M(); r=random.Random(8)
for i in range(26):
    x=-2.3+4.6*(i%9)/8+r.uniform(-.15,.15); y=[0,1.0,2.2][i//9]; q=M(); hh=r.uniform(.9,1.6); cone(5,r.uniform(.28,.42),0,hh,"glace",r.choice([(.75,.86,1),(.62,.74,.98),(.86,.93,1)]),m=q); m.add(q,mat(x,y,-.25+r.uniform(-.1,.1),r.uniform(0,6),1,rx=r.uniform(-.55,-.1),rz=r.uniform(-.3,.3)))
MOD["gel"]=m.contour(.016,(.12,.16,.3))
m=M(); n=14
for i in range(n):
    a0=-1.15+2.3*i/n; a1=-1.15+2.3*(i+1)/n; w0=.55*math.sin(math.pi*i/n); w1=.55*math.sin(math.pi*(i+1)/n); P=lambda a,rr:(rr*math.sin(a),0,rr*math.cos(a))
    for fl in(0,1):
        q=[P(a0,1.75),P(a1,1.75),P(a1,1.75-w1),P(a0,1.75-w0)]
        if fl: q=q[::-1]
        if i==0 or i==n-1: pass
        z=uv("blanc",.5,.5); m.tri(q[0],q[1],q[2],z,z,z,(1,1,1)); m.tri(q[0],q[2],q[3],z,z,z,(1,1,1))
MOD["arc"]=m
g_=(1+5**.5)/2; V=[np.array(v,float)/math.hypot(1,g_) for v in((-1,g_,0),(1,g_,0),(-1,-g_,0),(1,-g_,0),(0,-1,g_),(0,1,g_),(0,-1,-g_),(0,1,-g_),(g_,0,-1),(g_,0,1),(-g_,0,-1),(-g_,0,1))]
m=M()                                                       # barrière géométrique d'Elior
for a,b,c in((0,11,5),(0,5,1),(0,1,7),(0,7,10),(0,10,11),(1,5,9),(5,11,4),(11,10,2),(10,7,6),(7,1,8),(3,9,4),(3,4,2),(3,2,6),(3,6,8),(3,8,9),(4,9,5),(2,4,11),(6,2,10),(8,6,7),(9,8,1)):
    A,B,C=V[a],V[b],V[c]; n_=lambda v:v/np.linalg.norm(v); D_,E_,F_=n_(A+B),n_(B+C),n_(C+A)
    for t_ in((A,D_,F_),(D_,B,E_),(F_,E_,C),(D_,E_,F_)):
        g0=sum(t_)/3; q=[g0+(v-g0)*.90 for v in t_]; m.tri(*q,uv("glace",0,0),uv("glace",1,0),uv("glace",.5,1),(1,1,1))
MOD["bouclier"]=m
m=M(); m.quad((-.5,0,.5),(.5,0,.5),(.5,0,-.5),(-.5,0,-.5),"halo",(1,1,1)); MOD["ombre"]=m
m=M(); cone(8,.13,-.02,.02,"blanc",(1,.78,.25),r1=.13,m=m); q=M(); q.add(m,mat(rx=math.pi/2)); cone(8,.13,-.021,.0,"blanc",(1,.86,.45),m=(z:=M())); MOD["piece"]=q.contour(.02)
# ciel : dégradé cramoisi, lune, silhouette de ville au loin (+z)
m=M(); N=16
def cc(h):
    pts=[(-.2,(.17,.045,.075)),(.02,(.30,.055,.085)),(.14,(.16,.03,.065)),(.4,(.05,.018,.045)),(1,(.015,.01,.03))]
    for (a,c0),(b,c1) in zip(pts,pts[1:]):
        if h<=b: k=(h-a)/(b-a); return tuple(c0[i]+(c1[i]-c0[i])*k for i in range(3))
    return pts[-1][1]
hs=[-.2,.02,.08,.14,.27,.4,1]; z=uv("blanc",.5,.5); sky=[]
for i in range(N):
    for h0,h1 in zip(hs,hs[1:]):
        P=lambda i,h:(40*math.cos(h*1.4)*math.sin(2*math.pi*i/N),40*math.sin(h*1.4),40*math.cos(h*1.4)*math.cos(2*math.pi*i/N))
        a,b,c,d=P(i,h0),P(i+1,h0),P(i+1,h1),P(i,h1)
        for tr,hh in(((a,c,b),(h0,h1,h0)),((a,d,c),(h0,h1,h1))): sky.append((tr,[cc(x) for x in hh]))
MOD["ciel"]=("ciel",sky)
m=M(); m.quad((11.5,13,36),(4.5,13,36),(4.5,20,36),(11.5,20,36),"rond",(.86,.16,.15)); r=random.Random(4)
x=-30
while x<30:
    w=r.uniform(1.5,4); hh=r.uniform(1.5,6)*(1-.35*abs(x)/30); m.quad((x+w,-3,38),(x,-3,38),(x,hh,38),(x+w,hh*r.uniform(.6,1),38),"blanc",(.095,.022,.045))
    if r.random()<.4: m.quad((x+w*.6,hh*.5,37.9),(x+w*.45,hh*.5,37.9),(x+w*.45,hh*.5+.35,37.9),(x+w*.6,hh*.5+.35,37.9),"blanc",(.9,.35,.12))
    x+=w*r.uniform(.8,1.3)
MOD["ville"]=m
# ---------------------------------------------------------------- monde
W,L=64,160
ZO=0                      # zone en cours de construction : 0 forêt et front, 1 village
def cx(z):
    if ZO==1: return 32+5*math.sin(z/25)
    if ZO==3: return 32+3*math.sin(z/24)
    if ZO==4: return 32+3*math.sin(z/23)
    if ZO==6: return 32.
    if ZO==5: return 32+4*math.sin(z/22)*min(1,max(0,(96-z)/16))
    return 32+9*math.sin(z/20)*(1 if z<92 else max(0,1-(z-92)/14))
def larg(z):
    P=[(0,5),(8,9),(10,11),(48,11),(52,10),(55,13),(108,13),(110,14),(150,14),(154,11),(160,8)] if ZO==6 else [(0,3),(8,6),(18,9),(60,9),(70,7.5),(76,8),(84,13),(108,13),(111,9),(118,15),(148,15),(155,7),(160,4)] if ZO==5 else [(0,3),(9,6),(20,7),(28,15),(58,15),(65,10),(71,13),(97,13),(104,9),(112,15),(147,15),(153,9),(160,4)] if ZO==4 else [(0,3),(10,7),(24,8),(33,14),(38,19),(98,19),(104,11),(114,8),(119,7),(126,13),(145,13),(152,6),(160,3)] if ZO==3 else [(0,3),(8,6),(30,7),(44,14),(72,14),(80,7),(92,15),(124,15),(133,7),(144,5),(150,5),(160,3)] if ZO==1 else [(0,2),(6,7),(16,9),(24,5),(42,5),(50,11),(68,12),(76,4.5),(84,5),(91,12),(106,12),(112,5),(116,6),(124,14),(148,14),(154,6),(160,2)]
    for (a,u),(b,v) in zip(P,P[1:]):
        if z<=b: k=(z-a)/(b-a); k=k*k*(3-2*k); return u+(v-u)*k
    return 2
rng=np.random.RandomState(7); nz=rng.rand(90,40)
def no(x,z):
    x/=4.5; z/=4.5; i,j=int(z)%88,int(x)%38; a,b=z%1,x%1; a=a*a*(3-2*a); b=b*b*(3-2*b)
    return (nz[i,j]*(1-b)+nz[i,j+1]*b)*(1-a)+(nz[i+1,j]*(1-b)+nz[i+1,j+1]*b)*a
def dist(x,z): return abs(x-cx(z))-larg(z)
def mince(x,z):                       # glace noire : elle ne porte pas. Un chemin de glace blanche serpente au milieu
    if ZO!=3 or dist(x,z)>1: return False
    for z0,sg in((42,1),(80,-1)):
        if z0<=z<z0+16:
            if abs(x-cx(z)-sg*7*math.sin((z-z0)/5.1))<2.5: return False
            return all((x-a)**2+(z-b)**2>c*c for a,b,c in ILOTS)
    return False
ILOTS=((20,50,2.4),(44.5,47,2.4),(42,54,2.2),(21,86,2.4),(43.5,92,2.4),(38,83,2.0))
def glace(z): return ZO==3 and (36<=z<100 or 124<=z<146)
def haut(x,z):
    if ZO==3:
        k=min(1,max(0,(dist(x,z)+.3)/6)); k=k*k*(3-2*k); b=.55*no(x,z)+1.25; f=0
        for a0,a1,b0,b1 in((30,36,100,106),(120,124,146,150)): f=max(f,min(1,max(0,(z-a0)/(a1-a0)),max(0,(b1-z)/(b1-b0))))
        f=f*f*(3-2*f); return b*(1-f)+.25*f+(3.4-1.6*f)*k+(.9+1.4*f)*k*no(x*1.7+9,z*1.7+5)
    if ZO==6: return .15
    if ZO==5: return .30*no(x,z)+.5*min(1,max(0,dist(x,z)/5))
    k=min(1,max(0,(dist(x,z)+.5)/7)); return .55*no(x,z)+3.6*k*k*(3-2*k)+.9*k*no(x+9,z+5)
def debut():
  global GH,G,ZZ,XX,ombres,stat,feux
  GH=np.array([[haut(i*2,j*2) for i in range(W//2+1)] for j in range(L//2+1)])
  G=np.zeros((L*2,W*2),np.uint8)     # 1 = bloque la marche, 2 = bloque aussi tirs et caméra
  ZZ,XX=np.mgrid[0:L*2,0:W*2]; 
  for j in range(L*2):
      for i in range(W*2):
          if dist(i/2+.25,j/2+.25)>1.0: G[j,i]=1
  ombres=[]
  stat=[[M() for _ in range(W//16)] for _ in range(L//16)]; feux=[]
def sol(x,z):
    x=min(max(x,0),W-.01)/2; z=min(max(z,0),L-.01)/2; i,j=int(x),int(z); a,b=x-i,z-j
    return (GH[j,i]*(1-a)+GH[j,i+1]*a)*(1-b)+(GH[j+1,i]*(1-a)+GH[j+1,i+1]*a)*b
def bloque(x,z,r,v=3): G[(XX/2+.25-x)**2+(ZZ/2+.25-z)**2<r*r]|=v
def bloq_b(x,z,hw,hd,ry,v=3):
    dx,dz=XX/2+.25-x,ZZ/2+.25-z; c,k=math.cos(ry),math.sin(ry); u=dx*c-dz*k; w=dx*k+dz*c; G[(abs(u)<hw)&(abs(w)<hd)]|=v
debut()
def pose(m,x,z,ry=0,s=1,dy=0,teinte=None,rx=0,rz=0,ab=None):
    y=(sol(x,z) if ab is None else ab)+dy; stat[min(L//16-1,int(z)//16)][min(W//16-1,int(x)//16)].add(m,mat(x,y,z,ry,s,rx,rz),teinte)
def pin(seed):
    r=random.Random(seed); m=M(); loft([(-.4,.17,.17,0,0),(1.4,.12,.12,0,0)],.5,"ecorce",(.20,.13,.15),m=m,bas=False,haut=False)
    y=1.1; R0=r.uniform(1.25,1.55)
    for i in range(4):
        rr=R0*(1-.23*i); h=1.55-.12*i; rot=r.uniform(0,1); cone(7,rr,y,y+h,"sapin",(.115,.10,.15),0,0,rot,m=m,base=False); 
        cone(7,rr*.60,y+h*.40+.05,y+h+.04,"neige",(.60,.56,.68),0,0,rot,m=m,base=False)          # neige
        cone(7,rr,y,y+.01,"blanc",(.04,.03,.05),0,0,rot,r1=.05,m=m,base=False); y+=h*.60
    return m
PINS=[pin(i) for i in range(3)]
def mort(seed):
    r=random.Random(seed); m=M(); loft([(-.3,.20,.20,0,0),(.4,.13,.13,0,0),(2.2,.09,.09,.06,.03),(3.6,.03,.03,.12,0)],.5,"ecorce",(.17,.11,.13),m=m,bas=False)
    for i in range(6):
        q=M(); l=r.uniform(.7,1.4); loft([(0,.045,.045,0,0),(l,.008,.008,0,0)],.5,"ecorce",(.17,.11,.13),m=q); m.add(q,mat(.05,r.uniform(1.2,3),.02,r.uniform(0,6.28),1,rx=r.uniform(.7,1.2)))
    return m
MORTS=[mort(i) for i in range(2)]
def rocher(seed):
    r=random.Random(seed); m=loft([(-.3,.7,.6,0,0),(.25,.62,.52,.05,0),(.6,.3,.28,.1,.05)],.6,"brique",(.36,.31,.36),haut=False); loft([(.42,.50,.44,.07,.02),(.66,.30,.27,.1,.05),(.70,.1,.1,.1,.05)],.6,"neige",(.72,.68,.80),m=m); return m
ROCS=[rocher(1)]
def caisse():
    m=boite(-.45,0,-.45,.45,.9,.45,"bois",(.52,.34,.27)); 
    for s in(-1,1): boite(s*.45-.05,-.01,-.47,s*.45+.05,.92,.47,"metal",(.36,.28,.30),m)
    loft([(.9,.44,.44,0,0),(1.0,.34,.34,0,0)],.5,"neige",(.80,.77,.88),m=m); return m
def sacs():
    m=M()
    for y in range(3):
        for i in range(5-(y%2)): loft([(y*.27,.26,.20,-1.1+i*.55+(y%2)*.27,0),(y*.27+.14,.30,.23,-1.1+i*.55+(y%2)*.27,0),(y*.27+.27,.24,.17,-1.1+i*.55+(y%2)*.27,0)],.5,"tissu",(.42,.36,.34),m=m)
    loft([(.80,1.1,.16,0,0),(.9,.9,.09,0,0)],.5,"neige",(.8,.77,.88),m=m); return m
def barbele():
    m=M()
    for s in(-1,1): q=boite(-.05,0,-.05,.05,1.2,.05,"bois",(.28,.18,.18)); m.add(q,mat(s*1.1,0,0,0,1,rz=s*.12))
    for y in(.15,.6):
        a=(-1.1,y,0),(1.1,y,0),(1.1,y+.5,0),(-1.1,y+.5,0)
        for i in range(3):
            x0,x1=-1.1+i*.733,-1.1+(i+1)*.733; m.quad((x0,y,0),(x1,y,0),(x1,y+.5,0),(x0,y+.5,0),"barbele",(.9,.8,.82)); m.quad((x1,y,0),(x0,y,0),(x0,y+.5,0),(x1,y+.5,0),"barbele",(.9,.8,.82))
    return m
def camion():
    c=(.30,.29,.27); m=boite(-.95,.55,-2.2,.95,.75,2.2,"metal",(.25,.2,.22),None,1); boite(-.9,.75,.7,.9,1.95,1.5,"metal",c,m,1); boite(-.75,.75,1.5,.75,1.35,2.35,"metal",c,m,1); boite(-.8,1.35,1.44,.8,1.85,1.515,"blanc",(.07,.05,.08),m)
    for x in(-.95,.85): boite(x,.75,-2.2,x+.1,1.25,.6,"bois",(.40,.27,.22),m,1)
    q=M()
    for i in range(6):
        a0,a1=math.pi*i/6,math.pi*(i+1)/6; m.quad((.95*math.cos(a0),1.25+.95*math.sin(a0),.55),(.95*math.cos(a0),1.25+.95*math.sin(a0),-2.1),(.95*math.cos(a1),1.25+.95*math.sin(a1),-2.1),(.95*math.cos(a1),1.25+.95*math.sin(a1),.55),"tissu",(.36,.34,.30) if i not in(2,3) else (.74,.71,.82))
    for x in(-.95,.95):
        for zz in(-1.4,1.55): q=M(); cone(8,.45,-.14,.14,"blanc",(.09,.07,.09),r1=.45,m=q); 
        for zz in(-1.4,1.55): 
            q=M(); cone(8,.45,-.14,.14,"blanc",(.09,.07,.09),r1=.45,m=q); 
            for i in range(1,7): q.tri(*[(.45*math.sin(2*math.pi*j/8),.14,.45*math.cos(2*math.pi*j/8)) for j in(0,i,i+1)],*[uv("blanc",.5,.5)]*3,(.22,.18,.2))
            m.add(q,mat(x,.45,zz,0,1,rz=-math.pi/2 if x>0 else math.pi/2))
    boite(-.72,1.35,1.52,.72,1.42,2.3,"neige",(.8,.77,.88),m); boite(-.92,1.95,.68,.92,2.05,1.52,"neige",(.8,.77,.88),m); return m
def tente():
    m=M(); c=(.36,.35,.31); A,B=(-1.5,0),(0,1.9)
    for z0,z1 in((-1.8,0),(0,1.8)):
        m.quad((1.5,0,z1),(1.5,0,z0),(0,1.9,z0),(0,1.9,z1),"tissu",c); m.quad((-1.5,0,z0),(-1.5,0,z1),(0,1.9,z1),(0,1.9,z0),"tissu",c)
        m.quad((.85,.9,z1),(.85,.9,z0),(0,2.0,z0),(0,2.0,z1),"neige",(.78,.74,.86)); m.quad((-.85,.9,z0),(-.85,.9,z1),(0,2.0,z1),(0,2.0,z0),"neige",(.78,.74,.86))
    z=uv("tissu",0,0),uv("tissu",1,0),uv("tissu",.5,1); m.tri((-1.5,0,1.8),(1.5,0,1.8),(0,1.9,1.8),*z,c); m.tri((1.5,0,-1.8),(-1.5,0,-1.8),(0,1.9,-1.8),*z,c); m.tri((-.45,0,1.82),(.45,0,1.82),(0,1.4,1.82),*z,(.06,.04,.06)); m.tri((.45,0,-1.82),(-.45,0,-1.82),(0,1.4,-1.82),*z,(.06,.04,.06)); return m
def tour():
    m=M(); b=(.30,.20,.20)
    for x in(-1,1):
        for zz in(-1,1): q=boite(-.09,-.3,-.09,.09,4.2,.09,"bois",b); m.add(q,mat(x*1.15,0,zz*1.15,0,1,rx=-zz*.06,rz=x*.06))
    boite(-1.2,4,-1.2,1.2,4.15,1.2,"bois",b,m,1.2); m.quad((-1.2,4,-1.2),(1.2,4,-1.2),(1.2,4,1.2),(-1.2,4,1.2),"bois",(.14,.09,.1))
    for x0,z0,x1,z1 in((-1.2,-1.2,1.2,-1.1),(-1.2,1.1,1.2,1.2),(-1.2,-1.2,-1.1,1.2),(1.1,-1.2,1.2,1.2)): boite(x0,4.15,z0,x1,4.9,z1,"bois",b,m,1.2)
    for x in(-1.1,1.1):
        for zz in(-1.1,1.1): boite(x-.05,4.9,zz-.05,x+.05,5.9,zz+.05,"bois",b,m)
    cone(4,1.95,5.9,6.8,"neige",(.72,.68,.80),rot=math.pi/4,m=m); 
    for i in range(9): boite(-.25,.3+i*.42,1.25,.25,.36+i*.42,1.31,"bois",b,m)
    boite(-.15,5.0,1.1,.15,5.3,1.35,"blanc",(1,.25,.2),m); return m
def mur(l,hs,seed,fen=True,col=(.44,.27,.29)):
    r=random.Random(seed); m=M(); n=round(l/1.2); w=l/n
    for i in range(n):
        h=max(.5,hs[i%len(hs)]+r.uniform(-.35,.35)); x0=-l/2+i*w; k=max(1,round(h/1.2))
        for j in range(k):
            f="fenetre" if fen and i%2==1 and j%2==1 and h-j*1.2>1 else "brique"; boite(x0,-.4 if j==0 else j*h/k,-.18,x0+w,(j+1)*h/k,.18,"brique",col,m,0,{"av":f,"ar":f})
        boite(x0+.03,h,-.2,x0+w-.03,h+.10,.2,"neige",(.76,.72,.84),m)
    return m
def gravats():
    m=M(); r=random.Random(3)
    for i in range(9): q=boite(-.25,-.15,-.15,.25,.15,.15,"brique",(.42,.27,.29)); m.add(q,mat(r.uniform(-.9,.9),r.uniform(0,.3),r.uniform(-.7,.7),r.uniform(0,6),r.uniform(.7,1.4),r.uniform(-.5,.5),r.uniform(-.5,.5)))
    return m
def lampadaire(al):
    m=loft([(-.3,.09,.09,0,0),(3.4,.05,.05,0,0)],.5,"metal",(.22,.18,.2)); boite(-.04,3.3,0,.04,3.4,.8,"metal",(.22,.18,.2),m); boite(-.12,3.12,.55,.12,3.32,.95,"blanc",(1,.42,.28) if al else (.2,.17,.2),m); return m
def foret(graine):
  pts=[]; r=random.Random(graine)
  for _ in range(9000):
      x,z=r.uniform(1,W-1),r.uniform(1,L-1); d=dist(x,z)
      if ZO==0 and z>116 and r.random()<.75: continue
      if d<1.6 or d>12: continue
      mi=2.1 if d<5 else 3.0
      if any((x-a)**2+(z-b)**2<mi*mi for a,b in pts): continue
      pts.append((x,z)); 
      if r.random()<.17: pose(r.choice(MORTS),x,z,r.uniform(0,6),r.uniform(.9,1.3))
      else: pose(r.choice(PINS),x,z,r.uniform(0,6),r.uniform(.85,1.35))
      ombres.append((x,z,1.7)); bloque(x,z,.55)
  print("arbres",len(pts))
foret(11)
for x,z in((26,10),(40,36),(31,31),(25,47),(38,80),(27,96),(44,101),(20,126)):
    if dist(x,z)<0: pose(ROCS[0],x,z,x*z,1.1); bloque(x,z,.75,1); ombres.append((x,z,1.1))
def P(f,x,z,ry=0,hw=.5,hd=.5,v=3,s=1,o=1.2,**k): pose(f,x,z,ry,s,**k); bloq_b(x,z,hw,hd,ry,v); ombres.append((x,z,o))
c=lambda z,dx:cx(z)+dx
P(camion(),c(15,5.3),15,.5,1.1,2.4,o=2.6,rz=.10,dy=-.12)
P(caisse(),c(19,5.4),19.4,.3,v=1); P(caisse(),c(12,-6),12,1,v=1)
P(barbele(),c(27,3.6),27,.4,1.1,.2,1); P(barbele(),c(38,-3.6),38,-.4,1.1,.2,1)
P(tour(),c(47,8.5),47,.2,1.3,1.3,o=2.2)
P(tente(),c(57,-8),56,.6,1.5,1.8,o=2.6); P(tente(),c(63,-8.2),63.5,1.4,1.5,1.8,o=2.6); P(camion(),c(64,8.6),64,2.7,1.1,2.4,o=2.6)
P(sacs(),c(51,-2.5),51.5,.1,1.4,.3,1); P(sacs(),c(51,3.2),52,-.2,1.4,.3,1); P(sacs(),c(68,4),68.5,.3,1.4,.3,1)
for x,z in((4.5,57),(5.4,57.4),(-4.6,66)): P(caisse(),c(z,x),z,x,v=1)
P(lampadaire(1),c(56,5.8),55.5,-1.5,.15,.15); P(lampadaire(1),c(105,-7.2),104.5,3.14,.15,.15)
feux.append((c(59,0),59.5))
m=M()
for i in range(7): a=i*.9; boite(-.14,0,-.1,.14,.2,.1,"brique",(.4,.33,.36),(q:=M())); m.add(q,mat(.5*math.sin(a),0,.5*math.cos(a),a))
for i in range(4): q=boite(-.07,0,-.45,.07,.13,.45,"ecorce",(.28,.16,.14)); m.add(q,mat(0,.08,0,i*.8,1,rx=.12))
P(m,c(59,0),59.5,0,.55,.55,1,o=.3)
# mur de l'indice, face au joueur (-z)
xi,zi=c(71.5,-5.6),70.5; ri=math.pi+.35
m=mur(3.6,[2.6,3,2.4],9,False)
for i,n in enumerate(("cercle","triangle","carre")): m.quad((-1.55+i*1.05,1.0,.185),(-.55+i*1.05,1.0,.185),(-.55+i*1.05,2.0,.185),(-1.55+i*1.05,2.0,.185),"i_"+n,(1,1,1))
P(m,xi,zi,ri,1.8,.3)
# entrée de la ville : porte z=112
zp=112.
for s in(-1,1):
    boite(-.55,-.5,-.55,.55,4.4,.55,"brique",(.44,.28,.30),(q:=M()),1.1); loft([(4.4,.7,.7,0,0),(4.75,.5,.5,0,0)],.4,"neige",(.76,.72,.84),m=q); P(q,32+s*2.95,zp,0,.6,.6,o=1.2)
    for i in range(3): P(mur(4.8,[3.6,3.3,3.9,2.6],20+i+s),32+s*(5.9+i*4.8),zp,0,2.4,.4,ab=.3)
bl=G[int(zp*2)-1:int(zp*2)+1,59:69]; bl[:]=0
# ruines
for x,z,ry,l,hs,sd in((19.5,121,1.45,7,[4.5,3,5.2],1),(18.5,131,1.6,8,[5,6,3.4],2),(19,143,1.5,8,[3,4.6,5.5],3),(45,122,-1.5,8,[5.5,4,3],4),(46,133,-1.6,8,[4,6,5],5),(45,144,-1.5,8,[5,3,4.4],6),(27,151.5,2.9,7,[5,4,6],7),(38,151.5,-2.9,7,[4,6,3.6],8),(14,126,1.5,9,[8,9,7],9),(50,128,-1.5,9,[8,7,9.5],10),(13,139,1.6,9,[9,6,8],11),(51,140,-1.5,9,[7,9,8],12),(32,157,3.14,14,[9,7,10,8],13)): P(mur(l,hs,sd),x,z,ry,l/2,.4,ab=.5)
for x,z in((23,125),(42,127),(24,146),(41,147),(39,119)): P(gravats(),x,z,x,.8,.7,1)
P(barbele(),24,117.5,.3,1.1,.2,1); P(sacs(),40,137,1.2,1.4,.3,1); P(sacs(),23.5,136,-1.3,1.4,.3,1); P(lampadaire(0),26,122,1.5,.15,.15); P(lampadaire(1),42.5,142,-1.5,.15,.15)
def terrain():
  for j in range(L//2):
      for i in range(W//2):
          q=[(i*2,j*2+2),(i*2+2,j*2+2),(i*2+2,j*2),(i*2,j*2)]; pp=[(x,GH[z//2,x//2],z) for x,z in q]
          x,z=i*2+1,j*2+1; d=dist(x,z); mi_=mince(x,z); gl_=glace(z) and d<2.5; pi=ZO!=3 and (abs(x-cx(z))<2.1+.8*no(x*3,z*3) or (ZO==1 or z>116) and d<0 and no(x*2,z*2)>.5) or ZO==3 and not gl_ and abs(x-cx(z))<2.1+.8*no(x*3,z*3) or ZO==4 and z>25 and d<0 and no(x*1.5,z*1.5)>.36 or ZO==5 and d<.6 and no(x*1.7,z*1.7)>.40
          def cv(x,z):
              o=1.
              for a,b,rr in ombres:
                  D=(x-a)**2+(z-b)**2
                  if D<(rr*1.5)**2: o*=.62+.38*math.sqrt(D)/(rr*1.5)
              k=max(.4,o); q_=abs(x-cx(z))+1.1*(no(x*3,z*3)-.5); q_=min(1,max(0,(q_-1.3)/2.2)) if ZO==0 and z<118 else .35+.65*no(x*2,z*2); b=tuple(u+(v-u)*q_ for u,v in zip((.47,.41,.50),(.60,.57,.68)))
              if ZO==6: b=tuple(u*(.82+.36*no(x*2,z*2)) for u in(.40,.32,.33))
              if gl_: b=(.13,.19,.32) if mi_ else tuple(u*(.92+.16*no(x*2,z*2)) for u in(.50,.56,.72))
              return tuple(v*k for v in b)
          cs=[cv(*w) for w in q]; te="metal" if ZO==6 else "fissure" if gl_ and mi_ else "glace_f" if gl_ else "piste" if pi else "neige"; us=[uv(te,0,0),uv(te,1,0),uv(te,1,1),uv(te,0,1)]
          S=stat[min(L//16-1,j*2//16)][i*2//16]
          nn=[np.array([-(haut(a+.5,b)-haut(a-.5,b)),1,-(haut(a,b+.5)-haut(a,b-.5))]) for a,b in q]; nn=[n/np.linalg.norm(n) for n in nn]
          for tr in((0,1,2),(0,2,3)): S.t.append(["sol",[pp[k] for k in tr],[us[k] for k in tr],[nn[k] for k in tr],[cs[k] for k in tr]])
terrain()
# ---------------------------------------------------------------- écriture
buf=bytearray(); tab=[]; nv=0
def sv(p,u,n,c):
    global nv; nv+=1; buf.extend(struct.pack("<8f4B",*map(float,p),*map(float,u),*map(float,n),*[max(0,min(255,int(x*255))) for x in c],255))
def ecrit(nom,m):
    d=nv
    if isinstance(m,tuple):
        for tr,cs in m[1]:
            for p,c in zip(tr,cs): sv(p,uv("blanc",.5,.5),(0,1,0),c)
    else:
        for t in m.t:
            if isinstance(t[0],str):
                for k in range(3): sv(t[1][k],t[2][k],t[3][k],t[4][k])
            else:
                for p,u in t[:3]: sv(p,u,t[3],t[4])
    tab.append((nom,d,nv-d))
for n,m in MOD.items(): ecrit(n,m)
with open(R+"/romfs/modeles.bin","wb") as f:
    f.write(struct.pack("<II",len(tab),nv))
    for n,d,k in tab: f.write(struct.pack("<16sII",n.encode(),d,k))
    f.write(buf)
print("modèles",nv)
CARTE=Image.new("RGBA",(896,320)); CH=[]
def en_ete(stat):   # même décor, avant la guerre : la neige devient herbe, toits et feuillages
    N=lambda u,t:(u[0]-T["neige"][0]/256+T[t][0]/256,u[1]+T["neige"][1]/256-T[t][1]/256)
    dans=lambda u:T["neige"][0]<=u[0]*256<T["neige"][0]+32 and T["neige"][1]<=(1-u[1])*256<T["neige"][1]+32
    for l_ in stat:
        for m in l_:
            for t in m.t:
                if isinstance(t[0],str):
                    pis=not dans(t[2][0]); t[4]=[tuple(min(1,sum(c)/3*k*1.25) for k in((.98,.80,.60) if pis else (.72,.88,.42))) for c in t[4]]
                    if not pis: t[2]=[N(u,"piste") for u in t[2]]
                else:
                    c=t[4]
                    if dans(t[0][1]):
                        arbre=abs(c[0]-.60)<.005 and abs(c[2]-.68)<.005; v="sapin" if arbre else "bois"
                        for k in range(3): t[k]=(t[k][0],N(t[k][1],v))
                        t[4]=(.34,.50,.20) if arbre else tuple(x*(.72,.42,.30)[i] for i,x in enumerate(c))
                    elif abs(c[0]-.115)<.004 and abs(c[2]-.15)<.004: t[4]=(.20,.34,.14)
def ecrit_zone(n):
    global buf,nv,tab
    buf=bytearray(); nv=0; tab=[]
    for j in range(L//16):
        for i in range(W//16): ecrit("c",stat[j][i])
    with open(R+"/romfs/zone%d.bin"%n,"wb") as f:
        f.write(struct.pack("<I",nv))
        for _,d,k in tab: f.write(struct.pack("<II",d,k))
        f.write(GH.astype("<f4").tobytes()); f.write(G.tobytes()); f.write(buf)
    p=CARTE.load(); CH.append([cx(z) for z in range(161)])
    for j in range(320):
        for i in range(128):
            g=G[j,i]; x,z=i/2,j/2; pc=abs(x-cx(z))<2.4
            p[n*128+127-i,319-j]=((24,9,15,255) if dist(x,z)>1 else (96,30,42,255) if g&2 else (118,58,60,255) if g&1 else (22,34,74,255) if g&4 else (150,172,214,255) if g&8 else (150,136,152,255) if pc else (112,100,118,255))
    print("zone",n,"sommets",nv,"triangles max par bloc",max(k for _,d,k in tab)//3)
ecrit_zone(0); FEUX=[feux[0]]
# ================================================================ zone 1 : le village abandonné (PROPOSITION)
ZO=1; debut()
def izba(lum,seed,l=2.4,p=1.9):
    r=random.Random(seed); m=M(); b=r.choice([(.40,.25,.22),(.34,.24,.24),(.44,.30,.24)]); fe="f_lum" if lum else "fenetre"; h=2.3
    boite(-l,-.6,-p,l,h,p,"bois",b,m,1.2); boite(-l-.08,-.6,-p-.08,l+.08,.25,p+.08,"brique",(.38,.32,.36),m,1.2)
    for x in(-l,l):
        for z in(-p,p): boite(x-.13,0,z-.13,x+.13,h,z+.13,"ecorce",(.26,.16,.16),m)
    m.quad((-.5,.25,p+.09),(.5,.25,p+.09),(.5,1.95,p+.09),(-.5,1.95,p+.09),"porte",(1,.85,.8)); boite(-.7,-.3,p,.7,.24,p+.7,"bois",(.36,.24,.22),m)
    for x in(-1.55,1.55): m.quad((x-.45,.85,p+.02),(x+.45,.85,p+.02),(x+.45,1.75,p+.02),(x-.45,1.75,p+.02),fe,(1,1,1)); boite(x-.55,.74,p,x+.55,.85,p+.14,"neige",(.78,.74,.86),m)
    for s_ in(-1,1): a=(s_*(l+.02),.85,s_*.45),(s_*(l+.02),.85,-s_*.45),(s_*(l+.02),1.75,-s_*.45),(s_*(l+.02),1.75,s_*.45); m.quad(*a,fe,(1,1,1))
    H=h+1.75; e=.45; n=4                                     # toit enneigé, faîtage le long de x
    for i in range(n):
        x0,x1=-l-e+(2*l+2*e)*i/n,-l-e+(2*l+2*e)*(i+1)/n
        m.quad((x0,h-.25,p+e),(x1,h-.25,p+e),(x1,H,0),(x0,H,0),"neige",(.68,.64,.76)); m.quad((x1,h-.25,-p-e),(x0,h-.25,-p-e),(x0,H,0),(x1,H,0),"neige",(.68,.64,.76))
        m.quad((x1,h-.32,p+e),(x0,h-.32,p+e),(x0,H-.10,0),(x1,H-.10,0),"bois",(.16,.10,.11))
    w=uv("bois",0,0),uv("bois",1,0),uv("bois",.5,1); m.tri((l,h,p),(l,h,-p),(l,H-.12,0),*w,b); m.tri((-l,h,-p),(-l,h,p),(-l,H-.12,0),*w,b)
    x=r.choice((-1.2,1.2)); boite(x-.28,h,-.9,x+.28,H+.55,-.35,"brique",(.42,.26,.28),m); boite(x-.33,H+.55,-.95,x+.33,H+.68,-.3,"neige",(.78,.74,.86),m); return m
def bulbe(m,x,y,z,R_,col):
    P_=[(0,.72),(.35,1.0),(.75,.95),(1.15,.55),(1.55,.18),(1.9,.05)]
    for (a,u),(b,v) in zip(P_,P_[1:]): cone(10,u*R_,y+a*R_,y+b*R_,"metal",col,x,z,r1=v*R_,m=m,base=False)
    boite(x-.04,y+1.85*R_,z-.04,x+.04,y+3.0*R_,z+.04,"blanc",OR,m); boite(x-.28,y+2.45*R_,z-.04,x+.28,y+2.55*R_,z+.04,"blanc",OR,m)
def eglise():
    m=M(); c=(.62,.56,.62); boite(-3.4,-.6,-5,3.4,4.6,3.4,"brique",c,m,1.5); boite(-3.7,4.6,-5.3,3.7,4.95,3.7,"neige",(.72,.68,.80),m,2.4)
    for x in(-3.42,3.42):
        for z in(-3.4,-1,1.4): s_=1 if x>0 else -1; m.quad((x,1.6,z+s_*.45),(x,1.6,z-s_*.45),(x,3.4,z-s_*.45),(x,3.4,z+s_*.45),"fenetre",(1,.9,.95))
    cone(10,1.7,4.9,6.4,"brique",c,0,-1.6,r1=1.6,m=m,base=False); bulbe(m,0,6.4,-1.6,1.75,(.52,.10,.16))
    boite(-1.7,-.6,3.4,1.7,6.2,6.6,"brique",c,m,1.5)                          # clocher
    for x in(-1.45,1.45):
        for z in(3.65,6.35): boite(x-.25,6.2,z-.25,x+.25,8.9,z+.25,"brique",c,m)
    boite(-1.9,8.9,3.2,1.9,9.2,6.8,"neige",(.72,.68,.80),m); bulbe(m,0,9.2,5,1.15,(.52,.10,.16))
    m.quad((-1.7,6.21,6.6),(1.7,6.21,6.6),(1.7,6.21,3.4),(-1.7,6.21,3.4),"bois",(.25,.16,.16)); m.quad((-.8,0,6.63),(.8,0,6.63),(.8,2.7,6.63),(-.8,2.7,6.63),"porte",(.9,.7,.7)); return m
def puits():
    m=M(); cone(10,1.0,-.4,.85,"brique",(.46,.40,.44),r1=1.0,m=m); cone(10,.8,.86,.87,"blanc",(.06,.04,.08),r1=.75,m=m)
    for x in(-1,1): boite(x-.09,0,-.09,x+.09,2.3,.09,"bois",(.34,.22,.2),m)
    m.quad((-1.4,2.0,.8),(1.4,2.0,.8),(1.4,2.75,0),(-1.4,2.75,0),"neige",(.76,.72,.84)); m.quad((1.4,2.0,-.8),(-1.4,2.0,-.8),(-1.4,2.75,0),(1.4,2.75,0),"neige",(.76,.72,.84)); boite(-1,1.75,-.07,1,1.88,.07,"bois",(.4,.27,.23),m); return m
def cloture(n):
    m=M()
    for i in range(n*3): boite(i*.5-.09,-.3,-.03,i*.5+.09,1.0+.12*(i%2),.03,"bois",(.36,.24,.22),m)
    for y in(.3,.72): boite(-.1,y,-.06,n*1.5-.4,y+.1,-.03,"bois",(.30,.20,.19),m)
    return m
def potence(k):
    m=M()
    for x in(-.62,.62): boite(x-.07,-.2,-.07,x+.07,2.15,.07,"bois",(.36,.22,.2),m)
    boite(-.8,2.05,-.08,.8,2.2,.08,"bois",(.36,.22,.2),m); loft([(-.1,.8,.42,0,0),(.24,.72,.36,0,0)],.3,"brique",(.60,.54,.58),m=m)
    for z,sg in((.40,1),(-.40,-1)): m.quad((-sg*.28,-.02,z),(sg*.28,-.02,z),(sg*.28,.54,z*.97),(-sg*.28,.54,z*.97),"s_"+k,(1,1,1))
    boite(-.8,2.2,-.12,.8,2.28,.12,"neige",(.8,.76,.88),m); return m
def charrette():
    m=boite(-.8,.6,-1.3,.8,.72,1.3,"bois",(.38,.26,.22),None,1)
    for x in(-.8,.72): boite(x,.72,-1.3,x+.08,1.15,1.3,"bois",(.38,.26,.22),m,1)
    loft([(.72,.68,1.1,0,0),(1.25,.5,.8,0,0),(1.4,.2,.4,0,0)],.5,"neige",(.72,.68,.80),m=m)
    for x in(-.95,.95):
        for z in(-.8,.8): q=M(); cone(10,.48,-.05,.05,"bois",(.3,.2,.18),r1=.48,m=q); m.add(q,mat(x,.45,z,0,1,rz=math.pi/2))
    return m
c=lambda z,dx:cx(z)+dx
MA=[(16,-7.6,1.35,0,1),(17,7.8,-1.4,0,2),(29,-8.8,1.6,0,3),(31,8.6,-1.5,0,4),(46,-13.2,1.5,0,5),(58,12.4,-1.57,1,6),(64,-13.4,1.7,0,7),(71,9.8,-2.3,0,8),(84,-8.8,1.5,0,9),(86,8.8,-1.6,0,10),(98,14.2,-1.5,0,11),(118,14,-1.7,0,12),(131,-9.6,1.9,0,13),(133,9.2,-1.7,0,14)]
for z,dx,ry,lum,sd in MA: P(izba(lum,sd),c(z,dx),z,ry,2.6,2.1,o=3.4)
VERA=(c(58,12.4)+math.sin(-1.57)*3.1,58.0)
P(eglise(),c(108,-11.5),107,math.pi/2,3.7,5.4,o=5); bloq_b(c(108,-11.5)+5,107,1.9,1.9,0); BOURDON=(c(108,-11.5)+5,107.)
P(puits(),c(56,-1.5),56,.4,1.1,1.1,1,o=1.6); P(charrette(),c(50,8),49.5,.7,.9,1.4,1,o=1.8); P(charrette(),c(101,8.5),101.5,2.2,.9,1.4,1,o=1.8)
for z,dx,ry,n in((22,-5.4,1.5,3),(23,5.8,1.6,3),(38,-7,1.2,3),(66,6,.2,3),(76,-6.5,1.7,3),(124,9,.5,3)): m=cloture(n); q=M(); q.add(m,mat(-n*.75+.2)); P(q,c(z,dx),z,ry,n*.75,.2,1,o=1.2)
for z,dx in((12,5),(43,-9),(60,-9.6),(62,9.5),(94,9.4),(121,-6),(127,5)): P(caisse(),c(z,dx),z,z,v=1)
P(lampadaire(1),c(52,-5.5),52.5,2.2,.15,.15); P(lampadaire(1),c(96,-3),94.5,.5,.15,.15); P(barbele(),c(35,3.8),35,.5,1.1,.2,1); P(barbele(),c(80,-3.6),80.5,-.4,1.1,.2,1); P(tour(),c(127,-7),126,.4,1.3,1.3,o=2.2)
CLO=[(c(108,2)-3.4,104.),(c(108,2)+3.4,104.),(c(108,2)-3.4,111.),(c(108,2)+3.4,111.)]
for (x,z),k in zip(CLO,("cercle","triangle","carre","croix")): P(potence(k),x,z,0,.7,.35,1,o=1.1)
feux.append((c(53,5),53.)); P(q:=M(),0,0,0,0,0,0,o=0); ombres.pop()
fq=M()
for i in range(7): a=i*.9; boite(-.14,0,-.1,.14,.2,.1,"brique",(.4,.33,.36),(q:=M())); fq.add(q,mat(.5*math.sin(a),0,.5*math.cos(a),a))
P(fq,*feux[0],0,.55,.55,1,o=.3)
zp1=146.
for s in(-1,1):
    for i in range(3): P(mur(4.8,[3.2,2.8,3.5],50+i+s,False),c(zp1,s*(5.4+i*4.8)),zp1,0,2.4,.4,ab=sol(c(zp1,s*4),zp1)-.2)
    boite(-.5,-.5,-.5,.5,3.9,.5,"brique",(.44,.28,.30),(q:=M()),1.1); P(q,c(zp1,s*2.9),zp1,0,.6,.6)
ECL=[(c(40,5.2),40.2),(c(44,11.4),44.),(c(68,-9.4),69.),(c(90,12),91.5),(c(121,-12.4),119.5)]
foret(29); terrain(); ecrit_zone(1); FEUX.append(feux[0])
en_ete(stat); ecrit_zone(2); FEUX.append(feux[0])          # zone 2 : souvenir d'Angel, le village en été
# ================================================================ zone 3 : le fleuve gelé (PROPOSITION)
ZO=3; debut()
for j in range(L*2):
    for i in range(W*2):
        X,Z=i//4*2+1,j//4*2+1
        if glace(Z) and dist(X,Z)<2.5: G[j,i]|=12 if mince(X,Z) else 8
c=lambda z,dx:cx(z)+dx
def peniche():                                  # prise dans la glace
    m=M(); co=(.30,.22,.24); n=6
    for i in range(n): boite(-1.9,-.6,-5.6+i*1.87,1.9,1.35,-5.6+(i+1)*1.87,"metal",co if i%2 else (.34,.25,.26),m,1.6)
    loft([(-.6,1.3,.2,0,6.2),(1.6,1.9,1.0,0,6.0)],.5,"metal",co,m=m); boite(-2.0,1.35,-5.7,2.0,1.52,6.4,"neige",(.72,.70,.82),m,2)
    boite(-1.3,1.5,-4.9,1.3,3.5,-1.9,"bois",(.44,.28,.24),m,1.2); boite(-1.5,3.5,-5.1,1.5,3.72,-1.7,"neige",(.78,.75,.87),m,1.5)
    for X in(-.65,.65): m.quad((X-.4,2.3,-1.88),(X+.4,2.3,-1.88),(X+.4,3.1,-1.88),(X-.4,3.1,-1.88),"f_lum" if X>0 else "fenetre",(1,1,1))
    for sg in(-1,1): X=sg*1.32; m.quad((X,2.3,-3.4+sg*.45),(X,2.3,-3.4-sg*.45),(X,3.1,-3.4-sg*.45),(X,3.1,-3.4+sg*.45),"fenetre",(1,1,1))
    cone(8,.28,3.5,5.0,"metal",(.24,.20,.24),.7,-4.2,r1=.26,m=m); boite(-.06,1.5,2.4,.06,5.6,.12+2.4,"bois",(.34,.22,.20),m); boite(-1.2,4.6,2.43,1.2,4.68,2.5,"bois",(.34,.22,.20),m); return m
def pile(h):                                    # pile du pont détruit
    m=M(); boite(-1.2,-.6,-1.2,1.2,h,1.2,"brique",(.42,.34,.38),m,1.5); boite(-1.5,h-.7,-1.5,1.5,h,1.5,"brique",(.48,.40,.44),m,1.5); loft([(h,1.4,1.4,0,0),(h+.25,1.0,1.0,.1,0)],.4,"neige",(.76,.73,.85),m=m)
    loft([(-.4,1.9,1.9,0,0),(.35,1.5,1.5,0,0),(.7,1.25,1.25,0,0)],.5,"glace",(.62,.72,.92),m=m); return m
def tablier(l,seed):                            # morceau de tablier, avec ses rails tordus
    m=boite(-1.3,0,-l/2,1.3,.45,l/2,"metal",(.34,.28,.32),None,1.4)
    for X in(-.8,.8): boite(X-.06,.45,-l/2,X+.06,.60,l/2,"metal",(.50,.44,.48),m,2)
    for i in range(int(l/1.1)): boite(-1.1,.45,-l/2+.3+i*1.1,1.1,.53,-l/2+.6+i*1.1,"bois",(.30,.20,.19),m)
    boite(-1.2,.60,-l/2+.2,1.2,.66,l/2-.9,"neige",(.74,.71,.84),m); return m
def bloc_glace(seed):
    r=random.Random(seed); m=M()
    for i in range(4): q=boite(-.7,-.3,-.16,.7,r.uniform(.9,1.7),.16,"glace",r.choice([(.66,.78,.98),(.56,.68,.92),(.78,.86,1)])); m.add(q,mat(r.uniform(-.9,.9),0,r.uniform(-.6,.6),r.uniform(0,3),r.uniform(.7,1.2),r.uniform(-.6,.2),r.uniform(-.4,.4)))
    return m
for z,h in((38,6.2),(52,6.4),(66,3.4),(82,6.2),(97,6.6)): P(pile(h),c(z,13.2),z,0,1.4,1.4,o=2.6,ab=.2)
for z0,l,dy,rx in((45,11.5,6.2,0),(31,11,5.9,-.05),(90,12,6.3,.02),(58,8,2.2,-.62)): pose(tablier(l,1),c(z0,13.2),z0,0,1,dy,rx=rx,ab=.2)
P(tablier(6,2),c(74,10.4),74,.9,1.3,3,1,ab=.05,rz=.18,o=2.4)
P(peniche(),c(69,-11),69,.28,2.1,6.1,o=4.5,ab=.0)
P(camion(),c(12,5.6),12,2.6,1.1,2.4,o=2.6); P(tente(),c(66,7.5),66.5,-.7,1.5,1.8,o=2.6)
for z,dx,ry in((26,-3.4,.2),(63,-3,0),(76,4.2,.4),(103.5,-3.4,.1),(104,4,-.1),(108,-1,.05)): P(sacs(),c(z,dx),z,ry,1.4,.3,1)
for z,dx in((18,-6),(19,-6.8),(67,1.5),(73,-3.6),(74,-4.5),(106,7.4),(148,5)): P(caisse(),c(z,dx),z,z,v=1)
for z,dx,ry in((21,4.2,.4),(30,5,-.3),(110,-5,.3)): P(barbele(),c(z,dx),z,ry,1.1,.2,1)
P(tour(),c(106,-8.5),105.5,.3,1.3,1.3,o=2.2); P(lampadaire(1),c(65,3.6),64.2,2.6,.15,.15); P(lampadaire(1),c(112,5.4),111.5,-1.2,.15,.15)
r3=random.Random(77)
for _ in range(400):
    x3,z3=r3.uniform(8,56),r3.uniform(37,99); d3=dist(x3,z3)
    if .4<d3<5 and all((x3-a)**2+(z3-b)**2>7 for a,b,_ in ombres[-60:]): P(bloc_glace(r3.randint(0,99)),x3,z3,r3.uniform(0,6),.8,.6,3,r3.uniform(1.,1.7),o=1.6,ab=max(.1,sol(x3,z3)-.3))
feux.append((c(70,2.6),70.)); fq=M()
for i in range(7): a=i*.9; boite(-.14,0,-.1,.14,.2,.1,"brique",(.4,.33,.36),(q:=M())); fq.add(q,mat(.5*math.sin(a),0,.5*math.cos(a),a))
P(fq,*feux[0],0,.55,.55,1,o=.3)
zp3=118.
for s in(-1,1):                                 # l'écluse : ses murs, ses deux tours, ses chaînes
    for i in range(3): P(mur(4.8,[3.6,3.4,3.8],70+i+s,False),c(zp3,s*(6.0+i*4.8)),zp3,0,2.4,.4,ab=sol(c(zp3,s*4),zp3)-.2)
    q=M(); boite(-.7,-.6,-.7,.7,6.4,.7,"brique",(.44,.34,.38),q,1.4); loft([(6.4,.9,.9,0,0),(6.75,.6,.6,0,0)],.4,"neige",(.76,.72,.84),m=q); boite(-.1,5.6,-1.6,.1,5.8,.7,"bois",(.32,.21,.20),q); P(q,c(zp3,s*3.1),zp3,0,.7,.7,ab=sol(c(zp3,0),zp3)-.1)
gx,gz=c(125,0),125.; q=M()
for X in(-4.6,4.6): boite(X-.2,-.4,-.2,X+.2,9.2,.2,"metal",(.34,.26,.30),q,1.4)
boite(-4.8,9.0,-.25,4.8,9.4,.25,"metal",(.40,.30,.34),q,1.4); boite(-4.8,9.4,-.3,4.8,9.5,.3,"neige",(.78,.75,.87),q,2); pose(q,gx,gz,0,1,ab=.2)
for X in(-4.6,4.6): bloque(gx+X,gz,.5)
VER=[(c(zp3,-3.1),sol(c(zp3,0),zp3)+3.3,zp3-1.5),(c(97,13.2)-1.9,5.6,97.6),(gx+2.2,6.9,gz)]
q=M(); boite(-2.2,0,-.1,0,.18,.1,"metal",(.40,.32,.36),q); pose(q,c(97,13.2)-.2,97.6,0,1,ab=7.7)             # potence du deuxième verrou
for z,dx,ry in((131,-9.5,.8),(140,9.8,2.2)): P(sacs(),c(z,dx),z,ry,1.4,.3,1)
GIV=[(c(16,-3.2),16.),(20.,50.),(44.5,47.),(c(61,-2),61.),(21.,86.),(43.5,92.),(c(113,5),113.),(c(127,-9),127.)]
QUAI=(c(69,-11)+4.0,66.5)
foret(37)
terrain(); ecrit_zone(3); FEUX.append(feux[0])
# ================================================================ zone 4 : la base de l'armée (PROPOSITION, d'après la fiche validée de Morozov)
ZO=4; debut(); GR_=(.40,.36,.40)
def baraque(seed):                              # front vers +z, ouverture sombre au milieu
    m=M(); co=(.38,.27,.24); boite(-2.6,-.4,-1.7,2.6,2.7,.3,"bois",co,m,1.3)
    boite(-2.6,-.4,.3,-.72,2.7,1.7,"bois",co,m,1.3); boite(.72,-.4,.3,2.6,2.7,1.7,"bois",co,m,1.3); boite(-.72,2.05,.3,.72,2.7,1.7,"bois",co,m,1.3)
    m.quad((-.72,0,.32),(.72,0,.32),(.72,2.05,.32),(-.72,2.05,.32),"blanc",(.05,.03,.05))
    boite(-2.85,2.7,-1.95,2.85,2.86,1.95,"metal",(.30,.26,.30),m,2); loft([(2.86,2.8,1.9,0,-.0),(3.1,2.5,1.6,.1,0),(3.2,1.4,.9,0,0)],.3,"neige",(.78,.75,.87),m=m)
    for X in(-1.75,1.75): m.quad((X-.36,1.2,1.72),(X+.36,1.2,1.72),(X+.36,1.85,1.72),(X-.36,1.85,1.72),"fenetre",(1,1,1)); [boite(X-.34+i*.22,1.15,1.72,X-.30+i*.22,1.9,1.77,"metal",(.4,.36,.42),m) for i in range(4)]
    return m
def quartier():                                 # le bâtiment de Morozov : front vers -z, balcon au-dessus de la porte
    m=M(); co=(.42,.34,.38); texs=None
    for i in range(6):
        for j in range(3): X=-7.5+i*2.5; f="f_lum" if j==1 and i in(1,4) else "fenetre" if j<2 and i not in(2,3) else "brique"; boite(X,-.4 if j==0 else j*2.4,-2.5,X+2.5,(j+1)*2.4,2.5,"brique",co,m,0,{"av":"brique","ar":f})
    boite(-7.8,7.2,-2.8,7.8,7.5,2.8,"metal",(.34,.28,.33),m,2); boite(-7.7,7.5,-2.7,7.7,7.72,2.7,"neige",(.78,.75,.87),m,2)
    boite(-1.1,0,-2.62,1.1,2.7,-2.45,"bois",(.30,.18,.17),m,1); boite(-1.3,2.7,-2.7,1.3,2.95,-2.4,"metal",(.44,.36,.42),m,1); boite(-.03,.1,-2.66,.03,2.6,-2.6,"blanc",(.08,.05,.07),m)
    boite(-3.4,3.45,-4.4,3.4,3.7,-2.5,"brique",(.48,.40,.44),m,1.4)
    for X in(-3.0,3.0): boite(X-.22,-.4,-4.25,X+.22,3.45,-3.8,"brique",(.46,.38,.42),m,1)
    for i in range(12): X=-3.3+i*.6; boite(X-.04,3.7,-4.34,X+.04,4.45,-4.26,"metal",(.40,.34,.40),m)
    boite(-3.4,4.45,-4.38,3.4,4.55,-4.22,"metal",(.50,.42,.48),m); boite(-3.4,3.7,-4.36,3.4,3.78,-4.0,"neige",(.80,.77,.88),m)
    boite(-.9,3.7,-2.6,.9,5.9,-2.46,"f_lum",(1,.86,.7),m)
    for X in(-5.6,5.6): boite(X-.62,2.7,-2.62,X+.62,6.6,-2.53,"tissu",(.52,.08,.13),m,1); boite(X-.62,2.7,-2.64,X+.62,2.95,-2.55,"tissu",(.74,.58,.26),m)
    cone(6,.05,7.5,12.2,"metal",(.36,.30,.36),4.5,0,r1=.03,m=m); [boite(4.5-.8+j*.2,9.0+j*1.1,-.03,4.5+.8-j*.2,9.06+j*1.1,.03,"metal",(.36,.30,.36),m) for j in range(3)]; boite(4.42,12.1,-.08,4.58,12.3,.08,"blanc",(1,.2,.2),m); return m
def bidons(seed):
    r=random.Random(seed); m=M()
    for i in range(3): X,Z=(-.42,.42,.0)[i],(0,.05,.62)[i]; cone(8,.36,0,1.0,"metal",r.choice([(.46,.18,.18),(.28,.32,.34),(.40,.34,.30)]),X,Z,r1=.36,m=m); cone(8,.37,1.0,1.06,"neige",(.78,.75,.87),X,Z,r1=.30,m=m)
    return m
for z in(24.,65.):                              # deux enceintes, avec un passage
    for sg in(-1,1):
        for i in range(3): P(mur(4.8,[3.4,3.6,3.2],90+i+sg+int(z),False,(.42,.34,.38)),c(z,sg*(5.4+i*4.8)),z,0,2.4,.35,o=2.4)
        q=M(); boite(-.45,-.5,-.45,.45,4.2,.45,"brique",(.44,.36,.40),q,1.2); boite(-.55,4.2,-.55,.55,4.36,.55,"neige",(.78,.75,.87),q); P(q,c(z,sg*2.75),z,0,.5,.5)
PRO=[(-11.5,34.),(11.5,45.),(-11.0,55.)]; PRO=[(c(z,dx),z) for dx,z in PRO]
for i,(X,Z) in enumerate(PRO): P(tour(),X,Z,0,1.3,1.3,o=2.2)
PROY=[sol(X,Z)+7.35 for X,Z in PRO]             # le projecteur est posé sur le toit du mirador
CEL=[(-10.3,76.),(10.3,85.),(-10.3,93.)]; CEL=[(c(z,dx),z,1 if dx<0 else -1) for dx,z in CEL]
for i,(X,Z,sg) in enumerate(CEL): P(baraque(i),X,Z,sg*math.pi/2,2.7,1.85,o=3.2)
CELP=[(X+sg*2.9,Z) for X,Z,sg in CEL]
zp4=104.
for sg in(-1,1):
    for i in range(3): P(mur(4.8,[3.8,3.6,4.0],120+i+sg,False,(.42,.34,.38)),c(zp4,sg*(6.0+i*4.8)),zp4,0,2.4,.4,ab=sol(c(zp4,sg*4),zp4)-.2)
    q=M(); boite(-.7,-.6,-.7,.7,5.0,.7,"brique",(.46,.38,.42),q,1.4); boite(-.8,5.0,-.8,.8,5.2,.8,"neige",(.78,.75,.87),q); boite(-.2,5.2,-.2,.2,5.6,.2,"blanc",(1,.36,.26),q); P(q,c(zp4,sg*3.1),zp4,0,.7,.7,ab=sol(c(zp4,0),zp4)-.1)
QGX,QGZ=c(151,0),151.5; QGY=sol(QGX,147.5); P(quartier(),QGX,QGZ,0,7.6,2.6,o=5,ab=QGY)
for X in(-3.,3.): bloque(QGX+X,QGZ-4.05,.5)
for sg in(-1,1):
    for i in range(2): P(mur(4.8,[3.6,3.4,3.8],140+i+sg,False,(.42,.34,.38)),QGX+sg*(9.9+i*4.8),151.,0,2.4,.4,ab=QGY-.2)
P(camion(),c(40,9),40,.5,1.1,2.4,o=2.6); P(camion(),c(52,-6),52,1.9,1.1,2.4,o=2.6); P(tente(),c(58,8.5),57.5,-.5,1.5,1.8,o=2.6)
for z,dx,ry in((31,3.5,.1),(41,-4.5,.2),(49,3.6,-.2),(73,3,.1),(81,-3.2,-.15),(96,3.6,.2)): P(sacs(),c(z,dx),z,ry,1.4,.3,3)
for z,dx,ry in((117,-6,.1),(117,6,-.1),(126,0,0),(134,-8,.5),(134,8,-.5)): P(sacs(),c(z,dx),z,ry,1.4,.35,3,1.25,o=1.8)   # à hauteur de poitrine : arrête les balles
for z,dx in((123,-10.5),(124,10.5),(140,-5.5),(140,5.5)):
    q=M(); q.add(caisse(),mat(-.5,0,0)); q.add(caisse(),mat(.5,0,.05,.1)); q.add(caisse(),mat(0,.95,0,.4)); P(q,c(z,dx),z,.2*dx,1.0,.55,3,1.1,o=1.8)
for z,dx in((29,-7),(37,6),(47,-9),(70,-7),(79,8),(90,7.5),(100,-6),(112,9),(143,11)): P(bidons(int(z)),c(z,dx),z,z,.75,.7,3)
for z,dx in((33,8.6),(46,6),(60,-9),(89,-6.6),(115,-11)): P(caisse(),c(z,dx),z,z,v=1)
for z,dx,ry in((14,4,.4),(18,-4.4,-.3)): P(barbele(),c(z,dx),z,ry,1.1,.2,1)
for z,dx,ry in((27,5,2.6),(68,-4.4,.6),(88,4.4,3.6),(107,-4.5,1.),(107,4.5,-1.)): P(lampadaire(1),c(z,dx),z,ry,.15,.15)
feux.append((c(84,.5),84.)); P(fq,*feux[0],0,.55,.55,1,o=.3)
foret(48); terrain(); ecrit_zone(4); FEUX.append(feux[0])
# ================================================================ zone 5 : les faubourgs de Stalingrad (PROPOSITION)
ZO=5; debut()
def immeuble(nx,ny,seed,pr=2.6):                 # façade vers +z, le haut est déchiré
    r=random.Random(seed); m=M(); co=r.choice([(.46,.30,.30),(.40,.33,.37),(.48,.36,.32),(.36,.28,.32)]); w=2.2; hh=2.5; x0=-nx*w/2; top=[max(1,ny-r.choice([0,0,1,1,2])) for _ in range(nx)]
    for i in range(nx):
        X=x0+i*w
        for j in range(top[i]):
            if j>1 and j==top[i]-1 and r.random()<.35: boite(X,j*hh,-pr/2,X+w*.55,(j+.6)*hh,pr/2,"brique",co,m); continue
            f="brique" if r.random()<.22 else "f_lum" if r.random()<.10 else "fenetre"; boite(X,-.6 if j==0 else j*hh,-pr/2,X+w,(j+1)*hh,pr/2,"brique",co,m,0,{"av":f})
            if f!="brique" and r.random()<.22 and j: boite(X+.2,j*hh+.1,pr/2,X+w-.2,j*hh+.22,pr/2+.7,"metal",(.34,.28,.32),m); boite(X+.2,j*hh+.22,pr/2+.62,X+w-.2,j*hh+.85,pr/2+.70,"metal",(.28,.24,.28),m)
        boite(X+.04,top[i]*hh,-pr/2+.05,X+w-.04,top[i]*hh+.14,pr/2+.04,"neige",(.76,.72,.84),m)
    boite(x0-.08,hh-.12,pr/2,-x0+.08,hh+.06,pr/2+.14,"brique",tuple(v*1.25 for v in co),m,2.4); return m
def voiture(seed):
    co=random.Random(seed).choice([(.26,.30,.36),(.40,.20,.20),(.36,.34,.28)]); m=M(); boite(-.8,.30,-1.8,.8,.85,1.8,"metal",co,m,1); boite(-.70,.85,-1.1,.70,1.38,.7,"metal",tuple(v*.8 for v in co),m,0,{"av":"fenetre","ar":"fenetre","d":"fenetre","g":"fenetre"})
    boite(-.72,1.38,-1.15,.72,1.56,.75,"neige",(.80,.77,.88),m); boite(-.78,.85,.75,.78,.97,1.75,"neige",(.80,.77,.88),m)
    for sg in(-1,1): [m.add(roue(.30,.18),mat(sg*.78,.28,zz)) for zz in(-1.15,1.2)]
    return m
def beton():
    m=M(); boite(-1.0,-.4,-.8,1.0,1.7,.8,"brique",(.50,.46,.50),m,1.5); boite(-1.04,1.7,-.84,1.04,1.84,.84,"neige",(.80,.77,.88),m); boite(-1.02,.9,-.82,1.02,1.12,.82,"blanc",(.66,.14,.16),m); return m
def fut():
    m=M(); cone(8,.40,0,1.02,"metal",(.40,.26,.24),r1=.40,m=m); cone(8,.36,1.02,1.05,"blanc",(.12,.07,.08),r1=.2,m=m); return m
z=4.; k=0
while z<156:                                     # les deux côtés de la rue, puis un rang plus haut derrière
    for sg in(-1,1):
        lz=[larg(z+a) for a in(-3,0,3)]
        if 100<z<112: continue
        P(immeuble(3,3+(k*7+(sg>0))%3,300+k*2+(sg>0)),c(z,sg*(max(lz)+2.1)),z,-sg*math.pi/2,3.4,1.35,o=3.4,ab=.1)
        if k%2==0 and abs(cx(z)+sg*(max(lz)+7.4)-32)<30: pose(immeuble(4,6+(k+(sg>0))%2,400+k*2+(sg>0)),c(z,sg*(max(lz)+7.4)),z+2,-sg*math.pi/2,1,ab=.1)
    z+=6.9; k+=1
for sg in(-1,1):
    for zz in(103.,109.4): P(immeuble(3,4,330+sg+int(zz)),c(zz,sg*15.3),zz,-sg*math.pi/2,3.4,1.35,o=3.4,ab=.1)
for i in range(4): pose(immeuble(4,4+i%3,500+i),14+i*12,158.6,math.pi,1,ab=.1)
bloq_b(32,158.6,30,1.4,0)
ztr=107.                                         # le tramway, contre le mur qu'il ferme
for sg in(-1,1):
    for i in range(3): P(mur(4.8,[4.0,3.6,4.4],160+i+sg,True,(.44,.32,.34)),32+sg*(6.6+i*4.8),108.9,0,2.4,.35,ab=.1,o=2.2)
for dz in(-.55,.55): pose(boite(-13,-.02,-.05,13,.07,.05,"metal",(.52,.46,.50),None,2),32,ztr+dz,0,1,ab=.24)
FUT=[(-4.5,17.),(5.2,36.),(-5.4,56.),(5.4,79.)]; FUT=[(c(z,dx),z) for dx,z in FUT]
for X,Z in FUT: P(fut(),X,Z,Z,.42,.42,1,o=.9)
LEV=[(-10.5,92.),(10.5,96.),(-8.5,102.5)]; LEV=[(c(z,dx),z) for dx,z in LEV]
for X,Z in LEV: bloque(X,Z,.5,1)
for z,dx,ry in((23,2.6,.2),(28,-4.6,2.0),(43,-2.6,-.3),(50,4.8,1.2),(62,2.4,.4),(88,4.5,1.0),(97,-3.6,-.5)): P(voiture(int(z)),c(z,dx),z,ry,.85,1.85,3,o=2.0)
for z,dx,ry in((26,-1.6,0),(33,-3.6,.1),(39,3.2,-.1),(47,-5.2,0),(53,0,.1),(66,-3.4,0),(72,3.4,0),(86,-5.6,0),(91,-1.2,.1),(100,4.6,-.1)): P(sacs(),c(z,dx),z,ry,1.4,.35,3,1.1,o=1.6)
for z,dx in((31,6.2),(45,7.0),(59,-7.2),(68,5.4),(85,10.5),(99,-11),(114,-8),(149,9)): P(gravats(),c(z,dx),z,z,.9,.8,1,1.25)
PIL=[(-8.,122.),(8.5,124.),(0.,132.),(-9.,141.),(8.5,142.)]; PIL=[(32+dx,z) for dx,z in PIL]
for i,(X,Z) in enumerate(PIL): P(beton(),X,Z,.3*i,1.05,.85,3,1.15,o=2.)
CONV=(32+3.,151.); P(camion(),*CONV,math.pi+.35,1.1,2.4,o=2.8); P(caisse(),CONV[0]-2.4,150.4,.4,v=1)
for z,dx,ry,al in((14,5.4,2.6,0),(41,6.8,3.6,1),(58,-7.4,.5,0),(83,-9,1.,1),(104,7.5,3.4,0),(119,-13,1.2,1),(146,12.5,4.,1)): P(lampadaire(al),c(z,dx),z,ry,.15,.15)
feux.append((c(94,1.6),94.)); P(fq,*feux[0],0,.55,.55,1,o=.3)
terrain(); ecrit_zone(5); FEUX.append(feux[0])
# ================================================================ zone 6 : l'usine de Stalingrad (PROPOSITION)
ZO=6; debut(); A6=.12; BR=(.42,.30,.29)
def paroi(seed,l=6.9,h=8.4):                     # mur d'usine : briques, puis hautes fenêtres
    r=random.Random(seed); m=M(); n=3; w=l/n
    for i in range(n):
        X=-l/2+i*w; boite(X,-.3,-.3,X+w,3.0,.3,"brique",BR,m,1.6); f="f_lum" if r.random()<.3 else "fenetre"; boite(X,3.0,-.3,X+w,5.4,.3,"brique",BR,m,0,{"av":f}); boite(X,5.4,-.3,X+w,h-r.choice([0,0,.9,1.8]),.3,"brique",BR,m,1.6)
    boite(-l/2-.18,-.3,-.45,-l/2+.18,h,.55,"brique",tuple(v*1.2 for v in BR),m,1.4)
    for j in range(2): y=.7+j*.5; boite(-l/2,y,.42,l/2,y+.16,.58,"metal",(.50,.24,.18) if j else (.34,.32,.36),m,1.4)
    return m
def ferme(l):                                    # charpente au-dessus de la salle
    m=M(); boite(-l,7.9,-.13,l,8.15,.13,"metal",(.24,.19,.22),m,2); boite(-l,6.9,-.10,l,7.05,.10,"metal",(.24,.19,.22),m,2); n=8
    for i in range(n): a=-l+i*2*l/n; b=a+l/n; m.quad((a-.08,6.95,0),(a+.08,6.95,0),(b+.08,8.0,0),(b-.08,8.0,0),"metal",(.27,.22,.25)); m.quad((b+.08,8.0,.02),(b-.08,8.0,.02),(b+l/n-.08,6.95,.02),(b+l/n+.08,6.95,.02),"metal",(.27,.22,.25))
    for sg in(-1,1): boite(sg*l*.45-.35,6.35,-.2,sg*l*.45+.35,6.5,.2,"metal",(.30,.26,.28),m); boite(sg*l*.45-.28,6.28,-.14,sg*l*.45+.28,6.36,.14,"blanc",(1,.74,.42),m); boite(sg*l*.45-.03,6.5,-.03,sg*l*.45+.03,6.95,.03,"metal",(.30,.26,.28),m)
    return m
def machine(w,seed):
    r=random.Random(seed); m=M(); boite(-w/2,-.3,-.95,w/2,3.3,.95,"metal",(.34,.36,.38),m,1.2); boite(-w/2-.05,3.3,-1.0,w/2+.05,3.5,1.0,"metal",(.24,.24,.27),m,1.2); boite(-w/2-.02,1.7,-.98,w/2+.02,1.86,.98,"blanc",(.72,.50,.14),m)
    n=max(1,int(w/1.1))
    for i in range(n):
        X=-w/2+(i+.5)*w/n; k=r.randrange(3)
        if k==0: boite(X-.28,2.1,-1.02,X+.28,2.7,-.94,"blanc",(.95,.40,.14),m); boite(X-.32,2.36,-1.05,X+.32,2.44,-1.0,"metal",(.2,.17,.2),m)
        elif k==1: c_=M(); cone(8,.26,-.05,.05,"metal",(.66,.60,.52),r1=.26,m=c_); m.add(c_,mat(X,1.05,-1.0,0,1,rx=math.pi/2)); boite(X-.02,1.05,-1.08,X+.02,1.28,-1.05,"blanc",(.8,.1,.1),m)
        else: boite(X-.22,.5,-1.02,X+.22,1.4,-.94,"metal",(.24,.25,.28),m)
    return m
def tapis(l):
    m=M(); boite(-1.25,-.02,-l/2,1.25,.10,l/2,"blanc",(.11,.09,.11),m)
    for sg in(-1,1): boite(sg*1.32-.08,-.02,-l/2,sg*1.32+.08,.17,l/2,"metal",(.54,.40,.16),m,1)
    return m
def rigole(l):                                   # canal, le long de z
    m=M(); boite(-.40,-.02,-l/2,.40,.05,l/2,"blanc",(.10,.06,.07),m)
    for sg in(-1,1): boite(sg*.47-.08,-.02,-l/2,sg*.47+.08,.13,l/2,"brique",(.46,.36,.34),m,1)
    return m
z=3.; k=0
while z<158:
    for sg in(-1,1): P(paroi(600+k*2+(sg>0)),32+sg*(max(larg(z-3),larg(z),larg(z+3))+.9),z,-sg*math.pi/2,3.45,.45,ab=A6,o=2.4)
    if k%2: pose(ferme(larg(z)+1.2),32,z,0,1,ab=0)
    z+=6.9; k+=1
for i in range(4): P(paroi(660+i),32-10.4+i*6.9,157.2,math.pi,3.45,.45,ab=A6)
RAN=[22.,33.,44.]; POR=[-5.,0.,5.]
for i,zz in enumerate(RAN):                      # trois rangées de presses, trois passages chacune
    for dx,w in((-2.5,2.1),(2.5,2.1),(-9.2,5.5),(9.2,5.5)): P(machine(w,700+i*5+int(dx)),32+dx,zz,0,w/2,.95,ab=A6,o=1.6)
    for dx in POR:
        q=M(); boite(-1.6,4.3,-1.1,1.6,5.2,1.1,"metal",(.30,.25,.28),q,1.4); boite(-1.62,4.3,-1.12,1.62,4.46,1.12,"blanc",(.72,.50,.14),q); [boite(sg*1.5-.10,3.4,-.9,sg*1.5+.10,4.4,.9,"metal",(.30,.25,.28),q) for sg in(-1,1)]; pose(q,32+dx,zz,0,1,ab=A6)
        pose(tapis(4.8),32+dx,zz-3.8,0,1,ab=.15); q=M(); boite(-1.4,-.02,-1.0,1.4,.06,1.0,"metal",(.22,.18,.20),q,1); pose(q,32+dx,zz,0,1,ab=.15)
for z,dx in((14,-8),(16,8.5),(27,8),(28,-8.6),(39,-8.4),(38,8.8),(50,-8)): P(caisse(),32+dx,z,z,v=1); P(caisse(),32+dx+.9,z+.7,z*2,v=1)
# la fonderie : le canal se divise trois fois
SEG=[[(0,60),(0,68)],[(0,68),(-7,68),(-7,76)],[(0,68),(7,68),(7,76)],[(-7,76),(-11,76),(-11,86)],[(-7,76),(-3,76),(-3,82)],[(7,76),(3,76),(3,88),(0,88),(0,97)],[(7,76),(11,76),(11,86)]]
for L_ in SEG:
    for (a,b),(a1,b1) in zip(L_,L_[1:]):
        d_=abs(a1-a)+abs(b1-b); pose(rigole(d_+.3),32+(a+a1)/2,(b+b1)/2,math.pi/2 if b==b1 else 0,1,ab=.15)
def bac(ok):
    m=M(); boite(-1.0,-.02,-.8,1.0,.10,.8,"blanc",(.12,.08,.09),m)
    for a,b,c_,d_ in((-1.1,-.9,1.1,-.75),(-1.1,.75,1.1,.9),(-1.1,-.75,-.95,.75),(.95,-.75,1.1,.75)): boite(a,-.02,b,c_,.42,d_,"brique" if not ok else "metal",(.46,.36,.34) if not ok else (.72,.60,.30),m,1)
    return m
for a,b in((-11,86.9),(11,86.9),(-3,82.9)): P(bac(False),32+a,b,0,1.0,.8,1,ab=.15)
P(bac(True),32,97.9,0,1.1,.9,1,ab=.15,s=1.15)
q=M(); loft([(0,1.5,1.3,0,0),(2.6,1.35,1.2,0,0),(3.4,.8,.7,0,0),(7.5,.6,.55,0,0)],.5,"brique",(.44,.30,.28),m=q); boite(-.55,.0,1.15,.55,1.2,1.42,"metal",(.24,.19,.21),q); boite(-.38,.05,1.40,.38,.95,1.46,"blanc",FO,q); P(q,32,58.4,0,1.45,1.25,ab=A6,o=2.4)
VAN=[(2.3,66.6),(-9.2,74.4),(9.2,74.4),(-2.6,61.4)]; VAN=[(32+a,b) for a,b in VAN]      # trois vannes, puis la commande de coulée
for X,Z in VAN: bloque(X,Z,.5,1)
for z,dx,w,ry in((64,-10.6,3,.0),(70,11.2,2.6,.3),(84,-6.8,2.4,0),(91,8.6,3.2,.1),(94,-8.4,3.4,-.1)): P(machine(w,int(z)),32+dx,z,ry,w/2,.95,ab=A6,o=1.6)
for z,dx in((79,0),(92,4.8),(99,-10),(100,9)): P(caisse(),32+dx,z,z,v=1)
zp6=104.
for sg in(-1,1):
    for i in range(3): P(mur(4.8,[6.4,6.6],180+i+sg,False,BR),32+sg*(5.2+i*4.8),zp6,0,2.4,.4,ab=A6)
# l'atelier quatre
LCU=[(-12.2,118.),(12.2,128.),(-12.2,139.)]; CUV=[(32+(8. if a>0 else -8.),b) for a,b in LCU]; LCU=[(32+a,b) for a,b in LCU]
for X,Z in LCU: bloque(X,Z,.5,1)
for X,Z in CUV: q=M(); loft([(0,3.05,3.05,0,0),(.03,3.0,3.0,0,0)],.5,"metal",(.26,.17,.17),m=q); pose(q,X,Z,0,1,ab=.15)
for z,dx,w in((112,8,3.),(150,-10,3.4),(149,10.5,3.)): P(machine(w,int(z)),32+dx,z,0,w/2,.95,ab=A6,o=1.6)
for z,dx in((123,11.5),(133,-12),(145,11.8),(115,3)): P(caisse(),32+dx,z,z,v=1)
BUR=(32+2.4,152.4); q=M(); boite(-1.1,.72,-.45,1.1,.82,.45,"bois",(.46,.30,.24),q,1); [boite(a-.06,0,b-.06,a+.06,.72,b+.06,"bois",(.36,.23,.19),q) for a in(-1,1) for b in(-.35,.35)]; boite(-.5,.82,-.2,.0,.86,.2,"blanc",(.92,.86,.74),q); boite(.4,.82,-.1,.56,1.12,.06,"blanc",(1,.80,.45),q); P(q,*BUR,0,1.15,.5,1,ab=.15)
q=M(); boite(-.55,0,-.45,.55,1.35,.45,"metal",(.28,.31,.34),q,.8); P(q,BUR[0]+2.6,153.2,.3,.55,.45,1,ab=.15)
feux.append((32-5.5,53.)); P(fq,*feux[0],0,.55,.55,1,o=.3)
terrain(); ecrit_zone(6); FEUX.append(feux[0])
CARTE.save(R+"/gfx/carte.png")
def libre_(x,z): return not any(G[int((z+.4*b)*2),int((x+.4*a)*2)]&1 for a in(-1,0,1) for b in(-1,0,1))
for n_,l_ in(("Vera",[VERA]),("cloches",[(x,z-1) for x,z in CLO]),("éclats",ECL)): print(n_,[libre_(*q) for q in l_])
print("fleurs",[libre_(*q) for q in GIV],"Ghost",libre_(*QUAI))
print("barils",[libre_(q[0],q[1]-1.1) for q in FUT],"leviers",[libre_(q[0],q[1]-1.0) for q in LEV],"convoi",libre_(CONV[0]-1.6,CONV[1]-3.2))
print("vannes",[libre_(q[0],q[1]-1.0) for q in VAN],"cuves",[libre_(q[0]+(1 if q[0]<32 else -1),q[1]) for q in LCU],"bureau",libre_(BUR[0],BUR[1]-1.3))
print("cellules",[libre_(*q) for q in CELP],"QG",libre_(QGX,QGZ-3.3))
F2=lambda l_,k:"{"+",".join("%.2ff"%q[k] for q in l_)+"}"
h="// Généré par outils/modeles.py — ne pas modifier\n#pragma once\n"
h+="static const float FEUX_X[7]=%s,FEUX_Z[7]=%s;\n"%(F2(FEUX,0),F2(FEUX,1))
h+="#define INDICE_X %.2ff\n#define INDICE_Z %.2ff\nstatic const float PORTES_Z[7]={%.1ff,%.1ff,%.1ff,%.1ff,%.1ff,107.f,104.f},PORTES_X[7]={32.f,%.2ff,%.2ff,%.2ff,%.2ff,32.f,32.f};\n"%(xi,zi-1.3,zp,zp1,zp1,zp3,zp4,CH[1][146],CH[1][146],CH[3][118],c(zp4,0))
h+="#define VERA_X %.2ff\n#define VERA_Z %.2ff\n#define BOUR_X %.2ff\n#define BOUR_Z %.2ff\n"%(*VERA,*BOURDON)
h+="static const float CLOX[4]=%s,CLOZ[4]=%s,ECLX[5]=%s,ECLZ[5]=%s;\n"%(F2(CLO,0),F2(CLO,1),F2(ECL,0),F2(ECL,1))
h+="static const float CHEMINS[7][161]={"+",".join("{"+",".join("%.2ff"%v for v in q)+"}" for q in CH)+"};\n"
h+="static const float TUV[][2]={"+",".join("{%.5ff,%.5ff}"%uv(t,0,0) for t in T)+"};\nenum{"+",".join("T_"+t.upper() for t in T)+"};\n#define TUVL %.5ff\n"%(30.8/256)
h+="static const float VERX[3]=%s,VERY[3]=%s,VERZ[3]=%s,GIVX[8]=%s,GIVZ[8]=%s;\n#define QUAIX %.2ff\n#define QUAIZ %.2ff\n"%(F2(VER,0),F2(VER,1),F2(VER,2),F2(GIV,0),F2(GIV,1),*QUAI)
h+="static const float PROX[3]=%s,PROY[3]={%s},PROZ[3]=%s,CELX[3]=%s,CELZ[3]=%s,CELS[3]=%s;\n#define QGX %.2ff\n#define QGY %.2ff\n#define QGZ %.2ff\n"%(F2(PRO,0),",".join("%.2ff"%v for v in PROY),F2(PRO,1),F2(CEL,0),F2(CEL,1),F2(CEL,2),QGX,QGY,QGZ)
h+="static const float FUTX[4]=%s,FUTZ[4]=%s,LEVX[3]=%s,LEVZ[3]=%s,PILX[5]=%s,PILZ[5]=%s;\n#define CONX %.2ff\n#define CONZ %.2ff\n"%(F2(FUT,0),F2(FUT,1),F2(LEV,0),F2(LEV,1),F2(PIL,0),F2(PIL,1),CONV[0]-1.6,CONV[1]-3.2)
h+="static const float VANX[4]=%s,VANZ[4]=%s,LCUX[3]=%s,LCUZ[3]=%s,CUVX[3]=%s,CUVZ[3]=%s;\n#define BURX %.2ff\n#define BURZ %.2ff\n"%(F2(VAN,0),F2(VAN,1),F2(LCU,0),F2(LCU,1),F2(CUV,0),F2(CUV,1),*BUR)
open(R+"/source/genere.h","w").write(h)
