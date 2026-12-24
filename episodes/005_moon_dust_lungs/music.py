# 005: dark intro, then a sneaky plucked-bass groove in D minor at 98 bpm; goes sour while the airway is irritated, back up when the sweepers start.
# soft foley timed to the picture; no square waves, no chiptune
import numpy as np, wave
from scipy.signal import lfilter, butter, sosfilt, fftconvolve
SR=44100;D=29.5;n=int(SR*D);rng=np.random.default_rng(505)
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
def clank():t=T(.5);x=sum(np.sin(2*np.pi*f*t)*np.exp(-t*d) for f,d in((310,9),(523,12),(871,16),(1290,22)));return fade(x/4+.4*filt(rng.normal(0,1,len(t)),2000,'high')*np.exp(-t*60),.001,.05)
def thump():t=T(.4);return fade(np.sin(2*np.pi*(55*t+3*(1-np.exp(-20*t))))*np.exp(-t*9)+.3*filt(rng.normal(0,1,len(t)),[200,900],'band')*np.exp(-t*25))
# ---- music
def tink(f):t=T(.35);return fade((np.sin(2*np.pi*f*t)+.4*np.sin(2*np.pi*f*2.71*t)*np.exp(-t*20))*np.exp(-t*14),.001,.05)
def sneeze():
    t=T(.5);x=filt(rng.normal(0,1,len(t)),[900,5000],'band');e=np.where(t<.03,t/.03,np.exp(-(t-.03)*9));return fade(x*e,.002,.05)
def cough():
    t=T(.35);x=filt(rng.normal(0,1,len(t)),[250,2200],'band');e=np.where(t<.015,t/.015,np.exp(-(t-.015)*13));b=np.sin(2*np.pi*(90*t))*np.exp(-t*18);return fade(x*e+.6*b,.002,.05)
def glop(L=.5,s=0):
    t=T(L);f=np.geomspace(140+s,60+s,len(t));x=np.sin(2*np.pi*np.cumsum(f)/SR)*np.exp(-t*7);return fade(x+.3*squish(L,s),.01,.05)
b=60/98
add(M,0,pad([38,45,50,53],4.4),.42)
for k in range(8):
    t=k*b
    if t>3.9:break
    add(M,t,boom(54,36,.45,7),.32);add(M,t+b*.75,boom(46,34,.3,9),.14)
    if k>=2:add(M,t+b/2,shaker(110),.04,.35)
riff=[62,0,65,69,0,67,65,0]
for i,m in enumerate(riff):
    if m:add(M,2.0+i*b/2,keys([m+12],.4),.12,.25,RV,.4)
prog=[(38,[53,57,60,64]),(34,[53,58,62,65]),(43,[55,58,62,65]),(33,[55,57,61,64])]
walk=[[0,0,7,12,10,7,5,3],[0,12,7,0,5,7,9,10],[0,0,7,10,12,10,7,2],[0,0,12,7,4,7,9,11]]
def groove(t0,t1,start=0,hook=True,swing=.04):
    br=start
    while True:
        tb=t0+(br-start)*4*b
        if tb>=t1:break
        root,ch=prog[br%4]
        for i in range(8):
            t=tb+i*b/2+(swing if i%2 else 0)
            if t>=t1:break
            if i in(0,2,3,5,6,7):add(M,t,bass(root+walk[br%4][i],.4 if i else .55),.40 if i%2==0 else .30)
            add(M,t,shaker(75 if i%2 else 120),.08 if i%2 else .05,.3)
            if i in(2,6):add(M,t,snap(),.32,-.15,RV,.45)
            if i in(0,3,4):add(M,t,kick(),.5 if i==0 else .34)
            if i in(1,5):add(M,t,keys(ch,.3),.24,-.3,RV,.3)
        if hook and br%2==1:
            for q,m in [(0,69),(.5,72),(1,74),(2,72),(2.5,77),(3,76)]:
                t=tb+q*b
                if t<t1-.1:add(M,t,vib(m),.15,.3,RV,.55)
        br+=1
groove(3.9,11.2,0,True)
# irritated: groove gone, sour pad, low pulse
add(M,11.2,pad([38,44,49],3.8),.3)
for k in range(6):add(M,11.2+k*b,bass(38,.35),.3);add(M,11.2+k*b,boom(50,34,.3,9),.12)
# back up when the sweepers start
add(M,14.3,pad([38,45,50,53,57],1.0),.22)
groove(14.8,25.7,0,True)
add(M,25.7,bass(38,1.5),.5);add(M,25.7,kick(),.5);add(M,25.7,keys([53,57,60,64,69],1.9),.45,0,RV,.7)
add(M,25.7,pad([38,45,50,53],3.6),.3)
for i,(q,m) in enumerate([(1.0,69),(1.5,72),(2.0,76),(2.6,74),(3.2,77)]):add(M,25.7+q*b,vib(m,1.0),.16,.2*(-1)**i,RV,.6)
for i in range(4):add(M,27.6+i*b/2,bass([38,41,43,45][i],.3),.3)
add(M,28.3,snap(),.2,-.1,RV,.5)
# ---- foley
def fx(s,x,g,p=0,rv=.25):add(X,s,x,g,p,XR,rv)
for t in(0.52,1.83,3.14):
    fx(t,thump(),.5,-.2,.2);fx(t,hiss(.5,2500,.01,.4),.12,.1)
    for k in range(10):fx(t+.03+k*.07,pop(900+300*rng.random(),.03,.8),.035,rng.uniform(-.5,.5),.2)
fx(3.75,whoosh(.4,300,5000,.7),.25)
fx(4.0,clank(),.3,.3,.4);fx(4.0,hiss(3.6,400,.4,.6),.10,0,.1)
fx(4.5,breath(.6,True),.35,-.1);fx(5.3,breath(.5,True),.3,-.1)
fx(6.0,pop(700,.08,1.4),.12,.2);fx(6.9,whoosh(.7,200,4000,.85),.35)
fx(7.6,bell(86,1.4),.18,0,.7);fx(7.7,hiss(3.4,6000,.3,.6),.03)
for k in range(8):fx(7.9+k*.4,tink(2600+400*rng.random()),.05,rng.uniform(-.5,.5),.6)
fx(9.3,whoosh(.6,150,1800,.7),.3,.3)
fx(11.0,whoosh(.4,300,5000,.7),.22)
for i in range(12):
    t=11.2+.15+.2*i+.07;fx(t,tink(1800+900*rng.random()),.07,rng.uniform(-.6,.6),.4);fx(t+.02,squish(.15,i),.06,0)
fx(11.75,breath(.35,True),.35,0);fx(12.1,sneeze(),.55,0,.4)
fx(14.85,glop(.6,0),.25,.2);fx(15.6,glop(.5,10),.2,-.2);fx(16.4,glop(.5,-10),.18,.1)
fx(16.7,whoosh(1.6,400,3000,.5),.12)
fx(18.4,whoosh(.3,300,5000,.7),.2)
for k in range(9):
    t=18.4+k*.42+.12;fx(t,pop(520,.07,1.5),.10,-.2+.1*k%3,.3);fx(t+.05,clank(),.06,.2,.3)
fx(22.0,whoosh(.4,300,5000,.7),.2);fx(22.1,whoosh(1.8,120,1500,.6),.25,0,.3)
fx(23.95,cough(),.6,0,.4);fx(24.35,cough(),.45,0,.4);fx(24.0,whoosh(.6,400,6000,.2),.25)
fx(25.6,whoosh(.5,300,6000,.3),.22);fx(25.7,hiss(3.6,5000,.6,.6),.03)
def verb(R,L=1.3):
    t=T(L);o=np.zeros_like(R)
    for c in(0,1):ir=filt(rng.normal(0,1,len(t)),4200)*np.exp(-t*4.6);ir/=np.sqrt((ir**2).sum());o[:,c]=fftconvolve(R[:,c],ir)[:n]
    return o
RV=verb(RV)*.55;XR=verb(XR)*.5
duck=np.ones(n)
for s in(0.52,12.1,23.95):
    i=int(s*SR);k=int(.7*SR);duck[i:i+k]=np.minimum(duck[i:i+k],np.linspace(.25,1,k))
def out(A,name,drive):
    A=np.stack([filt(A[:,c],28,'high') for c in(0,1)],1);A=np.tanh(A*drive);A*=.84/abs(A).max();k=int(.12*SR);A[-k:]*=np.linspace(1,0,k)[:,None]
    w=wave.open(name,'wb');w.setnchannels(2);w.setsampwidth(2);w.setframerate(SR);w.writeframes((A*32767).astype('<i2').tobytes())
    print(name,'rms per 2s dB',[round(20*np.log10(np.sqrt((A[i*SR:(i+2)*SR]**2).mean())+1e-9)) for i in range(0,28,2)])
Mm=(M+RV)*duck[:,None]
print('music/fx rms',np.sqrt((Mm**2).mean()),np.sqrt(((X+XR)**2).mean()))
out(Mm*1.0+(X+XR)*.85,'m_full.wav',1.5)
