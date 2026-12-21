// articulated pixel astronaut, drawn to its own buffer so it can burn / crumble
static uint32_t ab[H][W];static uint8_t am[H][W];
static const Ramp SUIT={8,{0x1b1a33,0x3a3c66,0x5f6a94,0x8b9abb,0xb4c2d6,0xd8e2ec,0xf2f7fb,0xffffff}};
static const Ramp ORNG={6,{0x3a1430,0x7a2436,0xb93e30,0xe8622a,0xf78f32,0xfdbb4a}};
static const Ramp DARK={5,{0x0d0c1c,0x1b1a33,0x2c2d50,0x474c78,0x6f7aa6}};
static const Ramp GOLD={7,{0x2a1030,0x6b2a3a,0xb5542f,0xe8932f,0xfdc64f,0xffe89a,0xffffff}};
static inline void ap(int x,int y,uint32_t c){if(x<0||y<0||x>=W||y>=H)return;ab[y][x]=c;am[y][x]=1;}
static void limb(float x0,float y0,float x1,float y1,float r0,float r1,const Ramp*R,float bias,int seam){
 float m=fmaxf(r0,r1)+2;int ax=floorf(fminf(x0,x1)-m),bx=ceilf(fmaxf(x0,x1)+m),ay=floorf(fminf(y0,y1)-m),by=ceilf(fmaxf(y0,y1)+m);float dx=x1-x0,dy=y1-y0,l2=dx*dx+dy*dy+1e-4f;
 for(int y=ay;y<=by;y++)for(int x=ax;x<=bx;x++){float t=clampf(((x-x0)*dx+(y-y0)*dy)/l2,0,1),px_=x0+dx*t,py_=y0+dy*t,r=mixf(r0,r1,t),ex=x-px_,ey=y-py_,d=hypotf(ex,ey);
  if(d>r+1.1f)continue;if(d>r){ap(x,y,0x0d0c1c);continue;}float nx=ex/r,ny=ey/r,nz=sqrtf(fmaxf(0,1-nx*nx-ny*ny));float v=.30f+.55f*clampf(-.5f*nx-.62f*ny+.6f*nz,0,1)+bias;
  if(seam&&fabsf(sinf(t*seam*PI))<.22f)v-=.16f;ap(x,y,rampc(R,v,x,y));}}
typedef struct{float x,y,s,rot,fl;int crack;float t;}Astro;
static void astro(Astro A){memset(am,0,sizeof am);float c=cosf(A.rot),s=sinf(A.rot),k=A.s;
#define PX(u,v) (A.x+((u)*c-(v)*s)*k)
#define PY(u,v) (A.y+((u)*s+(v)*c)*k)
#define LB(a,b,d,e,r0,r1,R,bi,sm) limb(PX(a,b),PY(a,b),PX(d,e),PY(d,e),(r0)*k,(r1)*k,R,bi,sm)
 float t=A.t,f=A.fl;
 // arms & legs: side -1 is behind
 for(int q=0;q<2;q++){int sd=q?1:-1;float b=q?0:-.14f;
  float h=sd*(.42f+.22f*f*sinf(t*6.1f+q*2.4f)),kn=h-sd*.25f+.7f*f*sinf(t*7.3f+q*1.9f+1);float hx=sd*7,hy=17,kx=hx+sinf(h)*17,ky=hy+cosf(h)*17,fx=kx+sinf(kn)*15,fy=ky+cosf(kn)*15;
  LB(hx,hy,kx,ky,7.2f,6.2f,&SUIT,b,3);LB(kx,ky,fx,fy,6.2f,5.4f,&SUIT,b,3);LB(kx-1,ky-1,kx+1,ky+1,5.2f,5.2f,&ORNG,b,0);LB(fx,fy,fx+sinf(kn)*3+sd*4,fy+cosf(kn)*4,6,5,&DARK,b+.1f,0);
  if(!q){LB(-13,-12,-13,12,7,7,&DARK,.05f,0);LB(13,-12,13,12,7,7,&DARK,.05f,0);LB(0,-16,0,12,13,13,&DARK,.0f,0);}
 }
 LB(0,-6,0,14,14,12,&SUIT,0,0);LB(-9,15,9,15,3,3,&ORNG,0,0);
 // chest pack
 for(int v=-3;v<=8;v++)for(int u=-8;u<=8;u++)for(int e=0;e<2;e++){float uu=u+e*.5f;int X=roundf(PX(uu,v)),Y=roundf(PY(uu,v));int ed=(v==-3||v==8||u==-8||u==8);uint32_t cl=ed?0x1b1a33:0x5f6a94;if(!ed&&v>=0&&v<=2&&u<-1)cl=((int)(t*4)&1)?0xff5a4a:0x7a2436;if(!ed&&v>=0&&v<=2&&u>1)cl=0x4aa6ee;if(!ed&&v==5&&(u&1))cl=0x1b1a33;ap(X,Y,cl);}
 for(int q=0;q<2;q++){int sd=q?1:-1;float a=sd*(2.05f+.45f*f*sinf(t*6.7f+q*2.1f)),e=a+sd*(.35f+.7f*f*sinf(t*8.1f+q*1.3f));float x0=sd*13,y0=-10,x1=x0+sinf(a)*15,y1=y0+cosf(a)*15,x2=x1+sinf(e)*13,y2=y1+cosf(e)*13;
  LB(x0,y0,x1,y1,6.6f,5.6f,&SUIT,0,3);LB(x1,y1,x2,y2,5.6f,4.8f,&SUIT,0,3);LB(x2-sinf(e)*2,y2-cosf(e)*2,x2,y2,5,5,&ORNG,0,0);LB(x2+sinf(e)*3,y2+cosf(e)*3,x2+sinf(e)*5,y2+cosf(e)*5,5,4.4f,&DARK,.12f,0);LB(x0,y0,x0,y0,6.8f,6.8f,&ORNG,0,0);}
 LB(0,-28,0,-28,15.5f,15.5f,&SUIT,.02f,0);
 // visor
 for(int y=A.y-60*k;y<=A.y+60*k;y++)for(int x=A.x-60*k;x<=A.x+60*k;x++){float dx=(x-A.x)/k,dy=(y-A.y)/k,u=dx*c+dy*s,v=-dx*s+dy*c+27;float e=powf(fabsf(u)/11.8f,2.6f)+powf(fabsf(v)/9.2f,2.6f);if(e<1){
   if(e>.80f){ap(x,y,0x1b1a33);continue;}float w=.42f-.045f*v+.10f*sinf(u*.35f+v*.2f+t)+.05f*u*-1*.3f;if(u<-4&&u>-8&&v<-1&&v>-6)w=1;if(u>-3&&u<-1.5f&&v<-3&&v>-6)w=1;ap(x,y,rampc(&GOLD,w,x,y));}}
 if(A.crack){uint32_t K=0x0d0c1c;float P[][4]={{3,-28,-5,-34},{3,-28,10,-33},{3,-28,8,-21},{3,-28,-3,-21},{-5,-34,-9,-30},{8,-21,3,-19},{-3,-21,-9,-23},{10,-33,11,-27}};int n=A.crack>7?8:A.crack;for(int i=0;i<n;i++){int x0=PX(P[i][0],P[i][1]),y0=PY(P[i][0],P[i][1]),x1=PX(P[i][2],P[i][3]),y1=PY(P[i][2],P[i][3]);int st=24;for(int j=0;j<=st;j++)ap(x0+(x1-x0)*j/st+(int)(1.5f*(hf(i,j/5,3)-.5f)*2),y0+(y1-y0)*j/st,j%5==4?0xffffff:K);}}
}
// heat 0..1 tints toward fire; crumble 0..1 breaks pixels off upward
static void blit(float heat,float crumb,int f){static uint32_t o[H][W];memset(o,0,sizeof o);
 for(int y=H-1;y>=0;y--)for(int x=0;x<W;x++)if(am[y][x]){uint32_t c=ab[y][x];
  if(heat>0){float l=((c>>16)*.3f+((c>>8)&255)*.6f+(c&255)*.1f)/255;float hh=clampf(heat*1.5f-.6f*noi(x*.09f,y*.09f+f*.04f,33),0,1);if(hh>.12f+.05f*(bay[y&3][x&3]/4))c=rampc(&FIRE,clampf(.18f+l*.55f+hh*.25f,0,1),x,y);}
  float X=x,Y=y;if(crumb>0){float h=.55f*noi(x*.12f,y*.12f,91)+.45f*hf(x/2,y/2,92);float e=crumb*1.35f-h;if(e>0){float a=hf(x/2,y/2,93)*6.28f,sp=30+110*hf(x/2,y/2,94);X+=cosf(a)*sp*e*.7f+18*sinf(e*7+a)*e;Y+=-sp*e*1.5f+sinf(a)*20*e;if(e>.4f+.6f*hf(x/2,y/2,95))continue;c=FIRE.c[(int)clampf(10-e*9,3,10)];}}
  int i=X,j=Y;if(i>=0&&j>=0&&i<W&&j<H)o[j][i]=c|0x1000000;}
 for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(o[y][x])put(x,y,o[y][x]&0xffffff);}
