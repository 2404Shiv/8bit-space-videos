# 003: dark intro, then a sneaky plucked-bass groove in F# minor at 94 bpm; drops out at "lights out", back with the air.
# soft foley timed to the picture; no square waves, no chiptune
import numpy as np, wave
from scipy.signal import lfilter, butter, sosfilt, fftconvolve
SR=44100;D=29;n=SR*D;rng=np.random.default_rng(23)
M=np.zeros((n,2));X=np.zeros((n,2));RV=np.zeros((n,2));XR=np.zeros((n,2))
def add(B,t,x,g=1,p=0,R=None,rv=0):
    i=int(t*SR)
    if i<0 or i>=n:return
    x=x[:n-i];l=np.cos((p+1)*np.pi/4)*g*1.2;r=np.sin((p+1)*np.pi/4)*g*1.2
    B[i:i+len(x),0]+=x*l;B[i:i+len(x),1]+=x*r
    if rv:R[i:i+len(x),0]+=x*l*rv;R[i:i+len(x),1]+=x*r*rv
hz=lambda m:440*2**((m-69)/12)
T=lambda L:np.arange(int(L*SR))/SR
def filt(x,f,k='low',o=2):return sosfilt(butter(o,f,k,fs=SR,output='sos'),x)
def fade(x,a=.002,b=.02):
    a=int(a*SR);b=int(b*SR);x=x.copy();x[:a]*=np.linspace(0,1,a);x[-b:]*=np.linspace(1,0,b);return x
def bass(m,L):  # plucked string, Karplus-Strong + sine body
    f=hz(m);N=int(SR/f);ex=np.zeros(int(L*SR));ex[:N]=filt(rng.uniform(-1,1,N),800);y=lfilter([1],np.r_[1,np.zeros(N-1),-.497,-.497],ex);t=T(L);y=y/abs(y).max()
    b=np.sin(2*np.pi*f*t)*np.exp(-t*3.4);return fade(np.tanh((y*.5*np.exp(-t*2.1)+b*.9)*1.4),.003,.04)
def keys(ms,L):  # muted electric piano
    t=T(L);o=0
    for m in ms:
        f=hz(m);o=o+np.sin(2*np.pi*f*t+1.2*np.exp(-t*8)*np.sin(2*np.pi*f*t)+.2*np.exp(-t*30)*np.sin(2*np.pi*f*7*t))*np.exp(-t*4.2)
    return fade(filt(o/len(ms),2400),.003,.05)
def vib(m,L=.9):  # soft vibraphone for the hook
    t=T(L);f=hz(m);return fade((np.sin(2*np.pi*f*t)+.22*np.sin(2*np.pi*f*4*t)*np.exp(-t*9))*np.exp(-t*3.2)*(1+.18*np.sin(2*np.pi*5.5*t)),.003,.08)
def pad(ms,L):
    t=T(L);o=0
    for m in ms:
        for d in(-.07,.06):o=o+2*((hz(m+d)*t+rng.random())%1)-1
    x=filt(o/len(ms)/2,480,o=4);e=np.minimum(np.minimum(t/(L*.35),1),np.clip((L-t)/(L*.3),0,1));return x*e
def kick():t=T(.3);return fade(np.sin(2*np.pi*(45*t+(98/33)*(1-np.exp(-33*t))))*np.exp(-t*11.5))
def snap():
    t=T(.16);x=filt(rng.normal(0,1,len(t)),[1400,4000],'band');e=np.exp(-t*55)+.7*np.exp(-np.abs(t-.011)*420);return fade(x*e)
def shaker(d=90):t=T(.07);return fade(filt(rng.normal(0,1,len(t)),6000,'high')*np.minimum(t/.01,1)*np.exp(-t*d))
def boom(f0=70,f1=32,L=1.2,d=3):t=T(L);f=f1+(f0-f1)*np.exp(-t*9);return fade(np.tanh(1.8*np.sin(2*np.pi*np.cumsum(f)/SR))*np.exp(-t*d),.002,.1)
def whoosh(L,lo,hi,pk=.7):
    m=int(L*SR);x=rng.normal(0,1,m);t=np.linspace(0,1,m);a=filt(x,[lo,lo*2.2],'band');b=filt(x,[hi/2,hi],'band');e=np.where(t<pk,(t/pk)**2.2,((1-t)/(1-pk))**1.5);return (a*(1-t)*1.6+b*t)*e
def hiss(L,f=3000,a=.05,r=.4):t=T(L);return fade(filt(rng.normal(0,1,len(t)),f,'high')*np.minimum(t/a,1)*np.clip((L-t)/r,0,1),.002,.05)
def pop(f,L=.09,up=1.9):t=T(L);return fade(np.sin(2*np.pi*np.cumsum(f*(1+(up-1)*t/L))/SR)*np.exp(-t*32),.001,.01)
def blub(f):  # bubble: quick upward chirp
    t=T(.07);return fade(np.sin(2*np.pi*np.cumsum(f*(1+2.2*t/.07))/SR)*np.exp(-t*45),.001,.01)
def squish(L=.28,s=0):
    t=T(L);x=filt(rng.normal(0,1,len(t)),[250,1500],'band');w=.5+.5*np.sin(2*np.pi*(17+s)*t+3*np.sin(2*np.pi*7*t));return fade(x*w*np.exp(-t*8),.01,.05)
def creak(L=.8,f0=90,f1=160):t=T(L);f=np.geomspace(f0,f1,len(t));x=np.sin(2*np.pi*np.cumsum(f)/SR);x=np.sign(x)*np.abs(x)**.3;return fade(filt(x,[200,1800],'band')*(.6+.4*rng.random(len(t)).round())*np.minimum(t/.1,1),.01,.1)
def crack():t=T(.3);x=rng.normal(0,1,len(t));return fade(filt(x,2400,'high')*np.exp(-t*50)+.6*filt(x,[300,1200],'band')*np.exp(-t*22))
def breath(L,inward=False):
    t=T(L);x=filt(rng.normal(0,1,len(t)),[400,2600],'band');e=np.sin(np.pi*t/L)**(1.5 if inward else .8);return fade(x*e*(1+.3*np.sin(2*np.pi*3*t)),.01,.05)
def bell(m,L=1.1):t=T(L);f=hz(m);return fade((np.sin(2*np.pi*f*t)+.3*np.sin(2*np.pi*f*2.76*t)*np.exp(-t*6))*np.exp(-t*5),.002,.1)
def heart(g=1):
    t=T(.5);a=np.sin(2*np.pi*(38*t+40*(1-np.exp(-20*t))/20))*np.exp(-t*14);return fade(a,.002,.05)
def crackle(L):t=T(L);x=(rng.random(len(t))>.9993)*rng.normal(0,1,len(t));return filt(x,1500,'high')*3+filt(rng.normal(0,1,len(t)),[800,3000],'band')*.08
# ---- music
b=60/94
# intro (0-6): sub pulse + dark pad, a sneaky riff from 2.2
add(M,0,pad([42,49,54,57],6.6),.42)
for k in range(10):
    t=.0+k*b
    if t>6.0:break
    add(M,t,boom(58,40,.45,7),.36);add(M,t+.16,boom(50,37,.32,9),.18)
    if k>=3:
        for h in(0,b/2):add(M,t+h,shaker(110 if h else 80),.05 if h else .03,.35)
    if k>=4 and k%2:add(M,t,snap(),.12,-.2,RV,.5)
riff=[54,0,57,0,61,60,57,0]
for r in range(2):
    for i,m in enumerate(riff):
        if m:add(M,2.2+r*8*b/2+i*b/2,keys([m+12],.45),.12+.02*r,.25,RV,.35)
# groove A (6.0-13.3)
prog=[(42,[57,61,64,68]),(38,[57,61,62,66]),(47,[57,62,66,69]),(37,[56,59,61,65])]
walk=[[0,0,12,7,10,7,3,5],[0,0,7,12,9,7,4,2],[0,0,7,10,12,10,5,3],[0,0,7,12,11,7,4,1]]
sw=.04
def groove(t0,t1,start=0,hook=True):
    br=start
    while True:
        tb=t0+(br-start)*4*b
        if tb>=t1:break
        root,ch=prog[br%4]
        for i in range(8):
            t=tb+i*b/2+(sw if i%2 else 0)
            if t>=t1:break
            if i in(0,2,3,5,6,7):add(M,t,bass(root+walk[br%4][i],.42 if i else .6),.40 if i%2==0 else .30)
            add(M,t,shaker(75 if i%2 else 120),.09 if i%2 else .05,.3)
            if i in(2,6):add(M,t,snap(),.33,-.15,RV,.45)
            if i in(0,3,5):add(M,t,kick(),.5 if i==0 else .38)
            if i in(1,5):add(M,t,keys(ch,.32),.28,-.3,RV,.3)
        if hook and br%2==1:
            for q,m in [(0,73),(.5,76),(1,78),(2,76),(2.5,73),(3,71)]:
                t=tb+q*b
                if t<t1-.1:add(M,t,vib(m),.16,.3,RV,.55)
        br+=1
groove(6.0,13.3,0,True)
# lights out (13.3-15): music gone, slowing heartbeat
for i,t in enumerate([13.25,13.95,14.75]):add(M,t,heart(),.55-.12*i);add(M,t+.22,heart(),.3-.07*i)
add(M,13.3,pad([42,49,54],1.8),.22)
# groove B (15-26): back with the air
groove(15.55,26.0,0,True)
# 1966 section gets a dusty radio layer under the groove
add(X,22.2,crackle(3.8),.18)
# outro (26-29): button then a light hook over the sky
add(M,26.0,bass(42,1.5),.5);add(M,26.0,kick(),.5);add(M,26.0,keys([57,61,64,68,73],1.9),.45,0,RV,.7)
add(M,26.0,pad([42,49,54,57],3.0),.3)
for i,(q,m) in enumerate([(1.0,73),(1.5,76),(2.0,80),(2.6,78),(3.2,81)]):add(M,26.0+q*b,vib(m,1.0),.17,.2*(-1)**i,RV,.6)
for i in range(4):add(M,27.6+i*b/2,bass([42,45,47,49][i],.3),.3)
add(M,28.25,snap(),.2,-.1,RV,.5)
# ---- foley (output times)
def fx(s,x,g,p=0,rv=.25):add(X,s,x,g,p,XR,rv)
fx(0,hiss(1.4,2500,.01,.9),.32,-.5);fx(0,boom(120,34,1.2,3.5),.6);fx(.02,whoosh(.5,300,6000,.2),.5,-.3)
fx(.95,pop(700,.09,1.6),.3,.4)
for k in range(4):fx(1.3+k*.24,squish(.18,k),.12,.1)
fx(2.25,whoosh(.3,800,7000,.85),.24,.2)
fx(2.45,creak(1.0,80,170),.22,0);fx(2.95,crack(),.3,-.1,.5);fx(3.2,crack(),.26,.1,.5)
fx(3.45,breath(.8),.5,.3);fx(3.45,whoosh(.6,400,3000,.3),.2,.4)
fx(4.5,bell(78,1.2),.13,0,.7);fx(4.9,bell(85,1.0),.1,.2,.7)
fx(5.15,whoosh(.7,200,3000,.85),.3)
fx(6.15,whoosh(1.3,200,5000,.4),.26,0);fx(6.15,hiss(1.4,4000,.05,.7),.12)
# boiling: bubbles get denser
for i in range(70):
    s=7.6+3.6*(i/70)**.7+.05*rng.random()
    fx(s,blub(300+500*rng.random()),.10+.1*(i/70),rng.uniform(-.6,.6),.3)
fx(9.4,creak(1.6,70,120),.16,0)
# vessel: soft heartbeat, oxygen leaving (falling pops)
for t in(11.35,12.0,12.65):fx(t,heart(),.4);fx(t+.22,heart(),.22)
for i in range(12):fx(11.5+i*.13,pop(900*2**(-i/10),.07,.6),.12,(-1)**i*.4,.4)
# air back
fx(15.0,boom(140,34,1.4,3),.6);fx(15.0,whoosh(1.0,200,8000,.15),.45);fx(15.05,hiss(1.2,3000,.01,.8),.18,.3)
for i in range(30):
    s=16.6+1.7*(i/30)**1.3;fx(s,blub(900-400*(i/30)),.09,rng.uniform(-.6,.6),.3)
fx(16.9,squish(.9,-9),.22)
fx(18.6,breath(.6,True),.6,-.1);fx(18.6,whoosh(.5,300,4000,.8),.16)
for i in range(10):fx(18.8+i*.12,pop(500*2**(i/8),.07,1.6),.13,(-1)**i*.4,.5)
fx(21.0,bell(85,1.4),.18,0,.8);fx(21.05,pop(900,.08,1.5),.25)
for i in range(6):fx(21.2+i*.12,pop(1200+120*i,.05),.06,(-1)**i*.5,.6)
fx(22.35,hiss(1.6,2500,.01,1.0),.2,.2);fx(22.35,boom(90,34,.9,4),.35)
fx(24.1,whoosh(.9,200,5000,.6),.3);fx(24.6,bell(81,1.0),.16,0,.7);fx(24.75,bell(88,1.0),.13,0,.7)
fx(26.0,whoosh(.6,300,6000,.2),.2);fx(26.0,hiss(3.0,5000,.6,.6),.05,0)
# reverb + mix
def verb(R,L=1.3):
    t=T(L);o=np.zeros_like(R)
    for c in(0,1):ir=filt(rng.normal(0,1,len(t)),4200)*np.exp(-t*4.6);ir/=np.sqrt((ir**2).sum());o[:,c]=fftconvolve(R[:,c],ir)[:n]
    return o
RV=verb(RV)*.55;XR=verb(XR)*.5
duck=np.ones(n)
for s in(0.0,15.0):
    i=int(s*SR);k=int(.7*SR);duck[i:i+k]=np.minimum(duck[i:i+k],np.linspace(.2,1,k))
def out(A,name,drive):
    A=np.stack([filt(A[:,c],28,'high') for c in(0,1)],1);A=np.tanh(A*drive);A*=.84/abs(A).max();k=int(.12*SR);A[-k:]*=np.linspace(1,0,k)[:,None]
    w=wave.open(name,'wb');w.setnchannels(2);w.setsampwidth(2);w.setframerate(SR);w.writeframes((A*32767).astype('<i2').tobytes())
    print(name,'rms per 2s dB',[round(20*np.log10(np.sqrt((A[i*SR:(i+2)*SR]**2).mean())+1e-9)) for i in range(0,28,2)])
Mm=(M+RV)*duck[:,None]
print('music/fx rms',np.sqrt((Mm**2).mean()),np.sqrt(((X+XR)**2).mean()))
out(Mm*1.0+(X+XR)*.85,'m_full.wav',1.5)
