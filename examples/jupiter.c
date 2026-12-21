#include "eng.h"
#include "astro.h"
#define FPS 30
#define DUR 36
static const Ramp JUP={9,{0x140b18,0x3a1a26,0x6e3426,0xa05a34,0xc98550,0xe2ad74,0xf0d2a2,0xfaeccf,0xffffff}};
typedef struct{uint32_t sky[7],cl[7];}Zone;
static const Zone ZN[6]={
 {{0x0b1440,0x16296a,0x254a96,0x3f77bd,0x6ba6d8,0x9fd0ea,0xd2effa},{0x5a6fa6,0x8b97c0,0xb9b6cc,0xddd0cc,0xf3e6cf,0xfdf6e3,0xffffff}},   // blue sky, ammonia
 {{0x2a1220,0x4a1f28,0x74342c,0x9c5236,0xbf7546,0xd99a60,0xeec084},{0x3a1626,0x6b2b2c,0x984530,0xc0673c,0xdc8e54,0xf0b87a,0xfde0ac}},   // rust
 {{0x0a0f24,0x111a38,0x1a294e,0x273c66,0x385580,0x4f7399,0x7098b4},{0x0c1228,0x1a2444,0x2c3c62,0x455a82,0x667fa2,0x8fa8c0,0xc4d6e2}},   // storm
 {{0x070409,0x10070f,0x1d0b16,0x30101c,0x4a1820,0x6a2424,0x8c3626},{0x0a050c,0x190a14,0x2c101c,0x441822,0x622428,0x86342a,0xb04c30}},   // dark
 {{0x2a0a1c,0x5a1424,0x92262a,0xc4442c,0xe87030,0xf9a240,0xfdd06a},{0x4a1022,0x86202a,0xbe3c2c,0xe6682e,0xf99a3c,0xfdc860,0xfff0b0}},   // furnace
 {{0x141830,0x283252,0x455678,0x6c809e,0x9aaec2,0xc8d8e2,0xf4fbff},{0x1c2240,0x36446a,0x5c7296,0x8ca4bc,0xbccfdc,0xe4f0f5,0xffffff}}}; // metal
static uint32_t mixc(uint32_t a,uint32_t b,float t){int r=0;for(int s=0;s<24;s+=8)r|=(int)mixf((a>>s)&255,(b>>s)&255,t)<<s;return r;}
static float zoneAt(float t){static const float K[][2]={{3.6,0},{8.2,0},{9.4,1},{12,1},{13.2,2},{18,2},{19.2,3},{23.6,3},{25.5,4},{28.2,4},{29.4,5},{40,5}};for(int i=1;i<12;i++)if(t<K[i][0])return mixf(K[i-1][1],K[i][1],clampf((t-K[i-1][0])/(K[i][0]-K[i-1][0]),0,1));return 5;}
static float interp(const float(*K)[2],int n,float t){if(t<=K[0][0])return K[0][1];for(int i=1;i<n;i++)if(t<K[i][0]){float u=(t-K[i-1][0])/(K[i][0]-K[i-1][0]);float a=K[i-1][1],b=K[i][1];return a>50&&b>4*a?a*powf(b/a,u):mixf(a,b,u);}return K[n-1][1];}
static float flash=0;static int bseed=0;
static void clouds(float t,int f){float z=zoneAt(t);int zi=z;float zf=z-zi;if(zi>4){zi=4;zf=1;}Ramp S={7},C={7};for(int i=0;i<7;i++){S.c[i]=mixc(ZN[zi].sky[i],ZN[zi+1].sky[i],zf);C.c[i]=mixc(ZN[zi].cl[i],ZN[zi+1].cl[i],zf);}
 float metal=ss(4.2f,5,z),wind=ss(4,5.2f,t)*(1-ss(8.6f,9.6f,t));float glow=ss(2.8f,4,z);
 float speed=1-.55f*ss(23.5f,29.5f,t);static float sc=0;static float lt=-1;if(lt<0)lt=t;sc+=(t-lt)*speed*0+0;lt=t;float d=t<23.5f?t:23.5f+(t-23.5f)*.6f;
#pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){float v;uint32_t c;
  if(metal>0&&(metal>=1||hf(x/3,y/3,7)<metal)){ // liquid metal: folded reflective waves
   float X=x*.013f,Y=y*.022f+d*.7f;float a=fbm(X+t*.12f,Y,11)*3.2f,b=fbm(X+a,Y-a*.6f+t*.1f,15);float q=fabsf(sinf((b*3.1f+a*.9f+Y*.35f)*PI));v=powf(q,2.2f)*.82f+.1f+.25f*(b-.5f);c=rampc(&S,v,x,y);put(x,y,c);continue;}
  v=.88f-(float)y/H*.75f;if(glow>0)v=mixf(v,.12f+.8f*(float)y/H,glow);v+=.22f*(fbm(x*.009f,y*.012f+d*.5f,5)-.5f);v+=flash*.35f;c=rampc(&S,v,x,y);
  for(int L=0;L<4;L++){float C0=(float[]){15,21,30,46}[L],sp=(float[]){40,85,160,310}[L];float X=x+L*977+wind*t*(40+L*45)+8*t,Y=y+d*sp+L*533;
   X+=3*(noi(x*.09f+L*9,(y+d*sp)*.09f,61)-.5f)*(1+L*.5f);int ci=floorf(X/C0),cj=floorf(Y/C0);float best=-1e9f,bv=0;
   for(int q=-1;q<=2;q++)for(int p=-1;p<=1;p++){int a=ci+p,b=cj+q;float cx=(a+.5f+.7f*(hf(a,b,L+30)-.5f))*C0,cy=(b+.5f+.7f*(hf(a,b,L+40)-.5f))*C0;
     float g=fbm(cx*(.0085f-.0010f*L),cy*(.013f-.0012f*L),70+L);float th=(float[]){.50f,.545f,.585f,.655f}[L]-(z>.6f&&z<3.4f?.02f:0);if(g<th)continue;float R=C0*clampf(.42f+3.4f*(g-th),.42f,.98f);
     float dx=(X-cx)/R,dy=(Y-cy)/R,rr=dx*dx+dy*dy;if(rr>1)continue;if(cy>best){best=cy;float nz=sqrtf(1-rr);float below=fbm(cx*(.0085f-.0010f*L),(cy+C0*2.2f)*(.013f-.0012f*L),70+L)-th;float lt=glow>.5f?(dy*.6f+nz*.35f):(-dy*.55f-dx*.30f+nz*.38f);bv=.46f+.42f*lt+clampf(below*1.6f,-.16f,.14f)+.07f*(hf(a,b,55)-.5f)+(rr>.86f&&dy<0?.07f:0);}}
   if(best>-1e8f){bv-=(3-L)*.035f;bv+=flash*(.6f-.12f*L);if(z>1.5f&&z<2.6f)bv-=.13f*(1-flash);uint32_t q=rampc(&C,clampf(bv,.03f,1),x,y);c=L<2?mixc(q,rampc(&S,v,x,y),.42f-.22f*L):q;}}
  put(x,y,c);}
 // speed lines
 float str=1-ss(24,28,t);for(int i=0;i<26*str;i++){float sp=520+380*hf(i,1,8);float yy=fmodf(hf(i,2,8)*700-t*sp,700);if(yy<0)yy+=700;yy-=100;int x=hf(i,(int)((t*sp+hf(i,2,8)*700)/700),9)*W,n=10+22*hf(i,4,8);for(int j=0;j<n;j++)if((j&3)!=3)put(x+(int)(wind*j*.8f),yy+j,mixc(C.c[5],0xffffff,.4f));}}
static void boltseg(float x0,float y0,float x1,float y1,float amp,int s,int w,int dep){if(dep==0){for(int o=w;o>=0;o--)for(int q=-o;q<=o;q++)line(x0+q,y0,x1+q,y1,o>1?0x3a78d8:o==1?0xa4e6fb:0xffffff);return;}
 float mx=(x0+x1)/2+(hf(s,dep,1)-.5f)*amp,my=(y0+y1)/2+(hf(s,dep,2)-.5f)*amp*.4f;boltseg(x0,y0,mx,my,amp*.55f,s*2+1,w,dep-1);boltseg(mx,my,x1,y1,amp*.55f,s*2+2,w,dep-1);if(w>0&&dep>=3&&dep<6&&hf(s,dep,3)>.35f)boltseg(mx,my,mx+(hf(s,dep,4)-.5f)*130,my+50+50*hf(s,dep,5),amp*.5f,s*2+77,0,dep-1);}
static void probe(float x,float y,float s,float rot,int f){float c=cosf(rot),sn=sinf(rot);for(int j=-50*s;j<50*s;j++)for(int i=-50*s;i<50*s;i++){float u=(i*c+j*sn)/s,v=(-i*sn+j*c)/s;float r=hypotf(u,v*1.15f);uint32_t col=0;int on=0;float dent=3.5f*noi(atan2f(v,u)*2+9,1,6);
   if(r<20-dent){float nz=sqrtf(1-r*r/400.f);float w=.28f+.5f*clampf(-.5f*u/20-.55f*v/20+.6f*nz,0,1);if(fabsf(v)<2.2f)w-=.22f;if(fabsf(u+4)<.8f||fabsf(u-9)<.8f)w-=.16f;w-=.3f*(noi(u*.25f+3,v*.25f,55)>.62f);on=1;col=rampc(r>20-dent-1.4f?&DARK:noi(u*.13f+7,v*.13f+2,58)>.58f?&ORNG:&SUIT,w-.12f,i+90,j+90);if(u>-2&&u<4&&v>4&&v<9)col=0x1b1a33;}
   else if(r<21.2f-dent)on=1,col=0x0d0c1c;else if(v<-18&&v>-34&&fabsf(u-3*sinf(v*.2f))<.9f)on=1,col=0x8b9abb;else if(v>-37&&v<-33&&fabsf(u-1)<3)on=1,col=0xb4c2d6;
   if(fabsf(v-1)<3.2f&&fabsf(u)<25-2*noi(u*.4f+20,1,3)){on=1;col=rampc(&DARK,.9f-.15f*fabsf(v+1)-.2f*(((int)(u+40))%6==0),i+90,j+90);if(v>3.4f||v<-1.6f)col=0x0d0c1c;}
   if(on)put(x+i,y+j,col);}
 for(int i=0;i<14;i++){float a=f*.09f+i*.5f;a-=floorf(a);float q=hf(i,(int)(f*.09f+i*.5f),4)*6.28f;put(x+cosf(q)*(12+a*30)*s,y-10*s+sinf(q)*10*s-a*46*s,a<.4f?0xfff3b0:a<.7f?0xf78f32:0x8f2434);}}
static void num(char*o,float v){long n=v<0?-v:v;if(n>=1000){n=(n/ (n>=100000?10000:n>=10000?100:10))*(n>=100000?10000:n>=10000?100:10);}char b[32];sprintf(b,"%ld",n);sprintf(o,"%s%s",v<-.5f?"-":"",b);}
static void hud(float t,int f,float hp){static const float D[][2]={{3.6,0},{8.5,35},{13,80},{18,120},{20.2,148},{22.6,158},{23.5,400},{26,3000},{29.4,20000},{40,20400}},TT[][2]={{3.6,-145},{8.5,-90},{13,18},{15,26},{18,95},{20.2,150},{22.6,162},{23.5,900},{26,3000},{29.4,8000},{40,8100}},P[][2]={{3.6,1},{8.5,2},{13,6},{18,12},{20.2,22},{22.6,24},{23.5,900},{26,60000},{29.4,2000000},{40,2010000}};
 float d=interp(D,10,t),T=interp(TT,10,t),p=interp(P,10,t);char b[40],n[32];uint32_t hc=hp<.3f&&(f/4&1)?0xff5a4a:0xffffff;
 for(int y=36;y<101;y++)for(int x=8;x<152;x++)if((x>9&&x<150)||(y>37&&y<99)){uint32_t o=(fb[y][x][0]<<16)|(fb[y][x][1]<<8)|fb[y][x][2];put(x,y,mixc(o,0x05060f,.74f));}
 bar(14,42,96,"SUIT",hp,hp<.35f?&FIRE:hp<.7f?&ORNG:&ICE);(void)hc;
 num(n,d);sprintf(b,"DEPTH %s KM",n);text(14,66,b,1,0xffffff);num(n,T);sprintf(b,"HEAT  %s C",n);text(14,77,b,1,T>100?0xff7a4a:T<0?0xa4e6fb:0xffdd74);num(n,p);sprintf(b,"CRUSH %s X EARTH",n);text(14,88,b,1,p>10?0xff7a4a:0xffffff);}
static void two(const char*a,const char*b,uint32_t c,float t,float s,float e){if(t<s||t>e)return;typed(372,a,2,0xffffff,t-s);typed(391,b,2,c,t-s-strlen(a)/32.f);}
static void hook(float t,int f){ // planet rushing up
 float k=t/3.6f;float R=mixf(150,1500,powf(k,2.6f)),cy=mixf(420,240+1500*.55f,powf(k,2.4f)),cx=150-60*k;float lon=t*.05f;
#pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){float u=(x-cx)/R,v=(y-cy)/R,r2=u*u+v*v;if(r2<1){float z=sqrtf(1-r2);float c=cosf(-.35f),s=sinf(-.35f);float a=u*c-v*s,b=u*s+v*c;float Lt=asinf(b),Ln=atan2f(a,z)+lon;
   float gx=(Ln-.12f)*1.0f,gy=(Lt-(-.30f))*1.9f,gr=hypotf(gx,gy)/.30f;float sw=expf(-gr*gr*.9f)*4.5f;float ca=cosf(sw),sa=sinf(sw);float Ln2=.12f+gx*ca-gy*sa,Lt2=-.30f+(gx*sa+gy*ca)/1.9f;if(gr>2.2f){Ln2=Ln;Lt2=Lt;}
   float w=fbm(Ln2*7,Lt2*22,3)-.5f,w2=fbm(Ln2*19+w*4,Lt2*48+w*5,9)-.5f,w3=fbm(Ln2*60+w2*5,Lt2*130+w2*6,13)-.5f;float B=Lt2+.05f*w+.018f*w2;float band=.5f+.34f*sinf(B*19)+.18f*sinf(B*43+1.3f)+.10f*sinf(B*91);
   float val=.36f+.42f*band+.34f*w2+.30f*w3*ss(200,900,R);if(gr<1)val=mixf(.36f+.35f*w2+.12f*sinf(gr*16),val,ss(.75f,1,gr));float li=clampf(.25f+1.0f*(z*.75f-u*.45f-v*.55f),0.06f,1.06f);val=clampf(val*li,0,1);if(gr<.95f&&gr>0){put(x,y,rampc(&JUP,val*.92f,x,y));if(val>.30f){uint32_t o=(fb[y][x][0]<<16)|(fb[y][x][1]<<8)|fb[y][x][2];put(x,y,mixc(o,0xc53a2c,.38f));}}else put(x,y,rampc(&JUP,val,x,y));}
  else{float r=sqrtf(r2);float g=expf(-(r-1)*R*.10f);if(g>.3f&&((x+y)&1||g>.7f)){put(x,y,g>.7f?0x6ba6d8:0x254a96);continue;}
   float n=fbm(x*.011f+3,y*.011f,3),m=fbm(x*.03f+9,y*.03f,17);put(x,y,rampc(&SPACE,clampf((n*.7f+m*.5f-.45f)*1.1f,0,1),x,y));int qx=x/9,qy=y/9;if(hf(qx,qy,71)<.24f&&x==qx*9+hs(qx,qy,5)%9&&y==qy*9+hs(qx,qy,6)%9)put(x,y,hf(qx,qy,8)>.6f?0xffffff:0x6a62a8);}}
 float e=ss(2.3f,3.5f,t);Astro A={mixf(150,135,k)+e*2*sinf(f*2.2f),mixf(205,230,k)+6*sinf(t*2),mixf(1.18f,1.0f,k),-.5f+t*.42f,1,0,t};astro(A);
 // entry glow
 if(e>0){for(int i=0;i<420*e;i++){float s=hf(i,1,5)+t*2.6f;s-=floorf(s);float a=(hf(i,2,5)-.5f)*2;float X=A.x+a*(34+14*s)+4*sinf(s*9+i),Y=A.y+44*(1-a*a)-s*170;int sz=s<.3f?4:s<.6f?3:2;for(int p=0;p<sz;p++)for(int q=0;q<sz;q++)put(X+p,Y+q,s<.2f?0xfff3b0:s<.45f?0xfdbb4a:s<.7f?0xe8622a:0x8f2434);}}
 blit(e*.35f,0,f);
 if(t<3.1f){ctext(44,"FALLING INTO",2,0xffffff);ctext(63,"JUPITER",4,0xffdd74);}
 if(t>3.5f)for(int y=0;y<H;y++)for(int x=0;x<W;x++)put(x,y,0xfffaf0);}
static void over(float t,int f){float o=t-32.2f;for(int y=0;y<H;y++)for(int x=0;x<W;x++){float k=clampf(o*1.4f,0,1)*.80f*16;if(bay[y&3][x&3]<k)put(x,y,0x05060f);}
 if(o>.35f){ctext(168,"GAME OVER",4,0xff5a4a);}if(o>.9f)ctext(206,"YOU ARE JUPITER NOW",2,0xffdd74);if(o>1.4f){ctext(262,"CONTINUE?",2,(f/6)&1?0xffffff:0xa4e6fb);int n=3-(int)((o-1.4f)/.75f);if(n<1)n=1;char b[2]={'0'+n,0};text((W-29)/2,288,b,6,0xffffff);}}
int main(int c,char**v){int a=c>1?atoi(v[1]):0,b=c>2?atoi(v[2]):DUR*FPS,st=c>3?atoi(v[3]):1;
 static const float ST[]={13.7f,15.0f,15.25f,16.3f,17.2f};
 for(int f=a;f<b;f+=st){float t=f/(float)FPS;if(t<3.6f){hook(t,f);fwrite(fb,1,sizeof fb,stdout);continue;}
  flash=0;int bi=-1;for(int i=0;i<5;i++){float q=t-ST[i];if(q>=0&&q<.45f){flash=(i==2?.45f:.85f)*(1-q/.45f);if(q<.27f)bi=i;}}
  clouds(t,f);
  if(bi>=0){float X[]={215,60,190,232,38};boltseg(X[bi],-10,bi==1||bi==2?mixf(X[bi],138,.8f):X[bi]-30+20*bi,bi==1||bi==2?215:470,120,bi*7+3,2,6);}
  float hp=t<13?1-.10f*ss(4.5f,8,t):.9f;hp-=.22f*ss(15,15.2f,t);hp-=.22f*ss(18.5f,22,t);hp-=.30f*ss(23.5f,26,t);hp-=.16f*ss(26,28.2f,t);if(hp<0||t>28.2f)hp=0;
  float wind=ss(4,5.2f,t)*(1-ss(8.6f,9.6f,t));float hit=t>15&&t<15.6f?(15.6f-t)*8:0;float sq=ss(20.8f,28,t);
  float pp=ss(18.6f,20.6f,t);Astro A={136+wind*26*sinf(t*2.7f)+hit*sinf(f*2.7f)+sq*1.6f*sinf(f*2.9f)-34*pp*(1-ss(22.6f,24,t)),236+8*sinf(t*1.7f)-wind*8+hit*sinf(f*3.1f),1.05f-.22f*sq,.25f*sinf(t*1.1f)+wind*.9f*sinf(t*1.9f)+(t>15?2.6f*ss(15,17.4f,t)*(1-ss(17.4f,19,t)):0),1-.75f*sq,t<19.2f?0:(int)((t-19.2f)*1.7f),t};
  if(t>18.3f&&t<23.2f){float y=mixf(560,-70,(t-18.3f)/4.9f);y=t>19.6f&&t<22.4f?0:y;float q=(t-18.3f);float yy=q<1.5f?mixf(560,262,ss(0,1.5f,q)):q<3.7f?262-(q-1.5f)*12:mixf(236,-90,(q-3.7f)/1.2f*(q-3.7f)/1.2f);probe(204,yy,1.45f,.5f+t*.12f,f);if(t>20&&t<22.2f)callout(150,140,"GALILEO PROBE 1995",206,yy-22,t-20);}
  float heat=ss(21,26.5f,t),cr=ss(26.6f,30.6f,t);if(t<30.8f){astro(A);if(t>=15&&t<15.12f){for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(am[y][x])put(x,y,0xffffff);}else blit(heat,cr,f);}
  if(t>29){for(int i=0;i<130;i++){float s=t-28.4f-hf(i,1,3)*.9f;if(s<0)continue;float X=135+(hf(i,2,3)-.5f)*(60+s*70)+7*sinf(t*1.4f+i),Y=230+(hf(i,3,3)-.5f)*(80+s*90)+7*cosf(t*1.1f+i*2);uint32_t c=i%3==0?0xff5a4a:i%3==1?0x2f4bab:0xffdd74;for(int p=-1;p<4;p++)for(int q=-1;q<4;q++){int ed=p<0||q<0||p>2||q>2;if(ed&&(p==-1||p==3)&&(q==-1||q==3))continue;put(X+p,Y+q,ed?0x141830:p==0&&q==0?0xffffff:c);}}}
  if(t<3.85f)for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(bay[y&3][x&3]>(t-3.6f)*64)put(x,y,0xfffaf0);
  if(t<32.2f)hud(t,f,hp);
  two("WINDS HIT YOU","AT 700 KPH",0xffdd74,t,4.3f,8.4f);
  two("THESE CLOUDS","REEK OF EGGS",0xffdd74,t,8.9f,12.2f);
  two("NOW IT FEELS","WARM AND COMFY",0xffdd74,t,12.6f,14.9f);
  if(t>15.4f)two("UNTIL THE","SUPERBOLTS HIT",0xa4e6fb,t,15.4f,18.2f);
  two("A NASA PROBE","DIED RIGHT HERE",0xff7a4a,t,19.4f,22.8f);
  two("YOU GET CRUSHED","AND COOKED",0xff7a4a,t,23.6f,26.8f);
  if(t>27&&t<29.2f)two("STILL NO GROUND","",0xffffff,t,27,29.2f);
  two("JUST AN OCEAN OF","LIQUID METAL",0xffdd74,t,29.5f,32.2f);
  if(t>32.2f)over(t,f);
  fwrite(fb,1,sizeof fb,stdout);}}
