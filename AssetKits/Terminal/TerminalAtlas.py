"""Generate the terminal's 4 x 4 colour atlas. Windows Python, Pillow and numpy."""
from pathlib import Path
import numpy as np
from PIL import Image, ImageFont, ImageDraw, ImageFilter

OUT = Path(__file__).parent
RNG = np.random.default_rng(4130)
R = RNG.integers
N = 256
Y, X = np.mgrid[:N, :N]
EDGE = np.minimum.reduce([X, Y, 255-X, 255-Y])
BASE = [(116,128,116),(89,104,97),(56,66,63),(35,40,39),
        (143,148,136),(23,26,25),(90,74,55),(189,136,59),
        (90,97,88),(153,153,129),(68,70,62),(30,33,30),
        (32,36,32),(25,30,27),(68,75,63),(125,136,120)]

def field(nx,ny):
    a = RNG.normal(0,1,(ny,nx)).astype('float32')
    return np.array(Image.fromarray(a).resize((N,N),Image.Resampling.BICUBIC))

def roll(v):
    return np.uint8(np.clip(v,0,255))

def paint(i):
    value = np.array(BASE[i])
    exposed = i in (0,1,2,4,6,8,9,15)
    noise = field(256,256)
    patina = field(5,5)
    grain = field(30,30)
    dirt = np.clip(field(65,7)*.7+field(20,4)*.3+grain*.25-.9,0,1)
    edge = np.exp(-EDGE/9)
    p = value + (noise*3.1+grain*3+patina*4+field(3,125)*1.6)[:,:,None]
    if exposed:
        p -= (edge*17+dirt*14)[:,:,None]
        p *= (1-.15*np.clip((Y-175)/80+patina*.5,0,1))[:,:,None]
        chips = edge*1.25+field(28,28)*.52+grain*.47+noise*.31+field(103,103)*.28
        p[chips>1.82] = [89,62,43]
        p[chips>2.12] = [50,43,35]
        p[chips>2.34] = [161,155,128]
    if i == 11:
        p[:]=[34,44,37]
        p[((X-128)**2+(Y-128)**2)<115**2]=[56,110,76]
        p[((X-128)**2+(Y-128)**2)<86**2]=[133,202,132]
        p[((X-112)**2+(Y-95)**2)<48**2]=[216,242,176]
    tile = Image.fromarray(roll(p))
    d = ImageDraw.Draw(tile,'RGBA')
    if exposed:
        for _ in range(52):
            x,y=R(5,245,size=2)
            d.line((x,y,x+R(-6,7),y+R(-7,22)),fill=(211,211,175,int(R(10,64))))
        for _ in range(210):
            x,y=R(5,245,size=2)
            d.rectangle((x,y,x+R(0,2),y+R(0,2)),(60,40,26,int(R(25,112))))
    return tile

def label(base):
    # Store fixed-aspect strips inside tile 12, 13 and 14.
    d = ImageDraw.Draw(base,'RGBA')
    white=(210,209,187)
    gold=(214,157,72)
    def text(x,y,s,size,col=white,face="consolab"):
        d.text((x,y),s,font=ImageFont.truetype(face+'.ttf',size),fill=col,anchor='lm')
    d.rectangle((5,5,250,51),outline=(125,133,117),width=2)
    for x in (13,24,35):
        d.polygon([(x,40),(x+8,40),(x+18,16),(x+10,16)],fill=white)
    text(59,29,'THALOS',34,white,'arialbd')
    d.line((208,12,208,45),fill=white)
    text(215,29,'03',25,gold)
    d.rectangle((4,65,251,156),fill=(43,49,41),outline=white,width=2)
    text(13,86,'TERMINAL    /    K03',21)
    d.line((14,101,242,101),fill=white)
    text(14,117,'MODEL  DT-8     240 V AC',16)
    text(14,139,'S/N   A0094-37-B',16)
    d.rectangle((4,169,251,249),fill=(176,166,130))
    for i in range(14,241,4):
        d.rectangle((i,177,i+int(R(1,4)),214),(52,54,49))
    text(12,232,'ASSET    8  434  027',20,(47,45,38))
    return base

def caution(base):
    d = ImageDraw.Draw(base,'RGBA')
    fg=(219,164,72)
    bg=(37,38,33)
    d.rectangle((5,5,250,247),fill=fg,outline=bg,width=5)
    d.polygon([(126,19),(28,175),(226,175)],fill=bg)
    d.polygon([(126,39),(48,164),(206,164)],fill=fg)
    d.polygon([(122,60),(152,60),(121,102),(158,96),(108,151),(124,113),(96,117)],fill=bg)
    d.text((128,209),'HIGH VOLTAGE',font=ImageFont.truetype('arialbd.ttf',29),fill=bg,anchor='mm')
    return base

def make():
    atlas=Image.new('RGB',(1024,1024))
    for i in range(16):
        t=paint(i)
        if i==12: t=label(t)
        if i==13: t=caution(t)
        atlas.paste(t,(256*(i%4),256*(i//4)))
    atlas.save(OUT/'T_TerminalCase.png')

if __name__=='__main__':
    make()
