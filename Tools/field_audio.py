"""Original procedural soundscapes and temple bells. No sample packs needed."""
from pathlib import Path
import wave
import numpy as np
folder=Path(__file__).resolve().with_name('Field')
folder.mkdir(exist_ok=True)
rng=np.random.default_rng(3401)
rate=32000
def store(name,y):
    y=y-np.mean(y)
    y[:480]*=np.linspace(0,1,480)
    y[-1300:]*=np.linspace(1,0,1300)
    print(name,'peak',round(abs(y).max(),3),'rms',round(np.sqrt(np.mean(y**2)),3))
    assert 0.005<abs(y).max()<1
    with wave.open(str(folder/(name+'.wav')),'wb') as w:
        w.setparams((1,2,rate,0,'NONE',''))
        w.writeframes((y*31800).astype('<i2').tobytes())
tau=2*np.pi
for name,hz in [('BellLow',164.814),('BellMid',220.),('BellHigh',277.182)]:
    t=np.arange(rate*6)/rate
    y=np.zeros_like(t)
    for freq,amp,sustain in [(1,.21,2.3),(1.99,.12,1.9),(2.48,.05,2.1),(3.21,.105,1.35),(4.16,.037,.83),(5.91,.022,.47),(8.32,.018,.3)]:
        y+=amp*np.sin(tau*t*hz*freq)*np.exp(-t/sustain)*(.81+.19*np.sin(tau*.87*t))
    store(name,y*(1-np.exp(-150*t)))
t=np.arange(rate*17)/rate
def bed(n):
    return np.convolve(rng.normal(size=t.size),np.ones(n)/np.sqrt(n),mode='same')
def chirps(y,n,hz):
    for i in range(n):
        offset=rng.integers(t.size-rate)
        w=rng.uniform(.05,.22)
        x=t[:int(w*rate)]
        y[offset:offset+x.size]+=.063*np.sin(tau*x*hz*(rng.uniform(.7,1.1)+.06*np.sin(tau*x/w)))*np.sin(np.pi*x/w)**2
sea=(bed(19)*.031+bed(246)*.09+bed(81)*.021)*(.48+.45*np.sin(tau*t*4/17+.31*np.sin(tau*t/17)))
store('SouthTide',sea)
stream=bed(13)*.043+bed(48)*.041+bed(8)*.025
for i in range(286):
    start=rng.integers(t.size-rate)
    x=t[:int(rate*.15)]
    f=rng.integers(460,1490)
    stream[start:start+x.size]+=.053*np.sin(tau*f*x*(1+x*1.82))*np.exp(-32*x)
chirps(stream,8,2600.)
store('RillSong',stream)
garden=bed(7)*.006+bed(165)*.024
chirps(garden,29,2958.)
store('WildBough',garden)
snow=bed(77)*.033+bed(383)*.042+bed(13)*.008
snow+=.025*np.sin(tau*233*t+6.*np.cos(2*t))
store('QuietPines',snow*(.56+.33*np.sin(tau*t*3/17)))
dusk=bed(81)*.022
for k in range(5):
    center=rng.uniform(2700,3930)
    dusk+=.014*np.sin(tau*center*t)*np.maximum(0.,np.sin(tau*t*(k+13.3)))**3*np.maximum(0.,np.sin(tau*t*(.13+k*.07)+k))
store('Crickets',dusk)
