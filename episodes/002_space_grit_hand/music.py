# 002: dark intro, then a sneaky plucked-bass groove in A minor at 108 bpm; soft foley; no square waves
import numpy as np, wave
from scipy.signal import lfilter, butter, sosfilt, fftconvolve
SR=44100;D=29;n=SR*D;rng=np.random.default_rng(11)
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
    b=np.sin(2*np.pi*f*t)*np.exp(-t*3.6);return fade(np.tanh((y*.55*np.exp(-t*2.2)+b*.9)*1.4),.003,.04)
def marimba(m,L=.45):  # soft wooden mallet
    t=T(L);f=hz(m);x=np.sin(2*np.pi*f*t)*np.exp(-t*9)+.25*np.sin(2*np.pi*f*3.93*t)*np.exp(-t*30)+.1*np.sin(2*np.pi*f*9.2*t)*np.exp(-t*60);return fade(x,.002,.03)
def keys(ms,L):
    t=T(L);o=0
    for m in ms:
        f=hz(m);o=o+np.sin(2*np.pi*f*t+1.1*np.exp(-t*8)*np.sin(2*np.pi*f*t))*np.exp(-t*4)
    return fade(filt(o/len(ms),2400),.003,.05)
def pad(ms,L):
    t=T(L);o=0
    for m in ms:
        for d in(-.07,.06):o=o+2*((hz(m+d)*t+rng.random())%1)-1
    x=filt(o/len(ms)/2,480,o=4);e=np.minimum(np.minimum(t/(L*.35),1),np.clip((L-t)/(L*.3),0,1));return x*e
def kick():t=T(.3);return fade(np.sin(2*np.pi*(44*t+(100/32)*(1-np.exp(-32*t))))*np.exp(-t*12))
def rim():t=T(.08);return fade(filt(rng.normal(0,1,len(t)),[1800,5000],'band')*np.exp(-t*80)+.4*np.sin(2*np.pi*820*t)*np.exp(-t*90))
def shaker(d=90):t=T(.07);return fade(filt(rng.normal(0,1,len(t)),6000,'high')*np.minimum(t/.01,1)*np.exp(-t*d))
def boom(f0=70,f1=32,L=1.2,d=3):t=T(L);f=f1+(f0-f1)*np.exp(-t*9);return fade(np.tanh(1.8*np.sin(2*np.pi*np.cumsum(f)/SR))*np.exp(-t*d),.002,.1)
def whoosh(L,lo,hi,pk=.7):
    m=int(L*SR);x=rng.normal(0,1,m);t=np.linspace(0,1,m);a=filt(x,[lo,lo*2.2],'band');b=filt(x,[hi/2,hi],'band');e=np.where(t<pk,(t/pk)**2.2,((1-t)/(1-pk))**1.5);return (a*(1-t)*1.6+b*t)*e
def pop(f,L=.09,up=1.9):t=T(L);return fade(np.sin(2*np.pi*np.cumsum(f*(1+(up-1)*t/L))/SR)*np.exp(-t*32),.001,.01)
def squish(L=.28,s=0):
    t=T(L);x=filt(rng.normal(0,1,len(t)),[250,1500],'band');w=.5+.5*np.sin(2*np.pi*(15+s)*t+3*np.sin(2*np.pi*6*t));return fade(x*w*np.exp(-t*8),.01,.05)
def tick():t=T(.03);return fade(filt(rng.normal(0,1,len(t)),[2500,7000],'band')*np.exp(-t*200))
def zing(f0,f1,L):t=T(L);f=np.geomspace(f0,f1,len(t));return fade(np.sin(2*np.pi*np.cumsum(f)/SR)*np.exp(-t*3)*.6,.005,.05)
def crackle(L):
    t=T(L);x=rng.normal(0,1,len(t))*(rng.random(len(t))>.997);return filt(x,1500,'high')*np.clip((L-t)/.1,0,1)
def bell(m,L=1.1):t=T(L);f=hz(m);return fade((np.sin(2*np.pi*f*t)+.3*np.sin(2*np.pi*f*2.76*t)*np.exp(-t*6))*np.exp(-t*5),.002,.1)
# ---- music
b=60/108
# intro: low A drone pad, slow sub pulse, tense marimba cell
add(M,0,pad([33,40,45,48],4.6),.4);add(M,4.2,pad([34,41,46,49],4.4),.42)
for k in range(15):
    t=.9+k*b
    if t>8.1:break
    add(M,t,boom(58,40,.5,7),.36 if k%2==0 else .2)
    if k>=7:add(M,t+b/2,shaker(),.05,.3)
cell=[69,0,72,71,0,69,68,0]
for r in range(2):
    for i,m in enumerate(cell):
        if m:add(M,4.45+r*4*b+i*b/2,marimba(m),.16+.04*r,.3,RV,.35)
# groove from the platelets (8.25) to the button (26.5)
t0=8.25;sw=.04
prog=[(45,[60,64,67,71]),(45,[60,64,67,71]),(41,[57,60,64,67]),(43,[59,62,65,67]),(45,[60,64,67,71]),(38,[57,60,65,69]),(40,[56,59,62,64]),(45,[60,64,67,71])]
line=[[0,0,12,0,10,7,3,5],[0,0,12,0,10,7,5,7],[0,0,7,12,10,7,4,2],[0,0,7,9,10,9,7,2]]
for br in range(9):
    root,ch=prog[br%8]
    for i in range(8):
        t=t0+br*4*b+i*b/2+(sw if i%2 else 0)
        if t>26.3:break
        if i in(0,2,3,5,6,7):add(M,t,bass(root+line[br%4][i]-12+12*(root<40),.38 if i else .55),.42 if i%2==0 else .3)
        add(M,t,shaker(110 if i%2 else 70),.07 if i%2 else .045,.35)
        if i in(2,6):add(M,t,rim(),.3,-.2,RV,.4)
        if i in(0,3,4):add(M,t,kick(),.5 if i!=3 else .3)
        if i in(1,5) and br>=1:add(M,t,keys(ch,.3),.26,-.3,RV,.3)
    if br>=2:
        mel=[(0,76),(.5,74),(1,72),(2,69),(2.5,71),(3,72)] if br%2==0 else [(0,72),(1,74),(1.5,76),(2,79),(3,76)]
        for q,m in mel:
            t=t0+(br*4+q)*b
            if t<26.2:add(M,t,marimba(m,.5),.2,.35,RV,.5)
# button + hang
add(M,26.5,bass(33,1.8),.5);add(M,26.5,kick(),.5);add(M,26.5,keys([57,60,64,69,71],2.2),.45,0,RV,.7)
for i in range(4):add(M,27.6+i*b/2,bass([45,43,40,45][i]-12,.28),.3)
add(M,26.4,pad([33,40,45,48],2.6),.28)
# ---- foley
def fx(s,x,g,p=0,rv=.25):add(X,s,x,g,p,XR,rv)
fx(.5,whoosh(.42,1200,10000,.92),.5,.5);fx(.9,boom(160,34,1.4,3.2),.7);fx(.9,pop(1800,.04,.4),.4,.3,.5);fx(.92,crackle(.5),.25,.3)
fx(1.35,tick(),.25,.4);fx(1.55,tick(),.25,.4)
fx(2.6,whoosh(1.7,200,2800,.88),.3);fx(4.3,boom(90,36,.7,5),.35)
for s in(4.9,5.5,6.2):fx(s,squish(.25,3),.25,-.2)
for i in range(12):fx(6.4+i*.15,pop(260+40*(i%3),.07,.6),.13,(-1)**i*.3,.3)
fx(7.8,whoosh(.4,300,5000,.85),.25)
for i in range(22):fx(8.5+i*.075,tick(),.18+.1*(i%2),(-1)**i*.4,.3)
for i in range(6):fx(9.0+i*.18,pop(900+120*i,.05,1.3),.12,.2,.5)
for i in range(6):fx(10.1+i*.22,zing(300+60*i,180,.35),.06,(-1)**i*.4,.4)
fx(11.9,pop(520,.1,1.6),.3,0,.5);fx(12.1,pop(780,.1,1.6),.28,0,.5)
fx(13.6,crackle(1.4),.22,0,.3);fx(13.8,squish(.6,-8),.18)
fx(15.0,whoosh(.6,200,1500,.6),.2,.5)
for k in range(7):s=15.8+k*.36;fx(s,squish(.2,k),.35,.2);fx(s,pop(140,.12,.6),.3,.2)
for i in range(3):fx(17.4+i*.4,bell(81+[0,4,7][i]),.12,[-.3,0,.3][i],.7)
for i in range(8):fx(19.3+i*.45,squish(.35,-6+i),.16,(-1)**i*.3)
for i in range(10):fx(21.0+i*.25,pop(300+25*i,.08,1.4),.12,(-1)**i*.25,.4)
fx(23.3,whoosh(.9,300,6000,.6),.2,-.3);fx(23.6,crackle(.6),.18,.2)
fx(24.4,whoosh(1.0,6000,300,.2),.25)
for i in range(5):fx(25.0+i*.2,pop(440*2**(i*2/12),.08,1.7),.25,-.2,.4)
# reverb + mix
def verb(R,L=1.4):
    t=T(L);o=np.zeros_like(R)
    for c in(0,1):ir=filt(rng.normal(0,1,len(t)),4000)*np.exp(-t*4.4);ir/=np.sqrt((ir**2).sum());o[:,c]=fftconvolve(R[:,c],ir)[:n]
    return o
RV=verb(RV)*.55;XR=verb(XR)*.5
duck=np.ones(n);i=int(.9*SR);k=int(.7*SR);duck[i:i+k]=np.linspace(.2,1,k)
def out(A,name,drive):
    A=np.stack([filt(A[:,c],28,'high') for c in(0,1)],1);A=np.tanh(A*drive);A*=.84/abs(A).max();k=int(.12*SR);A[-k:]*=np.linspace(1,0,k)[:,None]
    w=wave.open(name,'wb');w.setnchannels(2);w.setsampwidth(2);w.setframerate(SR);w.writeframes((A*32767).astype('<i2').tobytes())
    print(name,'rms per 2s dB',[round(20*np.log10(np.sqrt((A[i*SR:(i+2)*SR]**2).mean())+1e-9)) for i in range(0,28,2)])
Mm=(M+RV)*duck[:,None]
print('music/fx rms',np.sqrt((Mm**2).mean()),np.sqrt(((X+XR)**2).mean()))
out(Mm*1.0+(X+XR)*.85,'m_full.wav',1.5)
