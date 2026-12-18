"""LNR music demo • Andén de neón. Original, fixed-seed, 32 bars at 80 bpm.
Run python3 neon.py output.wav with numpy + scipy. No samples required."""
import numpy as np
from scipy import signal
from scipy.io.wavfile import write
import sys
sr=22050
beat=.75
N=sr*96
rng=np.random.default_rng(641226)
tau=np.pi*2
dry=np.zeros((N,2))
wet=np.zeros_like(dry)
def axis(d): return np.arange(round(sr*d))/sr
def osc(p): return np.sin(tau*p)
def hz(m): return 440*2**((m-69)/12)
def env(t,atk,rel): return (1-np.exp(-t/atk))*np.clip((t[-1]-t)/rel,0,1)**1.4
def mix(pos,x,vol,pan=0,send=.25):
    a=round((pos*beat)*sr)%N
    sig=x[:,None]*vol*np.sqrt([1-pan,1+pan])
    k=min(len(sig),N-a)
    dry[a:a+k]+=sig[:k];wet[a:a+k]+=sig[:k]*send
    if k<len(sig):dry[:len(sig)-k]+=sig[k:];wet[:len(sig)-k]+=sig[k:]*send
def flt(x,f,kind='lowpass',order=2):
    return signal.sosfilt(signal.butter(order,f,btype=kind,fs=sr,output='sos'),x,axis=0)
# Dmaj9, E6/9, C#m7, F#m9, Bm9, Dmaj7, Aadd9, E6sus4 to E
chords=[(38,[54,57,61,64]),(40,[56,59,61,66]),(37,[52,56,59,64]),
        (42,[57,61,64,68]),(35,[54,57,61,62]),(38,[54,57,61,66]),
        (33,[52,57,59,64]),(40,[52,57,59,66])]
def pad(pos,note,pan,vol,duration=8):
    t=axis(duration*beat+1.9)
    swell=np.clip((t[-1]-t)/2,0,1)**2*(1-np.exp(-t/.46))
    for sign in (-1,1):
        p=hz(note+sign*.046)*t+rng.random()+.042*osc(.33*t+rng.random())
        x=sum(osc(p*j+.015*j*osc(t*.24))*(.62**(j-1))/j for j in range(1,9))
        x+=.19*osc(p*2.002)
        mix(pos,flt(x,1600)*swell*(.93+.07*osc(.65*t+rng.random())),vol,sign*.50+pan,.41)
def bell(pos,note,vol,pan,short=False):
    t=axis(1.38 if short else 3.9)
    p=hz(note)*t+.012*osc(4.5*t)
    body=osc(p+.115*np.exp(-4.3*t)*osc(2.001*p))
    body+=.32*osc(1.003*p)+.15*osc(.998*p)+.11*osc(3.001*p)*np.exp(-5*t)
    x=env(t,.011 if short else .028,.39)*body*np.exp(-t*(4.4 if short else 1.24))
    mix(pos,x,vol,pan,.51 if short else .68)
def bass(pos,m,d,v):
    t=axis(beat*d)
    p=hz(m)*t+.023*(1-np.exp(-65*t))
    x=osc(p)+.31*osc(2*p)+.23*osc(1.998*p)+sum(.42/k*osc(k*p)*np.exp(-2*t) for k in range(3,10))
    mix(pos,x*env(t,.024,.15)*(.70+.30*np.exp(-3.1*t)),v,0,.03)
def kick(pos,v):
    t=axis(.50);p=52*t+1.64*(1-np.exp(-31*t))
    mix(pos,np.tanh(1.38*osc(p))*np.exp(-9*t)*env(t,.002,.1),v,0,.01)
def snare(pos,v):
    t=axis(.41)
    hiss=flt(rng.normal(size=len(t)),[1120,5250],'bandpass')
    for dt in (0,.013,.024):
        x=hiss*np.exp(-t*(34 if dt<.02 else 13))*env(t,.001,.1)
        mix(pos+dt,x,v,-.13 if dt==0 else .13,.44)
    mix(pos,osc(t*183+.09*(1-np.exp(-120*t)))*np.exp(-30*t)*env(t,.003,.1),v*.83,.06,.33)
def hat(pos,v):
    t=axis(.19)
    mix(pos,flt(rng.normal(size=len(t)),[5500,8350],'bandpass')*env(t,.002,.1)*np.exp(-31*t),v,.39,.2)
# Each chord holds two bars. The second pass carries a higher answering voice.
for i in range(16):
    b=8*i
    root,notes=chords[i%8]
    for j,key in enumerate(notes):
        if i%8==7 and j==1:
            pad(b,57,-.1,.026,4);pad(b+4,56,-.1,.026,4)
        else:pad(b,key,(j-1.5)*.16,.025 if j<3 else .018)
    pad(b,root+12,.12,.028)
    for off,d,key,v in [(0,2.38,0,1),(2.5,1.35,7,.55),(4,1.4,0,.93),(5.5,.9,12,.44),(6.5,1.39,7,.55)]:
        bass(b+off,root+key,d,v*.111)
    for j in range(16):
        if (j in (2,7,10,15) or (i<2 and j%2==1) or i==15 and j>10):continue
        n=notes[[0,2,1,3,2,0,1,2][j%8]]+12
        if i%8==7 and n==69 and j>=8:n-=1
        bell(b+j*.5+.013*(j%2),n,.020*(.82+.24*rng.random())*(1.16 if j%4==0 else .88),.48*osc(j*.18),True)
    if i not in (0,15):
        for j in range(8):
            if j%2==0:kick(b+j,.146 if j%4==0 else .105)
            elif i not in (1,8):snare(b+j,.034)
            hat(b+j+.51,.021 if j%2==0 else .015)
            if 9<=i<14 and j%2:hat(b+j+.764,.011)
        if i in (3,6,11,13):kick(b+6.75,.066)
# A restrained FM lead with rests between the calls.
phrases=[[(1,73),(2.5,69),(4,76),(6,73)],[(.5,71),(2,68),(5.5,66)],
         [(1.5,68),(3,71),(5,76)],[(0,73),(3.5,69),(5,68),(6,66)],
         [(1,66),(2,69),(4.5,73)],[(.5,74),(3,73),(5,69)],
         [(0,64),(1.5,69),(3,71),(5,73)],[(1,71),(3,66),(5,68)]]
for i in range(16):
    for j,(at,n) in enumerate(phrases[i%8]):
        if i==15 and j>0:continue
        if i>=8 and j==1:at+=.5
        bell(i*8+at,n,.054 if j==0 else .041,-.16+.2*osc(i*.12))
        if i in (9,10,12,14) and j==0:bell(i*8+at+.75,n+12,.012,.34)
# Periodic delay and convolution keep the tail on the next downbeat.
def circular(x,h):
    return np.fft.irfft(np.fft.rfft(x)*np.fft.rfft(h,n=N),n=N)
air=wet.copy()
for j in range(1,5):
    air+=np.roll(wet[:,::-1] if j%2 else wet,int(j*.75*beat*sr),axis=0)*(.49**j)
    dry+=np.roll(wet[:,::-1],int(j*.75*beat*sr),axis=0)*(.32**j)
for ch in range(2):
    t=axis(3.4)
    h=flt(rng.normal(size=len(t)),[240,4600],'bandpass')*np.exp(-1.85*t)*(t>.042)
    h/=(h@h)**.5
    dry[:,ch]+=.51*circular(air[:,ch],h)
# Mild tape saturation, matched seam, stereo headroom.
out=np.tanh(1.55*dry)
out*=.475/np.max(np.abs(out))
write(sys.argv[1],sr,np.round(out*32767).astype('<i2'))
print('Anden de neon',len(out)/sr,'s; peak',np.max(abs(out)),'rms',np.sqrt(np.mean(out**2)))
