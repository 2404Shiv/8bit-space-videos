# heist groove + soft foley; no square waves
import numpy as np, wave
from scipy.signal import lfilter, butter, sosfilt, fftconvolve
SR=44100;D=29;n=SR*D;rng=np.random.default_rng(3)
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
def bass(m,L):  # plucked upright-ish
    f=hz(m);N=int(SR/f);ex=np.zeros(int(L*SR));ex[:N]=filt(rng.uniform(-1,1,N),900);y=lfilter([1],np.r_[1,np.zeros(N-1),-.497,-.497],ex);t=T(L);y=y/abs(y).max()
    b=np.sin(2*np.pi*f*t)*np.exp(-t*3.2);return fade(np.tanh((y*.5*np.exp(-t*2)+b*.9)*1.4),.003,.04)
def keys(ms,L):  # muted electric piano
    t=T(L);o=0
    for m in ms:
        f=hz(m);o=o+np.sin(2*np.pi*f*t+1.3*np.exp(-t*9)*np.sin(2*np.pi*f*t)+.25*np.exp(-t*30)*np.sin(2*np.pi*f*7*t))*np.exp(-t*4.5)
    return fade(filt(o/len(ms),2600),.003,.05)
def pad(ms,L):
    t=T(L);o=0
    for m in ms:
        for d in(-.06,.05):o=o+2*((hz(m+d)*t+rng.random())%1)-1
    x=filt(o/len(ms)/2,520,o=4);e=np.minimum(np.minimum(t/(L*.35),1),np.clip((L-t)/(L*.3),0,1));return x*e
def kick():t=T(.32);return fade(np.sin(2*np.pi*(46*t+ (95/34)*(1-np.exp(-34*t))))*np.exp(-t*11))
def snap():
    t=T(.16);x=filt(rng.normal(0,1,len(t)),[1500,4200],'band');e=np.exp(-t*55)+.7*np.exp(-np.abs(t-.011)*420);return fade(x*e)
def hat(d=70):t=T(.09);return fade(filt(rng.normal(0,1,len(t)),7500,'high')*np.exp(-t*d))
def boom(f0=70,f1=32,L=1.2,d=3):t=T(L);f=f1+(f0-f1)*np.exp(-t*9);return fade(np.tanh(1.8*np.sin(2*np.pi*np.cumsum(f)/SR))*np.exp(-t*d),.002,.1)
def whoosh(L,lo,hi,pk=.7):
    m=int(L*SR);x=rng.normal(0,1,m);t=np.linspace(0,1,m);a=filt(x,[lo,lo*2.2],'band');b=filt(x,[hi/2,hi],'band');e=np.where(t<pk,(t/pk)**2.2,((1-t)/(1-pk))**1.5);return (a*(1-t)*1.6+b*t)*e
def pop(f,L=.09,up=1.9):t=T(L);return fade(np.sin(2*np.pi*np.cumsum(f*(1+(up-1)*t/L))/SR)*np.exp(-t*32),.001,.01)
def squish(L=.28,s=0):
    t=T(L);x=filt(rng.normal(0,1,len(t)),[250,1500],'band');w=.5+.5*np.sin(2*np.pi*(17+s)*t+3*np.sin(2*np.pi*7*t));return fade(x*w*np.exp(-t*8),.01,.05)
def crack():t=T(.35);x=rng.normal(0,1,len(t));return fade(filt(x,2200,'high')*np.exp(-t*45)+.8*filt(x,[300,1200],'band')*np.exp(-t*20))
def bell(m,L=1.1):t=T(L);f=hz(m);return fade((np.sin(2*np.pi*f*t)+.35*np.sin(2*np.pi*f*2.76*t)*np.exp(-t*6))*np.exp(-t*5),.002,.1)
# ---- music
b=.6 # 100 bpm
# intro: sub heartbeat + dark pad
add(M,0,pad([38,45,50,53],5.4),.42);add(M,4.8,pad([37,44,49,52],5.8),.46)
for k in range(17):
    t=.45+k*b
    if t>10.3:break
    add(M,t,boom(60,41,.5,7),.38);add(M,t+.17,boom(52,38,.35,9),.2)
    if k>=4:
        for h in(0,.15,.3,.45):add(M,t+h,hat(110),.045 if h in(0,.3) else .02,.35)
    if k>=4 and k%2:add(M,t,snap(),.13,-.2,RV,.5)
riff=[50,0,53,0,56,55,53,0]
for r in range(3):
    for i,m in enumerate(riff):
        if m:add(M,3.15+r*2.4+i*b/2,keys([m+12],.5),.13+.02*r,.25,RV,.35)
# groove: starts as crew arrives
t0=12.35;sw=.045
prog=[(38,[53,57,60,64]),(38,[53,57,59,64]),(43,[53,58,62,65]),(45,[55,59,61,65]),(38,[53,57,60,64]),(46,[50,53,57,60]),(43,[53,58,62,65])]
walk=[[0,0,7,10,12,10,7,3],[0,0,7,9,12,9,7,5],[0,0,7,10,12,10,7,1],[0,0,7,10,12,7,4,1],[0,0,7,10,12,10,7,3],[0,0,7,9,12,9,7,2],[0,0,7,10,12,10,7,1]]
for br in range(6):
    root,ch=prog[br]
    for i in range(8):
        t=t0+br*4*b+i*b/2+(sw if i%2 else 0)
        if t>26.45:break
        if i in(0,2,3,4,6,7):add(M,t,bass(root+walk[br][i],.42 if i!=0 else .6),.40 if i%2==0 else .30)
        add(M,t,hat(75 if i%2 else 130),.10 if i%2 else .055,.3)
        if i%2==0:add(M,t+b/4+sw/2,hat(140),.025,.45)
        if i in(2,6):add(M,t,snap(),.36,-.15,RV,.45)
        if i in(0,5):add(M,t,kick(),.52)
        if i in(1,4) :add(M,t,keys(ch,.34),.32,-.3,RV,.3)
    hook=[(0,65),(.75,64),(1.5,62),(2.5,57),(3,60)] if br%2==0 else [(0,62),(.75,65),(1.5,67),(2.25,68),(2.75,67),(3.25,65)]
    if br>=1:
        for q,m in hook:
            t=t0+(br*4+q)*b
            if t<26.3:add(M,t,keys([m+12],.7),.24,.3,RV,.55)
# ending: button hit then hang
add(M,26.75,bass(38,1.6),.5);add(M,26.75,kick(),.5);add(M,26.75,keys([53,57,60,64,69],1.9),.5,0,RV,.7)
for i in range(4):add(M,27.95+i*.3,bass([45,43,41,40][i],.3),.34);
add(M,28.25,snap(),.25,-.1,RV,.5);add(M,26.6,pad([38,45,50,53],2.4),.3)
# ---- foley (output times)
inv=lambda s:float(np.interp(s,[.78,4.6,11,16.5,33,35.3,42,44],[0,2.9,7,9.9,20.8,22,26.5,29]))
def fx(s,x,g,p=0,rv=.25):add(X,inv(s),x,g,p,XR,rv)
fx(.79,whoosh(.34,900,9000,.9),.55,.4);fx(1.2,boom(150,34,1.5,3),.75);fx(1.2,crack(),.45,0,.5)
fx(3.0,whoosh(1.15,200,2600,.85),.30);fx(4.55,boom(90,36,.8,5),.4)
z=T(3.9);dr=filt(rng.normal(0,1,len(z)),[500,3200],'band')*(.55+.45*np.sin(2*np.pi*23*z))*np.minimum(z/.3,1)*np.clip((3.9-z)/.3,0,1);add(X,2.95,dr,.085,0,XR,.2)
for k,s in enumerate((5.05,5.7,6.6,8.0,9.2,10.1)):fx(s,squish(.3,k),.42,(-1)**k*.2);fx(s,boom(110,48,.3,10),.28)
fx(10.35,whoosh(.42,300,5000,.85),.28)
for s,p in((12.2,-.2),(12.45,.1),(12.6,.2)):fx(s,crack(),.32,p,.5);fx(s,boom(120,45,.4,8),.32)
for i in range(3):fx(14.2+i*.45,bell(74+[0,3,7][i]),.13,[-.3,0,.3][i],.7)
fx(15.95,whoosh(.33,300,5000,.85),.24)
fx(17.2,whoosh(.2,1200,9000,.9),.4,.3);fx(17.5,crack(),.75,0,.6);fx(17.5,boom(170,30,1.7,2.4),.85)
for i in range(9):fx(17.75+i*.17,pop(500+90*((i*5)%7),.06),.09,(-1)**i*.5,.6)
for s,p in((20.2,.5),(20.6,-.5)):fx(s,whoosh(.4,300,2400,.6),.2,p)
for s in(21.5,21.95):fx(s,pop(190,.14,.6),.5);fx(s,squish(.2),.3)
fx(22.75,whoosh(.55,150,1300,.6),.28,-.5);fx(23.8,squish(.7,-9),.28);fx(25.25,boom(120,42,.5,7),.45);fx(25.25,pop(240,.12,.6),.35)
fx(25.7,whoosh(.35,300,2400,.6),.2,.5)
for s in(26.5,27.2):fx(s,crack(),.42,.2);fx(s,pop(700,.05,.5),.3,.2)
for i in range(6):fx(28.42+i*.3,pop(420*2**(i*2/12),.08,1.7),.36,-.25,.4)
z=T(.62);sp=filt(rng.normal(0,1,len(z)),3200,'high')*(rng.random(len(z)//300+1).repeat(300)[:len(z)]>.45)*np.clip((.62-z)/.1,0,1);fx(30.8,sp,.13,.2,.4)
fx(31.75,bell(81,1.4),.16,0,.8);fx(31.75,whoosh(.5,800,9000,.4),.14)
for i in range(2):fx(33.95+i*.6,pop(620*(1+.33*i),.09),.3,0,.6)
fx(35.8,squish(.6,-8),.32)
for i in range(7):fx(36.0+i*.17,pop(230+30*(i%3),.08),.26,(-1)**i*.35)
for i in range(4):fx(38.0+i*.22,squish(.18,i*2),.42,.2);fx(38.0+i*.22,pop(150,.1,.7),.3,.2)
fx(40.0,squish(.9,-10),.25,-.2);fx(41.3,pop(300,.12,1.6),.3)
# reverb + mix
def verb(R,L=1.3):
    t=T(L);o=np.zeros_like(R)
    for c in(0,1):ir=filt(rng.normal(0,1,len(t)),4200)*np.exp(-t*4.6);ir/=np.sqrt((ir**2).sum());o[:,c]=fftconvolve(R[:,c],ir)[:n]
    return o
RV=verb(RV)*.55;XR=verb(XR)*.5
duck=np.ones(n)
for s in(1.2,17.5):
    i=int(inv(s)*SR);k=int(.7*SR);duck[i:i+k]=np.minimum(duck[i:i+k],np.linspace(.15,1,k))
def out(A,name,drive):
    A=np.stack([filt(A[:,c],28,'high') for c in(0,1)],1);A=np.tanh(A*drive);A*=.84/abs(A).max();k=int(.12*SR);A[-k:]*=np.linspace(1,0,k)[:,None]
    w=wave.open(name,'wb');w.setnchannels(2);w.setsampwidth(2);w.setframerate(SR);w.writeframes((A*32767).astype('<i2').tobytes())
    print(name,'rms per 2s dB',[round(20*np.log10(np.sqrt((A[i*SR:(i+2)*SR]**2).mean())+1e-9)) for i in range(0,28,2)])
Mm=(M+RV)*duck[:,None]
print('music/fx rms',np.sqrt((Mm**2).mean()),np.sqrt(((X+XR)**2).mean()))
out(Mm*1.0+(X+XR)*.85,'m_full.wav',1.5);out(X+XR,'m_fx.wav',1.3)
