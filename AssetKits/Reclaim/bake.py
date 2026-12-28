"""Generate the yard mini-kit. Run with Python -B, NumPy and Pillow on Windows."""
from io import BytesIO
from pathlib import Path
from math import cos, sin, pi
import random
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / 'Weathered'))
from kit_oxide import weather

R = random.Random(3175)
U = R.uniform
N = np.random.default_rng(1287)


def field(w, h, k):
    source = N.normal(size=(max(h//k, 2), max(w//k, 2))).astype('f')
    return np.asarray(Image.fromarray(source).resize((w, h), Image.Resampling.BICUBIC))


def rgba(a):
    return Image.fromarray(np.uint8(np.clip(a,0,255)))


def store(name, rgb, mask=None, card=False):
    # Rotate the vertical cards so local X rises along +Z in the engine.
    image = rgb.convert('RGB')
    if card:
        image = image.transpose(Image.Transpose.ROTATE_270)
        mask = mask.transpose(Image.Transpose.ROTATE_270)
    with BytesIO() as data:
        image.save(data, format='JPEG', quality=84, subsampling=0)
        data.seek(0)
        final = Image.open(data).convert('RGB')
    if mask is not None:
        final.putalpha(mask)
    final.save(HERE / ('T_'+name+'.png'))


def tint(rgb, gain=1):
    return tuple(int(min(255,max(0,c*gain))) for c in rgb)+(255,)


def leaves(d,x,y,angle,n,base,ivy):
    ux,uy=cos(angle),sin(angle)
    def p(a,b):return (x+n*(ux*a-uy*b), y+n*(uy*a+ux*b))
    if ivy:
        shape=[(.12,.29),(.34,.26),(.5,.4),(.56,.21),(1,0)]
    else:
        shape=[(.23,.18),(.66,.21),(1,0)]
    for s in (-1,1):
        d.polygon([(x,y)]+[p(a,b*s) for a,b in shape],tint(base,1+.13*s))
    if n>7:
        d.line([(x,y),p(.83,0)],tint(base,1.3))


def plants(name,ivy=False,sedge=False):
    w=h=256
    image=Image.new('RGBA',(w,h),(61,75,37,0))
    d=ImageDraw.Draw(image)
    if ivy:
        for thread in range(19):
            x=U(4,w-4)
            end=int(38+U(30,194)*(1-.32*abs(x-112)/144))
            bend=U(-.23,.23)
            last=(x,0)
            for y in range(0,end,7):
                x+=U(-3.5,3.5)+bend*7
                d.line([last,(x,y)],(79,67,40,255),R.choice([1,2]))
                last=(x,y)
                if R.random()>.8:continue
                for s in (-1,1):
                    gain=U(.56,1.3)*(.72+.35*thread/18)
                    base=tint(R.choice([(100,129,56),(77,109,66),(86,112,51),(142,131,64)]),gain)[:3]
                    leaves(d,x,y,pi*.5+s*U(.48,1.81),U(8,21)*(1-y/(end*1.72)),base,True)
    else:
        for i in range(131 if sedge else 76):
            x0=U(47,207)
            height=U(44,238)*(1-.18*abs(x0-128)/80)
            bend=U(-102,102)+(x0-128)*.2
            color=R.choice([(101,125,48),(117,119,63),(68,95,49),(137,128,64)])
            if sedge and R.random()>.5:color=(165,136,76)
            base=tint(color,U(.57,1.19))[:3]
            last=(x0,260)
            for k in range(1,12):
                t=k/11
                x=x0+bend*t**1.67
                y=259-height*t+abs(bend)*.45*t**3
                d.line([last,(x,y)],tint(base,.53+.62*t),max(1,int((1-t)*4)))
                last=(x,y)
                if not sedge and 2<k<11 and R.random()<.54:
                    leaves(d,x,y,-pi*.5+(-1)**k*U(.47,1.49),U(8,35)*(1-.46*t),base,False)
            if sedge and i%7==0:
                for j in range(8):
                    tx,ty=x+bend*.018*j,y-j*2
                    d.line([(tx,ty),(tx+(-1)**j*U(2,5),ty-5)],tint((185,149,84),U(.6,1.05)),2)
    arr=np.asarray(image.convert('RGB'),dtype=float)
    store(name,rgba(arr+(field(w,h,3)*5)[...,None]),image.getchannel('A'),True)


def moss():
    y,x=np.indices((256,256))
    wave=field(256,256,33)*.35+field(256,256,12)*.29+field(256,256,4)*.26+field(256,256,1)*.16
    region=1.09-((x-128)/119)**2-((y-128)/104)**2+.58*wave
    cover=(region>0)&(wave>-.38)&(abs(x-128)<126)&(abs(y-128)<125)
    rgb=np.array([86,103,41])+wave[...,None]*np.array([46,53,22])+field(256,256,1)[...,None]*17
    rgb=rgb+np.gradient(wave,axis=0)[...,None]*42
    store('Moss',rgba(rgb),rgba(cover*255))


def glass():
    n=256
    y,x=np.indices((n,n))
    dirt=field(n,n,5)*4+field(n,n,33)*7+field(n,n,1)*4
    reflection=23*((x*.67+y)%130<28)+11*((x*.67+y)%130<43)
    rgb=np.array([71,93,97])+(dirt+reflection-y*.085)[...,None]
    image=rgba(rgb)
    d=ImageDraw.Draw(image)
    m=Image.new('L',(n,n),255)
    rim=[(54,0),(69,29),(87,42),(89,55),(133,97),(151,64),
         (156,83),(187,31),(239,86),(232,151),(257,132),
         (260,214),(223,203),(202,205),(149,183),(122,195),
         (139,247),(71,178),(64,157),(56,164),(-1,121),
         (-1,45),(26,88),(38,63),(19,0)]
    ImageDraw.Draw(m).polygon(rim,0)
    d.line(rim+[rim[0]],(170,192,183),3)
    for i in (2,4,5,8,13,15,17,19,23):
        x,y=rim[i]
        p,q=x-128,y-128
        d.line([(x,y),(x+.27*p+5,y+.31*q-6),(x+4*p,y+4*q)],(149,164,162),1)
    store('Glass',image,m,True)


def coatings():
    for i,(name,base) in enumerate([('Patina',(102,113,107)),('Drab',(99,99,68)),('Scale',(133,82,52))]):
        shade=field(256,256,3)*6+field(256,256,35)*12+field(256,256,1)*7
        steel,_,_=weather(np.array(base)+shade[...,None],771+i,bias=(-.12,-.33,.16)[i],dark=i==1)
        store(name,rgba(steel))


def marker():
    # The sign uses the same normal orientation as the original Gate plate.
    sign=Image.new('RGB',(256,128),(65,70,44))
    d=ImageDraw.Draw(sign)
    cream=(233,220,177)
    d.rectangle((3,3,252,124),outline=cream,width=2)
    d.rectangle((8,67,247,119),(143,52,29))
    for label,rect in [('ARMY TRANSPORT',(60,19,179,34)),('EVACUATION',(20,76,216,34))]:
        font=ImageFont.truetype('impact.ttf',53)
        layer=Image.new('L',(600,70))
        ImageDraw.Draw(layer).text((0,0),label,font=font,fill=255)
        x,y,w,h=rect
        sign.paste(cream,(x,y,x+w,y+h),layer.crop(layer.getbbox()).resize((w,h),Image.Resampling.LANCZOS))
    for j in range(2):
        y=33+j*14
        d.line([(15,y),(33,y-11),(51,y)],cream,6)
    for x in (9,246):
        for y in (9,117):
            d.ellipse((x-2,y-2,x+2,y+2),(35,32,28))
    steel,_,_=weather(np.array(sign,dtype=float),418,-.31)
    store('Army',rgba(steel))


if __name__=='__main__':
    plants('Weed')
    plants('Sedge',sedge=True)
    plants('Ivy',ivy=True)
    moss()
    glass()
    coatings()
    marker()
