"""Paint the jade paper, engraved trim, landscapes and pictograms used by the HUD.
Run with Python, numpy and Pillow. All labels are live UE text.
"""
import math as m
from pathlib import Path
import random
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageChops

OUT = Path(__file__).resolve().parents[1] / 'Content/Jade'
OUT.mkdir(exist_ok=True)
K = 3
rng = random.Random(927)
noise = np.random.default_rng(102)
GOLD = '#E0BF80'
LIGHT = '#FFE6A4'
JADE = '#1A433E'
INK = '#102D2C'


def canvas(w, h):
    global im, pen, W, H
    W, H = w, h
    im = Image.new('RGBA', (w*K, h*K))
    pen = ImageDraw.Draw(im)


def save(name, factor=1.5):
    dst = im.resize((round(W*factor), round(H*factor)), Image.Resampling.LANCZOS)
    dst.save(OUT / (name + '.png'), compress_level=7)


def pts(xy):
    return [(round(x*K), round(y*K)) for x,y in xy]


def stroke(xy, col=GOLD, w=1):
    pen.line(pts(xy), col, max(1, round(w*K)), joint='curve')


def fill(xy, col, edge=None):
    pen.polygon(pts(xy), col)
    if edge:
        stroke([*xy, xy[0]], edge, .72)


def oval(x,y,a,b,c,edge=None,w=1):
    pen.ellipse(pts([(x-a,y-b),(x+a,y+b)]),c,edge,round(w*K))


def arc(x,y,a,b,t0,t1,n=20):
    return [(x+a*m.cos(t),y+b*m.sin(t)) for t in np.linspace(t0,t1,n)]


def curve(a,b,c,d):
    return [tuple((1-t)**3*i+3*t*(1-t)**2*j+3*t*t*(1-t)*k+t**3*l
                  for i,j,k,l in zip(a,b,c,d)) for t in np.linspace(0,1,26)]


def petal(x,y,a,b,t,col,edge=None):
    def p(u,v):
        return x+a*u*m.cos(t)-b*v*m.sin(t),y+a*u*m.sin(t)+b*v*m.cos(t)
    fill(curve(p(0,0),p(.21,-1),p(.53,-1),p(1,0))+
         curve(p(1,0),p(.54,.73),p(.31,1),p(0,0)),col,edge)


def frame(x,y,w,h,r,col=None,edge=GOLD,weight=1):
    # Inset quarter circles leave the corner shaped like a silk scroll mount.
    q=m.pi/2
    path=[]
    for a,b,t in [(x,y,q),(x+w,y,2*q),(x+w,y+h,3*q),(x,y+h,4*q)]:
        path+=arc(a,b,r,r,t,t-q)
    if col:
        fill(path,col)
    if edge:
        stroke(path+[path[0]],edge,weight)


def texture(low, high, opacity=250):
    y,x=np.mgrid[0:H,0:W].astype('f')
    v=y/H
    t=.21+.47*v+.17*np.cos(x/W*7+v*2)+.11*np.sin(x/W*11-3*v)
    z=noise.normal(size=(H,W))*1.9+np.sin((x-y)*1.1)*1.4
    for size,amp in ((55,2.9),(11,1.5),(4,1.1)):
        a=noise.normal(size=(H//size+2,W//size+2)).astype('f')
        z+=np.array(Image.fromarray(a).resize((W,H),Image.Resampling.BICUBIC))*amp
    rgb=np.stack([np.clip(a+(b-a)*t+z,0,255) for a,b in zip(low,high)],axis=2)
    mat=Image.fromarray(rgb.astype('uint8')).resize(im.size,Image.Resampling.BILINEAR)
    mat.putalpha(opacity)
    im.paste(mat)


def clipped(x,y,w,h,r):
    mask=Image.new('L',im.size)
    draw=ImageDraw.Draw(mask)
    draw.rectangle(pts([(x,y),(x+w,y+h)]),255)
    for u in (x,x+w):
        for v in (y,y+h):
            draw.ellipse(pts([(u-r,v-r),(u+r,v+r)]),0)
    im.putalpha(ImageChops.multiply(im.getchannel('A'),mask))


def mist(x,y,w,h,flip=1):
    for i,c in enumerate(['#345653','#2D504B','#203F3E','#143331']):
        start=.06+i*.13
        values=[]
        jitter=0
        for j in range(round(w)+1):
            u=j/w
            jitter=.78*jitter+rng.uniform(-.014,.014)
            f=(.05+.67*u**1.3+.09*m.cos(9*u-i*2)+.07*m.sin(22*u+2*i)
               +.016*m.cos(57*u+i)+jitter)*(1-start)
            values.append((x+flip*j,y-h*max(.006,f)))
        fill(values+[(x+flip*w,y),(x,y)],c)
        for j in range(8):
            k=rng.randrange(len(values)//3,len(values)-12)
            stroke(values[k:k+rng.randrange(9,51)],['#69806A','#486459','#536759','#867753'][i],.62)
        for _ in range(85):
            a,b=rng.choice(values)
            stroke([(a,b+2),(a-flip*8,b+h*.16)],c,.7)


def pagoda(x,y,s):
    dark='#0C2828'
    def at(u,v):return (x+s*u,y+s*v)
    for u in [-15,-12,0,12,15]:stroke([at(u,0),at(u,-19)],dark,1.8*s)
    for v in (0,-6,-14,-16):stroke([at(-17,v),at(17,v)],dark,s*1.4)
    for v,w in [(-18,24),(-25,16)]:
        roof=curve(at(-w,v-4),at(-w+4,v),at(-w*.21,v-3),at(0,v-10))
        roof+=curve(at(0,v-10),at(w*.21,v-3),at(w-4,v),at(w,v-4))
        fill(roof+[at(w*.68,v),at(-w*.68,v)],dark)
        stroke(roof,'#586854',.6)
    stroke([at(0,-33),at(0,-39)],dark,1.2*s)
    oval(*at(0,-38),s,s,dark)
    for i in range(6):
        a=at(37+i*4,3-i*8)
        stroke([at(34+i*4,10-i*8),a],dark,(4-i*.48)*s)
        for j in [-1,1]:
            b=at(40+i*4+j*rng.uniform(8,19),-9-i*8)
            stroke([a,b],dark,s*1.5)
            for _ in range(21):
                oval(b[0]+s*rng.uniform(-11,11),b[1]+s*rng.uniform(-4,2),s*3,s*2,dark)


def plum(x,y,s,dir=1):
    def p(u,v):return x+dir*s*u,y+s*v
    for knots in [[(0,82),(25,58),(60,38),(108,-4)],[(16,65),(31,28),(59,26),(70,9)],[(40,44),(69,34),(77,51),(103,39)]]:
        path=curve(*(p(u,v) for u,v in knots))
        stroke(path,'#815235',3.3*s)
        stroke(path,'#CF9561',1.2*s)
    for u,v,r in [(25,53,10),(41,35,8),(65,31,10),(79,41,6),(90,10,6),(67,11,4),(13,68,4),(97,44,3)]:
        a,b=p(u,v)
        for i in range(5):
            t=i*1.257+r*.32
            petal(a,b,r*1.12*s,r*.55*s,t,rng.choice(['#F8D6AB','#EBA88B','#F7B69C','#FFF0D1']))
            stroke([(a,b),(a+m.cos(t)*r*.65*s,b+m.sin(t)*r*.65*s)],'#BE6D55',.7)
        oval(a,b,2*s,2*s,LIGHT)


def lotus(x,y,s):
    for v in range(5):
        stroke(arc(x,y+v*2,s*(29+v*12),s*(4+v*1.7),.34+v,4.8+v),'#8B8155',.7)
    for u,v,r in [(-36,1,18),(23,3,13),(-17,-2,11),(45,0,16)]:
        a,b=x+s*u,y+s*v
        oval(a,b,r*s,r*s*.33,'#456850','#9F975C',.65)
        for i in range(7):stroke([(a,b),(a+r*s*m.cos(i),b+r*s*.3*m.sin(i))],'#807948',.48)
    for i in [0,6,1,5,3,2,4]:
        petal(x,y-3*s,s*(17+2*min(i,6-i)),s*7,-2.83+.42*i,['#E8A480','#F0BC98','#EFB797','#E4AA84','#F5D7AE','#FBDCB6','#E1A580'][i],'#DFA77A')
    oval(x,y-6*s,4*s,2*s,LIGHT)


def cloud(x,y,s):
    knots=[(0,0),(77,0),(86,-7),(58,-9),(66,-2),(103,-3),(137,-14),(114,-17),
           (119,-11),(172,-17),(198,-26),(230,-23),(266,-28)]
    path=[(x+s*u,y+s*v) for u,v in knots]
    for i,(a,b) in enumerate(zip(path,path[1:])):
        c=curve(a,(a[0]+(b[0]-a[0])*.56,a[1]),(b[0]-(b[0]-a[0])*.67,b[1]),b)
        stroke(c,'#C39356',1.55 if i<9 else .82)
        stroke([(u,v+2.4) for u,v in c],'#967342',.57)


def base(name,w,h,r=16):
    canvas(w,h)
    texture((10,37,37),(29,69,62),247)
    if name=='Page':
        # Leave an unpainted margin behind the key legend.
        mist(680,h-69,w-685,108)
        mist(384,h-69,380,96,-1)
        plum(8,0,.92)
    elif name=='Speech':
        mist(w*.54,h-4,w*.46,h*.73)
        pagoda(w-90,h-85,1.05)
        plum(0,0,1.05)
        lotus(70,h-13,1.15)
    elif name=='Status':
        mist(w*.37,45,w*.59,37)
    else:
        mist(w*.53,h-4,w*.47,89)
        pagoda(w-81,h-39,.97)
        plum(6,0,.82)
        lotus(72,h-13,.77)
    clipped(3,3,w-6,h-6,r)
    frame(3,3,w-6,h-6,r,weight=1.75)
    frame(8,8,w-16,h-16,r-3,edge='#9F895C',weight=.72)
    save(name)


base('Page',1160,666,20)
base('Speech',1140,181)
base('Status',316,145,13)
base('Rest',546,416)
canvas(588,446)
texture((14,42,43),(31,75,69),238)
mist(280,440,300,150)
mist(310,440,298,99,-1)
cloud(14,427,.57)
clipped(3,3,582,440,10)
frame(3,3,582,440,10,edge='#A09367')
save('Chart')
canvas(480,446)
texture((19,49,48),(32,73,68),219)
mist(125,441,353,138)
pagoda(382,404,1.06)
lotus(297,84,1.16)
clipped(3,3,474,440,10)
frame(3,3,474,440,10,edge='#A09367')
save('Place')

for name,w,h in [('Node',150,44),('Selected',150,44),('Badge',274,54),('Card',310,48),('Active',310,48),('Stamp',31,50),('Key',36,32),('Toast',496,52)]:
    canvas(w,h)
    bright=name in ('Selected','Active')
    r=8 if name in ('Card','Active','Badge') else 5
    if bright:
        texture((252,232,178),(219,165,91),255)
        for i in range(5):
            stroke(arc(w-14,h-5,7+i*5,3+i*2,m.pi,1.55*m.pi),'#C09857',.7)
    elif name=='Stamp':
        texture((133,49,32),(192,80,49))
    elif name in ('Node','Badge'):
        texture((27,65,58),(46,94,77))
    else:
        texture((10,29,29),(21,48,44),231)
    clipped(2,2,w-4,h-4,r)
    frame(2,2,w-4,h-4,r,edge=LIGHT if bright else '#CBAC74',weight=1.35 if name!='Key' else 1)
    if bright or name in ('Node','Badge'):
        frame(5,5,w-10,h-10,r-2,edge='#AF834B' if bright else '#897A50',weight=.75)
    if name in ('Card','Active'):
        oval(35,24,17,17,None,'#AD7C40' if bright else '#DAB576',.9)

        alpha=im.getchannel('A')
        ramp=np.clip((1.-np.arange(w*K)/(w*K))*4.6,0,1)
        im.putalpha(Image.fromarray((np.array(alpha)*ramp[None,:]).astype('uint8')))
    if name=='Key':
        # Rounded individual keycaps, without the inner-cut panel corners.
        canvas(w,h)
        pen.rounded_rectangle(pts([(1,1),(w-1,h-1)]),4*K,fill='#142523CA',outline='#D9BB80',width=K)
    save(name,2)

canvas(535,104)
cloud(201,50,1.17)
stroke([(5,78),(207,78)],GOLD,1)
for a,b in ((136,178),(160,206)):
    stroke(curve((a,78),(a+9,71),(b-10,56),(b,78)),GOLD,1)
save('Cloud')
canvas(232,100)
pen.rounded_rectangle(pts([(29,27),(W-29,H-27)]),14,fill='#F0AF58B8')
im=im.filter(ImageFilter.GaussianBlur(13*K))
save('Glow')

# A single white mask strip. The HUD tints it gold or dark ink.
canvas(32*20,32)
c='#FFFFFF'
for i in range(20):
    x=i*32+16
    def path(points,w=1.9):
        stroke([(x+u,16+v) for u,v in points],c,w)
    def dot(u,v,r):oval(x+u,16+v,r,r,c)
    if i==0:  # mountains
        path([(-14,6),(-7,-5),(-2,0),(4,-10),(14,6)])
        path([(-8,9),(-1,0),(4,4),(7,0),(13,8)],1.1)
    elif i==1:  # fish
        fill(arc(x-3,16,10,6,0,2*m.pi),c)
        path([(4,-1),(13,-6),(11,0),(13,6),(4,1)],2)
        path([(-7,-4),(-2,-9),(3,-5)])
        oval(x-9,15,1.3,1.3,'#ffffff00')
    elif i==2:
        fill(arc(x,19,10,8,0,2*m.pi),c)
        path([(-6,-11),(-4,-5),(4,-5),(6,-11),(0,-9),(-6,-11)],2.6)
        stroke([(x-3,13),(x-5,18)],'#ffffff00',1.8)
        stroke([(x+3,13),(x+5,17)],'#ffffff00',1.8)
    elif i==3:
        path([(-10,9),(-7,-10),(11,-10),(8,10),(-10,9),(-8,6),(8,6)])
        path([(-2,-9),(-4,5)])
    elif i==4:
        for j in range(5):petal(x-3,14,14,3,-1.8+1.1*j,c)
        path([(-5,-4),(-11,11)],1)
    elif i==5:
        path([(-13,4),(13,4),(8,10),(-9,10),(-13,4)])
        path([(0,-12),(0,4)])
        fill([(x-2,5),(x-9,17),(x-2,17)],c)
        fill([(x+2,8),(x+9,17),(x+2,17)],c)
    elif i==6:
        stroke(arc(x+4,6,2,2,0,2*m.pi),c,1.8)
        path([(4,-8),(4,5)])
        stroke(arc(x-2,21,6,6,0,m.pi),c,2)
        path([(-8,6),(-8,0),(-4,2)])
    elif i==7:
        oval(x,14,11,8,None,c,2)
        path([(-4,5),(-8,10),(1,6)])
        for j in [-5,0,5]:dot(j,-2,1.3)
    elif i==8:
        for j in [-1,1]:
            path([(j*10,-3),(j*10,-10),(j*4,-6),(0,-6)])
            dot(j*4,1,1.4)
        stroke(arc(x,15,10,10,-.24,3.38),c,1.8)
        path([(-2,4),(0,5),(2,4)],1)
    elif i==9:
        for u,v in [(-10,0),(-4,-7),(4,-7),(10,0)]:dot(u,v,2.7)
        oval(x,22,6,5,c)
    elif i==10:
        path([(-8,-10),(8,-10),(8,10),(-8,10),(-8,-10)])
        path([(0,-10),(0,10)])
        path([(-4,-2),(11,-2),(7,-6),(11,-2),(7,2)])
    elif i==11:
        path([(-9,10),(8,-9)])
        for j in range(3):
            petal(x-8+j*5,24-j*6,10,4,-1.6,c)
            petal(x-7+j*5,25-j*6,10,4,.03,c)
    elif i==12:
        oval(x,15,8,10,None,c,2)
        for j in [-1,1]:path([(-5,j*10-1),(5,j*10-1)])
        path([(0,9),(0,13)],2)
        oval(x,15,3,10,None,c,1)
    elif i==13:
        oval(x,14,8,8,None,c,2)
        path([(-7,2),(0,12),(7,2)])
        dot(0,-2,2.5)
    elif i==14:
        dot(0,0,6.5)
        for j in range(8):
            t=j*m.pi/4
            path([(r*m.cos(t),r*m.sin(t)) for r in [9,13]],2)
    elif i==15:
        path([(-9,-6),(0,5),(9,-6)])
        path([(-9,-6),(-12,-2),(0,10),(12,-2),(9,-6)])
        for j in [-1,1]:stroke(arc(x+j*5,12,5,5,m.pi,2*m.pi),c,2)
    elif i==16:
        path([(-12,1),(0,-10),(12,1)])
        path([(-8,-1),(-8,9),(8,9),(8,-1)])
        path([(-3,9),(-3,2),(3,2),(3,9)])
    elif i==17:
        path([(-9,9),(8,-10)])
        path([(2,-11),(8,-10),(10,-5)])
        path([(-9,-8),(9,9)])
    elif i==18:
        path([(-12,-5),(-5,-10),(0,-6),(5,-10),(12,-5),(8,2),(6,1),(6,10),(-6,10),(-6,1),(-8,2),(-12,-5)])
        path([(0,-6),(4,-1),(-5,7)],1)
    elif i==19:
        path([(-11,9),(-11,-6),(-5,-6),(-2,-9),(3,-9),(5,-6),(11,-6),(11,9),(-11,9)])
        stroke(arc(x,17,5,5,0,2*m.pi),c,1.8)
save('Glyphs',3)


canvas(12,256)
for j in range(256*K):
    a=round(255*(1-j/(256*K))**1.75)
    pen.line([(0,j),(12*K,j)],(2,19,20,a),1)
save('Shade',1)

# The wider archive rows need their own undistorted gilding and icon well.
for name,active in (('Record',False),('Chosen',True)):
    canvas(640,54)
    if active:
        texture((255,236,184),(221,169,94),255)
    else:
        texture((9,31,30),(24,59,53),235)
    clipped(2,2,636,50,9)
    edge='#966632' if active else '#C9A46B'
    frame(2,2,636,50,9,edge=LIGHT if active else '#AF935F',weight=1.15)
    if active:
        frame(5,5,630,44,7,edge='#C38F4F',weight=.75)
    oval(38,27,17,17,None,edge,.9)
    stroke([(232,15),(232,39)],edge,.7)
    for i in range(3):
        stroke(arc(625,45,14+i*6,6+i*3,m.pi,m.pi*1.5),edge,.7)
    save(name)
