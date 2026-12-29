#!/usr/bin/env python3
"""Musiques et bruitages originaux, synthétisés de zéro. PCM16, 22050 Hz."""
import numpy as np, os
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); F=22050; rng=np.random.RandomState(3)
def f(n): return 440*2**((n-69)/12)
def boucle(L,evts,rev=2.6,mix=.28):
    N=int(L*F); b=np.zeros((2,N))
    for t,s,pan in evts:
        i=(int(t*F)+np.arange(len(s)))%N; np.add.at(b[0],i,s*np.sqrt(1-pan)); np.add.at(b[1],i,s*np.sqrt(pan))
    n=int(rev*F); out=[]
    for c in b:
        ir=rng.randn(n)*np.exp(-np.arange(n)/F*3.2/rev*2); ir=np.convolve(ir,np.ones(6)/6,'same'); ir/=np.sqrt((ir**2).sum())
        w=np.fft.irfft(np.fft.rfft(c)*np.fft.rfft(ir,N),N); out.append(c*(1-mix)+w*mix)
    return np.array(out)
def ecrit(nom,b,niv=.85):
    b=b/np.abs(b).max()*niv; (b.T*32767).astype('<i2').tofile(f"{R}/romfs/{nom}.raw")
def piano(n,d,v):
    d2=min(5,d+2.2); t=np.arange(int(d2*F))/F; fr=f(n); s=np.zeros_like(t)
    for k in range(1,12):
        fk=fr*k*np.sqrt(1+.0004*k*k)
        if fk>9500: break
        s+=np.sin(2*np.pi*fk*t+k)*(v**(.35*k))/k**1.15*np.exp(-t*(.55+.33*k)*(fr/220)**.45)
    e=np.minimum(1,t/.004)*np.where(t>d,np.exp(-(t-d)*3.5),1); m=int(.02*F); s[:m]+=rng.randn(m)*.03*v*np.linspace(1,0,m)
    return s*e*v
def cordes(n,d,v,att=.9):
    t=np.arange(int((d+1.2)*F))/F; s=np.zeros_like(t)
    for det in(-.12,.02,.13):
        fr=f(n+det*.5); vib=.0035*np.sin(2*np.pi*(5.1+det)*t)/5.1*fr
        for k in range(1,9):
            if fr*k>7000: break
            s+=np.sin(2*np.pi*(fr*k*t+vib*k)+k*det*9)/k**1.5
    return s*np.minimum(1,t/att)*np.where(t>d,np.maximum(0,1-(t-d)/1.2),1)*v
# --- scènes : piano et cordes, ré mineur (composition originale)
noire=60/66; ev=[]
prog=[(38,[62,65,69]),(36,[60,64,69]),(34,[62,65,70]),(33,[61,64,69]),(38,[62,65,69]),(43,[62,67,70]),(33,[61,67,69]),(38,[62,65,69]),
      (41,[60,65,69]),(36,[60,64,67]),(43,[62,67,70]),(38,[62,65,69]),(34,[62,65,70]),(43,[62,67,70]),(33,[62,64,69]),(33,[61,64,67])]
mel=[(74,3),(77,1),(76,2),(72,2),(74,1.5),(70,.5),(77,2),(76,4),(74,1),(77,1),(81,2),(79,1.5),(77,.5),(74,2),(73,1),(76,1),(79,2),(77,4),
     (81,2),(84,1),(81,1),(79,3),(76,1),(77,1),(74,1),(70,2),(69,4),(82,2),(81,1),(77,1),(79,2),(74,2),(76,2),(74,2),(73,3),(69,1)]
for m,(b,ac) in enumerate(prog):
    t0=m*4*noire
    for k,(n) in enumerate([b,ac[0]-12,ac[1]-12,ac[2]-12,ac[0],ac[2]-12,ac[1]-12,ac[2]-12]): ev.append((t0+k*noire/2+rng.uniform(0,.012),piano(n,noire*(2.5 if k==0 else .9),.36 if k else .5),.38+.02*k))
    if m>=4:
        for n in [b+12]+ac: ev.append((t0,cordes(n-12 if n>60 else n,4*noire,.022+.012*(m>=8)),.65 if n>60 else .35))
t=0
for n,d in mel: ev.append((t*noire+rng.uniform(0,.015),piano(n,d*noire,.72),.56)); t+=d
print("mesures",t/4); ecrit("scene",boucle(64*noire,ev,3.2,.33))
# --- jeu : ambiance sombre (40 s)
L=40; N=L*F; t=np.arange(N)/F; X=np.fft.rfft
def bruit_bande(f0,f1,seed):
    r=np.random.RandomState(seed); S=X(r.randn(N)); q=np.fft.rfftfreq(N,1/F); S*=np.exp(-((np.log(q+1)-np.log((f0*f1)**.5))/(np.log(f1/f0)/2))**2); s=np.fft.irfft(S,N); return s/s.std()
def lfo(k,p=0): return .5+.5*np.sin(2*np.pi*k*t/L+p)
def q(fr): return round(fr*L)/L
nap=np.zeros((2,N))
for c in(0,1):
    for n,a in((26,1),(33,.5),(38,.42),(41,.16),(44,.12)):
        for d in(-.25,.25+.1*c):
            fr=q(f(n)+d); 
            for k in range(1,14): nap[c]+=a*np.sin(2*np.pi*fr*k*t+k*k+c)/k**1.25*np.exp(-k*(.16+.18*lfo(2+c,n)))
    vent=bruit_bande(260,700,10+c)*lfo(3,c)*lfo(5,1)*.42+bruit_bande(900,1700,20+c)*lfo(4,c+2)**3*.16
    nap[c]=nap[c]*.5+vent
ev=[]
def metal(n,v):
    t=np.arange(int(4.5*F))/F; return sum(np.sin(2*np.pi*f(n)*r*t)*np.exp(-t*(.7+.5*i))/(i+1) for i,r in enumerate((1,2.76,5.4,1.49,8.9)))*v*np.minimum(1,t/.01)
def coeur(v): t=np.arange(int(.5*F))/F; return np.sin(2*np.pi*(42*t+9*(1-np.exp(-t*18))/6))*np.exp(-t*9)*v
for tt,n,p in((3,57,.2),(9.5,56,.8),(17,62,.3),(23,50,.7),(29.5,57,.75),(35,68,.25)): ev.append((tt,metal(n,.28),p))
for i in range(10): ev+= [(i*4,coeur(1.5),.5),(i*4+.42,coeur(1.),.5)]
for tt,n in((6,62),(6,63),(20,65),(20,62),(32,68),(32,62)): ev.append((tt,cordes(n+12,4,.03,2.5),.5))
ecrit("jeu",nap*.55+boucle(L,ev,3.5,.5)[:,:N],.8)
# --- combat : couche de tension, même durée (90 bpm = 60 temps)
def tambour(v,fr=70):
    t=np.arange(int(.7*F))/F; return (np.sin(2*np.pi*(fr*t+fr*.12*(1-np.exp(-t*25))))*np.exp(-t*7)+rng.randn(len(t))*np.exp(-t*45)*.35)*v
def staccato(n,v):
    t=np.arange(int(.22*F))/F; return sum(np.sin(2*np.pi*f(n)*k*t)/k for k in range(1,12))*np.exp(-t*13)*np.minimum(1,t/.006)*v
ev=[]; T=2/3
for b in range(60):
    m=(b//4)%4
    if b%4 in(0,3): ev.append((b*T,tambour(1.),.5))
    if b%4==1: ev.append((b*T+T/2,tambour(.65,95),.35))
    if b%8==7: ev+= [(b*T+T*k/4,tambour(.4+.1*k,110),.65) for k in range(4)]
    for k in range(4): ev.append((b*T+k*T/4,staccato([38,41,36,37][m]+(12 if k==2 else 0)+(1 if k==3 and b%4==3 else 0),.30 if k else .42),.4 if k%2 else .6))
    if b%16==0: ev+= [(b*T,cordes(n,7,.10,3),p) for n,p in((50,.3),(56,.7),(62,.5))]
ecrit("combat",boucle(L,ev,1.6,.22),.8)
# --- bruitages (mono)
def T_(d): return np.arange(int(d*F))/F
def sfx(nom,s,v=.9): s=s/np.abs(s).max()*v; (np.append(s*np.minimum(1,np.arange(len(s))[::-1]/60),0)*32767).astype('<i2').tofile(f"{R}/romfs/{nom}.raw")
def filtre(s,a): 
    o=np.zeros_like(s); y=0.
    for i,x in enumerate(s): y+=a[i]*(x-y); o[i]=y
    return o
t=T_(.24); n=rng.randn(len(t)); e=np.sin(np.pi*np.clip(t/.22,0,1))**1.5; sfx("s_epee",(filtre(n,.12+.6*e)-filtre(n,.05+0*e))*e+.07*np.sin(2*np.pi*(2100*t+900*t*t))*e,.6)
t=T_(.28); sfx("s_touche",np.sin(2*np.pi*(150*t-170*t*t))*np.exp(-t*16)+rng.randn(len(t))*np.exp(-t*38)*.9+.25*np.sin(2*np.pi*1900*t)*np.exp(-t*25))
t=T_(.5); sfx("s_tir",filtre(rng.randn(len(t)),np.maximum(.05,np.exp(-t*14)))*np.exp(-t*9)*2+np.sin(2*np.pi*(90*t))*np.exp(-t*18)*.8)
t=T_(.45); sfx("s_fusil",filtre(rng.randn(len(t)),np.maximum(.03,.6*np.exp(-t*16)))*np.exp(-t*8)*2+np.sin(2*np.pi*(70*t))*np.exp(-t*14),.8)
t=T_(1.3); sfx("s_cristal",sum(np.sin(2*np.pi*f(n)*t)*np.exp(-np.maximum(0,t-i*.07)*4)*(t>i*.07) for i,n in enumerate((86,93,98,101,105))),.5)
t=T_(.16); sfx("s_pas",filtre(rng.randn(len(t)),.25+0*t)*np.exp(-t*24)*(1+.8*np.sin(2*np.pi*60*t)),.35)
t=T_(1.1); sfx("s_feu",filtre(rng.randn(len(t)),.08+.35*np.exp(-t*4))*np.minimum(1,t/.05)*np.exp(-t*3)+.3*np.sin(2*np.pi*(120*t+60*t*t))*np.exp(-t*5),.8)
t=T_(1.6); s=filtre(rng.randn(len(t)),.05+0*t)*2*np.exp(-t*2)
for _ in range(26):
    i=int(rng.uniform(0,1.1)*F); m=int(.18*F); u=np.arange(m)/F; s[i:i+m]+=np.sin(2*np.pi*rng.uniform(1500,5200)*u)*np.exp(-u*28)*rng.uniform(.3,1)
sfx("s_glace",s,.85)
t=T_(1.2); sfx("s_niveau",sum((np.sin(2*np.pi*f(n)*t)+.4*np.sin(4*np.pi*f(n)*t))*np.exp(-np.maximum(0,t-i*.11)*4)*(t>i*.11) for i,n in enumerate((62,65,69,74))),.6)
t=T_(.06); sfx("s_bip",np.sign(np.sin(2*np.pi*620*t))*np.exp(-t*40),.22)
t=T_(.35); sfx("s_mal",np.sin(2*np.pi*(260*t-260*t*t))*np.exp(-t*9)+rng.randn(len(t))*np.exp(-t*30)*.5,.8)
t=T_(.3); sfx("s_piece",np.sin(2*np.pi*np.where(t<.07,f(83),f(88))*t)*np.exp(-t*10),.4)
t=T_(.9); sfx("s_impact",np.sin(2*np.pi*(55*t-12*t*t))*np.exp(-t*5)+filtre(rng.randn(len(t)),.12+0*t)*np.exp(-t*7)*1.5,.95)
def cl(n,d,v): # cloche : partiels inharmoniques
    t=T_(d); return sum(a*np.sin(2*np.pi*f(n)*k*t)*np.exp(-t*(1.2+k*.9)/d*1.6) for k,a in((.5,.5),(1,1),(1.19,.55),(1.5,.35),(2,.6),(2.74,.3),(4.1,.15)))*np.minimum(1,t/.002)
for i,n in enumerate((69,72,76,81)): sfx("s_cl%d"%i,cl(n,1.5,1),.75)
sfx("s_bourdon",cl(45,3.2,1),.9)
t=T_(.8); sfx("s_rate",sum(np.sin(2*np.pi*f(n)*t)*np.exp(-np.maximum(0,t-i*.2)*5)*(t>i*.2) for i,n in enumerate((52,46))),.6)
# rafale de vent : bruit filtré qui monte puis retombe
t=T_(3.0); r_=np.random.RandomState(12).randn(len(t)); k_=np.ones(26)/26; b_=np.convolve(np.convolve(r_,k_,"same"),k_,"same"); b_/=abs(b_).max()
sfx("s_vent",b_*np.sin(np.pi*t/3.0)**1.2*(.75+.25*np.sin(2*np.pi*.9*t)),.8)
