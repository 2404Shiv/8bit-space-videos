#include "eng.h"
#include "astro.h"
#define FPS 30
#define DUR 44
static const Ramp MARS={8,{0x14080f,0x36121a,0x65241f,0x964027,0xc26238,0xdf8b55,0xf0b984,0xfde4bd}};
static const Ramp EPI={7,{0x2a0f33,0x54204e,0x8a3a6b,0xb9608a,0xdb8fa8,0xf2bfc6,0xffe6e2}};
static const Ramp DER={7,{0x3a1026,0x6b2036,0xa03c4a,0xc96863,0xe59a86,0xf6c8ae,0xffeed9}};
static const Ramp FAT={7,{0x4a2018,0x8a4a20,0xc4862e,0xe6b448,0xf6d672,0xfdefa6,0xfffbe0}};
static const Ramp MUS={7,{0x24061a,0x4c0f24,0x7e1a2e,0xab3038,0xcf5248,0xe98468,0xf9bc9a}};
static const Ramp BLD={6,{0x2a0514,0x64101f,0x9e1c26,0xd23a30,0xf06a4c,0xffb08a}};
static const Ramp CYT={8,{0x04121f,0x08243a,0x0e3c56,0x165a72,0x2a7f8e,0x52a8a6,0x92d2c2,0xd6f5e4}};
static const Ramp NUC={8,{0x120a2c,0x241250,0x3f1f7a,0x6234a4,0x8a55c8,0xb383e2,0xd8b6f4,0xf6e8ff}};
static const Ramp MIT={7,{0x3a0f1c,0x7a2420,0xb94a24,0xe87a30,0xf9aa4a,0xfdd584,0xfff4cc}};
static const Ramp GRN={7,{0x062414,0x0d4a24,0x187a36,0x34ac48,0x74d85c,0xbcf58a,0xf4ffd6}};
static const Ramp VIO={7,{0x1e0a3a,0x43186e,0x742c9e,0xa84cc6,0xd47ee0,0xf0b6f0,0xffe8fc}};
static const Ramp PNK={7,{0x3a0a2a,0x74184a,0xb02e66,0xdc5684,0xf58aa6,0xffbeca,0xffecef}};
static const Ramp BLU={7,{0x0a1240,0x15286e,0x2448a4,0x3a74d2,0x62a4ee,0x9ed0fa,0xe4f6ff}};
static const Ramp RED={7,{0x360a14,0x6e141e,0xac2426,0xdc4432,0xf57a50,0xffb48a,0xffead8}};
static const Ramp AUR={7,{0x3a1c0a,0x744010,0xb0701a,0xdea02a,0xf8cc4a,0xffea8c,0xfffbdc}};
static const Ramp IVO={7,{0x2c2a4a,0x54547e,0x8284ac,0xaeb2d0,0xd4d8ea,0xeff2fa,0xffffff}};
static const Ramp PEA={7,{0x3e2036,0x744052,0xab6a6c,0xd69a86,0xf0c4a6,0xfde4ca,0xfffaf0}};
static const Ramp CHAR={5,{0x0a080e,0x1c161e,0x352a30,0x5a4440,0x8a6450}};
static uint32_t mixc(uint32_t a,uint32_t b,float t){t=clampf(t,0,1);int r=0;for(int s=0;s<24;s+=8)r|=(int)mixf((a>>s)&255,(b>>s)&255,t)<<s;return r;}
static inline uint32_t getp(int x,int y){return (fb[y][x][0]<<16)|(fb[y][x][1]<<8)|fb[y][x][2];}
static inline void tint(int x,int y,uint32_t c,float a){if(x<0||y<0||x>=W||y>=H||a<=0)return;put(x,y,mixc(getp(x,y),c,a));}
static void glow(float cx,float cy,float r,uint32_t c,float a){for(int y=cy-r;y<=cy+r;y++)for(int x=cx-r;x<=cx+r;x++){float d=hypotf(x-cx,y-cy)/r;if(d<1){float g=(1-d)*(1-d)*a;g=floorf(g*6+(bay[y&3][x&3]+.5f)/16)/6;tint(x,y,c,g);}}}
static void zoomfb(float cx,float cy,float k){static uint8_t s[H][W][3];memcpy(s,fb,sizeof fb);for(int y=0;y<H;y++)for(int x=0;x<W;x++){int X=clampf(cx+(x-135)/k+(135-cx)*0,0,W-1),Y=clampf(cy+(y-235)/k,0,H-1);memcpy(fb[y][x],s[Y][X],3);}}
static float ez(float a,float b,float t){return ss(a,b,t);}
static void two(const char*a,const char*b,uint32_t c,float t,float s,float e){}
static void cap(const char*a,const char*b,uint32_t c,float t,float s,float e){if(t<s||t>=e)return;float k=(t-s)*1.6f;int o=t-s<.10f?3:0;typed(374+o,a,2,0xffffff,k);typed(395+o,b,2,c,k-strlen(a)/32.f);}
static void panel(int x0,int y0,int x1,int y1){for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++)if((x>x0&&x<x1-1)||(y>y0&&y<y1-1))tint(x,y,0x05060f,.72f);}
static void hud(const char*st,float ts,int f,const char*l,float v,const Ramp*R,int br){panel(8,34,l?130:22+30+(int)strlen(st)*6,br>=0?84:l?72:52);stamp(st,ts,f);if(l)bar(14,52,104,l,v,R);if(br>=0){char b[24];sprintf(b,"DNA BREAKS %d",br);text(14,73,b,1,br?0xff7a5a:0xbcf58a);}}
static void label(int lx,int ly,const char*s,float x,float y,float t){if(t<=0)return;callout(lx,ly,s,x,y,t);}
// ---------- z-buffered spheres
static float zb[H][W];static uint32_t cb[H][W];
static void zclear(void){for(int y=0;y<H;y++)for(int x=0;x<W;x++)zb[y][x]=-1e9f;}
static void ball(float cx,float cy,float cz,float r,const Ramp*R,float bias){for(int y=ceilf(cy-r);y<=cy+r;y++)for(int x=ceilf(cx-r);x<=cx+r;x++){if(x<0||y<0||x>=W||y>=H)continue;float dx=(x-cx)/r,dy=(y-cy)/r,q=1-dx*dx-dy*dy;if(q<0)continue;float nz=sqrtf(q),z=cz+nz*r;if(z<=zb[y][x])continue;zb[y][x]=z;
 float l=clampf(-.45f*dx-.6f*dy+.66f*nz,0,1);float v=.26f+.56f*l+bias+clampf(cz/260,-.22f,.1f);if(l>.965f)v+=.2f;cb[y][x]=rampc(R,v,x,y);}}
static void zflush(void){for(int y=0;y<H;y++)for(int x=0;x<W;x++){float z=zb[y][x],m=-1e9f;for(int k=0;k<4;k++){int X=x+(k==0)-(k==1),Y=y+(k==2)-(k==3);if(X>=0&&Y>=0&&X<W&&Y<H&&zb[Y][X]>m)m=zb[Y][X];}
 if(z<-1e8f){if(m>-1e8f)put(x,y,0x0a0718);}else put(x,y,m>z+6?mixc(cb[y][x],0x0a0718,.8f):cb[y][x]);}}
// ---------- opening & closing shot
static void space_(float t,int f,Astro A){
 float cx=165,cy=790,R=470;
#pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){float u=(x-cx)/R,v=(y-cy)/R,r2=u*u+v*v;
  if(r2<1){float z=sqrtf(1-r2),Ln=atan2f(u,z)+t*.012f,Lt=asinf(v);float w=fbm(Ln*5,Lt*7,3),n=fbm(Ln*13+w*3,Lt*17+w*3,9),q=fbm(Ln*40,Lt*52,13);float val=.30f+.75f*(w-.5f)+.55f*(n-.5f)+.30f*(q-.5f)+.16f;
   float cr=0;for(int k=0;k<2;k++){float s=k?26:11;float X=Ln*s,Y=Lt*s;int i=floorf(X),j=floorf(Y);if(hf(i,j,k+70)>.55f){float rr=.18f+.24f*hf(i,j,k+72),dx=X-i-.5f,dy=Y-j-.5f,d=hypotf(dx,dy)/rr;if(d<1)cr+=(dx+dy*1.2f)/rr*.22f-.06f;else if(d<1.25f)cr+=.10f;}}
   float li=clampf(.18f+1.15f*(-u*.5f-v*.55f+z*.25f),.05f,1.1f);put(x,y,rampc(&MARS,clampf((val+cr)*li*1.25f,0,1),x,y));}
  else{float d=(sqrtf(r2)-1)*R;if(d<9&&d<9*(1-(bay[y&3][x&3]/16.f)*.9f)){put(x,y,d<3?0xf0b984:0x964027);continue;}float n=fbm(x*.011f+t*.02f,y*.011f,3),m=fbm(x*.03f+9,y*.03f,17);float bd=expf(-powf((y*.8f+x*.5f-190)/95,2));put(x,y,rampc(&SPACE,clampf((n*.7f+m*.5f-.42f)*(.35f+1.3f*bd),0,1),x,y));
   int qx=x/8,qy=y/8;float h=hf(qx,qy,71);if(h<.2f+.2f*bd&&x==qx*8+hs(qx,qy,5)%8&&y==qy*8+hs(qx,qy,6)%8){float b=hf(qx,qy,8);put(x,y,b>.85f?0xffffff:b>.6f?0xffdd74:b>.4f?0xa4e6fb:0x6a62a8);}}}
 // tether
 float px_=A.x-20,py_=A.y+18;for(int i=0;i<260;i++){float s=i/259.f;float X=px_-s*150,Y=py_+60*sinf(s*2.6f)+10*sinf(s*7+t*.8f);put(X,Y-1,0x0d0c1c);put(X,Y,(i/4)&1?0xf2f7fb:0xb4c2d6);put(X,Y+1,0x5f6a94);put(X,Y+2,0x0d0c1c);}
 astro(A);blit(0,0,f);}
static void beam(float x0,float y0,float x1,float y1,float a,int f){float L=hypotf(x1-x0,y1-y0);int n=L;for(int i=0;i<=n;i++){float s=i/(float)n,x=mixf(x0,x1,s),y=mixf(y0,y1,s);for(int o=-5;o<=5;o++){float g=a*(o==0?1:abs(o)<2?.9f:.55f/abs(o));if(abs(o)>2&&hf(i/2,o,f/2)>.5f)continue;tint(x+o,y,abs(o)<2?0xffffff:abs(o)<4?0x74cdf6:0x3a78d8,g);}}}
static void scene1(float t,int f){Astro A={128,212+3*sinf(t*1.1f),1.5f,-.22f+.03f*t,.32f,0,t*.55f};if(t>1.2f){float k=expf(-(t-1.2f)*3);A.x-=5*(1-k);A.y+=5*(1-k);A.rot-=.10f*(1-k);}
 float c=cosf(A.rot),s=sinf(A.rot);float hx=A.x+(12*c-31*s)*A.s,hy=A.y+(12*s+31*c)*A.s;space_(t,f,A);
 float dx=.46f,dy=.888f;float k=(t-1.02f)/.18f;if(t>1.02f){float q=clampf(k,0,1),a=t<1.35f?1:expf(-(t-1.35f)*2.6f);if(a>.04f){beam(hx+dx*380,hy-dy*380,hx+dx*380*(1-q),hy-dy*380*(1-q),a,f);if(t>1.2f)beam(hx,hy,hx-dx*300*clampf((t-1.2f)/.15f,0,1),hy+dy*300*clampf((t-1.2f)/.15f,0,1),a,f);}}
 if(t>1.2f){float q=t-1.2f;for(int i=0;i<70;i++){float a=hf(i,1,2)*6.28f,sp=30+110*hf(i,2,2),l=.3f+.7f*hf(i,3,2);if(q<l){float e=1-expf(-q*4);int z=hf(i,4,2)>.5f?2:1;for(int u=0;u<z;u++)for(int v=0;v<z;v++)put(hx+cosf(a)*sp*e+u,hy+sinf(a)*sp*e+v,q/l<.3f?0xffffff:q/l<.6f?0xa4e6fb:0x3a78d8);}}
  glow(hx,hy,20+6*sinf(t*9),0x74cdf6,.9f);for(int y=-3;y<=3;y++)for(int x=-3;x<=3;x++){float d=hypotf(x,y);if(d<3.4f)put(hx+x,hy+y,d<2?0x1a0610:0xffffff);}}
 if(t>1.5f)brackets(hx,hy,(int)mixf(90,26,ez(1.5f,1.95f,t)),(f/5)&1?0xffffff:0xff5a4a);
 float z=ez(3.0f,4.6f,t);if(z>0)zoomfb(mixf(135,hx,ss(0,.6f,z)),mixf(235,hy,ss(0,.6f,z)),powf(11,z));
 if(t>1.7f&&t<3.05f)label(168,164,"DIRECT HIT",hx+4,hy-3,t-1.7f);
 //two("PIECE OF A DEAD STAR","NEAR LIGHT SPEED",0xa4e6fb,t,1.65f,3.05f);
 for(int y=0;y<H&&t>4.3f;y++)for(int x=0;x<W;x++)if(bay[y&3][x&3]<(t-4.3f)*56)put(x,y,0xffffff);}
// ---------- suit + tissue cutaway, camera chasing the particle
typedef struct{float f1,f2,cx,cy;int id;}Vor;
static Vor vor(float x,float y,float sx,float sy,int s){Vor v={1e9f,1e9f,0,0,0};float X=x/sx,Y=y/sy;int i=floorf(X),j=floorf(Y);for(int b=-1;b<2;b++)for(int a=-1;a<2;a++){float px_=i+a+.5f+.72f*(hf(i+a,j+b,s)-.5f),py_=j+b+.5f+.72f*(hf(i+a,j+b,s+1)-.5f);float d=hypotf((X-px_)*sx,(Y-py_)*sy);if(d<v.f1){v.f2=v.f1;v.f1=d;v.cx=px_*sx;v.cy=py_*sy;v.id=hs(i+a,j+b,s)&0xffff;}else if(d<v.f2)v.f2=d;}return v;}
static uint32_t tissue(float x,float y,int px_,int py_,float t,float hurt){
 float w=8*sinf(x*.035f)+5*sinf(x*.081f+2);const Ramp*R=&SPACE;float v=0;
 if(y<60)return rampc(&SPACE,.1f,px_,py_);
 if(y<132){float a=sinf((x+y)*.55f)*sinf((x-y)*.55f);v=.62f+.16f*a+(y<64?.3f:0)-(y>126?.25f:0)+.1f*(noi(x*.05f,y*.05f,4)-.5f);return rampc(&IVO,v,px_,py_);}
 if(y<196){float q=(y-132)/9.2f;int k=q;float e=q-k;float wv=.12f*sinf(x*.12f+k*2);if(e+wv>.34f)return rampc(&SPACE,.12f,px_,py_);v=.45f+.5f*powf(fabsf(sinf(x*.045f+k*1.7f+t*.4f)),6)+.2f*(e<.12f);return rampc(&IVO,v,px_,py_);}
 if(y<250){float cx=fmodf(x+4000,30)-15,cy=y-226,d=hypotf(cx,cy);if(d<11){if(d>8.6f)return rampc(&BLU,.3f+.5f*(-cy/11*.5f+.5f),px_,py_);float n=noi(x*.2f+t*3,y*.2f,8);return rampc(&BLU,.55f+.3f*n+(d<3?.1f:0),px_,py_);}v=.42f+.16f*((int)(x*.5f)&1)+.15f*(noi(x*.2f,y*.2f,5)-.5f);return rampc(&ORNG,v,px_,py_);}
 float yy=y+w*.5f;if(yy<268)return rampc(&SPACE,.0f,px_,py_);
 if(yy<290){float q=(yy-268)/4.4f+.5f*noi(x*.08f,y*.02f,9);float e=q-floorf(q);v=.55f+.35f*e-(e<.2f?.35f:0)+.15f*(hf((int)(x/13+floorf(q)*.5f),(int)q,3)-.5f);return rampc(&DER,v,px_,py_);}
 float jn=392+16*sinf(x*.07f)+7*sinf(x*.15f+1);
 if(yy<jn){float s=mixf(27,18,(yy-290)/100);Vor o=vor(x,yy,24,s,21);float e=o.f2-o.f1;if(e<2.2f)return rampc(&EPI,.12f,px_,py_);float d=hypotf(x-o.cx,(yy-o.cy)*1.2f);if(d<5.2f){v=.22f+.12f*(-(x-o.cx)-(yy-o.cy))/5;return rampc(&NUC,v+.15f,px_,py_);}
  float dep=(yy-290)/100;v=.72f-.25f*dep+.012f*fminf(e,14)+.10f*(hf(o.id,1,1)-.5f)-.012f*(yy-o.cy)+.10f*(noi(x*.35f,y*.35f,6)-.5f);return rampc(&EPI,v,px_,py_);}
 float vy=470+14*sinf(x*.028f+1),vd=fabsf(yy-vy);
 if(yy<590){if(vd<24){if(vd>20)return rampc(&DER,.88f-.1f*((int)(x/14)&1),px_,py_);float X=x-t*46;Vor o=vor(X,yy,21,15,31);float d=hypotf((X-o.cx)/8.6f,(yy-o.cy)/5.8f);if(d<1){v=.72f-.5f*(1-d)*(1-d)*1.1f-.25f*d*((yy-o.cy)/5.8f)-(d>.86f?.25f:0);return rampc(&BLD,v,px_,py_);}return rampc(&BLD,.16f+.12f*noi(X*.1f,y*.1f,7),px_,py_);}
  float a=fbm(x*.012f,yy*.022f,12)*7;float s1=fabsf(sinf(yy*.17f+a*1.6f+x*.03f)),s2=fabsf(sinf(yy*.09f-x*.10f+a*1.3f));v=.30f+.42f*powf(s1,1.5f)+.22f*powf(s2,5);Vor o=vor(x,yy,70,46,41);float d=hypotf((x-o.cx)/14,(yy-o.cy)/3.6f);if(d<1)return rampc(&NUC,.62f-.3f*d,px_,py_);return rampc(&DER,v,px_,py_);}
 if(yy<742+8*sinf(x*.05f)){Vor o=vor(x,yy,58,50,51);float e=o.f2-o.f1;if(e<3)return rampc(&FAT,.12f,px_,py_);v=.50f+.35f*ss(26,0,o.f1)-.004f*(yy-o.cy)*2+ (hypotf(x-o.cx+9,yy-o.cy+10)<6?.28f:0)-(e<6?.12f:0);if(e<10&&hypotf(x-o.cx-15,yy-o.cy-12)<5)return rampc(&NUC,.5f,px_,py_);return rampc(&FAT,v,px_,py_);}
 {float by=yy+7*sinf(x*.02f);float q=by/34;float e=q-floorf(q);if(e<.07f)return rampc(&MUS,.08f,px_,py_);float rnd=sinf(e*PI);float st=fmodf(x+floorf(q)*7+3*rnd,7.f);v=.22f+.50f*rnd-(st<2.2f?.20f:0)+(st>5.5f?.08f:0)+(e<.3f&&e>.16f?.12f:0);int nx=floorf((x+floorf(q)*37)/88);float d=hypotf((x+floorf(q)*37-nx*88-44)/11,(e-.16f)*34/3.2f);if(d<1)return rampc(&NUC,.66f-.3f*d,px_,py_);return rampc(&MUS,v,px_,py_);}
}
static void scene2(float t,int f){float u=t-4.6f;static const float K[][2]={{0,-60},{.5f,70},{1.7f,250},{3.1f,420},{4.7f,650},{6.4f,900}};float tip=900;for(int i=1;i<6;i++)if(u<K[i][0]){tip=mixf(K[i-1][1],K[i][1],(u-K[i-1][0])/(K[i][0]-K[i-1][0]));break;}
 float cam=fmaxf(tip-215,-40);float sl=-.20f,x0=196;
#pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){float Y=y+cam,rx=x0+sl*Y,d=fabsf(x-rx+2.5f*(noi(Y*.08f,3,6)-.5f));float X=x,push=0;if(Y<tip){push=10*expf(-d/9)*ss(0,30,tip-Y);X+=(x>rx?-1:1)*push*.8f;}
  uint32_t c=tissue(X,Y,x,y,t,0);if(Y<tip){float a=expf(-(tip-Y)/230)*.75f+.25f;float hw=2.6f+1.3f*noi(Y*.3f,1,8);if(d<hw)c=d<hw*.4f?mixc(0x3a0f2a,0xffffff,expf(-(tip-Y)/70)):mixc(0x5a1435,0xa4e6fb,a);else{float g=a*expf(-(d-hw)/11);g=floorf(g*5+(bay[y&3][x&3]+.5f)/16)/5;c=mixc(c,0x4aa6ee,g*.85f);}}put(x,y,c);}
 // delta rays
 for(int i=0;i<46;i++){float Y0=-20+i*21+9*hf(i,1,6);if(Y0>tip)continue;float age=tip-Y0;float len=clampf(age*.35f,0,24+34*hf(i,2,6));float a=(hf(i,3,6)>.5f?0:PI)+ (hf(i,4,6)-.5f)*1.5f,x=x0+sl*Y0,y=Y0;float br=expf(-age/170);for(int k=0;k<len;k++){a+=(hf(i,k/4,7)-.5f)*.75f;x+=cosf(a);y+=sinf(a);if((k&3)==3&&br<.5f)continue;tint(x,y-cam,br>.4f?0xeafcff:0x74cdf6,.35f+.65f*br);if(k>len-3&&br>.2f)for(int o=0;o<2;o++)tint(x+o,y-cam+1,0xffffff,br);}}
 {float ty=tip-cam,tx=x0+sl*tip;glow(tx,ty,30+4*sinf(f*1.7f),0x4aa6ee,1);glow(tx,ty,14,0xffffff,1.3f);for(int y=-4;y<=4;y++)for(int x=-4;x<=4;x++)if(x*x+y*y<18)put(tx+x,ty+y,x*x+y*y<9?0xffffff:0xcdf5fd);
  for(int i=0;i<22;i++){float s=fmodf(hf(i,1,9)+f*.11f,1),a=-PI/2+(hf(i,(int)(hf(i,1,9)+f*.11f),9)-.5f)*2.6f;put(tx+cosf(a)*s*44,ty+sinf(a)*s*52,s<.5f?0xffffff:0x74cdf6);}}
#define LAY(Y,s,lx,tt) {float yy=(Y)-cam;if(t<10.3f&&yy>108&&yy<350&&tip>(Y)-120)label(lx,yy-22,s,mixf(lx+30,x0+sl*(Y),.45f),yy,(tip-(Y)+120)/160.f);}
 LAY(98,"SPACESUIT",20,0) LAY(170,"FOIL",14,0) LAY(330,"SKIN",14,0) LAY(470,"BLOOD",10,0) LAY(660,"FAT",10,0) LAY(830,"MUSCLE",10,0)
 hud("SLOW",u,f,0,0,0,-1);
 two("THE SUIT DOES","ALMOST NOTHING",0xffdd74,t,5.0f,7.4f);two("IT RIPS ELECTRONS","OFF YOUR ATOMS",0xa4e6fb,t,7.7f,10.6f);
 float z=ez(10.35f,11,t);if(z>0)zoomfb(mixf(135,x0+sl*tip,z),mixf(235,tip-cam,z),powf(9,z));}
// ---------- whole cell
static const float NX=140,NY=236,RN=66;
static void cellv(float t,int f,float foci,float tipk,float trail,float fade){
 static float M[13][5];static int in=0;if(!in){in=1;int n=0;for(int i=0;i<400&&n<13;i++){float a=hf(i,1,4)*6.28f,r=86+30*hf(i,2,4);float x=NX+cosf(a)*r,y=NY+sinf(a)*r*1.12f;int ok=1;for(int j=0;j<n;j++)if(hypotf(M[j][0]-x,M[j][1]-y)<36)ok=0;if(!ok)continue;M[n][0]=x;M[n][1]=y;M[n][2]=hf(i,3,4)*PI;M[n][3]=9+6*hf(i,4,4);M[n][4]=6+1.6f*hf(i,5,4);n++;}for(;n<13;n++)M[n][0]=-999;}
#pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){float dx=x-NX,dy=(y-NY)/1.12f,r=hypotf(dx,dy),a=atan2f(dy,dx);float Rm=126*(1+.10f*(noi(cosf(a)*1.6f+5+t*.12f,sinf(a)*1.6f+5,4)-.5f)*2);uint32_t c;
  if(r>Rm){float d=r-Rm;if(d<3)c=rampc(&CYT,.92f-.1f*d,x,y);else if(d<13){c=rampc(&NUC,.06f+.10f*noi(x*.1f,y*.1f+t*.2f,3),x,y);}else{float e=d-13;float n=fbm(x*.03f,y*.03f,8);c=rampc(&CYT,e<3?.55f:.14f+.18f*n+(noi(x*.16f,y*.16f,12)>.74f?.12f:0),x,y);}put(x,y,c);continue;}
  float n=fbm(x*.028f+t*.03f,y*.028f,8),v=.30f+.34f*(n-.5f)+.16f*(r/Rm)+.05f*(noi(x*.4f,y*.4f,3)-.5f);if(Rm-r<4)v=.78f;else if(Rm-r<7)v=.2f;c=rampc(&CYT,v,x,y);
  if(r>RN+3&&r<RN+31){float q=(r-RN-3)/5.6f+1.5f*fbm(cosf(a)*3+4,sinf(a)*3+4,21);float e=q-floorf(q);float m=noi(cosf(a)*2.2f+9,sinf(a)*2.2f+9,22);if(m>.36f&&e<.46f){c=rampc(&PNK,.30f+.45f*sinf(e/.46f*PI)+.1f*(hf(x/2,y/2,3)>.8f),x,y);}}
  for(int i=0;i<13;i++){float mx=M[i][0]+3*sinf(t*.6f+i),my=M[i][1]+3*cosf(t*.5f+i*2),ca=cosf(M[i][2]+.15f*sinf(t*.7f+i)),sa=sinf(M[i][2]+.15f*sinf(t*.7f+i));float u=(x-mx)*ca+(y-my)*sa,w=-(x-mx)*sa+(y-my)*ca,k=clampf(u,-M[i][3],M[i][3]);float d=hypotf(u-k,w)/M[i][4];if(d<1.18f){if(d>1)c=0x0a0718;else if(d>.80f)c=rampc(&MIT,.62f-.25f*w/M[i][4],x,y);else{float cr=sinf(u*1.05f+1.6f*(w>0));c=rampc(&MIT,cr>.15f?.78f-.12f*w/M[i][4]:.26f,x,y);}}}
  for(int i=0;i<16;i++){float aa=hf(i,1,14)*6.28f+t*.02f*(i&1?1:-1),rr=78+40*hf(i,2,14);float vx_=NX+cosf(aa)*rr,vy_=NY+sinf(aa)*rr*1.1f,R=2.5f+3*hf(i,3,14);float d=hypotf(x-vx_,y-vy_)/R;if(d<1)c=rampc(i%3?&BLU:&GRN,.45f+.3f*(-(x-vx_)-(y-vy_))/R*.7f+(d>.75f?-.2f:.1f),x,y);}
  if(r<RN+3){if(r>RN-2){int po=((int)((a+PI)*14))%3==0;c=po?0x241250:rampc(&NUC,r>RN+1?.35f:.86f,x,y);}
   else{float z=sqrtf(1-(r/RN)*(r/RN));float w1=fbm(x*.045f+3,y*.045f+t*.05f,30)*4;float q=1-fabsf(2*noi(x*.075f+w1,y*.075f+w1*.7f,31)-1),q2=1-fabsf(2*noi(x*.14f-w1,y*.14f+w1,33)-1);v=.14f+.16f*z+.34f*powf(q,4)+.18f*powf(q2,5);float nd=hypotf(x-NX+21,y-NY-24)/15;if(nd<1)v=.52f+.18f*noi(x*.3f,y*.3f,5)+.12f*(1-nd);c=rampc(&NUC,v,x,y);}}
  put(x,y,c);}
 // particle track
 float dx=-.24f,dy=.97f;float s1=-330+tipk*640;if(trail>.02f)for(float s=-330;s<s1;s+=.5f){float X=NX+dx*s,Y=NY+dy*s,g=trail*(.35f+.65f*expf(-(s1-s)/90));for(int o=-7;o<=7;o++){float k=abs(o)<1?1:abs(o)<3?.7f:.45f*(hf((int)s,o,2)>.6f);tint(X+o,Y,abs(o)<1?0xffffff:abs(o)<3?0xa4e6fb:0x3a78d8,k*g*.6f);}}
 if(tipk>0&&tipk<1){float X=NX+dx*s1,Y=NY+dy*s1;glow(X,Y,26,0x4aa6ee,1);glow(X,Y,12,0xffffff,1.4f);}
 float FX[]={NX+7,NX-4,NX-10},FY[]={NY-34,NY+14,NY+40};
 for(int i=0;i<3;i++){float k=clampf(foci*3.2f-i*1.0f-(i==1?-.4f:0),0,1);if(fade>0)k*=1-ss(i*.28f,i*.28f+.3f,fade);if(k>0){float p=.85f+.15f*sinf(t*7+i*2);glow(FX[i],FY[i],27*k,0x34ac48,2.0f*p);glow(FX[i],FY[i],14*k,0xbcf58a,2.4f*p);if(k>.6f)for(int a=-1;a<2;a++)for(int b=-1;b<2;b++)put(FX[i]+a,FY[i]+b,0xf4ffd6);}}}
static void scene3(float t,int f){float u=t-11;float tk=u<.5f?0:clampf((u-.5f)/1.9f,0,1);float tr=u<2.4f?1:expf(-(u-2.4f)*1.1f);cellv(t,f,ss(3.0f,4.6f,u),tk,tr,0);
 // hydroxyl radicals
 for(int i=0;i<60;i++){float s0=-60+120*hf(i,1,16);float born=.5f+1.9f*((s0+330)/640);float q=u-born;if(q<0||q>2.6f)continue;float a=hf(i,2,16)*6.28f,sp=(16+34*hf(i,3,16))*(1-expf(-q*1.3f));float X=NX-.24f*s0+cosf(a)*sp+3*sinf(q*6+i),Y=NY+.97f*s0+sinf(a)*sp+3*cosf(q*5+i);if(q>2.1f&&(f&1))continue;for(int b=-2;b<=2;b++)for(int c=-2;c<=2;c++)if(b*b+c*c<6)put(X+c,Y+b,b+c<-1?0xffb48a:0xdc4432);put(X+3,Y-2,0xffffff);put(X+4,Y-2,0xffffff);put(X+3,Y-3,0xffffff);put(X+4,Y-3,0xffffff);}
 float hp=1-.55f*ss(1.2f,3.2f,u);int br=u>1.2f?u>1.45f?u>1.6f?3:2:1:0;
 float z=ez(4.95f,5.5f,u);if(z>0)zoomfb(mixf(135,NX-4,z),mixf(235,NY+14,z),powf(9,z));
 hud(u<2.8f?"SLOW":"SECONDS",u<2.8f?u+1:u-2.8f,f,"CELL HP",hp,hp<.6f?&ORNG:&GRN,br);
 if(u<4.9f){if(u<3.4f){label(14,116,"POWERHOUSE OF THE CELL",50,190,u-.2f);}
  if(u>3.6f)label(176,140,"SOS SIGNAL",NX+9,NY-36,u-3.6f);}
 two("STRAIGHT THROUGH","THE NUCLEUS",0xa4e6fb,t,11.4f,13.7f);two("ALARM PROTEINS LIGHT","UP EACH DNA BREAK",0xbcf58a,t,13.95f,16.0f);}
// ---------- DNA
static const Ramp*BR[4]={&GRN,&RED,&AUR,&BLU};
typedef struct{float ox,oy,rot,py;}Seg;
static void xf(Seg g,float x,float y,float*X,float*Y){float c=cosf(g.rot),s=sinf(g.rot),dy=y-g.py;*X=135+g.ox+x*c-dy*s;*Y=226+g.oy+g.py+x*s+dy*c;}
#define RISE 13.f
#define DR 35.f
static void strand(Seg g,float i0,float i1,int which,float spin,float heat){for(float i=i0;i<=i1+.001f;i+=.11f){float ph=i*.5984f+spin+(which?2.35f:0);float X,Y;xf(g,DR*cosf(ph),i*RISE,&X,&Y);float b=.05f*(fabsf(sinf(i*PI))<.35f);ball(X,Y,DR*sinf(ph),6.4f,which?&PEA:&IVO,b+heat*expf(-powf(i-(-14+28*heat),2)/6)*0);}}
static void rung(Seg g,int i,float spin,int ch,float grow){int b=hs(i,7,3)&3,b2=b^1;float p1=i*.5984f+spin,p2=p1+2.35f;float x1=DR*cosf(p1),z1=DR*sinf(p1),x2=DR*cosf(p2),z2=DR*sinf(p2);for(int k=1;k<=11;k++){float s=k/12.f;if(ch==2&&(s>.38f))continue;if(ch==3&&(s<.62f))continue;if(grow<1&&fabsf(s-.5f)<.5f*(1-grow))continue;float X,Y;xf(g,mixf(x1,x2,s),i*RISE,&X,&Y);ball(X,Y,mixf(z1,z2,s),fabsf(s-.5f)<.05f?2.6f:4.0f,ch?&CHAR:s<.5f?BR[b]:BR[b2],.05f);}}
static void blob(float cx,float cy,float cz,float sx,float sy,float sz,int n,float br,const Ramp*R,int seed,float t,float mouth){for(int i=0;i<n;i++){float z=1-2*(i+.5f)/n,a=i*2.39996f,q=sqrtf(1-z*z);float X=q*cosf(a),Y=z,Z=q*sinf(a);if(mouth>0&&X<-.05f&&fabsf(Y)<mouth*(-X))continue;float rr=.72f+.34f*hf(i,seed,1)+.04f*sinf(t*3+i);ball(cx+X*sx*rr,cy+Y*sy*rr,cz+Z*sz*rr,br*(.75f+.5f*hf(i,seed,2)),R,.06f*(hf(i,seed,3)-.5f));}}
static void ring(Seg g,float i,float spin,const Ramp*A,const Ramp*B,float t){for(int k=0;k<30;k++){float a=k/30.f*2*PI+spin*.4f;float h=(k%3-1)*9.f,rr=DR+17+3*sinf(k*2.1f+t*2);float X,Y;xf(g,rr*cosf(a),i*RISE+h,&X,&Y);ball(X,Y,rr*sinf(a),9.5f+2.5f*hf(k,1,41),k<15?A:B,0);}}
static void scene4(float t,int f){float u=t-16.5f;
#pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){float w=fbm(x*.012f+t*.03f,y*.012f,30)*4;float q=1-fabsf(2*noi(x*.018f+w,y*.018f+w*.7f-t*.03f,31)-1);float v=.05f+.20f*powf(q,3)+.10f*fbm(x*.02f,y*.02f+t*.05f,35);float d=hypotf(x-135,y-226)/250;v*=1.25f-.6f*d;put(x,y,rampc(&NUC,v,x,y));}
 for(int i=0;i<50;i++){float X=fmodf(hf(i,1,50)*290+t*(4+9*hf(i,2,50)),290)-10,Y=fmodf(hf(i,3,50)*500+20*sinf(t*.4f+i)+20,500);int r=1+(i%3);for(int b=0;b<=r;b++)for(int a=0;a<=r;a++)tint(X+a,Y+b,0x8a55c8,.45f);}
 float spin=t*.35f;
 float hit=u-1.0f;float gap=hit<0?0:30*(1-expf(-hit*5))+9*ss(0,2.5f,hit);float pull=ss(7.2f,8.8f,u);gap*=1-pull;float wob=(hit<0?0:1)*(1-pull);
 Seg up={wob*(-13+5*sinf(t*1.3f)),-gap,wob*(.17f+.05f*sinf(t*1.7f)),-2*RISE},dn={wob*(15+5*sinf(t*1.1f+2)),gap,wob*(-.19f+.05f*sinf(t*1.5f+1)),2*RISE};
 float cut=ss(9.6f,10.6f,u);int cutA=u>10.0f,cutB=u>10.7f;int fill=u<11.9f?0:clampf((u-11.9f)/.30f,0,6);float weld=clampf((u-14.3f)/.9f,0,1);
 zclear();
 float topEnd=hit<0?1.5f:cutA?-3.5f:-2.6f,botEnd=hit<0?1.5f:cutB?2.6f:1.6f;
 if(hit<0){strand(up,-19,19,0,spin,0);strand(up,-19,19,1,spin,0);for(int i=-18;i<=18;i++)rung(up,i,spin,0,1);}
 else{strand(up,-19,topEnd,0,spin,0);strand(up,-19,topEnd-(cutA?0:1.1f),1,spin,0);strand(dn,botEnd+(cutB?0:1.2f),19,0,spin,0);strand(dn,botEnd,19,1,spin,0);
  for(int i=-18;i<=-4;i++)rung(up,i,spin,0,1);for(int i=3;i<=18;i++)rung(dn,i,spin,0,1);if(!cutA)rung(up,-3,spin,2,1);if(!cutB)rung(dn,2,spin,3,1);
  Seg id={0,0,0,0};for(int k=0;k<6;k++){int i=-3+k;if(k<fill||(k==fill&&u>11.9f)){float g=clampf((u-11.9f)/.30f-k,0,1);if(g>0){Seg s=id;s.ox=(1-g)*60;rung(s,i,spin,0,1);}}}
  if(fill>0&&u>12.2f){strand(id,-3.5f,-3.5f+fill,0,spin,0);if(weld>0)strand(id,-3.6f,-3.6f+6.4f*weld,1,spin,0);}}
 // debris
 if(hit>0&&hit<2.6f)for(int i=0;i<16;i++){float a=hf(i,1,60)*6.28f,s=(40+90*hf(i,2,60))*(1-expf(-hit*1.6f));float r=(4.6f-1.5f*hf(i,3,60))*(1-hit/2.6f);if(r>.6f)ball(135+cosf(a)*s,226+sinf(a)*s+hit*6,30*sinf(a*3),r,BR[i&3],0);}
 // Ku rings
 float leave=ss(15.1f,16.4f,u);if(u>3.5f){float a=ss(3.6f,4.6f,u),b=ss(4.0f,5.0f,u);Seg s1=up,s2=dn;s1.ox+=(1-a)*170+leave*190;s2.ox-=(1-b)*170+leave*190;s1.oy-=(1-a)*30;ring(s1,-6.4f+(1-ss(4.6f,5.3f,u))*2.6f,spin,&VIO,&PNK,t);ring(s2,5.6f-(1-ss(5.0f,5.7f,u))*2.6f,spin,&PNK,&VIO,t);}
 // DNA-PKcs
 if(u>6.1f){float a=ss(6.2f,7.2f,u),w=ss(9.0f,9.6f,u);float sq=pull*8;float ox=(1-a)*190+w*34+leave*170;blob(135-94-ox,226-46+sq-gap*.3f,-14,42,46,34,64,13,&BLU,3,t,0);blob(135+94+ox,226+46-sq+gap*.3f,-14,42,46,34,64,13,&BLU,5,t,0);}
 // Artemis: snapping jaws
 float ax=0,ay=0;if(u>9.1f&&u<11.9f){float in=ss(9.1f,9.8f,u),mv=ss(10.15f,10.55f,u),o=ss(11.0f,11.7f,u);ax=135+52+(1-in)*150+o*150;ay=mixf(226-38,226+27,mv);float cl=fabsf(sinf((u-9.7f)*PI/.68f));blob(ax,ay,26,34,34,28,72,10,&RED,8,t,.25f+1.0f*cl);if((u>10&&u<10.5f)||(u>10.7f&&u<11.2f)){float q=u>10.7f?u-10.7f:u-10;float yy=u>10.7f?226+27:226-38;for(int i=0;i<8;i++)ball(135+10-q*70*hf(i,1,61),yy+(hf(i,2,61)-.5f)*60*q*2+q*q*120,40,3.4f*(1-q),&CHAR,.2f);}}
 // Polymerase
 float px_=0,py_=0;if(u>11.4f&&u<14.4f){float in=ss(11.4f,12,u),o=ss(13.8f,14.4f,u);px_=135-50-(1-in)*150-o*150;py_=mixf(226-39,226+26,clampf((u-11.9f)/1.8f,0,1));for(int i=0;i<76;i++){float z=1-2*(i+.5f)/76,a=i*2.39996f,q=sqrtf(1-z*z),X=q*cosf(a),Y=z,Z=q*sinf(a);if(X>.1f&&fabsf(Y)<.45f*X+.12f)continue;ball(px_+X*36,py_+Y*34,20+Z*28,9.5f+3*hf(i,3,1),&GRN,0);}}
 // Ligase
 float lx=0,ly=0;if(u>13.9f&&u<16.6f){float in=ss(13.9f,14.4f,u);lx=135+48+(1-in)*150+leave*170;ly=mixf(226-44,226+34,weld);for(int i=0;i<76;i++){float z=1-2*(i+.5f)/76,a=i*2.39996f,q=sqrtf(1-z*z),X=q*cosf(a),Y=z,Z=q*sinf(a);if(X<-.1f&&fabsf(Y)<.5f*-X+.1f)continue;ball(lx+X*34,ly+Y*30,22+Z*28,9+3*hf(i,3,1),&AUR,0);}}
 zflush();
 if(u>.72f&&u<1.35f){float q=clampf((u-.72f)/.28f,0,1);beam(290,-30,mixf(290,-20,q),mixf(-30,482,q),u<1.1f?1:1-(u-1.1f)*4,f);}
 if(hit>0&&hit<.5f)glow(135,226,90*(1-hit),0xeafcff,1.3f*(1-hit*2));
 if(weld>0&&weld<1){glow(135,ly,26,0xfff3b0,1);for(int i=0;i<26;i++){float a=hf(i,f/2,62)*6.28f,r=6+36*hf(i,f/2,63);put(135+cosf(a)*r,ly+sinf(a)*r,(i&1)?0xffffff:0xfdbb4a);}}
 if(u>15.2f){float wv=(u-15.2f)*420;for(int y=0;y<H;y++){float d=fabsf(fabsf(y-226.f)-wv);if(d<26)for(int x=0;x<W;x++)if(zb[y][x]>-1e8f&&abs(x-135)<44)tint(x,y,0xf4ffd6,(1-d/26)*.8f);}}
 if(fill>0&&u<14)for(int k=0;k<fill;k++){int b=hs(-3+k,7,3)&3;const char*L[]={"A","T","G","C"};if(fill-k<=3)text(196,226+(-3+k)*13-4,L[b],1,BR[b]->c[4]),text(206,226+(-3+k)*13-4,L[b^1],1,BR[b^1]->c[4]);}
 float rp=.0f+.18f*ss(4.2f,5.4f,u)+.22f*ss(7.2f,8.8f,u)+.18f*ss(10,11,u)+.22f*ss(11.9f,13.7f,u)+.20f*ss(14.3f,15.2f,u);
 hud(u<1.1f?"SLOW":u<6.2f?"SECONDS":u<13.9f?"MINUTES":"HOURS",u<1.1f?u+1:u<6.2f?u-1.1f:u<13.9f?u-6.2f:u-13.9f,f,"DNA REPAIR",rp,&GRN,u<1?0:u<15.2f?3:2);
 if(u>.1f&&u<1)label(180,130,"YOUR DNA",152,170,1);
 if(u>4.5f&&u<6.2f){label(188,96,"THE CLAMPS",172,226-gap-86,u-4.5f);}
 if(u>7.2f&&u<9.1f)label(14,112,"THE MUSCLE",44,150,u-7.2f);
 if(u>9.8f&&u<11.1f)label(196,128,"THE CUTTER",ax+4,ay-30,u-9.8f);
 if(u>12&&u<13.8f)label(14,130,"THE FORGER",px_-4,py_-26,u-12);
 if(u>14.4f&&u<15.4f)label(178,132,"THE WELDER",lx+8,ly-24,u-14.4f);
 two("BOTH STRANDS OF YOUR","DNA SNAP IN HALF",0xff7a5a,t,17.7f,19.95f);two("KU RINGS THREAD ON","AND GRIP THE ENDS",0xf0b6f0,t,20.2f,22.6f);two("DNA-PK HAULS THE","ENDS TOGETHER",0x9ed0fa,t,22.85f,25.5f);
 two("ARTEMIS SNIPS OFF","THE BURNT BITS",0xffb48a,t,25.7f,27.8f);two("POLYMERASE FILLS IN","MISSING LETTERS",0xbcf58a,t,28.0f,30.25f);two("LIGASE WELDS THE","BACKBONE SHUT",0xffea8c,t,30.45f,32.9f);
 float z=ez(0,.45f,u);if(z<1){for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(bay[y&3][x&3]>z*16)put(x,y,0x187a36);}}
// ---------- tissue level clean-up
static void scene5(float t,int f){float u=t-35.3f;static float P[40][2];static int n=0,C=0,Nb=0;if(!n){for(int j=-1;j<6;j++)for(int i=-1;i<4;i++){P[n][0]=i*92+46+((j&1)?46:0)+26*(hf(i,j,81)-.5f)-10;P[n][1]=j*88+50+26*(hf(i,j,82)-.5f);n++;}float b=1e9;for(int i=0;i<n;i++){float d=hypotf(P[i][0]-135,P[i][1]-226);if(d<b){b=d;C=i;}}b=1e9;for(int i=0;i<n;i++)if(i!=C&&P[i][0]<P[C][0]-30){float d=hypotf(P[i][0]-P[C][0],P[i][1]-P[C][1]);if(d<b){b=d;Nb=i;}}}
 float die=ss(.1f,1.5f,u),dv=ss(4.7f,6.3f,u);float Nxx=mixf(P[Nb][0],P[C][0],dv),Nyy=mixf(P[Nb][1],P[C][1],dv);
#pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){float wx=x+5*(noi(x*.04f,y*.04f+t*.15f,83)-.5f)*2,wy=y+5*(noi(x*.04f+9,y*.04f+t*.15f,84)-.5f)*2;float f1=1e9f,f2=1e9f;int id=0;for(int i=0;i<n;i++){float d=hypotf(wx-P[i][0],wy-P[i][1]);if(d<f1){f2=f1;f1=d;id=i;}else if(d<f2)f2=d;}
  float cx=P[id][0],cy=P[id][1];int dead=id==C;int isn=0;float e=f2-f1;
  if(dv>0){float dn=hypotf(wx-Nxx,wy-Nyy);if((id==Nb&&dn<f1&&dv>.02f)||(id==C&&dn<30+70*dv)){if(id==Nb)e=fminf(e,f1-dn);else e=fminf(e,30+70*dv-dn);isn=1;cx=Nxx;cy=Nyy;dead=0;}else if(id==Nb)e=fminf(e,dn-f1);}
  uint32_t c;if(dead){float R=mixf(60,20,die);if(u<1.9f&&f1<R&&e>3){float d=f1/R;c=rampc(&NUC,.30f+.25f*(1-d)-.10f*die+(d>.88f?.25f:0)+(f1<R*.4f?-.15f:0),x,y);}else c=rampc(&NUC,.05f+.10f*fbm(x*.04f,y*.04f+t*.1f,85),x,y);if(e<3)c=rampc(&EPI,.16f,x,y);put(x,y,c);continue;}
  if(e<2.4f)c=rampc(&EPI,.06f,x,y);else{float v=.58f+.16f*(e<6)+.10f*(hf(id+isn*77,2,2)-.5f)-.0030f*(wy-cy)+.16f*(fbm(x*.06f,y*.06f,86)-.5f)+(noi(x*.22f,y*.22f,87)>.78f?-.14f:0);c=rampc(&EPI,v,x,y);
   float a=atan2f(wy-cy,wx-cx),d=hypotf(wx-cx,(wy-cy)*1.05f),R=19+2*sinf(a*3+id);int mit=(id==Nb||isn)&&u>3.9f&&u<6.6f;if(!mit){if(d<R){c=rampc(&NUC,d>R-2?.75f:.34f+.3f*powf(1-fabsf(2*noi(x*.13f,y*.13f,88)-1),3)+.10f*(1-d/R),x,y);if(hypotf(wx-cx+5,wy-cy-4)<5)c=rampc(&NUC,.62f,x,y);}}}
  put(x,y,c);}
 if(u>3.9f&&u<6.6f){float k=dv;float ax=P[C][0]-P[Nb][0],ay=P[C][1]-P[Nb][1],l=hypotf(ax,ay);ax/=l;ay/=l;for(int s=0;s<2;s++){float X=s?Nxx:P[Nb][0],Y=s?Nyy:P[Nb][1];for(int i=0;i<9;i++){float o=(i-4)*5.6f;for(int j=-6;j<=6;j++){float bend=(s?-1:1)*fabsf(j)*.7f*ss(0,.3f,k);float px_=X-ay*o+ax*(j*.55f*(1-k)+ (s?bend:bend))+ax*(hf(i,1,3)-.5f)*3,py_=Y+ax*o+ay*(j*.55f*(1-k)+bend)+j*.5f;for(int b=-1;b<3;b++)put(px_+b,py_,b==-1||b==2?0x2a0f33:i&1?0x6a2ab0:0xa84cc6);}}}
  if(k>0&&k<.85f)for(int i=-4;i<=4;i++){float o=i*4.6f;for(float q=0;q<1;q+=.012f){float X=mixf(P[Nb][0],Nxx,q),Y=mixf(P[Nb][1],Nyy,q),b=o*(1+.7f*sinf(q*PI));if(((int)(q*80))&1)tint(X-ay*b,Y+ax*b,0xffe6e2,.6f);}}}
 // blebs / bodies
 float eat=ss(2.6f,3.7f,u);float gx=P[C][0],gy=P[C][1];float mx=mixf(360,gx+18,ss(1.6f,2.8f,u)),my=mixf(150,gy+4,ss(1.6f,2.8f,u));mx=mixf(mx,370,ss(3.8f,5.2f,u));my=mixf(my,330,ss(3.8f,5.2f,u));
 if(u>1.6f&&u<5.2f){for(int y=0;y<H;y++)for(int x=0;x<W;x++){float dx=x-mx,dy=y-my,r=hypotf(dx,dy);if(r>95)continue;float a=atan2f(dy,dx);float da=remainderf(a-PI,2*PI);float R=44*(1+.42f*(noi(cosf(a)*2.4f+t*.9f,sinf(a)*2.4f+7,90)-.5f)+.22f*(noi(cosf(a)*6+t,sinf(a)*6+7,91)-.5f))+18*expf(-da*da*3)*(1-eat);
   if(r<R){float d=r/R;float v=.50f+.22f*(1-d)-.20f*dy/R-(d>.94f?.42f:0)+(d>.80f&&d<=.94f?.16f:0)+.22f*(fbm(x*.09f-mx*.09f,y*.09f-my*.09f,92)-.5f);uint32_t c=rampc(&CYT,v+.08f,x,y);float nx=dx-14,ny=dy+10;float nd=hypotf(nx/17,ny/12);if(nd<1&&hypotf(nx+7,ny-10)>8)c=rampc(&NUC,nd>.86f?.75f:.40f+.2f*noi(x*.2f,y*.2f,4),x,y);if(hf((x-(int)mx)/3+50,(y-(int)my)/3+50,93)>.93f&&d<.85f)c=rampc(&GRN,.7f,x,y);put(x,y,c);}else if(r<R+1.6f)put(x,y,0x0a0718);}}
 if(u>.7f&&u<4.6f){zclear();for(int i=0;i<13;i++){float a=i*2.4f+1.5f*hf(i,4,95),s=(3+46*sqrtf((i+.5f)/13))*ss(.7f,1.9f,u);float X=gx+cosf(a)*s,Y=gy+sinf(a)*s+2*sinf(t*2+i),r=(5+5*hf(i,2,95))*ss(.6f+.05f*i,1.3f+.05f*i,u);float k=clampf(eat*1.5f-.04f*i,0,1);X=mixf(X,mx-14+s*.36f*cosf(a),k);Y=mixf(Y,my+10+s*.28f*sinf(a),k);r*=1-.55f*k;if(u>3.7f)r*=1-ss(3.7f,4.5f,u);if(r>.8f)ball(X,Y,0,r,i%3?&NUC:&VIO,0);}
  static uint8_t sv[H][W][3];zflush();(void)sv;}
 hud("DAYS",u,f,"BODY HP",u<2?1-.16f*die:mixf(.84f,1,ss(4.9f,6.5f,u)),&GRN,-1);
 if(u>2.5f&&u<3.9f)label(176,112,"CLEANUP GUY",mx+14,my-32,u-2.5f);
 two("CANT BE FIXED?","THE CELL KILLS ITSELF",0xd8b6f4,t,35.5f,37.3f);two("A MACROPHAGE EATS","WHATS LEFT",0x92d2c2,t,37.5f,39.7f);two("THE CELL NEXT DOOR","SPLITS TO REPLACE IT",0xf2bfc6,t,39.95f,41.9f);}
static void scene45(float t,int f){float u=t-33;cellv(t,f,1,0,0,mixf(.30f,1.05f,ss(.35f,1.9f,u)));int br=u<1.0f?2:u<1.6f?1:0;hud("HOURS",u+1,f,"CELL HP",mixf(.45f,1,ss(.3f,1.9f,u)),&GRN,br);two("BREAK BY BREAK","THE ALARMS GO OUT",0xbcf58a,t,33.1f,35.25f);}
static void scene6(float t,int f){float u=t-42;Astro A={128,206+3*sinf(t*1.1f),1.5f,-.22f,.32f,0,u*.55f};space_(u,f,A);two("EVERY CELL GETS HIT","EVERY FEW DAYS",0xffdd74,t,42.05f,44.1f);
 if(u<.3f)for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(bay[y&3][x&3]>u*55)put(x,y,0xffe6e2);}
static float remap(float t){static const float K[][2]={{0,.78f},{2.9f,4.6f},{7.0f,11},{9.9f,16.5f},{20.8f,33},{22.0f,35.3f},{26.5f,42},{29.0f,44}};for(int i=1;i<8;i++)if(t<K[i][0])return mixf(K[i-1][1],K[i][1],(t-K[i-1][0])/(K[i][0]-K[i-1][0]));return 43.99f;}
int main(int c,char**v){int a=c>1?atoi(v[1]):0,b=c>2?atoi(v[2]):29*FPS,st=c>3?atoi(v[3]):1;for(int f=a;f<b;f+=st){float o=f/(float)FPS,t=remap(o+.0005f);
 if(t<4.6f)scene1(t,f);else if(t<11)scene2(t,f);else if(t<16.5f)scene3(t,f);else if(t<33)scene4(t,f);else if(t<35.3f)scene45(t,f);else if(t<42)scene5(t,f);else scene6(t,f);
 if(o<2.05f){ctext(44,"YOU JUST GOT SHOT",2,0xffffff);ctext(65,"BY A DEAD STAR",2,0xffdd74);}
 cap("IT FLEW THROUGH SPACE","FOR MILLIONS OF YEARS",0xa4e6fb,o,.75f,2.15f);
 cap("NOW IT'S IN YOUR LEG.","YOU FEEL NOTHING.",0xffdd74,o,3.05f,4.95f);
 cap("ASTRONAUTS SEE THESE","WITH THEIR EYES SHUT",0xa4e6fb,o,5.05f,7.0f);
 cap("2 METRES OF DNA IS","CRAMMED IN HERE",0xd8b6f4,o,7.1f,8.45f);
 cap("AND IT JUST","GOT WRECKED",0xff7a5a,o,8.5f,9.9f);
 cap("SNAPPED.","CLEAN IN HALF.",0xff7a5a,o,10.7f,12.2f);
 cap("SO YOUR CELL CALLS","THE REPAIR CREW",0xf0b6f0,o,12.35f,14.0f);
 cap("THIS ONE DRAGS IT","BACK TOGETHER",0x9ed0fa,o,14.1f,15.85f);
 cap("THIS ONE BITES OFF","THE BURNT BITS",0xffb48a,o,15.95f,17.4f);
 cap("THIS ONE SOMETIMES","JUST GUESSES. YEP.",0xbcf58a,o,17.5f,19.0f);
 cap("AND THIS ONE","WELDS IT SHUT",0xffea8c,o,19.1f,20.75f);
 cap("GOOD AS NEW.","MOSTLY.",0xbcf58a,o,20.85f,21.95f);
 cap("TOO BROKEN TO FIX?","IT SELF DESTRUCTS",0xd8b6f4,o,22.1f,23.45f);
 cap("THEN THIS GUY","EATS THE EVIDENCE",0x92d2c2,o,23.55f,24.95f);
 cap("AND NEXT DOOR","CLONES ITSELF",0xf2bfc6,o,25.05f,26.45f);
 cap("YOUR DNA IS SNAPPING","RIGHT NOW TOO",0xffdd74,o,26.6f,29.1f);
 fwrite(fb,1,sizeof fb,stdout);}}
