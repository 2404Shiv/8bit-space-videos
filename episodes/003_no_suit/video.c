#include "eng.h"
#include "astro.h"
#undef PX
#undef PY
#undef LB
#define FPS 30
#define DUR 29
// ---------- palettes for this episode
static const Ramp SKN={7,{0x2e1420,0x5c2a30,0x8e4a42,0xbc7256,0xdc9a72,0xf2c49a,0xffe8cc}};
static const Ramp TEE={7,{0x0a1e26,0x10384a,0x18586a,0x22808a,0x3aa8a4,0x70d0bc,0xb8f0dc}};
static const Ramp TEE2={7,{0x2a0c24,0x521638,0x84244a,0xb8385a,0xe2566a,0xf88a8a,0xffc4b4}};
static const Ramp JEAN={6,{0x0c0e26,0x181e48,0x253470,0x344e98,0x4e70bc,0x7c9ad8}};
static const Ramp HAIR={4,{0x0a0608,0x1e1214,0x36221e,0x523428}};
static const Ramp HULL={8,{0x0e1020,0x1e2236,0x343a52,0x4e566e,0x6c768c,0x8e98aa,0xb6becc,0xe2e8f0}};
static const Ramp LUNG={7,{0x3a0a26,0x6e1a3e,0xa4325a,0xd25a78,0xf08ca0,0xffbcc6,0xffe8ec}};
static const Ramp EPD={7,{0x3e1228,0x6c2440,0x9c3e58,0xc8647a,0xe6929c,0xf8c0c0,0xfff0ea}};
static const Ramp DRM={7,{0x2c0c1a,0x521a2a,0x7c2e3a,0xa8484a,0xcc6c5e,0xe89a80,0xfac8aa}};
static const Ramp FAT={7,{0x3a2410,0x6c4a1c,0xa07828,0xcca23e,0xeac85e,0xfae48e,0xfffac8}};
static const Ramp VAP={7,{0x061226,0x0c2442,0x143e62,0x1e5e84,0x3484a6,0x64b2cc,0xb4e6f0}};
static const Ramp RBCR={7,{0x2a040c,0x560a16,0x8c1420,0xc0222a,0xe8443a,0xfc7a5a,0xffb894}};
static const Ramp RBCD={7,{0x14061a,0x2a0c2c,0x461440,0x642050,0x84305e,0xa44a70,0xc47088}};
static const Ramp PLS={6,{0x1a0608,0x2e0c0e,0x461612,0x5e2218,0x7a3220,0x96482c}};
static const Ramp WALL={7,{0x2a0a18,0x4e1628,0x76263a,0xa03e4e,0xc65e66,0xe48a86,0xf8b8aa}};
static const Ramp SKY={8,{0x1a3a7a,0x2250a0,0x2c68c0,0x3a84d8,0x52a0e6,0x76bcf0,0xa4d8f8,0xd6f0ff}};
static const Ramp GRS={7,{0x0a2410,0x14401a,0x205e22,0x34802a,0x52a234,0x82c44a,0xbce47a}};
static const Ramp AMB={8,{0x0c0804,0x241808,0x44300e,0x6a4c16,0x92701e,0xbc9832,0xe2c058,0xfff0b0}};
static const Ramp CLD={5,{0x8ea2c2,0xb8c8e0,0xd8e4f2,0xeef4fb,0xffffff}};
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
static void hud(const char*st,float ts,int f,const char*l,float v,const Ramp*R,const char*ex,uint32_t ec){int y1=l?72:52;if(ex)y1+=12;panel(8,34,l?130:60+(int)strlen(st)*6,y1);stamp(st,ts,f);if(l)bar(14,52,104,l,v,R);if(ex)text(14,l?73:52,ex,1,ec);}
static void label(int lx,int ly,const char*s,float x,float y,float t){if(t<=0)return;callout(lx,ly,s,x,y,t);}
typedef struct{float f1,f2,cx,cy;int id;}Vor;
static Vor vor(float x,float y,float sx,float sy,int s){Vor v={1e9f,1e9f,0,0,0};float X=x/sx,Y=y/sy;int i=floorf(X),j=floorf(Y);for(int b=-1;b<2;b++)for(int a=-1;a<2;a++){float px_=i+a+.5f+.72f*(hf(i+a,j+b,s)-.5f),py_=j+b+.5f+.72f*(hf(i+a,j+b,s+1)-.5f);float d=hypotf((X-px_)*sx,(Y-py_)*sy);if(d<v.f1){v.f2=v.f1;v.f1=d;v.cx=px_*sx;v.cy=py_*sy;v.id=hs(i+a,j+b,s)&0xffff;}else if(d<v.f2)v.f2=d;}return v;}
static void disc(float cx,float cy,float r,const Ramp*R,float bias,uint32_t edge){for(int y=floorf(cy-r-1);y<=cy+r+1;y++)for(int x=floorf(cx-r-1);x<=cx+r+1;x++){float dx=(x-cx)/r,dy=(y-cy)/r,d=dx*dx+dy*dy;if(d>1.3f)continue;if(d>1){if(edge)put(x,y,edge);continue;}float nz=sqrtf(1-d);put(x,y,rampc(R,.3f+.5f*clampf(-.5f*dx-.6f*dy+.6f*nz,0,1)+bias,x,y));}}
static void arrow(float x,float y,float dx,float dy,float L,uint32_t c){if(L<2)return;float l=hypotf(dx,dy);dx/=l;dy/=l;for(int o=1;o>=0;o--){uint32_t k=o?0x05060f:c;for(float s=0;s<L;s+=.5f){put(x+dx*s+o,y+dy*s+o,k);put(x+dx*s-dy+o,y+dy*s+dx+o,k);}
 float hx=x+dx*L,hy=y+dy*L;for(float q=0;q<5;q+=.5f)for(float w=-q*.8f;w<=q*.8f;w+=.5f)put(hx-dx*q-dy*w+o,hy-dy*q+dx*w+o,k);}}
// ---------- a person (no suit), drawn into the astro buffer
typedef struct{float x,y,s,rot,puff,eye,sw,t,fl,wave,mouth;}Hm;
static float FAX,FAY,TOX,TOY,HDX,HDY; // forearm, torso, head (screen)
static void human(Hm h,const Ramp*shirt){memset(am,0,sizeof am);float c=cosf(h.rot),s=sinf(h.rot),k=h.s,g=1+.30f*h.sw,t=h.t,fl=h.fl;
#define PX(u,v) (h.x+((u)*c-(v)*s)*k)
#define PY(u,v) (h.y+((u)*s+(v)*c)*k)
#define LB(a,b,d,e,r0,r1,R,bi,sm) limb(PX(a,b),PY(a,b),PX(d,e),PY(d,e),(r0)*k*g,(r1)*k*g,R,bi,sm)
 for(int pass=0;pass<2;pass++){int sd=pass?1:-1;float bi=pass?0:-.16f;
  // leg
  float l=.16f+fl*.30f*sinf(t*1.7f+pass*2.2f),kb=fl*(.5f+.3f*sinf(t*2.3f+pass));float hx=sd*3.8f,hy=8,kx=hx+sd*sinf(l)*10,ky=hy+cosf(l)*10,fx=kx+sd*sinf(l-kb)*10,fy=ky+cosf(l-kb)*10;
  LB(hx,hy,kx,ky,4.3f,3.8f,&JEAN,bi,0);LB(kx,ky,fx,fy,3.8f,3.2f,&JEAN,bi,0);LB(fx,fy+1,fx+sd*3.5f,fy+2,2.6f,2.4f,&DARK,bi+.1f,0);
  if(!pass)LB(0,-12,0,6,7.6f,7.1f,shirt,0,0);
 }
 LB(0,-12,0,6,7.6f,7.1f,shirt,0,0);LB(-4.6f,6.5f,4.6f,6.5f,2.6f,2.6f,&DARK,.15f,0);LB(0,-17,0,-13.5f,2.8f,2.8f,&SKN,-.05f,0);
 for(int pass=0;pass<2;pass++){int sd=pass?1:-1;float bi=pass?0:-.16f;float a=.55f+fl*.45f*sinf(t*1.9f+pass*1.7f),b=.45f+fl*.4f*sinf(t*2.6f+pass*2.5f);if(pass&&h.wave>0){a=mixf(a,2.55f,h.wave);b=mixf(b,.35f+.35f*sinf(t*9),h.wave);}
  float sx=sd*7.8f,sy=-10.5f,ex=sx+sd*sinf(a)*9,ey=sy+cosf(a)*9,hx=ex+sd*sinf(a+b)*8.5f,hy=ey+cosf(a+b)*8.5f;
  LB(sx,sy,sx,sy,3.6f,3.6f,shirt,bi,0);LB(sx,sy,ex,ey,3.2f,2.9f,&SKN,bi,0);LB(ex,ey,hx,hy,2.9f,2.5f,&SKN,bi,0);LB(hx,hy,hx+sd*sinf(a+b)*1.5f,hy+cosf(a+b)*1.5f,2.7f,2.4f,&SKN,bi+.05f,0);
  if(pass){FAX=PX((ex+hx)/2,(ey+hy)/2);FAY=PY((ex+hx)/2,(ey+hy)/2);}}
 LB(0,-30,0,-30,9.2f,9.2f,&HAIR,0,0);LB(0,-26.5f,0,-26.5f,8.4f,8.4f,&SKN,.02f,0);LB(-8.3f,-26,-8.3f,-26,1.8f,1.8f,&SKN,-.1f,0);LB(8.3f,-26,8.3f,-26,1.8f,1.8f,&SKN,-.1f,0);
 if(h.puff>0){LB(-5.4f,-21.8f,-5.4f,-21.8f,2.7f*h.puff,2.7f*h.puff,&TEE2,.25f,0);LB(5.4f,-21.8f,5.4f,-21.8f,2.7f*h.puff,2.7f*h.puff,&TEE2,.25f,0);}
 TOX=PX(0,-3);TOY=PY(0,-3);HDX=PX(0,-26);HDY=PY(0,-26);}
static void face(Hm h){float c=cosf(h.rot),s=sinf(h.rot),k=h.s*(1+.3f*h.sw);
 for(int e=-1;e<=1;e+=2){float ex=PX(e*3.3f,-27.5f),ey=PY(e*3.3f,-27.5f);if(h.eye>.5f){for(int a=0;a<2;a++)for(int b=0;b<3;b++)put(ex+a-1,ey+b-1,0x120a10);put(ex,ey-1,0xffffff);}else for(int a=-2;a<=2;a++)put(ex+a,ey+1,0x3a1a1a);
  put(PX(e*3.3f,-31.5f)-1,PY(e*3.3f,-31.5f),0x1e1214);put(PX(e*3.3f,-31.5f)+1,PY(e*3.3f,-31.5f),0x1e1214);}
 float mx=PX(0,-21.5f),my=PY(0,-21.5f);
 if(h.mouth>.5f){for(int a=-3;a<=3;a++)for(int b=-3;b<=3;b++){float d=hypotf(a,b);if(d<3.4f)put(mx+a,my+b,d<2.2f?0x2a0610:0x8e4a42);}}
 else if(h.puff>.4f){for(int a=-2;a<=2;a++)put(mx+a,my,0x5c2a30);}
 else{for(int a=-3;a<=3;a++)put(mx+a,my+(abs(a)<2?1:0),0x5c2a30);}}
// ---------- station hull + space (scenes 1,2)
static const float HCX=58,HCY=168,HCR=34;
static void hullbg(float t,int f){
#pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){float edge=102+6*sinf(y*.013f+1)+.0f;uint32_t c;
  if(x<edge){float d=hypotf(x-HCX,(y-HCY));if(d<HCR){float g=1-d/HCR;c=rampc(&AMB,.18f+.55f*g*g+.1f*noi(x*.2f,y*.2f,4),x,y);if(d>HCR-4)c=rampc(&HULL,d>HCR-1.5f?.15f:.62f,x,y);}
   else if(d<HCR+7){float a=atan2f(y-HCY,x-HCX);int st=((int)((a+PI)*6))&1;c=st?0xfdbb4a:0x1e2236;if(d>HCR+5.5f)c=0x0e1020;}
   else{int gx=(int)(x+2000)%34,gy=(int)(y+2000)%40;float v=.38f+.18f*(edge-x)/edge*-1+.22f*(1-(float)x/edge)*0+.08f*(noi(x*.07f,y*.07f,7)-.5f)+.30f*clampf((x-20)/90.f,0,1)*.4f;
    if(gx<1||gy<1)v=.12f;else if(gx<2||gy<2)v+=.18f;if((gx==4||gx==30)&&(gy==4||gy==36))v=.85f;if(x>edge-5)v=.2f+.5f*((edge-x)/5);c=rampc(&HULL,v,x,y);}
   put(x,y,c);continue;}
  float n=fbm(x*.012f,y*.012f+t*.01f,5),m=fbm(x*.04f,y*.04f,9);c=rampc(&SPACE,clampf((n*.6f+m*.4f-.45f)*.9f,0,1),x,y);
  int qx=x/7,qy=y/7;if(hf(qx,qy,77)<.22f&&x==qx*7+hs(qx,qy,1)%7&&y==qy*7+hs(qx,qy,2)%7){float b=hf(qx,qy,3);c=b>.85f?0xffffff:b>.6f?0xa4e6fb:b>.35f?0x6a62a8:0x3d3870;}
  put(x,y,c);}
 // moon
 disc(222,92,15,&IVO,-.05f,0x05060f);for(int i=0;i<5;i++){float a=hf(i,1,7)*6.28f,r=9*hf(i,2,7);float X=222+cosf(a)*r,Y=92+sinf(a)*r;put(X,Y,0x8284ac);put(X+1,Y,0x8284ac);}
 // open hatch door
 for(int y=HCY-36;y<=HCY+36;y++)for(int x=100;x<=124;x++){float u=(x-112)/9.f,v=(y-HCY)/36.f;if(u*u+v*v<1){put(x,y,rampc(&HULL,.45f+.3f*-u+.06f*sinf(y*.6f),x,y));}else if(u*u+v*v<1.25f)put(x,y,0x0e1020);}}
static void scene1(float o,int f){hullbg(o,f);float out=ss(0,.55f,o);
 Hm h={mixf(72,148,out)+4*sinf(o*.6f),mixf(180,214,out)+3*sinf(o*1.1f),2.35f,-.5f*(1-out)+.08f*sinf(o*.7f),0,1,0,o,.6f,0,0};
 if(o>.8f&&o<3.45f)h.puff=ss(.8f,1.1f,o);if(o>3.45f){h.mouth=o<4.15f;h.fl=.4f;}
 human(h,&TEE);blit(0,0,f);face(h);
 // air bursting out of the hatch
 if(o<1.8f)for(int i=0;i<70;i++){float a=-.9f+1.8f*hf(i,1,3),sp=40+150*hf(i,2,3),q=o-.06f*hf(i,3,3);if(q<0)continue;float e=1-expf(-q*2.2f);float X=HCX+cosf(a)*sp*e,Y=HCY+sinf(a)*sp*e;if(q>1.2f+.5f*hf(i,4,3))continue;put(X,Y,q<.3f?0xffffff:0xa4e6fb);if(i%3==0)put(X+1,Y,0x74cdf6);}
 if(o>.95f&&o<2.3f){float b=ss(.95f,1.1f,o);int bx=HDX+34,by=HDY-36;for(int y=-12;y<=12;y++)for(int x=-11;x<=11;x++){float e=x*x/121.f+y*y/144.f;if(e<b)put(bx+x,by+y,e>.8f*b?0x05060f:0xff5a4a);}for(int i=0;i<5*b;i++)put(bx-8-i,by+10+i,0xff5a4a);if(b>.8f)text(bx-4,by-7,"!",2,0xffffff);}
 // x-ray chest
 float xr=ss(2.25f,2.5f,o)*(1-ss(4.0f,4.2f,o));
 if(xr>0){float c=cosf(h.rot),s=sinf(h.rot),k=h.s;float inf=1+.42f*ss(2.4f,3.35f,o)*(1-ss(3.5f,3.95f,o));
  for(int y=TOY-60;y<TOY+60;y++)for(int x=TOX-60;x<TOX+60;x++){float dx=(x-TOX)/k,dy=(y-TOY)/k,u=dx*c+dy*s,v=-dx*s+dy*c;if(fabsf(u)>11.5f||v<-10||v>8.5f)continue;if(bay[y&3][x&3]>=xr*16)continue;
   uint32_t col=rampc(&VAP,.18f+.05f*noi(x*.2f,y*.2f,3),x,y);if(fabsf(u)>10.8f||v<-9.4f||v>7.9f)col=0x9ed0fa;
   for(int q=-1;q<=1;q+=2){float lx=(u-q*4.6f)/(4.0f*inf),ly=(v+1.2f)/(7.2f*inf*.85f+1.2f);float d=lx*lx+ly*ly;if(d<1){float L=.35f+.4f*(1-d)-.15f*ly+.1f*noi(x*.4f,y*.4f,5);col=rampc(&LUNG,L,x,y);
     if(o>2.95f&&o<3.6f){float cr=fabsf(sinf(u*2.1f+q)+.5f*sinf(v*3.3f))<.07f+.05f*ss(2.95f,3.3f,o);if(cr&&d<.85f)col=0xffffff;}}}
   for(int r=0;r<5;r++){float rv=-8+r*3.3f+.035f*u*u;if(fabsf(v-rv)<.45f&&fabsf(u)>1.4f)col=mixc(col,0xeff2fa,.75f);}
   if(fabsf(u)<1.1f&&v<6)col=0xd4d8ea;put(x,y,col);}
  float lh=1-.42f*ss(2.6f,3.4f,o);hud("SECONDS",o-2.25f,f,"LUNG HP",lh,lh<.75f?&ORNG:&GRN,0,0);if(o<3.4f)label(170,128,"YOUR LUNGS",TOX+10,TOY-8,o-2.5f);}
 if(o>3.45f&&o<4.6f){float q=o-3.45f;float c=cosf(h.rot),s=sinf(h.rot);float mx=h.x+(0*c+21.5f*s)*h.s,my=h.y+(-21.5f*c)*h.s;for(int i=0;i<90;i++){float a=(hf(i,1,9)-.5f)*1.3f,sp=(25+95*hf(i,2,9))*(1-expf(-q*2.2f));float X=mx+4+cosf(a)*sp,Y=my+sinf(a)*sp-8*q;if(q*1.1f>hf(i,3,9)+.35f)continue;uint32_t cc=i%4?0xeafcff:0xa4e6fb;put(X,Y,cc);put(X+1,Y,cc);put(X,Y+1,0x74cdf6);}}}
static void scene2(float o,int f){float u=o-4.2f;hullbg(o,f);
 Hm h={148+4*sinf(o*.6f),214+3*sinf(o*1.1f),2.35f,.08f*sinf(o*.7f),0,1,0,o,.4f,0,0};human(h,&TEE);
 // skin holds: outline
 float ol=ss(.3f,.8f,u);if(ol>0)for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++)if(am[y][x]&&!(am[y-1][x]&&am[y+1][x]&&am[y][x-1]&&am[y][x+1]))ab[y][x]=mixc(ab[y][x],0xbcf58a,ol*(.65f+.2f*sinf(o*5)));
 blit(0,0,f);face(h);
 if(u>.4f&&u<1.05f)label(176,118,"YOUR SKIN",FAX+4,FAY,u-.4f);
 if(u<1.05f)hud("SECONDS",u+2,f,"SKIN",.95f,&GRN,"STILL IN ONE PIECE",0xbcf58a);
 float z=ss(1.05f,1.75f,u);if(z>0)zoomfb(mixf(135,FAX,ss(0,.5f,z)),mixf(235,FAY,ss(0,.5f,z)),powf(13,z));wipe(ss(1.6f,1.8f,u),0x05060f);}
// ---------- tissue cross-section: air leaves, water boils, tissue swells
#define NB 10
static float BX[NB],BY[NB],BR[NB];
static void tissue(float o,int f,float airp,float heat,float gb,float sw,float lid,int ph){
 static int in=0;if(!in){in=1;for(int i=0;i<NB;i++){BX[i]=18+i*25+8*(hf(i,1,5)-.5f);BY[i]=190+130*hf(i,2,5);BR[i]=11+11*hf(i,3,5);}}
 float SX[NB],SY[NB],SR_[NB];
#define SURF(x) (150+3*sinf((x)*.05f)-sw*(34+12*sinf((x)*.03f+1)))
#define Y2S(x,y0) (SURF(x)+((y0)-150)*(360-SURF(x))/210)
 for(int i=0;i<NB;i++){SX[i]=BX[i];SY[i]=Y2S(BX[i],BY[i]);SR_[i]=BR[i]*clampf(gb*1.5f-.05f*i,0,1)*(1+.4f*sw);}
#pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){float sf=SURF(x);uint32_t c;
  if(y<sf){float n=fbm(x*.02f,y*.02f,3);c=rampc(&SPACE,clampf(.15f+.25f*(n-.4f),0,1),x,y);int qx=x/9,qy=y/9;if(hf(qx,qy,7)<.15f&&x==qx*9+hs(qx,qy,1)%9&&y==qy*9+hs(qx,qy,2)%9)c=0x6a62a8;put(x,y,c);continue;}
  float y0=y<360?150+(y-sf)*210/(360-sf):y;
  if(y0<154)c=rampc(&EPD,.82f-.12f*((int)x&1),x,y);
  else if(y0<200){Vor v=vor(x,y0,15,9,21);if(v.f2-v.f1<1.5f)c=rampc(&EPD,.16f,x,y);else{float d=hypotf(x-v.cx,y0-v.cy);c=d<2.6f?rampc(&NUC,.48f,x,y):rampc(&EPD,.66f-.22f*(y0-154)/46+.08f*(hf(v.id,1,1)-.5f)-.02f*(y0-v.cy),x,y);}}
  else if(y0<360){float a=fbm(x*.02f,y0*.03f,31)*3;float s1=fabsf(sinf(y0*.28f+a*1.6f+x*.025f)),s2=fabsf(sinf(y0*.11f-x*.07f+a));float v=.26f+.40f*powf(s1,1.6f)+.16f*powf(s2,6)+.05f*(noi(x*.3f,y0*.3f,32)-.5f);Vor q=vor(x,y0,64,44,33);if(hypotf((x-q.cx)/8,(y0-q.cy)/3)<1)v=.12f;c=rampc(&DRM,v,x,y);}
  else{Vor v=vor(x,y0,44,30,41);float e=v.f2-v.f1;c=e<2.5f?rampc(&FAT,.1f,x,y):rampc(&FAT,.34f+.26f*ss(18,0,v.f1)-.01f*(y0-v.cy),x,y);}
  for(int i=0;i<NB;i++){float r=SR_[i];if(r<1)continue;float d=hypotf(x-SX[i],y-SY[i]);if(d<r+1.5f){if(d>r)c=0x061226;else{float dd=d/r;float v=.22f+.35f*dd*dd*dd+.08f*noi(x*.15f+o*2,y*.15f,50+i);if(dd>.86f)v=.72f;if(hypotf(x-SX[i]+r*.38f,y-SY[i]+r*.4f)<r*.18f)v=.95f;c=rampc(&VAP,v,x,y);}}}
  put(x,y,c);}
 // water molecules
 for(int i=0;i<52;i++){float bx=8+254*hf(i,1,60),by0=160+190*hf(i,2,60);float X=bx,Y=Y2S(bx,by0);int b=i%NB;float jig=.6f+3.5f*heat;X+=jig*sinf(o*(9+5*hf(i,3,60))+i);Y+=jig*cosf(o*(8+6*hf(i,4,60))+i*2);
  if(SR_[b]>4&&hf(i,5,60)<gb*.9f){float a=o*(3+2*hf(i,6,60))*(i&1?1:-1)+i,rr=SR_[b]*(.25f+.45f*hf(i,7,60));float k=ss(0,.4f,gb*1.5f-hf(i,5,60));X=mixf(X,SX[b]+cosf(a)*rr,k);Y=mixf(Y,SY[b]+sinf(a)*rr,k);}
  float ang=o*(1+4*heat)*(hf(i,8,60)-.5f)*2+i;disc(X,Y,2.3f,&RBCR,.15f,0x14061a);for(int q=-1;q<=1;q+=2){float aa=ang+q*.92f;disc(X+cosf(aa)*3,Y+sinf(aa)*3,1.4f,&IVO,.2f,0);}}
 // air molecules + pressure arrows
 for(int i=0;i<40;i++){float x=10+250*hf(i,1,70);float sf=SURF(x);float bob=fabsf(sinf(o*(1.5f+hf(i,2,70))+i))*(sf-70)*.7f;float Y=sf-6-bob-(1-airp)*(260+300*hf(i,3,70));float X=x+6*sinf(o*.9f+i);if(Y<-6)continue;float a=o*2+i;for(int q=-1;q<=1;q+=2)disc(X+q*cosf(a)*1.8f,Y+q*sinf(a)*1.8f,2.0f,i%5?&ICE:&SKY,.2f,0x05060f);}
 if(airp>.05f)for(int i=0;i<5;i++){float x=27+i*54;float sf=SURF(x);arrow(x,sf-34,0,1,18*airp,0xffffff);}
 if(lid>0){for(int y=0;y<H;y++)for(int x=0;x<W;x++){float e=(x-135)/150.f;float yl=lid*262-36*(1-e*e)*(lid>.02f);if(y<yl||y>H-yl)put(x,y,0x020205);else tint(x,y,0x020205,lid*.5f);}}
 (void)ph;}
static void scene3(float o,int f){float airp=1-ss(6.15f,7.5f,o),heat=ss(7.6f,9.0f,o),gb=ss(8.0f,10.9f,o),sw=ss(9.4f,11.1f,o);tissue(o,f,airp,heat,gb,sw,0,0);
 if(sw<.05f)hud("SECONDS",o-6,f,"AIR PRESSURE",airp,airp<.5f?&ORNG:&GRN,0,0);else hud("SECONDS",o-6,f,"SWELLING",sw,&ORNG,0,0);
 if(o>6.3f&&o<7.7f){float bx=8+254*hf(3,1,60),by=Y2S(bx,160+190*hf(3,2,60));label(150,104,"WATER",bx,by,o-6.3f);}
 if(o>8.9f&&o<11.0f){int b=0;for(int i=1;i<NB;i++)if(BR[i]>BR[b])b=i;float sx=BX[b],sy=Y2S(sx,BY[b]);label(sx>135?24:140,104,"VAPOUR BUBBLE",sx,sy-BR[b]*.8f,o-8.9f);}
 wipe(1-ss(6.0f,6.25f,o),0x05060f);wipe(ss(11.05f,11.3f,o),0x05060f);}
static void scene5(float o,int f){float airp=ss(15.15f,16.3f,o),heat=1-ss(16.3f,17.4f,o),gb=1-ss(16.6f,18.3f,o),sw=1-ss(16.8f,18.4f,o);tissue(o,f,airp,heat,gb,sw,1-ss(15.0f,15.6f,o),1);
 if(o<16.8f)hud("SECONDS",o-15,f,"AIR PRESSURE",airp,airp<.5f?&ORNG:&GRN,0,0);else hud("SECONDS",o-15,f,"SWELLING",sw,sw>.4f?&ORNG:&GRN,0,0);
 if(o>15.5f&&o<16.7f){float x=10+250*hf(7,1,70);label(150,104,"AIR IS BACK",x,SURF(x)-20,o-15.5f);}
 wipe(ss(18.35f,18.6f,o),0x05060f);}
// ---------- blood vessel: red cells lose / regain oxygen
static void vessel(float o,int f,int gain,float lid){
#pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){float tw=120+8*sinf(x*.04f+1),bw=338+8*sinf(x*.035f);uint32_t c;
  if(y<tw||y>bw){float e=y<tw?tw-y:y-bw;float v=.5f+.18f*sinf(e*.9f+x*.06f)-(e<3?.35f:0)+(e<7&&e>=3?.15f:0)-.004f*e;c=rampc(&WALL,v,x,y);Vor q=vor(x+o*12,e,30,14,81);if(e>5&&hypotf((x+o*12-q.cx)/7,(e-q.cy)/2.6f)<1)c=rampc(&NUC,.5f,x,y);}
  else{float X=x-o*30;c=rampc(&PLS,.25f+.25f*fbm(X*.03f,y*.03f,12)+.12f*sinf((y-tw)/(bw-tw)*PI),x,y);}
  put(x,y,c);}
 float tot=0,att=0;
 for(int i=0;i<11;i++){float sp=24+10*hf(i,1,90);float X=fmodf(hf(i,2,90)*330+o*sp,330)-30,Y=150+165*hf(i,3,90)+6*sinf(o+i);float r=15,ang=o*(.6f+.6f*hf(i,4,90))+i;
  int n=0;float PX_[5],PY_[5],AL[5];for(int k=0;k<5;k++){float a=k*1.2566f+i+o*.4f,th=hf(i,k+5,90);float bx=X+cosf(a)*(r+4),by=Y+sinf(a)*(r*.7f+4);float al=1;
   if(!gain){float td=11.5f+1.5f*th;if(o>td){float q=o-td;bx+=cosf(a)*q*42;by+=sinf(a)*q*42-q*10;al=1-q;}else n++;}
   else{float ta=18.75f+1.25f*th;if(o<ta){float q=ta-o;bx+=cosf(a)*q*70+q*40;by+=sinf(a)*q*60;al=1-q*.8f;}else n++;}
   PX_[k]=bx;PY_[k]=by;AL[k]=al;tot+=1;}
  att+=n;float ox=n/5.f;
  float c=cosf(ang),s=sinf(ang),sq=.5f+.5f*fabsf(cosf(ang*1.3f));
  for(int y=Y-r-2;y<=Y+r+2;y++)for(int x=X-r-2;x<=X+r+2;x++){float dx=x-X,dy=y-Y,u=dx*c+dy*s,v=(-dx*s+dy*c)/sq;float d=hypotf(u,v)/r;if(d>1.1f)continue;if(d>1){put(x,y,0x140408);continue;}
   float val=.40f+.36f*ss(.2f,.78f,d)-(d>.9f?.2f:0)+.18f*clampf(-(dx+dy)/(r*1.4f),-1,1);const Ramp*R=(ox*16>bay[y&3][x&3]+.5f)?&RBCR:&RBCD;put(x,y,rampc(R,val,x,y));}
  for(int k=0;k<5;k++){if(AL[k]<=0)continue;if(AL[k]<.5f&&bay[(int)PY_[k]&3][(int)PX_[k]&3]>AL[k]*32)continue;float a=o*3+k+i;for(int q=-1;q<=1;q+=2)disc(PX_[k]+q*cosf(a)*2.2f,PY_[k]+q*sinf(a)*2.2f,2.2f,&ICE,.25f,0x05060f);}}
 float lvl=att/tot;
 if(lid>0)for(int y=0;y<H;y++)for(int x=0;x<W;x++){float e=(x-135)/150.f;float yl=lid*262-36*(1-e*e)*(lid>.02f);if(y<yl||y>H-yl)put(x,y,0x020205);else tint(x,y,0x020205,lid*.5f);}
 if(lid<.6f)hud("SECONDS",gain?o-18.6f:o-11.3f,f,"BLOOD OXYGEN",gain?lvl:lvl,lvl<.5f?&ORNG:&GRN,0,0);}
static int pick(float o){int b=0;float bd=1e9;for(int i=0;i<11;i++){float X=fmodf(hf(i,2,90)*330+o*(24+10*hf(i,1,90)),330)-30;float d=fabsf(X-150);if(d<bd){bd=d;b=i;}}return b;}
static void scene4(float o,int f){float lid=ss(13.3f,14.9f,o);vessel(o,f,0,lid);
 if(o>11.5f&&o<12.9f){static int i=-1;if(i<0)i=pick(11.5f);label(150,98,"THE TAXI",fmodf(hf(i,2,90)*330+o*(24+10*hf(i,1,90)),330)-30,150+165*hf(i,3,90)+6*sinf(o+i)-12,o-11.5f);}
 wipe(1-ss(11.3f,11.5f,o),0x05060f);}
static void scene6(float o,int f){vessel(o,f,1,0);
 if(o>19.0f&&o<20.2f){static int i=-1;if(i<0)i=pick(19.0f);float sp=24+10*hf(i,1,90);float X=fmodf(hf(i,2,90)*330+o*sp,330)-30,Y=150+165*hf(i,3,90)+6*sinf(o+i);float a=-PI/2;int k=0;float best=-9;for(int q=0;q<5;q++){float aa=q*1.2566f+i+o*.4f;if(-sinf(aa)>best){best=-sinf(aa);k=q;a=aa;}}(void)k;label(150,98,"OXYGEN",X+cosf(a)*19,Y+sinf(a)*14.5f,o-19.0f);}
 wipe(1-ss(18.6f,18.8f,o),0x05060f);wipe(ss(20.2f,20.4f,o),0x05060f);}
// ---------- back inside: wake up
static void scene7(float o,int f){float u=o-20.4f;
#pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){int gx=(x+3)%45,gy=(y+10)%52;float v=.42f+.10f*(noi(x*.05f,y*.05f,3)-.5f)-.10f*fabsf(x-135)/135;if(gx<2||gy<2)v=.18f;else if(gx<3||gy<3)v+=.14f;if((gx==6||gx==39)&&(gy==7||gy==45))v=.8f;
  float wd=hypotf(x-205,y-120);if(wd<30){float ed=wd>26?1:0;if(ed)v=.75f;else{float ex=(x-230)/60.f,ey=(y-170)/60.f;uint32_t c;if(ex*ex+ey*ey<1)c=rampc(&SKY,.3f+.4f*fbm(x*.05f,y*.05f,8),x,y);else c=rampc(&SPACE,.1f,x,y);put(x,y,c);continue;}}
  if(y>300&&y<306)v=.72f-.1f*(y-300);put(x,y,rampc(&HULL,v,x,y));}
 for(int i=0;i<3;i++)glow(45+i*90,40,30,0xfff3b0,.35f);
 int eye=u>.6f&&!(u>1.25f&&u<1.35f);Hm h={130+3*sinf(o*.6f),220+3*sinf(o*1.1f),2.35f,-.06f+.04f*sinf(o*.7f),0,eye,0,o,.3f,ss(1.0f,1.3f,u),0};human(h,&TEE);blit(0,0,f);face(h);
 if(u>.6f&&u<1.5f){float b=ss(.6f,.75f,u);text(HDX+24,HDY-48,"!",2,b>.5f?0xffdd74:0xffffff);for(int i=0;i<6;i++){float a=i*1.047f+u*2,r=26+8*b;put(HDX+cosf(a)*r,HDY+sinf(a)*r,0xfff3b0);}}
 hud("SECONDS",u+1,f,"BODY HP",mixf(.35f,.9f,ss(.2f,1.6f,u)),u<.8f?&ORNG:&GRN,0,0);
 wipe(1-ss(0,.2f,u),0x05060f);wipe(ss(1.6f,1.8f,u),0x05060f);}
// ---------- 1966 test chamber, old-film look
static void scene8(float o,int f){float u=o-22.2f;float p=1-ss(.1f,.5f,u)+ss(1.9f,2.6f,u);float sl=ss(.4f,1.2f,u)*(1-ss(2.0f,2.8f,u));
#pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){uint32_t c;float v=.15f+.06f*noi(x*.04f,y*.04f,3);
  if(y>318)v=.3f+.08f*((x/18+y/9)&1);
  float ex=(x-118)/96.f,ey=(y-214)/108.f;float e=powf(fabsf(ex),3)+powf(fabsf(ey),3);if(e<1){float sh=.5f+.3f*(1-fabsf(ex))-.2f*ey;if(((int)(x+500)%26)<3)sh-=.15f;if(e>.9f)sh=.75f;v=sh*.8f;
   float pd=hypotf(x-118,y-205);if(pd<50){v=pd>45?.8f:pd>42?.35f:.08f+.06f*noi(x*.1f,y*.1f,6);}}
  if(x>222&&x<240&&y>150&&y<180)v=.4f;
  put(x,y,rampc(&HULL,v,x,y));}
 // gauge
 float gx=228,gy=128;disc(gx,gy,22,&IVO,.1f,0x05060f);for(int i=0;i<=8;i++){float a=-2.3f+i*4.6f/8;for(int r=15;r<20;r++)put(gx+sinf(a)*r,gy-cosf(a)*r,0x1b1a33);}
 {float a=-2.3f+4.6f*p*.92f;for(float r=0;r<17;r+=.5f){put(gx+sinf(a)*r,gy-cosf(a)*r,0xac2426);put(gx+sinf(a)*r+1,gy-cosf(a)*r,0xac2426);}disc(gx,gy,2.5f,&DARK,.2f,0);}
 // hose
 for(int i=0;i<60;i++){float s=i/59.f;float X=40-30*s,Y=110-60*s+8*sinf(s*5);for(int a=-2;a<=2;a++)put(X+a,Y,a==-2||a==2?0x0e1020:0x5f6a94);}
 Astro A={118,214+2*sinf(o),.95f,.55f*sl,.0f,0,o*.5f};astro(A);for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(am[y][x]&&hypotf(x-118,y-205)>42)am[y][x]=0;blit(0,0,f);
 // spit bubbles on the visor
 if(u>.3f&&u<1.9f)for(int i=0;i<8;i++){float q=fmodf(u*1.4f+hf(i,1,8),1.f);float X=118+3+8*(hf(i,2,8)-.5f)+sl*6,Y=214-27*.95f+4-q*16;for(int a=-1;a<=1;a++)for(int b=-1;b<=1;b++)if(a*a+b*b<2)put(X+a,Y+b,(a|b)?0xffffff:0xa4e6fb);}
 if(sl>.6f)for(int i=0;i<3;i++){float q=fmodf(u*.8f+i*.33f,1.f);text(150+q*20,160-q*40,"Z",1,0xffffff);}
 // convert to old amber film
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){uint32_t c=getp(x,y);float l=((c>>16)*.3f+((c>>8)&255)*.59f+(c&255)*.11f)/255;l+=.04f*(hf(x/2,y/2,f/3)-.5f);if(y&1)l*=.86f;l*=1-.35f*powf(fabsf(x-135)/135.f,2);put(x,y,rampc(&AMB,clampf(l*1.15f,0,1),x,y));}
 if(u>.5f&&u<1.9f)label(14,116,"HIS TONGUE",118+3,214-23,u-.5f);
 if(u>2.4f){float b=ss(2.4f,2.6f,u);for(int i=0;i<14*b;i++){put(196+i*.6f,300+i*.6f,0x74d85c);put(196+i*.6f,301+i*.6f,0x74d85c);}for(int i=0;i<24*b;i++){put(204+i*.7f,308-i,0x74d85c);put(205+i*.7f,308-i,0x74d85c);put(206+i*.7f,308-i,0x187a36);}}
 text(172,154,"PRESSURE",1,0xfff0b0);
 hud("1966",u,f,0,0,0,"NASA TEST CHAMBER",0xfff0b0);
 wipe(1-ss(0,.2f,u),0x05060f);wipe(ss(3.6f,3.8f,u),0x05060f);}
// ---------- the viewer, back on Earth
static void scene9(float o,int f){float u=o-26;
#pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){float hill=330+10*sinf(x*.02f+1)+6*sinf(x*.05f);uint32_t c;
  if(y<hill){float v=.15f+.75f*y/360.f;c=rampc(&SKY,v,x,y);float sd=hypotf(x-220,y-70);if(sd<18)c=sd<15?0xfffbdc:0xfdbb4a;else if(sd<34&&((int)(atan2f(y-70,x-220)*6+u*2)&1)&&bay[y&3][x&3]<6)c=0xffea8c;
   float cl=fbm(x*.02f+u*.05f,y*.05f,40);if(y<150&&cl>.62f)c=rampc(&CLD,(cl-.62f)*5+.2f,x,y);}
  else{float e=y-hill;float bl=fabsf(sinf(x*1.7f+y*.3f));c=rampc(&GRS,.55f-.012f*e+.15f*(bl>.8f)-(e<2?-.2f:0),x,y);}
  put(x,y,c);}
 Hm h={135,268,2.25f,0,0,1,0,o,.0f,ss(.3f,.7f,u)*(1-ss(2.2f,2.6f,u)),0};human(h,&TEE2);blit(0,0,f);face(h);
 // air molecules everywhere
 for(int i=0;i<34;i++){float X=fmodf(hf(i,1,95)*290+o*(20*(hf(i,2,95)-.5f))+8*sinf(o*3+i),290)-10,Y=60+270*hf(i,3,95)+8*cosf(o*2.6f+i);if(Y>330)continue;float a=o*2+i;for(int q=-1;q<=1;q+=2)disc(X+q*cosf(a)*2.2f,Y+q*sinf(a)*2.2f,2.4f,&ICE,-.12f,0x0a1240);}
 float pl=.75f+.25f*sinf(u*6);for(int i=0;i<8;i++){float a=i*PI/4+.2f;float R=100;float X=135+cosf(a)*R,Y=236+sinf(a)*R*1.05f;arrow(X,Y,-cosf(a),-sinf(a),22*pl,0xffdd74);}
 if(u>.25f&&u<1.6f)label(196,118,"YOU",HDX+10,HDY-6,u-.25f);
 hud("SEA LEVEL",u,f,"AIR PRESSURE",1,&GRN,"1013 MILLIBARS",0xbcf58a);
 wipe(1-ss(0,.2f,u),0x05060f);}
int main(int c,char**v){int a=c>1?atoi(v[1]):0,b=c>2?atoi(v[2]):DUR*FPS,st=c>3?atoi(v[3]):1;for(int f=a;f<b;f+=st){float o=f/(float)FPS+.0005f;
 if(o<4.2f)scene1(o,f);else if(o<6.0f)scene2(o,f);else if(o<11.3f)scene3(o,f);else if(o<15.0f)scene4(o,f);else if(o<18.6f)scene5(o,f);else if(o<20.4f)scene6(o,f);else if(o<22.2f)scene7(o,f);else if(o<26.0f)scene8(o,f);else scene9(o,f);
 if(o<2.05f){ctext(44,"YOU'RE IN SPACE",2,0xffffff);ctext(65,"WITH NO SUIT",2,0xffdd74);}
 cap("RULE ONE.","DON'T HOLD YOUR BREATH",0xffdd74,o,.75f,2.3f);
 cap("THE AIR IN YOUR LUNGS","WOULD TEAR THEM UP",0xff7a5a,o,2.4f,4.15f);
 cap("YOU WON'T EXPLODE.","YOUR SKIN HOLDS YOU IN",0xbcf58a,o,4.2f,5.95f);
 cap("BUT WITH NO AIR","PUSHING ON YOU...",0xa4e6fb,o,6.0f,7.7f);
 cap("YOUR WATER BOILS","AT BODY TEMPERATURE",0x74cdf6,o,7.75f,9.5f);
 cap("IT TURNS TO GAS AND","YOU PUFF UP. A LOT.",0xffb48a,o,9.55f,11.25f);
 cap("THE OXYGEN IN YOUR","BLOOD GETS USED UP",0xff7a5a,o,11.3f,13.1f);
 cap("10 TO 15 SECONDS IN","LIGHTS OUT.",0xd8b6f4,o,13.15f,14.95f);
 cap("BACK IN AIR IN 90 SEC?","YOU'LL PROBABLY LIVE",0xbcf58a,o,15.0f,16.75f);
 cap("THE SWELLING SHRINKS","RIGHT BACK DOWN",0xa4e6fb,o,16.8f,18.55f);
 cap("YOU GASP. RED CELLS","RELOAD THE OXYGEN",0xffb48a,o,18.6f,20.35f);
 cap("AND YOU WAKE UP.","SERIOUSLY.",0xffdd74,o,20.4f,22.15f);
 cap("IN 1966 A NASA TESTER","FELT HIS SPIT BOIL",0xfdbb4a,o,22.2f,24.1f);
 cap("HE WOKE UP WITH NO","LONG-TERM DAMAGE",0xbcf58a,o,24.15f,25.95f);
 cap("THE AIR SQUEEZING YOU","STOPS YOU BOILING",0xa4e6fb,o,26.0f,29.0f);
 fwrite(fb,1,sizeof fb,stdout);}}
