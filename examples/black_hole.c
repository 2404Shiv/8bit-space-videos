#include "eng.h"
#define FPS 30
#define N 110000
static float px[N],py[N],vx[N],vy[N],pz[N];static uint8_t al[N];static float wt[N];static float T=0,Trel=-1,cx0,cy0,cvx,cvy;
static const float RS=.3f,RP=1.5f,RST=.5f;static int accreted=0;
static void init(){float r=6.2f,L=RP*sqrtf(2/(RP-RS)),v=sqrtf(2/(r-RS)),vt=L/r,vr=-sqrtf(v*v-vt*vt);float a=2.05f;
 cx0=r*cosf(a);cy0=r*sinf(a);cvx=vr*cosf(a)-vt*sinf(a);cvy=vr*sinf(a)+vt*cosf(a);
 for(int i=0;i<N;i++){float x,y,z;do{x=drand48()*2-1;y=drand48()*2-1;z=drand48()*2-1;}while(x*x+y*y+z*z>1);px[i]=x*RST;py[i]=y*RST;pz[i]=z*RST;al[i]=1;{float n=fbm(x*3.2f+9+z,y*3.2f+9,50),q=fbm(x*7+30,y*7+z*2,63);wt[i]=clampf(1+4.2f*(n-.5f)+2.4f*(q-.5f),.12f,2.6f);}}}
static void step(float dt){
 if(Trel<0){float r=hypotf(cx0,cy0),g=-1/((r-RS)*(r-RS)*r);cvx+=g*cx0*dt;cvy+=g*cy0*dt;cx0+=cvx*dt;cy0+=cvy*dt;
  if(hypotf(cx0,cy0)<1.75f){Trel=T;for(int i=0;i<N;i++){px[i]+=cx0;py[i]+=cy0;vx[i]=cvx+(drand48()-.5)*.03;vy[i]=cvy+(drand48()-.5)*.03;}}}
 else{float age=T-Trel;
#pragma omp parallel for
 for(int i=0;i<N;i++)if(al[i]){float x=px[i],y=py[i],r=sqrtf(x*x+y*y);if(r<RS*1.45f){al[i]=0;continue;}float g=-1/((r-RS)*(r-RS)*r);vx[i]+=g*x*dt;vy[i]+=g*y*dt;
  if(age>7&&r<3.6f){float E=.5f*(vx[i]*vx[i]+vy[i]*vy[i])-1/(r-RS);if(E<-.02f){float vc=sqrtf(r)/(r-RS)*.982f,k=.11f*dt*(1+ (r<2)),tx=-y/r*vc,ty=x/r*vc;vx[i]+=(tx-vx[i])*k;vy[i]+=(ty-vy[i])*k;pz[i]*=1-.05f*dt;}}
  px[i]+=vx[i]*dt;py[i]+=vy[i]*dt;}}
 T+=dt;}
static float simT(float t){ // screen seconds -> sim time
 float s=t-5; if(s<0)return 0; if(s<4)return s*2.35f; if(s<9)return 9.4f+(s-4)*1.9f; return 18.9f+(s-9)*5.2f;}
static void simscene(float t,int f){
 float S=mixf(46,42,ss(7,9.5,t));S=mixf(S,30,ss(10.5,13.5,t));S=mixf(S,47,ss(16.5,20.5,t));float bx=mixf(172,135,ss(8,12,t)),by=mixf(158,215,ss(6.5,11,t));
 float sh=(t>8.6f&&t<9.6f)?2*sinf(f*2.3f)*(9.6f-t):0;bx+=sh;
 backdrop(t*3,t*1.5f,bx,by,RS*S*1.9f,f);
 memset(den,0,sizeof den);memset(hot,0,sizeof hot);float q=.72f;
 for(int i=0;i<N;i++)if(al[i]){float x=px[i],y=py[i];if(Trel<0){x+=cx0;y+=cy0;}float r=hypotf(x,y);float X=bx+x*S,Y=by+y*S*q-pz[i]*S*.7f;
  if(y<0&&hypotf(X-bx,Y-by)<RS*S*1.3f)continue;float h=Trel<0?0:clampf((1.55f-r)/.6f,0,1)*ss(4,16,T-Trel);splat(X,Y,wt[i],h);}
 float K=S*S/(33.f*33.f);gas((Trel<0?.030f:mixf(.042f,.62f,ss(1,13,T-Trel)))*K*1.0f);
 if(Trel<0){float X0=bx+cx0*S,Y0=by+cy0*S*q,R=RST*S,ds=hypotf(cx0,cy0),k=ss(3.6f,1.8f,ds)*.0f+(1-ss(1.8f,3.6f,ds))*.22f,an=atan2f(by-Y0,bx-X0),ca=cosf(an),sa=sinf(an);
  for(int y=Y0-R*2.4f;y<=Y0+R*2.4f;y++)for(int x=X0-R*2.4f;x<=X0+R*2.4f;x++){float dx=x-X0,dy=y-Y0,a=(dx*ca+dy*sa)/(1+k),b=(-dx*sa+dy*ca)*(1+k*.45f),u=hypotf(a,b)/R;
   if(u<1){float z=sqrtf(1-u*u),n=fbm(a/R*3.2f/(.5f+z*.5f)+t*.9f,b/R*3.2f/(.5f+z*.5f),50),sp=ss(.64f,.74f,fbm(a/R*1.6f+t*.45f+3,b/R*1.6f,82));put(x,y,rampc(&FIRE,u>.94f?.38f:clampf(.42f+.42f*z+.6f*(n-.5f)-.4f*sp,.25f,.97f),x,y));}
   else{float g=expf(-(u-1)*5)*(.45f+.6f*noi(atan2f(b,a)*4+20,t*2-u*3,7));if(g>.14f)put(x,y,rampc(&FIRE,g*.55f,x,y));}}}
 // hole under front gas: redraw only where no front particles
 {float r=RS*S*1.25f;static float fr[H][W];memset(fr,0,sizeof fr);for(int i=0;i<N;i++)if(al[i]&&Trel>=0&&py[i]>0){int X=bx+px[i]*S,Y=by+py[i]*S*q-pz[i]*S*.7f;if(X>=0&&Y>=0&&X<W&&Y<H)fr[Y][X]+=1;}
  static uint8_t sv[H][W][3];memcpy(sv,fb,sizeof fb);hole(bx,by,r);for(int y=by-r-4;y<=by+r+4;y++)for(int x=bx-r-4;x<=bx+r+4;x++)if(y>0&&fr[y][x]*.2f*K>.5f)memcpy(fb[y][x],sv[y][x],3);}
 float alive=Trel<0?1:clampf(1-(T-Trel)/2.6f,0,1);
 if(t<14){stamp("HOURS",t-5.1f,f);bar(14,54,90,"STAR",alive,&FIRE);}else stamp("WEEKS",t-14,f);
 if(Trel<0){int X=bx+cx0*S,Y=by+cy0*S*q;if(t<8)brackets(X,Y,RST*S+9,(f/5)&1?0xffffff:0xff5a4a);if(t>5.6f&&t<7.8f)callout(30,Y-72>90?Y-72:90,"STAR LIKE OUR SUN",X,Y-6,t-5.6f);}
 if(t>5.5f&&t<8.4f){typed(372,"IT DRIFTS",2,0xffffff,t-5.5f);typed(390,"TOO CLOSE",2,0xffdd74,t-5.9f);}
 if(t>9.2f&&t<13.6f){typed(372,"GRAVITY RIPS IT",2,0xffffff,t-9.2f);typed(390,"INTO A STREAM",2,0xffdd74,t-9.6f);}
 if(t>14.4f&&t<17.4f){typed(372,"HALF ESCAPES",2,0xffffff,t-14.4f);typed(390,"FOREVER",2,0xa4e6fb,t-14.8f);}
 if(t>17.8f&&t<21){typed(372,"THE REST",2,0xffffff,t-17.8f);typed(390,"FALLS BACK",2,0xffdd74,t-18.1f);}
 if(t>10.2f&&t<13.4f)callout(150,120,"BLACK HOLE",bx+4,by-RS*S*1.25f,t-10.2f);
 if(t>18.4f&&t<20.9f)callout(24,110,"GAS HITS ITSELF",bx-72,by-26,t-18.4f);
 {static int rf=-1;if(Trel>=0&&rf<0)rf=f;if(rf>=0&&f-rf<4)for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(f-rf<2||((x+y)&1))put(x,y,0xfffdf0);}
}
static void hook(float t,int f){
 float in=ss(0,1.3f,t),bx=mixf(300,203,in),by=mixf(96,122,in),R=118,sx=mixf(92,82,ss(2,5,t)),sy=318;float br=25+2*ss(2.5f,5,t);
 float pull=ss(1.9f,4.6f,t);float sh=pull*1.4f*sinf(f*2.1f);sx+=sh;
 backdrop(t*4,0,bx,by,44,f);
 float ang=atan2f(by-sy,bx-sx);
#pragma omp parallel for
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){float dx=x-sx,dy=y-sy,r=hypotf(dx,dy),a=atan2f(dy,dx),da=remainderf(a-ang,2*PI);
  float RR=R*(1+pull*(.34f*expf(-da*da/.05f)+.13f*expf(-da*da/.5f))-pull*.05f)+1.6f*sinf(a*14+t*3)*noi(a*6+20,t*1.2f,4);
  float u=r/RR;if(u<1){float z=sqrtf(1-u*u);float lon=dx/RR/(.45f+z*.55f),lat=dy/RR/(.45f+z*.55f);float X=lon*7+t*.35f-pull*da*0,Y=lat*7;
    float wx=fbm(X*.6f,Y*.6f+t*.2f,40)*3,wy=fbm(X*.6f+5,Y*.6f-t*.2f,44)*3;float n=fbm(X*1.3f+wx,Y*1.3f+wy,50);float c=1-fabsf(2*noi(X*2.1f+wx,Y*2.1f+wy,60)-1);
    float sp=ss(.66f,.76f,fbm(X*.55f+3,Y*.55f+7,80));float v=.36f+.42f*z+.42f*(n-.5f)+.13f*c-.55f*sp+.22f*pull*expf(-da*da/.12f)*u;v=clampf(v,.2f,.97f);
    if(u>.985f)v=.3f;put(x,y,rampc(&FIRE,v,x,y));}
  else{float g=expf(-(u-1)*9)*(.5f+.6f*noi(a*9+30,t*1.5f-u*4,7));if(g>.12f)put(x,y,rampc(&FIRE,g*.55f,x,y));}}
 memset(den,0,sizeof den);memset(hot,0,sizeof hot);
 if(pull>0){float tx=sx+cosf(ang)*R*(1+.30f*pull),ty=sy+sinf(ang)*R*(1+.30f*pull);
  for(int i=0;i<26000;i++){float s=hf(i,1,1)+t*(.45f+.12f*hf(i,2,1));s-=floorf(s);float lead=ss(1.9f,3.4f,t)*1.05f;if(s>lead)continue;float w=(hf(i,3,1)+hf(i,4,1)-1);
   float X,Y,hh=0;if(s<.5f){float q=s*2;float ex=bx-br*2.1f,ey=by+6;float mx=(tx+ex)/2-14,my=(ty+ey)/2;X=(1-q)*(1-q)*tx+2*q*(1-q)*mx+q*q*ex;Y=(1-q)*(1-q)*ty+2*q*(1-q)*my+q*q*ey;float wd=mixf(26,5,sqrtf(q));X+=w*wd;Y+=w*wd*.55f;}
   else{float q=(s-.5f)*2,th=PI-q*7.5f,rr=br*mixf(2.1f,1.15f,q)+w*5;X=bx+cosf(th)*rr;Y=by+6*(1-q)-sinf(th)*rr*.42f;hh=q;if(sinf(th)>0&&hypotf(X-bx,Y-by)<br)continue;}
   splat(X,Y,1,hh);}
 }
 hole(bx,by,br);gas(.34f);
 if(t>1.25f&&t<4.9f){float k=ss(1.25f,1.7f,t);brackets(sx+22,sy-8,mixf(190,96,k),((f/5)&1)&&t<2.6f?0xff5a4a:0xffffff);}
 if(t<3.9f){ctext(196-150,"HOW A BLACK HOLE",2,0xffffff);ctext(64,"EATS A STAR",3,0xffdd74);}
}
// ray-traced Schwarzschild hole (rs=1)
static void close_(float t,int f){float lt=t-21;float D=mixf(26,15.5f,ss(0,3.2f,lt)),fade=1-.93f*ss(29.3f,32.2f,t),inc=mixf(.36f,.17f,ss(0,7,lt)),roll=-.34f;D=mixf(D,20,ss(29,32.5f,t));
 float flare=1+.35f*expf(-fabsf(lt-2.2f)*2.2f);float ci=cosf(inc),si=sinf(inc),cr=cosf(roll),sr=sinf(roll);
#pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){float sx=(x-135)/205.f,sy=(218-y)/205.f;float ux=sx*cr-sy*sr,uy=sx*sr+sy*cr;
  float X=0,Y=D*si,Z=-D*ci;float dx=ux,dy=uy*ci-si,dz=uy*si+ci;float l=1/sqrtf(dx*dx+dy*dy+dz*dz);dx*=l;dy*=l;dz*=l;
  float hx=Y*dz-Z*dy,hy=Z*dx-X*dz,hz=X*dy-Y*dx,h2=hx*hx+hy*hy+hz*hz;float lum=0,tr=1;int cap=0;float ht=0;
  for(int i=0;i<420;i++){float r2=X*X+Y*Y+Z*Z,r=sqrtf(r2);if(r<1.02f){cap=1;break;}if(r>D*1.3f&&i>20&&X*dx+Y*dy+Z*dz>0)break;float dt=clampf(r*.075f,.03f,1.2f);float k=-1.5f*h2/(r2*r2*r);dx+=k*X*dt;dy+=k*Y*dt;dz+=k*Z*dt;float oY=Y,oX=X,oZ=Z;X+=dx*dt;Y+=dy*dt;Z+=dz*dt;
   if(oY*Y<0){float q=oY/(oY-Y),px_=oX+(X-oX)*q,pz_=oZ+(Z-oZ)*q,R=hypotf(px_,pz_);if(R>2.7f&&R<10.5f){float ph=atan2f(pz_,px_),om=2.6f/powf(R,1.5f);float e=0;for(int p=0;p<2;p++){float cy=lt*.4f+p*.5f,fr=cy-floorf(cy);float a=ph+om*(fr*2.5f)*1.9f;float ca=cosf(a),sa=sinf(a);
       float n=fbm(R*2.6f+ca*1.3f,sa*1.3f+R*.4f+floorf(cy)*7+p*31,90)*.6f+.4f*fbm(ca*R*.8f,sa*R*.8f,120+p);e+=n*(1-fabsf(2*fr-1));}
     float v=.0f+sqrtf(.5f/(R-1));float ph_=(-pz_*dx+px_*dz)/R;float g=1/(1+v*ph_*1.0f);float I=powf(2.9f/R,1.35f)*ss(2.7f,3.2f,R)*(1-ss(7.5f,10.5f,R))*ss(.22f,.75f,e)*2.6f*g*g*g*flare*fade;lum+=tr*I;ht+=tr*I*(g>1.12f&&R<5.2f);tr*=.45f;}}}
  if(lum>.045f){float v=1-expf(-lum*1.25f);if(ht/lum>.5f&&v>.62f)put(x,y,rampc(&ICE,.35f+.65f*v,x,y));else put(x,y,rampc(&FIRE,.1f+.9f*v,x,y));continue;}
  if(cap){put(x,y,0);continue;}
  float l2=sqrtf(dx*dx+dy*dy+dz*dz);float U=atan2f(dx,dz)*200,V=asinf(clampf(dy/l2,-1,1))*200;float n=fbm(U*.012f+40,V*.012f+40,3),m=fbm(U*.03f+60,V*.03f+60,17);float band=expf(-powf((V+U*.5f+20)/70,2));
  put(x,y,rampc(&SPACE,clampf((n*.7f+m*.5f-.44f)*(.35f+1.25f*band),0,1),x,y));
  int cx=floorf(U/8),cy=floorf(V/8);float h=hf(cx,cy,71);if(h<.22f+.2f*band){float qx=cx*8+2+hs(cx,cy,5)%5,qy=cy*8+2+hs(cx,cy,6)%5;if(hypotf(U-qx,V-qy)<.75f){float b=hf(cx,cy,8);put(x,y,b>.8f?0xffffff:b>.6f?0xffdd74:b>.4f?0xa4e6fb:0x6a62a8);}}}
 if(lt<.12f)for(int y=0;y<H;y++)for(int x=0;x<W;x++)if((x+y)&1)put(x,y,0xfffdf0);
 if(t<29.2f)stamp("MONTHS",lt,f);else stamp("YEARS",t-29.2f,f);
 if(t<29.2f)bar(14,54,90,"BRIGHTNESS",ss(0,2.6f,lt),&ICE);else bar(14,54,90,"BRIGHTNESS",mixf(1,.03f,ss(29.3f,32.2f,t)),&ICE);
 if(lt>.5f&&lt<3.6f){typed(372,"FRICTION HEATS",2,0xffffff,lt-.5f);typed(390,"THE GAS",2,0xffdd74,lt-.95f);}
 if(lt>4&&lt<7.9f){typed(372,"IT CAN OUTSHINE",2,0xffffff,lt-4);typed(390,"ITS WHOLE GALAXY",2,0xa4e6fb,lt-4.45f);}
 if(lt>3.4f&&lt<7.9f){callout(22,104,"EVENT HORIZON",132,212,lt-3.4f);callout(166,308,"HOT GAS DISK",190,246,lt-3.9f);}
 if(t>29.6f&&t<32.2f){typed(372,"THEN IT GOES",2,0xffffff,t-29.6f);typed(390,"DARK AGAIN",2,0xffdd74,t-30);}
 if(t>32.0f){float k=ss(32,34.6f,t);int X=mixf(-14,58,k),Y=mixf(400,330,k),R=11;for(int y=-R-5;y<=R+5;y++)for(int x=-R-5;x<=R+5;x++){float d=hypotf(x,y);if(d<R)put(X+x,Y+y,rampc(&FIRE,.55f+.4f*sqrtf(1-d*d/R/R)+.3f*(noi(x*.35f+t,y*.35f,9)-.5f),X+x,Y+y));else if(d<R+4&&hf(x,y,f/4)>.55f)put(X+x,Y+y,0x8f2434);}
  if(t>32.8f)brackets(X,Y,(int)mixf(44,20,ss(32.8f,33.3f,t)),(f/4)&1?0xff5a4a:0xffffff);
  if(t>33.1f){typed(378,"NEW TARGET",2,0xff5a4a,t-33.1f);}}
}
int main(int c,char**v){int a=c>1?atoi(v[1]):0,b=c>2?atoi(v[2]):35*FPS,st=c>3?atoi(v[3]):1;srand48(4);init();
 for(int f=a;f<b;f+=st){float t=f/(float)FPS;if(t>=5&&t<21){float g=simT(t);while(T<g)step(.02f);}
  if(t<5)hook(t,f);else if(t<21)simscene(t,f);else close_(t,f);fwrite(fb,1,sizeof fb,stdout);}}
