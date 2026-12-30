// Angel and the Freezing Memory (Nintendo 3DS)
// Jeu et univers : DidiKaria. Moteur : citro3d / citro2d.
#include <3ds.h>
#include "maj.h"   // données : la mise à jour installée d'abord, le jeu de base ensuite
#ifndef VERSION
#define VERSION "?"
#endif
#include <citro3d.h>
#include <citro2d.h>
#include <tex3ds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>
#include <stddef.h>
#include <sys/stat.h>
#include "genere.h"

#define PI 3.14159265f
#define W 64
#define L 160
#define FOND 0xFF150C3Du              // couleur du brouillard (ABGR)
#define DTF (GX_TRANSFER_FLIP_VERT(0)|GX_TRANSFER_OUT_TILED(0)|GX_TRANSFER_RAW_COPY(0)|GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8)|GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8)|GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO))
static inline float clampf(float v,float a,float b){return v<a?a:v>b?b:v;}
static inline float lerp(float a,float b,float t){return a+(b-a)*t;}
static float angd(float a,float b){float d=fmodf(b-a+PI,2*PI);if(d<0)d+=2*PI;return d-PI;}
static float hasard(float a,float b){return a+(b-a)*(rand()/(float)RAND_MAX);}

// ------------------------------------------------------------------ journal (mode test)
#ifdef AUTOTEST
static FILE*jl; static void J(const char*f,...){va_list a;va_start(a,f);if(jl){vfprintf(jl,f,a);fputc('\n',jl);fflush(jl);}va_end(a);}
#else
#define J(...) ((void)0)
#endif

// ------------------------------------------------------------------ ressources
typedef struct{float p[3],t[2],n[3];u8 c[4];}Som;
typedef struct{char nom[16];u32 d,n;}Modele;
static Modele*mods;static u32 nmods;static Som*vbo,*vz;static struct{u32 d,n;}bloc[L/16][W/16];static u32 vzMax;
static int zone;static bool aCloche;   // le Sonneur porte une cloche, les autres un marteau
// nuit de l'explosion : même décor que l'été (zone 2), mais on se bat. 0 cloche, 1 porte, 2 explosion
static struct{bool on;int e,v;float t,cz;}Nu;   // cz : position du commandant Morozov, qui s'éloigne après avoir parlé
#define ETE (zone==2&&!Nu.on)
#define VIL (zone==1||zone==2)   // le village, au présent ou en souvenir
#define FLE (zone==3)            // le fleuve gelé
// fleuve : e 0 la rive, 1 tireur inconnu, 2 Ghost est là (écluse fermée), 3 écluse ouverte, 4 Foreur battu
static struct{int e,cib,giv,vu;float craq,trou[4][3],sx,sz,msg,tir,ouch;}Fl;
#define BAS (zone==4)            // la base de l'armée
// base : e 0 cour et baraquements, 1 grille du commandement ouverte, 2 combat contre Morozov, 3 il est battu ; ph phase du combat
static struct{int e,pro,cel,ph,v,ch;float vu,al,h,t,mt,mo[4][3],msg,fa,mx,mz;}Ba;
#define FAU (zone==5)            // les faubourgs de Stalingrad
// faubourgs : e 0 la rue et le tramway, 1 le tramway est parti, 2 combat contre le Blindé, 3 il est détruit ; feu : barils allumés ; lam : lampes du tramway
static struct{int e,feu,lam,vag;float t,v,froid,dz,tr,man[3],tir,sol_;int raf;bool abri;}Fa;
#define USI (zone==6)            // l'usine de Stalingrad
// usine : e 0 presses et fonderie, 1 porte ouverte, 2 combat contre le Colosse, 3 il est arrêté ; van : sens des trois vannes ; co : coulée (1 elle avance, 2 bon moule, 3 débordement)
static struct{int e,van,co,rate,arr[9];float h,fl,t,man[7],cu[3],ve[3],sol_;}Us;
static const float PDX[3]={-5,0,5},PRZ[3]={22,33,44};
static float prH(int k,int j,float*ph){float p=fmodf(Us.h/3.6f+j*.37f+k*.21f,1),h=p<.52f?2.9f:p<.60f?2.9f+.05f*sinf(Us.h*70):p<.64f?2.9f*(1-(p-.60f)/.04f):p<.76f?0:2.9f*(p-.76f)/.24f;if(ph)*ph=p;return h;}
#define TIREUR(e) ((e)->type==1||((e)->type==3&&Ba.ph==2))
static struct{int f[3],sel,fleur;float rouge,orange,note;int quoi;}Po;   // fioles de Ghost : rouge force, orange protection, vert soin
static struct{bool on;float a,p;}Vi;                                      // visée à la lunette
static struct{float a[3],b[3],t;}Tr[6];                                   // traînées de ses balles
static bool voit(float x,float z,float X,float Z);
static float GH[L/2+1][W/2+1];static u8 G[L*2][W*2];
static C3D_Tex atlas;static C2D_SpriteSheet shLogo,shPort,shCarte;static C2D_Font police;static C2D_TextBuf tbuf;
static int M(const char*n){for(u32 i=0;i<nmods;i++)if(!strncmp(mods[i].nom,n,16))return i;J("modele absent %s",n);return 0;}
static void*lire(const char*nom,u32*t,bool lin){FILE*f=majOuvrir(nom);if(!f){J("absent %s",nom);if(t)*t=0;return NULL;}setvbuf(f,NULL,_IONBF,0);   // sans tampon : un seul grand accès à la carte SD au lieu de milliers de petits
	fseek(f,0,SEEK_END);u32 n=ftell(f);rewind(f);void*b=lin?linearAlloc(n):malloc(n+1);if(b){fread(b,1,n,f);if(!lin)((char*)b)[n]=0;}else J("memoire %s",nom);fclose(f);if(t)*t=n;return b;}
static float sol(float x,float z){x=clampf(x,0,W-.01f)/2;z=clampf(z,0,L-.01f)/2;int i=x,j=z;float a=x-i,b=z-j;
	return (GH[j][i]*(1-a)+GH[j][i+1]*a)*(1-b)+(GH[j+1][i]*(1-a)+GH[j+1][i+1]*a)*b;}
static u8 case_(float x,float z){int i=x*2,j=z*2;if(x<0||z<0||i>=W*2||j>=L*2)return 3;return G[j][i];}
static bool libre(float x,float z,float r){for(int a=0;a<8;a++)if(case_(x+r*sinf(a*PI/4),z+r*cosf(a*PI/4))&1)return false;return true;}
static void glisse(float*x,float*z,float dx,float dz,float r){if(libre(*x+dx,*z,r))*x+=dx;if(libre(*x,*z+dz,r))*z+=dz;}

// ------------------------------------------------------------------ son
static bool sonOK;static ndspWaveBuf wb[24];
enum{S_EPEE,S_TOUCHE,S_TIR,S_FUSIL,S_CRISTAL,S_PAS,S_FEU,S_GLACE,S_NIVEAU,S_BIP,S_MAL,S_PIECE,S_IMPACT,S_RATE,S_CL0,S_CL1,S_CL2,S_CL3,S_BOURDON,S_VENT,NS};
static const char*SN[NS]={"s_epee","s_touche","s_tir","s_fusil","s_cristal","s_pas","s_feu","s_glace","s_niveau","s_bip","s_mal","s_piece","s_impact","s_rate","s_cl0","s_cl1","s_cl2","s_cl3","s_bourdon","s_vent"};
static s16*sd[NS];static u32 sn[NS];static float volM[3],volC[3];
static void volume(int c,float g,float d){float m[12]={0};m[0]=g;m[1]=d;ndspChnSetMix(c,m);}
static void sonInit(void){
	if(R_FAILED(ndspInit()))return; sonOK=true;ndspSetOutputMode(NDSP_OUTPUT_STEREO);
	const char*mu[3]={"jeu.raw","combat.raw","scene.raw"};
	for(int i=0;i<3;i++){u32 t;void*b=lire(mu[i],&t,true);if(!b)continue;ndspChnReset(i);ndspChnSetInterp(i,NDSP_INTERP_LINEAR);ndspChnSetRate(i,22050);ndspChnSetFormat(i,NDSP_FORMAT_STEREO_PCM16);volume(i,0,0);
		wb[i].data_vaddr=b;wb[i].nsamples=t/4;wb[i].looping=true;DSP_FlushDataCache(b,t);ndspChnWaveBufAdd(i,&wb[i]);}
	for(int i=0;i<NS;i++){char n[24];snprintf(n,24,"%s.raw",SN[i]);sd[i]=lire(n,&sn[i],true);if(sd[i])DSP_FlushDataCache(sd[i],sn[i]);}
}
static void son(int s,float v){static int c=0;if(!sonOK||!sd[s])return;int k=3+c;c=(c+1)%12;ndspChnWaveBufClear(k);ndspChnReset(k);ndspChnSetInterp(k,NDSP_INTERP_LINEAR);ndspChnSetRate(k,22050*(s>=S_CL0?1:hasard(.95f,1.06f)));ndspChnSetFormat(k,NDSP_FORMAT_MONO_PCM16);volume(k,v,v);
	memset(&wb[k],0,sizeof wb[k]);wb[k].data_vaddr=sd[s];wb[k].nsamples=sn[s]/2;ndspChnWaveBufAdd(k,&wb[k]);}
static void sonMaj(float dt){if(!sonOK)return;for(int i=0;i<3;i++){volM[i]+=clampf(volC[i]-volM[i],-dt*.7f,dt*.7f);volume(i,volM[i],volM[i]);}}

// ------------------------------------------------------------------ rendu 3D
static DVLB_s*dvlb;static shaderProgram_s prog;static int uVp,uMdl,uLdir,uAmb,uDif,uLpos,uLcol,uTei,uPlus,uFog;
static C3D_RenderTarget*tG,*tD,*tB;static C3D_Mtx VP;static Som*dyn[2];static int dynN,dynB;
#define DYNMAX 5400
static void cullN(void){C3D_CullFace(GPU_CULL_BACK_CCW);}
static void etat3D(void){
	C3D_BindProgram(&prog);
	C3D_AttrInfo*a=C3D_GetAttrInfo();AttrInfo_Init(a);AttrInfo_AddLoader(a,0,GPU_FLOAT,3);AttrInfo_AddLoader(a,1,GPU_FLOAT,2);AttrInfo_AddLoader(a,2,GPU_FLOAT,3);AttrInfo_AddLoader(a,3,GPU_UNSIGNED_BYTE,4);
	C3D_BufInfo*b=C3D_GetBufInfo();BufInfo_Init(b);BufInfo_Add(b,vbo,sizeof(Som),4,0x3210);
	C3D_TexBind(0,&atlas);
	for(int i=0;i<6;i++)C3D_TexEnvInit(C3D_GetTexEnv(i));
	C3D_TexEnv*e=C3D_GetTexEnv(0);C3D_TexEnvSrc(e,C3D_RGB,GPU_TEXTURE0,GPU_PRIMARY_COLOR,0);C3D_TexEnvFunc(e,C3D_RGB,GPU_MODULATE);C3D_TexEnvSrc(e,C3D_Alpha,GPU_TEXTURE0,GPU_PRIMARY_COLOR,0);C3D_TexEnvFunc(e,C3D_Alpha,GPU_REPLACE);
	e=C3D_GetTexEnv(1);C3D_TexEnvSrc(e,C3D_RGB,GPU_CONSTANT,GPU_PREVIOUS,GPU_PRIMARY_COLOR);C3D_TexEnvOpRgb(e,GPU_TEVOP_RGB_SRC_COLOR,GPU_TEVOP_RGB_SRC_COLOR,GPU_TEVOP_RGB_SRC_ALPHA);C3D_TexEnvFunc(e,C3D_RGB,GPU_INTERPOLATE);
	C3D_TexEnvSrc(e,C3D_Alpha,GPU_PREVIOUS,0,0);C3D_TexEnvFunc(e,C3D_Alpha,GPU_REPLACE);C3D_TexEnvColor(e,ETE?0xFF5C84B2u:FOND);
	C3D_DepthTest(true,GPU_GREATER,GPU_WRITE_ALL);cullN();C3D_AlphaTest(true,GPU_GREATER,100);
	C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_ONE,GPU_ZERO,GPU_ONE,GPU_ZERO);
}
static void etatAlpha(bool add){ // particules : alpha = texture × sommet
	C3D_TexEnv*e=C3D_GetTexEnv(0);C3D_TexEnvFunc(e,C3D_Alpha,GPU_MODULATE);C3D_TexEnvInit(C3D_GetTexEnv(1));
	C3D_FVUnifSet(GPU_VERTEX_SHADER,uFog,0,0,0,1);C3D_DepthTest(true,GPU_GREATER,GPU_WRITE_COLOR);C3D_AlphaTest(true,GPU_GREATER,3);C3D_CullFace(GPU_CULL_NONE);
	C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_SRC_ALPHA,add?GPU_ONE:GPU_ONE_MINUS_SRC_ALPHA,GPU_ONE,GPU_ONE);
}
static void teinte(float r,float g,float b,float ar,float ag,float ab){C3D_FVUnifSet(GPU_VERTEX_SHADER,uTei,r,g,b,1);C3D_FVUnifSet(GPU_VERTEX_SHADER,uPlus,ar,ag,ab,0);}
static float nuitA=1;
static void lumiere(bool plein){if(!plein&&ETE){C3D_FVUnifSet(GPU_VERTEX_SHADER,uAmb,.80f,.72f,.62f,0);C3D_FVUnifSet(GPU_VERTEX_SHADER,uDif,.52f,.45f,.32f,0);return;}if(plein){C3D_FVUnifSet(GPU_VERTEX_SHADER,uAmb,1,1,1,0);C3D_FVUnifSet(GPU_VERTEX_SHADER,uDif,0,0,0,0);}
	else if(USI){C3D_FVUnifSet(GPU_VERTEX_SHADER,uAmb,.56f,.42f,.42f,0);C3D_FVUnifSet(GPU_VERTEX_SHADER,uDif,.60f,.42f,.36f,0);}
	else{C3D_FVUnifSet(GPU_VERTEX_SHADER,uAmb,.56f*nuitA,.50f*nuitA,.62f*nuitA,0);C3D_FVUnifSet(GPU_VERTEX_SHADER,uDif,.62f,.52f,.56f,0);}}
static void dess(int m,const C3D_Mtx*x){C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,uMdl,x);C3D_DrawArrays(GPU_TRIANGLES,mods[m].d,mods[m].n);}
static C3D_Mtx at(float x,float y,float z,float ry,float s){C3D_Mtx m;Mtx_Identity(&m);Mtx_Translate(&m,x,y,z,true);Mtx_RotateY(&m,ry,true);Mtx_Scale(&m,s,s,s);return m;}
static C3D_Mtx fils(const C3D_Mtx*p,float x,float y,float z,float rx,float ry,float rz){C3D_Mtx m=*p;Mtx_Translate(&m,x,y,z,true);if(ry)Mtx_RotateY(&m,ry,true);if(rx)Mtx_RotateX(&m,rx,true);if(rz)Mtx_RotateZ(&m,rz,true);return m;}

// ------------------------------------------------------------------ personnages articulés
typedef struct{float bas,tx,ty,tz,hx,hy,ap[2],ar[2],ae[2],lp[2],lk[2],pg[2];}Pose;   // [0] gauche (+x), [1] droite
typedef struct{int torse,tete,bras,avant,cuisse,tibia,pan,cote;}Corps;
static struct{int qui;float a;bool vu;}GA;static struct{float s,n,min,l;}IP[2];   // galerie ; images/s sans et avec relief
static int mFusilG,mBoucl,mProj,mGril,mBlin,mTour,mTram,mArmo,mMane,mPres,mCuve;static Corps cCol,cHab,cInc,cMoro,cVera,cElior,cHotel,cGhost,cAngel,cSold,cFus,cLourd;static int mEpee,mPisto,mFusil,mSabre,mMarteau,mCrist,mMem,mBras[3],mFlam,mBatt,mGel,mArc,mOmbre,mPiece,mCiel,mVille,mCloche,mBourdon,mMasse,mEclat,mCoffre,mTar,mVer,mGiv;
static Corps corps(const char*p){char b[20];Corps c;
#define X(f,n) snprintf(b,20,"%s_" n,p);c.f=M(b)
	X(torse,"torse");X(tete,"tete");X(bras,"bras");X(avant,"avant");X(cuisse,"cuisse");X(tibia,"tibia");X(pan,"pan");
#undef X
	c.cote=!strcmp(p,"a")?M("a_cote"):-1;return c;}
static void mele(Pose*a,const Pose*b,float k){float*x=(float*)a;const float*y=(const float*)b;for(u32 i=0;i<sizeof(Pose)/4;i++)x[i]+=(y[i]-x[i])*k;}
static void course(Pose*p,float ph,float v){ // cycle de marche/course, v 0..1
	float s=sinf(ph),c=cosf(ph);p->bas=-.03f-.05f*v*fabsf(c);p->tx=.05f+.20f*v;p->ty=.12f*v*s;p->hx=-.12f*v;
	p->lp[0]=s*(.35f+.5f*v);p->lp[1]=-s*(.35f+.5f*v);p->lk[0]=.15f+(.3f+.9f*v)*fmaxf(0,c);p->lk[1]=.15f+(.3f+.9f*v)*fmaxf(0,-c);
	p->ap[0]=-s*(.3f+.45f*v);p->ap[1]=s*(.3f+.45f*v);p->ae[0]=p->ae[1]=.35f+.6f*v;p->ar[0]=p->ar[1]=.16f;}
static void dessPerso(const Corps*c,const C3D_Mtx*base,const Pose*p,float voile,int arme,bool pistolet){
	C3D_Mtx h=fils(base,0,.92f+p->bas,0,0,0,0),t=fils(&h,0,0,0,p->tx,p->ty,p->tz),m;
	dess(c->torse,&t);m=fils(&t,0,.58f,0,p->hx,p->hy,0);dess(c->tete,&m);
	float lm=fmaxf(p->lp[0],p->lp[1]),ln=fminf(p->lp[0],p->lp[1]);
	if(c->cote>=0){m=fils(&h,0,.0f,-.085f,fmaxf(.06f,-ln*.75f)+voile,p->ty*.5f,0);dess(c->pan,&m);
		for(int i=0;i<2;i++){m=fils(&h,i?-.135f:.115f,-.01f,.06f,-fmaxf(0,p->lp[i])*.75f+voile*.6f,p->ty*.5f,i?-.10f:.10f);dess(c->cote,&m);}
	}else{m=fils(&h,0,.0f,0,(-(lm+ln)*.5f)+voile*.5f,0,0);Mtx_Scale(&m,1,1,1+.55f*fmaxf(lm,-ln));dess(c->pan,&m);}
	for(int i=0;i<2;i++){float s=i?-1:1;
		m=fils(&h,s*.095f,0,0,-p->lp[i],0,0);dess(c->cuisse,&m);m=fils(&m,0,-.44f,0,p->lk[i],0,0);dess(c->tibia,&m);
		m=fils(&t,s*(c==&cLourd?.31f:.25f),.49f,0,-p->ap[i],0,s*p->ar[i]);dess(c->bras,&m);m=fils(&m,0,-.28f,0,-p->ae[i],0,0);dess(c->avant,&m);
		if(arme==1){m=fils(&m,0,-.31f,.01f,p->pg[i],0,0);if(i&&pistolet){m=fils(&m,0,0,.02f,-p->pg[i],0,0);dess(mPisto,&m);}else dess(mEpee,&m);}
		if(i&&arme==2){m=fils(&m,0,-.31f,.01f,p->pg[i],0,0);dess(mSabre,&m);}
		if(i&&arme==4){m=fils(&m,0,-.31f,.01f,p->pg[i],0,0);dess(FLE?mTar:aCloche?mMasse:mMarteau,&m);}
	}
	if(arme==6){m=fils(&t,-.30f,.20f,.36f,-1.45f,0,0);dess(mFusilG,&m);}
	if(arme==3||arme==5){m=fils(&t,-.14f,.36f,.20f,p->pg[1],0,0);dess(arme==5?mFusilG:mFusil,&m);}
}

// ------------------------------------------------------------------ état du jeu
enum{TITRE,JEU,PAUSE,MORT,FLASH,FIN,GALERIE};static int etat=TITRE;static float tEtat,temps,tJeu;
enum{A_LIBRE,A_COUP,A_TIR,A_ESQ,A_CRI,A_MAL,A_MORT,A_TELE,A_OBS,A_VISEE,A_POT};
static struct{float x,z,a,vx,vz,pv,pvm,cri,t,ph,inv,rech,flash,voile;int act,combo,mun,niv,xp,pieces,tues,qui;bool suite,fait;Pose p;}J1;
enum{E_VEILLE,E_CHASSE,E_VISE,E_FRAPPE,E_REPOS,E_MAL,E_MORT,E_RIEN,E_RONDE};   // E_RONDE : patrouille du souvenir
typedef struct{float x,z,a,pv,pvm,t,ph,flash,kx,kz,dort,x0,z0,marq;int type,e,att;bool fait;Pose p;}Ennemi;   // type 0 sabre, 1 fusil, 2 lourd
#define NE 20
static Ennemi en[NE];static const struct{float dx,z;int t;}DEPS[7][NE]={{{0,32,0},{1.5f,41,1},{-3,53,0},{3.5f,57,1},{-5.5f,62,1},{2.5f,66,0},{-1,80,1},{1.5f,83,0},{-5,121,1},{5,124,1},{0,126,0},{-3,130,0},{0,142,2},{99,0,0},{99,0,0},{99,0,0},{99,0,0},{99,0,0},{99,0,0},{99,0,0}},
	{{0,24,0},{2,36,1},{-3,38,0},{-6,63,1},{5,67,0},{1,79,1},{-1,85,0},{2,87,0},{-3,130,1},{3,133,0},{0,136,1},{99,0,0},
	 {99,112,2},{99,0,0},{99,0,0},{99,0,0},{99,0,0},{99,0,0},{99,0,0},{99,0,0}},
	{{0}},   // zone 2 : le souvenir a ses propres rondes
	{{0,15,0},{3,23,1},{-3,25,0},{-4,65,0},{3,66,1},{-1,72,0},{6,75,1},{-4,102,1},{4,103,1},{1,106,0},{-2,111,0},{99,0,0},
	 {99,0,2},{99,0,0},{99,0,0},{99,0,0},{99,0,0},{99,0,0},{99,0,0},{99,0,0}},
	{{3,15,0},{6,33,1},{-5,38,0},{7,51,1},{-3,57,0},{-6,73,0},{-6,79,1},{5,83,0},{6,88,1},{-5,90,0},{-6,96,1},{1,98,0},
	 {99,0,2},{99,0,0},{99,0,0},{99,0,0},{99,0,0},{99,0,0},{99,0,0},{99,0,0}},
	{{2,21,0},{-3,31,1},{4,34,0},{-2,45,0},{3,51,1},{-4,60,0},{3,65,1},{-6,85,0},{7,89,1},{-3,96,0},{6,101,1},{99,0,0},
	 {99,0,0},{99,0,0},{99,0,0},{99,0,0},{99,0,0},{99,0,0},{99,0,0},{99,0,0}},
	{{3,14,0},{-5,27,0},{4,28,1},{0,39,0},{6,38,1},{0,55,2},{-6,63,1},{6,71,0},{0,81,0},{-9,90,1},{6,95,0},{99,0,0},
	 {99,0,0},{99,0,0},{99,0,0},{99,0,0},{99,0,0},{99,0,0},{99,0,0},{99,0,0}}};
#define DEP DEPS[zone]
typedef struct{float x,y,z,vx,vz,t,deg;bool moi;}Balle;static Balle ba[32];
typedef struct{float x,y,z,vx,vy,vz,t,d,s,g;u8 c[4];int tx;bool add;}Part;static Part pa[260];
typedef struct{float x,y,z,vy,t;}Piece;static Piece pi_[24];
typedef struct{float x,y,z,t;int v;u32 c;}Nombre;static Nombre no[12];
static struct{int suite;bool feu[3],lu,ouvert,vuPorte,vuLourd,fini;float gel,angle,refus;bool elior,ghost;float tE;}Q;
// village : étape 0 trouver Vera, 1 cloches, 2 le Sonneur, 3 retourner voir Vera, 4 sortie ouverte,
// puis après le souvenir : 5 fouiller la caisse, 6 embuscade, 7 choix,
// 8 route du fleuve, puis la nuit de l'explosion, 9 dernier combat, 10 fin ; ecl bits 8/9 : vérité dite / silence
static struct{int etape,ronde,pos,phase,seq[5],ecl;float t,br[4],bb,porte;bool vague;}V;
// souvenir (zone 2) : Angel seul, en reconnaissance ; m = points observés (bits 0-3) et Vera (bit 4)
static struct{float t,cd,msg;}Cf;   // protection d'Elior quand il fait confiance à Angel
static struct{bool on;int sel;}Ch;   // choix de dialogue
static int lod;static float lente;    // allègement automatique de l'affichage
#define COFX CHEMINS[1][150]
#define COFZ 150.f
static struct{int m,quoi;float vu,alerte,grace;}So;
static const float FNX[6]={-6,7,-9,9,-7,5},FNZ[6]={26,42,60,74,92,121};   // incendies
#define NR 7
static const float RON[NR][4]={{-4,22,4,31},{-9,49,7,49},{6,67,-8,67},{-4,79,4,89},{-7,97,8,99},{8,119,-7,115},{-3,133,4,126}};   // dx,z -> dx,z
static float obsX(int i){return i==0?CHEMINS[2][56]+1.3f:i==1?BOUR_X+3.3f:i==2?CHEMINS[2][127]-4.6f:CHEMINS[2][142];}
static float obsZ(int i){static const float z[4]={56,BOUR_Z,126,142.5f};return z[i];}
// équipe : 0 Angel, 1 Elior, 2 Ghost ; J1 est le personnage contrôlé, Cos[] ceux qui l'accompagnent (Co : celui en cours)
static struct{float pv,pvm,cri,rech,ko;int mun;}St[3];static int tenueE;static float toast;
typedef struct{bool la,fait;float x,z,a,ph,t,cd,voile,loin,flash;int act,cib,qui;Pose p;}Comp;static Comp Cos[2];static int ci;
#define Co Cos[ci]
static const char*NOM[3]={"Angel","Elior","Ghost"};static const int MUN[3]={6,6,4};static const float TA[3]={1,.964f,.933f};static const u32 COUL[3]={0xFF4060FF,0x40FF90FF,0xFFC850FF};
static const Corps*corpsDe(int q){return q==2?&cGhost:q?(tenueE?&cHotel:&cElior):&cAngel;}
static void equipe(bool el,bool gh){if(J1.qui){St[J1.qui].pv=J1.pv;J1.qui=0;}Cos[0].qui=1;Cos[1].qui=2;Cos[0].la=el;Cos[1].la=gh;Vi.on=false;}   // Angel devant, les autres derrière
static const float BX[3]={36.6f,27.2f,32.f},BZ[3]={99.f,100.5f,104.5f};       // cercle, triangle, carré (ordre à trouver)
#define MEMX 32.f
#define MEMZ 147.f
static struct{float a,p,x,y,z,sec,d,ox,oz,vise;}cam;static bool plan,planM;   // plan de cinéma sur Morozov, à la porte
static float arret,repX,repZ;static int inter;static float ondeT,ondeX,ondeZ;
static int xpMax(void){return 40+J1.niv*30;}
#define DIT (V.ecl>>8&1)
#define TAIT (V.ecl>>9&1)
static float force(void){return (1+.16f*(J1.niv-1))*(TAIT&&!J1.qui&&J1.pv<J1.pvm*.5f?1.35f:1)*(Po.rouge>0?1.4f:1);}

static void part(float x,float y,float z,float vx,float vy,float vz,float d,float s,float g,u32 c,int tx,bool add){static int k;Part*p=&pa[k];k=(k+1)%260;*p=(Part){x,y,z,vx,vy,vz,0,d,s,g,{c>>24,c>>16,c>>8,c},tx,add};}
static void gerbe(float x,float y,float z,int n,float v,float s,u32 c,bool add){for(int i=0;i<n;i++){float a=hasard(0,2*PI),e=hasard(.2f,1);part(x,y,z,sinf(a)*v*e,hasard(.2f,1.1f)*v,cosf(a)*v*e,hasard(.3f,.7f),s*hasard(.6f,1.3f),-7,c,add?T_HALO:T_BLANC,add);}}
static void nombre(float x,float y,float z,int v,u32 c){static int k;no[k]=(Nombre){x,y,z,.8f,v,c};k=(k+1)%12;}

// ------------------------------------------------------------------ dialogues
static char*textes;static struct{const char*p;char qui[24],t[256];int hum,n;float a;bool on;void(*fin)(void);}D;
static bool dlgLigne(void){
	while(D.p&&*D.p){const char*e=strchr(D.p,'\n');int n=e?e-D.p:(int)strlen(D.p);const char*l=D.p;D.p=e?e+1:l+n;
		if(n>0&&l[n-1]=='\r')n--;if(!n||*l=='#')continue;if(*l=='[')break;
		const char*b=memchr(l,'|',n);if(!b||b+2>=l+n)continue;int q=b-l;if(q>23)q=23;memcpy(D.qui,l,q);D.qui[q]=0;D.hum=b[1]-'0';const char*t=b+3;int m=l+n-t;if(m>255)m=255;memcpy(D.t,t,m);D.t[m]=0;D.n=m;D.a=0;return true;}
	return false;}
static void dlg(const char*s,void(*fin)(void)){char k[32];snprintf(k,32,"\n[%s]",s);const char*p=textes?strstr(textes,k):NULL;D.fin=fin;D.p=p?p+strlen(k):NULL;D.on=dlgLigne();if(D.on){Vi.on=false;if(J1.act==A_VISEE)J1.act=A_LIBRE;}J("dialogue %s %d",s,D.on);if(!D.on&&fin)fin();}
static void dlgSuite(void){if(D.a<D.n){D.a=D.n;return;}son(S_BIP,.6f);if(!dlgLigne()){D.on=false;if(D.fin)D.fin();}}

// ------------------------------------------------------------------ mise en place
#define PORTE_Z PORTES_Z[zone]
#define PORTE_X PORTES_X[zone]
static void porteG(bool b){int c=PORTE_X*2;for(int j=PORTE_Z*2-1;j<(int)(PORTE_Z*2)+1;j++)for(int i=c-5;i<c+5;i++)G[j][i]=b?3:0;}
static void attente(void);static u32 msLieu;
static void chargeZone(int z){attente();u64 t0=svcGetSystemTick();zone=z;char n[32];snprintf(n,32,"zone%d.bin",z);FILE*f=majOuvrir(n);if(!f){J("zone absente");return;}setvbuf(f,NULL,_IONBF,0);u32 nv;fread(&nv,4,1,f);fread(bloc,1,sizeof bloc,f);fread(GH,1,sizeof GH,f);fread(G,1,sizeof G,f);if(nv>vzMax)J("zone trop grande");else fread(vz,sizeof(Som),nv,f);fclose(f);GSPGPU_FlushDataCache(vz,nv*sizeof(Som));msLieu=(svcGetSystemTick()-t0)/(SYSCLOCK_ARM11/1000);J("zone %d chargee en %lu ms",z,(unsigned long)msLieu);}
static void place(int i){Ennemi*e=&en[i];memset(e,0,sizeof*e);if(DEP[i].dx>50){e->e=E_RIEN;return;}float z=DEP[i].z;e->type=DEP[i].t;e->x=e->x0=CHEMINS[zone][(int)z]+DEP[i].dx;e->z=e->z0=z;e->a=PI;e->pv=e->pvm=(e->type==2?240:e->type==1?26:36)*(USI?2.1f:FAU?1.9f:BAS?1.7f:zone?1.45f:1);e->ph=i;
	if(!libre(e->x,e->z,.4f)){for(float r=.5f;r<4;r+=.5f)for(int k=0;k<8;k++)if(libre(e->x0+r*sinf(k*PI/4),z+r*cosf(k*PI/4),.4f)){e->x=e->x0+=r*sinf(k*PI/4);e->z=e->z0+=r*cosf(k*PI/4);return;}}}
static void sonneur(void);
static void embuscade(void);
static bool combat(void);
static void rondes(void);
static bool camCherche;   // à la reprise, la caméra cherche un angle dégagé
static void reapp(void){J1.x=repX;J1.z=repZ;J1.a=0;for(int k=0;k<3;k++){St[k].pv=St[k].pvm;St[k].cri=80;St[k].mun=MUN[k];St[k].ko=0;}J1.pv=J1.pvm=St[J1.qui].pvm;J1.cri=80;J1.mun=MUN[J1.qui];cam.ox=cam.oz=0;for(int k=0;k<2;k++){Cos[k].x=repX+(k?-1.2f:1.2f);Cos[k].z=repZ-1;Cos[k].act=0;}Vi.on=false;Fl.craq=0;Fl.sx=repX;Fl.sz=repZ;memset(Fl.trou,0,sizeof Fl.trou);if(Fl.vu==3&&Fl.e==3){Fl.vu=2;en[12].e=E_RIEN;}if(Ba.e==2)Ba.e=1;if(Fa.e==2)Fa.e=1;if(Us.e==2)Us.e=1;if(Us.co!=2)Us.co=0;for(int k=0;k<3;k++)Us.cu[k]=Us.ve[k]=0;Fa.froid=Fa.v=0;Fa.t=0;Fa.raf=0;Ba.vu=Ba.fa=0;Ba.al=0;memset(Ba.mo,0,sizeof Ba.mo);J1.act=A_LIBRE;J1.inv=1.5f;J1.vx=J1.vz=0;cam.a=0;camCherche=true;memset(ba,0,sizeof ba);for(int i=0;i<NE;i++)if(en[i].e<E_MORT){if(VIL&&i==12)sonneur();else place(i);}if(zone==1&&(V.etape==6||V.etape==9))embuscade();if(Nu.on){for(int i=0;i<NE;i++)en[i].e=E_RIEN;Nu.v=0;}}
static void nouveau(void){if(zone)chargeZone(0);Ch.on=false;memset(&Nu,0,sizeof Nu);memset(&Cf,0,sizeof Cf);memset(&So,0,sizeof So);memset(&V,0,sizeof V);memset(&J1,0,sizeof J1);memset(&Q,0,sizeof Q);memset(pi_,0,sizeof pi_);memset(pa,0,sizeof pa);memset(St,0,sizeof St);memset(Cos,0,sizeof Cos);ci=0;Cos[0].qui=1;Cos[1].qui=2;memset(&Fl,0,sizeof Fl);memset(&Ba,0,sizeof Ba);memset(&Fa,0,sizeof Fa);memset(&Us,0,sizeof Us);memset(&Po,0,sizeof Po);memset(Tr,0,sizeof Tr);Vi.on=false;Po.f[0]=Po.f[1]=Po.f[2]=1;tenueE=0;St[0].pvm=80;St[1].pvm=90;St[2].pvm=75;J1.niv=1;Q.gel=1;for(int i=0;i<NE;i++)place(i);porteG(true);repX=CHEMINS[zone][9];repZ=9;reapp();cam.p=.24f;tJeu=0;}
static void titre(void){nouveau();J1.x=FEUX_X[0]-2.3f;J1.z=FEUX_Z[0]-1.0f;J1.a=PI+.55f;}
static void versJeu(void){etat=JEU;tEtat=0;}
// ------------------------------------------------------------------ sauvegarde (carte SD)
#define SAUV "sdmc:/3ds/AngelFreezingMemory/partie.sav"
typedef struct{char m[4];int ver,niv,xp,pieces,tues,qui,tenue;float t,rx,rz,pvm[2];bool feu[3],lu,ouvert,vuPorte,vuLourd,elior,mort[NE];int zone,etape,ecl;float pvm2;int fio[3],sel,fleur;bool ghost;}Sauv;   // depuis pvm2 : ajouté en 0.17
static Sauv sv,svD;static bool svOK;   // sv : partie en cours de lecture ou d'écriture ; svD : dernière sauvegarde, gardée en mémoire
// L'écriture se fait dans un fil à part : une carte SD lente ne doit jamais arrêter le jeu.
static LightLock svVerrou;static LightEvent svReveil;static Thread svFil;static Sauv svFile;static bool svAttend;static volatile bool svQuitte;static volatile int svRes;static volatile u32 msSauv;
static bool ecrit(const Sauv*s){u64 t0=svcGetSystemTick();
#ifdef LENT
	svcSleepThread(LENT*1000000LL);
#endif
	FILE*f=fopen(SAUV,"r+b");if(!f){mkdir("sdmc:/3ds",0777);mkdir("sdmc:/3ds/AngelFreezingMemory",0777);f=fopen(SAUV,"wb");}if(!f)return false;   // le fichier existe déjà : on le réécrit sur place, sans réallouer
	setvbuf(f,NULL,_IONBF,0);bool ok=fwrite(s,sizeof*s,1,f)==1;ok=!fclose(f)&&ok;msSauv=(svcGetSystemTick()-t0)/(SYSCLOCK_ARM11/1000);return ok;}
static void filSauv(void*a){(void)a;for(;;){LightEvent_Wait(&svReveil);for(;;){Sauv c;LightLock_Lock(&svVerrou);bool y=svAttend;if(y){c=svFile;svAttend=false;}LightLock_Unlock(&svVerrou);if(!y)break;svRes=ecrit(&c)?1:-1;}if(svQuitte)return;}}
static void sauvInit(void){LightLock_Init(&svVerrou);LightEvent_Init(&svReveil,RESET_ONESHOT);s32 p=0x30;svcGetThreadPriority(&p,CUR_THREAD_HANDLE);svFil=threadCreate(filSauv,NULL,16*1024,p-1,-2,false);if(!svFil)J("fil absent");
	FILE*f=fopen(SAUV,"rb");if(!f)return;int n=fread(&svD,1,sizeof svD,f);svOK=n>=(int)offsetof(Sauv,pvm2)&&!memcmp(svD.m,"AFM1",4)&&svD.ver<=n&&svD.ver>=(int)offsetof(Sauv,pvm2);if(svOK&&svD.ver<(int)sizeof(Sauv)){memset((char*)&svD+offsetof(Sauv,pvm2),0,sizeof(Sauv)-offsetof(Sauv,pvm2));svD.pvm2=svD.pvm[0]-5;svD.fio[0]=svD.fio[1]=svD.fio[2]=1;J("ancienne sauvegarde relue");}fclose(f);sv=svD;}
static void sauvFin(void){if(!svFil)return;svQuitte=true;LightEvent_Signal(&svReveil);threadJoin(svFil,10000000000ULL);threadFree(svFil);}
static void sauve(void){memset(&sv,0,sizeof sv);memcpy(sv.m,"AFM1",4);sv.ver=sizeof(Sauv);sv.niv=J1.niv;sv.xp=J1.xp;sv.pieces=J1.pieces;sv.tues=J1.tues;sv.qui=J1.qui;sv.tenue=tenueE;sv.t=tJeu;sv.rx=repX;sv.rz=repZ;sv.pvm[0]=St[0].pvm;sv.pvm[1]=St[1].pvm;
	memcpy(sv.feu,Q.feu,3);sv.lu=Q.lu;sv.ouvert=Q.ouvert;sv.vuPorte=Q.vuPorte;sv.vuLourd=Q.vuLourd;sv.elior=Q.elior;sv.zone=zone;sv.pvm2=St[2].pvm;memcpy(sv.fio,Po.f,sizeof sv.fio);sv.sel=Po.sel;sv.fleur=Po.fleur;sv.ghost=Q.ghost;sv.etape=USI?(Us.e==2?1:Us.e)|Us.van<<4|Us.rate<<7:FAU?(Fa.e==2?1:Fa.e)|Fa.feu<<4|Fa.lam<<8|Fa.vag<<11:BAS?(Ba.e==2?1:Ba.e)|Ba.cel<<4|Ba.pro<<8:FLE?Fl.e|Fl.cib<<4|Fl.giv<<8:zone==2?(Nu.on?32+Nu.e:So.m):V.etape;sv.ecl=V.ecl;for(int i=0;i<NE;i++)sv.mort[i]=en[i].e>=E_MORT;
	svD=sv;svOK=true;J("sauvegarde z=%.0f",repZ);if(!svFil){svRes=ecrit(&sv)?1:-1;return;}
	LightLock_Lock(&svVerrou);svFile=sv;svAttend=true;LightLock_Unlock(&svVerrou);LightEvent_Signal(&svReveil);}
static void apparait(int i,int t,float x,float z){Ennemi*e=&en[i];memset(e,0,sizeof*e);e->type=t;for(int k=0;k<9;k++){e->x=x+(k?1.5f*sinf(k*PI/4):0);e->z=z+(k?1.5f*cosf(k*PI/4):0);if(libre(e->x,e->z,.4f))break;}e->x0=e->x;e->z0=e->z;e->a=PI;e->pv=e->pvm=t==2?380:t==1?38:52;e->ph=i;e->e=E_CHASSE;}
static void rondes(void){for(int i=0;i<NE;i++)en[i].e=E_RIEN;for(int i=0;i<NR;i++){Ennemi*e=&en[i];memset(e,0,sizeof*e);e->type=i%3==2?0:1;e->e=E_RONDE;e->x=CHEMINS[2][(int)RON[i][1]]+RON[i][0];e->z=RON[i][1];e->pv=e->pvm=99;e->ph=i;}}
static void embuscade(void){if(V.etape==9){apparait(12,2,PORTE_X,149);en[12].pv=en[12].pvm=300;apparait(13,1,PORTE_X-3,151);apparait(14,1,PORTE_X+3,151);return;}
	static const int TY[4]={0,1,0,1};static const float DX[4]={-2,-4,2,4};for(int i=0;i<4;i++)apparait(13+i,TY[i],CHEMINS[1][138]+DX[i],i&1?133:137);}
static void sonneur(void){apparait(12,2,BOUR_X+4,BOUR_Z);}
static void tramG(bool parti){for(int j=212;j<217;j++)for(int i=0;i<W*2;i++){float q=(i+.5f)*.5f-32;if(fabsf(q)<4.4f)G[j][i]=parti?0:3;else if(q>4.4f&&q<13)G[j][i]=parti?3:0;}}
static void charge(void){sv=svD;nouveau();if(sv.zone){chargeZone(sv.zone);if(zone==1||zone>2)for(int i=0;i<NE;i++)place(i);porteG(true);}if(FLE){Fl.e=sv.etape&15;Fl.cib=sv.etape>>4&7;Fl.giv=sv.etape>>8;Fl.vu=Fl.e>=2?2:0;sv.etape=0;}if(USI){Us.e=sv.etape&15;Us.van=sv.etape>>4&7;Us.rate=sv.etape>>7&1;sv.etape=0;}if(FAU){Fa.e=sv.etape&15;Fa.feu=sv.etape>>4&15;Fa.lam=sv.etape>>8&7;Fa.vag=sv.etape>>11&1;Fa.tr=Fa.e?1:0;tramG(Fa.e);sv.etape=0;}if(BAS){Ba.e=sv.etape&15;Ba.cel=sv.etape>>4&7;Ba.pro=sv.etape>>8&7;Ba.mx=QGX;Ba.mz=141;sv.etape=0;}if(zone==2){Nu.on=sv.etape>=32;Nu.e=sv.etape&3;So.m=Nu.on?0:sv.etape;sv.etape=5;}V.etape=sv.etape;V.ecl=sv.ecl;V.porte=V.etape>=4||Fl.e>=3||Ba.e||Us.e?1.75f:0;if(V.etape>=4||Fl.e>=3||Ba.e||Us.e)porteG(false);J1.niv=sv.niv;J1.xp=sv.xp;J1.pieces=sv.pieces;J1.tues=sv.tues;J1.qui=sv.qui;tenueE=sv.tenue;tJeu=sv.t;repX=sv.rx;repZ=sv.rz;St[0].pvm=sv.pvm[0];St[1].pvm=sv.pvm[1];St[2].pvm=sv.pvm2;memcpy(Po.f,sv.fio,sizeof sv.fio);Po.sel=sv.sel%3;Po.fleur=sv.fleur;Q.ghost=sv.ghost;
	memcpy(Q.feu,sv.feu,3);Q.lu=sv.lu;Q.ouvert=sv.ouvert;Q.vuPorte=sv.vuPorte;Q.vuLourd=sv.vuLourd;Q.elior=Cos[0].la=sv.elior;Cos[1].la=zone>2&&sv.ghost;if(J1.qui==1)Cos[0].qui=0;if(J1.qui==2)Cos[1].qui=0;if(Q.ouvert){Q.suite=3;Q.gel=0;Q.angle=1.75f;if(!zone)porteG(false);}else{memset(Q.feu,0,3);}
	for(int i=0;i<NE;i++)if(sv.mort[i])en[i].e=E_RIEN;if(VIL&&V.etape==2)sonneur();if(zone==2){V.etape=0;Cos[0].la=false;if(Nu.on){V.porte=0;porteG(true);for(int i=0;i<NE;i++)en[i].e=E_RIEN;}else{rondes();So.grace=3;}}reapp();J("partie chargee z=%.0f niv=%d",J1.z,J1.niv);}
static void finMem(void){etat=FIN;tEtat=0;J("FIN atteinte t=%.0f niv=%d tues=%d",tJeu,J1.niv,J1.tues);}
static void vaVillage(void){chargeZone(1);memset(&V,0,sizeof V);memset(ba,0,sizeof ba);memset(pi_,0,sizeof pi_);memset(pa,0,sizeof pa);for(int i=0;i<NE;i++)place(i);porteG(true);repX=CHEMINS[1][6];repZ=6;reapp();J1.act=A_LIBRE;cam.p=.24f;versJeu();sauve();dlg("village",NULL);}
static void vers2(void){V.etape=1;V.ronde=V.pos=0;V.phase=0;V.t=0;repX=J1.x;repZ=J1.z;sauve();}
static void cle(void){V.etape=4;porteG(false);son(S_IMPACT,.7f);for(int k=0;k<3;k++)St[k].pvm+=10;J1.pvm=St[J1.qui].pvm;repX=J1.x;repZ=J1.z;sauve();}
static void eclTous(void){for(int k=0;k<3;k++)St[k].pvm+=20;J1.pvm=St[J1.qui].pvm;J1.pv=J1.pvm;son(S_NIVEAU,1);sauve();J("recompense pvm %.0f",J1.pvm);}
static const char*flS;static void(*flF)(void);
static void flashVers(const char*s,void(*f)(void)){etat=FLASH;tEtat=0;flS=s;flF=f;son(S_CRISTAL,1);}
static void flash_(void){flashVers("fin",vaVillage);}
static void vaSouvenir(void){ // Angel seul : Elior disparaît le temps du souvenir
	equipe(false,false);chargeZone(2);memset(&So,0,sizeof So);V.etape=0;memset(V.br,0,sizeof V.br);V.bb=0;V.porte=1.75f;porteG(false);memset(ba,0,sizeof ba);memset(pi_,0,sizeof pi_);memset(pa,0,sizeof pa);rondes();
	repX=CHEMINS[2][6];repZ=6;reapp();J1.act=A_LIBRE;cam.p=.24f;versJeu();sauve();dlg("reco",NULL);}
static void finSouv(void){ // retour au présent, devant la porte nord
	equipe(Q.elior,false);chargeZone(1);V.etape=5;V.porte=1.75f;porteG(false);for(int i=0;i<NE;i++){memset(&en[i],0,sizeof en[i]);en[i].e=E_RIEN;}memset(pa,0,sizeof pa);repX=CHEMINS[1][141];repZ=141;reapp();J1.act=A_LIBRE;versJeu();sauve();}
static void vaFleuve(void){ // la rive du fleuve gelé
	chargeZone(3);memset(&Fl,0,sizeof Fl);V.etape=0;memset(V.br,0,sizeof V.br);V.bb=0;V.porte=0;V.t=0;porteG(true);memset(ba,0,sizeof ba);memset(pi_,0,sizeof pi_);memset(pa,0,sizeof pa);for(int i=0;i<NE;i++)place(i);
	repX=CHEMINS[3][6];repZ=6;reapp();J1.act=A_LIBRE;cam.p=.24f;versJeu();sauve();dlg("fleuve",NULL);}
static void rejoint(void){ // Ghost rejoint l'équipe
	Fl.e=2;Fl.vu=1;Q.ghost=true;for(int k=0;k<2;k++)if(Cos[k].qui==2){Cos[k].la=true;Cos[k].x=QUAIX;Cos[k].z=QUAIZ;Cos[k].a=atan2f(J1.x-QUAIX,J1.z-QUAIZ);Cos[k].act=0;}St[2].pv=St[2].pvm;St[2].mun=4;St[2].ko=0;Fl.msg=14;repX=J1.x;repZ=J1.z;son(S_NIVEAU,.7f);sauve();J("Ghost rejoint");}
static void vaBase(void){ // la base de l'armée
	chargeZone(4);memset(&Fl,0,sizeof Fl);memset(&Ba,0,sizeof Ba);V.porte=0;V.t=0;porteG(true);memset(ba,0,sizeof ba);memset(pi_,0,sizeof pi_);memset(pa,0,sizeof pa);for(int i=0;i<NE;i++)place(i);
	repX=CHEMINS[4][6];repZ=6;reapp();J1.act=A_LIBRE;cam.p=.24f;versJeu();sauve();dlg("base",NULL);}
static void vaFaub(void){ // Stalingrad, les faubourgs
	chargeZone(5);memset(&Ba,0,sizeof Ba);memset(&Fa,0,sizeof Fa);Fa.lam=2;V.porte=0;V.t=0;tramG(false);memset(ba,0,sizeof ba);memset(pi_,0,sizeof pi_);memset(pa,0,sizeof pa);for(int i=0;i<NE;i++)place(i);
	repX=CHEMINS[5][6];repZ=6;reapp();J1.act=A_LIBRE;cam.p=.24f;versJeu();sauve();dlg("faubourgs",NULL);}
static void vaUsine(void){ // Stalingrad, l'usine
	chargeZone(6);memset(&Fa,0,sizeof Fa);memset(&Us,0,sizeof Us);Us.van=4;V.porte=0;V.t=0;porteG(true);memset(ba,0,sizeof ba);memset(pi_,0,sizeof pi_);memset(pa,0,sizeof pa);for(int i=0;i<NE;i++)place(i);
	repX=32;repZ=6;reapp();J1.act=A_LIBRE;cam.p=.24f;versJeu();sauve();dlg("usine",NULL);}
static void versUsine(void){flashVers("trajet2",vaUsine);}
static void versFaub(void){flashVers("trajet",vaFaub);}
static void foreur(void){apparait(12,2,CHEMINS[3][139],139);en[12].pv=en[12].pvm=560;}
static void lanceEmb(void){V.etape=6;V.t=0;repX=J1.x;repZ=J1.z;embuscade();sauve();dlg("embuscade",NULL);}
static void ouvreChoix(void){Ch.on=true;Ch.sel=0;}
static void choisit(void){Ch.on=false;V.etape=8;V.ecl|=1<<(8+Ch.sel);son(S_CRISTAL,.6f);J("choix %d",Ch.sel);sauve();dlg(Ch.sel?"choix_tait":"choix_dit",NULL);}
static void vaNuit(void){equipe(false,false);chargeZone(2);memset(&Nu,0,sizeof Nu);Nu.on=true;Nu.cz=20.5f;memset(&So,0,sizeof So);V.etape=0;memset(V.br,0,sizeof V.br);V.bb=0;V.porte=0;porteG(true);memset(ba,0,sizeof ba);memset(pi_,0,sizeof pi_);memset(pa,0,sizeof pa);
	repX=CHEMINS[2][14];repZ=14;reapp();J1.act=A_LIBRE;cam.p=.24f;versJeu();sauve();dlg("nuit",NULL);}
static void finNuit(void){Nu.on=false;equipe(Q.elior,false);chargeZone(1);V.etape=9;V.porte=1.75f;porteG(false);for(int i=0;i<NE;i++){memset(&en[i],0,sizeof en[i]);en[i].e=E_RIEN;}memset(pa,0,sizeof pa);repX=CHEMINS[1][139];repZ=139;V.t=0;reapp();J1.act=A_LIBRE;versJeu();sauve();dlg("dernier",NULL);}
static void boum(void){Nu.e=2;son(S_IMPACT,1);son(S_TIR,1);son(S_FUSIL,1);son(S_GLACE,1);cam.sec=1;gerbe(J1.x,J1.z>0?sol(J1.x,J1.z)+1:1,J1.z+2,60,9,.9f,0xFFA040FF,true);J("explosion");flashVers(DIT?"reveil_dit":"reveil_tait",finNuit);}
static void versNuit(void){flashVers("route",vaNuit);}
static void versSouvenir(void){flashVers("souvenir",vaSouvenir);}
static void versReveil(void){flashVers("reveil",finSouv);}

// ------------------------------------------------------------------ combat
static void gagneXP(int n){J1.xp+=n;while(J1.xp>=xpMax()){J1.xp-=xpMax();J1.niv++;for(int k=0;k<3;k++){St[k].pvm+=12;if(!St[k].ko){St[k].pv=St[k].pvm;St[k].cri=100;}}J1.pvm=J1.pv=St[J1.qui].pvm;J1.cri=100;son(S_NIVEAU,.9f);gerbe(J1.x,sol(J1.x,J1.z)+1,J1.z,26,4,.22f,0xFF5078FF,true);J("niveau %d",J1.niv);}}
static void touche(Ennemi*e,float d,float ax,float az,float recul){
	if(e->e>=E_MORT)return;if(e->type==5&&e->e!=E_MAL){d*=.12f;if(Us.sol_<=0){Us.sol_=.25f;son(S_IMPACT,.5f);gerbe((e->x+J1.x)*.5f,sol(e->x,e->z)+1.5f,(e->z+J1.z)*.5f,8,4,.1f,0xFFD070FF,true);}}if(e->type==4){float an=fabsf(angd(e->a,atan2f(J1.x-e->x,J1.z-e->z)));if(e->e!=E_MAL){if(an<2.1f){if(Fa.sol_<=0){Fa.sol_=.25f;son(S_IMPACT,.5f);gerbe((e->x+J1.x)*.5f,sol(e->x,e->z)+1.2f,(e->z+J1.z)*.5f,8,4,.1f,0xFFD070FF,true);}d*=.10f;}else d*=.6f;}}d*=force()*hasard(.9f,1.12f)*(e->marq>0?1.3f:1);e->pv-=d;e->flash=.12f;float n=hypotf(ax,az)+.001f;float k=e->type>=2?.15f:1;if(e->type==3&&Ba.ph==2)e->pv=fmaxf(e->pv,e->pvm*.4f);e->kx=ax/n*recul*k;e->kz=az/n*recul*k;
	float y=sol(e->x,e->z)+1.1f;gerbe(e->x,y,e->z,8,3.5f,.09f,0xE0283CFF,false);gerbe(e->x,y,e->z,3,1.5f,.5f,0xFF7080C0,true);nombre(e->x,y+.9f,e->z,(int)(d+.5f),C2D_Color32(255,236,220,255));son(S_TOUCHE,.8f);arret=.045f;J1.cri=fminf(100,J1.cri+5);
	if(e->pv<=0){e->e=E_MORT;e->t=0;J1.tues++;gagneXP(e->type>=3?240:e->type==2?120:e->type==1?22:18);for(int i=0,m=e->type>=2?8:2;i<m;i++)for(int q=0;q<24;q++)if(pi_[q].t<=0){pi_[q]=(Piece){e->x+hasard(-.8f,.8f),y,e->z+hasard(-.8f,.8f),3,20};break;}J("tue type %d",e->type);}
	else{if(e->e==E_VEILLE){e->e=E_CHASSE;e->t=0;}if(e->type<2&&e->e!=E_FRAPPE){e->e=E_MAL;e->t=0;}}
}
static bool change(int dir){ // 1 suivant, -1 précédent, 0 : forcé (K.-O.) ; l'ancien prend la place du nouveau
	if(dir&&J1.act!=A_LIBRE&&J1.act!=A_COUP&&J1.act!=A_TIR)return false;int k=-1;
	for(int n=1;n<3&&k<0;n++){int q=(J1.qui+(dir<0?3-n:n))%3;for(int i=0;i<2;i++)if(Cos[i].la&&Cos[i].qui==q&&St[q].ko<=0&&!(dir&&q==1&&Ba.fa>0))k=i;}if(k<0)return false;
	Comp*c=&Cos[k];int o=c->qui,v=J1.qui;St[v].pv=J1.pv;St[v].cri=J1.cri;St[v].mun=J1.mun;St[v].rech=J1.rech;J1.qui=o;J1.pv=St[o].pv;J1.pvm=St[o].pvm;J1.cri=St[o].cri;J1.mun=St[o].mun;J1.rech=St[o].rech;c->qui=v;
	float x=J1.x,z=J1.z,a=J1.a;Pose p=J1.p;cam.ox+=x-c->x;cam.oz+=z-c->z;J1.x=c->x;J1.z=c->z;J1.a=c->a;J1.p=c->p;c->x=x;c->z=z;c->a=a;c->p=p;c->act=0;c->cd=.6f;c->loin=0;
	if(case_(J1.x,J1.z)&4){cam.ox+=J1.x-x;cam.oz+=J1.z-z;J1.x=x;J1.z=z;}   // le compagnon marchait sur la glace noire : on ne tombe pas à sa place
	J1.act=A_LIBRE;J1.t=0;J1.vx=J1.vz=0;J1.inv=.5f;Vi.on=false;son(S_BIP,.8f);gerbe(J1.x,sol(J1.x,J1.z)+.3f,J1.z,10,2.5f,.3f,COUL[o],true);J("change -> %s",NOM[o]);return true;}
static void blesse(float d,float ax,float az){
	if(J1.act==A_MORT||J1.inv>0)return;
	if(Po.orange>0){d*=.5f;gerbe(J1.x,sol(J1.x,J1.z)+1.1f,J1.z,6,2.5f,.25f,0xFFA040FF,true);}
	if(DIT&&!J1.qui&&Co.la&&St[1].ko<=0&&Cf.cd<=0&&J1.pv-d<J1.pvm*.35f){Cf.t=4;Cf.cd=25;Cf.msg=2.5f;son(S_CRISTAL,.8f);J("Elior protege");}
	if(Cf.t>0){son(S_GLACE,.4f);gerbe(J1.x,sol(J1.x,J1.z)+1.2f,J1.z,8,3,.25f,0x50FFA0FF,true);J1.inv=.25f;return;}
	if(J1.act==A_CRI&&J1.qui==1){J1.cri-=6;cam.sec=.08f;son(S_GLACE,.5f);gerbe(J1.x-ax*.3f,sol(J1.x,J1.z)+1.2f,J1.z-az*.3f,10,3,.25f,0x50FFA0FF,true);for(int i=0;i<NE;i++){Ennemi*e=&en[i];float x=e->x-J1.x,z=e->z-J1.z,q=hypotf(x,z)+.01f;if(e->e<E_MORT&&q<2.4f&&e->type<2){e->kx=x/q*9;e->kz=z/q*9;e->e=E_MAL;e->t=0;}}return;}bool c=J1.act==A_CRI;if(c)d*=.25f;J1.pv-=d;J1.flash=.15f;float n=hypotf(ax,az)+.001f;float y=sol(J1.x,J1.z)+1.1f;
	nombre(J1.x,y+.9f,J1.z,(int)(d+.5f),C2D_Color32(255,70,80,255));cam.sec=c?.08f:.22f;if(c){son(S_GLACE,.4f);gerbe(J1.x,y,J1.z,6,3,.1f,0xFF90B0FF,false);}else son(S_MAL,.9f);
	if(J1.pv<=0){int q=J1.qui;J1.pv=0;gerbe(J1.x,y,J1.z,14,3,.3f,0xFF3040FF,true);if(change(0)){St[q].ko=18;J1.inv=2;J("KO %s",NOM[q]);return;}}
	if(J1.pv<=0){J1.pv=0;J1.act=A_MORT;J1.t=0;J("mort en %.0f %.0f",J1.x,J1.z);return;}
	if(!c){J1.inv=.6f;J1.act=A_MAL;J1.t=0;J1.vx=ax/n*4;J1.vz=az/n*4;}
}
static Ennemi*proche(float r,float cone,float dir){Ennemi*b=NULL;float s=r;for(int i=0;i<NE;i++){Ennemi*e=&en[i];if(e->e>=E_MORT)continue;float dx=e->x-J1.x,dz=e->z-J1.z,d=hypotf(dx,dz);if(d>r||fabsf(angd(dir,atan2f(dx,dz)))>cone)continue;if(d<s){s=d;b=e;}}return b;}
static void tire(float x,float y,float z,float a,float v,float d,bool moi){for(int i=0;i<32;i++)if(ba[i].t<=0){ba[i]=(Balle){x,y,z,sinf(a)*v,cosf(a)*v,1.6f,d,moi};break;}for(int i=0;i<4;i++)part(x,y,z,hasard(-1,1),hasard(0,1),hasard(-1,1),.12f,hasard(.3f,.7f),0,0xFFB060FF,T_HALO,true);}

static float pjX(int k);static float pjZ(int k);static void brise(int k);static void briseP(int k);static void touchM(float x,float y,float z,bool t);
static void trait(float x,float y,float z,float X,float Y,float Z){static int k;Tr[k].a[0]=x;Tr[k].a[1]=y;Tr[k].a[2]=z;Tr[k].b[0]=X;Tr[k].b[1]=Y;Tr[k].b[2]=Z;Tr[k].t=.35f;k=(k+1)%6;for(int i=0;i<5;i++)part(x,y,z,hasard(-1,1),hasard(0,1),hasard(-1,1),.14f,hasard(.3f,.8f),0,0xFFC060FF,T_HALO,true);}
static void precis(float x,float y,float z,float a,float p,float d){ // balle de Ghost : instantanée, traverse un ennemi, la tête compte plus
	float vx=sinf(a)*cosf(p),vy=sinf(p),vz=cosf(a)*cosf(p),q=.4f;Ennemi*vu=NULL;son(S_FUSIL,1);cam.sec=.14f;
	for(;q<62;q+=.2f){float X=x+vx*q,Y=y+vy*q,Z=z+vz*q,g=sol(X,Z);if(X<0||Z<0||X>W||Z>L||Y>16)break;
		if(FLE&&Fl.e==2)for(int k=0;k<3;k++)if(!(Fl.cib>>k&1)&&fabsf(X-VERX[k])<.62f&&fabsf(Y-VERY[k])<.62f&&fabsf(Z-VERZ[k])<.62f){trait(x,y-.12f,z,X,Y,Z);brise(k);return;}
		if(BAS){for(int k=0;k<3;k++)if(!(Ba.pro>>k&1)&&fabsf(X-PROX[k])<.75f&&fabsf(Y-PROY[k])<.75f&&fabsf(Z-PROZ[k])<.75f){trait(x,y-.12f,z,X,Y,Z);briseP(k);return;}
			if(Ba.e==2&&Ba.ph==1&&fabsf(X-QGX)<.55f&&fabsf(Z-QGZ+3.7f)<.5f&&Y>QGY+3.6f&&Y<QGY+5.8f){trait(x,y-.12f,z,X,Y,Z);touchM(X,Y,Z,Y>QGY+5.2f);return;}}
		if(Y<g||((case_(X,Z)&2)&&Y<g+(BAS&&Z<QGZ-3?1.9f:3.f))){gerbe(X,Y+.1f,Z,8,2.5f,.12f,0xE0E8FFFF,false);break;}
		for(int i=0;i<NE;i++){Ennemi*e=&en[i];if(e==vu||e->e>=E_MORT)continue;float r=e->type==5?.9f:e->type==4?1.5f:e->type==2?.75f:.46f,h=e->type==5?3.5f:e->type==2||e->type==4?2.5f:1.98f;if(hypotf(X-e->x,Z-e->z)<r&&Y<g+h){bool t=Y>g+h*.78f;if(e->type>=4)t=false;if(t){nombre(e->x,g+h+.7f,e->z,-2,C2D_Color32(255,214,110,255));J("tir a la tete");}touche(e,t?d*1.6f:d,vx,vz,5);e->marq=8;if(vu){q=99;break;}vu=e;d*=.6f;break;}}}
	if(q>62)q=62;trait(x,y-.12f,z,x+vx*q,y+vy*q,z+vz*q);}
typedef struct{float x,z,cam,camy,sx,sy;bool coup,tir,tirH,act,cri,criD,pause,ok,ten;int chg;}Entree;
static Entree E;
#ifdef AUTOTEST
static void vise(float tx,float tz,float*dx,float*dz){static u16 d[L*2][W*2];static float mx=-1,mz,mt;static u16 f[L*2*W*2];mt+=1/30.f;
	if(mx!=tx||mz!=tz||mt>4){mt=0;mx=tx;mz=tz;memset(d,255,sizeof d);int a=0,b=0;int i=tx*2,j=tz*2;d[j][i]=0;f[b++]=j*W*2+i;while(a<b){int c=f[a++];i=c%(W*2);j=c/(W*2);for(int k=0;k<8;k++){int x=i+(k%3==0?1:k%3==1?-1:0),y=j;static const s8 X[8]={1,-1,0,0,1,1,-1,-1},Y[8]={0,0,1,-1,1,-1,1,-1};x=i+X[k];y=j+Y[k];if(x<1||y<1||x>=W*2-1||y>=L*2-1||d[y][x]!=65535||(case_(x*.5f+.25f,y*.5f+.25f)&4)||!libre(x*.5f+.25f,y*.5f+.25f,.37f))continue;d[y][x]=d[j][i]+1;f[b++]=y*W*2+x;}}}
	int i=J1.x*2,j=J1.z*2,bi=i,bj=j;u32 m=d[j][i];for(int y=-2;y<=2;y++)for(int x=-2;x<=2;x++){int q=j+y,p=i+x;if(q<0||p<0||q>=L*2||p>=W*2)continue;if(d[q][p]<m&&libre((J1.x+p*.5f+.25f)/2,(J1.z+q*.5f+.25f)/2,.35f)){m=d[q][p];bi=p;bj=q;}}
	*dx=bi*.5f+.25f-J1.x;*dz=bj*.5f+.25f-J1.z;if(m==0||(bi==i&&bj==j)){*dx=tx-J1.x;*dz=tz-J1.z;}}
static void robot(void){                       // joue tout seul pour vérifier la démo du début à la fin
	static float bloc,px,pz,ev;static int cote=1;static float tk;tk+=1/30.f;E=(Entree){0};if(D.on){E.ok=fmodf(tk,.8f)<.035f;return;}if(etat!=JEU){E.ok=etat!=FIN&&tEtat>4&&fmodf(tk,1)<.035f;return;}
#ifdef PASSIF
	if(J1.z<34){E.z=1;}return;
#endif
	Ennemi*e=proche(10,4,0);static float cd;cd-=1/30.f;
	if(USI&&J1.z<48&&J1.act!=A_VISEE)for(int k=0;k<3;k++){float q=J1.z-PRZ[k];if(q>-2.9f&&q<-1.2f){int j=0;for(int i=1;i<3;i++)if(fabsf(J1.x-32-PDX[i])<fabsf(J1.x-32-PDX[j]))j=i;float p;prH(k,j,&p);if(p>.24f&&p<.98f){if(q>-2.6f)E.z=-1;return;}float dx=32+PDX[j]-J1.x;E.x=clampf(dx,-.4f,.4f);E.z=1;return;}if(q>=-1.2f&&q<1.6f){E.z=1;return;}}
	if(USI&&Us.e==2&&en[12].e<E_MORT&&J1.act!=A_VISEE){Ennemi*b=&en[12];float dx=b->x-J1.x,dz=b->z-J1.z,d=hypotf(dx,dz)+.01f;
		if(b->e==E_MAL){if(d>2.1f){E.x=dx/d;E.z=dz/d;}else E.coup=fmodf(tk,.2f)<.035f;return;}
		static int k=0;if(Us.cu[k]>0)k=(k+1)%3;float tx=LCUX[k]+(LCUX[k]<32?1.1f:-1.1f),tz=LCUZ[k];
		static bool pret;static int pk=-1;if(pk!=k){pk=k;pret=false;}if(!pret){tx=32+(LCUX[k]<32?2:-2);if(hypotf(tx-J1.x,tz-J1.z)<1.2f){if(d<5)pret=true;else return;}}   // il l'attire d'abord dans l'axe
		if(inter==110+k&&fabsf(tx-32)>5){if(hypotf(b->x-CUVX[k],b->z-CUVZ[k])<2.8f){E.act=fmodf(tk,.1f)<.035f;pret=false;}else if(d>3.5f&&fabsf(b->z-tz)>3)pret=false;return;}vise(tx,tz,&dx,&dz);d=hypotf(dx,dz)+.01f;E.x=dx/d;E.z=dz/d;return;}
	if(FAU&&Fa.e==2&&en[12].e<E_MORT&&J1.act!=A_VISEE){Ennemi*b=&en[12];float dx=b->x-J1.x,dz=b->z-J1.z,d=hypotf(dx,dz)+.01f;
		if(b->e==E_MAL){if(d>2.9f){vise(b->x-sinf(b->a)*3.2f,b->z-cosf(b->a)*3.2f,&dx,&dz);d=hypotf(dx,dz)+.01f;E.x=dx/d;E.z=dz/d;}else E.coup=fmodf(tk,.2f)<.035f;return;}
		if(b->e==E_FRAPPE||(b->e==E_VISE&&b->t>.9f)){E.x=dz/d;E.z=-dx/d;if(cd<0&&b->e==E_FRAPPE){E.act=true;cd=.8f;}return;}
		int k=0;float m=1e9;for(int i=0;i<5;i++){float q=hypotf(PILX[i]-J1.x,PILZ[i]-J1.z);if(q<m){m=q;k=i;}}float ux=PILX[k]-b->x,uz=PILZ[k]-b->z,u=hypotf(ux,uz)+.01f,tx=PILX[k]-ux/u*2.3f,tz=PILZ[k]-uz/u*2.3f;if(hypotf(tx-J1.x,tz-J1.z)>.5f){dx=tx-J1.x;dz=tz-J1.z;d=hypotf(dx,dz);E.x=dx/d;E.z=dz/d;}return;}
	static float ts;ts+=1/30.f;if(J1.act==A_VISEE){static float tv;E.tirH=(FLE&&Fl.e==2&&Fl.vu>=2)||BAS;tv+=1/30.f;if(!Vi.on)tv=0;else if(BAS){float X=0,Y=0,Z=0;int k=0;while(k<3&&(Ba.pro>>k&1))k++;if(J1.z<66&&k<3){X=PROX[k];Y=PROY[k];Z=PROZ[k];}else{X=QGX;Y=QGY+5;Z=QGZ-3.7f;}X-=J1.x;Z-=J1.z;Vi.a=atan2f(X,Z);Vi.p=atan2f(Y-sol(J1.x,J1.z)-1.55f,hypotf(X,Z));if(tv>.8f)E.tirH=false;}else if(E.tirH){for(int k=0;k<3;k++)if(!(Fl.cib>>k&1)){float X=VERX[k]-J1.x,Z=VERZ[k]-J1.z;Vi.a=atan2f(X,Z);Vi.p=atan2f(VERY[k]-sol(J1.x,J1.z)-1.55f,hypotf(X,Z));break;}if(tv>.8f)E.tirH=false;}return;}
	if(FLE&&Fl.e==2&&Fl.vu>=2&&!proche(12,4,0)&&J1.z>105){if(J1.qui!=2)E.chg=fmodf(tk,.4f)<.035f;else if(J1.mun>0)E.tir=E.tirH=fmodf(tk,.5f)<.035f;return;}
	if(BAS&&J1.qui==2&&J1.mun>0&&!proche(12,4,0)&&((J1.z>29&&J1.z<62&&Ba.pro!=7&&hasard(0,1)<.03f)||(Ba.e==2&&Ba.ph==1&&hasard(0,1)<.05f))){E.tir=E.tirH=true;return;}
	if(J1.qui==2&&J1.pv<J1.pvm*.5f&&hasard(0,1)<.02f){Po.sel=2;E.criD=true;return;}
	if(Cos[0].la&&ts>5){ts=0;E.chg=hasard(0,1)<.5f?1:-1;if(hasard(0,1)<.5f)E.ten=true;return;}
	if(e){float dx=e->x-J1.x,dz=e->z-J1.z,d=hypotf(dx,dz);
		if(J1.qui&&e->e==E_VISE&&d<5&&J1.cri>30){E.cri=true;return;}
		if(!J1.qui&&J1.pv<J1.pvm*.4f&&J1.cri>25){E.cri=true;return;}
		if((e->e==E_FRAPPE||e->e==E_VISE)&&d<4&&e->t>.25f&&J1.act!=A_ESQ&&cd<0){E.act=true;E.x=-dx/d;E.z=-dz/d;cd=1.2f;return;}
		if(d>1.7f){E.x=dx/d;E.z=dz/d;if(d>4&&J1.mun>0&&fmodf(tk,.5f)<.035f)E.tir=true;}else E.coup=fmodf(tk,.2f)<.035f;
	}else if(ETE){static float at_;float tx,tz,dx,dz,b=1e9;tx=PORTE_X;tz=155;if(J1.act==A_OBS)return;
		for(int i=0;i<5;i++)if(!(So.m>>i&1)){float X=i<4?obsX(i):VERA_X-1.2f,Z=i<4?obsZ(i):VERA_Z;if(Z<b){b=Z;tx=X;tz=Z;}}
		if(inter){E.act=fmodf(tk,.4f)<.035f;return;}if(So.vu>.25f)at_=.9f;if(at_>0){at_-=1/30.f;float q=99,X=0,Z=1;for(int i=0;i<NR;i++){float x=J1.x-en[i].x,z=J1.z-en[i].z,d=hypotf(x,z);if(d<q){q=d;X=x/d;Z=z/d;}}E.x=X;E.z=Z;return;}
		vise(tx,tz,&dx,&dz);float d=hypotf(dx,dz)+.01f;E.x=dx/d;E.z=dz/d;
	}else if(Nu.on){float dx,dz;if(inter){E.act=fmodf(tk,.4f)<.035f;return;}vise(Nu.e?PORTE_X:BOUR_X+4,Nu.e?PORTE_Z-1.6f:BOUR_Z,&dx,&dz);float d=hypotf(dx,dz)+.01f;E.x=dx/d;E.z=dz/d;
	}else if(USI){float tx=32,tz=116,dx,dz;static bool f4;if(inter==120){E.act=fmodf(tk,.4f)<.035f;return;}
		if(!Us.e){int k=!f4?3:!(Us.van&1)?0:Us.van&4?2:3;tx=VANX[k];tz=VANZ[k]-1.1f;if(Us.co){tx=30;tz=62;if(hypotf(tx-J1.x,tz-J1.z)<1)return;}if(inter==100+k){E.act=fmodf(tk,.8f)<.035f;if(E.act&&k==3)f4=true;return;}}
		if(Us.e==3){tx=BURX;tz=BURZ-1.4f;}
		vise(tx,tz,&dx,&dz);float d=hypotf(dx,dz)+.01f;E.x=dx/d;E.z=dz/d;
	}else if(FAU){float tx=32,tz=120,dx,dz;static float gel_;if(inter>=70&&inter<74){E.act=fmodf(tk,.4f)<.035f;return;}if(inter==90){E.act=fmodf(tk,.4f)<.035f;return;}
		if(Fa.raf&&Fa.abri&&gel_<20){gel_+=1/30.f;return;}if(!Fa.raf)gel_=0;
		if(!Fa.e){for(int k=3;k>=0;k--)if(!(Fa.feu>>k&1)){tx=FUTX[k];tz=FUTZ[k]-1.1f;}
			if(Fa.feu==15){if(Fa.tr>0)return;int bon=-1;static bool f3;for(int c=1;c<8&&bon<0;c++){int l=Fa.lam;static const int M_[3]={3,6,2};for(int k=0;k<3;k++)if(c>>k&1)l^=M_[k];if(l==7)for(int k=0;k<3;k++)if(c>>k&1){bon=k;break;}}if(!f3)bon=2;tx=LEVX[bon];tz=LEVZ[bon]-1;if(inter==80+bon){E.act=fmodf(tk,.8f)<.035f;if(E.act)f3=true;return;}}}
		if(Fa.e==3){tx=CONX;tz=CONZ;}
		vise(tx,tz,&dx,&dz);float d=hypotf(dx,dz)+.01f;E.x=dx/d;E.z=dz/d;
	}else if(BAS){float tx=PORTE_X,tz=114,dx,dz;
#ifdef ALARME
		static float at_;if(at_==0)for(int i=0;i<12;i++)en[i].e=E_RIEN;at_+=.0001f;if(J1.z>30&&J1.z<62&&at_<25){at_+=1/30.f;tx=pjX(1);tz=pjZ(1);vise(tx,tz,&dx,&dz);E.x=dx;E.z=dz;return;}
#endif
		if(inter>=50&&inter!=61){E.act=fmodf(tk,.4f)<.035f;return;}if(!Ba.e){float b=1e9;for(int i=0;i<3;i++)if(!(Ba.cel>>i&1)&&CELZ[i]<b){b=CELZ[i];tx=CELX[i]+CELS[i]*2.6f;tz=b;}}if(Ba.e==2){tx=CHEMINS[4][130]+2;tz=130;for(int i=12;i<NE;i++)if(en[i].e<E_MORT){tx=en[i].x;tz=en[i].z;break;}}if(Ba.e==3){tx=QGX;tz=QGZ-3.5f;}
		vise(tx,tz,&dx,&dz);float d=hypotf(dx,dz)+.01f;E.x=dx/d;E.z=dz/d;
	}else if(FLE){float tx=CHEMINS[3][66]+1,tz=65,dx,dz;if(inter==40){E.act=fmodf(tk,.4f)<.035f;return;}if(Fl.e==1&&Fl.vu){tx=QUAIX+1;tz=QUAIZ;}if(Fl.e==2){tx=CHEMINS[3][109];tz=109.5f;}if(Fl.e>=3){tx=PORTE_X;tz=Fl.vu==3&&Fl.e==3?138:156;}
		static int pl;if(Fl.e==1&&J1.z>44&&J1.z<50&&pl<45){pl++;E.x=1;return;}   // une fois, exprès, sur la glace noire
		vise(tx,tz,&dx,&dz);float d=hypotf(dx,dz)+.01f;E.x=dx/d;E.z=dz/d;if(case_(J1.x,J1.z)&12){E.x-=J1.vx/4.6f*.35f;E.z-=J1.vz/4.6f*.35f;}
	}else if(zone){float tx=J1.x,tz=J1.z,dx,dz;
		if(V.etape==0||V.etape==3){tx=VERA_X;tz=VERA_Z;}else if(V.etape==1){if(V.phase==2){static bool f2;int k=V.seq[V.pos];if(V.ronde==1&&!f2){k=(k+1)&3;if(inter==10+k&&fmodf(tk,.4f)<.035f)f2=true;}tx=CLOX[k];tz=CLOZ[k]-1.1f;if(inter==10+k){E.act=fmodf(tk,.4f)<.035f;return;}}else{tx=BOUR_X+4;tz=BOUR_Z;}}
		else if(V.etape>=8){tx=PORTE_X;tz=155;}
		else if(V.etape>=5){tx=COFX;tz=COFZ-1;if(inter==8){E.act=fmodf(tk,.4f)<.035f;return;}}
		else if(V.etape==4){float b=1e9;tx=PORTE_X;tz=155;for(int i=0;i<5;i++)if(!(V.ecl>>i&1)){float q=hypotf(ECLX[i]-J1.x,ECLZ[i]-J1.z);if(q<b){b=q;tx=ECLX[i];tz=ECLZ[i];}}}
		vise(tx,tz,&dx,&dz);float d=hypotf(dx,dz)+.01f;if(inter==6&&V.etape!=4)E.act=fmodf(tk,.4f)<.035f;else if(d>.15f){E.x=dx/d;E.z=dz/d;}if(hypotf(tx-J1.x,tz-J1.z)<.5f)return;
	}else{float tx,tz=fminf(J1.z+4,L-2);tx=CHEMINS[zone][(int)tz];
		if(!Q.lu&&J1.z>66){tx=INDICE_X;tz=INDICE_Z;}
		else if(!Q.ouvert&&J1.z>94){static bool faux;int k=!faux?2:Q.suite;if(k>2)k=2;tx=BX[k];tz=BZ[k]-1.1f;if(Q.refus>0){faux=true;}}
		else if(J1.z>138&&!Q.fini){tx=MEMX;tz=MEMZ;}
		float dx=tx-J1.x,dz=tz-J1.z,d=hypotf(dx,dz)+.01f;if(inter&&!(inter==1&&Q.lu)){E.act=fmodf(tk,.4f)<.035f;}
		E.x=dx/d;E.z=dz/d;if(d<.4f)E.x=E.z=0;}
	if(hypotf(J1.x-px,J1.z-pz)>.6f){px=J1.x;pz=J1.z;bloc=0;}else bloc+=1/30.f;
	if(bloc>1.2f){ev=.7f;bloc=0;cote=-cote;}if(ev>0){ev-=1/30.f;float a=E.x,b=E.z;E.x=b*cote+a*.3f;E.z=-a*cote+b*.3f;}
}
#endif
static const struct{int x,y,w,h;const char*k,*n;}BT[4]={{124,122,92,38,"B","Épées"},{220,122,92,38,"Y","Pistolet"},{124,164,92,38,"X","Cristal"},{220,164,92,38,"A","Esquive"}};
static void entrees(void){
	hidScanInput();u32 d=hidKeysDown(),h=hidKeysHeld();circlePosition c;hidCircleRead(&c);touchPosition t;hidTouchRead(&t);
	E=(Entree){0};float sx=c.dx/150.f,sy=c.dy/150.f;
	float n=hypotf(sx,sy);if(n<.18f)sx=sy=n=0;if(n>1){sx/=n;sy/=n;}
	E.sx=sx;E.sy=sy;E.x=sinf(cam.a)*sy-cosf(cam.a)*sx;E.z=cosf(cam.a)*sy+sinf(cam.a)*sx;
	if(h&(KEY_L|KEY_CSTICK_LEFT|KEY_ZL))E.cam+=1;if(h&(KEY_R|KEY_CSTICK_RIGHT|KEY_ZR))E.cam-=1;if(h&KEY_CSTICK_UP)E.camy-=1;if(h&KEY_CSTICK_DOWN)E.camy+=1;
	E.coup=d&KEY_B;E.tir=d&KEY_Y;E.tirH=h&KEY_Y;E.act=d&KEY_A;E.cri=h&KEY_X;E.criD=d&KEY_X;E.pause=d&KEY_START;E.chg=d&KEY_DRIGHT?1:d&KEY_DLEFT?-1:0;E.ten=d&KEY_DUP;if(d&KEY_TOUCH&&(Cos[0].la||Cos[1].la)&&t.px>=124&&t.py>=78&&t.py<118)E.chg=1;E.ok=d&(KEY_A|KEY_B|KEY_START|KEY_TOUCH);
	if(h&KEY_TOUCH)for(int i=0;i<4;i++)if(t.px>=BT[i].x&&t.px<BT[i].x+BT[i].w&&t.py>=BT[i].y&&t.py<BT[i].y+BT[i].h){if(i==2){E.cri=true;if(d&KEY_TOUCH)E.criD=true;}else if(i==1&&J1.act==A_VISEE)E.tirH=true;else if(d&KEY_TOUCH){if(!i)E.coup=true;if(i==1)E.tir=E.tirH=true;if(i==3)E.act=true;}}
}

static bool combat(void);static void libere(int k);static void allume(int k);static void levier(int k);static void vanne(int k);static void verse(int k);
static void majJoueur(float dt){
	J1.t+=dt;J1.inv-=dt;J1.flash-=dt;float n=hypotf(E.x,E.z);Pose c={0};c.pg[0]=c.pg[1]=1.05f;float vit=0;
	// objet à portée
	if(ETE){E.coup=E.tir=E.cri=E.criD=E.ten=false;E.chg=0;}if(J1.act!=A_VISEE)Vi.on=false;
	inter=0;if(J1.act==A_LIBRE&&ETE){for(int i=0;i<4;i++)if(!(So.m>>i&1)&&hypotf(J1.x-obsX(i),J1.z-obsZ(i))<1.8f)inter=20+i;if(!(So.m&16)&&hypotf(J1.x-VERA_X,J1.z-VERA_Z)<2.1f)inter=7;}
	else if(J1.act==A_LIBRE&&Nu.on){if(!Nu.e&&hypotf(J1.x-BOUR_X-3.3f,J1.z-BOUR_Z)<2.2f)inter=9;if(Nu.e==1&&hypotf(J1.x-PORTE_X,J1.z-PORTE_Z)<2.4f)inter=30;}
	else if(J1.act==A_LIBRE&&zone==1){if(hypotf(J1.x-VERA_X,J1.z-VERA_Z)<2.1f&&(V.etape==0||V.etape==3||V.etape==4))inter=6;if(V.etape==5&&hypotf(J1.x-COFX,J1.z-COFZ)<1.9f)inter=8;if(V.etape==1&&V.phase==2)for(int i=0;i<4;i++)if(hypotf(J1.x-CLOX[i],J1.z-CLOZ[i])<1.7f)inter=10+i;}
	else if(J1.act==A_LIBRE&&BAS){for(int i=0;i<3;i++)if(!(Ba.cel>>i&1)&&!combat()&&hypotf(J1.x-CELX[i]-CELS[i]*2.6f,J1.z-CELZ[i])<1.9f)inter=50+i;if(Ba.e==3&&hypotf(J1.x-QGX,J1.z-QGZ+3.6f)<1.8f)inter=60;else if(Ba.e==3&&hypotf(J1.x-Ba.mx,J1.z-Ba.mz)<2.3f)inter=61;}
	else if(J1.act==A_LIBRE&&USI){if(!Us.e&&!Us.co)for(int i=0;i<4;i++)if(hypotf(J1.x-VANX[i],J1.z-VANZ[i])<1.6f)inter=100+i;if(Us.e==2)for(int i=0;i<3;i++)if(Us.cu[i]<=0&&hypotf(J1.x-LCUX[i],J1.z-LCUZ[i])<1.7f)inter=110+i;if(Us.e==3&&hypotf(J1.x-BURX,J1.z-BURZ)<2.3f)inter=120;}
	else if(J1.act==A_LIBRE&&FAU){for(int i=0;i<4;i++)if(!(Fa.feu>>i&1)&&hypotf(J1.x-FUTX[i],J1.z-FUTZ[i])<1.7f)inter=70+i;if(!Fa.e)for(int i=0;i<3;i++)if(hypotf(J1.x-LEVX[i],J1.z-LEVZ[i])<1.6f)inter=80+i;if(Fa.e==3&&hypotf(J1.x-CONX,J1.z-CONZ)<2.2f)inter=90;}
	else if(J1.act==A_LIBRE&&FLE){if(Fl.e==1&&Fl.vu&&hypotf(J1.x-QUAIX,J1.z-QUAIZ)<2.3f)inter=40;}
	else if(J1.act==A_LIBRE&&!zone){if(hypotf(J1.x-INDICE_X,J1.z-INDICE_Z)<1.9f)inter=1;for(int i=0;i<3;i++)if(!Q.feu[i]&&!Q.ouvert&&hypotf(J1.x-BX[i],J1.z-BZ[i])<1.6f)inter=2+i;if(!Q.fini&&hypotf(J1.x-MEMX,J1.z-MEMZ)<2&&en[12].e>=E_MORT)inter=5;}
	if(J1.mun<=0){J1.rech-=dt;if(J1.rech<=0){J1.mun=MUN[J1.qui];son(S_BIP,.5f);}}
	bool agit=J1.act==A_LIBRE||(J1.act==A_COUP&&J1.t>.26f);const bool el=J1.qui==1,gh=J1.qui==2;
	if(el&&J1.act!=A_CRI)J1.cri=fminf(100,J1.cri+dt*5);
	if(E.ten&&gh){Po.sel=(Po.sel+1)%3;son(S_BIP,.6f);}
	else if(E.ten&&Cos[0].la){tenueE^=1;son(S_CRISTAL,.4f);int k=Cos[1].la&&Cos[1].qui==1;float X=el?J1.x:Cos[k].x,Z=el?J1.z:Cos[k].z;gerbe(X,sol(X,Z)+1,Z,16,1.6f,.4f,0x40FF90FF,true);}
	if(E.chg&&change(E.chg))return;
	if(E.act&&inter&&J1.act==A_LIBRE){J("action %d",inter);
		if(inter==60)dlg("bureau",versFaub);
		else if(inter==61)dlg("prisonnier",NULL);
		else if(inter==120)dlg("document",finMem);
		else if(inter>=110)verse(inter-110);
		else if(inter>=100)vanne(inter-100);
		else if(inter==90)dlg("convoi",versUsine);
		else if(inter>=80)levier(inter-80);
		else if(inter>=70)allume(inter-70);
		else if(inter>=50)libere(inter-50);
		else if(inter==40)dlg("ghost",rejoint);
		else if(inter==6){if(V.etape==0)dlg("vera1",vers2);else if(V.etape==3)dlg("vera2",cle);else dlg("vera3",NULL);}
		else if(inter==9){Nu.e=1;Nu.v=0;V.bb=1;son(S_BOURDON,1);repX=J1.x;repZ=J1.z;sauve();J("tocsin");dlg("nuit_cloche",NULL);}
		else if(inter==30){J1.a=atan2f(PORTE_X-J1.x,136-J1.z);plan=true;for(int i=0;i<NE;i++)if(en[i].e<E_MORT)en[i].e=E_RIEN;memset(ba,0,sizeof ba);dlg("nuit_porte",boum);}
		else if(inter==8)dlg("rapport",lanceEmb);
		else if(inter==7){So.m|=16;repX=J1.x;repZ=J1.z;sauve();dlg("vera_ete",NULL);}
		else if(inter>=20){So.quoi=inter-20;J1.act=A_OBS;J1.t=0;J1.vx=J1.vz=0;}
		else if(inter>=10){int k=inter-10;V.br[k]=1;son(S_CL0+k,1);gerbe(CLOX[k],sol(CLOX[k],CLOZ[k])+1.7f,CLOZ[k],8,2,.3f,0xFFC060FF,true);
			if(V.seq[V.pos]==k){if(++V.pos>=3+V.ronde){V.ronde++;V.phase=0;V.t=-1.2f;V.pos=0;J("ronde %d",V.ronde);if(V.ronde==1){V.vague=true;static const int TY[3]={0,1,0};for(int i=0;i<3;i++)apparait(13+i,TY[i],CLOX[i]*1.f,CLOZ[i]+(i<2?-5:4));dlg("vague",NULL);}
				if(V.ronde>=3){V.etape=2;sonneur();repX=J1.x;repZ=J1.z;sauve();son(S_BOURDON,1);dlg("sonneur",NULL);}}}
			else{son(S_RATE,.9f);V.phase=0;V.t=-1;V.pos=0;J("fausse note");}}
		else if(inter==1){Q.lu=true;dlg("indice",NULL);}
		else if(inter==5){Q.fini=true;dlg("memoire",flash_);}
		else{int k=inter-2;if(k==Q.suite){Q.feu[k]=true;Q.suite++;son(S_FEU,1);gerbe(BX[k],sol(BX[k],BZ[k])+1.2f,BZ[k],14,3,.4f,0xFF8030FF,true);if(Q.suite==3){son(S_GLACE,1);Q.ouvert=true;J("porte ouverte");}}
			else{son(S_FEU,.5f);son(S_RATE,.9f);Q.suite=0;Q.refus=1;memset(Q.feu,0,3);for(int i=0;i<40;i++)part(J1.x+hasard(-7,7),sol(J1.x,J1.z)+hasard(.3f,3),J1.z+hasard(-5,5),9,.4f,0,.9f,.3f,0,0xE8E4FF90,T_HALO,false);dlg("rate",NULL);}}
	}else if(E.act&&agit){J1.act=A_ESQ;J1.t=0;J1.inv=.34f;if(n>.2f)J1.a=atan2f(E.x,E.z);son(S_EPEE,.35f);for(int i=0;i<6;i++)part(J1.x,sol(J1.x,J1.z)+.1f,J1.z,hasard(-1.5f,1.5f),hasard(.5f,1.5f),hasard(-1.5f,1.5f),.5f,.35f,-3,0xE8E4FFB0,T_HALO,false);}
	else if(E.coup){if(agit&&J1.act==A_LIBRE){J1.act=A_COUP;J1.t=0;J1.combo=0;J1.fait=J1.suite=false;goto elan;}else if(J1.act==A_COUP)J1.suite=true;}
	else if(E.tir&&agit&&gh){if(J1.mun>0){J1.act=A_VISEE;J1.t=0;Vi.on=false;}else son(S_BIP,.3f);}
	else if(gh&&E.criD&&agit){J1.act=A_POT;J1.t=0;J1.fait=false;}
	else if(E.tir&&agit&&el){if(J1.cri>=16){ // téléportation : derrière l'ennemi visé, sinon droit devant
		float dir=n>.2f?atan2f(E.x,E.z):J1.a,tx=J1.x,tz=J1.z;Ennemi*e=proche(12,1.6f,dir);bool ok=false;
		if(e){float b=atan2f(e->x-J1.x,e->z-J1.z);for(int k=0;k<8&&!ok;k++){float c2=b+(k&1?1:-1)*((k+1)/2)*PI/4;tx=e->x+sinf(c2)*1.35f;tz=e->z+cosf(c2)*1.35f;ok=libre(tx,tz,.36f);}}
		if(!ok){e=NULL;for(float q=.5f;q<=6;q+=.5f){float x=J1.x+sinf(dir)*q,z=J1.z+cosf(dir)*q;if(case_(x,z)&2)break;if(libre(x,z,.36f)){tx=x;tz=z;ok=true;}}J1.a=dir;}
		if(ok){J1.cri-=16;gerbe(J1.x,sol(J1.x,J1.z)+1,J1.z,16,3,.4f,0x40FF90FF,true);cam.ox+=J1.x-tx;cam.oz+=J1.z-tz;J1.x=tx;J1.z=tz;gerbe(tx,sol(tx,tz)+1,tz,16,3,.4f,0x40FF90FF,true);son(S_CRISTAL,.6f);J1.act=A_TELE;J1.t=0;J1.inv=.4f;J1.vx=J1.vz=0;if(e){J1.a=atan2f(e->x-tx,e->z-tz);cam.vise=.6f;touche(e,9,e->x-tx,e->z-tz,1.5f);}}}
		else son(S_BIP,.3f);}
	else if(E.tir&&agit&&J1.mun>0){Ennemi*e=proche(15,1.5f,n>.2f?atan2f(E.x,E.z):J1.a);if(e)J1.a=atan2f(e->x-J1.x,e->z-J1.z);J1.act=A_TIR;J1.t=0;J1.mun--;J1.rech=1.3f;son(S_TIR,.7f);tire(J1.x+sinf(J1.a)*.85f-cosf(J1.a)*.25f,sol(J1.x,J1.z)+1.42f,J1.z+cosf(J1.a)*.85f+sinf(J1.a)*.25f,e?atan2f(e->x-(J1.x+sinf(J1.a)*.85f-cosf(J1.a)*.25f),e->z-(J1.z+cosf(J1.a)*.85f+sinf(J1.a)*.25f)):J1.a,30,9,true);}
	else if(E.cri&&agit&&!gh&&J1.cri>8){J1.act=A_CRI;J1.t=0;son(S_CRISTAL,.8f);}
	if(0){elan:;Ennemi*e=proche(4.2f,PI,J1.a);if(e)J1.a=atan2f(e->x-J1.x,e->z-J1.z);else if(n>.2f)J1.a=atan2f(E.x,E.z);son(S_EPEE,.8f);}
	switch(J1.act){
	case A_LIBRE:{vit=n*4.6f;if(n>.05f){float d=angd(J1.a,atan2f(E.x,E.z));J1.a+=d*fminf(1,dt*13);float av=J1.ph;J1.ph+=dt*(4.5f+6.5f*n);if((int)(av/PI)!=(int)(J1.ph/PI)){son(S_PAS,.5f);for(int i=0;i<2;i++)part(J1.x,sol(J1.x,J1.z)+.08f,J1.z,hasard(-.8f,.8f),hasard(.4f,1),hasard(-.8f,.8f),.4f,.2f,-3,0xE8E4FF90,T_HALO,false);}course(&c,J1.ph,n);c.pg[0]=c.pg[1]=1.0f+.3f*n;c.ar[0]=c.ar[1]=.28f;}
		else{float s=sinf(temps*2);c.bas=-.015f+.008f*s;c.lp[0]=.10f;c.lp[1]=-.08f;c.lk[0]=c.lk[1]=.08f;c.ap[0]=.05f+.03f*s;c.ap[1]=.02f+.03f*s;c.ae[0]=c.ae[1]=.28f;c.ar[0]=c.ar[1]=.2f;c.hx=.02f*s;c.hy=.18f*sinf(temps*.6f);}
		float ad=case_(J1.x,J1.z)&12?3.4f:12;float vm=4.6f*(1-.38f*Fa.froid);J1.vx=lerp(J1.vx,E.x*vm,fminf(1,dt*ad));J1.vz=lerp(J1.vz,E.z*vm-(Fa.abri?0:1.1f*Fa.v),fminf(1,dt*ad));}break;   // la glace fait glisser
	case A_OBS:J1.vx=J1.vz=0;c.bas=-.40f;c.lp[0]=1.4f;c.lk[0]=1.5f;c.lp[1]=.1f;c.lk[1]=1.6f;c.tx=.2f;c.ap[0]=c.ap[1]=1.9f;c.ae[0]=c.ae[1]=1.9f;c.ar[0]=c.ar[1]=-.25f;c.hy=.5f*sinf(J1.t*3);
		if(J1.t>1.7f){char k[8];snprintf(k,8,"obs%d",So.quoi);So.m|=1<<So.quoi;J1.act=A_LIBRE;repX=J1.x;repZ=J1.z;son(S_NIVEAU,.5f);J("observe %d",So.quoi);sauve();dlg(k,NULL);}break;
	case A_TELE:c.bas=-.2f;c.tx=.3f;c.lp[0]=.6f;c.lp[1]=-.4f;c.lk[0]=.7f;c.lk[1]=.5f;c.ap[0]=c.ap[1]=-.5f;c.ar[0]=c.ar[1]=.6f;if(J1.t>.16f)J1.act=A_LIBRE;break;
	case A_COUP:{static const float DV[3][3]={{.36f,.36f,.56f},{.28f,.28f,.50f},{.42f,.42f,.62f}},DD[3][3]={{10,10,18},{12,12,24},{7,7,15}};const float*DU=DV[J1.qui],*DG=DD[J1.qui];float u=J1.t/DU[J1.combo],s=clampf((J1.t-.07f)/.13f,0,1);s=s*s*(3-2*s);
		c.bas=-.08f;c.lp[0]=.55f;c.lp[1]=-.5f;c.lk[0]=.45f;c.lk[1]=.3f;c.tx=.18f;
		if(el){c.ae[0]=c.ae[1]=1.9f;c.ap[0]=c.ap[1]=.95f;c.ar[0]=c.ar[1]=.1f;if(J1.combo<2){int k=J1.combo?0:1,g=k?1:-1;c.ty=lerp(-.6f,.65f,s)*g;c.ap[k]=lerp(.5f,1.55f,s);c.ae[k]=lerp(2.1f,.05f,s);c.ar[k]=lerp(.3f,-.15f,s);}
			else{c.tx=lerp(.2f,-.45f,s);c.ty=lerp(-.7f,.5f,s);c.lp[1]=lerp(-.7f,1.75f,s);c.lk[1]=lerp(1.5f,.05f,s);c.lp[0]=-.15f;c.lk[0]=.3f;c.bas=-.06f;}}
		else if(gh){c.ap[1]=1.15f;c.ae[1]=.6f;c.ar[1]=-.1f;c.ap[0]=1.35f;c.ae[0]=.25f;c.ar[0]=-.45f;if(J1.combo<2)c.ty=lerp(-1.f,1.f,s)*(J1.combo?-1:1);else{c.tx=lerp(-.25f,.5f,s);c.pg[1]=lerp(-.8f,.5f,s);}}
		else if(J1.combo==0){c.ty=lerp(-.8f,.9f,s);c.ap[1]=1.35f;c.ar[1]=lerp(1.2f,-.7f,s);c.ae[1]=.15f;c.pg[1]=0.1f;c.ap[0]=-.5f;c.ae[0]=.8f;c.ar[0]=.5f;c.pg[0]=.9f;}
		else if(J1.combo==1){c.ty=lerp(.8f,-.9f,s);c.ap[0]=1.35f;c.ar[0]=lerp(1.2f,-.7f,s);c.ae[0]=.15f;c.pg[0]=0.1f;c.ap[1]=-.5f;c.ae[1]=.8f;c.ar[1]=.5f;c.pg[1]=.9f;}
		else{c.ap[0]=c.ap[1]=lerp(3.f,.6f,s);c.ae[0]=c.ae[1]=.2f;c.ar[0]=c.ar[1]=lerp(.1f,.3f,s);c.pg[0]=c.pg[1]=lerp(-.5f,.6f,s);c.tx=lerp(-.25f,.55f,s);c.bas=lerp(.05f,-.18f,s);}
		c.hx=-c.tx*.6f;float av=J1.t<.2f?5.5f:0;Ennemi*pr=proche(1.25f,1.2f,J1.a);if((FAU||USI)&&en[12].e<E_MORT&&hypotf(en[12].x-J1.x,en[12].z-J1.z)<2.6f)pr=&en[12];if(pr)av=0;J1.vx=sinf(J1.a)*av;J1.vz=cosf(J1.a)*av;
		if(!J1.fait&&J1.t>.12f){J1.fait=true;float r=(J1.combo==2?2.7f:2.35f)-(el?.35f:0);for(int i=0;i<NE;i++){Ennemi*e=&en[i];if(e->e>=E_MORT)continue;float dx=e->x-J1.x,dz=e->z-J1.z;if(hypotf(dx,dz)<r+(e->type==5?.8f:e->type==4?1.5f:e->type==2?.3f:0)&&fabsf(angd(J1.a,atan2f(dx,dz)))<1.25f)touche(e,DG[J1.combo],dx,dz,J1.combo==2?9:4.5f);}if(J1.combo==2){cam.sec=.12f;son(S_IMPACT,.4f);}}
		if(J1.suite&&J1.combo<2&&u>.72f){J1.combo++;J1.t=0;J1.fait=J1.suite=false;Ennemi*e=proche(4.2f,PI,J1.a);if(e)J1.a=atan2f(e->x-J1.x,e->z-J1.z);else if(n>.2f)J1.a=atan2f(E.x,E.z);son(S_EPEE,.8f);}
		else if(u>=1)J1.act=A_LIBRE;}break;
	case A_VISEE:{ // une pression courte tire tout seul ; maintenir ouvre la lunette
		J1.vx*=1-fminf(1,dt*8);J1.vz*=1-fminf(1,dt*8);
		if(!Vi.on&&E.tirH&&J1.t>.2f){Vi.on=true;Vi.a=cam.a;Vi.p=0;Ennemi*e=proche(26,.7f,cam.a);if(e){float X=e->x-J1.x,Z=e->z-J1.z;Vi.a=atan2f(X,Z);Vi.p=atan2f(sol(e->x,e->z)+1.2f-sol(J1.x,J1.z)-1.55f,hypotf(X,Z));}son(S_BIP,.4f);}
		if(Vi.on){float v=.55f*(1+hypotf(E.sx,E.sy));Vi.a+=(-E.sx*v+E.cam*.5f)*dt;Vi.p=clampf(Vi.p+E.sy*v*dt,-.5f,.95f);J1.a=Vi.a;}
		if(!E.tirH&&J1.t>.06f){float y=sol(J1.x,J1.z)+1.55f;
			if(Vi.on)precis(J1.x,y,J1.z,Vi.a,Vi.p,46);
			else{float dir=n>.2f?atan2f(E.x,E.z):J1.a;Ennemi*e=proche(24,1.1f,dir);if(!e)e=proche(24,1.1f,cam.a);float p=0;J1.a=dir;if(e){float X=e->x-J1.x,Z=e->z-J1.z;J1.a=atan2f(X,Z);p=atan2f(sol(e->x,e->z)+1.2f-y,hypotf(X,Z));}precis(J1.x,y,J1.z,J1.a,p,34);}
			J1.mun--;J1.rech=2.1f;J1.act=A_TIR;J1.t=0;J1.vx=-sinf(J1.a)*1.6f;J1.vz=-cosf(J1.a)*1.6f;}
		c.lp[0]=.25f;c.lp[1]=-.25f;c.lk[0]=.2f;c.lk[1]=.15f;c.bas=-.05f;c.ap[1]=1.15f;c.ae[1]=.6f;c.ar[1]=-.1f;c.ap[0]=1.35f;c.ae[0]=.25f;c.ar[0]=-.45f;c.pg[1]=-Vi.p;break;}
	case A_POT:J1.vx=J1.vz=0;c.ap[0]=1.9f;c.ae[0]=1.9f;c.ar[0]=-.2f;c.hx=J1.t>.25f?-.3f:0;c.tx=-.05f;
		if(!J1.fait&&J1.t>.4f){J1.fait=true;int k=Po.sel;if(!Po.f[k]&&Po.fleur>0){Po.fleur--;Po.f[k]++;}Po.note=2;Po.quoi=k;
			if(!Po.f[k]){Po.quoi=3;son(S_RATE,.8f);}
			else{Po.f[k]--;son(S_CRISTAL,.9f);u32 co=k==0?0xFF4040FF:k==1?0xFFA040FF:0x50FF80FF;gerbe(J1.x,sol(J1.x,J1.z)+1,J1.z,24,3,.35f,co,true);for(int i=0;i<2;i++)if(Cos[i].la)gerbe(Cos[i].x,sol(Cos[i].x,Cos[i].z)+1,Cos[i].z,12,2.4f,.3f,co,true);
				if(k==0)Po.rouge=14;if(k==1)Po.orange=14;
				if(k==2){J1.pv=fminf(J1.pvm,J1.pv+J1.pvm*.45f);for(int i=0;i<3;i++){if(St[i].ko>0)St[i].ko=.01f;else St[i].pv=fminf(St[i].pvm,St[i].pv+St[i].pvm*.45f);}}
				J("fiole %d",k);}}
		if(J1.t>.75f)J1.act=A_LIBRE;break;
	case A_TIR:if(gh){c.ap[1]=1.15f;c.ae[1]=.6f;c.ar[1]=-.1f;c.ap[0]=1.35f;c.ae[0]=.25f;c.ar[0]=-.45f;c.tx=J1.t<.15f?-.2f:0;c.lp[0]=.25f;c.lp[1]=-.25f;c.lk[0]=.2f;J1.vx*=.85f;J1.vz*=.85f;if(J1.t>.5f)J1.act=A_LIBRE;break;}
		c.ap[1]=1.57f;c.ar[1]=0;c.ae[1]=J1.t<.1f?.35f:0;c.ty=.25f;c.lp[0]=.25f;c.lp[1]=-.25f;c.lk[0]=.2f;c.lk[1]=.15f;c.bas=-.05f;c.ap[0]=-.3f;c.ae[0]=.5f;c.ar[0]=.35f;c.hy=-.2f;J1.vx*=.8f;J1.vz*=.8f;if(J1.t>.27f)J1.act=A_LIBRE;break;
	case A_ESQ:{float v=J1.t<.28f?10.5f:3;J1.vx=sinf(J1.a)*v;J1.vz=cosf(J1.a)*v;c.bas=-.38f;c.tx=.9f;c.hx=-.5f;c.lp[0]=1.2f;c.lp[1]=-.7f;c.lk[0]=1.5f;c.lk[1]=.9f;c.ap[0]=c.ap[1]=-1.1f;c.ar[0]=c.ar[1]=.5f;c.pg[0]=c.pg[1]=1.4f;if(J1.t>.38f)J1.act=A_LIBRE;}break;
	case A_CRI:J1.vx=J1.vz=0;c.bas=-.42f;c.lp[0]=1.45f;c.lk[0]=1.55f;c.lp[1]=.1f;c.lk[1]=1.6f;c.tx=.35f;c.hx=.35f;c.ap[0]=.9f;c.ap[1]=.9f;c.ae[0]=c.ae[1]=1.5f;c.ar[0]=c.ar[1]=-.3f;c.pg[0]=c.pg[1]=.2f;
		if(el){c.bas=-.12f;c.lp[0]=.4f;c.lp[1]=-.35f;c.lk[0]=c.lk[1]=.4f;c.tx=.05f;c.hx=0;c.ap[0]=c.ap[1]=1.35f;c.ae[0]=c.ae[1]=.35f;c.ar[0]=c.ar[1]=.5f;J1.cri-=dt*14;if(n>.2f)J1.a+=angd(J1.a,atan2f(E.x,E.z))*fminf(1,dt*8);}
		else{J1.cri-=dt*24;J1.pv=fminf(J1.pvm,J1.pv+dt*15);}if(!el&&hasard(0,1)<dt*20)part(J1.x+hasard(-.6f,.6f),sol(J1.x,J1.z)+.2f,J1.z+hasard(-.6f,.6f),0,hasard(.8f,1.8f),0,.9f,.16f,0,hasard(0,1)<.5f?0xFF5078FF:0xB060FFFF,T_HALO,true);
		if((!E.cri&&J1.t>.35f)||J1.cri<=0){J1.act=A_LIBRE;J1.cri=fmaxf(0,J1.cri);son(S_GLACE,.35f);if(!el)gerbe(J1.x,sol(J1.x,J1.z)+.8f,J1.z,16,4,.13f,0xFF80A8FF,false);}break;
	case A_MAL:J1.vx*=1-dt*7;J1.vz*=1-dt*7;c.tx=-.4f;c.hx=-.3f;c.ap[0]=c.ap[1]=.7f;c.ar[0]=c.ar[1]=.8f;c.lk[0]=c.lk[1]=.4f;c.bas=-.1f;if(J1.t>.3f)J1.act=A_LIBRE;break;
	case A_MORT:J1.vx=J1.vz=0;c.bas=-.55f;c.tx=.8f;c.hx=.6f;c.lp[0]=c.lp[1]=.2f;c.lk[0]=c.lk[1]=1.9f;c.ap[0]=c.ap[1]=.3f;c.pg[0]=c.pg[1]=1.5f;if(J1.t>1.6f){etat=MORT;tEtat=0;}break;}
	if(gh&&(J1.act==A_LIBRE||J1.act==A_POT)){c.ap[1]=.25f;c.ae[1]=1.05f;c.ar[1]=.18f;}
	mele(&J1.p,&c,fminf(1,dt*(J1.act==A_COUP?32:J1.act==A_LIBRE?14:20)));J1.voile=lerp(J1.voile,clampf(hypotf(J1.vx,J1.vz)*.07f,0,.65f)+.05f*sinf(temps*3),fminf(1,dt*6));
	glisse(&J1.x,&J1.z,J1.vx*dt,J1.vz*dt,.35f);
	if(VIL&&(V.etape>=3||ETE)){float dx=J1.x-VERA_X,dz=J1.z-VERA_Z,d=hypotf(dx,dz);if(d<1.05f){if(d<.05f)dx=-1,dz=0,d=1;J1.x=VERA_X+dx/d*1.05f;J1.z=VERA_Z+dz/d*1.05f;}}
	if(BAS&&Ba.e==3){float dx=J1.x-Ba.mx,dz=J1.z-Ba.mz,d=hypotf(dx,dz);if(d<1.1f&&d>.01f)glisse(&J1.x,&J1.z,dx/d*(1.1f-d),dz/d*(1.1f-d),.35f);}
	if(Nu.on)for(int i=0;i<6;i++){float X=CHEMINS[2][(int)FNZ[i]]+FNX[i],dx=J1.x-X,dz=J1.z-FNZ[i],d=hypotf(dx,dz);if(d<1.15f&&d>.01f){J1.x=X+dx/d*1.15f;J1.z=FNZ[i]+dz/d*1.15f;}}
	if(!zone)for(int i=0;i<3;i++){float dx=J1.x-BX[i],dz=J1.z-BZ[i],d=hypotf(dx,dz);if(d<.7f&&d>.01f){J1.x=BX[i]+dx/d*.7f;J1.z=BZ[i]+dz/d*.7f;}}
	(void)vit;
}
static void majCo1(float dt);
static void majCo(float dt){
	Cf.t=fmaxf(0,Cf.t-dt);Cf.cd=fmaxf(0,Cf.cd-dt);Cf.msg=fmaxf(0,Cf.msg-dt);
	for(int k=0;k<3;k++)if(St[k].ko>0){St[k].ko-=dt;if(St[k].ko<=0){St[k].ko=0;St[k].pv=St[k].pvm*.4f;son(S_NIVEAU,.4f);}}
	for(ci=0;ci<2;ci++)majCo1(dt);
	ci=0;}
static void majCo1(float dt){
	if(!Co.la)return;
	const int q=Co.qui;Pose c={0};c.pg[0]=c.pg[1]=1.05f;Co.t+=dt;Co.cd-=dt;float vx=0,vz=0;
	if(St[q].ko>0){c.bas=-.5f;c.tx=.7f;c.hx=.5f;c.lp[0]=1.2f;c.lk[0]=1.6f;c.lp[1]=.1f;c.lk[1]=1.7f;c.ap[0]=c.ap[1]=.4f;c.pg[0]=c.pg[1]=1.5f;}
	else{St[q].pv=fminf(St[q].pvm,St[q].pv+dt*2);St[q].cri=fminf(100,St[q].cri+dt*6);St[q].mun=MUN[q];
		float dx=J1.x-Co.x,dz=J1.z-Co.z,d=hypotf(dx,dz)+.01f;Ennemi*e=NULL;float b=q==2?15:7;bool peine=q==1&&Ba.fa>0;for(int i=0;i<NE;i++)if(!peine&&en[i].e>E_VEILLE&&en[i].e<E_MORT){float u=hypotf(en[i].x-J1.x,en[i].z-J1.z)+.4f*hypotf(en[i].x-Co.x,en[i].z-Co.z);if(u<b){b=u;e=&en[i];}}
		if(Co.act==2){c.lp[0]=.25f;c.lp[1]=-.25f;c.lk[0]=.2f;c.bas=-.05f;c.ap[1]=1.15f;c.ae[1]=.6f;c.ar[1]=-.1f;c.ap[0]=1.35f;c.ae[0]=.25f;c.ar[0]=-.45f;Ennemi*x=&en[Co.cib];float X=x->x-Co.x,Z=x->z-Co.z;if(!Co.fait)Co.a+=angd(Co.a,atan2f(X,Z))*fminf(1,dt*10);
			if(!Co.fait&&Co.t>.55f){Co.fait=true;if(x->e<E_MORT&&voit(Co.x,Co.z,x->x,x->z)){float ar=arret,cr=J1.cri;son(S_FUSIL,.7f);trait(Co.x+sinf(Co.a)*.9f,sol(Co.x,Co.z)+1.4f,Co.z+cosf(Co.a)*.9f,x->x,sol(x->x,x->z)+1.2f,x->z);touche(x,13,X,Z,3);x->marq=6;arret=ar;J1.cri=cr;}}if(Co.t>.95f){Co.act=0;Co.cd=hasard(1.9f,2.8f);}}
		else if(Co.act==1){float s=clampf((Co.t-.08f)/.13f,0,1);c.bas=-.08f;c.lp[0]=.5f;c.lp[1]=-.45f;c.lk[0]=.4f;c.lk[1]=.3f;c.tx=.15f;c.ty=lerp(-.7f,.8f,s);if(q==1){c.ap[1]=lerp(.5f,1.55f,s);c.ae[1]=lerp(2.1f,.05f,s);c.ap[0]=.95f;c.ae[0]=1.9f;}else{c.ap[1]=1.35f;c.ar[1]=lerp(1.2f,-.7f,s);c.ae[1]=.15f;c.pg[1]=.1f;c.ap[0]=-.4f;c.ae[0]=.7f;}
			if(!Co.fait&&Co.t>.13f){Co.fait=true;Ennemi*x=&en[Co.cib];float X=x->x-Co.x,Z=x->z-Co.z;if(x->e<E_MORT&&hypotf(X,Z)<(x->type>=4?3.9f:2.5f)){float ar=arret,cr=J1.cri;touche(x,DIT?8:5,X,Z,2);arret=ar;J1.cri=cr;}}if(Co.t>.36f){Co.act=0;Co.cd=hasard(1.0f,1.6f);}}
		else{float ec=ci?-1.8f:1.9f,re=ci?1.1f:.3f,tx=J1.x-sinf(J1.a)*re-cosf(J1.a)*ec,tz=J1.z-cosf(J1.a)*re+sinf(J1.a)*ec,ar=.5f;float le=99;
			if(e&&q==2){float X=e->x-Co.x,Z=e->z-Co.z,l=hypotf(X,Z);if(l<4){tx=Co.x-X;tz=Co.z-Z;}if(Co.cd<0&&l<15&&voit(Co.x,Co.z,e->x,e->z)){Co.act=2;Co.t=0;Co.fait=false;Co.cib=e-en;}}   // Ghost reste loin et tire
			else if(e){float ux=e->x-J1.x,uz=e->z-J1.z,ul=hypotf(ux,uz)+.01f,R=e->type==5?2.2f:e->type==4?3.f:e->type==2?1.9f:1.5f;ux/=ul;uz/=ul;float co=(Co.x-J1.x)*uz-(Co.z-J1.z)*ux>0?1:-1;tx=e->x+uz*co*R;tz=e->z-ux*co*R;ar=.25f;le=hypotf(e->x-Co.x,e->z-Co.z)-R;}   // il attaque par le côté
			float x=tx-Co.x,z=tz-Co.z,l=hypotf(x,z)+.01f,v=clampf((l-ar)*2.2f,0,1);if((!e&&d<2.4f)||(peine&&d<12))v=0;if(e&&q!=2&&le<.4f&&(l<.9f||Co.cd<-1.2f)&&Co.cd<0){Co.act=1;Co.t=0;Co.fait=false;Co.cib=e-en;Co.a=atan2f(e->x-Co.x,e->z-Co.z);son(S_EPEE,.4f);}
			vx=x/l*v*5;vz=z/l*v*5;if(v>.05f){Co.a+=angd(Co.a,atan2f(x,z))*fminf(1,dt*10);Co.ph+=dt*(4.5f+6.5f*v);course(&c,Co.ph,v);c.pg[0]=c.pg[1]=1.3f;c.ar[0]=c.ar[1]=.26f;}
			else{if(e)Co.a+=angd(Co.a,atan2f(e->x-Co.x,e->z-Co.z))*fminf(1,dt*8);float s=sinf(temps*2+2);c.bas=-.015f+.008f*s;c.lp[0]=.08f;c.lp[1]=-.10f;c.lk[0]=c.lk[1]=.08f;c.ap[0]=c.ap[1]=.04f+.03f*s;c.ae[0]=c.ae[1]=.3f;c.ar[0]=c.ar[1]=.2f;c.hy=.2f*sinf(temps*.5f+1);}}
		if(peine){c.hx=.6f;c.tx=.12f;c.ap[0]=c.ap[1]=.05f;c.ae[0]=c.ae[1]=.1f;c.hy=0;}if(d>7&&!peine)Co.loin+=dt;else Co.loin=0;if(d>13||Co.loin>1.6f){for(int k=0;k<8;k++){float a=J1.a+PI+k*PI/4,x=J1.x+sinf(a)*1.4f,z=J1.z+cosf(a)*1.4f;if(libre(x,z,.35f)){gerbe(Co.x,sol(Co.x,Co.z)+1,Co.z,10,2,.4f,0x40FF90FF,true);Co.x=x;Co.z=z;Co.loin=0;Co.act=0;gerbe(x,sol(x,z)+1,z,12,2,.4f,0x40FF90FF,true);break;}}}
		if(d<.75f){vx-=dx/d*2;vz-=dz/d*2;}if(Cos[ci^1].la){float X=Co.x-Cos[ci^1].x,Z=Co.z-Cos[ci^1].z,l=hypotf(X,Z)+.01f;if(l<.9f){vx+=X/l*2;vz+=Z/l*2;}}if(q==2&&Co.act!=2){c.ap[1]=.25f;c.ae[1]=1.05f;c.ar[1]=.18f;}}
	glisse(&Co.x,&Co.z,vx*dt,vz*dt,.33f);mele(&Co.p,&c,fminf(1,dt*(Co.act?30:13)));Co.voile=lerp(Co.voile,clampf(hypotf(vx,vz)*.07f,0,.65f)+.05f*sinf(temps*3),fminf(1,dt*6));
}
static void arriveE(void){ // Elior se téléporte en plein combat
	Q.elior=Co.la=true;for(int k=0;k<8;k++){float a=J1.a+(k&1?1:-1)*((k+1)/2)*PI/4+PI/2;Co.x=J1.x+sinf(a)*1.6f;Co.z=J1.z+cosf(a)*1.6f;if(libre(Co.x,Co.z,.36f))break;}
	Co.a=J1.a;St[1].pv=St[1].pvm;St[1].cri=100;St[1].mun=6;Co.act=0;Co.cd=.5f;float y=sol(Co.x,Co.z);gerbe(Co.x,y+1,Co.z,40,5,.5f,0x40FF90FF,true);son(S_CRISTAL,1);son(S_IMPACT,.6f);cam.sec=.2f;
	for(int i=0;i<NE;i++){Ennemi*e=&en[i];float x=e->x-Co.x,z=e->z-Co.z,q=hypotf(x,z)+.01f;if(e->e<E_MORT&&e->type!=2&&q<6){e->kx=x/q*11;e->kz=z/q*11;e->e=E_MAL;e->t=-.6f;}}
	memset(ba,0,sizeof ba);dlg("elior",sauve);}
static void majBlinde(Ennemi*e,float dt){ // il roule et tire ; puis il vise, fonce, et s'assomme contre ce qu'il percute
	e->t+=dt;e->flash-=dt;e->marq=fmaxf(0,e->marq-dt);Fa.sol_-=dt;float dx=J1.x-e->x,dz=J1.z-e->z,d=hypotf(dx,dz)+.01f,dir=atan2f(dx,dz),v=0;bool vif=J1.act!=A_MORT;
	if(e->e<E_MAL&&vif&&(Fa.tir-=dt)<.45f&&e->e!=E_FRAPPE){int n=Fa.tir/.15f;if(n!=(int)((Fa.tir+dt)/.15f)&&Fa.tir>0){float a=dir+hasard(-.05f,.05f);son(S_FUSIL,.6f);tire(e->x+sinf(a)*1.9f,sol(e->x,e->z)+1.35f,e->z+cosf(a)*1.9f,a,17,8,false);}if(Fa.tir<=0)Fa.tir=hasard(2.2f,3.2f);}
	switch(e->e){
	case E_VEILLE:e->e=E_CHASSE;break;
	case E_CHASSE:{float q=angd(e->a,dir);e->a+=clampf(q,-dt*1.15f,dt*1.15f);v=d<7.5f?-3.4f:3.2f;if(d<7.5f&&e->kx>.5f)v=0;if(e->t>(d<6&&e->kx<.5f?5.f:2.8f)&&fabsf(q)<.22f&&d<24&&vif){e->e=E_VISE;e->t=0;son(S_BOURDON,.7f);}}break;
	case E_VISE:e->a+=clampf(angd(e->a,dir),-dt*.8f,dt*.8f);if(e->t>1.05f){e->e=E_FRAPPE;e->t=0;e->fait=false;son(S_FEU,1);son(S_IMPACT,.7f);}break;
	case E_FRAPPE:v=13.5f;if(e->t>2.4f){e->e=E_REPOS;e->t=0;}break;
	case E_REPOS:if(e->t>.9f){e->e=E_CHASSE;e->t=0;}break;
	case E_MAL:if(hasard(0,1)<dt*22)part(e->x-sinf(e->a)*2+hasard(-.5f,.5f),sol(e->x,e->z)+1.6f,e->z-cosf(e->a)*2+hasard(-.5f,.5f),0,hasard(1,2.4f),0,1.2f,.5f,0,0x40384890,T_HALO,false);if(e->t>4.6f){e->e=E_CHASSE;e->t=0;}break;
	case E_MORT:if(e->t<2.6f&&hasard(0,1)<dt*26){float X=e->x+hasard(-1.4f,1.4f),Z=e->z+hasard(-1.8f,1.8f);part(X,sol(X,Z)+hasard(.5f,2),Z,0,hasard(1,3),0,.8f,.7f,0,0xFF7020FF,T_HALO,true);}break;}
	if(e->e==E_CHASSE&&e->t<dt*1.5f)e->kx=0;if(v!=0){float av=e->x,bz=e->z,X=sinf(e->a)*v*dt,Z=cosf(e->a)*v*dt;glisse(&e->x,&e->z,X,Z,1.35f);float fait=hypotf(e->x-av,e->z-bz);if(v<0&&fait<-v*dt*.4f)e->kx+=dt;if(e->e==E_CHASSE&&v>0&&fait<v*dt*.4f)e->a+=dt*1.6f*(angd(e->a,atan2f(32-e->x,130-e->z))>0?1:-1);
		if(e->e==E_FRAPPE&&fait<v*dt*.7f&&e->t>.06f){e->e=E_MAL;e->t=0;cam.sec=.6f;son(S_IMPACT,1);son(S_GLACE,.6f);gerbe(e->x+sinf(e->a)*2,sol(e->x,e->z)+1,e->z+cosf(e->a)*2,34,7,.22f,0xD8C8D0FF,false);nombre(e->x,sol(e->x,e->z)+3,e->z,-3,C2D_Color32(255,226,120,255));J("Blinde sonne");}
		e->ph+=v*dt;if(hasard(0,1)<dt*fabsf(v)*4)part(e->x-sinf(e->a)*2.2f+hasard(-1.3f,1.3f),sol(e->x,e->z)+.2f,e->z-cosf(e->a)*2.2f,hasard(-1,1),hasard(.6f,2),hasard(-1,1),.6f,.4f,-3,0xE8E4FFA0,T_HALO,false);}
	if(e->e==E_FRAPPE)for(int i=0;i<NE;i++){Ennemi*o=&en[i];if(o!=e&&o->e<E_MORT&&hypotf(o->x-e->x,o->z-e->z)<2)touche(o,20,o->x-e->x,o->z-e->z,8);}
	{float c=cosf(e->a),k=sinf(e->a),u=dx*c-dz*k,w=dx*k+dz*c,mu=1.35f+.4f,mw=2.5f+.35f;
		if(fabsf(u)<mu&&fabsf(w)<mw){if(e->e==E_FRAPPE&&!e->fait&&w>0){e->fait=true;blesse(24,k,c);}float pu=mu-fabsf(u),pw=mw-fabsf(w),mx=0,mz=0;if(pu<pw){float g=u>0?pu:-pu;mx=g*c;mz=-g*k;}else{float g=w>0?pw:-pw;mx=g*k;mz=g*c;}glisse(&J1.x,&J1.z,mx,mz,.35f);}}
}
static void majColosse(Ennemi*e,float dt){ // lent et lourd ; seul le métal en fusion ouvre son blindage
	if(e->e<E_RIEN)e->t+=dt;e->flash-=dt;e->marq=fmaxf(0,e->marq-dt);Us.sol_-=dt;float dx=J1.x-e->x,dz=J1.z-e->z,d=hypotf(dx,dz)+.01f,dir=atan2f(dx,dz),v=0;bool vif=J1.act!=A_MORT;Pose c={0};float y=sol(e->x,e->z);
	switch(e->e){
	case E_VEILLE:e->e=E_CHASSE;break;
	case E_CHASSE:e->a+=clampf(angd(e->a,dir),-dt*2.1f,dt*2.1f);if(d>3.1f)v=2.3f;if(vif&&e->t>.5f&&d<3.4f){e->att=rand()%2;e->e=E_VISE;e->t=0;}else if(vif&&d>7&&e->t>3.2f){e->att=2;e->e=E_VISE;e->t=0;son(S_BOURDON,.5f);}break;
	case E_VISE:if(e->t<.55f)e->a+=clampf(angd(e->a,dir),-dt*2.4f,dt*2.4f);if(e->t>.85f){e->e=E_FRAPPE;e->t=0;e->fait=false;}break;
	case E_FRAPPE:if(!e->fait&&e->t>.10f){e->fait=true;
			if(e->att==0){float X=e->x+sinf(e->a)*2.1f,Z=e->z+cosf(e->a)*2.1f;ondeX=X;ondeZ=Z;ondeT=.5f;son(S_IMPACT,1);cam.sec=.4f;gerbe(X,y+.2f,Z,26,6,.2f,0xC0A0A0FF,false);if(hypotf(J1.x-X,J1.z-Z)<3.f)blesse(22,J1.x-X,J1.z-Z);}
			else if(e->att==1){son(S_EPEE,.9f);if(d<4.1f&&fabsf(angd(e->a,dir))<1.3f)blesse(18,dx,dz);}
			else{son(S_FEU,1);for(int i=0;i<5;i++)tire(e->x+sinf(e->a)*1.2f,y+1.4f,e->z+cosf(e->a)*1.2f,e->a+(i-2)*.17f,11.5f,10,false);}}
		if(e->t>.5f){e->e=E_REPOS;e->t=0;}break;
	case E_REPOS:if(e->t>.8f){e->e=E_CHASSE;e->t=0;}break;
	case E_MAL:if(hasard(0,1)<dt*30)part(e->x+hasard(-.6f,.6f),y+hasard(1,2.6f),e->z+hasard(-.6f,.6f),0,hasard(1,2.6f),0,.8f,.4f,0,0xFF7020FF,T_HALO,true);if(e->t>6){e->e=E_CHASSE;e->t=0;son(S_CRISTAL,.4f);}break;
	case E_MORT:if(e->t<2.6f&&hasard(0,1)<dt*26)part(e->x+hasard(-1,1),y+hasard(.4f,2),e->z+hasard(-1,1),0,hasard(1,3),0,.8f,.6f,0,0xFF7020FF,T_HALO,true);break;}
	if(e->e<E_RIEN){float gx=e->x,gz=e->z;if(v>0)glisse(&e->x,&e->z,sinf(e->a)*v*dt,cosf(e->a)*v*dt,.95f);float fait=hypotf(e->x-gx,e->z-gz);
		if(v>0){float p0=e->ph;e->ph+=dt*4.3f;course(&c,e->ph,.35f);if(fait<v*dt*.3f)glisse(&e->x,&e->z,cosf(e->a)*v*dt,-sinf(e->a)*v*dt,.95f);if((int)(p0/PI)!=(int)(e->ph/PI)){son(S_IMPACT,clampf(.7f-d*.03f,.1f,.6f));if(d<9)cam.sec=fmaxf(cam.sec,.07f);}}
		float r=1.3f;if(d<r)glisse(&J1.x,&J1.z,dx/d*(r-d),dz/d*(r-d),.35f);}
	c.ar[0]=c.ar[1]=.22f;c.ae[0]=c.ae[1]=.35f;if(v<=0){float q=sinf(temps*2);c.bas=-.02f+.01f*q;c.lp[0]=.14f;c.lp[1]=-.14f;c.lk[0]=c.lk[1]=.12f;}
	if(e->e==E_VISE){if(e->att==0){c.ap[0]=c.ap[1]=2.8f;c.tx=-.3f;}else if(e->att==1){c.ap[1]=1.4f;c.ar[1]=1.2f;c.ty=-.9f;}else{c.tx=-.25f;c.ap[0]=c.ap[1]=-.4f;c.ar[0]=c.ar[1]=.7f;}}
	if(e->e==E_FRAPPE){if(e->att==0){c.ap[0]=c.ap[1]=.75f;c.tx=.6f;c.bas=-.14f;c.lk[0]=c.lk[1]=.4f;}else if(e->att==1){c.ap[1]=1.4f;c.ar[1]=-.5f;c.ty=1.f;}else{c.tx=.2f;c.ap[0]=c.ap[1]=-.6f;c.ar[0]=c.ar[1]=.9f;}}
	if(e->e==E_MAL||e->e==E_MORT){float q=e->e==E_MAL?.03f*sinf(temps*20):.06f;c.bas=e->e==E_MORT?-.44f:-.30f;c.tx=.55f+q;c.hx=.5f;c.lp[0]=1.1f;c.lk[0]=1.5f;c.lp[1]=-.2f;c.lk[1]=1.2f;c.ap[0]=c.ap[1]=.4f;c.ae[0]=c.ae[1]=.2f;}
	mele(&e->p,&c,fminf(1,dt*(e->e==E_FRAPPE?22:7)));
}
static void majEnnemi(Ennemi*e,float dt){
	if(e->e>=E_RIEN)return;
	if(e->type==5){majColosse(e,dt);return;}
	if(e->type==4){majBlinde(e,dt);return;}
	e->marq=fmaxf(0,e->marq-dt);e->t+=dt;e->flash-=dt;float dx=J1.x-e->x,dz=J1.z-e->z,d=hypotf(dx,dz)+.001f,dir=atan2f(dx,dz);Pose c={0};float vx=0,vz=0,v=0;
	bool vif=J1.act!=A_MORT&&etat==JEU;float vm=e->type==3?(Ba.ph==2?5.2f:4.2f):e->type==2?1.9f:e->type==1?2.5f:3.4f;
	switch(e->e){
	case E_VEILLE:if(vif&&d<(e->type==2?12:10.5f)&&!(e->type==2&&!zone&&J1.z<133)){for(int i=0;i<NE;i++){Ennemi*o=&en[i];if(o->e==E_VEILLE&&o->type!=2&&hypotf(o->x-e->x,o->z-e->z)<7){o->e=E_CHASSE;o->t=hasard(0,.4f);}}e->e=E_CHASSE;e->t=0;nombre(e->x,sol(e->x,e->z)+2.3f,e->z,-1,C2D_Color32(255,60,60,255));if(e->type==2&&!zone&&!Q.vuLourd){Q.vuLourd=true;dlg("lourd",NULL);}}break;
	case E_CHASSE:if(!vif){e->e=E_REPOS;break;}
		if(e->type==3&&Ba.ph==2){ // Morozov, le tireur : il court d'une position à l'autre, puis vise
			static const float PX[5]={0,-7.5f,7.5f,-9,9},PZ[5]={145,142.5f,142.5f,129,129};float tx=CHEMINS[4][(int)PZ[e->att]]+PX[e->att],tz=PZ[e->att],q=hypotf(tx-e->x,tz-e->z)+.01f;
			if(q>.8f&&e->t<3){e->a+=angd(e->a,atan2f(tx-e->x,tz-e->z))*fminf(1,dt*12);vx=sinf(e->a)*vm;vz=cosf(e->a)*vm;}
			else if(voit(e->x,e->z,J1.x,J1.z)||e->t>3.4f){e->e=E_VISE;e->t=0;son(S_BIP,.7f);}else{e->a+=angd(e->a,dir)*fminf(1,dt*8);if(q<=.8f&&e->t<2.6f)e->t=2.6f;}
			break;}
		e->a+=angd(e->a,dir)*fminf(1,dt*7);if(e->type==1){if(d<5)v=-.75f;else if(d>10)v=1;if(e->t>1.1f&&d<13){e->e=E_VISE;e->t=0;}}
		else{if(d>(e->type==2?2.3f:1.6f))v=1;else{e->e=E_VISE;e->t=0;e->att=e->type==2?rand()%2:0;}if(e->type>=2&&d>5&&e->t>(e->type==3?1.4f:2.5f)){e->e=E_FRAPPE;e->att=2;e->t=0;e->fait=false;son(S_FEU,.6f);}}
		vx=sinf(e->a)*v*vm;vz=cosf(e->a)*v*vm;break;
	case E_VISE:{float du=e->type==3?(Ba.ph==2?1.15f:.40f):e->type==2?.85f:e->type==1?.95f:.48f;if(e->t<du*.75f)e->a+=angd(e->a,dir)*fminf(1,dt*6);if(e->t>du){e->e=E_FRAPPE;e->t=0;e->fait=false;}}break;
	case E_FRAPPE:
		if(e->type==3&&Ba.ph==2){int n=e->t/.17f;if(n<3&&(!e->fait||(int)((e->t-dt)/.17f)!=n)){e->fait=true;son(S_FUSIL,.8f);tire(e->x+sinf(e->a)*1.1f-cosf(e->a)*.14f,sol(e->x,e->z)+1.3f,e->z+cosf(e->a)*1.1f+sinf(e->a)*.14f,e->a+(n-1)*.03f,25,11,false);}if(e->t>.6f){e->e=E_REPOS;e->t=0;e->att=(e->att+1+rand()%4)%5;}}
		else if(e->type==1){if(!e->fait){e->fait=true;son(S_FUSIL,.6f);tire(e->x+sinf(e->a)*1.1f-cosf(e->a)*.14f,sol(e->x,e->z)+1.3f,e->z+cosf(e->a)*1.1f+sinf(e->a)*.14f,e->a+hasard(-.03f,.03f),16,9,false);}if(e->t>.3f){e->e=E_REPOS;e->t=0;}}
		else if(e->att==2){vx=sinf(e->a)*8.5f;vz=cosf(e->a)*8.5f;e->a+=angd(e->a,dir)*dt*1.2f;if(!e->fait&&d<1.6f){e->fait=true;blesse(16,dx,dz);}if(e->t>1.0f){e->e=E_REPOS;e->t=0;}}
		else{if(e->t<.13f&&(e->type==0||e->type==3)){vx=sinf(e->a)*6;vz=cosf(e->a)*6;}if(!e->fait&&e->t>.11f){e->fait=true;son(S_EPEE,.6f);if(e->type==2&&e->att==0){son(S_IMPACT,1);cam.sec=.3f;ondeX=e->x+sinf(e->a)*1.6f;ondeZ=e->z+cosf(e->a)*1.6f;ondeT=.5f;gerbe(ondeX,sol(ondeX,ondeZ)+.2f,ondeZ,22,5,.2f,0xD8D0ECFF,false);if(FLE&&case_(ondeX,ondeZ)&8){static int k;Fl.trou[k][0]=ondeX;Fl.trou[k][1]=ondeZ;Fl.trou[k][2]=9;k=(k+1)&3;son(S_GLACE,.9f);}if(hypotf(J1.x-ondeX,J1.z-ondeZ)<2.7f)blesse(20,J1.x-ondeX,J1.z-ondeZ);}
			else if(d<(e->type==2?3.f:e->type==3?2.4f:2.1f)&&fabsf(angd(e->a,dir))<1.1f)blesse(e->type>=2?14:10,dx,dz);}if(e->t>(e->type==2?.45f:.3f)){e->e=E_REPOS;e->t=0;}}break;
	case E_REPOS:if(e->t>(e->type==3?.75f:e->type==2?1.0f:e->type==1?.9f:.65f)){e->e=vif?E_CHASSE:E_VEILLE;e->t=0;}break;
	case E_MAL:if(e->t>.32f){e->e=E_CHASSE;e->t=0;}break;
	case E_MORT:if(e->t>.7f&&hasard(0,1)<dt*30)part(e->x+hasard(-.7f,.7f),sol(e->x,e->z)+.2f,e->z+hasard(-.7f,.7f),0,hasard(.6f,1.6f),0,1,.35f,0,0x30081080,T_HALO,false);if(e->t>1.7f)e->e=E_RIEN;break;}
	if(e->e<E_MORT)for(int i=0;i<NE;i++){Ennemi*o=&en[i];if(o==e||o->e>=E_MORT)continue;float a=e->x-o->x,b=e->z-o->z,q=hypotf(a,b)+.01f;if(q<1){vx+=a/q*2;vz+=b/q*2;}}
	if(d<.8f&&e->e<E_MORT&&e->att!=2){vx-=dx/d*2;vz-=dz/d*2;}
	vx+=e->kx;vz+=e->kz;e->kx*=1-fminf(1,dt*8);e->kz*=1-fminf(1,dt*8);glisse(&e->x,&e->z,vx*dt,vz*dt,.4f);
	float vv=hypotf(vx,vz);
	if(vv>.6f&&e->e<=E_FRAPPE&&e->e!=E_VISE){e->ph+=dt*(3.5f+vv*1.3f);course(&c,e->ph,clampf(vv/5,0,1));}else{float s=sinf(temps*2+e->ph);c.lp[0]=.12f;c.lp[1]=-.12f;c.lk[0]=c.lk[1]=.1f;c.bas=-.02f+.008f*s;c.ae[0]=c.ae[1]=.3f;c.ar[0]=c.ar[1]=.15f;c.hy=e->e==E_VEILLE?.4f*sinf(temps*.7f+e->ph):0;}
	if(TIREUR(e)){bool vi=e->e==E_VISE||(e->e==E_FRAPPE&&e->t<.2f);c.ap[1]=vi?1.15f:.55f;c.ae[1]=vi?.6f:.9f;c.ar[1]=-.1f;c.ap[0]=vi?1.35f:.9f;c.ae[0]=vi?.25f:.6f;c.ar[0]=-.45f;c.pg[1]=vi?-c.tx:.35f;if(e->e==E_FRAPPE)c.tx=-.12f;}
	else if(e->type==0||e->type==3){c.pg[1]=.7f;if(e->e==E_VISE){c.ap[1]=2.6f;c.ae[1]=.6f;c.ty=-.5f;c.tx=-.1f;c.pg[1]=-.3f;}if(e->e==E_FRAPPE){c.ap[1]=.7f;c.ae[1]=.1f;c.ty=.5f;c.tx=.35f;c.pg[1]=.3f;}}
	else{c.ap[1]=.7f;c.ae[1]=.7f;c.pg[1]=-.6f;c.ap[0]=.6f;c.ae[0]=.9f;c.ar[0]=-.2f;if(e->e==E_VISE){if(e->att==0){c.ap[1]=c.ap[0]=2.9f;c.ae[1]=.3f;c.tx=-.25f;c.pg[1]=-.2f;}else{c.ty=-1.1f;c.ap[1]=1.3f;c.ar[1]=1.1f;c.pg[1]=.0f;}}if(e->e==E_FRAPPE&&e->att<2){if(e->att==0){c.ap[1]=c.ap[0]=.9f;c.ae[1]=.05f;c.tx=.55f;c.pg[1]=.5f;c.bas=-.15f;}else{c.ty=1.1f;c.ap[1]=1.35f;c.ar[1]=-.5f;c.pg[1]=0;c.tx=.2f;}}}
	if(e->e==E_MAL){c.tx=-.45f;c.hx=-.3f;c.ap[0]=.6f;c.ar[0]=c.ar[1]=.7f;}
	mele(&e->p,&c,fminf(1,dt*(e->e==E_FRAPPE?26:11)));
}
static bool combat(void){for(int i=0;i<NE;i++)if(en[i].e>E_VEILLE&&en[i].e<E_MORT)return true;return false;}
static bool voit(float x,float z,float X,float Z){float d=hypotf(X-x,Z-z);int n=d*3+1;for(int i=1;i<n;i++)if(case_(x+(X-x)*i/n,z+(Z-z)*i/n)&2)return false;return true;}
#define CONE 7.5f
static void majSouvenir(float dt){
	bool vu=false;float mx=0;
	for(int i=0;i<NR;i++){Ennemi*e=&en[i];const float*R=RON[i];int k=e->att?2:0;float tx=CHEMINS[2][(int)R[k+1]]+R[k],tz=R[k+1],dx=tx-e->x,dz=tz-e->z,d=hypotf(dx,dz)+.01f;Pose c={0};e->t+=dt;
		if(e->dort>0){e->dort-=dt;float s=sinf(e->t*1.6f);c.hy=.7f*s;e->a+=cosf(e->t*1.6f)*dt*.8f;c.lp[0]=.1f;c.lp[1]=-.1f;c.lk[0]=c.lk[1]=.08f;if(e->dort<=0)e->att^=1;}
		else{float a=angd(e->a,atan2f(dx,dz));e->a+=a*fminf(1,dt*4);float x=e->x,z=e->z,v=fabsf(a)<.7f?1.55f:0;glisse(&e->x,&e->z,sinf(e->a)*v*dt,cosf(e->a)*v*dt,.35f);if(v>0&&hypotf(e->x-x,e->z-z)<v*dt*.3f)e->kx+=dt;else e->kx=0;
			if(d<.5f||e->kx>.8f){e->dort=1.8f;e->t=0;e->kx=0;}e->ph+=dt*5;course(&c,e->ph,v>0?.15f:0);}
		if(e->type==1){c.ap[1]=.55f;c.ae[1]=.9f;c.ar[1]=-.1f;c.ap[0]=.9f;c.ae[0]=.6f;c.ar[0]=-.45f;c.pg[1]=.35f;}else c.pg[1]=1.1f;mele(&e->p,&c,fminf(1,dt*10));
		float X=J1.x-e->x,Z=J1.z-e->z,q=hypotf(X,Z)+.01f;if((q<CONE&&fabsf(angd(e->a,atan2f(X,Z)))<.47f&&voit(e->x,e->z,J1.x,J1.z))||q<1.2f){vu=true;mx=fmaxf(mx,1.f+(1-q/CONE)*2.2f);}}
	So.grace-=dt;if(So.grace>0)vu=false;float av=So.vu;So.vu=clampf(So.vu+(vu?mx*dt:-dt*.5f),0,1);if(av<.05f&&So.vu>=.05f)son(S_BIP,1);
	if(So.vu>=1){So.vu=0;So.alerte=2.5f;son(S_RATE,1);son(S_MAL,.6f);J("repere en %.0f %.0f",J1.x,J1.z);J1.x=repX;J1.z=repZ;J1.act=A_LIBRE;J1.vx=J1.vz=0;cam.ox=cam.oz=0;tEtat=0;rondes();So.grace=3;}
	So.alerte-=dt;Q.refus-=dt;
	if(So.m==31&&J1.z>150)dlg("mission",versReveil);else if(So.m!=31&&J1.z>145&&Q.refus<=0){Q.refus=8;dlg("pas_fini",NULL);}
}
static void majNuit(float dt){
	static const struct{float z;int n;}VA[2][4]={{{24,2},{44,2},{66,3},{88,2}},{{112,3},{124,3},{999,0},{999,0}}};
	if(Nu.cz>0&&!Nu.e){Nu.cz+=dt*3.4f;if(Nu.cz>36)Nu.cz=0;}
	V.bb=Nu.e==1?.5f+.5f*sinf(temps*3):0;if(Nu.e==1&&(Nu.t+=dt)>2.4f){Nu.t=0;son(S_BOURDON,.45f);}
	for(int k=0;k<4;k++)if(!(Nu.v>>k&1)&&J1.z>VA[Nu.e&1][k].z){Nu.v|=1<<k;for(int i=0,q=0;q<VA[Nu.e&1][k].n&&i<NE;i++)if(en[i].e==E_RIEN){float z=fminf(J1.z+8+q,142);apparait(i,q&1,CHEMINS[2][(int)z]+(q-1)*2.2f,z);q++;}J("vague de nuit %d",k);}
	for(int i=0;i<6;i++){float x=CHEMINS[2][(int)FNZ[i]]+FNX[i],z=FNZ[i];if(fabsf(z-J1.z)<30&&hasard(0,1)<dt*16)part(x+hasard(-.5f,.5f),sol(x,z)+.4f,z+hasard(-.5f,.5f),hasard(-.3f,.3f),hasard(1.5f,3),0,1.3f,.32f,0,0xFF6020FF,T_HALO,true);}
	if(!combat()){if(J1.z>58&&repZ<58){repZ=58;repX=CHEMINS[2][58];sauve();}}
}
static void majVillage(float dt){
	if(Nu.on){majNuit(dt);return;}
	if(ETE){majSouvenir(dt);return;}
	for(int i=0;i<4;i++)V.br[i]=fmaxf(0,V.br[i]-dt*.9f);V.bb=fmaxf(0,V.bb-dt*.3f);
	for(int i=0;i<5;i++)if(!(V.ecl>>i&1)&&hypotf(J1.x-ECLX[i],J1.z-ECLZ[i])<1.1f){V.ecl|=1<<i;son(S_CRISTAL,.8f);gerbe(ECLX[i],sol(ECLX[i],ECLZ[i])+.7f,ECLZ[i],20,3,.3f,0xFF5078FF,true);gagneXP(20);J("eclat %d total %d",i,__builtin_popcount(V.ecl&31));dlg(V.ecl==31?"eclats":"eclat",V.ecl==31?eclTous:NULL);if(V.ecl!=31)sauve();}
	if(V.etape==0){V.t+=dt;if(V.t>7){V.t=0;V.bb=1;float d=hypotf(J1.x-BOUR_X,J1.z-BOUR_Z);son(S_BOURDON,clampf(1.15f-d/130,.15f,.9f));}}  // la cloche sonne toute seule
	if(V.etape==1){float d=hypotf(J1.x-BOUR_X-3,J1.z-BOUR_Z);
		if(V.phase==0){if(d<13&&!combat()&&(V.t+=dt)>.8f){if(V.pos==0&&V.ronde==0&&!V.seq[4]&&!V.seq[0]&&!V.seq[1])dlg("cloches",NULL);for(int i=0;i<5;i++){do V.seq[i]=rand()&3;while(i&&V.seq[i]==V.seq[i-1]);}V.phase=1;V.pos=-1;V.t=0;}}
		else if(V.phase==1){V.t+=dt;if(V.t>.85f){V.t=0;V.pos++;if(V.pos>=3+V.ronde){V.phase=2;V.pos=0;}else{int k=V.seq[V.pos];V.br[k]=1;V.bb=.6f;son(S_CL0+k,.9f);}}}
		else if(d>19){V.phase=0;V.pos=0;V.t=0;}}
	if(V.etape==2&&en[12].e>=E_MORT){V.etape=3;repX=J1.x;repZ=J1.z;sauve();dlg("silence",NULL);}
	if(V.etape>=4){V.porte=fminf(1.75f,V.porte+dt*.8f);if(V.etape==4&&J1.z>152&&J1.act!=A_MORT)dlg("sortie",versSouvenir);
		if(V.etape==5&&J1.z>154){J1.z=154;}if(V.etape==6){V.t+=dt;if(V.t>1&&!combat()&&J1.act!=A_MORT){V.etape=7;repX=J1.x;repZ=J1.z;}}
		if(V.etape==7&&!D.on&&!Ch.on)dlg("choix",ouvreChoix);if(V.etape==8&&!D.on&&J1.z>152&&J1.act!=A_MORT)versNuit();
		if(V.etape==9){V.t+=dt;if(V.t>1&&!combat()&&J1.act!=A_MORT){V.etape=10;repX=J1.x;repZ=J1.z;sauve();dlg(DIT?"fin_dit":"fin_tait",NULL);}}
		if(V.etape==10&&!D.on&&J1.z>152){vaFleuve();return;}}
	else if(J1.z>143&&V.t>=0&&Q.refus<=0&&!combat()){Q.refus=9;dlg("fermee",NULL);}
	Q.refus-=dt;
	if(!combat()){if(J1.z>45&&repZ<45){repZ=45;repX=CHEMINS[zone][45];sauve();}if(J1.z>91&&repZ<91){repZ=91;repX=CHEMINS[zone][91];sauve();}}
}
static void brise(int k){Fl.cib|=1<<k;son(S_IMPACT,1);son(S_CL0+k,.9f);gerbe(VERX[k],VERY[k],VERZ[k],34,5,.4f,0xFF5040FF,true);gerbe(VERX[k],VERY[k],VERZ[k],14,4,.16f,0xA0A0B0FF,false);J("verrou %d",k);
	if(Fl.cib==7){Fl.e=3;porteG(false);son(S_BOURDON,.8f);repX=CHEMINS[3][112];repZ=112;dlg("ecluse_ok",NULL);}
	sauve();}
static bool fragile(float x,float z){if(case_(x,z)&4)return true;for(int k=0;k<4;k++)if(Fl.trou[k][2]>0&&hypotf(x-Fl.trou[k][0],z-Fl.trou[k][1])<1.25f)return true;return false;}
static void majFleuve(float dt){
	Fl.msg=fmaxf(0,Fl.msg-dt);Q.refus-=dt;for(int k=0;k<4;k++)Fl.trou[k][2]=fmaxf(0,Fl.trou[k][2]-dt);
	// la glace noire craque, puis cède
	bool f=fragile(J1.x,J1.z);float av=Fl.craq;Fl.craq=clampf(Fl.craq+(f?dt*1.25f:-dt*2.5f),0,1);if(f&&av<.05f&&Fl.craq>=.05f)son(S_GLACE,.7f);if(f&&av<.55f&&Fl.craq>=.55f)son(S_GLACE,1);
	if(!f&&J1.act!=A_ESQ){bool ok=true;for(int k=0;k<4&&ok;k++)ok=!fragile(J1.x+.7f*sinf(k*PI/2),J1.z+.7f*cosf(k*PI/2));if(ok){Fl.sx=J1.x;Fl.sz=J1.z;}}
	if(Fl.craq>=1&&J1.act!=A_MORT){Fl.craq=0;float y=sol(J1.x,J1.z);gerbe(J1.x,y+.1f,J1.z,34,5,.22f,0xB8D8FFFF,false);gerbe(J1.x,y+.2f,J1.z,14,3,.6f,0x80B0FFFF,true);son(S_IMPACT,.9f);son(S_GLACE,1);J("glace cede en %.0f %.0f",J1.x,J1.z);
		for(int k=0;k<4;k++)if(hypotf(J1.x-Fl.trou[k][0],J1.z-Fl.trou[k][1])<1.4f)Fl.trou[k][2]=0;   // on ne retombe pas deux fois dans le même trou
		cam.ox+=J1.x-Fl.sx;cam.oz+=J1.z-Fl.sz;J1.x=Fl.sx;J1.z=Fl.sz;J1.inv=0;J1.act=A_LIBRE;Vi.on=false;blesse(14,0,-.1f);J1.inv=fmaxf(J1.inv,1.3f);J1.vx=J1.vz=0;}
	for(int i=0;i<8;i++)if(!(Fl.giv>>i&1)&&hypotf(J1.x-GIVX[i],J1.z-GIVZ[i])<1.1f){Fl.giv|=1<<i;Po.fleur++;Po.note=2;Po.quoi=4;son(S_PIECE,.9f);gerbe(GIVX[i],sol(GIVX[i],GIVZ[i])+.4f,GIVZ[i],16,2,.25f,0xB0E0FFFF,true);J("fleur %d",i);}
	if(Fl.e==0&&J1.z>38){Fl.e=1;Fl.tir=2;float a=CHEMINS[3][43];trait(QUAIX,3.6f,QUAIZ,a,.35f,43.5f);gerbe(a,.4f,43.5f,20,4,.2f,0xD0E8FFFF,false);son(S_FUSIL,1);son(S_GLACE,.8f);cam.sec=.2f;repX=CHEMINS[3][36];repZ=36;sauve();dlg("avertir",NULL);}
	if(Fl.e==1){Fl.tir-=dt;
		if(J1.z>57&&combat()&&Fl.tir<0){Ennemi*e=NULL;float b=20;for(int i=0;i<NE;i++)if(en[i].e>E_VEILLE&&en[i].e<E_MORT){float d=hypotf(en[i].x-J1.x,en[i].z-J1.z);if(d<b){b=d;e=&en[i];}}
			if(e){Fl.tir=2.6f;float ar=arret,cr=J1.cri;trait(QUAIX-1.5f,3.8f,QUAIZ,e->x,sol(e->x,e->z)+1.2f,e->z);son(S_FUSIL,.9f);touche(e,24,e->x-QUAIX,e->z-QUAIZ,4);arret=ar;J1.cri=cr;if(!Fl.ouch){Fl.ouch=1;dlg("renfort",NULL);}}}
		if(!Fl.vu&&J1.z>61&&!combat()&&J1.act!=A_MORT){Fl.vu=1;repX=J1.x;repZ=J1.z;dlg("apparait",NULL);}
		if(J1.z>78.5f){J1.z=78.5f;if(Q.refus<=0){Q.refus=6;dlg("attends",NULL);}}}
	if(Fl.e==2&&Fl.vu<2&&J1.z>107&&!combat()){Fl.vu=2;repX=CHEMINS[3][108];repZ=108;sauve();dlg("ecluse",NULL);}
	if(Fl.e>=3){V.porte=fminf(1.75f,V.porte+dt*.8f);
		if(Fl.e==3&&Fl.vu<3&&J1.z>127&&J1.act!=A_MORT){Fl.vu=3;repX=CHEMINS[3][121];repZ=121;sauve();foreur();dlg("foreur",NULL);}
		else if(Fl.e==3&&Fl.vu==3&&en[12].e>=E_MORT){Fl.e=4;repX=CHEMINS[3][140];repZ=140;memset(Fl.trou,0,sizeof Fl.trou);sauve();dlg(DIT?"fleuve_fin_dit":"fleuve_fin_tait",NULL);}
		if(Fl.e==4&&!D.on&&J1.z>153){vaBase();return;}else if(Fl.e==3&&J1.z>146)J1.z=146;}
	if(!combat()&&Fl.e==2&&J1.z>99&&repZ<99){repZ=99;repX=CHEMINS[3][99];sauve();}
}
static float pjX(int k){return clampf(CHEMINS[4][(int)PROZ[k]]+10*sinf(Ba.h*.52f+k*2.1f),4,60);}
static float pjZ(int k){return PROZ[k]+5*sinf(Ba.h*.37f+k*1.3f);}
static void briseP(int k){Ba.pro|=1<<k;son(S_GLACE,1);son(S_IMPACT,.7f);gerbe(PROX[k],PROY[k],PROZ[k],34,5,.3f,0xFFF0B0FF,true);gerbe(PROX[k],PROY[k],PROZ[k],14,4,.14f,0xB0B0C0FF,false);J("projecteur %d",k);if(Ba.pro==7){gagneXP(60);if(!combat())dlg("noir",NULL);}sauve();}
static void touchM(float x,float y,float z,bool t){Ba.ch++;son(S_TOUCHE,1);gerbe(x,y,z,12,3,.12f,0xE0283CFF,false);nombre(x,y+.8f,z,t?-2:-1,C2D_Color32(255,214,110,255));J("Morozov touche au balcon %d",Ba.ch);}
static void libere(int k){static const char*S[3]={"cellule1","cellule2","cellule3"};Ba.cel|=1<<k;float X=CELX[k]+CELS[k]*1.7f,y=sol(CELX[k],CELZ[k])+1;son(S_IMPACT,.9f);son(S_CL0+k,.8f);gerbe(X,y,CELZ[k],20,4,.14f,0xB0B0C0FF,false);Po.fleur++;Po.note=2;Po.quoi=4;int n=__builtin_popcount(Ba.cel);J("cellule %d (%d)",k,n);
	if(n==3){Ba.e=1;porteG(false);for(int q=0;q<3;q++)St[q].pvm+=10;J1.pvm=St[J1.qui].pvm;}repX=J1.x;repZ=J1.z;sauve();dlg(S[n-1],NULL);}
static void vagueM(int n){static const int TY[4]={0,1,0,1};for(int i=0;i<n;i++)apparait(13+i,TY[i],QGX+(i-(n-1)*.5f)*5,i&1?142:137);J("vague Morozov %d",Ba.v);}
static void phaseM(int p){Ba.ph=p;Ba.t=0;Ba.mt=2;if(p==1){Ba.v=Ba.ch=0;vagueM(3);return;}
	apparait(12,3,QGX,145);en[12].pvm=900;en[12].pv=p==3?900*.4f:900;son(S_IMPACT,.6f);}
static void menteur(void){if(DIT){Po.rouge=20;Po.note=2;Po.quoi=0;}else{Ba.fa=20;if(J1.qui==1){J1.act=A_LIBRE;change(1);}}}
static void majBase(float dt){
#if PHOTO==3
	Ba.h+=dt;return;
#endif
	Q.refus-=dt;Ba.h+=dt;Ba.al=fmaxf(0,Ba.al-dt);Ba.msg=fmaxf(0,Ba.msg-dt);bool vif=J1.act!=A_MORT;
	// la cour : trois projecteurs ; rester dans la lumière donne l'alarme
	bool lum=false;if(J1.z>24&&J1.z<65)for(int k=0;k<3;k++)if(!(Ba.pro>>k&1)){float X=pjX(k),Z=pjZ(k),dx=J1.x-PROX[k],dz=J1.z-PROZ[k],d=hypotf(dx,dz)+.01f;if(hypotf(J1.x-X,J1.z-Z)<2.2f&&(d<3||voit(PROX[k]+dx/d*2.5f,PROZ[k]+dz/d*2.5f,J1.x,J1.z)))lum=true;}
	Ba.vu=clampf(Ba.vu+(lum&&Ba.al<=0&&vif?dt*1.3f:-dt*.8f),0,1);
	if(Ba.vu>=1){Ba.vu=0;Ba.al=14;son(S_BOURDON,1);son(S_RATE,1);J("alarme");int n=0;for(int i=13;i<NE&&n<3;i++)if(en[i].e==E_RIEN){float z=clampf(J1.z+(n==1?-9:9),27,62);apparait(i,n==1,CHEMINS[4][(int)z]+(n-1)*5,z);n++;}}
	if(vif&&!combat()){
		if(J1.z>27&&repZ<27){repZ=27;repX=CHEMINS[4][27];sauve();if(Ba.pro!=7)dlg("projecteurs",NULL);}
		else if(J1.z>68&&repZ<68){repZ=68;repX=CHEMINS[4][68];sauve();if(!Ba.cel)dlg("baraques",NULL);}
		else if(!Ba.e&&J1.z>101&&Q.refus<=0){Q.refus=8;dlg("grille",NULL);}}
	if(!Ba.e)return;
	V.porte=fminf(1.75f,V.porte+dt*.8f);
	if(Ba.e==1&&J1.z>111&&vif){Ba.e=2;repX=CHEMINS[4][107];repZ=107;sauve();if(Ba.ph)phaseM(Ba.ph);else{phaseM(1);dlg("morozov1",NULL);}}
	if(Ba.e!=2)return;
	if(J1.z<107.5f)J1.z=107.5f;Ba.t+=dt;
	for(int k=0;k<4;k++)if(Ba.mo[k][2]>0&&(Ba.mo[k][2]-=dt)<=0){float X=Ba.mo[k][0],Z=Ba.mo[k][1],y=sol(X,Z);Ba.mo[k][2]=0;son(S_IMPACT,1);cam.sec=.25f;gerbe(X,y+.3f,Z,24,7,.24f,0xD8D0ECFF,false);gerbe(X,y+.5f,Z,16,4,.7f,0xFF8030FF,true);if(hypotf(J1.x-X,J1.z-Z)<2.3f)blesse(17,J1.x-X,J1.z-Z);for(int i=13;i<NE;i++)if(en[i].e<E_MORT&&hypotf(en[i].x-X,en[i].z-Z)<2.3f)touche(&en[i],16,en[i].x-X,en[i].z-Z,7);}
	if(Ba.ph==1){
		if((Ba.mt-=dt)<0){Ba.mt=Ba.v?1.7f:2.4f;static int k;Ba.mo[k][0]=clampf(J1.x+J1.vx*.7f,8,56);Ba.mo[k][1]=clampf(J1.z+J1.vz*.7f,109,145);Ba.mo[k][2]=1.5f;k=(k+1)&3;son(S_TIR,.5f);}
		if(!combat()&&Ba.t>1.5f&&Ba.ch<3){if(!Ba.v){Ba.v=1;Ba.t=0;vagueM(4);}else Ba.ch=9;}
		if(Ba.ch>=3&&vif){phaseM(2);dlg("morozov2",NULL);}}
	else if(Ba.ph==2){if(en[12].pv<=en[12].pvm*.41f&&vif){Ba.ph=3;Ba.t=0;en[12].e=E_REPOS;en[12].t=-.8f;en[12].att=0;memset(ba,0,sizeof ba);for(int i=0;i<2;i++)Cos[i].act=0;dlg(DIT?"morozov3_dit":"morozov3_tait",menteur);}}
	else if(en[12].e>=E_MORT){Ba.e=3;Ba.fa=0;Ba.mx=en[12].x;Ba.mz=en[12].z;for(int i=12;i<NE;i++)en[i].e=E_RIEN;memset(ba,0,sizeof ba);repX=J1.x;repZ=J1.z;sauve();dlg(DIT?"base_fin_dit":"base_fin_tait",NULL);}
	if(Ba.fa>0&&(Ba.fa-=dt)<=0){Ba.fa=0;for(int k=0;k<2;k++)if(Cos[k].qui==1)gerbe(Cos[k].x,sol(Cos[k].x,Cos[k].z)+1,Cos[k].z,20,3,.4f,0x40FF90FF,true);dlg("elior_revient",NULL);}
}
static void allume(int k){Fa.feu|=1<<k;Fa.froid*=.4f;son(S_FEU,1);gerbe(FUTX[k],sol(FUTX[k],FUTZ[k])+1.2f,FUTZ[k],18,3,.4f,0xFF8030FF,true);St[0].pv=fminf(St[0].pvm,St[0].pv+20);J1.pv=fminf(J1.pvm,J1.pv+J1.pvm*.25f);repX=J1.x;repZ=J1.z;J("baril %d",k);sauve();if(k==0)dlg(DIT?"feu_dit":"feu_tait",NULL);}
static void levier(int k){static const int M_[3]={3,6,2};if(Fa.tr>0)return;Fa.lam^=M_[k];Fa.man[k]=1;son(S_IMPACT,.6f);son(S_CL0+__builtin_popcount(Fa.lam),.7f);gerbe(LEVX[k],sol(LEVX[k],LEVZ[k])+1.1f,LEVZ[k]-.3f,12,3,.14f,0x90D0FFFF,true);J("levier %d lampes %d",k,Fa.lam);
	if(Fa.lam==7){Fa.tr=.001f;son(S_BOURDON,.8f);for(int q=0;q<3;q++)St[q].pvm+=10;J1.pvm=St[J1.qui].pvm;return;}
	if(!Fa.vag){Fa.vag=1;static const int TY[3]={0,1,0};for(int i=0;i<3;i++)apparait(13+i,TY[i],32+(i-1)*6,85-i%2*2);dlg("levier",NULL);}}
static void convoiFin(void){repX=J1.x;repZ=J1.z;sauve();}
static void majFaub(float dt){
#if PHOTO==4
	return;
#endif
	bool vif=J1.act!=A_MORT;Q.refus-=dt;for(int k=0;k<3;k++)Fa.man[k]=fmaxf(0,Fa.man[k]-dt*1.5f);
	for(int k=0;k<4;k++)if(Fa.feu>>k&1&&fabsf(FUTZ[k]-J1.z)<26&&hasard(0,1)<dt*12)part(FUTX[k]+hasard(-.2f,.2f),sol(FUTX[k],FUTZ[k])+1.2f,FUTZ[k]+hasard(-.2f,.2f),0,hasard(1,2.2f),-3*Fa.v,.9f,.22f,0,0xFF6020FF,T_HALO,true);
	// la tempête : calme, puis le vent se lève, puis la rafale. Il vient du nord : un mur devant soi protège
	bool la=!Fa.e&&Fa.tr<=0&&J1.z>12&&J1.z<104;if(la)Fa.t+=dt;else Fa.t=0;if(Fa.t>17)Fa.t=0;float but=Fa.t>10?1:Fa.t>8?.25f:0;Fa.v+=clampf(but-Fa.v,-dt*1.1f,dt*1.1f);
	int r=Fa.t>10?2:Fa.t>8?1:0;if(r!=Fa.raf){Fa.raf=r;if(r)son(S_VENT,r==2?1:.5f);J("vent %d froid %.2f",r,Fa.froid);}if(r==2&&Fa.t-dt<13&&Fa.t>=13)son(S_VENT,1);
	bool feu=hypotf(J1.x-FEUX_X[5],J1.z-FEUX_Z[5])<4;for(int k=0;k<4;k++)if(Fa.feu>>k&1&&hypotf(J1.x-FUTX[k],J1.z-FUTZ[k])<4)feu=true;
	Fa.dz=fmodf(Fa.dz+dt*17*Fa.v,20);Fa.abri=feu||J1.act==A_CRI||!voit(J1.x,J1.z,J1.x,J1.z+3.2f)||!voit(J1.x,J1.z,J1.x+.5f,J1.z+2.6f);
	Fa.froid=clampf(Fa.froid+dt*(r==2&&!Fa.abri?.24f:feu?-.7f:-.13f),0,1);
	if(Fa.froid>=1&&vif&&J1.inv<=0){Fa.froid=.86f;blesse(7,0,-1);son(S_GLACE,.6f);J("gele");}
	// le tramway repart quand les trois lampes sont allumées
	if(Fa.tr>0&&Fa.tr<1){Fa.tr=fminf(1,Fa.tr+dt*.36f);if(hasard(0,1)<dt*20)part(32+Fa.tr*8.7f+hasard(-3,3),sol(32,107)+4.1f,107,hasard(-1,1),hasard(0,1),hasard(-1,1),.4f,.3f,-5,0x90D0FFFF,T_HALO,true);if(Fa.tr>=1){Fa.e=1;tramG(true);son(S_IMPACT,.8f);cam.sec=.2f;repX=J1.x;repZ=J1.z;sauve();dlg("tram_part",NULL);}}
	if(vif&&!Fa.e&&!combat()){if(J1.z>13&&repZ<13){repZ=13;repX=CHEMINS[5][13];sauve();dlg("froid",NULL);}
		else if(J1.z>84&&repZ<84){repZ=84;repX=32;sauve();dlg("tram",NULL);}}
	if(Fa.e==1&&J1.z>118&&vif){Fa.e=2;repX=32;repZ=113;sauve();apparait(12,4,32,146);en[12].pv=en[12].pvm=1150;en[12].e=E_REPOS;Fa.tir=2.5f;static bool dit_;if(!dit_){dit_=true;dlg("blinde",NULL);}son(S_IMPACT,.8f);}
	if(Fa.e!=2)return;
	if(J1.z<112)J1.z=112;static int renf;Ennemi*b=&en[12];float k=b->pv/b->pvm;if(k>.9f)renf=0;
	if(b->e<E_MORT&&((renf==0&&k<.62f)||(renf==1&&k<.3f))){renf++;for(int i=0;i<2;i++)apparait(13+i,i,32+(i?6:-6),146);J("renfort Blinde %d",renf);}
	if(b->e>=E_MORT)for(int i=13;i<NE;i++)if(en[i].e<E_MORT){en[i].e=E_MORT;en[i].t=0;}
	if(b->e>=E_MORT&&b->t>1.6f&&vif){Fa.e=3;son(S_IMPACT,1);cam.sec=.5f;gerbe(b->x,sol(b->x,b->z)+1,b->z,50,8,.7f,0xFF7020FF,true);dlg("blinde_fin",convoiFin);}
}
typedef struct{float x,z;}Pt;
static const Pt*canal(int*n){ // le trajet du métal selon les vannes : seul un chemin mène au moule
	static const Pt C_[4][7]={{{0,60},{0,68},{-7,68},{-7,76},{-11,76},{-11,86}},{{0,60},{0,68},{-7,68},{-7,76},{-3,76},{-3,82}},{{0,60},{0,68},{7,68},{7,76},{3,76},{3,88},{0,88}},{{0,60},{0,68},{7,68},{7,76},{11,76},{11,86}}};
	static Pt b[8];int k=Us.van&1?(Us.van&4?3:2):(Us.van&2?1:0);*n=k==2?8:6;for(int i=0;i<*n;i++)b[i]=i==7?(Pt){0,97}:C_[k][i];return b;}
static float canalL(void){int n;const Pt*p=canal(&n);float l=0;for(int i=1;i<n;i++)l+=fabsf(p[i].x-p[i-1].x)+fabsf(p[i].z-p[i-1].z);return l;}
static Pt canalP(float l){int n;const Pt*p=canal(&n);for(int i=1;i<n;i++){float q=fabsf(p[i].x-p[i-1].x)+fabsf(p[i].z-p[i-1].z);if(l<q||i==n-1){float k=clampf(l/q,0,1);return (Pt){32+lerp(p[i-1].x,p[i].x,k),lerp(p[i-1].z,p[i].z,k)};}l-=q;}return (Pt){32,60};}
static void vanne(int k){Us.man[k]=1;son(S_IMPACT,.6f);if(k<3){Us.van^=1<<k;son(S_CL0+k,.6f);J("vanne %d sens %d",k,Us.van);return;}Us.co=1;Us.fl=0;son(S_FEU,1);son(S_BOURDON,.6f);J("coulee");}
static void verse(int k){Us.man[4+k]=1;Us.cu[k]=9;Us.ve[k]=1.3f;son(S_IMPACT,.7f);son(S_FEU,1);J("cuve %d",k);}
static void finColosse(void){repX=J1.x;repZ=J1.z;sauve();}
static void majUsine(float dt){
#if PHOTO==5
	Us.h+=dt;return;
#endif
	bool vif=J1.act!=A_MORT;Us.h+=dt;Q.refus-=dt;for(int k=0;k<7;k++)Us.man[k]=fmaxf(0,Us.man[k]-dt*1.5f);if(J1.act==A_MORT)return;
	if(hasard(0,1)<dt*16)part(cam.x+hasard(-9,9),hasard(.3f,3),cam.z+hasard(-9,9),hasard(-.3f,.3f),hasard(.4f,1.2f),hasard(-.3f,.3f),1.8f,.07f,0,0xFF8030FF,T_HALO,true);
	// les tapis entraînent, les presses écrasent tout le monde
	if(J1.z<48)for(int k=0;k<3;k++)for(int j=0;j<3;j++){float X=32+PDX[j],Z=PRZ[k],p,h=prH(k,j,&p),dx=J1.x-X,dz=J1.z-Z;
		if(fabsf(dx)<1.3f&&dz>-6.2f&&dz<-1.45f)glisse(&J1.x,&J1.z,0,(j==1?1.7f:-1.4f)*dt,.35f);
		bool choc=p>=.64f&&p<.76f&&!Us.arr[k*3+j];Us.arr[k*3+j]=p>=.64f&&p<.76f;
		if(choc&&fabsf(Z-J1.z)<14){son(S_IMPACT,clampf(.8f-hypotf(dx,dz)*.05f,.1f,.8f));gerbe(X,.3f,Z,10,4,.16f,0xC0A8A0FF,false);if(hypotf(dx,dz)<6)cam.sec=fmaxf(cam.sec,.12f);}
		if(h<1.9f&&p>.58f&&fabsf(dx)<1.6f&&fabsf(dz)<1.32f){if(p<.70f&&J1.inv<=0){blesse(24,0,dz>0?1:-1);J("presse");}J1.z=Z+(dz>0?1.34f:-1.34f);}
		if(choc)for(int i=0;i<NE;i++)if(en[i].e<E_MORT&&fabsf(en[i].x-X)<1.5f&&fabsf(en[i].z-Z)<1.2f)touche(&en[i],40,0,1,0);}
	// la coulée
	if(Us.co==1){float lo=canalL();Us.fl+=dt*7.5f;Pt q=canalP(Us.fl);if(hasard(0,1)<dt*30)part(q.x+hasard(-.3f,.3f),.4f,q.z+hasard(-.3f,.3f),hasard(-1,1),hasard(1,3),hasard(-1,1),.6f,.16f,-5,0xFFB040FF,T_HALO,true);
		if(Us.fl>=lo){Us.fl=lo;Us.t=0;bool bon=(Us.van&5)==1;Us.co=bon?2:3;J(bon?"moule plein":"debordement");son(bon?S_CRISTAL:S_RATE,1);gerbe(q.x,.5f,q.z,40,6,.4f,0xFF8030FF,true);
			if(!bon){cam.sec=.3f;static const int TY[2]={0,1};if(!proche(30,4,0))for(int i=0;i<2;i++)apparait(13+i,TY[i],32+(i?7:-7),92);if(!Us.rate){Us.rate=1;dlg("coulee_ratee",NULL);}}}}
	else if(Us.co)Us.t+=dt;
	if(Us.co==3&&Us.t>3)Us.co=0;
	if(Us.co)for(float l=0;l<Us.fl;l+=.5f){Pt q=canalP(l);if(hypotf(J1.x-q.x,J1.z-q.z)<.55f&&J1.inv<=0&&!(Us.co==2&&Us.t>4)){blesse(9,J1.x-q.x,J1.z-q.z);J("brule");break;}}
	if(Us.co==2&&!Us.e&&Us.t>1.2f){Us.e=1;porteG(false);son(S_IMPACT,.9f);son(S_BOURDON,.8f);cam.sec=.25f;for(int q=0;q<3;q++)St[q].pvm+=10;J1.pvm=St[J1.qui].pvm;repX=J1.x;repZ=J1.z;sauve();dlg("coulee_ok",NULL);}
	if(Us.co==2&&Us.t>7)Us.co=0;
	if(vif&&!Us.e&&!combat()){if(J1.z>12&&repZ<12){repZ=12;repX=32;sauve();dlg("presses",NULL);}
		else if(J1.z>49&&repZ<49){repZ=49;repX=32;sauve();}
		else if(J1.z>60&&repZ<60){repZ=60;repX=30;sauve();dlg("fonderie",NULL);}
		else if(J1.z>101&&Q.refus<=0){Q.refus=8;dlg("porte_usine",NULL);}}
	if(!Us.e)return;
	V.porte=fminf(1.75f,V.porte+dt*.8f);
	for(int k=0;k<3;k++){Us.cu[k]-=dt;if(Us.ve[k]>0){float a=Us.ve[k];Us.ve[k]-=dt;if(hasard(0,1)<dt*50)part(CUVX[k]+hasard(-.8f,.8f),.3f,CUVZ[k]+hasard(-.8f,.8f),hasard(-2,2),hasard(1,4),hasard(-2,2),.6f,.2f,-6,0xFFB040FF,T_HALO,true);
		if(a>.85f&&Us.ve[k]<=.85f){son(S_IMPACT,1);son(S_GLACE,.5f);cam.sec=.3f;gerbe(CUVX[k],.5f,CUVZ[k],40,7,.4f,0xFF8030FF,true);if(hypotf(J1.x-CUVX[k],J1.z-CUVZ[k])<2)blesse(16,J1.x-CUVX[k],J1.z-CUVZ[k]);
			for(int i=0;i<NE;i++){Ennemi*e=&en[i];if(e->e>=E_MORT||hypotf(e->x-CUVX[k],e->z-CUVZ[k])>3.3f)continue;if(e->type==5){if(e->e!=E_MAL){e->e=E_MAL;e->t=0;nombre(e->x,sol(e->x,e->z)+4,e->z,-4,C2D_Color32(255,190,80,255));J("Colosse surchauffe");}}else touche(e,40,e->x-CUVX[k],e->z-CUVZ[k],6);}}}}
	if(Us.e==1&&J1.z>113&&vif){Us.e=2;repX=32;repZ=108;sauve();apparait(12,5,32,143);en[12].pv=en[12].pvm=2200;en[12].e=E_REPOS;static bool dit_;if(!dit_){dit_=true;dlg("colosse",NULL);}son(S_BOURDON,.9f);}
	if(Us.e!=2)return;
	if(J1.z<107)J1.z=107;static int renf;Ennemi*b=&en[12];float k=b->pv/b->pvm;if(k>.9f)renf=0;
	if(b->e<E_MORT&&((renf==0&&k<.62f)||(renf==1&&k<.3f))){renf++;for(int i=0;i<2;i++)apparait(13+i,i,32+(i?6:-6),146);J("renfort Colosse %d",renf);}
	if(b->e>=E_MORT){for(int i=13;i<NE;i++)if(en[i].e<E_MORT){en[i].e=E_MORT;en[i].t=0;}if(b->t>1.6f&&vif){Us.e=3;son(S_IMPACT,1);cam.sec=.5f;gerbe(b->x,sol(b->x,b->z)+1.4f,b->z,50,8,.6f,0xFF7020FF,true);dlg("colosse_fin",finColosse);}}
}
static void majMonde(float dt){
	Po.rouge=fmaxf(0,Po.rouge-dt);Po.orange=fmaxf(0,Po.orange-dt);Po.note=fmaxf(0,Po.note-dt);for(int i=0;i<6;i++)Tr[i].t=fmaxf(0,Tr[i].t-dt);
	if(Po.rouge>0&&hasard(0,1)<dt*8)part(J1.x+hasard(-.4f,.4f),sol(J1.x,J1.z)+.4f,J1.z+hasard(-.4f,.4f),0,1.3f,0,.7f,.14f,0,0xFF5040FF,T_HALO,true);
	for(int i=0;i<32;i++){Balle*b=&ba[i];if(b->t<=0)continue;b->t-=dt;for(int s=0;s<3&&b->t>0;s++){b->x+=b->vx*dt/3;b->z+=b->vz*dt/3;if((case_(b->x,b->z)&2)||sol(b->x,b->z)>b->y){b->t=0;gerbe(b->x,b->y,b->z,4,2,.1f,0xD0C0D0FF,false);}
		else if(b->moi){for(int k=0;k<NE;k++)if(en[k].e<E_MORT&&hypotf(en[k].x-b->x,en[k].z-b->z)<(en[k].type==5?1.1f:en[k].type==4?1.6f:en[k].type==2?.75f:.55f)){touche(&en[k],b->deg,b->vx,b->vz,2);b->t=0;break;}}
		else if(hypotf(J1.x-b->x,J1.z-b->z)<.45f&&J1.inv<=0){blesse(b->deg,b->vx,b->vz);b->t=0;}}}
	for(int i=0;i<24;i++){Piece*p=&pi_[i];if(p->t<=0)continue;p->vy-=9*dt;p->y+=p->vy*dt;float g=sol(p->x,p->z)+.25f;if(p->y<g){p->y=g;p->vy=0;}float dx=J1.x-p->x,dz=J1.z-p->z,d=hypotf(dx,dz)+.01f;if(d<3.5f){p->x+=dx/d*7*dt;p->z+=dz/d*7*dt;}if(d<.6f){p->t=0;J1.pieces++;son(S_PIECE,.6f);}}
	if(!zone)for(int i=0;i<3;i++)if(Q.feu[i]&&hasard(0,1)<dt*14){float y=sol(BX[i],BZ[i])+1.3f;part(BX[i]+hasard(-.2f,.2f),y,BZ[i]+hasard(-.2f,.2f),hasard(-.2f,.2f),hasard(1,2.2f),0,.9f,.22f,0,0xFF6020FF,T_HALO,true);}
	if(hasard(0,1)<dt*12){float y=sol(FEUX_X[zone],FEUX_Z[zone]);part(FEUX_X[zone]+hasard(-.2f,.2f),y+.4f,FEUX_Z[zone]+hasard(-.2f,.2f),hasard(-.2f,.2f),hasard(1,2.2f),0,.9f,.2f,0,0xFF6020FF,T_HALO,true);}
	ondeT-=dt;if(FLE){majFleuve(dt);return;}if(BAS){majBase(dt);return;}if(FAU){majFaub(dt);return;}if(USI){majUsine(dt);return;}
	if(zone){majVillage(dt);return;}
	float but=1-Q.suite/3.f;if(Q.gel>but){Q.gel=fmaxf(but,Q.gel-dt*.4f);if(hasard(0,1)<dt*20)part(32+hasard(-2.2f,2.2f),sol(32,PORTE_Z)+hasard(.3f,3),PORTE_Z-.5f,0,hasard(.5f,1.4f),-.3f,1,.6f,0,0xE0E8FF50,T_HALO,false);}else if(Q.gel<but)Q.gel=fminf(but,Q.gel+dt);
	if(Q.ouvert&&Q.gel<=0&&Q.angle<1.75f){if(Q.angle==0){son(S_IMPACT,.8f);porteG(false);repX=32;repZ=108;sauve();dlg("ouverte",NULL);}Q.angle+=dt*.9f;}
	Q.refus-=dt;
	if(!Q.vuPorte&&J1.z>95){Q.vuPorte=true;dlg("porte",NULL);}
	bool cb=false;for(int i=0;i<NE;i++)if(en[i].e>E_VEILLE&&en[i].e<E_MORT)cb=true;
	if(Q.ouvert&&!Q.elior&&J1.z>116&&J1.act!=A_MORT){if(cb)Q.tE+=dt;if(Q.tE>1.5f||J1.z>131)arriveE();}
	if(!cb){if(J1.z>49&&repZ<49){repZ=49;repX=CHEMINS[zone][49];sauve();}if(J1.z>90&&repZ<90){repZ=90;repX=CHEMINS[zone][90];sauve();}if(Q.elior&&J1.z>118&&repZ<118){repZ=118;repX=32;sauve();}}
}
static void majPart(float dt){for(int i=0;i<260;i++){Part*p=&pa[i];if(p->t>=p->d)continue;p->t+=dt;p->vy+=p->g*dt;p->x+=p->vx*dt;p->y+=p->vy*dt;p->z+=p->vz*dt;float g=sol(p->x,p->z)+.04f;if(p->y<g&&p->g<0){p->y=g;p->vx*=.5f;p->vz*=.5f;p->vy=0;}}for(int i=0;i<12;i++)if(no[i].t>0){no[i].t-=dt;no[i].y+=dt*1.1f;}}
static bool dansP(float x,float y,float z){if(!USI||z>47)return false;for(int k=0;k<3;k++)if(fabsf(z-PRZ[k])<1.3f)for(int j=0;j<3;j++)if(fabsf(x-32-PDX[j])<1.7f&&y>prH(k,j,NULL)+.05f)return true;return false;}   // ni dans une presse
static bool dansB(float x,float z){if(!FAU||en[12].type!=4||en[12].e>=E_RIEN)return false;float X=x-en[12].x,Z=z-en[12].z,c=cosf(en[12].a),k=sinf(en[12].a);return fabsf(X*c-Z*k)<1.9f&&fabsf(X*k+Z*c)<3.f;}   // la caméra ne passe pas dans le Blindé
static void majCam(float dt){
	if(Vi.on&&etat==JEU){cam.a=Vi.a;cam.x=J1.x;cam.z=J1.z;cam.y=sol(J1.x,J1.z)+1.55f;cam.d=2.4f;cam.p=.12f;return;}
	if(plan){if(!Nu.on||etat==TITRE)plan=false;else{float x=PORTE_X-1.1f,z=139.4f;cam.x=x;cam.z=z;cam.y=sol(PORTE_X,136)+1.55f;cam.a=atan2f(PORTE_X-.55f-x,136-z);return;}}
	if(BAS&&etat==JEU&&D.on&&Ba.e==2&&Ba.ph==1){float x=QGX-3.2f,z=QGZ-12.5f;cam.x=x;cam.z=z;cam.y=QGY+2.6f;cam.a=atan2f(QGX-x,QGZ-3.7f-z);planM=true;return;}planM=false;   // Morozov parle : on le regarde, sur son balcon
#if PHOTO==5
	{int k=(int)(temps/3)%7;static int kk=-1;if(!USI){chargeZone(6);for(int i=0;i<NE;i++)place(i);}etat=JEU;tEtat=2;D.on=false;
	static const float P[7][6]={{32,8,2.6f,32,22,1.6f},{34.5f,15,2.4f,31,24,1.6f},{30,60.8f,4.4f,33,74,.4f},{29,83,2.8f,33,98,1.f},{33,112,2.6f,31,128,2.6f},{35,121,2.f,31,127,1.8f},{30,146,2.f,34,152.5f,1.2f}};
	Us.van=k==2?4:1;Us.e=k<4?0:k<6?2:3;Us.co=k==2||k==3?1:0;Us.fl=k==2?21:k==3?200:0;if(k==3)Us.fl=fminf(Us.fl,canalL());if(kk!=k){kk=k;for(int i=0;i<NE;i++)en[i].e=E_RIEN;if(k==4||k==5){apparait(12,5,30.5f,127.5f);en[12].a=k==4?PI+.3f:PI-.5f;}}if(k==4){en[12].e=E_VISE;en[12].att=0;en[12].t=.5f;Us.ve[1]=.8f;}if(k==5){en[12].e=E_MAL;en[12].t=1;}
	J1.x=k==5?32.4f:P[k][3]-1.5f;J1.z=k==4?123.5f:k==5?125.4f:k==6?150:P[k][1]+5;J1.a=k==4||k==5?atan2f(30.5f-J1.x,127.5f-J1.z):0;J1.inv=0;J1.pv=100;cam.x=P[k][0];cam.z=P[k][1];cam.y=sol(cam.x,cam.z)+P[k][2];cam.a=atan2f(P[k][3]-cam.x,P[k][4]-cam.z);cam.p=P[k][5];return;}
#elif PHOTO==4
	{int k=(int)(temps/3)%7;static int kk=-1;if(!FAU){chargeZone(5);for(int i=0;i<NE;i++)place(i);}etat=JEU;tEtat=2;D.on=false;
	static const float P[7][6]={{33,8,2.4f,36,40,2.2f},{36,50,2.f,33,75,2.f},{29,72,2.8f,33,107,3.f},{26,98,2.f,33,107,2.f},{25,124,2.2f,33,134,1.2f},{38,130,1.6f,33,136,1.4f},{28,142,2.2f,35,152,1.6f}};
	Fa.feu=k?15:1;Fa.lam=k==3?3:2;Fa.e=k<4?0:k<6?2:3;Fa.v=k==1?1:0;Fa.froid=k==1?.5f:0;Fa.dz=fmodf(Fa.dz+dt*17,20);if(kk!=k){kk=k;for(int i=0;i<NE;i++)en[i].e=E_RIEN;if(k==4||k==5){apparait(12,4,33,136);en[12].a=k==4?PI+.7f:.9f;}}if(k==4){en[12].e=E_VISE;en[12].t=.7f;}if(k==5){en[12].e=E_MAL;en[12].t=1;}
	J1.x=k==5?35.f:P[k][3]-2.5f;J1.z=k==4?128:k==5?133.5f:P[k][1]+5;J1.a=k==4||k==5?atan2f(33-J1.x,136-J1.z):0;J1.inv=0;J1.pv=100;cam.x=P[k][0];cam.z=P[k][1];cam.y=sol(cam.x,cam.z)+P[k][2];cam.a=atan2f(P[k][3]-cam.x,P[k][4]-cam.z);cam.p=P[k][5];return;}
#elif PHOTO==3
	{int k=(int)(temps/3)%7;static int kk=-1;if(!BAS){chargeZone(4);for(int i=0;i<NE;i++)place(i);}etat=JEU;tEtat=2;D.on=false;
	static const float P[7][5]={{30,28,2.2f,38,44},{QGX-6.5f,QGZ-15,2.6f,QGX,QGZ},{30,77.5f,1.6f,24,75},{34,121,3.2f,30,150},{QGX-3.2f,QGZ-12.5f,2.6f,QGX,QGZ-3.7f},{30,118,2,30,135},{28,128,1.6f,30,133}};
	Ba.e=k<2?0:k<5?1:k==5?2:3;Ba.ph=k==5?2:1;Ba.cel=k==2?7:0;Ba.mx=30;Ba.mz=133;if(kk!=k){kk=k;for(int i=0;i<NE;i++)en[i].e=E_RIEN;if(k==5)apparait(12,3,30,135);}if(k==5){en[12].e=E_VISE;en[12].t=.6f;Ba.mo[0][0]=33;Ba.mo[0][1]=126;Ba.mo[0][2]=.6f;}
	J1.x=k==6?28.5f:P[k][3]-2;J1.z=k==6?131:P[k][1]+5;J1.inv=0;J1.pv=100;cam.x=P[k][0];cam.z=P[k][1];cam.y=sol(cam.x,cam.z)+P[k][2];cam.a=atan2f(P[k][3]-cam.x,P[k][4]-cam.z);static const float H[7]={2.6f,3.4f,1.2f,3.6f,4.8f,1.3f,.9f};cam.p=H[k];return;}
#elif defined PHOTO
	{static const float P[6][5]={{VERA_X-2.6f,VERA_Z-.6f,1.5f,VERA_X,1.05f},{34,96,3.2f,BOUR_X,4.2f},{33,46,3.4f,VERA_X-2,1.2f},{36,120,5.5f,BOUR_X-2,3.5f},{BOUR_X+9,BOUR_Z-6,2.4f,BOUR_X+2,2.2f},{32,3,2.2f,33,1.8f}};static const float Z[6]={VERA_Z,BOUR_Z,VERA_Z+2,BOUR_Z,BOUR_Z+2,30};
	int k=(int)(temps/2.2f)%6;if(!zone){
#if PHOTO==2
		chargeZone(2);rondes();So.grace=1e9f;V.porte=1.75f;porteG(false);etat=JEU;tEtat=2;D.on=false;
#else
		chargeZone(1);V.etape=3;V.t=-99;Q.elior=Co.la=true;etat=JEU;tEtat=2;D.on=false;
#endif
	}V.br[k&3]=.6f;J1.x=33;J1.z=k<3?60:100;cam.x=P[k][0];cam.z=P[k][1];cam.y=sol(cam.x,cam.z)+P[k][2];cam.a=atan2f(P[k][3]-cam.x,Z[k]-cam.z);cam.p=P[k][4];return;}
#endif
#ifdef VUE
	if(etat==TITRE){float a=PI+.55f+((int)(temps/1.0f)%5)*.785f;cam.x=J1.x+sinf(a)*VUE;cam.z=J1.z+cosf(a)*VUE;cam.y=sol(J1.x,J1.z)+1.25f;cam.a=a+PI;return;}
#endif
	if(etat==GALERIE){float a=J1.a;cam.x=J1.x+sinf(a)*3.2f;cam.z=J1.z+cosf(a)*3.2f;cam.y=sol(J1.x,J1.z)+1.12f;cam.a=a+PI;return;}
	if(etat==TITRE){float a=PI+.45f+.30f*sinf(temps*.22f);cam.x=FEUX_X[zone]-1.7f+sinf(a)*4.3f;cam.z=FEUX_Z[zone]-1.0f+cosf(a)*4.3f;cam.y=sol(FEUX_X[zone],FEUX_Z[zone])+1.86f;cam.a=a+PI;cam.p=-.06f;return;}
	if(camCherche&&etat==JEU){camCherche=false;float best=0,ba_=0;static const float O[8]={0,.6f,-.6f,1.2f,-1.2f,1.9f,-1.9f,PI};
		for(int e=0;e<2;e++){best=-1;for(int i=0;i<8;i++){float q=.6f;for(;q<5.2f;q+=.3f)if(case_(J1.x-sinf(O[i])*q,J1.z-cosf(O[i])*q)&2)break;if(q>best+.35f){best=q;ba_=O[i];}}
			float x=CHEMINS[zone][(int)clampf(J1.z,0,L-1)];if(e||(best>4.5f&&!(zone&&fabsf(J1.z-PORTE_Z)<7&&fabsf(J1.x-x)>2))||!libre(x,J1.z,.45f))break;J1.x=x;Cos[0].x=x+1.2f;Cos[1].x=x-1.2f;}   // trop à l'étroit : on reprend au milieu du chemin
		cam.a=ba_;cam.d=best<5?fmaxf(1.4f,best-.4f):5.2f;}
	cam.a+=E.cam*dt*2.3f;cam.p=clampf(cam.p+E.camy*dt*1.2f,.02f,.75f);float n=hypotf(E.x,E.z);
	if(!E.cam&&n>.3f&&J1.act==A_LIBRE){float d=angd(cam.a,atan2f(E.x,E.z));if(fabsf(d)<2.3f)cam.a+=d*dt*.95f*n;}
	if(etat==JEU&&!E.cam){ // la caméra se dégage : derrière le personnage après une téléportation, ou sur le côté si un ennemi le cache
		if(cam.vise>0){cam.vise-=dt;cam.a+=angd(cam.a,J1.a)*fminf(1,dt*9);}
		else for(int i=0;i<NE;i++){Ennemi*e=&en[i];if(e->e>=E_MORT)continue;float x=e->x-J1.x,z=e->z-J1.z,av=-(x*sinf(cam.a)+z*cosf(cam.a)),co=x*cosf(cam.a)-z*sinf(cam.a);if(av>.2f&&av<cam.d+.5f&&fabsf(co)<1.3f){cam.a+=(co>0?1:-1)*dt*2.4f;break;}}}
	cam.ox*=1-fminf(1,dt*7);cam.oz*=1-fminf(1,dt*7);float cx=J1.x+cam.ox,cz=J1.z+cam.oz,cy=sol(cx,cz)+1.65f,D0=5.2f,d=D0;for(float q=.6f;q<=D0;q+=.3f){float x=cx-sinf(cam.a)*q*cosf(cam.p),z=cz-cosf(cam.a)*q*cosf(cam.p);if((case_(x,z)&2)||dansP(x,cy+sinf(cam.p)*q+.35f,z)){d=fmaxf(1.1f,q-.4f);break;}}
	cam.d=d<cam.d?lerp(cam.d,d,fminf(1,dt*14)):lerp(cam.d,d,fminf(1,dt*3));if(cam.d<1)cam.d=D0;
	cam.x=cx-sinf(cam.a)*cam.d*cosf(cam.p);cam.z=cz-cosf(cam.a)*cam.d*cosf(cam.p);cam.y=fmaxf(cy+sinf(cam.p)*cam.d,sol(cam.x,cam.z)+.5f);
	if(FAU){static float ht;bool b=false;for(float q=0;q<=cam.d+.6f&&!b;q+=.4f)b=dansB(cx-sinf(cam.a)*q,cz-cosf(cam.a)*q);if(b&&!E.cam){float x=en[12].x-J1.x,z=en[12].z-J1.z;cam.a+=(x*cosf(cam.a)-z*sinf(cam.a)>0?1:-1)*dt*2.2f;}   // elle passe au-dessus et tourne autour
		ht+=clampf((b?1:0)-ht,-dt*2,dt*5);if(ht>0)cam.y=fmaxf(cam.y,lerp(cam.y,sol(cam.x,cam.z)+fminf(3.7f,1.7f+cam.d*.42f),ht));}
	cam.sec=fmaxf(0,cam.sec-dt);if(cam.sec>0){cam.x+=hasard(-1,1)*cam.sec*.45f;cam.y+=hasard(-1,1)*cam.sec*.45f;}
}

// ------------------------------------------------------------------ dessin
static C3D_FVec regard(void){if(Vi.on&&etat==JEU)return FVec3_New(cam.x+sinf(Vi.a)*cosf(Vi.p),cam.y+sinf(Vi.p),cam.z+cosf(Vi.a)*cosf(Vi.p));
	if(planM)return FVec3_New(QGX,QGY+5.2f,QGZ-3.7f);if(plan)return FVec3_New(cam.x+sinf(cam.a),cam.y-.02f,cam.z+cosf(cam.a));
#ifdef PHOTO
	float q=hypotf(1,1);(void)q;return FVec3_New(cam.x+sinf(cam.a)*8,sol(cam.x,cam.z)+cam.p,cam.z+cosf(cam.a)*8);
#endif
	if(etat==TITRE||etat==GALERIE)return FVec3_New(cam.x+sinf(cam.a),cam.y-.02f,cam.z+cosf(cam.a));float X=J1.x+cam.ox,Z=J1.z+cam.oz,y=sol(X,Z)+1.65f;float dx=X-cam.x,dz=Z-cam.z,dy=y-cam.y;return FVec3_New(cam.x+dx,cam.y+dy,cam.z+dz);}
static void v6(float x,float y,float z,float dx,float dy,float dz,float ex,float ey,float ez,int tx,const u8*c){ // quad centré, axes d et e
	if(dynN+6>DYNMAX)return;Som*s=&dyn[dynB][dynN];dynN+=6;static const s8 U[6][2]={{-1,-1},{1,-1},{1,1},{-1,-1},{1,1},{-1,1}};
	for(int i=0;i<6;i++){float a=U[i][0],b=U[i][1];s[i].p[0]=x+dx*a+ex*b;s[i].p[1]=y+dy*a+ey*b;s[i].p[2]=z+dz*a+ez*b;s[i].t[0]=TUV[tx][0]+TUVL*(a*.5f+.5f);s[i].t[1]=TUV[tx][1]+TUVL*(b*.5f+.5f);s[i].n[0]=0;s[i].n[1]=1;s[i].n[2]=0;memcpy(s[i].c,c,4);}}
static int nOmb,nAlp,nAdd;
static void prepDyn(void){ // ombres, puis alpha, puis additif
	dynB^=1;dynN=0;float rx=-cosf(cam.a),rz=sinf(cam.a);u8 c[4]={8,2,8,150};
#define OMB(X,Z,R) {float g0=sol(X,Z);float px=sol((X)+.4f,Z)-sol((X)-.4f,Z),pz=sol(X,(Z)+.4f)-sol(X,(Z)-.4f);v6(X,g0+.05f,Z,R,px/.8f*(R),0,0,pz/.8f*(R),R,T_HALO,c);}
	OMB(J1.x,J1.z,.75f);for(int k=0;k<2;k++)if(Cos[k].la&&etat!=TITRE&&etat!=GALERIE)OMB(Cos[k].x,Cos[k].z,.75f);for(int i=0;i<NE;i++)if((en[i].e<=E_MORT||en[i].e==E_RONDE)&&hypotf(en[i].x-cam.x,en[i].z-cam.z)<30)OMB(en[i].x,en[i].z,en[i].type==5?1.9f:en[i].type==4?2.9f:en[i].type==2?1.1f:.75f);if(!zone)for(int i=0;i<3;i++)OMB(BX[i],BZ[i],.9f);if(VIL&&(V.etape>=3||ETE))OMB(VERA_X,VERA_Z,.7f);
	if(BAS){if(Ba.e==3)OMB(Ba.mx,Ba.mz,.8f);for(int k=0;k<4;k++)if(Ba.mo[k][2]>0){float X=Ba.mo[k][0],Z=Ba.mo[k][1],y=sol(X,Z)+.08f,q=1-Ba.mo[k][2]/1.5f;u8 a[4]={150,16,24,120},b[4]={255,60,40,150};v6(X,y,Z,2.3f,0,0,0,0,2.3f,T_ROND,a);v6(X,y+.03f,Z,2.3f*q,0,0,0,0,2.3f*q,T_ROND,b);}}
	if(USI){for(int k=0;k<3;k++)if(fabsf(PRZ[k]-cam.z)<26)for(int j=0;j<3;j++){float p,h=prH(k,j,&p);u8 a[4]={0,0,0,(u8)(60+80*(1-h/3))};if(p>.30f&&p<.62f){a[0]=200;a[1]=24;a[2]=16;a[3]=90+80*(sinf(Us.h*24)>0);}v6(32+PDX[j],.27f,PRZ[k],1.3f,0,0,0,0,.95f,T_BLANC,a);
			float vt=j==1?1.7f:-1.4f;u8 b[4]={92,78,84,255};for(int i=0;i<6;i++){float z=PRZ[k]-6.2f+fmodf(i*.8f+Us.h*vt+480,4.8f);v6(32+PDX[j],.27f,z,1.2f,0,0,0,0,.07f,T_BLANC,b);}}
		if(Us.e<3&&Us.e)for(int k=0;k<3;k++)if(fabsf(CUVZ[k]-cam.z)<34){bool p=Us.cu[k]<=0;u8 a[4]={(u8)(p?230:70),(u8)(p?90:40),30,(u8)(p?120+40*sinf(temps*4):110)};v6(CUVX[k],.22f,CUVZ[k],2.95f,0,0,0,0,2.95f,T_ROND,a);}}
	if(FLE){if(Fl.e==1&&Fl.vu)OMB(QUAIX,QUAIZ,.75f);
		for(int k=0;k<4;k++)if(Fl.trou[k][2]>0){float a=clampf(Fl.trou[k][2],0,1),y=sol(Fl.trou[k][0],Fl.trou[k][1]);u8 b[4]={120,170,230,230*a},n[4]={6,12,34,250*a};v6(Fl.trou[k][0],y+.06f,Fl.trou[k][1],1.5f,0,0,0,0,1.5f,T_ROND,b);v6(Fl.trou[k][0],y+.08f,Fl.trou[k][1],1.25f,0,0,0,0,1.25f,T_ROND,n);}
		if(Fl.craq>.03f){u8 q[4]={214,234,255,40+120*Fl.craq};float y=sol(J1.x,J1.z)+.07f,s=.5f+1.1f*Fl.craq;v6(J1.x,y,J1.z,s,0,0,0,0,s,T_FISSURE,q);}}
	nOmb=dynN;
	for(int pass=0;pass<2;pass++){for(int i=0;i<260;i++){Part*p=&pa[i];if(p->t>=p->d||p->add!=pass)continue;float k=1-p->t/p->d;memcpy(c,p->c,4);c[3]=c[3]*k;float s=p->s*(p->tx==T_BLANC?.5f+.5f*k:1);v6(p->x,p->y,p->z,rx*s,0,rz*s,0,s,0,p->tx,c);}
		if(!pass){ // neige qui tombe
			u8 n[4]={236,228,246,210};if(Nu.on){n[0]=255;n[1]=130;n[2]=50;n[3]=190;}if(ETE){n[0]=255;n[1]=226;n[2]=150;n[3]=150;}for(int i=0;i<(USI?0:ETE?45:Nu.on?70:170-50*lod+(int)(90*Fa.v));i++){float h=i*7.31f,v=(1.3f+fmodf(i*.37f,1))*(ETE?.15f:1);float x=cam.x+fmodf(h*3.7f+temps*1.6f+sinf(temps+h)*.5f-cam.x+4096,20)-10,z=cam.z+fmodf(h*5.3f+temps*.4f-cam.z+4096,20)-10,y=cam.y+6-fmodf(h+temps*v+cam.y,9);float s=.022f+.012f*(i%3);if(Fa.v>.05f){z=cam.z+fmodf(h*5.3f+temps*.4f-Fa.dz-cam.z+4096,20)-10;v6(x,y,z,0,-.05f*Fa.v,.05f+.42f*Fa.v,rx*s,s,rz*s,T_ROND,n);}else v6(x,y,z,rx*s,0,rz*s,0,s,0,T_ROND,n);}nAlp=dynN-nOmb;}
		else{
			for(int i=0;i<32;i++)if(ba[i].t>0){Balle*b=&ba[i];float v=hypotf(b->vx,b->vz);u8 q[4]={255,b->moi?120:60,b->moi?200:40,255};v6(b->x,b->y,b->z,b->vx/v*.45f,0,b->vz/v*.45f,0,.07f,0,T_HALO,q);v6(b->x,b->y,b->z,rx*.16f,0,rz*.16f,0,.16f,0,T_HALO,q);}
			for(int i=0;i<NE;i++){Ennemi*e=&en[i];if(e->type>=4)continue;if(TIREUR(e)&&e->e==E_VISE){float a=clampf(e->t/.95f,0,1),y=sol(e->x,e->z)+1.3f,l=e->type==3?12:6;u8 q[4]={255,30,40,40+170*a};float sx=e->x+sinf(e->a)*1.1f-cosf(e->a)*.14f,sz=e->z+cosf(e->a)*1.1f+sinf(e->a)*.14f;v6(sx+sinf(e->a)*l,y,sz+cosf(e->a)*l,sinf(e->a)*l,0,cosf(e->a)*l,0,.025f,0,T_BLANC,q);}
				if(e->e==E_VISE&&!TIREUR(e)){float a=e->t*2;u8 q[4]={255,40,40,120};v6(e->x,sol(e->x,e->z)+1.2f,e->z,rx*(.6f+a),0,rz*(.6f+a),0,.6f+a,0,T_HALO,q);}}
			for(int i=zone?3:0;i<4;i++){bool f=i==3||Q.feu[i];if(!f)continue;float x=i==3?FEUX_X[zone]:BX[i],z=i==3?FEUX_Z[zone]:BZ[i],y=sol(x,z)+(i==3?.5f:1.4f),s=1.5f+.12f*sinf(temps*11+i);u8 q[4]={255,90,30,90};v6(x,y,z,rx*s,0,rz*s,0,s,0,T_HALO,q);}
			if(ETE){for(int i=0;i<NR;i++){Ennemi*e=&en[i];if(hypotf(e->x-cam.x,e->z-cam.z)>26)continue;float a=e->a,sx=sinf(a),cz=cosf(a);u8 q[4]={255,40,30,120};for(int k=0;k<8;k++){float rr=.9f+k*.9f,l=rr*.46f;q[3]=95-k*8;float x=e->x+sx*rr,z=e->z+cz*rr;if(!voit(e->x,e->z,x,z))break;v6(x,sol(x,z)+.09f,z,-cz*l,0,sx*l,sx*.45f,0,cz*.45f,T_BLANC,q);}}
				for(int i=0;i<4;i++)if(!(So.m>>i&1)){float x=obsX(i),z=obsZ(i),s=.5f+.08f*sinf(temps*3);u8 q[4]={120,220,255,200};v6(x,sol(x,z)+1.9f+.1f*sinf(temps*2),z,rx*s,0,rz*s,0,s,0,T_HALO,q);s=1.5f;q[3]=70;v6(x,sol(x,z)+.1f,z,s,0,0,0,0,s,T_HALO,q);}}
			if(Nu.on)for(int i=0;i<6;i++){float x=CHEMINS[2][(int)FNZ[i]]+FNX[i],z=FNZ[i],s=3.f+.2f*sinf(temps*9+i);if(fabsf(z-cam.z)>45)continue;u8 q[4]={255,100,30,110};v6(x,sol(x,z)+1.2f,z,rx*s,0,rz*s,0,s,0,T_HALO,q);}
			if(Nu.on&&Nu.e<2&&!D.on){float x=Nu.e?PORTE_X:BOUR_X+3.3f,z=Nu.e?PORTE_Z-1:BOUR_Z,s=.55f+.08f*sinf(temps*3);u8 q[4]={120,220,255,200};v6(x,sol(x,z)+2.3f,z,rx*s,0,rz*s,0,s,0,T_HALO,q);}
			for(int i=0;i<6;i++)if(Tr[i].t>0){float*a=Tr[i].a,*b=Tr[i].b,k=Tr[i].t/.35f;u8 q[4]={255,206,110,220*k};float mx=(a[0]+b[0])*.5f,my=(a[1]+b[1])*.5f,mz=(a[2]+b[2])*.5f,ex=(b[0]-a[0])*.5f,ey=(b[1]-a[1])*.5f,ez=(b[2]-a[2])*.5f,l=hypotf(ex,ez)+.01f;v6(mx,my,mz,ex,ey,ez,0,.035f,0,T_BLANC,q);v6(mx,my,mz,ex,ey,ez,ez/l*.035f,0,-ex/l*.035f,T_BLANC,q);}
			for(int i=0;i<NE;i++)if(en[i].marq>0&&en[i].e<E_MORT){u8 q[4]={255,200,70,190};float y=sol(en[i].x,en[i].z)+(en[i].type==2?3.1f:2.55f);v6(en[i].x,y,en[i].z,rx*.17f,.17f,rz*.17f,-rx*.17f,.17f,-rz*.17f,T_BLANC,q);}   // cible marquée par Ghost
			if(FLE){for(int k=0;k<3;k++)if(!(Fl.cib>>k&1)){u8 q[4]={255,50,40,150};float s=1.2f+.15f*sinf(temps*4+k);v6(VERX[k],VERY[k],VERZ[k],rx*s,0,rz*s,0,s,0,T_HALO,q);}
				for(int i=0;i<8;i++)if(!(Fl.giv>>i&1)&&fabsf(GIVZ[i]-cam.z)<30){u8 q[4]={120,200,255,120};float s=.6f+.08f*sinf(temps*3+i);v6(GIVX[i],sol(GIVX[i],GIVZ[i])+.3f,GIVZ[i],rx*s,0,rz*s,0,s,0,T_HALO,q);}
				if(Fl.e==1&&Fl.vu&&!D.on){u8 q[4]={120,220,255,200};float s=.5f+.08f*sinf(temps*3);v6(QUAIX,sol(QUAIX,QUAIZ)+2.4f,QUAIZ,rx*s,0,rz*s,0,s,0,T_HALO,q);}}
			if(BAS)for(int k=0;k<3;k++)if(!(Ba.pro>>k&1)&&fabsf(PROZ[k]-cam.z)<44){float X=pjX(k),Z=pjZ(k),x=PROX[k],y=PROY[k],z=PROZ[k],Y=sol(X,Z)+.1f,s=2.3f,al=Ba.al>0?.55f:1;
				u8 q[4]={255,240*al,190*al,150},r[4]={255,236*al,180*al,20},t[4]={255,240,200,200};v6(X,Y,Z,s,0,0,0,0,s,T_HALO,q);v6(X,Y+.02f,Z,s*.8f,0,0,0,0,s*.8f,T_ROND,r);s=1.1f;v6(x,y,z,rx*s,0,rz*s,0,s,0,T_HALO,t);
				float ex=(X-x)*.5f,ey=(Y-y)*.5f,ez=(Z-z)*.5f;for(int i=1;i<4;i++){float l=.22f*i*i;v6(x+ex,y+ey,z+ez,ex,ey,ez,rx*l,0,rz*l,T_BLANC,r);}}
			if(BAS&&!D.on){for(int i=0;i<3;i++)if(!(Ba.cel>>i&1)&&fabsf(CELZ[i]-cam.z)<30){u8 q[4]={120,220,255,190};float s=.45f+.07f*sinf(temps*3),X=CELX[i]+CELS[i]*2.1f;v6(X,sol(CELX[i],CELZ[i])+2.5f,CELZ[i],rx*s,0,rz*s,0,s,0,T_HALO,q);}
				if(Ba.e==3){u8 q[4]={120,220,255,200};float s=.6f+.08f*sinf(temps*3);v6(QGX,QGY+2.f,QGZ-3.2f,rx*s,0,rz*s,0,s,0,T_HALO,q);}}
			if(FAU){for(int k=0;k<4;k++){bool f=Fa.feu>>k&1;if((!f&&D.on)||fabsf(FUTZ[k]-cam.z)>42)continue;float y=sol(FUTX[k],FUTZ[k])+(f?1.4f:2.f),s=f?1.5f+.12f*sinf(temps*11+k):.42f+.07f*sinf(temps*3);u8 q[4]={f?255:120,f?90:220,f?30:255,f?100:190};v6(FUTX[k],y,FUTZ[k],rx*s,0,rz*s,0,s,0,T_HALO,q);}
				if(fabsf(107-cam.z)<50)for(int k=0;k<3;k++){float s=Fa.lam>>k&1?.75f:.34f,y=sol(32,106)+2.93f;u8 q[4]={Fa.lam>>k&1?120:255,Fa.lam>>k&1?255:50,Fa.lam>>k&1?150:40,220};v6(33.1f-k*1.1f+Fa.tr*8.7f,y,105.6f,rx*s,0,rz*s,0,s,0,T_HALO,q);}
				if(!Fa.e&&!D.on)for(int k=0;k<3;k++)if(fabsf(LEVZ[k]-cam.z)<30){u8 q[4]={120,220,255,190};float s=.42f+.07f*sinf(temps*3);v6(LEVX[k],sol(LEVX[k],LEVZ[k])+2.2f,LEVZ[k],rx*s,0,rz*s,0,s,0,T_HALO,q);}
				if(Fa.e==3&&!D.on){u8 q[4]={120,220,255,200};float s=.6f+.08f*sinf(temps*3);v6(CONX,sol(CONX,CONZ)+2,CONZ,rx*s,0,rz*s,0,s,0,T_HALO,q);}
				if(Fa.e==2&&en[12].e==E_VISE){Ennemi*e=&en[12];float l=9,k=clampf(e->t,0,1);u8 q[4]={255,40,40,50+110*k};v6(e->x+sinf(e->a)*(l+2),sol(e->x,e->z)+.12f,e->z+cosf(e->a)*(l+2),cosf(e->a)*1.3f,0,-sinf(e->a)*1.3f,sinf(e->a)*l,0,cosf(e->a)*l,T_BLANC,q);}
				if(Fa.e==2&&en[12].e<E_MORT){Ennemi*e=&en[12];float s=e->e==E_MAL?1.7f+.2f*sinf(temps*12):.9f;u8 q[4]={255,100,30,e->e==E_MAL?200:110};v6(e->x-sinf(e->a)*2.6f,sol(e->x,e->z)+1,e->z-cosf(e->a)*2.6f,rx*s,0,rz*s,0,s,0,T_HALO,q);}}
			if(USI){if(Us.co&&fabsf(80-cam.z)<44){float al=Us.co==2&&Us.t>4?clampf((7-Us.t)/3,0,1):Us.co==3?clampf(3-Us.t,0,1):1;u8 q[4]={255,130,30,(u8)(235*al)},r[4]={255,90,20,(u8)(70*al)};int n;const Pt*p=canal(&n);float l=Us.fl;
					for(int i=1;i<n&&l>0;i++){float dx=p[i].x-p[i-1].x,dz=p[i].z-p[i-1].z,g=fabsf(dx)+fabsf(dz),k=fminf(1,l/g)*.5f,X=32+p[i-1].x+dx*k,Z=p[i-1].z+dz*k;bool h=dx!=0;float a=fabsf(dx)*k+.3f,b=fabsf(dz)*k+.3f;v6(X,.26f,Z,h?a:.36f,0,0,0,0,h?.36f:b,T_BLANC,q);v6(X,.30f,Z,h?a+.7f:1.2f,0,0,0,0,h?1.2f:b+.7f,T_HALO,r);l-=g;}}
				if(!Us.e&&!D.on&&fabsf(72-cam.z)<40){static const float NX[3]={32,25,39},NZ[3]={68,76,76};for(int k=0;k<3;k++){float s=Us.van>>k&1?1:-1;u8 q[4]={90,210,255,(u8)(170+50*sinf(temps*5))};for(int i=0;i<3;i++)v6(NX[k]+s*(.7f+i*.55f),.34f,NZ[k],.16f+.03f*i,0,0,0,0,.40f-.10f*i,T_BLANC,q);}
					for(int k=0;k<4;k++){u8 q[4]={(u8)(k==3?255:120),(u8)(k==3?160:220),(u8)(k==3?60:255),190};float s=.42f+.07f*sinf(temps*3);v6(VANX[k],2.35f,VANZ[k],rx*s,0,rz*s,0,s,0,T_HALO,q);}}
				if(Us.e==2)for(int k=0;k<3;k++){if(Us.cu[k]<=0){u8 q[4]={120,220,255,200};float s=.5f+.09f*sinf(temps*4);v6(LCUX[k],2.35f,LCUZ[k],rx*s,0,rz*s,0,s,0,T_HALO,q);}if(Us.ve[k]>.3f){u8 q[4]={255,150,40,235},r[4]={255,100,30,110};v6(CUVX[k],2.6f,CUVZ[k],rx*.42f,0,rz*.42f,0,2.6f,0,T_BLANC,q);v6(CUVX[k],2.6f,CUVZ[k],rx*1.4f,0,rz*1.4f,0,3.2f,0,T_HALO,r);v6(CUVX[k],.35f,CUVZ[k],2.4f,0,0,0,0,2.4f,T_HALO,q);}}
				if(Us.e==2&&en[12].e<E_MORT){Ennemi*e=&en[12];bool h=e->e==E_MAL;float s=h?1.9f+.2f*sinf(temps*12):.7f+.5f*(e->e==E_VISE&&e->att==2);u8 q[4]={255,110,30,(u8)(h?210:120)};v6(e->x+sinf(e->a)*.6f,sol(e->x,e->z)+(h?1.6f:2.2f),e->z+cosf(e->a)*.6f,rx*s,0,rz*s,0,s,0,T_HALO,q);if(e->e==E_VISE&&e->att==0){u8 r[4]={255,40,40,(u8)(140*clampf(e->t/.8f,0,1))};v6(e->x+sinf(e->a)*2.1f,.32f,e->z+cosf(e->a)*2.1f,3,0,0,0,0,3,T_ROND,r);}}
				if(Us.e==3&&!D.on){u8 q[4]={120,220,255,200};float s=.6f+.08f*sinf(temps*3);v6(BURX,2,BURZ,rx*s,0,rz*s,0,s,0,T_HALO,q);}}
			if(ondeT>0){float s=(1-ondeT/.5f)*3.4f+.3f;u8 q[4]={255,70,70,200*ondeT/.5f};float y=sol(ondeX,ondeZ)+.12f;for(int k=0;k<18;k++){float a=k*PI/9;v6(ondeX+sinf(a)*s,y+.12f,ondeZ+cosf(a)*s,cosf(a)*.6f,0,-sinf(a)*.6f,0,.3f,0,T_HALO,q);}}
			if(VIL){for(int i=0;i<4;i++)if(V.br[i]>0){u8 q[4]={255,190,90,220*V.br[i]};float s=.6f+1.3f*(1-V.br[i])+.5f;v6(CLOX[i],sol(CLOX[i],CLOZ[i])+1.7f,CLOZ[i],rx*s,0,rz*s,0,s,0,T_HALO,q);}
				if(V.bb>0){u8 q[4]={255,190,90,150*V.bb};float s=2.6f;v6(BOUR_X,sol(BOUR_X,BOUR_Z)+7.6f,BOUR_Z,rx*s,0,rz*s,0,s,0,T_HALO,q);}
				if(zone==1)for(int i=0;i<5;i++)if(!(V.ecl>>i&1)){u8 q[4]={255,50,80,110};float s=.7f+.1f*sinf(temps*3+i);v6(ECLX[i],sol(ECLX[i],ECLZ[i])+.75f,ECLZ[i],rx*s,0,rz*s,0,s,0,T_HALO,q);}}
			if(!zone&&(!Q.fini||etat==FLASH)&&en[12].e>=E_MORT){u8 q[4]={255,40,70,110};float s=1.8f+.2f*sinf(temps*2);v6(MEMX,sol(MEMX,MEMZ)+1.5f,MEMZ,rx*s,0,rz*s,0,s,0,T_HALO,q);}
			nAdd=dynN-nOmb-nAlp;}}
}
static void buf(Som*b){C3D_BufInfo*i=C3D_GetBufInfo();BufInfo_Init(i);BufInfo_Add(i,b,sizeof(Som),4,0x3210);}
static void scene3D(float iod){
	aCloche=VIL&&V.etape!=9;
	C3D_Mtx pr,vw,m;Mtx_PerspStereoTilt(&pr,C3D_AngleFromDegrees(Vi.on?17:44),400.f/240,.25f,70,iod,6,false);Mtx_LookAt(&vw,FVec3_New(cam.x,cam.y,cam.z),regard(),FVec3_New(0,1,0),false);Mtx_Multiply(&VP,&pr,&vw);
	etat3D();C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,uVp,&VP);C3D_FVUnifSet(GPU_VERTEX_SHADER,uLdir,.42f,.74f,-.52f,0);teinte(1,1,1,0,0,0);
	// lumière ponctuelle la plus utile
	float lx=FEUX_X[zone],ly=sol(FEUX_X[zone],FEUX_Z[zone])+.9f,lz=FEUX_Z[zone],lr=8.5f,r=1.25f,g=.5f,b=.2f,f=.9f+.1f*sinf(temps*13)+.05f*sinf(temps*29);
	if(J1.act==A_CRI&&etat!=TITRE){lx=J1.x;lz=J1.z;ly=sol(lx,lz)+1;lr=6;r=1.f;g=.3f;b=1.f;if(J1.qui){r=.2f;g=1.1f;b=.55f;}}
	else if(USI&&etat!=GALERIE){lx=32;ly=4;lr=12;r=.85f;g=.50f;b=.28f;f=1;lz=J1.z<56?clampf(J1.z+2,14,46):J1.z<105?78:130;if(J1.z>=56)lr=17;if(Us.co&&J1.z<105){Pt q=canalP(Us.fl);lx=q.x;lz=q.z;ly=1.6f;lr=11;r=1.5f;g=.7f;b=.25f;}if(Us.e==2)for(int k=0;k<3;k++)if(Us.ve[k]>0){lx=CUVX[k];lz=CUVZ[k];ly=2;lr=13;r=1.6f;g=.75f;b=.25f;}}
	else if(FAU&&etat!=GALERIE){float m=hypotf(J1.x-lx,J1.z-lz);for(int k=0;k<4;k++)if(Fa.feu>>k&1){float d=hypotf(J1.x-FUTX[k],J1.z-FUTZ[k]);if(d<m){m=d;lx=FUTX[k];lz=FUTZ[k];ly=sol(lx,lz)+1.9f;}}if(Fa.e==2&&en[12].e<=E_MORT){lx=en[12].x+sinf(en[12].a)*3.6f;lz=en[12].z+cosf(en[12].a)*3.6f;ly=sol(lx,lz)+1.3f;lr=8;r=1;g=.86f;b=.6f;if(en[12].e>=E_MAL){r=1.2f;g=.5f;b=.2f;}}}
	else if(BAS&&etat!=GALERIE){ // sous un projecteur, tout devient blanc ; sur la place, c'est le bâtiment qui éclaire
		if(J1.z>104){lx=QGX;lz=QGZ-7;ly=QGY+3.5f;lr=13;r=1.05f;g=.62f;b=.36f;f=1;}
		else if(J1.z>24&&J1.z<66){float m=9;for(int k=0;k<3;k++)if(!(Ba.pro>>k&1)){float X=pjX(k),Z=pjZ(k),d=hypotf(J1.x-X,J1.z-Z);if(d<m){m=d;lx=X;lz=Z;ly=sol(X,Z)+1.6f;lr=5.5f;r=1.15f;g=1.05f;b=.8f;f=1;}}}}
	else if(Nu.on){float b=1e9;for(int i=0;i<6;i++){float x=CHEMINS[2][(int)FNZ[i]]+FNX[i],d=hypotf(J1.x-x,J1.z-FNZ[i]);if(d<b){b=d;lx=x;lz=FNZ[i];}}ly=sol(lx,lz)+1.4f;lr=12;r=1.05f;g=.42f;b=.18f;}
	else if(zone){if(V.etape>=1&&V.etape<3&&J1.z>88){lx=BOUR_X+3;lz=BOUR_Z;ly=sol(lx,lz)+4;lr=13;f=.25f+.9f*V.bb;for(int i=0;i<4;i++)if(V.br[i]>.05f){lx=CLOX[i];lz=CLOZ[i];ly=sol(lx,lz)+1.8f;lr=9;f=V.br[i]*1.1f;}}}
	else if(J1.z>90&&etat!=TITRE){float bd=99;lr=.1f;for(int i=0;i<3;i++)if(Q.feu[i]){float d=hypotf(J1.x-BX[i],J1.z-BZ[i]);if(d<bd){bd=d;lx=BX[i];lz=BZ[i];ly=sol(lx,lz)+1.8f;lr=9;}}if(J1.z>132){lx=MEMX;lz=MEMZ;ly=sol(lx,lz)+1.6f;lr=9;r=1.2f;g=.15f;b=.3f;}}
	if(etat==GALERIE){lx=cam.x;lz=cam.z;ly=cam.y+1.2f;lr=9;r=.42f;g=.42f;b=.40f;f=1;}
	C3D_FVUnifSet(GPU_VERTEX_SHADER,uLpos,lx,ly,lz,1/(lr*lr));C3D_FVUnifSet(GPU_VERTEX_SHADER,uLcol,r*f,g*f,b*f,0);
	// ciel
	C3D_FVUnifSet(GPU_VERTEX_SHADER,uFog,0,0,0,0);lumiere(true);C3D_DepthTest(false,GPU_ALWAYS,GPU_WRITE_COLOR);C3D_CullFace(GPU_CULL_NONE);C3D_FVUnifSet(GPU_VERTEX_SHADER,uLcol,0,0,0,0);m=at(cam.x,cam.y-1,cam.z,0,1);if(ETE)teinte(1.3f,1.8f,1.5f,.42f,.30f,.17f);dess(mCiel,&m);if(!ETE)dess(mVille,&m);teinte(1,1,1,0,0,0);
	C3D_FVUnifSet(GPU_VERTEX_SHADER,uLcol,r*f,g*f,b*f,0);C3D_DepthTest(true,GPU_GREATER,GPU_WRITE_ALL);cullN();C3D_FVUnifSet(GPU_VERTEX_SHADER,uFog,Vi.on?26:13-2.5f*lod-6*Fa.v,1/(Vi.on?46.f:33.f-9*lod-7*Fa.v),1,0);lumiere(false);
	// décor : blocs visibles
	buf(vz);Mtx_Identity(&m);C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,uMdl,&m);float fx=sinf(cam.a),fz=cosf(cam.a);for(int j=0;j<L/16;j++)for(int i=0;i<W/16;i++){float x=i*16+8-cam.x,z=j*16+8-cam.z,d=hypotf(x,z);if(d>58-11*lod)continue;float av=x*fx+z*fz,co=fabsf(-x*fz+z*fx);if(av<-12||(d>14&&co*.80f>av*.60f+15))continue;if(bloc[j][i].n)C3D_DrawArrays(GPU_TRIANGLES,bloc[j][i].d,bloc[j][i].n);}
	buf(vbo);
	// objets
	if(VIL){
		for(int i=0;i<4;i++){float y=sol(CLOX[i],CLOZ[i]);if(hypotf(CLOX[i]-cam.x,CLOZ[i]-cam.z)>46)continue;if(V.br[i]>0)teinte(1,1,1,.5f*V.br[i],.34f*V.br[i],.1f*V.br[i]);m=at(CLOX[i],y+2.02f,CLOZ[i],0,1);Mtx_RotateX(&m,.55f*V.br[i]*sinf(V.br[i]*22),true);dess(mCloche,&m);teinte(1,1,1,0,0,0);}
		if(hypotf(BOUR_X-cam.x,BOUR_Z-cam.z)<58){m=at(BOUR_X,sol(BOUR_X-5,BOUR_Z)+8.75f,BOUR_Z,0,1);Mtx_RotateX(&m,.5f*V.bb*sinf(V.bb*16),true);dess(mBourdon,&m);}
		if((V.etape>=3||ETE)&&hypotf(VERA_X-cam.x,VERA_Z-cam.z)<46){Pose p={0};p.tx=.22f;p.hx=-.12f+.03f*sinf(temps);p.ap[0]=p.ap[1]=.55f;p.ae[0]=p.ae[1]=1.25f;p.ar[0]=p.ar[1]=-.25f;float d=atan2f(J1.x-VERA_X,J1.z-VERA_Z);p.hy=clampf(angd(-PI/2,d),-.8f,.8f);m=at(VERA_X,sol(VERA_X,VERA_Z),VERA_Z,-PI/2,.80f);dessPerso(&cVera,&m,&p,.03f*sinf(temps*2),0,false);}}
	else if(FLE){
		for(int k=0;k<3;k++)if(!(Fl.cib>>k&1)&&hypotf(VERX[k]-cam.x,VERZ[k]-cam.z)<56){m=at(VERX[k],VERY[k],VERZ[k],.3f*k,1);Mtx_RotateZ(&m,.05f*sinf(temps*1.3f+k),true);dess(mVer,&m);}
		for(int i=0;i<8;i++)if(!(Fl.giv>>i&1)&&fabsf(GIVZ[i]-cam.z)<34){m=at(GIVX[i],sol(GIVX[i],GIVZ[i]),GIVZ[i],i,1.5f);dess(mGiv,&m);}
		if(Fl.e==1&&Fl.vu){Pose p={0};float s=sinf(temps*1.6f);p.bas=-.015f+.008f*s;p.lp[0]=.08f;p.lp[1]=-.1f;p.lk[0]=p.lk[1]=.08f;p.ap[0]=.1f;p.ae[0]=.4f;p.ar[0]=.2f;p.ap[1]=.25f;p.ae[1]=1.05f;p.ar[1]=.18f;m=at(QUAIX,sol(QUAIX,QUAIZ),QUAIZ,atan2f(J1.x-QUAIX,J1.z-QUAIZ),TA[2]);dessPerso(&cGhost,&m,&p,.04f*s,6,false);}}
	else if(BAS){
		for(int k=0;k<3;k++)if(fabsf(PROZ[k]-cam.z)<50){float X=pjX(k)-PROX[k],Z=pjZ(k)-PROZ[k],an=atan2f(X,Z),p=atan2f(PROY[k]-sol(pjX(k),pjZ(k)),hypotf(X,Z));if(Ba.pro>>k&1){teinte(.35f,.3f,.35f,0,0,0);an=k;p=.7f;}m=at(PROX[k],PROY[k],PROZ[k],an,1.25f);Mtx_RotateX(&m,p,true);dess(mProj,&m);teinte(1,1,1,0,0,0);}
		for(int i=0;i<3;i++)if(fabsf(CELZ[i]-cam.z)<44){float sg=CELS[i],y=sol(CELX[i],CELZ[i]),a=sg*PI/2;bool li=Ba.cel>>i&1;
			if(!li){m=at(CELX[i]+sg*1.62f,y,CELZ[i],a,1);dess(mGril,&m);}
			for(int q=0;q<2;q++){Pose p={0};float X=CELX[i]+sg*(li?2.7f:.95f),Z=CELZ[i]+(li?(q?2.3f:-2.1f):(q?.36f:-.34f)),d=angd(a,atan2f(J1.x-X,J1.z-Z)),s=sinf(temps*1.7f+q*2+i);p.bas=-.02f+.01f*s;p.hy=clampf(d,-.9f,.9f);p.lp[0]=.06f;p.lp[1]=-.06f;p.lk[0]=p.lk[1]=.08f;if(li){p.ap[0]=p.ap[1]=.1f;p.ae[0]=p.ae[1]=.35f+.1f*s;if(q&&d>-1.2f&&d<1.2f){p.ap[1]=2.5f;p.ae[1]=.35f+.25f*sinf(temps*6);p.ar[1]=.3f;}}else{p.ap[0]=p.ap[1]=1.0f;p.ae[0]=p.ae[1]=1.3f;p.hx=.12f;}
				m=at(X,li?sol(X,Z):y,Z,a,q?.88f:.82f);if(q)dessPerso(&cHab,&m,&p,.03f*s,0,false);else{teinte(.90f,.92f,1.f,0,0,0);dessPerso(&cHab,&m,&p,.03f*s,0,false);teinte(1,1,1,0,0,0);}}}
		if(Ba.e<2||(Ba.e==2&&Ba.ph==1)){Pose p={0};bool or_=Ba.e==2&&Ba.mt>(Ba.v?1.2f:1.9f);p.ap[0]=-.45f;p.ae[0]=.9f;p.ar[0]=.12f;p.ap[1]=or_?1.6f:-.45f;p.ae[1]=or_?.05f:.9f;p.ar[1]=.12f;p.hx=.15f;if(hypotf(QGX-cam.x,QGZ-cam.z)<56){m=at(QGX,QGY+3.72f,QGZ-3.7f,PI+clampf(angd(PI,atan2f(J1.x-QGX,J1.z-QGZ)),-.7f,.7f),1.05f);dessPerso(&cMoro,&m,&p,.05f*sinf(temps*2),0,false);}}
		if(Ba.e==3){Pose p={0};float s=sinf(temps*1.8f);p.bas=-.42f;p.lp[0]=1.45f;p.lk[0]=1.55f;p.lp[1]=.1f;p.lk[1]=1.6f;p.tx=.35f+.03f*s;p.hx=.3f;p.ap[0]=.9f;p.ae[0]=.9f;p.ap[1]=.3f;p.ae[1]=.2f;p.ap[0]=p.ap[1]=-.75f;p.ae[0]=p.ae[1]=.35f;p.ar[0]=p.ar[1]=-.35f;m=at(Ba.mx,sol(Ba.mx,Ba.mz),Ba.mz,PI,1.05f);dessPerso(&cMoro,&m,&p,0,0,false);   // les mains liées dans le dos
			for(int q=0;q<2;q++){Pose h={0};float X=Ba.mx+(q?1.25f:-1.25f),Z=Ba.mz+.55f;h.bas=-.015f+.01f*s;h.lp[0]=.12f;h.lp[1]=-.12f;h.lk[0]=h.lk[1]=.08f;h.hx=.18f;h.hy=q?.5f:-.5f;h.ap[0]=h.ap[1]=.35f;h.ae[0]=h.ae[1]=1.5f;h.ar[0]=h.ar[1]=-.35f;m=at(X,sol(X,Z),Z,PI+(q?.35f:-.35f),q?.9f:.86f);dessPerso(&cHab,&m,&h,.03f*s,0,false);}}}
	else if(USI){
		for(int k=0;k<3;k++)if(fabsf(PRZ[k]-cam.z)<40)for(int j=0;j<3;j++){m=at(32+PDX[j],.2f+prH(k,j,NULL),PRZ[k],0,1);dess(mPres,&m);}
		for(int k=0;k<7;k++){bool c=k>3;float X=c?LCUX[k-4]:VANX[k],Z=c?LCUZ[k-4]:VANZ[k];if(fabsf(Z-cam.z)>40)continue;float a=c?(X<32?PI/2:-PI/2):PI;m=at(X,.15f,Z,a,1);dess(mArmo,&m);m=at(X+sinf(a)*.26f,.87f,Z+cosf(a)*.26f,a,1);bool on=!c&&k<3&&(Us.van>>k&1);if(!c&&k<3)Mtx_RotateZ(&m,on?.6f:-.6f,true);Mtx_RotateX(&m,-.7f+1.4f*sinf(PI*Us.man[k]),true);dess(mMane,&m);}
		for(int k=0;k<3;k++)if(fabsf(CUVZ[k]-cam.z)<44){float i=Us.ve[k]>0?sinf(clampf(Us.ve[k]/1.3f,0,1)*PI):0;m=at(CUVX[k],4.9f,CUVZ[k],.3f,1);Mtx_Translate(&m,0,3.4f,0,true);Mtx_RotateZ(&m,.9f*i+.03f*sinf(temps+k),true);Mtx_Translate(&m,0,-3.4f,0,true);if(Us.cu[k]>0)teinte(.75f,.72f,.75f,0,0,0);dess(mCuve,&m);teinte(1,1,1,0,0,0);}
		if(en[12].type==5&&en[12].e<=E_RIEN&&Us.e>=2&&hypotf(en[12].x-cam.x,en[12].z-cam.z)>1.6f){Ennemi*e=&en[12];if(e->flash>0)teinte(1,1,1,.4f,.3f,.3f);else if(e->e==E_MORT)teinte(.42f,.36f,.38f,.03f,0,0);else if(e->e==E_MAL)teinte(1,.8f,.7f,.42f+.08f*sinf(temps*14),.12f,0);else if(e->e==E_VISE)teinte(1,1,1,.3f*clampf(e->t,0,1),0,0);
			m=at(e->x,sol(e->x,e->z),e->z,e->a,1.95f);dessPerso(&cCol,&m,&e->p,0,0,false);teinte(1,1,1,0,0,0);}
		if(Us.e==3&&fabsf(BURZ-cam.z)<40){Pose p={0};float s=sinf(temps*1.8f),X=BURX+.3f,Z=BURZ+1.1f;p.bas=-.015f+.01f*s;p.lp[0]=.1f;p.lp[1]=-.1f;p.lk[0]=p.lk[1]=.08f;p.ap[0]=p.ap[1]=1.9f;p.ae[0]=p.ae[1]=.7f;p.ar[0]=p.ar[1]=.45f;p.hx=.1f;m=at(X,sol(X,Z),Z,PI,.9f);dessPerso(&cHab,&m,&p,.03f*s,0,false);}}
	else if(FAU){
		for(int k=0;k<3;k++)if(fabsf(LEVZ[k]-cam.z)<40){float y=sol(LEVX[k],LEVZ[k]);m=at(LEVX[k],y,LEVZ[k],PI,1);dess(mArmo,&m);m=at(LEVX[k],y+.72f,LEVZ[k]-.26f,PI,1);Mtx_RotateX(&m,-.7f+1.4f*sinf(PI*Fa.man[k]),true);dess(mMane,&m);}
		if(fabsf(107-cam.z)<52){float q=Fa.tr*Fa.tr*(3-2*Fa.tr);m=at(32+8.7f*q,sol(32,107)-.05f,107,0,1);dess(mTram,&m);}
		if(en[12].type==4&&en[12].e<=E_RIEN&&Fa.e>=2){Ennemi*e=&en[12];float y=sol(e->x,e->z);if(e->flash>0)teinte(1,1,1,.4f,.3f,.3f);else if(e->e==E_MORT)teinte(.35f,.30f,.32f,.05f,.01f,0);else if(e->e==E_VISE)teinte(1,1,1,.3f*e->t,0,0);
			float tr=e->e==E_VISE?.03f*sinf(temps*60):e->e==E_FRAPPE?.03f*sinf(temps*40):e->e==E_MAL?-.06f:.012f*sinf(e->ph*3);m=at(e->x,y+(e->e==E_VISE?.02f*sinf(temps*70):0),e->z,e->a,1);Mtx_RotateX(&m,tr,true);C3D_Mtx t=m;dess(mBlin,&m);Mtx_Translate(&t,0,1.95f,-.35f,true);Mtx_RotateY(&t,e->e>=E_MAL?.6f:angd(e->a,atan2f(J1.x-e->x,J1.z-e->z)),true);if(e->e>=E_MAL)Mtx_RotateX(&t,.18f,true);dess(mTour,&t);teinte(1,1,1,0,0,0);}}
	else for(int i=0;i<3;i++){float y=sol(BX[i],BZ[i]);if(fabsf(BZ[i]-cam.z)>45)break;m=at(BX[i],y,BZ[i],0,1);dess(mBras[i],&m);}
	if(Nu.on&&((Nu.cz>0&&!Nu.e)||(Nu.e&&plan))){ // Morozov : devant Angel au début, près de la porte à la fin
		bool va=!Nu.e&&Nu.cz>20.6f;float x=Nu.e?PORTE_X:CHEMINS[2][(int)Nu.cz],z=Nu.e?136:Nu.cz;Pose p={0};if(va)course(&p,temps*8,.4f);else{p.ap[0]=p.ap[1]=-.45f;p.ae[0]=p.ae[1]=.9f;p.ar[0]=p.ar[1]=.12f;p.lp[0]=.05f;p.lp[1]=-.05f;p.hx=-.05f;if(Nu.e){p.ap[1]=1.45f;p.ae[1]=.05f;}}
		m=at(x,sol(x,z),z,va?0:atan2f(J1.x-x,J1.z-z),1.0f);dessPerso(&cMoro,&m,&p,.05f*sinf(temps*2),0,false);}
	if(zone==1&&V.etape>=4&&hypotf(COFX-cam.x,COFZ-cam.z)<44){m=at(COFX,sol(COFX,COFZ),COFZ,PI+.3f,1);dess(mCoffre,&m);}
	if(!FAU&&fabsf(PORTE_Z-cam.z)<45){float X=PORTE_X,y=sol(X,PORTE_Z),an=zone?V.porte:Q.angle;m=at(X-2.4f,y,PORTE_Z,-an,1);Mtx_Translate(&m,2.4f,0,0,true);if(hypotf(X-2.4f+1.2f*cosf(an)-cam.x,PORTE_Z+1.2f*sinf(an)-cam.z)>1.9f)dess(mBatt,&m);m=at(X+2.4f,y,PORTE_Z,an+PI,1);Mtx_Translate(&m,2.4f,0,0,true);if(hypotf(X+2.4f-1.2f*cosf(an)-cam.x,PORTE_Z+1.2f*sinf(an)-cam.z)>1.9f)dess(mBatt,&m);
		if(!zone&&Q.gel>.01f){teinte(1.05f,1.05f,1.1f,.10f,.13f,.2f);m=at(32,y,PORTE_Z,0,1);Mtx_Scale(&m,1,Q.gel,.5f+.5f*Q.gel);dess(mGel,&m);teinte(1,1,1,0,0,0);}}
	lumiere(true);C3D_FVUnifSet(GPU_VERTEX_SHADER,uLcol,0,0,0,0);
	for(int i=zone?3:0;i<4;i++)if(i==3||Q.feu[i]){float x=i==3?FEUX_X[zone]:BX[i],z=i==3?FEUX_Z[zone]:BZ[i];m=at(x,sol(x,z)+(i==3?.12f:1.05f),z,temps*2+i,1);Mtx_Scale(&m,1,.9f+.2f*sinf(temps*14+i*2),1);dess(mFlam,&m);}
	if(zone==1)for(int i=0;i<5;i++)if(!(V.ecl>>i&1)){m=at(ECLX[i],sol(ECLX[i],ECLZ[i])+.5f+.08f*sinf(temps*2+i),ECLZ[i],temps+i,1);dess(mEclat,&m);}
	if(Nu.on)for(int i=0;i<6;i++){float x=CHEMINS[2][(int)FNZ[i]]+FNX[i],z=FNZ[i];if(fabsf(z-cam.z)>45)continue;m=at(x,sol(x,z),z,temps*2+i,3.2f);Mtx_Scale(&m,1,.9f+.2f*sinf(temps*12+i*2),1);dess(mFlam,&m);}
	if(FAU)for(int k=0;k<4;k++)if(Fa.feu>>k&1&&fabsf(FUTZ[k]-cam.z)<45){m=at(FUTX[k],sol(FUTX[k],FUTZ[k])+.95f,FUTZ[k],temps*2+k,1.15f);Mtx_Scale(&m,1,.9f+.2f*sinf(temps*14+k*2),1);dess(mFlam,&m);}
	if(!zone&&(!Q.fini||etat==FLASH)&&en[12].e>=E_MORT&&hypotf(MEMX-cam.x,MEMZ-cam.z)>2.4f){m=at(MEMX,sol(MEMX,MEMZ)+.95f+.12f*sinf(temps*1.6f),MEMZ,temps*.7f,1);dess(mMem,&m);}
	for(int i=0;i<24;i++)if(pi_[i].t>0){m=at(pi_[i].x,pi_[i].y,pi_[i].z,temps*4+i,1);dess(mPiece,&m);}
	C3D_FVUnifSet(GPU_VERTEX_SHADER,uLcol,r*f,g*f,b*f,0);lumiere(false);
	// personnages
	for(int i=0;i<NE;i++){Ennemi*e=&en[i];float dc=hypotf(e->x-cam.x,e->z-cam.z);if(e->type>=4||e->e==E_RIEN||dc>46||dc<(e->type==2?2.2f:1.6f)||etat==TITRE||etat==GALERIE)continue;float y=sol(e->x,e->z);m=at(e->x,y,e->z,e->a,e->type==2?1.28f:1);
		if(e->e==E_MORT){float k=clampf(e->t/.45f,0,1);Mtx_RotateX(&m,-k*k*1.5f,true);if(e->t>.9f)Mtx_Translate(&m,0,0,-(e->t-.9f)*.5f,true);}
		if(e->flash>0)teinte(1,1,1,.55f,.42f,.42f);else if(e->e==E_VISE&&!TIREUR(e))teinte(1,1,1,.25f*e->t,0,0);else teinte(1,1,1,0,0,0);
		const Corps*c=e->type==3?&cMoro:e->type==2?&cLourd:e->type==1?&cFus:&cSold;dessPerso(c,&m,&e->p,.05f*sinf(temps*3+i),e->type==2?4:TIREUR(e)?3:2,false);}
	bool cach=J1.inv>0&&J1.act!=A_ESQ&&etat==JEU&&((int)(temps*18)&1);
	if(etat==GALERIE){static const float T[6]={1,.964f,.964f,.933f,1,.882f};const Corps*c[6]={&cAngel,&cElior,&cHotel,&cGhost,&cMoro,&cInc};int q=GA.qui;Pose p=J1.p;int ar=q==0?1:0;if(q==3){ar=6;p.ap[1]=.25f;p.ae[1]=1.05f;p.ar[1]=.18f;}if(q==5&&!GA.vu)teinte(.03f,.02f,.05f,.05f,.03f,.08f);else teinte(1,1,1,.02f,.01f,.02f);m=at(J1.x,sol(J1.x,J1.z),J1.z,J1.a+GA.a,T[q]);dessPerso(c[q],&m,&p,J1.voile,ar,false);}
	else if(!cach&&!Vi.on){if(J1.flash>0)teinte(1,1,1,.5f,.1f,.1f);else if(J1.act==A_CRI&&!J1.qui)teinte(.9f,.7f,1,.22f,.05f,.28f);else teinte(1,1,1,.02f,.01f,.02f);m=at(J1.x,sol(J1.x,J1.z),J1.z,J1.a,TA[J1.qui]);dessPerso(corpsDe(J1.qui),&m,&J1.p,J1.voile,J1.qui==2?(J1.act==A_VISEE||J1.act==A_TIR||J1.act==A_COUP?5:6):J1.qui?0:1,J1.act==A_TIR);}
	for(int k=0;k<2;k++){Comp*c=&Cos[k];if(!c->la||etat==TITRE||etat==GALERIE||hypotf(c->x-cam.x,c->z-cam.z)<(Vi.on?6.f:2.3f))continue;teinte(1,1,1,.02f,.01f,.02f);m=at(c->x,sol(c->x,c->z),c->z,c->a,TA[c->qui]);dessPerso(corpsDe(c->qui),&m,&c->p,c->voile,c->qui==2?(c->act==2?5:6):c->qui?0:1,false);}
	teinte(1,1,1,.12f,.04f,.12f);if(J1.act==A_CRI&&!J1.qui){float k=clampf(J1.t/.25f,0,1);m=at(J1.x,sol(J1.x,J1.z),J1.z,0,1);Mtx_Scale(&m,1,k*(1+.02f*sinf(temps*9)),1);dess(mCrist,&m);}
	teinte(1,1,1,0,0,0);
	// transparences
	etatAlpha(false);lumiere(true);C3D_FVUnifSet(GPU_VERTEX_SHADER,uLcol,0,0,0,0);
	if(((J1.act==A_CRI&&J1.qui)||Cf.t>0)&&etat!=TITRE){float k=Cf.t>0?1:clampf(J1.t/.2f,0,1);etatAlpha(true);teinte(.12f,.75f,.42f,0,0,0);C3D_FVUnifSet(GPU_VERTEX_SHADER,uFog,0,0,0,.42f+.10f*sinf(temps*7));m=at(J1.x,sol(J1.x,J1.z)+1.0f,J1.z,temps*.6f,1.45f*k);dess(mBoucl,&m);teinte(1,1,1,0,0,0);etatAlpha(false);}
	if(J1.act==A_COUP&&J1.t>.07f&&J1.t<.27f){float k=(J1.t-.07f)/.2f;etatAlpha(true);if(J1.qui==2)teinte(1,.85f,.45f,0,0,0);else if(J1.qui)teinte(.2f+.4f*(1-k),1,.55f,0,0,0);else teinte(1,.25f+.3f*(1-k),.45f+.3f*(1-k),0,0,0);C3D_FVUnifSet(GPU_VERTEX_SHADER,uFog,0,0,0,1-k);m=at(J1.x,sol(J1.x,J1.z)+1.15f,J1.z,J1.a,1);if(J1.combo==2){Mtx_Translate(&m,0,.1f,.2f,true);Mtx_RotateZ(&m,PI/2,true);}else Mtx_RotateZ(&m,J1.combo?.35f:-.35f,true);Mtx_Scale(&m,J1.qui?.95f:1.25f,1,J1.qui?.95f:1.2f);dess(mArc,&m);teinte(1,1,1,0,0,0);etatAlpha(false);}
	Mtx_Identity(&m);C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,uMdl,&m);buf(dyn[dynB]);if(nOmb)C3D_DrawArrays(GPU_TRIANGLES,0,nOmb);if(nAlp)C3D_DrawArrays(GPU_TRIANGLES,nOmb,nAlp);etatAlpha(true);if(nAdd)C3D_DrawArrays(GPU_TRIANGLES,nOmb+nAlp,nAdd);
}

// ------------------------------------------------------------------ interface 2D
#define CO(r,g,b,a) C2D_Color32(r,g,b,a)
enum{G_=0,C_=C2D_AlignCenter,D_=C2D_AlignRight};
static void txt(float x,float y,float s,u32 c,int al,float lw,const char*f,...){char b[400];va_list a;va_start(a,f);vsnprintf(b,400,f,a);va_end(a);C2D_Text t;C2D_TextFontParse(&t,police,tbuf,b);C2D_TextOptimize(&t);
	if(lw>0)C2D_DrawText(&t,C2D_WithColor|C2D_WordWrap|al,x,y,.5f,s,s,c,lw);else C2D_DrawText(&t,C2D_WithColor|al,x,y,.5f,s,s,c);}
static void txtO(float x,float y,float s,u32 c,int al,const char*b){txt(x+1,y+1,s,CO(10,2,8,(c>>24)),al,0,"%s",b);txt(x,y,s,c,al,0,"%s",b);}
static void R_(float x,float y,float w,float h,u32 c){C2D_DrawRectSolid(x,y,.5f,w,h,c);}
static void cadre(float x,float y,float w,float h,u32 f,u32 b){R_(x,y,w,h,b);R_(x+1,y+1,w-2,h-2,f);}
static void barre(float x,float y,float w,float h,float k,u32 c,u32 c2){cadre(x,y,w,h,CO(28,12,20,255),CO(110,50,64,255));k=clampf(k,0,1);if(k>0)C2D_DrawRectangle(x+2,y+2,.5f,(w-4)*k,h-4,c2,c2,c,c);}
static void portrait(float x,float y,int q,int h){h+=q==9?20:q==3?16:q==2?12:q?4+4*tenueE:0;C2D_Image i=C2D_SpriteSheetGetImage(shPort,0);Tex3DS_SubTexture s=*i.subtex;float w=(s.right-s.left)/16,hh=(s.bottom-s.top)/2;s.top+=hh*(h/16);s.bottom=s.top+hh;s.height=64;h&=15;s.left+=w*h;s.right=s.left+w;s.width=64;C2D_Image k={i.tex,&s};R_(x-2,y-2,68,68,CO(214,40,58,255));C2D_DrawImageAt(k,x,y,.5f,NULL,1,1);C2D_Flush();}
static bool ecran(float x,float y,float z,float*sx,float*sy){C3D_FVec p=Mtx_MultiplyFVec4(&VP,FVec4_New(x,y,z,1));if(p.w<.3f)return false;*sx=200-p.y/p.w*200;*sy=120-p.x/p.w*120;return true;}
static bool pret;
static void attente(void){ // écran affiché pendant la lecture d'un lieu
	if(!pret)return;C2D_TextBufClear(tbuf);C3D_FrameBegin(C3D_FRAME_SYNCDRAW);C2D_Prepare();C3D_AlphaTest(false,GPU_ALWAYS,0);C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_SRC_ALPHA,GPU_ONE_MINUS_SRC_ALPHA,GPU_SRC_ALPHA,GPU_ONE_MINUS_SRC_ALPHA);
	C3D_RenderTarget*c[3]={tG,tD,tB};for(int i=0;i<3;i++){C2D_TargetClear(c[i],CO(10,3,8,255));C2D_SceneBegin(c[i]);if(i<2){txt(200,104,1.1f,CO(255,236,240,255),C_,0,"Chargement...");R_(150,134,100,2,CO(214,40,58,255));}C2D_Flush();}
	C3D_FrameEnd(0);gspWaitForVBlank();gspWaitForVBlank();}
static void haut2D(void){
	C3D_AlphaTest(false,GPU_ALWAYS,0);C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_SRC_ALPHA,GPU_ONE_MINUS_SRC_ALPHA,GPU_SRC_ALPHA,GPU_ONE_MINUS_SRC_ALPHA);
	if(etat==TITRE){C2D_DrawRectangle(0,0,.5f,400,130,CO(10,3,8,190),CO(10,3,8,190),CO(10,3,8,0),CO(10,3,8,0));C2D_DrawImageAt(C2D_SpriteSheetGetImage(shLogo,0),8,6,.5f,NULL,1,1);
		C2D_DrawRectangle(0,180,.5f,400,60,CO(10,3,8,0),CO(10,3,8,0),CO(10,3,8,230),CO(10,3,8,230));if(fmodf(temps,1.2f)<.85f)txtO(200,200,.9f,CO(255,236,240,255),C_,svOK?"A : continuer    X : nouvelle partie":"Appuie sur A");txtO(396,223,.62f,CO(214,170,184,255),D_,"Démo " VERSION);txtO(4,223,.62f,CO(214,170,184,255),G_,"Un jeu de DidiKaria");
		if(tEtat<1.2f)R_(0,0,400,240,CO(6,2,5,255*(1-tEtat/1.2f)));return;}
	if(etat==GALERIE){static const char*N[6]={"Angel","Elior","Elior","Ghost","Morozov","???"},*H[6]={"1,95 m","1,88 m\nVeste sombre","1,88 m\nTenue d'hôtel","1,82 m","1,95 m\nCommandant","Souvenir perdu"};txtO(12,6,1.5f,CO(255,238,242,255),G_,N[GA.qui]);txtO(12,42,.8f,CO(255,214,150,255),G_,H[GA.qui]);return;}
	if(etat==FIN){R_(0,0,400,240,CO(8,2,6,255));float a=clampf(tEtat/1.5f,0,1);txt(200,46,1.7f,CO(230,60,76,255*a),C_,0,"À suivre...");txt(200,96,.9f,CO(236,222,230,255*a),C_,0,"Niveau %d   Ennemis vaincus : %d",J1.niv,J1.tues);txt(200,118,.78f,CO(236,222,230,255*a),C_,0,"Pièces : %d   Éclats : %d/5   Temps : %d min %02d",J1.pieces,__builtin_popcount(V.ecl&31),(int)tJeu/60,(int)tJeu%60);for(int k=0,y=146;k<2;k++)if(IP[k].n>120){txt(200,y,.8f,CO(140,255,170,255*a),C_,0,"%s : %.0f images/s (minimum %.0f)",k?"Avec relief":"Sans relief",IP[k].n/IP[k].s,IP[k].min);y+=18;}
		txt(200,184,.72f,CO(190,150,164,255*a),C_,0,"Merci d'avoir joué à la démo !");if(tEtat>2.5f)txt(200,204,.8f,CO(255,236,240,255),C_,0,"A : retour au titre");return;}
	for(int i=0;i<12;i++)if(no[i].t>0){float x,y;if(ecran(no[i].x,no[i].y,no[i].z,&x,&y)){char b[12];if(no[i].v<0)strcpy(b,no[i].v==-4?"Surchauffe !":no[i].v==-3?"Sonné !":no[i].v==-2?"Tête !":"!");else snprintf(b,12,"%d",no[i].v);txtO(x,y-8,no[i].v==-1||no[i].v<=-3?1.6f:1,no[i].c,C_,b);}}
	for(int i=0;i<NE;i++){Ennemi*e=&en[i];float x,y;if(e->type<2&&e->e<E_MORT&&e->pv<e->pvm&&ecran(e->x,sol(e->x,e->z)+2.25f,e->z,&x,&y)&&hypotf(e->x-J1.x,e->z-J1.z)<16)barre(x-18,y,36,6,e->pv/e->pvm,CO(170,20,34,255),CO(240,70,80,255));}
	if(en[12].e<E_MORT&&en[12].e!=E_VEILLE){txtO(200,206,.8f,CO(255,226,230,255),C_,USI?"Le Colosse":FAU?"Le Blindé":BAS?"Morozov":FLE?"Le Foreur":zone&&V.etape!=9?"Le Sonneur":"Soldat lourd");barre(80,224,240,9,en[12].pv/en[12].pvm,CO(150,16,30,255),CO(236,60,70,255));}
	if(J1.pv<J1.pvm*.3f&&etat==JEU){u32 c=CO(170,0,16,70+40*sinf(temps*6)),z=CO(170,0,16,0);C2D_DrawRectangle(0,0,.5f,50,240,c,z,c,z);C2D_DrawRectangle(350,0,.5f,50,240,z,c,z,c);}
	if(inter&&!D.on&&etat==JEU){const char*n=inter==60?"A : Entrer":inter==61?"A : Parler":inter==120?"A : Approcher":inter>=110?"A : Verser !":inter==103?"A : Couler":inter>=100?"A : Tourner":inter==90?"A : Fouiller":inter>=80?"A : Baisser":inter>=70?"A : Allumer":inter>=50?"A : Ouvrir":inter==40?"A : Parler":inter==9?"A : Sonner":inter==30?"A : Ouvrir":inter==8?"A : Fouiller":inter==7?"A : Parler":inter>=20?"A : Observer":inter==6?(V.etape?"A : Parler":"A : Frapper"):inter>=10?"A : Sonner":inter==1?"A : Regarder":inter==5?"A : Toucher":"A : Allumer";cadre(136,176,128,24,CO(26,8,16,225),CO(214,40,58,255));txt(200,177,.85f,CO(255,238,242,255),C_,0,"%s",n);}
	if(Vi.on&&etat==JEU){ // la lunette : un disque clair dans le noir
		u32 n=CO(4,2,6,250),o=CO(255,206,110,255);for(int i=0;i<36;i++){float a=i*PI/18,b=(i+1)*PI/18,r=108,q=270,ax=200+r*cosf(a),ay=120+r*sinf(a),bx=200+r*cosf(b),by=120+r*sinf(b),cx=200+q*cosf(a),cy=120+q*sinf(a),dx=200+q*cosf(b),dy=120+q*sinf(b);C2D_DrawTriangle(ax,ay,n,bx,by,n,cx,cy,n,.5f);C2D_DrawTriangle(bx,by,n,dx,dy,n,cx,cy,n,.5f);C2D_DrawLine(ax,ay,o,bx,by,o,2,.5f);}
		u32 l=CO(255,60,60,230);R_(100,120,84,1,l);R_(216,120,84,1,l);R_(200,20,1,84,l);R_(200,136,1,84,l);R_(199,119,3,3,l);txtO(200,214,.75f,CO(255,226,180,255),C_,"Pad : viser   Relâche Y : tirer");}
	if(BAS&&etat==JEU&&!D.on){if(Ba.vu>.02f){barre(150,10,100,10,Ba.vu,CO(220,40,30,255),CO(255,240,170,255));txtO(200,22,.8f,CO(255,240,190,255),C_,"Sors de la lumière !");}if(Ba.al>11){cadre(118,8,164,26,CO(40,8,12,225),CO(214,40,58,255));txt(200,10,.95f,CO(255,200,190,255),C_,0,"Alarme !");}
		if(Ba.fa>0){char b[48];snprintf(b,48,"Elior ne se bat plus... %d s",(int)Ba.fa+1);txtO(200,6,.85f,CO(150,230,190,255),C_,b);}}
	if(FAU&&etat==JEU){if(Fa.froid>.03f){u32 g=CO(196,226,255,150*Fa.froid),t=CO(196,226,255,0);float w=26+50*Fa.froid;C2D_DrawRectangle(0,0,.5f,w,240,g,t,g,t);C2D_DrawRectangle(400-w,0,.5f,w,240,t,g,t,g);C2D_DrawRectangle(0,0,.5f,400,w*.6f,g,g,t,t);}
		if(!D.on&&!Vi.on){if(Fa.froid>.03f){barre(150,10,100,10,Fa.froid,CO(60,120,220,255),CO(190,232,255,255));txtO(144,6,.75f,CO(214,238,255,255),D_,"Froid");}
			if(Fa.raf==1)txtO(200,24,1.05f,CO(214,238,255,255),C_,"Le vent se lève : à l'abri !");else if(Fa.raf==2)txtO(200,24,.95f,Fa.abri?CO(150,255,180,255):CO(255,190,170,255),C_,Fa.abri?"À l'abri":"Abrite-toi : un mur, un feu !");}}
	if(FLE&&etat==JEU&&Fl.craq>.05f&&!D.on)txtO(200,54,1.1f,CO(170,220,255,120+135*Fl.craq),C_,"La glace craque !");
	if(Po.note>0&&etat==JEU){static const char*N[5]={"Fiole rouge : attaques plus fortes","Fiole orange : dégâts réduits","Fiole verte : l'équipe reprend des forces","Fiole vide. Trouve des fleurs de givre.","Fleur de givre : de quoi refaire une fiole"};static const u8 K[5][3]={{255,120,110},{255,190,110},{140,255,170},{220,200,210},{170,226,255}};const u8*k=K[Po.quoi];txtO(200,32,.85f,CO(k[0],k[1],k[2],255*clampf(Po.note*2,0,1)),C_,N[Po.quoi]);}
	if(Fl.msg>0&&etat==JEU&&!D.on&&!Vi.on){cadre(20,6,360,42,CO(26,8,16,215),CO(255,200,80,255));txt(200,8,.8f,CO(255,226,150,255),C_,0,"Ghost est jouable ! Croix G / D : changer\nY : tir rapide.  Y maintenu : viser");}
	if(Cf.msg>0)txtO(200,30,.95f,CO(120,255,180,255*clampf(Cf.msg*2,0,1)),C_,"Elior te protège !");
	if(Nu.on&&etat==JEU)txtO(8,4,.8f,CO(255,214,170,255),G_,"Souvenir");
	if(ETE&&etat==JEU){u32 g=CO(214,236,255,120),t=CO(214,236,255,0);C2D_DrawRectangle(0,0,.5f,34,240,g,t,g,t);C2D_DrawRectangle(366,0,.5f,34,240,t,g,t,g);C2D_DrawRectangle(0,0,.5f,400,22,g,g,t,t);txtO(8,4,.8f,CO(255,250,240,255),G_,"Souvenir");
		if(So.vu>.02f)barre(150,10,100,10,So.vu,CO(220,40,30,255),CO(255,150,60,255));if(So.alerte>0){cadre(88,26,224,24,CO(40,8,12,225),CO(214,40,58,255));txt(200,28,.85f,CO(255,200,190,255),C_,0,"Repéré ! Recommence.");}}
	if(zone&&V.etape==1&&V.phase&&!D.on&&etat==JEU){int n=3+V.ronde;cadre(110,8,180,34,CO(26,8,16,215),CO(214,40,58,255));txt(200,8,.8f,V.phase==1?CO(255,206,130,255):CO(140,255,170,255),C_,0,V.phase==1?"Écoute et regarde...":"À toi de jouer !");for(int i=0;i<n;i++)C2D_DrawCircleSolid(200+(i-(n-1)*.5f)*16,33,.5f,4,(V.phase==1?i<=V.pos:i<V.pos)?CO(255,190,90,255):CO(80,44,54,255));}
	if(etat==FLASH)R_(0,0,400,240,CO(255,240,244,255*clampf(tEtat/1.6f,0,1)));   // sous la boîte de dialogue : sinon le texte est invisible
	if(D.on){bool p=D.qui[0];cadre(6,162,388,72,CO(20,7,14,236),CO(214,40,58,255));float x=p?84:18;if(p){portrait(12,166,!strcmp(D.qui,"Ghost")?9:!strcmp(D.qui,"Morozov")?3:!strcmp(D.qui,"Vera")?2:!strcmp(D.qui,"Elior"),D.hum&3);}
		int n=D.a;if(n>D.n)n=D.n;while(n<D.n&&((u8)D.t[n]&0xC0)==0x80)n++;if(p)txt(x,164,.9f,!strcmp(D.qui,"Ghost")?CO(255,214,96,255):!strcmp(D.qui,"Vera")?CO(255,206,130,255):strcmp(D.qui,"Elior")?CO(240,80,96,255):CO(90,220,150,255),G_,0,"%s",D.qui);txt(x,p?182:172,D.n>(p?56:84)?.70f:.86f,CO(244,234,240,255),G_,392-x-8,"%.*s",n,D.t);
		if(D.a>=D.n&&fmodf(temps,.8f)<.5f)C2D_DrawTriangle(376,222,CO(214,40,58,255),386,222,CO(214,40,58,255),381,229,CO(214,40,58,255),.5f);txt(390,150,.55f,CO(190,150,164,220),D_,0,"texte provisoire");}
	if(Ch.on){static const char*C[2]={"Dire la vérité","Garder le silence"};cadre(90,140,220,78,CO(20,7,14,240),CO(214,40,58,255));for(int i=0;i<2;i++){bool s=i==Ch.sel;R_(98,148+i*33,204,28,s?CO(150,24,44,255):CO(42,16,26,255));txt(200,151+i*33,.9f,s?CO(255,244,246,255):CO(200,176,186,255),C_,0,"%s",C[i]);}}
	if(toast!=0){float k=clampf(fabsf(toast)*2,0,1);txtO(392,6,.75f,CO(255,230,200,255*k),D_,toast>0?"Partie sauvegardée":"Sauvegarde impossible");}
	if(etat==PAUSE){R_(0,0,400,240,CO(8,2,6,170));txt(200,70,1.7f,CO(255,236,240,255),C_,0,"Pause");txt(200,120,.85f,CO(226,206,214,255),C_,0,"START : reprendre\nSELECT : revenir au titre");if(DIT||TAIT)txt(200,176,.8f,DIT?CO(120,255,180,255):CO(255,170,120,255),C_,0,DIT?"Elior te fait confiance : il te protège.":"Elior garde ses distances : Angel frappe plus fort\nquand il est blessé.");}
	if(etat==MORT){R_(0,0,400,240,CO(8,2,6,clampf(tEtat,0,1)*215));txt(200,78,1.9f,CO(214,40,58,255),C_,0,"Game over");if(tEtat>1)txt(200,136,.9f,CO(236,222,230,255),C_,0,"A : réessayer");}
	if(etat==JEU&&tEtat<1)R_(0,0,400,240,CO(6,2,5,255*(1-tEtat)));
}
#ifndef NCARTE
#define NCARTE 7
#endif
static bool perf;static float ips=60;
static void bas2D(void){
	C2D_TargetClear(tB,CO(16,6,12,255));C2D_SceneBegin(tB);
	if(etat==TITRE){static const char*T[][2]={{"Pad circulaire","Bouger"},{"L / R","Tourner la caméra"},{"B","Attaquer (3 coups)"},{"Y","Pistolet / Téléport / Fusil"},{"X","Cristal / Bouclier / Fiole"},{"A","Agir / Esquiver"},{"Croix G / D","Changer de personnage"},{"Croix haut","Tenue / Choix de fiole"},{"SELECT","Voir les personnages"}};
		txt(160,5,1.0f,CO(240,80,96,255),C_,0,"Commandes");for(int i=0;i<9;i++){float y=30+i*18;R_(10,y,300,18,i&1?CO(30,12,20,255):CO(24,9,16,255));txt(18,y,.72f,CO(255,214,150,255),G_,0,"%s",T[i][0]);txt(302,y,.72f,CO(240,230,236,255),D_,0,"%s",T[i][1]);}
		if(!sonOK)txt(160,221,.5f,CO(255,190,90,255),C_,0,"Pas de son : Rosalina, Miscellaneous options, Dump DSP firmware");
		cadre(10,196,svOK?148:300,24,CO(120,20,38,255),CO(214,40,58,255));if(svOK){txt(84,199,.8f,CO(255,240,244,255),C_,0,"Continuer  %d h %02d",(int)sv.t/3600,(int)sv.t/60%60);cadre(162,196,148,24,CO(42,16,26,255),CO(214,40,58,255));txt(236,199,.8f,CO(255,240,244,255),C_,0,"Nouvelle partie");}else txt(160,199,.8f,CO(255,240,244,255),C_,0,"Nouvelle partie");return;}
	if(etat==GALERIE){static const char*D_1[6]={"Deux épées et un pistolet. Il cristallise son corps pour reprendre de l'énergie.","Se téléporte et excelle au corps à corps. Ici, avec sa veste sombre.","Se téléporte et excelle au corps à corps. Il change de tenue quand il veut.","Excellent tireur. Ses potions renforcent les pouvoirs de l'équipe.","Il promettait à Angel de protéger Tikhaïa. Il mentait.","Une silhouette, une voix. Angel a oublié tout le reste."};
		txt(160,10,1.1f,CO(240,80,96,255),C_,0,"Personnages");cadre(10,44,300,84,CO(28,10,18,255),CO(214,40,58,255));txt(22,54,.86f,CO(244,234,240,255),G_,276,"%s",D_1[GA.qui]);
		txt(160,146,.8f,CO(255,214,150,255),C_,0,"Gauche / Droite : changer");txt(160,168,.8f,CO(255,214,150,255),C_,0,"L / R : faire tourner");txt(160,190,.8f,CO(255,214,150,255),C_,0,"B : retour");return;}
	// carte
	C2D_Image im=C2D_SpriteSheetGetImage(shCarte,0);Tex3DS_SubTexture s=*im.subtex;{float w=(s.right-s.left)/NCARTE;s.left+=w*zone;s.right=s.left+w;}float px=127-J1.x*2,py=319-J1.z*2,ox=clampf(px-50,0,28),oy=clampf(py-120,0,320-194),uw=(s.right-s.left)/128,vh=(s.bottom-s.top)/320;Tex3DS_SubTexture k={100,194,s.left+uw*ox,s.top+vh*oy,s.left+uw*(ox+100),s.top+vh*(oy+194)};C2D_Image q={im.tex,&k};
	R_(8,6,104,198,CO(214,40,58,255));C2D_DrawImageAt(q,10,8,.5f,NULL,1,1);
#define PT(X,Z,R,C) do{float a=10+127-(X)*2-ox,b=8+319-(Z)*2-oy;if(a>12&&a<108&&b>10&&b<200)C2D_DrawRectSolid(a-(R),b-(R),.5f,(R)*2,(R)*2,C);}while(0)
	if(ETE){for(int i=0;i<4;i++)if(!(So.m>>i&1))PT(obsX(i),obsZ(i),2.5f,CO(120,220,255,255));if(!(So.m&16))PT(VERA_X,VERA_Z,2.5f,CO(255,206,130,255));for(int i=0;i<NR;i++)PT(en[i].x,en[i].z,2,CO(255,40,50,255));if(So.m==31)PT(PORTE_X,PORTE_Z,2.5f,CO(140,255,170,255));}
	else if(Nu.on){if(!Nu.e)PT(BOUR_X+3,BOUR_Z,3,CO(120,220,255,255));else PT(PORTE_X,PORTE_Z,3,CO(120,220,255,255));}
	else if(FLE){if(Fl.e==1)PT(QUAIX,QUAIZ,2.5f,CO(255,214,96,255));if(Fl.e==2&&Fl.vu>=2)for(int k=0;k<3;k++)if(!(Fl.cib>>k&1))PT(VERX[k],VERZ[k],3,CO(255,70,50,255));for(int i=0;i<8;i++)if(!(Fl.giv>>i&1))PT(GIVX[i],GIVZ[i],1.5f,CO(255,255,255,255));if(Fl.e!=1)PT(PORTE_X,Fl.e>=4?155:PORTE_Z,2.5f,CO(140,255,170,255));}
	else if(USI){if(!Us.e)for(int k=0;k<4;k++)PT(VANX[k],VANZ[k],2,k==3?CO(255,160,60,255):CO(120,220,255,255));if(Us.co){Pt q=canalP(Us.fl);PT(q.x,q.z,2.5f,CO(255,140,40,255));}if(Us.e==1)PT(32,104,2.5f,CO(140,255,170,255));if(Us.e==2)for(int k=0;k<3;k++)PT(CUVX[k],CUVZ[k],3,Us.cu[k]<=0?CO(255,140,40,255):CO(110,70,60,255));if(Us.e==3)PT(BURX,BURZ-1,2.5f,CO(140,255,170,255));}
	else if(FAU){for(int k=0;k<4;k++)PT(FUTX[k],FUTZ[k],2.5f,Fa.feu>>k&1?CO(255,140,40,255):CO(120,220,255,255));if(!Fa.e){for(int k=0;k<3;k++)PT(LEVX[k],LEVZ[k],2,CO(255,226,120,255));for(int k=-3;k<=3;k++)PT(32+k*1.2f+Fa.tr*8.7f,107,1.5f,CO(214,60,60,255));}if(Fa.e==1)PT(32,112,2.5f,CO(140,255,170,255));if(Fa.e==3)PT(CONX,CONZ,2.5f,CO(140,255,170,255));}
	else if(BAS){for(int k=0;k<3;k++)if(!(Ba.pro>>k&1)){PT(PROX[k],PROZ[k],2,CO(255,230,150,255));PT(pjX(k),pjZ(k),4,CO(255,240,190,130));}for(int i=0;i<3;i++)if(!(Ba.cel>>i&1))PT(CELX[i]+CELS[i]*2.6f,CELZ[i],2.5f,CO(120,220,255,255));if(Ba.e==1)PT(PORTE_X,PORTE_Z,2.5f,CO(140,255,170,255));if(Ba.e==3)PT(QGX,QGZ-3,2.5f,CO(140,255,170,255));}
	else if(zone){if(V.etape!=2)PT(VERA_X,VERA_Z,2.5f,CO(255,206,130,255));if(V.etape==1||V.etape==2)PT(BOUR_X,BOUR_Z,3,CO(255,140,40,255));if(V.etape==5)PT(COFX,COFZ,2.5f,CO(255,206,130,255));if(V.etape>=4&&V.etape!=5)PT(PORTE_X,PORTE_Z,2.5f,CO(140,255,170,255));}
	else if(!zone&&!Q.lu)PT(INDICE_X,INDICE_Z,2,CO(255,214,150,255));if(!zone)for(int i=0;i<3;i++)PT(BX[i],BZ[i],2.5f,Q.feu[i]?CO(255,140,40,255):CO(70,60,80,255));for(int i=0;i<NE;i++)if(en[i].e>E_VEILLE&&en[i].e<E_MORT)PT(en[i].x,en[i].z,2,CO(255,40,50,255));
	{float a=10+px-ox,b=8+py-oy,h=J1.a;float dx=-sinf(h),dy=-cosf(h);u32 c=CO(255,255,255,255);C2D_DrawTriangle(a+dx*6,b+dy*6,c,a-dx*4-dy*4,b-dy*4+dx*4,c,a-dx*4+dy*4,b-dy*4-dx*4,c,.5f);}
	portrait(126,10,J1.qui==2?9:J1.qui,J1.act==A_MAL||J1.pv<J1.pvm*.3f?2:J1.act==A_COUP||J1.act==A_TIR?1:0);txt(200,3,.95f,CO(255,238,242,255),G_,0,"%s",NOM[J1.qui]);txt(312,6,.72f,CO(255,214,150,255),D_,0,"Niv. %d",J1.niv);
	barre(200,25,112,13,J1.pv/J1.pvm,CO(150,16,30,255),CO(236,60,70,255));txt(256,24,.6f,CO(255,240,242,255),C_,0,"%d / %d",(int)ceilf(J1.pv),(int)J1.pvm);if(J1.qui<2)barre(200,41,112,10,J1.cri/100,CO(110,40,170,255),CO(196,120,255,255));else{static const u8 K[3][3]={{236,54,60},{255,150,50},{70,220,110}};for(int i=0;i<3;i++){float X=200+i*38;cadre(X,40,36,13,i==Po.sel?CO(90,40,50,255):CO(28,12,20,255),i==Po.sel?CO(255,226,150,255):CO(110,50,64,255));R_(X+4,43,6,7,CO(K[i][0],K[i][1],K[i][2],255));txt(X+23,38,.62f,CO(255,240,242,255),C_,0,"%d",Po.f[i]);}}barre(200,54,112,7,J1.xp/(float)xpMax(),CO(200,140,40,255),CO(255,214,120,255));
	if(J1.qui!=1)for(int i=0;i<MUN[J1.qui];i++)cadre(201+i*9,65,7,11,i<J1.mun?CO(255,206,110,255):CO(36,16,24,255),CO(110,50,64,255));if(J1.mun<=0&&J1.qui!=1)txt(259,63,.6f,CO(255,150,90,255),G_,0,"Recharge");else{C2D_DrawCircleSolid(275,71,.5f,5,CO(255,206,70,255));C2D_DrawCircleSolid(275,71,.5f,3,CO(214,150,40,255));txt(284,61,.78f,CO(255,214,120,255),G_,0,"%d",J1.pieces);if(J1.qui==2)txt(266,62,.62f,CO(170,226,255,255),D_,0,"+%d",Po.fleur);}
	for(int i=Ch.on?4:ETE?3:0;i<4;i++){bool on=(i==0&&J1.act==A_COUP)||(i==1&&(J1.act==A_TIR||J1.act==A_VISEE))||(i==2&&(J1.act==A_CRI||J1.act==A_POT))||(i==3&&J1.act==A_ESQ);cadre(BT[i].x,BT[i].y,BT[i].w,BT[i].h,on?CO(150,24,44,255):CO(42,16,26,255),CO(214,40,58,255));C2D_DrawCircleSolid(BT[i].x+17,BT[i].y+19,.5f,11,CO(214,40,58,255));txt(BT[i].x+17,BT[i].y+9,.95f,CO(255,240,244,255),C_,0,"%s",BT[i].k);static const char*BE[2][4]={{"Poings","Téléporter","Bouclier","Esquive"},{"Crosse","Tirer","Fiole","Esquive"}};txt(BT[i].x+32,BT[i].y+(J1.qui==1&&i==1?13:11),J1.qui==1&&i==1?.5f:J1.qui==1&&i==2?.62f:.7f,CO(244,232,238,255),G_,0,"%s",i==3&&inter?"Agir":J1.qui?BE[J1.qui-1][i]:BT[i].n);}
	static const char*OV[11]={"Une fenêtre est éclairée. Va voir.","Fais taire les cloches de l'église.","Bats le Sonneur.","Retourne voir Vera.","Prends la porte vers le fleuve.","Fouille la caisse de l'armée.","Repousse les soldats !","...","Prends la route du fleuve.","Bats la patrouille !","Prends la route du fleuve."};if(Ch.on){static const char*C[2]={"Dire la vérité","Garder le silence"};for(int i=0;i<2;i++){cadre(124,122+i*40,188,38,i==Ch.sel?CO(150,24,44,255):CO(42,16,26,255),CO(214,40,58,255));txt(218,131+i*40,.8f,CO(255,240,244,255),C_,0,"%s",C[i]);}}
	static char os[64];snprintf(os,64,So.m==31?"Quitte le village par la porte.":"Observe sans être vu : %d / 5",__builtin_popcount(So.m));if(BAS&&!Ba.e)snprintf(os,64,"Libère les habitants : %d / 3",__builtin_popcount(Ba.cel));const char*o=USI?(Us.e==3?"Va voir le bureau, au fond.":Us.e==2?(en[12].e==E_MAL?"Son blindage est ouvert : attaque !":"Attire-le sous une cuve !"):Us.e==1?"Entre dans l'atelier quatre.":J1.z<49?"Passe sous les presses.":Us.co==1?"Le métal coule...":"Mène le métal jusqu'au moule."):FAU?(Fa.e==3?"Fouille le camion.":Fa.e==2?(en[12].e==E_MAL?"Il est sonné : attaque !":"Fais-le foncer dans un obstacle !"):Fa.e==1?"Passe derrière le tramway.":J1.z<80?"Remonte la rue. Allume les barils.":Fa.tr>0?"Le tramway repart...":"Allume les 3 lampes du tramway."):BAS?(Ba.e==3?"Entre dans le bâtiment.":Ba.e==2?(Ba.ph==1?"Évite les tirs. Bats ses soldats !":Ba.ph==2?"Mets-toi à couvert, puis attaque !":"Bats Morozov !"):Ba.e==1?"Passe la grille du commandement.":J1.z<65?"Traverse la cour. Évite la lumière !":os):ETE?os:Nu.on?(Nu.e?"Ouvre la porte nord !":"Va sonner la cloche de l'église !"):FLE?(Fl.e==1?(Fl.vu?"Parle au tireur, vers la péniche.":"Traverse. Évite la glace noire !"):Fl.e==2?(Fl.vu>=2?"Ghost : vise les 3 verrous rouges.":"Traverse jusqu'à l'écluse."):Fl.e==3?(Fl.vu==3?"Bats le Foreur !":"Passe l'écluse."):Fl.e==4?"Prends la route de la base.":"Descends jusqu'au fleuve."):zone?OV[V.etape]:Q.fini?"...":en[12].e>=E_MORT?"Approche-toi du cristal rouge.":Q.angle>0?"Traverse les ruines de Stalingrad.":Q.vuPorte?(Q.lu?"Allume les 3 braseros dans l'ordre.":"Trouve l'ordre : cherche au camp."):"Suis le chemin vers Stalingrad.";
	cadre(8,209,304,26,CO(28,10,18,255),CO(110,50,64,255));txt(160,213,.8f,CO(255,226,200,255),C_,0,"%s",o);
	R_(126,84,186,32,CO(24,9,16,255));if(perf)txt(219,85,.55f,CO(140,255,170,255),C_,0,"%.0f images/s (détail %d)  CPU %.0f  GPU %.0f ms\nSauvegarde %lu ms   Lieu %lu ms",ips,3-lod,C3D_GetProcessingTime(),C3D_GetDrawingTime(),(unsigned long)msSauv,(unsigned long)msLieu);else if(Cos[0].la&&Cos[1].la){cadre(126,82,186,34,CO(24,9,16,255),CO(110,50,64,255));static const u8 K[3][3]={{240,80,96},{90,220,150},{255,214,96}};for(int k=0;k<2;k++){int q=Cos[k].qui;float y=82+k*16;txt(133,y,.66f,CO(K[q][0],K[q][1],K[q][2],255),G_,0,"%s",NOM[q]);if(St[q].ko>0)txt(306,y+1,.58f,CO(255,150,90,255),D_,0,"K.-O. %d s",(int)St[q].ko+1);else barre(182,y+5,122,8,St[q].pv/St[q].pvm,CO(150,16,30,255),CO(236,60,70,255));}}
	else if(Cos[0].la){int q=Cos[0].qui;cadre(126,82,186,34,CO(24,9,16,255),q?CO(60,170,110,255):CO(214,40,58,255));txt(133,82,.72f,CO(244,232,238,255),G_,0,"%s",NOM[q]);if(St[q].ko>0)txt(306,83,.6f,CO(255,150,90,255),D_,0,"K.-O. %d s",(int)St[q].ko+1);else barre(190,87,114,9,St[q].pv/St[q].pvm,CO(150,16,30,255),CO(236,60,70,255));txt(219,99,.55f,CO(206,176,188,255),C_,0,"Croix G / D : changer");}else txt(219,85,.55f,CO(206,176,188,255),C_,0,"L / R : tourner la caméra\nSTART : pause");
}

int main(void){
	osSetSpeedupEnable(true);gfxInitDefault();gfxSet3D(true);majInit();
#ifdef AUTOTEST
	jl=fopen("sdmc:/angel_test.txt","w");
#endif
	C3D_Init(0x100000);C2D_Init(2048);
	tG=C3D_RenderTargetCreate(240,400,GPU_RB_RGBA8,GPU_RB_DEPTH24_STENCIL8);tD=C3D_RenderTargetCreate(240,400,GPU_RB_RGBA8,GPU_RB_DEPTH24_STENCIL8);C3D_RenderTargetSetOutput(tG,GFX_TOP,GFX_LEFT,DTF);C3D_RenderTargetSetOutput(tD,GFX_TOP,GFX_RIGHT,DTF);tB=C2D_CreateScreenTarget(GFX_BOTTOM,GFX_LEFT);
	u32 t;void*sh=lire("scene.shbin",&t,false);dvlb=DVLB_ParseFile(sh,t);shaderProgramInit(&prog);shaderProgramSetVsh(&prog,&dvlb->DVLE[0]);
#define U(v,n) v=shaderInstanceGetUniformLocation(prog.vertexShader,n)
	U(uVp,"vp");U(uMdl,"mdl");U(uLdir,"ldir");U(uAmb,"amb");U(uDif,"dif");U(uLpos,"lpos");U(uLcol,"lcol");U(uTei,"teinte");U(uPlus,"plus");U(uFog,"fogp");
	FILE*f=majOuvrir("modeles.bin");u32 h[2];fread(h,4,2,f);nmods=h[0];mods=malloc(nmods*sizeof(Modele));fread(mods,sizeof(Modele),nmods,f);vbo=linearAlloc(h[1]*sizeof(Som));fread(vbo,sizeof(Som),h[1],f);fclose(f);
	for(int i=0;i<8;i++){char n[32];snprintf(n,32,"zone%d.bin",i);f=majOuvrir(n);if(!f)continue;u32 k=0;fread(&k,4,1,f);fclose(f);if(k>vzMax)vzMax=k;}vz=linearAlloc(vzMax*sizeof(Som));if(!vz)J("memoire zones");chargeZone(0);textes=lire("textes.txt",NULL,false);
	f=majOuvrir("atlas.t3x");Tex3DS_Texture tx=Tex3DS_TextureImportStdio(f,&atlas,NULL,false);fclose(f);Tex3DS_TextureFree(tx);C3D_TexSetFilter(&atlas,GPU_NEAREST,GPU_NEAREST);
	char ch[128];
#define CH_(n) majChemin(n,ch,sizeof ch)
	shLogo=C2D_SpriteSheetLoad(CH_("logo.t3x"));shPort=C2D_SpriteSheetLoad(CH_("portraits.t3x"));shCarte=C2D_SpriteSheetLoad(CH_("carte.t3x"));police=C2D_FontLoad(CH_("pixel.bcfnt"));tbuf=C2D_TextBufNew(4096);
	for(int i=0;i<2;i++)dyn[i]=linearAlloc(DYNMAX*sizeof(Som));
	cAngel=corps("a");cElior=corps("e");cHotel=corps("h");cGhost=corps("g");mFusilG=M("fusil_g");mBoucl=M("bouclier");mCloche=M("cloche");mBourdon=M("bourdon");mMasse=M("masse");mEclat=M("eclat");mCoffre=M("coffre");mTar=M("tariere");mVer=M("verrou");mGiv=M("givre");cVera=corps("v");cMoro=corps("m");cInc=corps("n");cHab=corps("p");mProj=M("projo");mGril=M("grille");mBlin=M("blinde");mTour=M("tourelle");mTram=M("tram");mArmo=M("armoire");mMane=M("manette");mPres=M("presse");mCuve=M("cuve");cCol=corps("k");cSold=corps("s");cFus=corps("f");cLourd=corps("b");mEpee=M("epee");mPisto=M("pistolet");mFusil=M("fusil");mSabre=M("sabre");mMarteau=M("marteau");mCrist=M("cristaux");mMem=M("memoire");mBras[0]=M("brasero0");mBras[1]=M("brasero1");mBras[2]=M("brasero2");mFlam=M("flamme");mBatt=M("battant");mGel=M("gel");mArc=M("arc");mOmbre=M("ombre");mPiece=M("piece");mCiel=M("ciel");mVille=M("ville");
	sonInit();J("charge ok, son %d, lineaire libre %lu Ko",sonOK,(unsigned long)linearSpaceFree()/1024);
	sauvInit();titre();pret=true;u64 av=svcGetSystemTick();tEtat=0;
	while(aptMainLoop()){
		u64 n=svcGetSystemTick();float dt=(n-av)/(float)SYSCLOCK_ARM11;av=n;
#ifdef LENT
		{static float pire;static int nb;if(dt>.4f&&nb++<30)J("image de %.0f ms, zone %d, etape %d",dt*1000,zone,V.etape);pire=fmaxf(pire,dt);}
#endif
ips=lerp(ips,1/fmaxf(dt,.001f),.08f);
#ifndef AUTOTEST
		if(etat==JEU&&!D.on&&tEtat>2){lente=ips<27?lente+dt:fmaxf(0,lente-dt);if(lente>2&&lod<2){lod++;lente=0;}}   // console lente : on voit moins loin, mais c'est fluide
#endif
if(etat==JEU&&(hidKeysDown()&KEY_SELECT))perf=!perf;
		if(etat==JEU&&tJeu>1&&!D.on){int k=osGet3DSliderState()>0;IP[k].s+=dt;IP[k].n++;IP[k].l+=dt;static int c;if(++c>=20){c=0;IP[k].min=fminf(IP[k].min,20/IP[k].l);IP[0].l=IP[1].l=0;}}dt=clampf(dt,.001f,.05f);
		entrees();int pas=1;
#ifdef AUTOTEST
		dt=1/30.f;pas=AUTOTEST;static int im;im++;if(im%40==0)J("im %d etat %d pos %.1f %.1f pv %.0f niv %d cam %.2f",im,etat,J1.x,J1.z,J1.pv,J1.niv,cam.a);if(im<60)pas=1;
#endif
		if((hidKeysHeld()&(KEY_START|KEY_SELECT|KEY_L|KEY_R))==(KEY_START|KEY_SELECT|KEY_L|KEY_R))break;
		for(int z=0;z<pas;z++){
#ifdef AUTOTEST
			robot();
#endif
			temps+=dt;tEtat+=dt;if(svRes){toast=svRes>0?2.5f:-2.5f;J("ecrit %d",svRes);svRes=0;}if(toast>0)toast=fmaxf(0,toast-dt);else if(toast<0)toast=fminf(0,toast+dt);float jdt=dt;if(arret>0){arret-=dt;jdt=dt*.08f;}
			switch(etat){
			case GALERIE:case TITRE:volC[0]=volC[1]=0;volC[2]=.75f;{Entree s=E;E=(Entree){0};majJoueur(dt);J1.inv=0;inter=0;E=s;}if(etat==GALERIE){u32 k=hidKeysDown();GA.a+=E.cam*dt*2.4f;if(k&(KEY_RIGHT)){GA.qui=(GA.qui+1)%6;GA.a=0;son(S_BIP,.6f);}if(k&(KEY_LEFT)){GA.qui=(GA.qui+5)%6;GA.a=0;son(S_BIP,.6f);}if(GA.qui==5&&k&KEY_X&&(hidKeysHeld()&(KEY_L|KEY_R))==(KEY_L|KEY_R)){GA.vu=!GA.vu;son(S_CRISTAL,.8f);}if(k&(KEY_B|KEY_SELECT)&&tEtat>.2f){etat=TITRE;tEtat=1.2f;}}
				else if(hidKeysDown()&KEY_SELECT){etat=GALERIE;tEtat=0;GA.a=0;}
				else if(tEtat>.6f){u32 k=hidKeysDown();touchPosition t;hidTouchRead(&t);bool zone=(k&KEY_TOUCH)&&t.py>=194,go=zone||(k&(KEY_A|KEY_START|KEY_X)),neuf=!svOK||(k&KEY_X)||(zone&&t.px>=160);
#ifdef AUTOTEST
					go=E.ok;neuf=true;
#endif
					if(go){son(S_CRISTAL,.7f);memset(IP,0,sizeof IP);IP[0].min=IP[1].min=99;if(neuf){nouveau();versJeu();
#ifdef DEPART
						J1.niv=6;Q.elior=Q.ouvert=true;V.ecl=1<<(8+(AUTOTEST&1));Cos[0].la=true;for(int k=0;k<3;k++)St[k].pvm+=70;
#if DEPART==4
						Q.ghost=Cos[1].la=true;Cos[1].qui=2;J1.niv=12;for(int k=0;k<3;k++)St[k].pvm+=30;vaUsine();if(0)
#elif DEPART==3
						Q.ghost=Cos[1].la=true;Cos[1].qui=2;J1.niv=10;for(int k=0;k<3;k++)St[k].pvm+=20;vaFaub();if(0)
#elif DEPART==2
						Q.ghost=Cos[1].la=true;Cos[1].qui=2;J1.niv=9;vaBase();if(0)
#else
						vaFleuve();if(0)
#endif

#endif
						dlg("intro",NULL);}else{charge();versJeu();}}}break;
			case JEU:{if(Ch.on){u32 k=hidKeysDown();touchPosition t;hidTouchRead(&t);if(k&(KEY_UP|KEY_DOWN|KEY_LEFT|KEY_RIGHT)){Ch.sel^=1;son(S_BIP,.6f);}bool ok=k&KEY_A;if((k&KEY_TOUCH)&&t.py>=122&&t.py<202){Ch.sel=t.py>=162;ok=true;}
#ifdef AUTOTEST
				ok=E.ok||fmodf(temps,1)<.04f;Ch.sel=AUTOTEST&1;
#endif
				if(ok&&tEtat>.3f)choisit();}
				else if(D.on){float a0=D.a;D.a+=dt*38;if((int)(a0/3)!=(int)(D.a/3)&&D.a<D.n)son(S_BIP,.18f);if(E.ok)dlgSuite();Entree s=E;E=(Entree){0};if(J1.act==A_LIBRE)majJoueur(dt);E=s;E.x=E.z=0;}
				else{tJeu+=dt;majJoueur(jdt);majCo(jdt);for(int i=0;i<NE;i++)majEnnemi(&en[i],jdt);majMonde(jdt);if(E.pause&&etat==JEU){etat=PAUSE;tEtat=0;}}
				bool cb=false;for(int i=0;i<NE;i++)if(en[i].e>E_VEILLE&&en[i].e<E_MORT)cb=true;volC[0]=ETE?0:.8f;volC[1]=cb?.75f:0;volC[2]=ETE?.6f:0;}break;
			case PAUSE:if(hidKeysDown()&KEY_START&&tEtat>.05f){etat=JEU;tEtat=2;}else if(hidKeysDown()&KEY_SELECT){titre();etat=TITRE;tEtat=0;}break;
			case MORT:volC[1]=0;if(tEtat>1&&E.ok){reapp();versJeu();J("reprise pv %.0f en %.0f",J1.pv,J1.z);}break;
			case FLASH:volC[0]=volC[1]=0;volC[2]=.8f;if(tEtat>2){tEtat=2;if(!D.on)dlg(flS,flF);D.a+=dt*38;if(E.ok)dlgSuite();}break;
			case FIN:if(tEtat>2.5f&&E.ok){titre();etat=TITRE;tEtat=0;}break;}
			majPart(jdt);majCam(dt);sonMaj(dt);
		}
		prepDyn();float sl=osGet3DSliderState(),iod=sl*.16f;C2D_TextBufClear(tbuf);
		C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
		for(int o=0;o<(sl>0?2:1);o++){C3D_RenderTarget*c=o?tD:tG;C3D_RenderTargetClear(c,C3D_CLEAR_ALL,ETE?0xB2845CFF:0x3D0C15FF,0);C3D_FrameDrawOn(c);scene3D(o?iod:-iod);C2D_Prepare();C2D_SceneTarget(c);
#ifndef VUE
			haut2D();
#endif
			C2D_Flush();}
		C2D_Prepare();C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_SRC_ALPHA,GPU_ONE_MINUS_SRC_ALPHA,GPU_SRC_ALPHA,GPU_ONE_MINUS_SRC_ALPHA);bas2D();C3D_FrameEnd(0);
	}
	sauvFin();if(sonOK)ndspExit();C2D_Fini();C3D_Fini();if(majPresente)romfsUnmount("maj");romfsExit();gfxExit();return 0;
}
