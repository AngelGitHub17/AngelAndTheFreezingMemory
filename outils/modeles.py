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
m=M(); cone(6,.28,.0,.75,"glace",(1,.25,.35),r1=.42,m=m,base=False); cone(6,.42,.75,1.6,"glace",(1,.40,.55),m=m); q=M(); cone(6,.28,0,.45,"glace",(.8,.15,.3),m=q); m.add(q,mat(rx=math.pi)); MOD["memoire"]=m.contour(.02,(.3,0,.1))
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
def cx(z): return 32+9*math.sin(z/20)*(1 if z<92 else max(0,1-(z-92)/14))
def larg(z):
    P=[(0,2),(6,7),(16,9),(24,5),(42,5),(50,11),(68,12),(76,4.5),(84,5),(91,12),(106,12),(112,5),(116,6),(124,14),(148,14),(154,6),(160,2)]
    for (a,u),(b,v) in zip(P,P[1:]):
        if z<=b: k=(z-a)/(b-a); k=k*k*(3-2*k); return u+(v-u)*k
    return 2
rng=np.random.RandomState(7); nz=rng.rand(90,40)
def no(x,z):
    x/=4.5; z/=4.5; i,j=int(z)%88,int(x)%38; a,b=z%1,x%1; a=a*a*(3-2*a); b=b*b*(3-2*b)
    return (nz[i,j]*(1-b)+nz[i,j+1]*b)*(1-a)+(nz[i+1,j]*(1-b)+nz[i+1,j+1]*b)*a
def dist(x,z): return abs(x-cx(z))-larg(z)
def haut(x,z):
    k=min(1,max(0,(dist(x,z)+.5)/7)); return .55*no(x,z)+3.6*k*k*(3-2*k)+.9*k*no(x+9,z+5)
GH=np.array([[haut(i*2,j*2) for i in range(W//2+1)] for j in range(L//2+1)])
def sol(x,z):
    x=min(max(x,0),W-.01)/2; z=min(max(z,0),L-.01)/2; i,j=int(x),int(z); a,b=x-i,z-j
    return (GH[j,i]*(1-a)+GH[j,i+1]*a)*(1-b)+(GH[j+1,i]*(1-a)+GH[j+1,i+1]*a)*b
G=np.zeros((L*2,W*2),np.uint8)     # 1 = bloque la marche, 2 = bloque aussi tirs et caméra
ZZ,XX=np.mgrid[0:L*2,0:W*2]; 
for j in range(L*2):
    for i in range(W*2):
        if dist(i/2+.25,j/2+.25)>1.0: G[j,i]=1
ombres=[]
def bloque(x,z,r,v=3): G[(XX/2+.25-x)**2+(ZZ/2+.25-z)**2<r*r]|=v
def bloq_b(x,z,hw,hd,ry,v=3):
    dx,dz=XX/2+.25-x,ZZ/2+.25-z; c,k=math.cos(ry),math.sin(ry); u=dx*c-dz*k; w=dx*k+dz*c; G[(abs(u)<hw)&(abs(w)<hd)]|=v
stat=[[M() for _ in range(W//16)] for _ in range(L//16)]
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
feux=[]
# arbres
pts=[]; r=random.Random(11)
for _ in range(9000):
    x,z=r.uniform(1,W-1),r.uniform(1,L-1); d=dist(x,z)
    if z>116 and r.random()<.75: continue
    if d<1.6 or d>12: continue
    mi=2.1 if d<5 else 3.0
    if any((x-a)**2+(z-b)**2<mi*mi for a,b in pts): continue
    pts.append((x,z)); 
    if r.random()<.17: pose(r.choice(MORTS),x,z,r.uniform(0,6),r.uniform(.9,1.3))
    else: pose(r.choice(PINS),x,z,r.uniform(0,6),r.uniform(.85,1.35))
    ombres.append((x,z,1.7)); bloque(x,z,.55)
print("arbres",len(pts))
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
# sol
for j in range(L//2):
    for i in range(W//2):
        q=[(i*2,j*2+2),(i*2+2,j*2+2),(i*2+2,j*2),(i*2,j*2)]; pp=[(x,GH[z//2,x//2],z) for x,z in q]
        x,z=i*2+1,j*2+1; d=dist(x,z); pi=abs(x-cx(z))<2.1+.8*no(x*3,z*3) or z>116 and d<0 and no(x*2,z*2)>.5
        def cv(x,z):
            o=1.
            for a,b,rr in ombres:
                D=(x-a)**2+(z-b)**2
                if D<(rr*1.5)**2: o*=.62+.38*math.sqrt(D)/(rr*1.5)
            k=max(.4,o); q_=abs(x-cx(z))+1.1*(no(x*3,z*3)-.5); q_=min(1,max(0,(q_-1.3)/2.2)) if z<118 else .35+.65*no(x*2,z*2); b=tuple(u+(v-u)*q_ for u,v in zip((.47,.41,.50),(.60,.57,.68)))
            return tuple(v*k for v in b)
        cs=[cv(*w) for w in q]; te="piste" if pi else "neige"; us=[uv(te,0,0),uv(te,1,0),uv(te,1,1),uv(te,0,1)]
        S=stat[min(L//16-1,j*2//16)][i*2//16]
        nn=[np.array([-(haut(a+.5,b)-haut(a-.5,b)),1,-(haut(a,b+.5)-haut(a,b-.5))]) for a,b in q]; nn=[n/np.linalg.norm(n) for n in nn]
        for tr in((0,1,2),(0,2,3)): S.t.append(["sol",[pp[k] for k in tr],[us[k] for k in tr],[nn[k] for k in tr],[cs[k] for k in tr]])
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
for j in range(L//16):
    for i in range(W//16): ecrit("c%d_%d"%(j,i),stat[j][i])
with open(R+"/romfs/modeles.bin","wb") as f:
    f.write(struct.pack("<II",len(tab),nv))
    for n,d,k in tab: f.write(struct.pack("<16sII",n.encode(),d,k))
    f.write(buf)
with open(R+"/romfs/monde.bin","wb") as f: f.write(GH.astype("<f4").tobytes()); f.write(G.tobytes())
h="// Généré par outils/modeles.py — ne pas modifier\n#pragma once\n"
h+="#define FEU_X %.2ff\n#define FEU_Z %.2ff\n#define INDICE_X %.2ff\n#define INDICE_Z %.2ff\n#define PORTE_Z %.1ff\n"%(*feux[0],xi,zi-1.3,zp)
h+="static const float CHEMIN[161]={"+",".join("%.2ff"%cx(z) for z in range(161))+"};\n"
h+="static const float TUV[][2]={"+",".join("{%.5ff,%.5ff}"%uv(t,0,0) for t in T)+"};\nenum{"+",".join("T_"+t.upper() for t in T)+"};\n#define TUVL %.5ff\n"%(30.8/256)
open(R+"/source/genere.h","w").write(h)
# mini-carte : x inversé (le joueur regarde vers +z), nord en haut ; 2 px par unité
im=Image.new("RGBA",(128,320)); p=im.load()
for j in range(320):
    for i in range(128):
        g=G[j,i]; x,z=i/2,j/2; pc=abs(x-cx(z))<2.4
        p[127-i,319-j]=((24,9,15,255) if dist(x,z)>1 else (96,30,42,255) if g&2 else (118,58,60,255) if g else (150,136,152,255) if pc else (112,100,118,255))
im.save(R+"/gfx/carte.png")
print("sommets",nv,"tri max par bloc",max(k for n,d,k in tab if n[0]=="c" and "_" in n)//3)
for n,d,k in tab:
    if not(n[0]=="c" and "_" in n): pass
