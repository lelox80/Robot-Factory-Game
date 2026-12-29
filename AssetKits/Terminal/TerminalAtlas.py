"""Generate 16 worn industrial tiles in a 256 px atlas. Windows Python, Pillow and numpy.

The original 4 x 4 UV layout stays intact. The PNG stores the decoded JPEG
so the terminal can use point filtering without re-encoding during import.
"""
from io import BytesIO
from pathlib import Path
import numpy as np
from PIL import Image, ImageFont, ImageDraw

OUT = Path(__file__).parent
RNG = np.random.default_rng(4130)
R = RNG.integers
N = 256
Y, X = np.mgrid[:N, :N]
EDGE = np.minimum.reduce([X, Y, 255-X, 255-Y])
BASE = [(134,129,104),(109,104,81),(63,61,51),(40,37,33),
        (149,140,116),(27,25,22),(90,74,55),(189,136,59),
        (97,88,69),(163,146,110),(68,70,62),(30,33,30),
        (32,33,26),(25,30,27),(68,75,63),(147,139,112)]

# The 64 px tiles each contain exactly eight JPEG blocks per side. Retain
# full chroma resolution so the amber label and the lamp stay distinct.
TILE = 64
JPEG_QUALITY = 54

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
        p += (field(11,10)*8+field(36,38)*7)[:,:,None]
        p -= (edge*24+dirt*26)[:,:,None]
        p *= (1-.31*np.clip((Y-147)/108+patina*.37,0,1))[:,:,None]
        # Corrosion spreads from edge damage, then leaves darker runoff.
        chips = edge*1.31+field(16,16)*.51+grain*.42+noise*.13+field(52,52)*.3
        oxide = np.clip((chips-.76)*.92,0,1)
        p -= oxide[:,:,None]*[12,36,39]
        p[chips>1.47] = [139,82,43]
        p[chips>1.68] = [85,49,32]
        p[chips>1.86] = [51,39,28]
        p[chips>2.21] = [162,144,107]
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
    tile = tile.resize((TILE,TILE),Image.Resampling.BOX)
    if exposed:
        d = ImageDraw.Draw(tile,'RGBA')
        # Wear on the narrow front lip samples these same small UV ranges.
        for x,y in [(15,10),(19,37),(34,46),(53,49),(8,44),(23,57)]:
            x+=int(R(-1,2))
            y+=int(R(-1,2))
            d.line((x,y,x-1,y+int(R(4,12))),(67,38,19,88),width=1)
            d.rectangle((x-1,y-1,x+1,y+1),(128,67,34,142))
            d.line((x-1,y,x+1,y-1),(62,42,27),width=1)
            d.point((x-1,y+1),(184,165,129))
    return tile

def label(base):
    # Rear data plate, pedestal inventory tag and blank front insert.
    base=base.resize((N,N),Image.Resampling.NEAREST)
    d = ImageDraw.Draw(base,'RGBA')
    white=(210,209,187)
    def text(x,y,s,size,col=white,face="consolab"):
        d.text((x,y),s,font=ImageFont.truetype(face+'.ttf',size),fill=col,anchor='lm')
    d.rectangle((4,65,251,156),fill=(43,49,41),outline=white,width=2)
    text(13,86,'TERMINAL    /    K03',21)
    d.line((14,101,242,101),fill=white)
    text(14,117,'MODEL  DT-8     240 V AC',16)
    text(14,139,'S/N   A0094-37-B',16)
    d.rectangle((4,169,251,249),fill=(176,166,130))
    for i in range(14,241,4):
        d.rectangle((i,177,i+int(R(1,4)),214),(52,54,49))
    text(12,232,'ASSET    8  434  027',20,(47,45,38))
    base=base.resize((TILE,TILE),Image.Resampling.BOX)
    d=ImageDraw.Draw(base)
    # Brushed steel blank with two recessed fasteners and edge scuffs.
    d.rectangle((1,1,62,12),fill=(83,78,64),outline=(52,48,42))
    d.line((2,2,60,2),fill=(129,119,99))
    d.line((7,4,43,4),fill=(94,88,72))
    d.line((18,10,57,10),fill=(71,67,56))
    d.line((10,11,15,11),fill=(119,101,74))
    d.point((53,3),fill=(146,127,99))
    for x in (4,58):
        d.rectangle((x,6,x+1,7),fill=(37,35,31))
        d.point((x,8),fill=(143,133,109))
    return base

def caution(base):
    base=base.resize((N,N),Image.Resampling.NEAREST)
    d = ImageDraw.Draw(base,'RGBA')
    fg=(219,164,72)
    bg=(37,38,33)
    d.rectangle((5,5,250,247),fill=fg,outline=bg,width=5)
    d.polygon([(126,19),(28,175),(226,175)],fill=bg)
    d.polygon([(126,39),(48,164),(206,164)],fill=fg)
    d.polygon([(122,60),(152,60),(121,102),(158,96),(108,151),(124,113),(96,117)],fill=bg)
    d.text((128,209),'HIGH VOLTAGE',font=ImageFont.truetype('arialbd.ttf',29),fill=bg,anchor='mm')
    return base.resize((TILE,TILE),Image.Resampling.LANCZOS)

def make():
    atlas=Image.new('RGB',(4*TILE,4*TILE))
    for i in range(16):
        t=paint(i)
        if i==12: t=label(t)
        if i==13: t=caution(t)
        atlas.paste(t,(TILE*(i%4),TILE*(i//4)))
    # Match the old console's coarser colour steps before DCT compression.
    rgb=np.round(np.array(atlas)/255*31)*255/31
    stream=BytesIO()
    Image.fromarray(roll(rgb)).save(stream,'JPEG',quality=JPEG_QUALITY,subsampling=0)
    stream.seek(0)
    with Image.open(stream) as compressed:
        compressed.convert('RGB').save(OUT/'T_TerminalCase.png')

if __name__=='__main__':
    make()
