// reusable pixel-reel engine: 270x480 native, upscaled 4x
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#define W 270
#define H 480
#define PI 3.14159265f
typedef struct{float x,y,z;}V3;
static uint8_t fb[H][W][3];
static const int bay[4][4]={{0,8,2,10},{12,4,14,6},{3,11,1,9},{15,7,13,5}};
static inline float clampf(float a,float b,float c){return a<b?b:a>c?c:a;}
static inline float ss(float a,float b,float x){x=clampf((x-a)/(b-a),0,1);return x*x*(3-2*x);}
static inline float mixf(float a,float b,float t){return a+(b-a)*t;}
static inline uint32_t hs(int x,int y,int z){uint32_t h=x*374761393u+y*668265263u+z*2147483647u;h=(h^(h>>13))*1274126177u;return h^(h>>16);}
static inline float hf(int x,int y,int z){return (hs(x,y,z)&0xffffff)/16777216.f;}
static float noi(float x,float y,int s){int i=floorf(x),j=floorf(y);float u=x-i,v=y-j;u=u*u*(3-2*u);v=v*v*(3-2*v);
 return mixf(mixf(hf(i,j,s),hf(i+1,j,s),u),mixf(hf(i,j+1,s),hf(i+1,j+1,s),u),v);}
static float fbm(float x,float y,int s){float a=0,w=.5;for(int i=0;i<4;i++){a+=w*noi(x,y,s+i);x*=2.03;y*=2.03;w*=.5;}return a/.9375f;}
// colour ramps: every pixel comes from one of these
typedef struct{int n;uint32_t c[12];}Ramp;
static const Ramp SPACE={6,{0x05060f,0x0a0b1c,0x12122e,0x1e1840,0x33205a,0x4e2c70}};
static const Ramp FIRE={11,{0x05060f,0x2a0f2e,0x581a35,0x8f2434,0xc53a2c,0xe8622a,0xf78f32,0xfdbb4a,0xffdd74,0xfff3b0,0xfffdf0}};
static const Ramp ICE={11,{0x05060f,0x15193f,0x232c70,0x2f4bab,0x3a78d8,0x4aa6ee,0x74cdf6,0xa4e6fb,0xcdf5fd,0xeafcff,0xffffff}};
static inline void put(int x,int y,uint32_t c){if(x<0||y<0||x>=W||y>=H)return;fb[y][x][0]=c>>16;fb[y][x][1]=c>>8;fb[y][x][2]=c;}
static inline uint32_t rampc(const Ramp*r,float v,int x,int y){v=clampf(v,0,1)*(r->n-1);float d=(bay[y&3][x&3]+.5f)/16-.5f;int i=floorf(v+.5f+d*.75f);if(i<0)i=0;if(i>=r->n)i=r->n-1;return r->c[i];}
static const uint8_t F[][7]={{14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},{14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},{7,2,2,2,2,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},{17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},{30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,27,17},{17,17,10,4,10,17,17},{17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
{14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,6,8,16,31},{30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,30,1,1,17,14},{6,8,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,2,12},
{0,0,0,0,0,12,12},{14,17,1,6,4,0,4},{4,4,4,4,4,0,4},{0,0,0,31,0,0,0},{16,24,28,30,28,24,16},{4,4,8,0,0,0,0}};
static int gi(char c){if(c>='A'&&c<='Z')return c-'A';if(c>='0'&&c<='9')return 26+c-'0';switch(c){case'.':return 36;case'?':return 37;case'!':return 38;case'-':return 39;case'>':return 40;case'\'':return 41;}return -1;}
static int tw(const char*s,int k){return strlen(s)*6*k-k;}
static void glyphs(int x,int y,const char*s,int k,uint32_t c){for(;*s;s++,x+=6*k){int g=gi(*s);if(g<0)continue;for(int j=0;j<7;j++)for(int i=0;i<5;i++)if(F[g][j]>>(4-i)&1)for(int a=0;a<k;a++)for(int b=0;b<k;b++)put(x+i*k+a,y+j*k+b,c);}}
static void text(int x,int y,const char*s,int k,uint32_t c){int o=k>1?2:1;for(int a=-o;a<=o+(k>1);a++)for(int b=-o;b<=o;b++)glyphs(x+b,y+a,s,k,0x05060f);glyphs(x,y,s,k,c);}
static void ctext(int y,const char*s,int k,uint32_t c){text((W-tw(s,k))/2,y,s,k,c);}
static void typed(int y,const char*s,int k,uint32_t c,float t){char b[64];int n=strlen(s),m=t*32;if(m<=0)return;if(m>n)m=n;memcpy(b,s,m);b[m]=0;text((W-tw(s,k))/2,y,b,k,c);}
static void line(int x0,int y0,int x1,int y1,uint32_t c){int dx=abs(x1-x0),sx=x0<x1?1:-1,dy=-abs(y1-y0),sy=y0<y1?1:-1,e=dx+dy;for(;;){put(x0,y0,c);if(x0==x1&&y0==y1)break;int f=2*e;if(f>=dy){e+=dy;x0+=sx;}if(f<=dx){e+=dx;y0+=sy;}}}
// label at (lx,ly) with elbow leader to (x,y)
static void callout(int lx,int ly,const char*s,int x,int y,float t){if(t<=0)return;float g=clampf(t*4,0,1);int cx=lx+tw(s,1)/2,y0=ly<y?ly+9:ly-3;
 int ex=cx+(x-cx)*g,ey=y0+(y-y0)*g;for(int o=1;o>=0;o--)line(cx+o,y0+o,ex+o,ey+o,o?0x05060f:0xdfe8ff);if(g>=1)for(int a=-1;a<2;a++)for(int b=-1;b<2;b++)put(x+a,y+b,0xffffff);
 char b[48];int n=strlen(s),m=t*40;if(m>n)m=n;memcpy(b,s,m);b[m]=0;text(lx,ly,b,1,0xffffff);}
static void brackets(int x,int y,int r,uint32_t c){int L=r/3;for(int q=0;q<4;q++){int sx=q&1?1:-1,sy=q&2?1:-1;for(int w=0;w<2;w++)for(int i=0;i<L;i++){put(x+sx*(r-i),y+sy*(r-w),c);put(x+sx*(r-w),y+sy*(r-i),c);}}}
static void stamp(const char*s,float t,int f){if(t<0)return;int on=t>.7f||((f/4)&1);if(!on)return;glyphs(14,40,">",1,0);text(14,40,">>",1,0xffffff);text(30,40,s,1,0xffffff);}
static void bar(int x,int y,int w,const char*s,float v,const Ramp*r){text(x,y,s,1,0xffffff);y+=11;for(int j=-1;j<7;j++)for(int i=-1;i<=w;i++)put(x+i,y+j,(j<0||j==6||i<0||i==w)?0xdfe8ff:0x12122e);
 int n=v*w+.5f;for(int j=0;j<6;j++)for(int i=0;i<n;i++)if((i+1)%6)put(x+i,y+j,r->c[(j==0?8:j<4?6:4)*(r->n-1)/10]);}
// lensed 2D backdrop; bh at (bx,by), einstein radius e px
static void backdrop(float ox,float oy,float bx,float by,float e,int f){
#pragma omp parallel for
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){float dx=x-bx,dy=y-by,r2=dx*dx+dy*dy+1,k=1-e*e/r2;float X=bx+dx*k+ox,Y=by+dy*k+oy;
  float n=fbm(X*.011f,Y*.011f,3),m=fbm(X*.03f+9,Y*.03f,17);float band=expf(-powf((Y*.8f+X*.55f-330)/120,2));
  put(x,y,rampc(&SPACE,clampf((n*.7f+m*.5f-.42f)*(.35f+1.25f*band),0,1),x,y));
  int cx=floorf(X/9),cy=floorf(Y/9);float h=hf(cx,cy,71);if(h<.16f+.2f*band){int px=cx*9+hs(cx,cy,5)%8,py=cy*9+hs(cx,cy,6)%8;int ix=floorf(X),iy=floorf(Y);float b=hf(cx,cy,8);
   int tk=b>.8f&&((f/7+hs(cx,cy,2))%9)<7;uint32_t c=b>.9f?0xffffff:b>.75f?0xffdd74:b>.55f?0xa4e6fb:b>.3f?0x6a62a8:0x3d3870;
   if(ix==px&&iy==py)put(x,y,c);else if(tk&&b>.93f&&abs(ix-px)+abs(iy-py)==1)put(x,y,0x6a62a8);}}}
static float den[H][W],hot[H][W];
static inline void splat(float x,float y,float w,float h){int i=floorf(x),j=floorf(y);if(i<0||j<0||i>=W||j>=H)return;den[j][i]+=w;hot[j][i]+=w*h;}
static void gas(float gain){static float g[H][W];
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){float s=0,w=0;for(int a=-1;a<2;a++)for(int b=-1;b<2;b++){int yy=y+a,xx=x+b;if(yy<0||xx<0||yy>=H||xx>=W)continue;float k=(a?1:2)*(b?1:2);s+=k*den[yy][xx];w+=k;}g[y][x]=s/w*.8f+den[y][x]*.2f;}
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){float d=g[y][x]*gain;if(d<.06f)continue;float v=1-expf(-d);float hs_=0,ds_=0;for(int a=-1;a<2;a++)for(int b=-1;b<2;b++){int yy=y+a,xx=x+b;if(yy<0||xx<0||yy>=H||xx>=W)continue;hs_+=hot[yy][xx];ds_+=den[yy][xx];}float h=ds_>0?hs_/ds_:0;v=.16f+.84f*v;if(h>.55f)put(x,y,rampc(&ICE,v*.8f+.2f,x,y));else put(x,y,rampc(&FIRE,v*(.8f+.25f*h),x,y));}}
static void hole(float bx,float by,float r){for(int y=by-r-4;y<=by+r+4;y++)for(int x=bx-r-4;x<=bx+r+4;x++){float d=hypotf(x-bx,y-by);if(d<r)put(x,y,0x000000);else if(d<r+1.3f)put(x,y,0xfff3b0);else if(d<r+2.6f)put(x,y,(x+y)&1?0xf78f32:0xc53a2c);}}
