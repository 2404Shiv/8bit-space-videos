#include "eng.h"
#include "astro.h"
#define FPS 30
#define DUR 29
// ---------- palettes for this episode
static const Ramp OCN={8,{0x040a1e,0x08183e,0x0e2c66,0x16478e,0x2266b0,0x3a8ccc,0x62b2e4,0xa0d8f4}};
static const Ramp LND={6,{0x0c1a12,0x1e3a1c,0x3c5a24,0x6a7a34,0x9a9050,0xc4b47a}};
static const Ramp CLD={6,{0x2c3a5c,0x5a6c90,0x8ea2c2,0xc0cfe4,0xe6eef8,0xffffff}};
static const Ramp SKN={7,{0x3a1424,0x6a2a3a,0x9c4a50,0xc87266,0xe39a84,0xf4c2a8,0xffe8d6}};
static const Ramp EPD={7,{0x40182c,0x74304a,0xa85064,0xd27a84,0xeca2a2,0xfac8c2,0xfff0ea}};
static const Ramp BLD={7,{0x1a0410,0x3e0818,0x6e1020,0xa01c26,0xd03630,0xf2604a,0xffa080}};
static const Ramp WAL={7,{0x2a0a1a,0x521428,0x7e2236,0xa83a46,0xcc5c5a,0xe8887a,0xf8b8a2}};
static const Ramp YEL={7,{0x3a2010,0x704018,0xa86a20,0xd69a30,0xf0c650,0xfde48a,0xfff8d0}};
static const Ramp PLT={7,{0x200c3a,0x3e1a66,0x643294,0x8c52bc,0xb47cdc,0xd8aef0,0xf6e2ff}};
static const Ramp GRM={7,{0x06200e,0x0c4018,0x16682a,0x2c943e,0x56be4c,0x96e06a,0xd8fca8}};
static const Ramp MAC={8,{0x0e1430,0x1c2a56,0x2e4680,0x4668a6,0x6a92c6,0x98bcde,0xc8e0f2,0xf0faff}};
static const Ramp CRU={7,{0x120608,0x2a0e10,0x441616,0x62221a,0x84341e,0xa64e28,0xc87040}};
static const Ramp CLG={7,{0x4a2a2c,0x7a4a44,0xa87462,0xd0a084,0xeac8a8,0xf8e6cc,0xfffaf0}};
static const Ramp BLD2={6,{0x2a0618,0x5c0e22,0x8c1a2a,0xc0302e,0xe85a40,0xff9a70}};
static const Ramp FIB={6,{0x5a3a10,0x9a6a1a,0xd09a30,0xf2c858,0xfde89a,0xfffbe0}};
static const Ramp BLU={7,{0x0a1240,0x15286e,0x2448a4,0x3a74d2,0x62a4ee,0x9ed0fa,0xe4f6ff}};
static const Ramp IVO={7,{0x2c2a4a,0x54547e,0x8284ac,0xaeb2d0,0xd4d8ea,0xeff2fa,0xffffff}};
static const Ramp GRN={7,{0x062414,0x0d4a24,0x187a36,0x34ac48,0x74d85c,0xbcf58a,0xf4ffd6}};
static const Ramp NUC={8,{0x120a2c,0x241250,0x3f1f7a,0x6234a4,0x8a55c8,0xb383e2,0xd8b6f4,0xf6e8ff}};
// ---------- helpers
static uint32_t mixc(uint32_t a,uint32_t b,float t){t=clampf(t,0,1);int r=0;for(int s=0;s<24;s+=8)r|=(int)mixf((a>>s)&255,(b>>s)&255,t)<<s;return r;}
static inline uint32_t getp(int x,int y){return (fb[y][x][0]<<16)|(fb[y][x][1]<<8)|fb[y][x][2];}
static inline void tint(int x,int y,uint32_t c,float a){if(x<0||y<0||x>=W||y>=H||a<=0)return;put(x,y,mixc(getp(x,y),c,a));}
static void glow(float cx,float cy,float r,uint32_t c,float a){for(int y=cy-r;y<=cy+r;y++)for(int x=cx-r;x<=cx+r;x++){float d=hypotf(x-cx,y-cy)/r;if(d<1){float g=(1-d)*(1-d)*a;g=floorf(g*6+(bay[y&3][x&3]+.5f)/16)/6;tint(x,y,c,g);}}}
static void zoomfb(float cx,float cy,float k){static uint8_t s[H][W][3];memcpy(s,fb,sizeof fb);for(int y=0;y<H;y++)for(int x=0;x<W;x++){int X=clampf(cx+(x-135)/k,0,W-1),Y=clampf(cy+(y-235)/k,0,H-1);memcpy(fb[y][x],s[Y][X],3);}}
static void wipe(float k,uint32_t c){if(k<=0)return;for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(bay[y&3][x&3]<k*16)put(x,y,c);}
static void cap(const char*a,const char*b,uint32_t c,float t,float s,float e){if(t<s||t>=e)return;float k=(t-s)*1.6f;int o=t-s<.10f?3:0;typed(374+o,a,2,0xffffff,k);typed(395+o,b,2,c,k-strlen(a)/32.f);}
static void panel(int x0,int y0,int x1,int y1){for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++)if((x>x0&&x<x1-1)||(y>y0&&y<y1-1))tint(x,y,0x05060f,.72f);}
static void hud(const char*st,float ts,int f,const char*l,float v,const Ramp*R,const char*extra,uint32_t ec){int y1=l?72:52;if(extra)y1=l?84:62;panel(8,34,l?130:60+(int)strlen(st)*6,y1);stamp(st,ts,f);if(l)bar(14,52,104,l,v,R);if(extra)text(14,l?73:52,extra,1,ec);}
static void label(int lx,int ly,const char*s,float x,float y,float t){if(t<=0)return;callout(lx,ly,s,x,y,t);}
typedef struct{float f1,f2,cx,cy;int id;}Vor;
static Vor vor(float x,float y,float sx,float sy,int s){Vor v={1e9f,1e9f,0,0,0};float X=x/sx,Y=y/sy;int i=floorf(X),j=floorf(Y);for(int b=-1;b<2;b++)for(int a=-1;a<2;a++){float px_=i+a+.5f+.72f*(hf(i+a,j+b,s)-.5f),py_=j+b+.5f+.72f*(hf(i+a,j+b,s+1)-.5f);float d=hypotf((X-px_)*sx,(Y-py_)*sy);if(d<v.f1){v.f2=v.f1;v.f1=d;v.cx=px_*sx;v.cy=py_*sy;v.id=hs(i+a,j+b,s)&0xffff;}else if(d<v.f2)v.f2=d;}return v;}
// red blood cell: tumbling biconcave disc
static void rbc(float cx,float cy,float r,float ang,float lit){float c=cosf(ang),s=sinf(ang);float sq=.42f+.58f*fabsf(cosf(ang*1.7f+1));
 for(int y=cy-r-2;y<=cy+r+2;y++)for(int x=cx-r-2;x<=cx+r+2;x++){float dx=x-cx,dy=y-cy,u=dx*c+dy*s,v=(-dx*s+dy*c)/sq;float d=hypotf(u,v)/r;if(d>1.12f)continue;if(d>1){put(x,y,0x1a0410);continue;}
  float val=.42f+.38f*ss(.25f,.8f,d)-(d>.9f?.18f:0)+.18f*clampf(-(dx+dy)/(r*1.4f),-1,1)+lit;put(x,y,rampc(&BLD,val,x,y));}}
static void platelet(float cx,float cy,float r,int id,float act){int n=5;for(int k=0;k<n&&act>0;k++){float a=hf(id,k,40)*6.28f,L=(r+2+4*hf(id,k,41))*act;for(float q=r*.6f;q<L;q+=.5f)put(cx+cosf(a)*q,cy+sinf(a)*q,0xb47cdc);}
 for(int y=cy-r-1;y<=cy+r+1;y++)for(int x=cx-r-1;x<=cx+r+1;x++){float dx=x-cx,dy=(y-cy)*1.3f,d=hypotf(dx,dy)/r;if(d>1.15f)continue;if(d>1){put(x,y,0x200c3a);continue;}put(x,y,rampc(&PLT,.5f+.3f*(1-d)-.2f*dy/r-.1f*dx/r+(hf(x,y,id)>.85f?-.15f:0),x,y));}}
static void germ(float cx,float cy,float a,float sc,int id,float t){if(sc<=.05f)return;float L=7*sc,r=3.2f*sc,c=cosf(a),s=sinf(a);
 for(int k=0;k<12;k++){float q=k/11.f;float X=cx-c*(L+r+q*7*sc)+ -s*2*sinf(q*9-t*14),Y=cy-s*(L+r+q*7*sc)+c*2*sinf(q*9-t*14);put(X,Y,0x56be4c);}
 for(int y=cy-L-r-1;y<=cy+L+r+1;y++)for(int x=cx-L-r-1;x<=cx+L+r+1;x++){float dx=x-cx,dy=y-cy,u=dx*c+dy*s,v=-dx*s+dy*c;float k=clampf(u,-L,L),d=hypotf(u-k,v)/r;if(d>1.2f)continue;if(d>1){put(x,y,0x06200e);continue;}put(x,y,rampc(&GRM,.55f+.3f*(-v/r)*.6f+.15f*(1-d)+(fabsf(u)<1.2f&&fabsf(v)<1.3f?-.25f:0),x,y));}}
// ---------- space shot: Earth below
static const float EX=40,EY=860,ER=560;
static void spacebg(float t,int f){
#pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){float u=(x-EX)/ER,v=(y-EY)/ER,r2=u*u+v*v;
  if(r2<1){float z=sqrtf(1-r2),Ln=atan2f(u,z)+t*.006f,Lt=asinf(v);float li=clampf(.15f+1.2f*(-u*.25f-v*.75f+z*.2f),0,1.1f);
   float land=fbm(Ln*6+2,Lt*9,41),cl=fbm(Ln*9+t*.01f,Lt*20,47)*.7f+.3f*fbm(Ln*30,Lt*60,49);uint32_t c;
   if(cl>.56f)c=rampc(&CLD,clampf((.25f+1.4f*(cl-.56f)+.1f)*li*1.2f,0,1),x,y);else if(land>.6f)c=rampc(&LND,clampf((.35f+.9f*(land-.6f))*li*1.3f,0,1),x,y);else c=rampc(&OCN,clampf((.42f+.3f*(fbm(Ln*20,Lt*30,43)-.5f))*li*1.25f,0,1),x,y);
   float d=(1-sqrtf(r2))*ER;if(d<3)c=mixc(c,0x9ed0fa,.5f);put(x,y,c);}
  else{float d=(sqrtf(r2)-1)*ER;if(d<10){float g=1-d/10;if(g*g>(bay[y&3][x&3]+.5f)/16){put(x,y,g>.6f?0x74cdf6:g>.3f?0x3a78d8:0x15193f);continue;}}
   float n=fbm(x*.012f,y*.012f+t*.01f,5),m=fbm(x*.04f,y*.04f,9);put(x,y,rampc(&SPACE,clampf((n*.6f+m*.4f-.45f)*.9f,0,1),x,y));
   int qx=x/7,qy=y/7;if(hf(qx,qy,77)<.22f&&x==qx*7+hs(qx,qy,1)%7&&y==qy*7+hs(qx,qy,2)%7){float b=hf(qx,qy,3);int tw_=b>.85f&&((f/6+hs(qx,qy,4))%8)<2;put(x,y,tw_?0x6a62a8:b>.85f?0xffffff:b>.6f?0xa4e6fb:b>.35f?0x6a62a8:0x3d3870);}}}}
static void handpos(Astro A,float*X,float*Y){float c=cosf(A.rot),s=sinf(A.rot),k=A.s,f=A.fl,t=A.t;int sd=1,q=1;float a=sd*(2.05f+.45f*f*sinf(t*6.7f+q*2.1f)),e=a+sd*(.35f+.7f*f*sinf(t*8.1f+q*1.3f));float x0=sd*13,y0=-10,x1=x0+sinf(a)*15,y1=y0+cosf(a)*15,x2=x1+sinf(e)*13,y2=y1+cosf(e)*13;float u=x2+sinf(e)*4,v=y2+cosf(e)*4;*X=A.x+(u*c-v*s)*k;*Y=A.y+(u*s+v*c)*k;}
static void scene1(float t,int f){Astro A={122,206+3*sinf(t*1.1f),1.5f,-.12f+.02f*t,.25f,0,t*.5f};if(t>.9f){float k=1-expf(-(t-.9f)*4);A.rot+=.06f*k*expf(-(t-.9f)*1.5f);}
 spacebg(t,f);astro(A);blit(0,0,f);float hx,hy;handpos(A,&hx,&hy);
 // the grit
 if(t>.5f&&t<.92f){float q=ss(.5f,.9f,t);float sx=300,sy=-10,X=mixf(sx,hx,q),Y=mixf(sy,hy,q);for(int i=0;i<40;i++){float b=i/40.f;float x=X+(sx-hx)*b*.25f,y=Y+(sy-hy)*b*.25f;tint(x,y,b<.2f?0xffffff:0xa4e6fb,1-b);}for(int a=-1;a<2;a++)for(int b=-1;b<2;b++)put(X+a,Y+b,0xffffff);}
 if(t>.9f){float q=t-.9f;if(q<.35f)glow(hx,hy,22*(1-q*2),0xfff3b0,1.2f*(1-q/.35f));
  for(int i=0;i<40;i++){float a=-2.2f+hf(i,1,5)*2.6f,sp=20+80*hf(i,2,5),l=.4f+.8f*hf(i,3,5);if(q<l){float e=1-expf(-q*3);uint32_t c=q/l<.3f?0xffffff:q/l<.6f?0xfdbb4a:0xc53a2c;if(i%3==0)c=q/l<.5f?0xeff2fa:0x8284ac;put(hx+cosf(a)*sp*e,hy+sinf(a)*sp*e,c);}}
  for(int y=-2;y<=2;y++)for(int x=-2;x<=2;x++)if(x*x+y*y<6)put(hx+x,hy+y,x*x+y*y<2?0x1a0610:0x5a1435);}
 if(t>1.3f&&t<2.6f)brackets(hx,hy,(int)mixf(70,18,ss(1.3f,1.7f,t)),(f/5)&1?0xffffff:0xff5a4a);
 if(t>1.5f&&t<2.6f)label(168,hy+30,"YOUR HAND",hx+3,hy+4,t-1.5f);
 float z=ss(2.6f,4.3f,t);if(z>0)zoomfb(mixf(135,hx,ss(0,.5f,z)),mixf(235,hy,ss(0,.5f,z)),powf(14,z));
 wipe(ss(4.1f,4.4f,t),0x05060f);}
// ---------- cross-section: glove layers, skin, vessel
static const float HX=138;
static float chw(float Y){if(Y<40)return 0;if(Y<112)return 4.5f+1.5f*noi(Y*.4f,1,3);if(Y<118)return 6;return fmaxf(3.5f,14-(Y-118)*.075f);}
static uint32_t sect(float x,float Y,int px,int py,float t,float lv){
 float hw=chw(Y),dx=fabsf(x-HX+1.5f*(noi(Y*.15f,2,4)-.5f));int inch=Y>=40&&Y<266&&dx<hw;
 if(inch){if(Y>lv){float X=x,YY=Y+t*14;Vor o=vor(X,YY,9,7,61);float d=o.f1/4.5f;return rampc(&BLD,d<1?.62f-.3f*d*d:.22f+.08f*noi(x*.2f,Y*.2f,3),px,py);}
  return (Y<112)?0x05060f:rampc(&BLD,.08f,px,py);}
 if(Y<40)return rampc(&SPACE,.15f+.1f*noi(x*.05f,Y*.05f,2),px,py);
 if(Y<110){int k=(Y-40)/14;float e=fmodf(Y-40,14);if(e<1)return 0x0d0c1c;
  if(dx<hw+3&&hf((int)x,(int)Y/2,k+9)>.55f){const Ramp*R=k==1?&YEL:k==2?&BLU:&IVO;return rampc(R,.6f,px,py);}
  float w=sinf(x*1.1f+(k&1)*1.5f)*sinf(Y*1.1f);
  switch(k){case 0:return rampc(&IVO,.72f+.12f*w,px,py);case 1:return rampc(&YEL,.5f+.15f*w+.1f*sinf((x+Y)*.8f),px,py);case 2:return rampc(&BLU,.42f+.25f*(e<4)+.05f*w,px,py);case 3:return rampc(&IVO,.36f+.12f*w,px,py);default:return rampc(&IVO,.58f+.08f*w,px,py);}}
 if(Y<118)return rampc(&SPACE,.08f,px,py);
 if(Y<150){if(Y<121)return rampc(&EPD,.82f-.1f*((int)x&1),px,py);Vor o=vor(x,Y,11,7,71);if(o.f2-o.f1<1.6f)return rampc(&EPD,.18f,px,py);float d=hypotf(x-o.cx,Y-o.cy);if(d<2.2f)return rampc(&NUC,.45f,px,py);return rampc(&EPD,.62f-.2f*(Y-121)/30+.08f*(hf(o.id,1,1)-.5f)-.03f*(Y-o.cy),px,py);}
 float vy=250+4*sinf(x*.03f),vd=fabsf(Y-vy);
 if(vd<18){if(vd>13)return rampc(&WAL,.55f+.18f*sinf(Y*1.4f)-(vd>17?.3f:0),px,py);float X=x-t*40;Vor o=vor(X,Y,15,10,81);float d=hypotf((X-o.cx)/6,(Y-o.cy)/4);if(d<1)return rampc(&BLD,.66f-.4f*(1-d)*(1-d)-.2f*d*(Y-o.cy)/4,px,py);return rampc(&BLD,.15f+.08f*noi(X*.1f,Y*.1f,5),px,py);}
 if(Y<330){float a=fbm(x*.02f,Y*.03f,91)*3;float s=fabsf(sinf(Y*.32f+a*1.5f+x*.02f));float v=.3f+.38f*s*s+.1f*(noi(x*.3f,Y*.3f,92)-.5f);Vor o=vor(x,Y,60,40,93);if(hypotf((x-o.cx)/9,(Y-o.cy)/3)<1)return rampc(&NUC,.5f,px,py);return rampc(&SKN,v,px,py);}
 {Vor o=vor(x,Y,40,32,95);float e=o.f2-o.f1;if(e<2.5f)return rampc(&YEL,.15f,px,py);return rampc(&YEL,.5f+.3f*ss(20,0,o.f1)-.006f*(Y-o.cy)*2,px,py);}}
static void scene2(float t,int f){float u=t-4.4f;float cam=mixf(-60,85,ss(.2f,3.4f,u));float lv=mixf(266,124,ss(1.4f,3.6f,u));
#pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++)put(x,y,sect(x,y+cam,x,y,t,lv));
 // blood drops rising up the channel
 for(int i=0;i<10;i++){float s=fmodf(u*1.3f+hf(i,1,3),1.f);float Y=mixf(262,lv-4,s)-cam;if(u<1.2f||Y<0)continue;float X=HX+(hf(i,2,3)-.5f)*8;rbc(X,Y,3,i+u*3,.05f);}
 float hp=1-.45f*ss(.3f,3.6f,u);hud("SECONDS",u,f,"HAND HP",hp,hp<.7f?&ORNG:&GRN,0,0);
 if(u>.2f&&u<1.6f)label(176,112,"5 GLOVE LAYERS",HX+6,70-cam,u-.2f);
 if(u>1.5f&&u<2.7f)label(190,118,"SKIN",HX+18,135-cam,u-1.5f);
 if(u>2.6f&&u<3.6f)label(150,250-cam+50,"BLOOD VESSEL",200,250-cam+8,u-2.6f);
 float z=ss(3.4f,3.8f,u);if(z>0)zoomfb(mixf(135,HX,z),mixf(235,236-cam,z),powf(5,z));
 wipe(1-ss(0,.25f,u),0x05060f);}
// ---------- vessel break: platelets and the net
#define GX0 100
#define GX1 170
static void scene3(float t,int f){float u=t-8.2f;float plug=ss(.3f,2.1f,u);
#pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){uint32_t c;float tw=176+3*sinf(x*.05f),bw=344+3*sinf(x*.04f+1);float jag=5*(noi(x*.3f,y*.1f,7)-.5f);int gap=x>GX0+jag&&x<GX1+jag&&y<tw+15&&y>tw-2;
  if(y<tw||gap){float cw=40+(tw-y)*.35f;if(fabsf(x-135)<cw||gap)c=rampc(&BLD2,.1f+.08f*noi(x*.08f,y*.08f+t*.2f,8),x,y);else{float a=fbm(x*.02f,y*.03f,91)*3;float s=fabsf(sinf(y*.3f+a*1.5f+x*.03f));c=rampc(&SKN,.28f+.38f*s*s,x,y);if(fabsf(fabsf(x-135)-cw)<1.2f)c=rampc(&SKN,.12f,x,y);}}
  else if(y<tw+14){float e=y-tw;c=rampc(&WAL,.62f+.14f*sinf(e*1.3f+x*.05f)-(e<1.5f?.35f:0)+(e>11?.2f:0),x,y);}
  else if(y<bw){float X=x-t*20;c=rampc(&BLD2,.14f+.07f*fbm(X*.04f,y*.04f,12),x,y);}
  else if(y<bw+14){float e=y-bw;c=rampc(&WAL,.6f+.14f*sinf(e*1.3f+x*.05f)-(e>12.5f?.35f:0)+(e<3?.2f:0),x,y);}
  else{float a=fbm(x*.02f,y*.03f,93)*3;float s=fabsf(sinf(y*.3f+a*1.5f+x*.03f));c=rampc(&SKN,.26f+.36f*s*s,x,y);}
  put(x,y,c);}
 // flowing red cells
 for(int i=0;i<26;i++){float sp=50+30*hf(i,1,21);float X=fmodf(hf(i,2,21)*330+t*sp,330)-30,Y=205+120*hf(i,3,21);rbc(X,Y,8,t*(1+hf(i,4,21))+i,0);}
 // escaping cells (stop once plugged)
 for(int i=0;i<16;i++){float ts=i*.16f;if(ts>1.1f)break;float q=u-ts;if(q<0||q>1.6f)continue;float X=GX0+10+50*hf(i,1,22)+12*q*(hf(i,2,22)-.5f),Y=200-40*q-20*q*q;if(Y<92)continue;rbc(X,Y,7.5f,q*3+i,.05f);}
 // trapped cells inside the clot
 for(int i=0;i<6;i++){float a=ss(1.9f+i*.12f,2.4f+i*.12f,u);if(a<=0)continue;float X=GX0+12+i*9.5f,Y=mixf(215,168+10*hf(i,1,23),a);rbc(X,Y,7,1+i*1.3f+(1-a)*4,-.05f);}
 // platelets
 for(int k=0;k<44;k++){int j=k/2,sd=k&1;float tx=sd?GX1-4-j*3.2f:GX0+4+j*3.2f,ty=170+18*hf(k,1,24)-10*(j>12)*hf(k,2,24);float ta=.3f+j*.08f;float p=clampf((u-(ta-.8f))/.8f,0,1);if(u<ta-.8f)continue;float sy=210+90*hf(k,3,24);float X=mixf(-12,tx,p),Y=mixf(sy,ty,p*p);platelet(X+(p>=1?.6f*sinf(t*5+k):0),Y,3.6f,k,ss(ta,ta+.3f,u));}
 // fibrin net
 if(u>1.9f)for(int i=0;i<36;i++){float g=clampf((u-1.9f-i*.035f)/.5f,0,1);if(g<=0)continue;float x0=GX0-6+82*hf(i,1,25),y0=146+48*hf(i,2,25),x1=GX0-6+82*hf(i,3,25),y1=146+48*hf(i,4,25);if(hypotf(x1-x0,y1-y0)<30){x1=x0+40*(hf(i,5,25)>.5f?1:-1);}
  float ex=mixf(x0,x1,g),ey=mixf(y0,y1,g);int n=hypotf(ex-x0,ey-y0)+1;for(int s=0;s<=n;s++){float q=s/(float)n;float X=mixf(x0,ex,q),Y=mixf(y0,ey,q)+1.5f*sinf(q*7+i);put(X,Y+1,0x5a3a10);put(X,Y,rampc(&FIB,.8f,(int)X,(int)Y));}}
 if(u>3.7f&&u<5.1f)brackets(135,172,(int)mixf(70,46,ss(3.7f,4.0f,u)),0x74d85c);float clot=ss(.3f,3.6f,u);hud(u<2?"SECONDS":"MINUTES",u<2?u:u-2,f,"CLOT",clot,&GRN,0,0);
 if(u>.9f&&u<2.2f)label(14,108,"THE STICKY ONES",GX0+8,176,u-.9f);
 if(u>2.3f&&u<3.7f)label(186,112,"THE NET",GX1-14,160,u-2.3f);
 wipe(1-ss(0,.25f,u),0x05060f);wipe(ss(5.05f,5.3f,u),0x05060f);}
// ---------- wound bed: scab, germs, the boss, builders, new skin
static float bowl(float x,float y,float gw){float k=fabsf(x-135)/gw;if(k>=1)return -1;return 150+190*sqrtf(1-k*k);}
typedef struct{float scab,dry,fill,skin,lift,thick;int phase;}WB;
static uint32_t wound(int x,int y,float t,WB w){float gw=64;float sdx=w.lift*40,sdy=-w.lift*w.lift*140;float X=x-sdx,Y=y-sdy;
 // scab
 if(w.scab>0){float k=fabsf(X-135)/(gw+6);if(k<1&&Y<140&&Y>118-14*sqrtf(1-k*k)*w.scab-(1-w.scab)*-20){if(w.lift<=0||hf(x/2,y/2,5)>w.lift*1.4f-.2f){Vor o=vor(X,Y,14,9,111);float e=o.f2-o.f1;float v=.5f+.25f*(hf(o.id,1,2)-.5f)-.02f*(Y-o.cy);if(e<1.5f*w.dry)v=.1f;return w.dry<1?mixc(rampc(&BLD2,v+.1f,x,y),rampc(&CRU,v,x,y),w.dry):rampc(&CRU,v,x,y);}}}
 if(y<118)return rampc(&SPACE,.06f+.05f*noi(x*.04f,y*.04f,3),x,y);
 float bd=bowl(x,y,gw);int inbed=bd>0&&y<bd&&y>=136;
 float sk=gw*(1-w.skin);int edge=fabsf(x-135)>=gw;int newsk=!edge&&fabsf(x-135)>=sk&&y>=mixf(136,118,w.thick)&&y<150;
 if((edge&&y<150)||newsk){if(edge&&y<121)return rampc(&EPD,.82f-.1f*(x&1),x,y);Vor o=vor(x,y,11,7,71);if(o.f2-o.f1<1.6f)return rampc(&EPD,.18f,x,y);if(hypotf(x-o.cx,y-o.cy)<2.2f)return rampc(&NUC,.45f,x,y);return rampc(&EPD,(newsk?.72f:.6f)-.15f*(y-121)/30+.08f*(hf(o.id,1,1)-.5f),x,y);}
 if(inbed){float fl=mixf(bd,136,w.fill);if(y>fl){float a=fbm(x*.03f,y*.05f,121)*4;float s=fabsf(sinf(y*.45f+a+x*.04f));float v=.32f+.42f*powf(s,3)+.08f*(noi(x*.3f,y*.3f,122)-.5f);if(y<fl+3)v+=.15f;return rampc(&CLG,v,x,y);}
  float v=.18f+.14f*fbm(x*.05f,y*.05f+t*.08f,123)+(noi(x*.25f,y*.25f,124)>.75f?.12f:0);return rampc(&BLD2,v,x,y);}
 if(y<150)return rampc(&BLD2,.12f,x,y);
 {float a=fbm(x*.02f,y*.03f,91)*3;float s=fabsf(sinf(y*.3f+a*1.5f+x*.02f));float v=.28f+.36f*s*s;if(bd>0&&fabsf(y-bd)<1.5f)v=.12f;Vor o=vor(x,y,60,40,93);if(hypotf((x-o.cx)/9,(y-o.cy)/3)<1)return rampc(&NUC,.5f,x,y);return rampc(&SKN,v,x,y);}}
static void woundbg(float t,WB w){
#pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++)put(x,y,wound(x,y,t,w));}
static void bigcell(float cx,float cy,float R,float t,float px_,float py_,float reach,int seed){float pa=atan2f(py_-cy,px_-cx);
 for(int y=cy-R*1.8f;y<=cy+R*1.8f;y++)for(int x=cx-R*1.8f;x<=cx+R*1.8f;x++){float dx=x-cx,dy=y-cy,r=hypotf(dx,dy),a=atan2f(dy,dx);float da=remainderf(a-pa,2*PI);
  float Rr=R*(1+.22f*(noi(cosf(a)*2.2f+t*.8f+seed,sinf(a)*2.2f+seed,131)-.5f)*2+.12f*(noi(cosf(a)*5+t,sinf(a)*5,132)-.5f))+R*.6f*reach*expf(-da*da*6);
  if(r<Rr){float d=r/Rr;float v=.5f+.2f*(1-d)-.22f*dy/Rr-.1f*dx/Rr-(d>.93f?.4f:0)+(d>.8f&&d<=.93f?.14f:0)+.14f*(fbm(dx*.1f,dy*.1f,133+seed)-.5f);uint32_t c=rampc(&MAC,v,x,y);
   float nx=dx+R*.25f,ny=dy+R*.18f,nd=hypotf(nx/(R*.42f),ny/(R*.3f));if(nd<1&&hypotf(nx-R*.2f,ny+R*.22f)>R*.2f)c=rampc(&NUC,nd>.82f?.7f:.38f+.2f*noi(x*.25f,y*.25f,4),x,y);
   if(hf((x-(int)cx)/3+60,(y-(int)cy)/3+60,134+seed)>.94f&&d<.8f)c=rampc(&GRN,.6f,x,y);put(x,y,c);}
  else if(r<Rr+1.5f)put(x,y,0x0a0718);}}
static const float GP[7][2]={{92,206},{170,190},{122,260},{184,252},{110,168},{150,300},{160,226}};
static void scene4(float t,int f){float u=t-13.5f;WB w={ss(0,.8f,u),ss(.2f,1.6f,u),0,0,0,0,0};woundbg(t,w);
 float te[7];for(int k=0;k<7;k++)te[k]=2.3f+k*.36f;
 // germs sneak in
 int left=0;float mxp=330,myp=330;
 // macrophage path
 float mx,my;{float px0=320,py0=330;if(u<te[0]){float q=ss(1.6f,te[0],u);mx=mixf(px0,GP[0][0]+16,q);my=mixf(py0,GP[0][1]+10,q);}else{int k=0;while(k<6&&u>te[k+1])k++;if(u>te[6]){float q=ss(te[6],te[6]+.6f,u);mx=mixf(GP[6][0]+16,135,q);my=mixf(GP[6][1]+10,244,q);}else{float q=ss(te[k],te[k+1],u);mx=mixf(GP[k][0]+16,GP[k+1][0]+16,q);my=mixf(GP[k][1]+10,GP[k+1][1]+10,q);}}}
 (void)mxp;(void)myp;
 for(int k=0;k<7;k++){float app=ss(1.4f+k*.08f,2.0f+k*.08f,u);if(app<=0)continue;float gx=mixf(78+k*18,GP[k][0],app),gy=mixf(126,GP[k][1],app);float eat=ss(te[k]-.15f,te[k]+.2f,u);if(eat>=1)continue;left++;gx=mixf(gx,mx,eat);gy=mixf(gy,my,eat);germ(gx+1.5f*sinf(t*3+k),gy,k*1.1f+.4f*sinf(t*2+k),1-eat*.7f,k,t);}
 if(u>1.6f){int nk=0;while(nk<6&&u>te[nk])nk++;float px_=GP[nk][0],py_=GP[nk][1];float reach=u<te[6]?.6f+.4f*sinf(u*8):0;bigcell(mx,my,30,t,px_,py_,reach,0);
  // eaten germs inside
  for(int k=0;k<7;k++){float eat=ss(te[k]-.15f,te[k]+.2f,u);if(eat<1)continue;float dg=ss(te[k]+.2f,te[k]+1.4f,u);germ(mx-6+(k%3)*6,my+6-(k/3)*5,k,.5f*(1-dg),k+20,t);}}
 // growth factor signals
 if(u>3.9f){float q=u-3.9f;for(int i=0;i<40;i++){float a=hf(i,1,7)*6.28f,s=fmodf(q*28+hf(i,2,7)*70,70);float X=mx+cosf(a)*(26+s),Y=my+sinf(a)*(26+s)*.8f;uint32_t c=s<35?0xffea8c:0xdea02a;for(int a2=0;a2<2;a2++)for(int b2=0;b2<2;b2++)put(X+a2,Y+b2,c);put(X-1,Y,0x5a3a10);}}
 char g[16];sprintf(g,"GERMS %d",u<1.4f?0:left);hud("DAYS",u,f,0,0,0,g,left?0x96e06a:0xbcf58a);
 if(u>.5f&&u<1.9f)label(180,98,"SCAB",160,120,u-.5f);
 if(u>2.0f&&u<3.6f)label(170,102,"THE BOSS",mx+10,my-26,u-2.0f);
 wipe(1-ss(0,.25f,u),0x05060f);}
static void scene5(float t,int f){float u=t-19;WB w={1,1,ss(.4f,3.8f,u),ss(1.9f,4.0f,u),ss(4.3f,5.4f,u),ss(3.9f,4.6f,u),1};woundbg(t,w);
 // capillaries
 for(int i=0;i<5;i++){float g=ss(.8f+i*.25f,3.2f+i*.25f,u);if(g<=0)continue;float x=90+i*22,y=bowl(x,0,64)-4;float a=-PI/2+.3f*(hf(i,1,9)-.5f);int L=g*150;for(int k=0;k<L;k++){a+=(hf(i,k/6,10)-.5f)*.5f;x+=cosf(a);y+=sinf(a);if(y<142)break;put(x,y,0x8c1a2a);put(x+1,y,0xe85a40);if(k%40==39){float b=a+(hf(i,k,11)>.5f?.9f:-.9f);float xx=x,yy=y;for(int j=0;j<20&&yy>142;j++){xx+=cosf(b);yy+=sinf(b);put(xx,yy,0xc0302e);}}}}
 // builder cells laying collagen at the fill line
 for(int i=0;i<5;i++){float a=ss(0,.9f,u);float bx=80+i*27+8*sinf(t*1.3f+i*2),by;float fl=mixf(bowl(bx,0,64),136,w.fill);by=mixf(bowl(bx,0,64)+30,fl-3,a);if(u>3.9f)by=mixf(by,fl+40,ss(3.9f,4.6f,u));if(u>4.3f)continue;
  float ang=.3f*sinf(t+i);for(int y=by-6;y<=by+6;y++)for(int x=bx-16;x<=bx+16;x++){float dx=x-bx,dy=y-by,uu=dx*cosf(ang)+dy*sinf(ang),vv=-dx*sinf(ang)+dy*cosf(ang);float d=powf(fabsf(uu)/15,1.4f)+powf(fabsf(vv)/(4.5f*(1-powf(fabsf(uu)/16,2))+.01f),2);if(d<1){put(x,y,rampc(&YEL,.55f+.25f*(-vv/4)-(d>.75f?.3f:0)+(fabsf(uu)<3&&fabsf(vv)<2?-.3f:0),x,y));}}
  if(u<3.9f)for(int k=0;k<10;k++){float X=bx+16+k*2.2f,Y=by+2*sinf(k*.9f+t*4);put(X,Y,0xfffaf0);}}
 hud("WEEKS",u,f,"REPAIR",ss(.3f,4.2f,u),&GRN,0,0);
 if(u>.8f&&u<2.0f)label(16,100,"THE BUILDERS",96,mixf(bowl(96,0,64),136,w.fill)-6,u-.8f);
 if(u>2.2f&&u<3.7f){float sk=64*(1-w.skin);label(176,100,"NEW SKIN",135+sk+6,143,u-2.2f);}
 wipe(ss(5.25f,5.5f,u),0x05060f);}
// ---------- back out: the repaired hand
static void scene6(float t,int f){float u=t-24.5f;Astro A={122,206+3*sinf(t*1.1f),1.5f,-.12f,.25f,0,t*.5f};spacebg(t,f);astro(A);blit(0,0,f);float hx,hy;handpos(A,&hx,&hy);
 if(u>1.0f){brackets(hx,hy,(int)mixf(60,18,ss(1,1.4f,u)),0x74d85c);}
 float z=1-ss(0,1.1f,u);if(z>0)zoomfb(mixf(135,hx,ss(0,.5f,z)),mixf(235,hy,ss(0,.5f,z)),powf(12,z));
 float st=.8f*ss(.6f,1.9f,u);panel(8,34,148,72);stamp("MONTHS",u,f);bar(14,52,104,"SCAR STRENGTH",st,&GRN);{int x=14+104;for(int y=61;y<69;y++)put(x+1,y,(y&1)?0xff7a5a:0x05060f);}
 if(u>2.0f){char b[8];sprintf(b,"%d",80);text(122,62,b,1,0xbcf58a);}
 if(u>1.6f&&u<4.5f)label(168,hy+30,"HEALED",hx+3,hy+4,u-1.6f);
 wipe(1-ss(0,.25f,u),0x05060f);}
int main(int c,char**v){int a=c>1?atoi(v[1]):0,b=c>2?atoi(v[2]):DUR*FPS,st=c>3?atoi(v[3]):1;for(int f=a;f<b;f+=st){float t=f/(float)FPS+.0005f;
 if(t<4.4f)scene1(t,f);else if(t<8.2f)scene2(t,f);else if(t<13.5f)scene3(t,f);else if(t<19)scene4(t,f);else if(t<24.5f)scene5(t,f);else scene6(t,f);
 if(t<2.1f){ctext(44,"SPACE GRIT JUST",2,0xffffff);ctext(65,"SHOT YOUR HAND",2,0xff7a5a);}
 cap("IT WAS DOING 10 KM","EVERY SECOND",0xa4e6fb,t,.8f,2.45f);
 cap("YOUR GLOVE HAS FIVE","LAYERS. IT WENT IN.",0xffdd74,t,2.5f,4.35f);
 cap("NOW THERE'S A HOLE","IN YOUR SKIN",0xffb48a,t,4.45f,6.25f);
 cap("AND YOUR BLOOD IS","LEAKING OUT",0xff7a5a,t,6.3f,8.15f);
 cap("SO PLATELETS RUSH IN","AND CLUMP TOGETHER",0xd8aef0,t,8.25f,9.95f);
 cap("A PROTEIN NET TIES","THE WHOLE LOT DOWN",0xfde89a,t,10.0f,11.85f);
 cap("PLUGGED IN A FEW","MINUTES. NICE.",0xbcf58a,t,11.9f,13.45f);
 cap("IT DRIES INTO A SCAB","TO KEEP GERMS OUT",0xc87040,t,13.55f,15.35f);
 cap("ANY THAT SNEAK IN?","THIS GUY EATS THEM",0x98bcde,t,15.4f,17.15f);
 cap("HE ALSO BOSSES THE","WHOLE REPAIR JOB",0xffea8c,t,17.2f,18.95f);
 cap("BUILDER CELLS SPIN","COLLAGEN SCAFFOLD",0xfde48a,t,19.05f,20.85f);
 cap("NEW SKIN CRAWLS","OVER THE TOP",0xfac8c2,t,20.9f,22.65f);
 cap("ABOUT 3 WEEKS AND","THE HOLE IS FILLED",0xbcf58a,t,22.7f,24.45f);
 cap("3 MONTHS IN IT'S 80","PERCENT AS STRONG",0xbcf58a,t,24.55f,26.45f);
 cap("IT NEVER HITS 100.","CHECK YOUR SCARS.",0xffdd74,t,26.5f,29.0f);
 fwrite(fb,1,sizeof fb,stdout);}}
