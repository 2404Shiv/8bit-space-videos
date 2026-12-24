#include "eng.h"
#include "astro.h"
#undef PX
#undef PY
#undef LB
#define FPS 30
#define NF 885
// ---------- palettes for this episode
static const Ramp REG={8,{0x0a0a10,0x1a1a22,0x2e2e38,0x46464f,0x62626a,0x828288,0xa6a6aa,0xcdcdcc}};
static const Ramp OCN={8,{0x040a24,0x081a44,0x0c2c66,0x124288,0x1a5ea8,0x2a80c4,0x4aa6da,0x86cceb}};
static const Ramp LND={7,{0x14200e,0x24381a,0x3a5424,0x5a6e30,0x86844a,0xb4a06a,0xdcc898}};
static const Ramp CLD={5,{0x8ea2c2,0xb8c8e0,0xd8e4f2,0xeef4fb,0xffffff}};
static const Ramp HULL={8,{0x0e1020,0x1e2236,0x343a52,0x4e566e,0x6c768c,0x8e98aa,0xb6becc,0xe2e8f0}};
static const Ramp AMB={7,{0x2a1206,0x4e2a0a,0x7a4810,0xa86e1a,0xd2982c,0xf0c454,0xfff0b0}};
static const Ramp GLS={8,{0x081418,0x13262c,0x223e44,0x355a5e,0x4e7a7a,0x72a09a,0xa2c8bc,0xe0f6ea}};
static const Ramp SND={7,{0x2a1808,0x553214,0x83521e,0xb07a32,0xd4a252,0xeccb84,0xfdeec0}};
static const Ramp SCP={6,{0x030a10,0x06141e,0x0a1e2c,0x0f2a3a,0x163648,0x1e4458}};
static const Ramp AIR={6,{0x0c1430,0x121e42,0x1a2a54,0x223868,0x2c467a,0x38568c}};
static const Ramp MUC={7,{0x22300e,0x3a4e14,0x587018,0x7c9224,0xa2b23a,0xc8d264,0xecf2a8}};
static const Ramp PCL={5,{0x0a1830,0x10223e,0x182e4e,0x223c5e,0x2e4c70}};
static const Ramp CEL={7,{0x2c0a24,0x521838,0x7c2a4e,0xa44466,0xc8687e,0xe496a0,0xf8c6c4}};
static const Ramp NUC={8,{0x120a2c,0x241250,0x3f1f7a,0x6234a4,0x8a55c8,0xb383e2,0xd8b6f4,0xf6e8ff}};
static const Ramp TIS={7,{0x2c0a1e,0x4e1430,0x762444,0x9c3a56,0xc05a6a,0xdc8484,0xf4b4a4}};
static const Ramp GRN={7,{0x062414,0x0d4a24,0x187a36,0x34ac48,0x74d85c,0xbcf58a,0xf4ffd6}};
static const Ramp BLU={7,{0x0a1240,0x15286e,0x2448a4,0x3a74d2,0x62a4ee,0x9ed0fa,0xe4f6ff}};
static const Ramp PNK={7,{0x3a0a2a,0x74184a,0xb02e66,0xdc5684,0xf58aa6,0xffbeca,0xffecef}};
static const Ramp AUR={7,{0x3a1c0a,0x744010,0xb0701a,0xdea02a,0xf8cc4a,0xffea8c,0xfffbdc}};
static const Ramp ALV={7,{0x3a0a26,0x6e1a3e,0xa4325a,0xd25a78,0xf08ca0,0xffbcc6,0xffe8ec}};
// ---------- helpers
static uint32_t mixc(uint32_t a,uint32_t b,float t){t=clampf(t,0,1);int r=0;for(int s=0;s<24;s+=8)r|=(int)mixf((a>>s)&255,(b>>s)&255,t)<<s;return r;}
static inline uint32_t getp(int x,int y){return (fb[y][x][0]<<16)|(fb[y][x][1]<<8)|fb[y][x][2];}
static inline void tint(int x,int y,uint32_t c,float a){if(x<0||y<0||x>=W||y>=H||a<=0)return;put(x,y,mixc(getp(x,y),c,a));}
static void glow(float cx,float cy,float r,uint32_t c,float a){for(int y=cy-r;y<=cy+r;y++)for(int x=cx-r;x<=cx+r;x++){float d=hypotf(x-cx,y-cy)/r;if(d<1){float g=(1-d)*(1-d)*a;g=floorf(g*6+(bay[y&3][x&3]+.5f)/16)/6;tint(x,y,c,g);}}}
static void zoomfb(float cx,float cy,float k){static uint8_t s[H][W][3];memcpy(s,fb,sizeof fb);for(int y=0;y<H;y++)for(int x=0;x<W;x++){int X=clampf(cx+(x-135)/k,0,W-1),Y=clampf(cy+(y-235)/k,0,H-1);memcpy(fb[y][x],s[Y][X],3);}}
static void wipe(float k,uint32_t c){if(k<=0)return;for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(bay[y&3][x&3]<k*16)put(x,y,c);}
static void cap(const char*a,const char*b,uint32_t c,float t,float s,float e){if(t<s||t>=e)return;float k=(t-s)*1.6f;int o=t-s<.10f?3:0;typed(374+o,a,2,0xffffff,k);typed(395+o,b,2,c,k-strlen(a)/32.f);}
static void panel(int x0,int y0,int x1,int y1){for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++)if((x>x0&&x<x1-1)||(y>y0&&y<y1-1))tint(x,y,0x05060f,.72f);}
static void hud(const char*st,float ts,int f,const char*l,float v,const Ramp*R,const char*ex,uint32_t ec){int y1=l?72:52;if(ex)y1+=12;int w=l?130:30+(int)strlen(st)*6;if(ex&&26+(int)strlen(ex)*6>w)w=26+strlen(ex)*6;panel(8,34,w,y1);stamp(st,ts,f);if(l)bar(14,52,104,l,v,R);if(ex)text(14,l?73:52,ex,1,ec);}
static void label(int lx,int ly,const char*s,float x,float y,float t){if(t<=0)return;callout(lx,ly,s,x,y,t);}
static float zb[H][W];static uint32_t cb[H][W];
static void zclear(void){for(int y=0;y<H;y++)for(int x=0;x<W;x++)zb[y][x]=-1e9f;}
static void ball(float cx,float cy,float cz,float r,const Ramp*R,float bias){for(int y=ceilf(cy-r);y<=cy+r;y++)for(int x=ceilf(cx-r);x<=cx+r;x++){if(x<0||y<0||x>=W||y>=H)continue;float dx=(x-cx)/r,dy=(y-cy)/r,q=1-dx*dx-dy*dy;if(q<0)continue;float nz=sqrtf(q),z=cz+nz*r;if(z<=zb[y][x])continue;zb[y][x]=z;
 float l=clampf(-.45f*dx-.6f*dy+.66f*nz,0,1);float v=.26f+.56f*l+bias;if(l>.965f)v+=.2f;cb[y][x]=rampc(R,v,x,y);}}
static void zflush(void){for(int y=0;y<H;y++)for(int x=0;x<W;x++){float z=zb[y][x],m=-1e9f;for(int k=0;k<4;k++){int X=x+(k==0)-(k==1),Y=y+(k==2)-(k==3);if(X>=0&&Y>=0&&X<W&&Y<H&&zb[Y][X]>m)m=zb[Y][X];}
 if(z<-1e8f){if(m>-1e8f)put(x,y,0x0a0718);}else put(x,y,m>z+6?mixc(cb[y][x],0x0a0718,.8f):cb[y][x]);}}
static void blob(float cx,float cy,float cz,float sx,float sy,float sz,int n,float br,const Ramp*R,int seed,float t){for(int i=0;i<n;i++){float z=1-2*(i+.5f)/n,a=i*2.39996f,q=sqrtf(1-z*z);float X=q*cosf(a),Y=z,Z=q*sinf(a);float rr=.72f+.34f*hf(i,seed,1)+.04f*sinf(t*3+i);ball(cx+X*sx*rr,cy+Y*sy*rr,cz+Z*sz*rr,br*(.75f+.5f*hf(i,seed,2)),R,.06f*(hf(i,seed,3)-.5f));}}
// ---------- sky, Earth, Moon ground
static uint32_t skypx(int x,int y,float t){uint32_t c=rampc(&SPACE,.06f+.10f*fbm(x*.01f,y*.01f,3),x,y);int qx=x/9,qy=y/9;float h=hf(qx,qy,271);if(h<.16f&&x==qx*9+hs(qx,qy,5)%9&&y==qy*9+hs(qx,qy,6)%9){float b=hf(qx,qy,8);c=b>.85f?0xffffff:b>.55f?0xa4e6fb:0x6a62a8;}return c;}
static int earthpx(int x,int y,float cx,float cy,float R,float t,uint32_t*out){float u=(x-cx)/R,v=(y-cy)/R,r2=u*u+v*v;float d=(sqrtf(r2)-1)*R;
 if(r2>=1){if(d<6){float g=1-d/6;g=floorf(g*4+(bay[y&3][x&3]+.5f)/16)/4;if(g<=0)return 0;*out=mixc(skypx(x,y,t),d<2?0xa4e6fb:0x3a78d8,g);return 1;}return 0;}
 float z=sqrtf(1-r2),Ln=atan2f(u,z)+t*.03f,Lt=asinf(v);float li=clampf(.12f+1.2f*(-u*.65f-v*.25f+z*.35f),0,1.1f);
 float w=fbm(Ln*3+1,Lt*4,41),land=fbm(Ln*4+w*2,Lt*5+w,43);float cl=fbm(Ln*7+t*.03f,Lt*12,47)*.7f+fbm(Ln*20,Lt*30,49)*.3f;uint32_t c;
 if(land>.56f)c=rampc(&LND,clampf((.35f+(land-.56f)*2.5f)*li,0,1),x,y);else c=rampc(&OCN,clampf((.45f+.5f*(land-.3f))*li+.05f,0,1),x,y);
 if(cl>.55f)c=rampc(&CLD,clampf((cl-.55f)*6*li-.2f+.5f*li,0,1),x,y);if(li<.08f)c=rampc(&SPACE,.12f,x,y);*out=c;return 1;}
static float horizon(int x){return 300+4*sinf(x*.03f)+3*sinf(x*.071f+1);}
static uint32_t groundpx(int x,int y,float cam){float d=y-horizon(x)+3;float Z=700/d;float X=(x-135)*Z/90+cam,Y=Z;
 float v=.50f+.30f*(fbm(X*.05f,Y*.05f,301)-.5f)+.16f*(noi(X*.6f,Y*.6f,302)-.5f);
 for(int k=0;k<2;k++){float s=k?14:34;int i=floorf(X/s),j=floorf(Y/s);if(hf(i,j,310+k)<.45f){float cx=(i+.5f+.3f*(hf(i,j,312)-.5f))*s,cy=(j+.5f+.3f*(hf(i,j,313)-.5f))*s,r=s*(.18f+.2f*hf(i,j,314));float dx=(X-cx)/r,dy=(Y-cy)/r,q=hypotf(dx,dy);if(q<1)v+=-.22f+.34f*dx*(1-q*.3f);else if(q<1.3f)v+=.10f*(dx<0?1:.4f);}}
 v*=.55f+.45f*clampf(d/60,0,1);return rampc(&REG,v,x,y);}
// dust sticking to the suit, in astronaut-local coordinates so it does not shimmer
static void grime(Astro A,float k){if(k<=0)return;for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(am[y][x]){int lx=(int)floorf((x-A.x)/A.s),ly=(int)floorf((y-A.y)/A.s);float leg=clampf((ly+5)/45.f,0,1);float h=hf(lx,ly,77);if(h<k*(.08f+.62f*leg*leg)){uint32_t c=ab[y][x];ab[y][x]=mixc(c,h<k*.2f?0x6c6c72:0x46464f,.85f);}}}
// ---------- scene 1: hopping on the Moon
static Astro moonA(float o){Astro A={118,226-24*fabsf(sinf(o*2.4f+1.9f)),1.45f,.10f,.25f,0,o*.5f};return A;}
static void hopdust(float o,float x0,float gy,float t0,int seed,float n){float q=o-t0;if(q<0||q>2.4f)return;for(int i=0;i<n;i++){float vx=(hf(i,1,seed)-.5f)*120,vy=30+60*hf(i,2,seed);float x=x0+(hf(i,3,seed)-.5f)*20+vx*q,y=gy-vy*q+.5f*55*q*q;if(y>gy+2)continue;uint32_t c=hf(i,4,seed)>.6f?0xa6a6aa:0x828288;put(x,y,c);if(hf(i,5,seed)>.55f)put(x+1,y,c);}}
static void scene1(float o,int f){Astro A=moonA(o);
#pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){uint32_t c;if(y>=horizon(x))c=groundpx(x,y,o*6);else if(!earthpx(x,y,214,128,24,o,&c))c=skypx(x,y,o);put(x,y,c);}
 // shadow under the astronaut
 {float sh=1-.5f*(226-A.y)/24;for(int y=-4;y<=4;y++)for(int x=-26;x<=26;x++)if(x*x/676.f+y*y/16.f<1)tint(A.x+x+6,300+y,0x05060f,.55f*sh);}
 astro(A);grime(A,ss(.3f,3.6f,o));blit(0,0,f);
 for(int k=0;k<4;k++){float tl=(k*PI-1.9f)/2.4f;if(tl>0)hopdust(o,A.x+4,300,tl,330+k,90);}
 if(o>2.1f)hud("MOON",o-2.1f,f,"SUIT CLEAN",1-.75f*ss(.3f,3.6f,o),&ICE,0,0);
 if(o>.9f&&o<2.3f)label(180,250,"MOON DUST",150,296,o-.9f);
 wipe(ss(3.8f,4.0f,o),0x05060f);}
// ---------- scene 2: back in the lander, helmet full of smoke-dust
static void cabinbg(float u){
#pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){uint32_t c;float bx0=46,bx1=224,by0=96,by1=330;
  if(x>bx0&&x<bx1&&y>by0&&y<by1){int qx=(x-46)/30,qy=(y-96)/26;float ex=fminf(fmodf(x-46,30),30-fmodf(x-46,30)),ey=fminf(fmodf(y-96,26),26-fmodf(y-96,26));float v=.38f+.10f*(hf(qx,qy,401)-.5f)+.08f*(1-(y-96)/234.f);if(ex<1.2f||ey<1.2f)v=.16f;if(fabsf(ex-4)<.6f&&fabsf(ey-4)<.6f)v=.7f;c=rampc(&HULL,v,x,y);
   // instrument lamps (soft, slow)
   if(qy<3&&ex>7&&ey>7&&ex<12&&ey<10){int on=((int)(u*1.5f)+qx+qy)%3;c=on?0x34ac48:0x0d4a24;if(qx==3&&qy==1)c=on?0xf0c454:0x7a4810;}}
  else{float e=x<bx0?(bx0-x)/bx0:x>bx1?(x-bx1)/(W-bx1):y<by0?(by0-y)/by0:(y-by1)/(H-by1);float v=.30f-.18f*e+.05f*sinf((x<bx0||x>bx1?y:x)*.5f);c=rampc(&HULL,v,x,y);}
  // triangular window, upper left
  {float wx=x-66,wy=y-110;if(wy>0&&wx>0&&wx<54-wy*.9f&&wy<44){float gy=34;c=wy>gy?rampc(&REG,.45f+.2f*noi(x*.2f,y*.2f,9),x,y):skypx(x,y,u);if(wy<1.5f||wx<1.5f||wx>52.5f-wy*.9f)c=0x1e2236;}}
  // warm overhead light
  float g=expf(-hypotf(x-135,y-70)/120);c=mixc(c,0xfff0b0,g*.25f);put(x,y,c);}}
static void scene2(float o,int f){float u=o-4.0f;cabinbg(u);
 Astro A={140,262+2*sinf(u*1.4f),1.55f,-.03f,.12f,0,u*.4f};astro(A);grime(A,.9f);blit(0,0,f);
 // floating dust haze
#pragma omp parallel for schedule(dynamic,8)
 for(int y=60;y<360;y++)for(int x=0;x<W;x++){float h=fbm(x*.018f+u*.12f,y*.022f-u*.06f,411)+.25f*ss(0,2.5f,u)-.12f;if(h>.55f){float a=clampf((h-.55f)*2.2f,0,.5f);a=floorf(a*6+(bay[y&3][x&3]+.5f)/16)/6;tint(x,y,0x9a9a9e,a);}}
 for(int i=0;i<90;i++){float x=fmodf(hf(i,1,412)*300+u*(4+6*hf(i,2,412))+8*sinf(u*.9f+i),300)-15,y=90+hf(i,3,412)*250+10*sinf(u*.7f+i*1.3f);put(x,y,hf(i,4,412)>.5f?0xcdcdcc:0x828288);}
 // stink lines off the helmet
 for(int k=0;k<3;k++){float x0=118+k*20,ph=u*2.2f+k*2.1f;float q=fmodf(ph,PI*2)/(PI*2);for(int j=0;j<26;j++){float y=200-j*1.5f-q*20;float x=x0+4*sinf(j*.35f+ph*2);if(j<4||j>22)continue;put(x,y,0xd6d0b0);put(x+1,y,0x8a8670);}}
 hud("LANDER",u,f,"SUIT CLEAN",.25f,&ICE,0,0);
 if(u>.3f&&u<1.8f)label(176,120,"THE SMELL",148,182,u-.3f);
 // target the chest, then dive in
 float cx=A.x+4*A.s,cy=A.y-4*A.s;
 if(u>2.0f){brackets(cx,cy,(int)mixf(70,22,ss(2.0f,2.4f,u)),(f/6)&1?0xffffff:0xff5a4a);if(u<2.9f)label(164,330,"YOUR LUNGS",cx+6,cy+8,u-2.0f);}
 float z=ss(2.9f,3.55f,u);if(z>0)zoomfb(mixf(135,cx,ss(0,.5f,z)),mixf(235,cy,ss(0,.5f,z)),powf(14,z));
 wipe(1-ss(0,.2f,u),0x05060f);wipe(ss(3.4f,3.6f,u),0x05060f);}
// ---------- scene 3: under the scope, a shard vs a sand grain
#define NV 11
static void shard(float cx,float cy,float R,float rot,int seed,const Ramp*RM,int f,float glint){float vx[NV],vy[NV];for(int i=0;i<NV;i++){float a=rot+(i+.35f*(hf(i,1,seed)-.5f))*2*PI/NV,r=R*((i&1)?.36f+.18f*hf(i,2,seed):.78f+.22f*hf(i,3,seed));vx[i]=cx+cosf(a)*r;vy[i]=cy+sinf(a)*r*.92f;}
 int x0=cx-R-2,x1=cx+R+2,y0=cy-R-2,y1=cy+R+2;
 for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){for(int i=0;i<NV;i++){int j=(i+1)%NV;float ax=vx[i]-cx,ay=vy[i]-cy,bx=vx[j]-cx,by=vy[j]-cy,px=x-cx,py=y-cy;
   float c1=ax*py-ay*px,c2=px*by-py*bx;if(c1<0||c2<0)continue; // in sector i
   float e=(bx-ax)*(py-ay)-(by-ay)*(px-ax);float L=hypotf(bx-ax,by-ay);float dist=e/L; // distance inside edge
   if(dist<-1.2f)break;if(dist<0){put(x,y,0x05060f);break;}
   // two facets per sector, split at the ridge to the vertex
   float mx=(ax+bx)*.5f,my=(ay+by)*.5f;int side=(ax*py-ay*px)*0+((mx*py-my*px)>0);float na=atan2f(side?ay+my:by+my,side?ax+mx:bx+mx);
   float v=.38f+.30f*cosf(na-(-2.3f))+.12f*(hf(i*2+side,1,seed+5)-.5f)+.10f*(hypotf(px,py)/R);
   if(dist<1.6f)v=.88f;float rd=fabsf(mx*py-my*px)/hypotf(mx,my);if(rd<.8f)v+=.16f;
   // glass bubbles inside
   for(int k=0;k<4;k++){float bx_=cx+(hf(k,1,seed+9)-.5f)*R*.6f,by_=cy+(hf(k,2,seed+9)-.5f)*R*.6f,br=2+3*hf(k,3,seed+9);float d=hypotf(x-bx_,y-by_);if(d<br)v=d>br-1?.15f:.55f+.3f*((x-bx_)+(y-by_)<0);}
   put(x,y,rampc(RM,v,x,y));break;}}
 if(glint>0)for(int i=0;i<NV;i+=2){float p=.5f+.5f*sinf(f*.21f+i*1.7f);if(p>.75f){for(int k=-2;k<=2;k++){put(vx[i]+k,vy[i],0xffffff);put(vx[i],vy[i]+k,0xffffff);}}}}
static void grain(float cx,float cy,float R,float t){for(int y=cy-R-2;y<=cy+R+2;y++)for(int x=cx-R-2;x<=cx+R+2;x++){float dx=x-cx,dy=y-cy,a=atan2f(dy,dx),r=hypotf(dx,dy);float Rr=R*(1+.07f*sinf(a*3+1)+.04f*sinf(a*5+2));if(r>Rr+1.2f)continue;if(r>Rr){put(x,y,0x05060f);continue;}
  float nx=dx/Rr,ny=dy/Rr,nz=sqrtf(fmaxf(0,1-nx*nx-ny*ny));float v=.25f+.6f*clampf(-.5f*nx-.6f*ny+.6f*nz,0,1)+.08f*(noi(x*.3f,y*.3f,5)-.5f);put(x,y,rampc(&SND,v,x,y));}}
static void scene3(float o,int f){float u=o-7.6f;
#pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){float d=hypotf(x-135,(y-232)*.95f);uint32_t c;if(d>132){c=d<135?0x163648:0x030508;}else{float v=.25f+.45f*fbm(x*.02f+u*.05f,y*.02f,421)*(1-d/180);int gx=(x+(int)(u*3))%24==0,gy=y%24==0;if(gx||gy)v+=.25f;c=rampc(&SCP,v,x,y);}put(x,y,c);}
 float m=ss(1.7f,2.3f,u);float sx=mixf(135,100,m),sy=mixf(222,196,m),sr=mixf(66,52,m);
 shard(sx,sy,sr,u*.45f,431,&GLS,f,1);
 if(u>1.7f){float k=ss(1.7f,2.3f,u);grain(mixf(330,190,k),mixf(360,300,k),30,u);}
 if(u>.3f&&u<1.7f)label(170,108,"MOON DUST",sx+20,sy-30,u-.3f);
 if(u>2.0f){label(14,330,"EARTH DUST",168,296,u-2.0f);label(176,112,"MOON DUST",sx+18,sy-26,u-2.1f);}
 hud("SCOPE",u,f,0,0,0,0,0);
 wipe(1-ss(0,.2f,u),0x05060f);wipe(ss(3.4f,3.6f,u),0x05060f);}
// ---------- scene 4: the airway lining
#define NSH 12
static float flowv(float u){return 5+88*ss(3.6f,4.8f,u);}
static float disp(float u){float s=0,dt=1/120.f;for(float t=0;t<u;t+=dt)s+=flowv(t)*dt;return s;}
static float msurf(float x,float u){return 176+4*sinf(x*.05f-u*.8f)+2*sinf(x*.13f+u);}
static void shardpos(int i,float u,float D,float*X,float*Y,float*R,int*landed){float land=.15f+.2f*i+.15f*hf(i,1,441);float x0=18+hf(i,2,441)*232;*R=6+5*hf(i,3,441);float gy=msurf(x0,land)+8+16*hf(i,4,441);
 if(u<land){float q=(land-u);*X=x0-q*30;*Y=gy-q*170;*landed=0;if(*Y<-20)*Y=-20;}else{*X=x0+(D-disp(land));*Y=gy+2*sinf(u*1.3f+i);*landed=1;}}
static void airway(float o,int f){float u=o-11.2f;float D=disp(u);
 float SX[NSH],SY[NSH],SR[NSH];int LD[NSH];for(int i=0;i<NSH;i++)shardpos(i,u,D,&SX[i],&SY[i],&SR[i],&LD[i]);
 float pain=ss(.3f,1.4f,u)*(1-ss(4.2f,6.6f,u));
#pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){uint32_t c;float ms=msurf(x,u);
  if(y<ms){float v=.25f+.45f*fbm(x*.02f-u*.3f,y*.03f,451)+.15f*(y/ms);c=rampc(&AIR,v,x,y);}
  else if(y<216){float X=x-D;float e=(y-ms)/(216-ms);float v=.42f+.25f*fbm(X*.04f,y*.06f,452)-.18f*e+(y-ms<2?.3f:0);float bx=fmodf(X+4000,23)-11.5f,by=y-(ms+9+6*hf((int)floorf((X+4000)/23),1,453));if(hypotf(bx,by)<2.6f)v+=hypotf(bx+1,by+1)<1.2f?.4f:-.15f;c=rampc(&MUC,v,x,y);}
  else if(y<256){c=rampc(&PCL,.3f+.3f*(y-216)/40.f,x,y);}
  else if(y<350){float X=x+3*sinf(y*.06f);int cid=floorf(X/19);float ex=fmodf(X+1900,19);int gob=(cid%5+5)%5==2;float v;
   if(ex<1.5f||y<258)v=.10f;else{v=.48f+.12f*(hf(cid,1,461)-.5f)+.1f*(noi(x*.2f,y*.2f,462)-.5f)-.12f*(y-256)/90.f;float nx=ex-9.5f,ny=y-318-4*hf(cid,2,461);if(hypotf(nx/5,ny/8)<1){c=rampc(&NUC,.45f+.15f*(-nx-ny)/8,x,y);goto done;}
    if(gob&&y<300&&hypotf(nx/7,(y-280)/18.f)<1){c=rampc(&MUC,.55f+.15f*noi(x*.3f,y*.3f,463),x,y);goto done;}}
   c=rampc(&CEL,v,x,y);
   if(pain>0){float p=0;for(int i=0;i<NSH;i++)if(LD[i])p+=expf(-fabsf(x-SX[i])/26);p=clampf(p,0,1)*pain*(.55f+.25f*sinf(u*7));c=mixc(c,0xff5a4a,p*.6f);}}
  else c=rampc(&TIS,.25f+.25f*fbm(x*.05f,y*.05f,464),x,y);
  done:put(x,y,c);}
 // cilia: metachronal wave (slow motion)
 for(int k=0;k<124;k++){float bx=1+k*2.2f;int cid=floorf(bx/19);if(fmodf(bx,19)<2||(cid%5+5)%5==2)continue;float ph=2*PI*1.3f*u-bx*.085f;float x=bx,y=256;float a0=-PI/2+.7f*sinf(ph),cv=.075f*cosf(ph);
  for(int j=0;j<10;j++){float a=a0+cv*j;float nx=x+cosf(a)*3.6f,ny=y+sinf(a)*3.6f;line(x,y,nx,ny,j>7?0xeafcff:j>3?0x9ed0fa:0x62a4ee);x=nx;y=ny;}}
 // shards
 for(int i=0;i<NSH;i++){if(SX[i]<-20||SX[i]>290)continue;shard(SX[i],SY[i],SR[i],i*1.3f+(LD[i]?0:u*3),470+i,&GLS,f,0);}
 // sneeze
 if(u>.9f&&u<1.9f){float q=u-.9f;int dx=(int)(3*sinf(q*40)*(1-q));int k=3;ctext(140+dx*0,"ACHOO!",k,0xffdd74);(void)dx;}
 int trapped=0;for(int i=0;i<NSH;i++)if(LD[i]&&SX[i]<270)trapped++;char b[24];sprintf(b,"DUST LEFT %d",trapped);
 hud("SLOW MO",u,f,"AIRWAY HP",u<3.6f?1-.45f*ss(.3f,2.0f,u):mixf(.55f,.95f,ss(4.0f,6.8f,u)),u<3.6f?&FIRE:&GRN,u>3.6f?b:0,0xecf2a8);
 if(u>3.7f&&u<5.3f)label(150,112,"THE FLYPAPER",120,198,u-3.7f);
 if(u>5.5f&&u<7.1f)label(14,128,"THE SWEEPERS",60,236,u-5.5f);
 wipe(1-ss(0,.2f,u),0x05060f);wipe(ss(7.0f,7.2f,u),0x05060f);}
// ---------- scene 5: the motors inside one hair
static void scene5(float o,int f){float u=o-18.4f;
#pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){float w=fbm(x*.012f+o*.03f,y*.012f,30)*4;float q=1-fabsf(2*noi(x*.018f+w,y*.018f+w*.7f-o*.03f,31)-1);float v=.05f+.18f*powf(q,3)+.10f*fbm(x*.02f,y*.02f+o*.05f,35);v*=1.2f-.5f*hypotf(x-135,y-226)/250;put(x,y,rampc(&NUC,v,x,y));}
 float bend=ss(1.9f,3.4f,u)*.0016f;
 // the bottom rail slides one step per stroke
 float per=.42f;float steps=u/per;float slide=-13*(floorf(steps)+ss(.15f,.6f,steps-floorf(steps)));
 zclear();
 for(int r=0;r<2;r++){float y0=r?272:176;float off=r?slide:0;for(int k=-2;k<26;k++){float x=fmodf(k*13+off+13*40,13*26)-26;float yy=y0+bend*(x-135)*(x-135)-(r?0:0);for(int p=0;p<2;p++)ball(x+(p?6:0),yy+(p?8:-8)*.5f,p?-6:6,7,((k+p)&1)?&BLU:&GRN,0);}}
 // dyneins: head on the top rail, stalk reaching down
 for(int m=0;m<4;m++){float hx=36+m*66,hy=222;float ph=fmodf(steps+m*.25f,1);float sw=ph<.5f?mixf(-.45f,.35f,ss(.1f,.5f,ph)):mixf(.35f,-.45f,ss(.55f,.95f,ph));hy+=bend*(hx-135)*(hx-135);
  blob(hx,hy,24,17,15,14,26,8.5f,ph<.5f?&AUR:&PNK,600+m,o);
  // stalk
  float sx=hx,sy=hy+12;for(int j=0;j<14;j++){float a=PI/2+sw;sx+=cosf(a)*2.6f;sy+=sinf(a)*2.6f;ball(sx,sy,30,2.6f,&AUR,.1f);}
  // tail up to the top rail
  for(int j=0;j<8;j++)ball(hx-6+j*.5f,hy-14-j*2.6f,28,2.8f,&PNK,0);
  // ATP drops in just before each stroke
  if(ph>.82f||ph<.12f){float q=ph>.82f?(ph-.82f)/.3f:(ph+.18f)/.3f;ball(hx+30*(1-q),hy-34*(1-q)+6,44,4.2f,&AUR,.25f);}}
 zflush();
 for(int m=0;m<4;m++){float hx=36+m*66,hy=222+bend*(hx-135)*(hx-135);float ph=fmodf(steps+m*.25f,1);if(ph>.1f&&ph<.22f)glow(hx+4,hy,18,0xfff0b0,.9f);}
 hud("NANO",u,f,0,0,0,u>1.85f?"10 TO 15 BEATS A SEC":0,0xbcf58a);
 if(u>.25f&&u<1.8f)label(150,112,"THE ROWERS",36+66*2+4,206,u-.25f);
 if(u>1.95f&&u<3.4f)label(14,330,"ATP BURNERS",36+4,222+.0016f*ss(1.9f,3.4f,u)*99*99,u-1.95f);
 wipe(1-ss(0,.2f,u),0x05060f);wipe(ss(3.4f,3.6f,u),0x05060f);}
// ---------- scene 6: the escalator up the windpipe
static float segd(float x,float y,float ax,float ay,float bx,float by,float*s){float dx=bx-ax,dy=by-ay,l2=dx*dx+dy*dy;float t=clampf(((x-ax)*dx+(y-ay)*dy)/l2,0,1);*s=t*sqrtf(l2);return hypotf(x-ax-dx*t,y-ay-dy*t);}
static void scene6(float o,int f){float u=o-22.0f;float cough=u-2.0f;
#pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){float s0,s1,s2;float d0=segd(x,y,135,40,135,300,&s0),d1=segd(x,y,135,300,40,500,&s1),d2=segd(x,y,135,300,230,500,&s2);float d=d0,s=300-s0;if(d1<d){d=d1;s=300+s1;}if(d2<d){d=d2;s=300+s2;}
  float R=40+8*ss(110,40,y);uint32_t c;
  if(d<R-11){float v=.22f+.35f*fbm(x*.03f,y*.03f+u*.8f,481)+.15f*(1-d/R);c=rampc(&AIR,v,x,y);if(cough>0&&cough<1.2f){float g=(1-cough/1.2f)*expf(-fabsf(fmodf(y+cough*600,40)-20)/6);c=mixc(c,0xcdf5fd,g*.4f);}}
  else if(d<R-2){float S=s+u*70;float v=.45f+.3f*fbm(S*.05f,d*.2f,482)+((int)(S/9)&1?.06f:0);c=rampc(&MUC,v,x,y);}
  else if(d<R+6){float v=.55f-.35f*(d-R+2)/8;c=rampc(&CEL,v,x,y);if(d<R&&((int)(s+u*30)&3)==0)c=0x9ed0fa;}
  else{float Xv=x+(y*.2f);int i=floorf(Xv/26),j=floorf(y/26.f);float best=1e9;for(int a=-1;a<2;a++)for(int b=-1;b<2;b++){float cx=(i+a+.5f+.3f*(hf(i+a,j+b,483)-.5f))*26,cy=(j+b+.5f+.3f*(hf(i+a,j+b,484)-.5f))*26;float dd=hypotf(Xv-cx,y-cy);if(dd<best)best=dd;}c=best<9?rampc(&ALV,.22f+.25f*(best/9),x,y):rampc(&ALV,.55f+.15f*noi(x*.2f,y*.2f,485),x,y);}
  put(x,y,c);}
 // dust specks riding the mucus up
 for(int i=0;i<64;i++){float s=fmodf(hf(i,1,491)*560-u*70+560*4,560);float side=hf(i,2,491)>.5f?1:-1;float x,y;if(s<260){x=135+side*(40+8*ss(110,40,300-s)-6);y=300-s;}else{float q=(s-260);int br=hf(i,3,491)>.5f;float ex=br?230:40;x=135+(ex-135)*q/220+side*34;y=300+200*q/220;}
  if(y<44){if(cough<0)continue;}
  if(y<44)continue;float r=2.2f+1.8f*hf(i,4,491);for(int a=-2;a<=2;a++)for(int b=-2;b<=2;b++)if(a*a+b*b<=r*r)put(x+a,y+b,a+b<0?0xa6a6aa:0x46464f);}
 // the cough: gunk blown out of the top
 if(cough>0&&cough<1.5f)for(int i=0;i<60;i++){float a=-PI/2+(hf(i,1,495)-.5f)*1.4f,sp=80+220*hf(i,2,495);float q=cough;float x=135+cosf(a)*sp*q,y=60+sinf(a)*sp*q+60*q*q;if(y<30)continue;uint32_t c=hf(i,3,495)>.5f?0xc8d264:0x828288;for(int a=0;a<3;a++)for(int b2=0;b2<3;b2++)if(a+b2<4)put(x+a,y+b2,c);}
 if(cough>0&&cough<.9f){ctext(100,"HACK!",3,0xffdd74);}
 hud("UP AND OUT",u,f,"DUST LEFT",mixf(.8f,.05f,ss(.2f,3.3f,u)),&ICE,0,0);
 if(u>.25f&&u<1.9f)label(170,320,"THE ESCALATOR",178,250,u-.25f);
 wipe(1-ss(0,.2f,u),0x05060f);wipe(ss(3.5f,3.7f,u),0x05060f);}
// ---------- scene 7: back on the Moon, Earth up there
static void scene7(float o,int f){float u=o-25.7f;
#pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){uint32_t c;if(y>=horizon(x))c=groundpx(x,y,u*2+40);else if(!earthpx(x,y,150,168,56,o*.6f,&c))c=skypx(x,y,o);put(x,y,c);}
 Astro A={70,236+2*sinf(u*1.2f),1.2f,.06f,.12f,0,u*.4f};
 {for(int y=-3;y<=3;y++)for(int x=-22;x<=22;x++)if(x*x/484.f+y*y/9.f<1)tint(A.x+x+5,302+y,0x05060f,.5f);}
 astro(A);grime(A,.9f);blit(0,0,f);
 if(u>.6f)label(196,272,"YOU",172,206,u-.6f);
 wipe(1-ss(0,.2f,u),0x05060f);}
int main(int c,char**v){int a=c>1?atoi(v[1]):0,b=c>2?atoi(v[2]):NF,st=c>3?atoi(v[3]):1;for(int f=a;f<b;f+=st){float o=f/(float)FPS+.0005f;
 if(o<4.0f)scene1(o,f);else if(o<7.6f)scene2(o,f);else if(o<11.2f)scene3(o,f);else if(o<18.4f)airway(o,f);else if(o<22.0f)scene5(o,f);else if(o<25.7f)scene6(o,f);else scene7(o,f);
 if(o<2.05f){ctext(44,"YOU JUST BREATHED",2,0xffffff);ctext(65,"IN THE MOON",2,0xffdd74);}
 cap("MOON DUST STICKS","TO EVERYTHING",0xcdcdcc,o,.75f,2.3f);
 cap("IT RODE INTO THE","LANDER ON YOUR SUIT",0xffdd74,o,2.35f,3.95f);
 cap("IT SMELT LIKE","BURNT GUNPOWDER",0xffb48a,o,4.05f,5.8f);
 cap("IT HUNG IN THE AIR","LIKE SMOKE",0xcdcdcc,o,5.85f,7.55f);
 cap("NO WIND. NO WATER.","SO IT STAYS SHARP",0xa2c8bc,o,7.65f,9.4f);
 cap("EARTH DUST GETS","WORN SMOOTH. NOT THIS",0xeccb84,o,9.45f,11.15f);
 cap("SNEEZING. SORE THROAT","WATERY EYES",0xff7a5a,o,11.25f,13.0f);
 cap("APOLLO 17'S SCHMITT","LUNAR DUST HAY FEVER",0xffdd74,o,13.05f,14.8f);
 cap("YOUR AIRWAY HAS A","STICKY MUCUS TRAP",0xc8d264,o,14.85f,16.6f);
 cap("UNDER IT 200 TO 300","HAIRS ON EACH CELL",0x9ed0fa,o,16.65f,18.35f);
 cap("TINY MOTORS BURN ATP","TO BEND EACH HAIR",0xffea8c,o,18.45f,20.2f);
 cap("10 TO 15 BEATS","EVERY SECOND",0xbcf58a,o,20.25f,21.95f);
 cap("THE GUNK RIDES UP","TO YOUR THROAT",0xc8d264,o,22.05f,23.9f);
 cap("THEN YOU COUGH IT UP","OR SWALLOW IT. YEP.",0xffb48a,o,23.95f,25.65f);
 cap("YOUR AIRWAY HAIRS ARE","SWEEPING RIGHT NOW",0xffdd74,o,25.75f,29.5f);
 fwrite(fb,1,sizeof fb,stdout);}}
