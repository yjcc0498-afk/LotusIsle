import numpy as np, wave, os
os.chdir(os.path.dirname(os.path.abspath(__file__)))
rate=32000
rng=np.random.default_rng(23)
def save(name,y):
    with wave.open(name+'.wav','wb') as w:
        w.setparams((1,2,rate,0,'NONE',''))
        w.writeframes((np.clip(y,-1,1)*32000).astype('<i2').tobytes())
def song(name,notes,duration):
    y=np.zeros(int(rate*duration))
    for at,n,amp in notes:
        i=int(at*rate)
        t=np.arange(min(len(y)-i,rate*5))/rate
        a=2*np.pi*293.665*2**(n/12)*t
        y[i:i+len(t)]+=amp*(1-np.exp(-t*90))*np.exp(-t*1.25)*(np.sin(a)+.36*np.sin(a*2.001)*np.exp(-t*2)+.17*np.sin(a*3.009)*np.exp(-t*3)+.09*np.sin(a*4.21)*np.exp(-t*5))
    if name=='Lake':
        for b in [18,90,400]:
            x=rng.normal(size=len(y))
            y+=.032*np.convolve(x,np.ones(b)/b,mode='same')*(1+.28*np.sin(np.arange(len(y))*6.28/(rate*6)))
        for start in [5,5.25,5.59,21,21.23,36,36.45]:
            i=int(start*rate)
            t=np.arange(4600)/rate
            y[i:i+len(t)]+=.016*np.sin(t*6.28*(2100+350*np.sin(t*17)))*np.sin(np.pi*t/t[-1])**2
    y[-3200:]*=np.linspace(1,0,3200)
    save(name,y)
song('Lake',[(i*1.5,n,.068 if n>=0 else .078) for i,n in enumerate([-12,7,9,14,12,7,2,-5,0,2,4,7,2,-10,-5,2,-12,7,12,14,16,14,9,-5,7,4,2,0,-12])],48)
song('Chime',[(0,19,.3),(.18,26,.21),(.53,31,.15)],3.5)
song('Call',[(0,12,.16),(.14,16,.16)],1.2)
song('Home',[(i*.32,n,.23) for i,n in enumerate([0,7,9,14,16,19,24])],5)
t=np.arange(17000)/rate
save('Mew',.18*np.sin(np.cumsum(6.28/rate*(530+165*np.sin(7*t)-220*t)))*np.sin(t*5.91)**1.5)

# Small percussive effects and a rain bed
t=np.arange(rate*14)/rate
bed=rng.normal(0,.032,len(t))
bed+=np.convolve(rng.normal(size=len(t)),np.ones(67)/67,mode='same')*.32
for i in range(830):
    start=rng.integers(len(t)-3200)
    x=t[:3200]
    bed[start:start+3200]+=.042*np.sin(6.28*(rng.integers(560,3200)*x+1280*x*x))*np.exp(-77*x)
save('Rainfall',bed)
t=np.arange(rate)/rate
save('Splash',.4*np.sin(6.28*(343*t+855*t*t))*np.exp(-11*t)+.14*rng.normal(size=len(t))*np.exp(-9*t))
save('Purr',.15*(np.sin(6.28*t*97)+.44*np.sin(6.28*t*195))*(.7+.3*np.sin(6.28*t*23))*np.sin(np.pi*t))
song('Harvest',[(0,12,.23),(.12,19,.21),(.32,21,.16)],1.9)

for name,key in [('SpringNote',0),('ReedNote',7),('EmberNote',12)]:
    song(name,[(0,key,.29),(.025,key+12,.11)],2.65)
song('EgretTheme',[(i*.43,key,.168) for i,key in enumerate([0,7,12,7,0,4,7,12,16,19,16,14,7,9,12,7,14,12,19])]+[(i*1.72,key,.125) for i,key in enumerate([-12,-5,-8,-3,0])],10.3)
