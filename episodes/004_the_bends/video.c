#include "eng.h"
#include "astro.h"
#undef PX
#undef PY
#undef LB
#define FPS 30
#define NF 885
// ---------- palettes for this episode
static const Ramp OCN={8,{0x040a24,0x081a44,0x0c2c66,0x124288,0x1a5ea8,0x2a80c4,0x4aa6da,0x86cceb}};
static const Ramp LND={7,{0x14200e,0x24381a,0x3a5424,0x5a6e30,0x86844a,0xb4a06a,0xdcc898}};
static const Ramp CLD={5,{0x8ea2c2,0xb8c8e0,0xd8e4f2,0xeef4fb,0xffffff}};
static const Ramp HULL={8,{0x0e1020,0x1e2236,0x343a52,0x4e566e,0x6c768c,0x8e98aa,0xb6becc,0xe2e8f0}};
static const Ramp QLT={7,{0x2a2c44,0x50546e,0x7c829a,0xa6acc0,0xcad0de,0xe6eaf2,0xffffff}};
static const Ramp TIS={7,{0x2c0a1e,0x4e1430,0x762444,0x9c3a56,0xc05a6a,0xdc8484,0xf4b4a4}};
static const Ramp PLS={7,{0x1a0610,0x2c0c16,0x42141c,0x5a1e22,0x74302a,0x8e4434,0xaa5c42}};
static const Ramp RBC={7,{0x2a040c,0x560a16,0x8c1420,0xc0222a,0xe8443a,0xfc7a5a,0xffb894}};
static const Ramp WAL={7,{0x2a0a18,0x4e1628,0x76263a,0xa03e4e,0xc65e66,0xe48a86,0xf8b8aa}};
static const Ramp N2R={7,{0x0a1a40,0x15306e,0x2450a4,0x3a78d2,0x62a8ee,0x9ed6fa,0xe4f8ff}};
static const Ramp O2R={7,{0x360a14,0x6e141e,0xac2426,0xdc4432,0xf57a50,0xffb48a,0xffead8}};
static const Ramp ALV={7,{0x3a0a26,0x6e1a3e,0xa4325a,0xd25a78,0xf08ca0,0xffbcc6,0xffe8ec}};
static const Ramp AIR={6,{0x101a3a,0x18284e,0x223a64,0x2e4e7a,0x3c6290,0x4e78a6}};
static const Ramp GRN={7,{0x062414,0x0d4a24,0x187a36,0x34ac48,0x74d85c,0xbcf58a,0xf4ffd6}};
static const Ramp AMB={7,{0x2a1206,0x4e2a0a,0x7a4810,0xa86e1a,0xd2982c,0xf0c454,0xfff0b0}};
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
static float zb[H][W];static uint32_t cb[H][W];
static void zclear(void){for(int y=0;y<H;y++)for(int x=0;x<W;x++)zb[y][x]=-1e9f;}
static void ball(float cx,float cy,float cz,float r,const Ramp*R,float bias){for(int y=ceilf(cy-r);y<=cy+r;y++)for(int x=ceilf(cx-r);x<=cx+r;x++){if(x<0||y<0||x>=W||y>=H)continue;float dx=(x-cx)/r,dy=(y-cy)/r,q=1-dx*dx-dy*dy;if(q<0)continue;float nz=sqrtf(q),z=cz+nz*r;if(z<=zb[y][x])continue;zb[y][x]=z;
 float l=clampf(-.45f*dx-.6f*dy+.66f*nz,0,1);float v=.26f+.56f*l+bias;if(l>.965f)v+=.2f;cb[y][x]=rampc(R,v,x,y);}}
static void zflush(void){for(int y=0;y<H;y++)for(int x=0;x<W;x++){float z=zb[y][x],m=-1e9f;for(int k=0;k<4;k++){int X=x+(k==0)-(k==1),Y=y+(k==2)-(k==3);if(X>=0&&Y>=0&&X<W&&Y<H&&zb[Y][X]>m)m=zb[Y][X];}
 if(z<-1e8f){if(m>-1e8f)put(x,y,0x0a0718);}else put(x,y,m>z+6?mixc(cb[y][x],0x0a0718,.8f):cb[y][x]);}}
// a gas molecule: two atoms, tumbling
static void mol(float x,float y,float a,float r,const Ramp*R,float z){float dx=cosf(a)*r*.8f,dy=sinf(a)*r*.8f;ball(x-dx,y-dy,z-sinf(a*1.3f)*r,r,R,0);ball(x+dx,y+dy,z+sinf(a*1.3f)*r,r,R,0);}
// glassy gas bubble
static void bubble(float cx,float cy,float r,int f){if(r<.8f)return;for(int y=cy-r-1;y<=cy+r+1;y++)for(int x=cx-r-1;x<=cx+r+1;x++){float d=hypotf(x-cx,y-cy);if(d>r+1)continue;if(d>r){tint(x,y,0x05060f,.6f);continue;}float e=d/r;
  float a=.10f+.55f*powf(e,5);uint32_t c=e>.86f?0xa4e6fb:0xcdf5fd;tint(x,y,c,a);if(e>.93f)put(x,y,0xeafcff);}
 float hx=cx-r*.42f,hy=cy-r*.45f,hr=fmaxf(1.2f,r*.2f);for(int y=hy-hr;y<=hy+hr;y++)for(int x=hx-hr;x<=hx+hr;x++)if(hypotf(x-hx,(y-hy)*1.4f)<hr)put(x,y,0xffffff);
 if(r>6){float bx=cx+r*.5f,by=cy+r*.5f;for(int i=-2;i<=2;i++)tint(bx+i,by-i*.4f,0xffffff,.5f);}}
// ---------- Earth and space
static uint32_t spacepx(int x,int y,float t){float n=fbm(x*.011f+t*.01f,y*.011f,3),m=fbm(x*.03f+9,y*.03f,17);float bd=expf(-powf((y*.7f-x*.6f-40)/90,2));uint32_t c=rampc(&SPACE,clampf((n*.7f+m*.5f-.45f)*(.3f+1.2f*bd),0,1),x,y);
 int qx=x/8,qy=y/8;float h=hf(qx,qy,171);if(h<.18f+.2f*bd&&x==qx*8+hs(qx,qy,5)%8&&y==qy*8+hs(qx,qy,6)%8){float b=hf(qx,qy,8);c=b>.85f?0xffffff:b>.6f?0xffdd74:b>.4f?0xa4e6fb:0x6a62a8;}return c;}
static int earthpx(int x,int y,float cx,float cy,float R,float t,uint32_t*out){float u=(x-cx)/R,v=(y-cy)/R,r2=u*u+v*v;float d=(sqrtf(r2)-1)*R;
 if(r2>=1){if(d<7){float g=1-d/7;g=floorf(g*4+(bay[y&3][x&3]+.5f)/16)/4;if(g<=0)return 0;*out=mixc(spacepx(x,y,t),d<2?0xa4e6fb:0x3a78d8,g);return 1;}return 0;}
 float z=sqrtf(1-r2),Ln=atan2f(u,z)+t*.02f,Lt=asinf(v);float li=clampf(.15f+1.1f*(-u*.55f-v*.35f+z*.45f),0,1.1f);
 float w=fbm(Ln*3+1,Lt*4,41),land=fbm(Ln*4+w*2,Lt*5+w,43);float cl=fbm(Ln*7+t*.03f,Lt*12,47)*.7f+fbm(Ln*20,Lt*30,49)*.3f;uint32_t c;
 if(land>.56f)c=rampc(&LND,clampf((.35f+(land-.56f)*2.5f+.2f*(fbm(Ln*30,Lt*30,45)-.5f))*li,0,1),x,y);else c=rampc(&OCN,clampf((.45f+.5f*(land-.3f))*li+.05f,0,1),x,y);
 if(cl>.55f)c=rampc(&CLD,clampf((cl-.55f)*6*li-.2f+.5f*li,0,1),x,y);if(li<.08f)c=rampc(&SPACE,.15f,x,y);
 float rim=1-z;if(rim<.06f&&li>.2f)c=mixc(c,0x74cdf6,(1-rim/.06f)*.55f);*out=c;return 1;}
// station module with an open hatch
static void station(float t,float hatchopen){
 for(int y=60;y<340;y++)for(int x=0;x<104;x++){float e=x/104.f;float wob=3*sinf(y*.05f);if(x>96+wob)continue;
  float sh=.25f+.75f*sinf((e*.9f+.05f)*PI);int qx=(x+4)/13,qy=(y+3)/15;float ex=fminf(fmodf(x+4,13),13-fmodf(x+4,13)),ey=fminf(fmodf(y+3,15),15-fmodf(y+3,15));float puff=.12f*fminf(ex,ey)/6+.06f*(hf(qx,qy,3)-.5f);
  float v=(.30f+.55f*sh+puff)*(1-.25f*(x>90+wob));if(ex<1||ey<1)v-=.18f;put(x,y,rampc(&QLT,v,x,y));if(x>94+wob)put(x,y,0x1e2236);}
 for(int k=0;k<2;k++){int y0=k?318:112;for(int x=10;x<92;x++){put(x,y0,0xfdbb4a);put(x,y0+1,0xc5803a);put(x,y0+2,0x3a1430);}for(int s=14;s<92;s+=26)for(int j=-6;j<0;j++){put(s,y0+j,0xc5803a);put(s+1,y0+j,0x7a4810);}}
 float hx=58,hy=200,hr=38;
 for(int y=hy-hr-6;y<=hy+hr+6;y++)for(int x=hx-hr-6;x<=hx+hr+6;x++){float d=hypotf((x-hx)*1.25f,y-hy);if(d>hr+6)continue;
  if(d>hr){float a=atan2f(y-hy,x-hx);put(x,y,rampc(&HULL,.45f+.35f*(-sinf(a))+(((int)(a*8+8))&1)*.08f,x,y));continue;}
  float open=hatchopen;float g=1-d/hr;uint32_t c=rampc(&AMB,.15f+.55f*g*g+.06f*noi(x*.2f,y*.2f,5),x,y);if(open<1){float cover=(x-(hx-hr/1.25f))/(2*hr/1.25f);if(cover>open)c=rampc(&HULL,.35f+.25f*sinf(cover*9)+(fabsf(y-hy)<3?.25f:0),x,y);}
  put(x,y,c);}
}
// knee of the front leg in astro()
static void knee(Astro A,float*X,float*Y){float c=cosf(A.rot),s=sinf(A.rot),k=A.s;float h=.42f+.22f*A.fl*sinf(A.t*6.1f+2.4f);float u=7+sinf(h)*17,v=17+cosf(h)*17;*X=A.x+(u*c-v*s)*k;*Y=A.y+(u*s+v*c)*k;}
static void gauge(float cx,float cy,float r,float p,int f){
 for(int y=cy-r-3;y<=cy+r+3;y++)for(int x=cx-r-3;x<=cx+r+3;x++){float d=hypotf(x-cx,y-cy);if(d>r+3)continue;uint32_t c=d>r+1.5f?0x05060f:d>r-1?rampc(&HULL,.85f-.4f*(y-cy)/r,x,y):rampc(&SPACE,.18f+.1f*(1-d/r),x,y);put(x,y,c);}
 for(int i=0;i<=15;i++){float a=PI*(-1.25f)+i/15.f*PI*1.5f;float r0=i%5?r-5:r-8;uint32_t c=i<=5?0xff7a5a:0xdfe8ff;for(float q=r0;q<r-1;q+=.5f)put(cx+cosf(a)*q,cy+sinf(a)*q,c);}
 float a=PI*(-1.25f)+p/15.f*PI*1.5f;for(float q=-3;q<r-6;q+=.4f){put(cx+cosf(a)*q,cy+sinf(a)*q,0xff5a4a);put(cx+cosf(a)*q+1,cy+sinf(a)*q,0xff5a4a);}
 for(int y=-2;y<=2;y++)for(int x=-2;x<=2;x++)if(x*x+y*y<6)put(cx+x,cy+y,0xffffff);
 char b[16];sprintf(b,"%.1f",p);text(cx-tw(b,2)/2,cy+r+8,b,2,p<6?0xff7a5a:0xffffff);text(cx-8,cy+11,"PSI",1,0xa4e6fb);}
static float psi1(float o){return o<.35f?14.7f:4.3f+10.4f*expf(-(o-.35f)*4.5f);}
// ---------- scene 1: out of the airlock
static Astro astro1(float o){Astro A={150,206+3*sinf(o*1.3f),1.45f,.12f-.02f*o,.28f,0,o*.6f};float k=ss(0,1.4f,o);A.x=mixf(96,150,k);A.y+=mixf(0,-4,k);if(o>.35f){float j=expf(-(o-.35f)*4);A.rot+=.06f*sinf((o-.35f)*14)*j;}return A;}
static void scene1(float o,int f){Astro A=astro1(o);
#pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){uint32_t c;if(!earthpx(x,y,150,960,640,o,&c))c=spacepx(x,y,o);put(x,y,c);}
 station(o,ss(0,.3f,o)+1);
 // hose from the hatch
 {float hx=78,hy=214;float kx,ky;knee(A,&kx,&ky);float ax=A.x-12,ay=A.y+6;for(int i=0;i<120;i++){float s=i/119.f;float X=mixf(hx,ax,s)+0*s,Y=mixf(hy,ay,s)+16*sinf(s*PI)+3*sinf(s*9+o*2);put(X,Y-1,0x0d0c1c);put(X,Y,(i/4)&1?0xf2f7fb:0xb4c2d6);put(X,Y+1,0x5f6a94);put(X,Y+2,0x0d0c1c);}}
 astro(A);blit(0,0,f);
 // venting puff when the pressure drops
 if(o>.35f&&o<2.2f){float q=o-.35f;for(int i=0;i<60;i++){float a=(hf(i,1,7)-.5f)*2.2f,sp=40+120*hf(i,2,7),l=.5f+1.1f*hf(i,3,7);if(q>l)continue;float e=1-expf(-q*3);float X=70+cosf(a)*sp*e,Y=200+sinf(a)*sp*e*.9f;uint32_t c=q/l<.4f?0xffffff:q/l<.75f?0xcdf5fd:0x74cdf6;put(X,Y,c);if(hf(i,4,7)>.5f)put(X+1,Y,c);}}
 gauge(222,150,30,psi1(o),f);
 if(o>.9f&&o<2.5f)label(112,104,"THE SUIT",A.x+8,A.y-20,o-.9f);
 float kx,ky;knee(A,&kx,&ky);
 if(o>2.6f){brackets(kx,ky,(int)mixf(60,16,ss(2.6f,3.0f,o)),(f/6)&1?0xffffff:0xff5a4a);if(o<3.3f)label(178,300,"YOUR KNEE",kx+3,ky+3,o-2.6f);}
 float z=ss(3.3f,4.0f,o);if(z>0)zoomfb(mixf(135,kx,ss(0,.5f,z)),mixf(235,ky,ss(0,.5f,z)),powf(14,z));
 wipe(ss(3.8f,4.0f,o),0x2c0a1e);}
// ---------- scenes 2-4: inside a blood vessel in the knee
#define NR 14
static float hh(float x){return 94-38*ss(150,230,x);}
static float BX=212;
// bubble obstacle radius over time (big lodged bubble)
static float bigr(float o){if(o<9.4f)return 0;float g=ss(9.4f,10.2f,o)*52;return g*(1-ss(13.6f,15.8f,o));}
static float bigx(float o){return mixf(110,BX,ss(9.4f,10.0f,o));}
static void rbcsim(float o,float*X,float*Y){static float x[NR];for(int i=0;i<NR;i++)x[i]=300-i*26;float dt=1/30.f;
 for(float t=4.0f;t<o-1e-4f;t+=dt){float r=bigr(t),bl=bigx(t)-r;float sp=62;
  int id[NR];for(int i=0;i<NR;i++)id[i]=i;for(int i=0;i<NR;i++)for(int j=i+1;j<NR;j++)if(x[id[j]]>x[id[i]]){int k=id[i];id[i]=id[j];id[j]=k;}
  for(int n=0;n<NR;n++){int i=id[n];float nx=x[i]+sp*dt;if(r>4&&x[i]<bl){nx=fminf(nx,bl-11);if(n>0&&x[id[n-1]]<bl+2)nx=fminf(nx,x[id[n-1]]-9);}x[i]=nx;if(r>4&&x[i]>=bl-1&&x[i]<bigx(t)+r+14)x[i]=fmaxf(x[i],bigx(t)+r+14);if(x[i]>310&&r<4)x[i]-=364;}}
 for(int i=0;i<NR;i++){X[i]=x[i];Y[i]=235+(hf(i,1,21)-.5f)*2*.55f*hh(x[i])+4*sinf(o*1.7f+i);}}
static void rbc(float cx,float cy,float tilt,float sc){float rx=12*sc,ry=12*sc*fmaxf(.32f,fabsf(cosf(tilt)));for(int y=cy-ry-1;y<=cy+ry+1;y++)for(int x=cx-rx-1;x<=cx+rx+1;x++){float u=(x-cx)/rx,v=(y-cy)/ry,d=sqrtf(u*u+v*v);if(d>1.12f)continue;if(d>1){put(x,y,0x1a0408);continue;}
  float dimple=expf(-d*d*5)*.35f*fabsf(cosf(tilt));float l=-.5f*u-.6f*v;float val=.56f+.22f*l*(1-d)-dimple+(d>.78f?.12f:0)-(d>.93f?.2f:0);put(x,y,rampc(&RBC,val,x,y));}}
// nitrogen molecules: home drift, with a bubble site each
#define NM 64
#define NS 9
static const float SX[NS]={40,92,140,186,66,118,164,20,210},SY[NS]={190,280,205,270,240,170,240,262,215};
static void nitro_home(int i,float o,float*X,float*Y,float*A){float x0=hf(i,1,31)*300-15,vx=10+12*hf(i,2,31);float X0=fmodf(x0+vx*o+600,300)-15;float yy=235+(hf(i,3,31)-.5f)*2*(hh(X0)-12);*X=X0+6*sinf(o*1.3f+i);*Y=yy+5*cosf(o*1.1f+i*1.7f);*A=o*(1.5f+2*hf(i,4,31))+i;}
static void vessel_bg(float o,int f,float pain){
#pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){float h=hh(x),dy=fabsf(y-235);uint32_t c;
  if(dy>h+9){float a=fbm(x*.02f,y*.03f,12)*6;float s1=fabsf(sinf(y*.16f+a*1.4f+x*.02f));float v=.28f+.38f*powf(s1,1.6f)+.12f*(noi(x*.1f,y*.1f,9)-.5f);
   float cx=fmodf(x+7*sinf(y*.05f)+400,46),cy=fmodf(y+400,38);float nd=hypotf(cx-23,(cy-19)*1.6f);if(nd<5)v=.68f-.06f*nd;v-=.22f*ss(30,0,dy-h-9)*0+.12f*powf(fabsf(x-135)/135.f,2);c=rampc(&TIS,v,x,y);
   if(pain>0){float p=pain*(.55f+.45f*sinf(o*10.5f))*expf(-hypotf(x-BX,y-235)/150);c=mixc(c,0xff5a4a,clampf(p,0,.6f));}}
  else if(dy>h){float e=(dy-h)/9;float seg=fabsf(sinf((x+(y<235?0:13))*.11f));float v=.40f+.35f*(1-e)+.15f*(seg>.92f)-(e>.85f?.3f:0);float nx=fmodf(x+(y<235?0:15)+600,30)-15;if(e<.6f&&fabsf(nx)<6&&e>.1f)v=.85f;c=rampc(&WAL,v,x,y);}
  else{float fl=x-o*58;float v=.30f+.20f*(1-dy/h)+.08f*(fbm(fl*.03f,y*.05f,14)-.5f)+.05f*((int)((fl+y*.4f)/9)&1);c=rampc(&PLS,v,x,y);}
  put(x,y,c);}}
static void vessel(float o,int f){
 float pain=ss(10.4f,11.4f,o)*(1-ss(14.4f,15.8f,o));vessel_bg(o,f,pain);
 // red cells
 float X[NR],Y[NR];rbcsim(o,X,Y);for(int i=0;i<NR;i++){float tl=o*(.6f+.5f*hf(i,3,21))+i;float r=bigr(o);if(r>4&&X[i]<bigx(o))tl=1.2f+.25f*sinf(i*2.3f);rbc(X[i],Y[i],tl,hh(X[i])<50?.85f:1);}
 // gas
 zclear();
 float form=ss(7.7f,9.2f,o);
 for(int i=0;i<NM;i++){float x,y,a;nitro_home(i,o,&x,&y,&a);int s=i%NS;float g=clampf(form*1.6f-(s*.08f),0,1)*(o<13.5f?1:0);
  // released from the big bubble
  if(o>=13.5f){float q=clampf((o-13.6f-hf(i,5,31)*1.9f)/1.2f,0,1);if(q<=0){continue;}float ang=hf(i,6,31)*6.28f,bx=bigx(o),br=fmaxf(bigr(o),4);float sx=bx+cosf(ang)*br,sy=235+sinf(ang)*br;x=mixf(sx,x,ss(0,1,q));y=mixf(sy,y,ss(0,1,q));}
  else if(g>0){float tx=SX[s]+o*14*form,ty=SY[s];if(o>9.4f){float m=ss(9.4f,10.0f,o);tx=mixf(tx,bigx(o),m);ty=mixf(ty,235,m);}x=mixf(x,tx,ss(0,1,g));y=mixf(y,ty,ss(0,1,g));if(g>.96f)continue;}
  mol(x,y,a,2.7f,&N2R,0);}
 // oxygen: gets grabbed by red cells (only before the fizz)
 if(o<7.8f)for(int i=0;i<10;i++){float x0=hf(i,1,41)*270,born=4.2f+hf(i,2,41)*2.4f;float q=(o-born)/.9f;if(q<0||q>1)continue;int k=hs(i,3,41)%NR;float x=mixf(x0,X[k],ss(.2f,1,q)),y=mixf(235+(hf(i,4,41)-.5f)*100,Y[k],ss(.2f,1,q));if(q>.92f)continue;mol(x,y,o*3+i,2.5f,&O2R,4);}
 zflush();
 // bubbles at the sites
 for(int s=0;s<NS;s++){float g=clampf(form*1.6f-(s*.08f),0,1);float r=g>.7f?(3+11*sqrtf((g-.7f)/.3f))*(1+.08f*sinf(o*5+s)):0;if(o>9.4f)r*=1-ss(9.4f,10.0f,o);if(o<13.5f&&r>.8f){float tx=SX[s]+o*14*form;bubble(tx,SY[s],r,f);}
  if(o>8.4f&&o<9.6f)for(int k=0;k<5;k++){float q=fmodf(o*1.6f+k*.2f+s*.17f,1);float rr=1.2f+2.4f*hf(s,k,51);bubble(SX[s]+o*14*form+(hf(s,k,52)-.5f)*40+q*12,SY[s]-q*40,rr,f);}}
 float br=bigr(o);if(br>.8f){float wob=1+.03f*sinf(o*7);bubble(bigx(o),235,br*wob,f);}
 // pain sparks around the jam
 if(pain>.2f)for(int k=0;k<5;k++){float a=k*1.26f+.3f,p=(.6f+.4f*sinf(o*10.5f+k))*pain;float r0=bigr(o)+14,r1=r0+26*p;float x0=BX+cosf(a)*r0,y0=235+sinf(a)*r0*1.1f;for(int j=0;j<6;j++){float s0=j/6.f,s1=(j+1)/6.f;float zx=(j&1?4:-4)*p;for(int w=0;w<2;w++)line(x0+w+cosf(a)*(r1-r0)*s0-sinf(a)*zx,y0+sinf(a)*(r1-r0)*s0+cosf(a)*zx,x0+w+cosf(a)*(r1-r0)*s1+sinf(a)*zx,y0+sinf(a)*(r1-r0)*s1-cosf(a)*zx,w?0xff7a5a:0xffdd74);}}
 // labels and HUD
 {float x,y,a;nitro_home(7,o,&x,&y,&a);if(o>4.6f&&o<5.9f)label(16,112,"NITROGEN",x,y-3,o-4.6f);
  nitro_home(13,o,&x,&y,&a);if(o>6.1f&&o<7.6f)label(150,112,"THE FREELOADERS",x,y-3,o-6.1f);}
 if(o>11.3f&&o<12.9f)label(150,112,"THE BENDS",BX-14,235-50,o-11.3f);
 if(o<7.7f)hud("SEA LEVEL AIR",o-4,f,"NITROGEN SOAKED",.2f+.6f*ss(4.2f,5.8f,o),&ICE,0,0);
 else if(o<13.0f)hud("SPACEWALK",o-7.7f,f,"KNEE HP",1-.62f*ss(9.8f,12.0f,o),o>10.5f?&FIRE:&GRN,"PRESSURE 4.3 PSI",0xff7a5a);
 else hud("MINUTES",o-13,f,"KNEE HP",mixf(.38f,1,ss(14.0f,16.2f,o)),&GRN,o<13.6f?"PRESSURE 4.3 PSI":"PRESSURE UP. PURE O2",0xbcf58a);
 wipe(1-ss(4.0f,4.25f,o),0x2c0a1e);wipe(ss(16.4f,16.6f,o),0x05060f);}
// ---------- scene 5: the lung
static const float AX=135,AY=226,AR=84;
static float ang_of(float s){return mixf(.15f,PI-.15f,s);} // capillary runs under the sac
static void lung(float o,int f){float u=o-16.6f;
#pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){uint32_t c;float dx=x-AX,dy=y-AY,d=hypotf(dx,dy);
  // neighbour sacs
  float best=1e9;int id=0;for(int k=0;k<7;k++){float a=k*.9f-1.2f;float nx=AX+cosf(a)*170,ny=AY+sinf(a)*170;float dd=hypotf(x-nx,y-ny)-70;if(dd<best){best=dd;id=k;}}
  float duct=fabsf(dx+6*sinf(y*.05f))<22&&y<AY;
  if(d<AR||(duct&&y>40)){float sw=fbm(x*.03f+u*.2f,y*.03f-u*.1f,61);c=rampc(&AIR,.25f+.55f*sw+.15f*(1-d/AR),x,y);if(duct&&d>=AR&&fabsf(dx+6*sinf(y*.05f))>18)c=rampc(&ALV,.55f,x,y);}
  else if(d<AR+9){float e=(d-AR)/9;c=rampc(&ALV,.75f-.4f*e+.08f*noi(x*.2f,y*.2f,62),x,y);}
  else if(best<0){float e=-best;c=rampc(&AIR,.15f+.3f*fbm(x*.04f,y*.04f,63)*(e>6),x,y);if(e<7)c=rampc(&ALV,.65f-.05f*e,x,y);}
  else{c=rampc(&TIS,.22f+.25f*fbm(x*.05f,y*.05f,64),x,y);}
  // capillary ring under the sac
  float a=atan2f(dy,dx);if(a>.05f&&a<PI-.05f&&fabsf(d-(AR+20))<10){float e=fabsf(d-(AR+20))/10;c=e>.8f?rampc(&WAL,.5f,x,y):rampc(&PLS,.5f+.3f*(1-e),x,y);}
  put(x,y,c);}
 // red cells along the capillary
 for(int i=0;i<9;i++){float s=fmodf(i/9.f+u*.18f,1);float a=ang_of(1-s);rbc(AX+cosf(a)*(AR+20),AY+sinf(a)*(AR+20),1.3f+.3f*sinf(i+u),.62f);}
 zclear();
 // nitrogen: out of the blood, across the wall, up the airway
 for(int i=0;i<34;i++){float b=hf(i,1,71)*2.8f-.3f,q=(u-b)/1.9f;if(q<0)continue;float a=ang_of(hf(i,2,71));float x0=AX+cosf(a)*(AR+20),y0=AY+sinf(a)*(AR+20);float x1=AX+cosf(a)*(AR-14),y1=AY+sinf(a)*(AR-14);float x,y;
  if(q<.35f){float k=ss(0,.35f,q);x=mixf(x0,x1,k);y=mixf(y0,y1,k);}else{float k=(q-.35f)/.65f;x=mixf(x1,AX+(hf(i,3,71)-.5f)*24,ss(0,.6f,k));y=mixf(y1,AY-AR-30-k*60,k*k*.8f+k*.2f);}
  if(y<34)continue;mol(x,y,u*2+i,2.6f,&N2R,0);}
 // oxygen: coming in the other way
 for(int i=0;i<10;i++){float b=hf(i,1,72)*3,q=(u-b)/1.5f;if(q<0||q>1)continue;float a=ang_of(hf(i,2,72));float x=mixf(AX+(hf(i,3,72)-.5f)*24,AX+cosf(a)*(AR+20),ss(0,1,q)),y=mixf(60,AY+sinf(a)*(AR+20),q);if(q>.93f)continue;mol(x,y,u*3+i,2.4f,&O2R,6);}
 zflush();
 if(u>.4f&&u<1.9f)label(170,330,"YOUR BLOOD",AX+cosf(.9f)*(AR+20),AY+sinf(.9f)*(AR+20),u-.4f);
 if(u>2.0f)label(172,96,"THE EXHAUST",AX+14,90,u-2.0f);
 hud("SECONDS",u,f,"BODY NITROGEN",mixf(.8f,.2f,ss(.5f,3.4f,u)),&ICE,0,0);
 wipe(1-ss(0,.2f,u),0x05060f);wipe(ss(3.4f,3.6f,u),0x05060f);}
// ---------- scene 6: prebreathe in the airlock
static void airlock(float o,int f){float u=o-20.2f;
#pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){float dx=x-135,dy=(y-196)*1.0f,r=hypotf(dx,dy)+1e-3f,a=atan2f(dy,dx);uint32_t c;
  if(r<44){float d=r/44;c=rampc(&HULL,.55f-.25f*d+(d>.9f?.25f:0)+(fabsf(dx)<3&&fabsf(dy)<20?.3f:0),x,y);if(fabsf(r-30)<1.2f)c=0x1e2236;if(hypotf(dx+18,dy)<4)c=0xfdbb4a;}
  else{float z=1800/r;float ring=fmodf(z+u*2,40)/40;float pan=fmodf((a+PI)/(2*PI)*16,1);float v=.30f+.28f*(1-44/r)+.18f*(ring<.08f)+.06f*(pan<.06f?-1:0)-.1f*(ring>.92f);
   float lit=fabsf(remainderf(a+PI/2,PI/2))<.06f;c=rampc(&HULL,v,x,y);if(lit&&ring>.15f&&ring<.85f)c=mixc(0xfff0b0,c,clampf(44/r,0,.6f));
   if(r<150&&((int)((a+PI)*4/PI))==5&&ring>.3f&&ring<.6f&&pan>.3f&&pan<.7f)c=(f/8+(int)z)&1?0x34ac48:0x0d4a24;}
  put(x,y,c);}
 // astronaut exercising
 Astro A={135,248+7*sinf(u*5.2f),1.85f,0,.55f+.35f*(sinf(u*2.6f)>0),0,u*1.4f};
 {float hx=-10,hy=300,ax=A.x-16,ay=A.y+8;for(int i=0;i<140;i++){float s=i/139.f;float X=mixf(hx,ax,s),Y=mixf(hy,ay,s)+30*sinf(s*PI);for(int w=-2;w<=2;w++)put(X,Y+w,abs(w)==2?0x0d0c1c:(i/5)&1?0x3a78d8:0x74cdf6);}}
 astro(A);blit(0,0,f);
 // nitrogen leaving the suit and fading out
 zclear();for(int i=0;i<14;i++){float b=hf(i,1,81)*3.4f,q=(u-b)/1.4f;if(q<0||q>1)continue;float sd=i&1?1:-1;float x=A.x+sd*(30+12*hf(i,2,81))+q*sd*40*hf(i,3,81),y=A.y+10-q*130;if(q>.85f&&(f&1))continue;mol(x,y,u*2+i,2.4f,&N2R,0);}zflush();
 int hrs=clampf(u*1.4f,0,4);char b[24];sprintf(b,"HOUR %d OF 4",hrs<4?hrs+1:4);
 if(u<3.75f)hud("PREBREATHE",u,f,"BODY NITROGEN",mixf(.8f,.1f,ss(.2f,3.4f,u)),&ICE,b,0xa4e6fb);
 else{int n=clampf((u-3.75f)/1.2f,0,1)*140;sprintf(b,"%d",n);panel(8,34,150,92);stamp("SPACEWALKS",u-3.75f,f);text(14,54,b,3,0xffffff);text(76,58,"BENDS 0",1,0xbcf58a);}
 if(u>.4f&&u<2.0f)label(14,338,"PURE O2",44,312,u-.4f);
 wipe(1-ss(0,.2f,u),0x05060f);wipe(ss(5.3f,5.5f,u),0x05060f);}
// ---------- scene 7: back out, over Earth
static void finale(float o,int f){float u=o-25.7f;
#pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){uint32_t c;if(!earthpx(x,y,135,660,380,o+u*.3f,&c))c=spacepx(x,y,o);put(x,y,c);}
 Astro A={160,180+4*sinf(o*1.2f),1.15f,-.25f+.05f*u,.3f,0,o*.6f};astro(A);blit(0,0,f);
 if(u>.6f)label(30,300,"YOU",102,318,u-.6f);
 wipe(1-ss(0,.2f,u),0x05060f);}
int main(int c,char**v){int a=c>1?atoi(v[1]):0,b=c>2?atoi(v[2]):NF,st=c>3?atoi(v[3]):1;for(int f=a;f<b;f+=st){float o=f/(float)FPS+.0005f;
 if(o<4.0f)scene1(o,f);else if(o<16.6f)vessel(o,f);else if(o<20.2f)lung(o,f);else if(o<25.7f)airlock(o,f);else finale(o,f);
 if(o<2.05f){ctext(44,"SKIP ONE STEP AND",2,0xffffff);ctext(65,"YOUR BLOOD FIZZES",2,0xffdd74);}
 cap("STATION AIR 14.7 PSI","SPACESUIT 4.3 PSI",0xa4e6fb,o,.75f,2.3f);
 cap("UNDER A THIRD OF","THE SQUEEZE",0xffdd74,o,2.35f,3.95f);
 cap("AIR IS MOSTLY","NITROGEN. IT SOAKS IN",0xa4e6fb,o,4.05f,5.85f);
 cap("YOUR BODY DOESN'T","EVEN USE IT",0xffdd74,o,5.9f,7.65f);
 cap("DROP THE PRESSURE","AND IT FIZZES OUT",0x9ed6fa,o,7.7f,9.4f);
 cap("BUBBLES IN YOUR BLOOD","AND YOUR JOINTS",0xff7a5a,o,9.45f,11.2f);
 cap("THEY BLOCK THE PIPES","THIS IS THE BENDS",0xff7a5a,o,11.25f,13.0f);
 cap("SO SQUEEZE IT BACK UP","AND BREATHE PURE O2",0xbcf58a,o,13.05f,14.8f);
 cap("THE BUBBLES SHRINK","AND SOAK BACK IN",0xa4e6fb,o,14.85f,16.55f);
 cap("YOUR BLOOD TAXIS IT","UP TO YOUR LUNGS",0xffb48a,o,16.65f,18.4f);
 cap("AND YOU JUST","BREATHE IT OUT",0xa4e6fb,o,18.45f,20.15f);
 cap("SO REAL ASTRONAUTS","BREATHE PURE O2 FIRST",0xbcf58a,o,20.25f,22.0f);
 cap("FOR UP TO 4 HOURS","SOME EVEN WORK OUT",0xffdd74,o,22.05f,23.9f);
 cap("OVER 140 SPACEWALKS","ZERO BENDS REPORTED",0xbcf58a,o,23.95f,25.65f);
 cap("YOU'RE FULL OF","NITROGEN RIGHT NOW",0xffdd74,o,25.75f,29.5f);
 fwrite(fb,1,sizeof fb,stdout);}}
