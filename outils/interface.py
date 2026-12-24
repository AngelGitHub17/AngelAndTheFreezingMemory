#!/usr/bin/env python3
"""Logo, portraits (repris du jeu DS de DidiKaria), icône et bannière."""
import os,sys,random,math
from PIL import Image,ImageDraw,ImageFont,ImageFilter
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); P=sys.argv[1] if len(sys.argv)>1 else None
def ft(t,s): return ImageFont.truetype(f"{R}/gfx/{t}.ttf",s)
def titre(w,h,lignes):
    k=3; im=Image.new("RGBA",(w*k,h*k),(0,0,0,0))
    for txt,sz,y in lignes:
        fo=ft("cinzel",sz*k); L=fo.getlength(txt); x=(w*k-L)/2
        m=Image.new("L",im.size,0); ImageDraw.Draw(m).text((x,y*k),txt,font=fo,fill=255,anchor="ls")
        o=m.filter(ImageFilter.MaxFilter(7)); im.paste((14,3,8,255),mask=o.filter(ImageFilter.GaussianBlur(1)))
        g=Image.new("RGBA",im.size); d=ImageDraw.Draw(g); y0,y1=(y-sz*.72)*k,y*k
        for j in range(int(y0)-2,int(y1)+8):
            u=min(1,max(0,(j-y0)/(y1-y0))); a,b=((246,238,250),(214,40,58)) if sz>16 else ((226,196,206),(226,196,206))
            u=0 if u<.38 else (u-.38)/.62; d.line((0,j,w*k,j),fill=tuple(int(a[i]+(b[i]-a[i])*u) for i in range(3))+(255,))
        im.paste(g,mask=m)
        if sz>16:                                   # stalactites de glace
            r=random.Random(sz); px=m.load(); d=ImageDraw.Draw(im); X=int(x)
            while X<x+L:
                j=int(y1)+3
                if px[min(X,w*k-1),min(int(y1)-3,h*k-1)]>200: l=r.randint(4,15)*k//2; d.polygon([(X-4,y1-2),(X+4,y1-2),(X,y1+l)],fill=(196,214,248,255)); d.line((X-1,y1,X-1,y1+l//2),fill=(255,255,255,255))
                X+=r.randint(8,24)
    return im.resize((w,h),Image.LANCZOS)
logo=titre(384,120,[("Angel",50,46),("and the",15,62),("Freezing Memory",36,96)]); c=Image.new("RGBA",(384,120)); c.paste(logo); c.save(R+"/gfx/logo.png")
if P:
    s=Image.open(P).convert("RGB"); k=s.width/635; y0=510*k
    # grille : bords des cases détectés autour de la rangée « Angel (démon) »
    bg=s.getpixel((int(50*k),int(545*k))); cols=[]; x=int(50*k); mid=int(545*k)
    dif=lambda a:sum(abs(a[i]-bg[i]) for i in range(3))>30
    inn=False
    for x in range(int(53*k),s.width):
        v=any(dif(s.getpixel((x,mid+o))) for o in(-60,-30,20,60))
        if v and not inn: st=x; inn=True
        if not v and inn:
            inn=False
            if x-st>100: cols.append((st,x))
    ys=[y for y in range(int(500*k),int(600*k)) if dif(s.getpixel((cols[0][0]+6,y)))]; ya=[ys[0]]; 
    # rangée contiguë contenant mid
    y=mid
    while dif(s.getpixel((cols[0][0]+6,y))): y-=1
    y0=y+1; y=mid
    while dif(s.getpixel((cols[0][0]+6,y))): y+=1
    y1=y; print("portraits",cols,y0,y1)
    pl=Image.new("RGBA",(256,64))
    for i,cidx in enumerate((0,3,4,6)): pl.paste(s.crop((cols[cidx][0],y0,cols[cidx][1],y1)).resize((64,64),Image.LANCZOS),(i*64,0))
    pl.save(R+"/gfx/portraits.png")
# icône 48x48 et bannière 256x128
def fond(w,h):
    im=Image.new("RGBA",(w,h)); d=ImageDraw.Draw(im)
    for y in range(h): u=y/h; d.line((0,y,w,y),fill=(int(12+70*u*u),int(4+8*u),int(12+12*u),255))
    d.ellipse((w*.60,h*.06,w*.60+h*.42,h*.48),fill=(196,34,40,255)); r=random.Random(2)
    x=0
    while x<w: a=r.randint(int(h*.05),int(h*.1)); hh=r.uniform(.25,.5)*h; d.polygon([(x,h),(x+a,h-hh),(x+2*a,h)],fill=(9,5,10,255)); x+=a
    d.rectangle((0,h*.92,w,h),fill=(190,180,206,255))
    for _ in range(w//5): X,Y=r.randint(0,w),r.randint(0,h); d.point((X,Y),fill=(240,236,248,255))
    return im
ic=fond(48,48); po=Image.open(R+"/gfx/portraits.png").crop((64,0,128,64)).resize((40,40),Image.LANCZOS); ic.paste(po,(4,4)); d=ImageDraw.Draw(ic); d.rectangle((3,3,44,44),outline=(214,40,58,255)); d.rectangle((0,0,47,47),outline=(14,3,8,255)); ic.save(R+"/gfx/icon.png")
b=fond(256,128); l=titre(384,120,[("Angel",50,46),("and the",15,62),("Freezing Memory",36,96)]).resize((250,78),Image.LANCZOS); b.alpha_composite(l,(3,22)); b.save(R+"/cia/banniere.png")
