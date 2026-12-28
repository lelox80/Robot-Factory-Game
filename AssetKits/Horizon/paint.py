"""Original evergreen, road and forest-floor maps. Run with Python, Pillow & numpy."""
from io import BytesIO
from pathlib import Path
from math import sin, cos, pi
from random import Random
import numpy as np
from PIL import Image, ImageDraw

out=Path(__file__).parent
r=Random(513)
rand=r.uniform
prng=np.random.default_rng(128)


def finish(im,name):
    f=BytesIO()
    im.convert('RGB').save(f,'JPEG',quality=84,subsampling=0)
    rgb=Image.open(f).convert('RGB')
    if im.mode=='RGBA':
        rgb.putalpha(im.getchannel('A'))
    rgb.save(out/('T_'+name+'.png'))


def field(period):
    # Bilinear, wrapping lattice noise.
    side=512//period
    a=prng.standard_normal((side,side))
    y,x=np.mgrid[0:512,0:512]/period
    def at(i,j):
        return a[(x.astype(int)+i)%side,(y.astype(int)+j)%side]
    u,v=x%1,y%1
    return (at(0,0)*(1-u)+at(1,0)*u)*(1-v)+(at(0,1)*(1-u)+at(1,1)*u)*v


def raster(a):
    return Image.fromarray(np.uint8(np.clip(a,0,255)))


y,x=np.mgrid[0:512,0:512]
dirt=field(8)*8+field(2)*9+field(1)*11+field(64)*6
patch=(field(64)+field(16)*.6+field(4)*.23)
a=dirt[:,:,None]+[66,60,48]+np.clip(patch,0,1)[:,:,None]*[-15,7,-9]
im=raster(a)
draw=ImageDraw.Draw(im)
for _ in range(5800):
    i,j=rand(1,510),rand(1,510)
    c=rand(.38,1.56)
    draw.line((i,j,i+rand(-4,4),j+rand(-3,3)),tuple(int(k*c) for k in (75,63,42)),1)
finish(im,'Duff')
pavement=field(64)*4+field(16)*5+field(2)*6+field(1)*7
wear=field(4)+field(1)*.84
u=abs(x-256.)
shoulder=np.clip((u+wear*3-181)*.065,0,1)[:,:,None]
tire=np.exp(-((abs(u-91)-41)/12)**2)
tar=(pavement-12*tire)[:,:,None]+[63,66,68]
a=tar*(1-shoulder)+a*shoulder
paint=((abs(u-174)<3.7)|((u<3.6)&(y>90)&(y<265))) & (wear>-.83)
a+=paint[:,:,None]*np.clip(105+wear*25,40,130)[:,:,None]*[1,.935,.78]
finish(raster(a),'Spur')

atlas=Image.new('RGBA',(1024,1024),(40,53,43,0))
def shade(rgb,v):
    return tuple(round(min(255,k*v)) for k in rgb)+(255,)


# Side profile, crown profile and stripped bark. The empty pixels carry
# needle colour as well so texture minification never produces white fringes.
for n in range(4):
    im=Image.new('RGBA',(448,256),(48,62,54,0))
    draw=ImageDraw.Draw(im)
    base=[(63,80,61),(47,70,62),(61,75,52),(55,68,63)][n]
    pts=[(8+425*t,107+42*sin(2.8*t)+rand(-3,3)) for t in (i/30 for i in range(31))]
    if n>=2:
        pts=[(i,100-35*sin((i/430)*pi)+rand(-4,4)) for i,_ in pts]
    for k,(i,j) in enumerate(pts[:-1]):
        t=k/30
        draw.line([(i,j),pts[k+1]],(76,60,44,255),max(2,round(10-8*t)))
        if k<2:
            continue
        for side in (-1,1):
            drop=(1 if n>=2 and side<0 and rand(0,1)>.25 else side)
            b=rand(.56,1.27)
            dx=min(436-i,rand(32,87)*(1.2-t))
            length=rand(50,102)*(1-.59*t)*drop
            if n>=2 and drop>0:
                length*=1.33
            for m in range(17):
                f=m/16
                xx=i+dx*f+5*sin(pi*f)
                yy=j+length*f
                sz=rand(5,25)*(1-f*.68)
                for e in (-1,1):
                    end=(xx+sz*e,yy+drop*sz*.58)
                    draw.line([(xx,yy),end],shade(base,b*rand(.75,1.48)),r.randint(2,5))
                    for _ in range(4):
                        draw.line([(xx+rand(-6,6),yy), (end[0]+rand(-6,6),end[1]+rand(-8,8))],
                                  shade(base,b*rand(.6,1.75)),1)
    atlas.paste(im,((n%2)*448,(n//2)*256))
bark=raster(dirt[:,:128,None]+np.repeat(field(16)[:32,:128],16,axis=0)[:,:,None]*13+[81,65,57])
atlas.paste(bark,(896,0))
for n in range(4):
    im=Image.new('RGBA',(256,512),(35,46,43,0))
    draw=ImageDraw.Draw(im)
    draw.line((128,505,128,20),(68,53,39,255),5)
    for k in range(148):
        t=k/147
        j=408-395*t+rand(-7,7)*(1-t)
        reach=rand(55,116)*(1-t)**(.67+.1*n)
        ii=128+reach*(-1)**k
        jj=j+rand(-.22,.42)*reach
        b=rand(.58,1.08)
        base=[(42,57,51),(49,66,53),(48,58,50),(54,69,62)][n]
        draw.line((128,j,ii,jj),shade(base,b),4)
        for h in range(32):
            u=h/32
            ix=128+u*(ii-128)
            jy=j+u*(jj-j)
            tw=rand(4,28)*(1-u*.48)*(1-t*.72)
            draw.line((ix,jy-4,ix+rand(-4,4),jy+tw),shade(base,b*rand(.62,1.48)),r.randint(2,6))
    atlas.paste(im,(n*256,512))
finish(atlas,'Fir')
