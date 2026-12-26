"""Generate original, UV-compatible surface data for the Gate 03 industrial kits.

Run with a local Python 3 interpreter with NumPy and Pillow. Existing artwork,
packed blend files and the project's original atlas are never read or overwritten.
Unit square = 175 cm on the standard kit, 252 cm on the factory siding.
The second map carries perceptual roughness, metallic and cable readability.
"""
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont

out = Path(__file__).resolve().parents[1] / "AssetKits" / "Weathered"
out.mkdir(exist_ok=True)
import sys
sys.path.insert(0,str(out))
from kit_oxide import weather
sys.path.pop(0)
n = 128
y, x = np.mgrid[:n, :n]
edge = np.minimum.reduce([x, y, n - x - 1, n - y - 1])
clip = lambda a: np.clip(a, 0., 1.)
rgb = lambda h: np.array(list(bytes.fromhex(h)), dtype=float)
def noise(w, h=None):
    """Periodic value noise with independent horizontal and vertical pitch."""
    h = h or w
    field = rng.normal(size=(h,w))
    a,b = x*w/n, y*h/n
    i,j = np.floor(a).astype(int), np.floor(b).astype(int)
    s,t = a-i, b-j
    v = (1-s) * field[j,i] + s * field[j,(i+1)%w]
    z = (1-s) * field[(j+1)%h,i] + s * field[(j+1)%h,(i+1)%w]
    return v*(1-t) + z*t

def mix(base, other, weight):
    f = clip(weight)[...,None]
    return base*(1-f) + other*f

def image(a):
    return Image.fromarray(np.uint8(np.clip(a,0,255)))

def lettering(id, lines, background):
    """Manifest entries give physical bounds in a 128-unit development grid."""
    a = Image.new("L", (n,n))
    d = ImageDraw.Draw(a)
    if id not in (53,54,60):
        d.rectangle((5,5,122,122), outline=190, width=2)
    for label, top, bottom, w in lines:
        if label == "HIGH VOLTAGE":
            d.polygon([(64,12),(15,88),(113,88)],fill=255)
            d.polygon([(64,21),(24,83),(104,83)],fill=0)
            d.polygon([(67,30),(48,57),(62,55),(55,78),(82,46),(66,48),(78,30)],fill=255)
            label = "24 V"
        f = ImageFont.truetype("C:/Windows/Fonts/bahnschrift.ttf",108)
        left, up, right, low = f.getbbox(label)
        part = Image.new("L",(right-left,low-up))
        ImageDraw.Draw(part).text((-left,-up),label,font=f,fill=255)
        part = part.resize((w,bottom-top),Image.Resampling.LANCZOS)
        a.paste(part,((n-w)//2,top))
    if id in (53,54,60):
        if id==60:
            for bx,by in [(12,35),(65,35),(12,81),(86,81)]:
                d.rectangle((bx,by,bx+33,by+21),outline=210,width=2)
            d.line([(20,72),(54,72),(54,65),(108,65)],fill=255,width=6)
            d.polygon([(100,56),(116,65),(100,74)],fill=255)
        else:
            for j in range(34,116,7):
                d.line([(11,j),(int(rng.integers(73,116)),j)],fill=150,width=2)
            d.rectangle((73,77,111,102),outline=240,width=3)
    ink = "241f16" if id in (27,28,34,39) else "8b3222" if id in (53,54,60) else "e5d6b3"
    return mix(background,rgb(ink),np.asarray(a)/255.)

signs = {
    24: [("THALOS",23,46,105),("O N E",73,97,96)],
    25: [("03",28,99,91)], 26:[("GATE 03",31,96,99)],
    27: [("HIGH VOLTAGE",93,111,56)], 28:[("K 03",20,53,31),("GATE POWER",69,103,91)],
    29: [("STAFF ONLY",32,94,98)],
    31: [("QUALITY",20,53,94),("LINE 03",69,103,87)],
    32: [("CALL",28,97,84)],
    34: [("TH-071",27,98,93)],
    37:[("SMOKING",32,54,98),("AREA",71,93,61)],
    39:[("SHIFT",20,49,102),("22 - 06",72,98,103)],
    49: [("03",18,73,81),("ASSEMBLY",88,106,104)], 50:[("STOP",32,95,96)],
    51: [("BREAKS",24,47,105),("22 - 06",76,96,91)], 52:[("MILL",21,50,73),("COFFEE",73,96,104)],
    53: [("SHIFT 03",9,21,84)], 54:[("THALOS ONE",9,21,105)],
    55: [("SPRING",25,46,102),("WATER",74,99,99)], 56:[("ON",16,52,67),("HOLD",68,104,97)],
    57: [("THALOS",15,39,104),("04",57,108,76)], 60:[("EVACUATION",9,21,105)],
    61: [("NO",19,53,48),("ENTRY",68,103,96)]
}
palette = (
    "bdb19a 87837b 485042 343333 9b4230 d5bd91 181b1c e8aa32 "
    "363537 847f74 202d2f 56534a 3e423e 513c2e 181b1b ffc62b "
    "863427 af4a32 873626 68291f 9a5030 4b4d37 39432c 19252b "
    "263332 283333 263031 d49125 c7b993 3a463a 354239 353c39 "
    "383b36 d89c2c d6cfb7 2c3736 b0a88e 3c493d ffc62b c5b490 "
    "243032 6f695c 693e34 a58a5d 586056 844135 142328 776451 "
    "43483c 71382b 8b3825 795633 8d4127 c7b695 c7c0ad 203943 "
    "693128 293a3e b5aa92 aca188 ddcaa9 743729 73412e d5c6a9"
).split()
assert len(palette)==64

def tile(i,variant=0,finish=None):
    global rng
    rng = np.random.default_rng(53521+i+113*variant)
    p = np.broadcast_to(rgb(palette[i]),(n,n,3)).copy()
    coarse = noise(9,7)
    grain = noise(53,42)
    fine = noise(128)
    runoff = noise(60,4)
    grit = .077*coarse+.092*grain+.046*fine
    level = .57 + .055*coarse + .044*grain
    metallic = np.full((n,n),.06)
    raised = .05*grain + .03*fine
    cue = np.zeros((n,n))
    if i in (0,1,2,3,4,5,7,9,11,12,33,36,44,48,58,59,62,63):
        # Every painted substrate uses the same rotation-safe corrosion.
        # Only the existing continuous trim strips carry gravity and drainage.
        density = {0:.00,1:-.045,2:-.18,3:-.19,4:-.15,5:-.47,7:-.32,9:-.13,
                   11:-.23,12:-.61,33:-.13,36:-.36,44:-.19,48:-.21,
                   58:-.27,59:-.32,62:.10,63:.095}[i]
        p, exposure, relief = weather(p, 13799+i+113*variant, density,
                                     dark=i in (2,3,7,11,12,44,48), red=i in (4,62),
                                     variant=variant if i in (0,1,2,3,4,9,48,62,63) else None,
                                     ivory=i==63)
        raised += relief
        if i in (1,3,11):
            metallic[:] = (.42 if i==1 else .27)*(1.-.91*exposure)
            level *= .8
        level += (.84-level)*exposure
        # The native grain should follow the same scale on either axis.
        local = np.random.default_rng(7551+i+113*variant)
        grain = local.normal(size=(n,n))
        grit = .039*coarse + .044*grain + .023*fine

        if i==7:
            p[((x+y)//24)%2==0]*=[.17,.20,.33]
        if i in (9,48):
            rib = x%12
            p[rib<3]*=.46
            p[rib==3]*=1.28
            raised -= (rib<3)*.51
        if i==11:
            line=(y%8<2)|(x%13<1)
            p[line] *= .32
            raised[line] -= .34
        if i==12:
            line = (y%12<6)&(x>7)&(x<121)
            p[line]*=.16
            raised[line]-=.73
    if i in signs:
        p = lettering(i,signs[i],p)
        grit *= .51
        if i not in (53,54,60):
            cut = noise(19,14)*.43+runoff*.27+clip(1-edge/12)*1.5+clip((y-100)/26)*.76
            p[cut>1.41] = rgb("7c4028")
            p[(cut>1.1)&(cut<=1.41)] *= .61
            p[edge<3] *= .34
            for u in (9,118):
                for v in (9,118):
                    bolt=(x-u)**2+(y-v)**2
                    p[bolt<6] *= .2
                    p[bolt<2] = rgb("a19076")
            level = .43+.17*clip(cut)
            grit -= .17*clip(runoff-.48)
    if i in (10,40):
        line=(x%32<3)|(y%64<4)
        p += (noise(4,2)*6)[...,None]
        p[line] *= .28
        p[((x%32==3)|(y%64==4)) & ~line] *= 1.39
        if i==40:
            p[(x>65)&(x<96)&(y<64)] *= .37
        level = np.where(line,.61,.22)
        raised = -line.astype(float)*.7
    if i==8:
        grit += .16*noise(4,4)+.097*fine
        level = .32+.1*coarse+.068*fine
    if i==13: grit += .14*noise(40,4)
    if i==14: p += clip((92-y)*.012)[...,None]*23
    if i in (15,38):
        level *= .61
        grit *= .38
        cue[:] = .96 if i==38 else 0
        p[(fine<-1.7)&(coarse<-.3)] *= .38
    if i in (16,46):
        if i==46:
            p += clip((90-y)*.013)[...,None]*[18,25,26]
            grit = .116*noise(97,5)+.028*fine
            trails = clip(noise(112,6)-.96)
            p += trails[...,None]*[31,36,39]
            raised += .75*trails
        level *= .44 if i==16 else .29
        raised *= .32
        drops = (fine>1.8)
        p[drops] *= 1.68
        level[drops]=.11
        raised[drops]+=.29
    if 17<=i<=21:
        grit=.18*noise(23,19)+.06*noise(55,61)+.09*coarse
        level[:] = .76
    if i==22:
        p = mix(rgb("283121"),rgb("888332"),.51+.37*coarse+.24*grain)
        raised += .31*grain
        level[:] = .75
    if i==23:
        grit *= .24
        level = .115+.012*grain
        raised *= .12
    if i in (30,35):
        # Floor slabs have sediment-darkened oil pools with a glossier centre.
        cracks = noise(6,5)*.7+noise(24,16)*.16+noise(44,40)*.055
        oil = noise(4,4)+noise(9,8)*.52+noise(38,42)*.22
        oil = clip((oil-(.48 if i==30 else .8))*3.8)*clip(edge/11)
        p = mix(rgb('695f52'),rgb('817765'),.42+.32*coarse+.24*grain)
        p = mix(p,rgb('262722'),oil*.83)
        fissure = (np.abs(cracks)<.026)&(coarse>-.25)&(edge>6)
        p[fissure]*=.42
        grit = .068*coarse+.082*grain+.072*fine
        raised += .08*noise(87)-.24*fissure
        level = .72-.51*oil+.06*grain
        metallic[:]=0
    if i==41:
        line=(x%32<2)|(y%32<2)
        p[line]*=.34
        p[(x%32==2)|(y%32==2)]*=1.22
        p *= (1+.1*noise(4,4))[...,None]
        raised -= line*.42
        level *= .84
    if i==42:
        joint = (y%12<2)|((x+(y//12%2)*14)%28<2)
        p[joint]=rgb("343430")
        raised -= joint*.32
        grit += .09*runoff
    if i==43: p[np.abs(x-64)<8]*=1.27
    if i==45: p[(y%5<1)|(x%7<1)]*=.63
    if i==47:
        grit += .09*noise(5,88)
        p[y%23<2]*=.48
    dx = (np.roll(raised,1,axis=1)-np.roll(raised,-1,axis=1))*.34
    dy = (np.roll(raised,1,axis=0)-np.roll(raised,-1,axis=0))*.34
    normal = np.stack([dx,dy,np.ones_like(dx)],axis=-1)
    normal /= np.linalg.norm(normal,axis=-1,keepdims=True)
    pack = np.stack([clip(level), metallic, cue],axis=-1)
    paint = p*(1+grit)[...,None]
    if finish:
        paint = finish(paint, i, variant, trim=False)
    return image(paint),image(pack*255),image((normal+1)*127.5)

def drainage(width,stream):
    """Gravity-oriented wet grime below a flange, with compact runoff fans."""
    row,col=np.mgrid[:n,:width]
    a=np.zeros_like(col,dtype=float)
    for k in range(width//17):
        cx=stream.uniform(0,width)
        h=stream.uniform(16,113)
        wide=stream.uniform(2,7)
        drift=stream.uniform(-1.3,1.3)
        for z in range(stream.integers(2,6)):
            center=cx+stream.normal(0,wide*.85)
            dx=np.abs((col-center+width*.5)%width-width*.5+drift*row/72)
            length=h*stream.uniform(.34,1.08)
            weight=clip(1-row/length)
            radius=stream.uniform(.8,2.4)+weight**3*wide
            a=np.maximum(a,clip(1-dx/radius)*weight**.6*stream.uniform(.56,1.16))
    return clip(a+np.exp(-row/6.4)*.68)

def strip(i,finish=None):
    """Eight panel-widths of continuous trim for cladding, steel and chalk."""
    global rng
    rng=np.random.default_rng(1160+i)
    row,col=np.mgrid[:n,:1024]
    field=lambda w,h:np.concatenate([noise(w,h) for _ in range(8)],axis=1)
    grain=field(48,42)*.07+field(97,100)*.045+field(8,9)*.061
    # Preserve the wet edge pattern while replacing the broad oxide islands.
    wet=drainage(1024,np.random.default_rng(4110+i))
    # A thin upper edge retains more moisture than the exposed cladding.
    base=np.broadcast_to(rgb(palette[i]),(n,1024,3)).copy()
    base=mix(base,rgb('703116' if i in (0,1,9) else '361c13'),wet*.90)
    base,oxidation,pits=weather(base, 29062+i, -.24, wet=wet, dark=i==48)
    base*= (1+grain-.28*wet)[...,None]
    rough=.57+.08*grain+.21*oxidation-.18*wet
    relief=grain*.13+pits
    if i in (9,48):
        rib=col%12
        base[rib<3]*=.46
        base[rib==3]*=1.28
        relief[rib<3]-=.51
    # Return fold and rain-soaked lower seam.
    base[:4]*=.51
    base[4]*=1.34
    base[6:8]*=.69
    relief[3:5]+=.26
    # Smooth bands can reflect horizontally in the placement shader. Keep
    # the edge profile in Y and put the finest patina in roughness instead.
    dx=(np.roll(relief,1,1)-np.roll(relief,-1,1))*.34 if i in (9,48) else np.zeros_like(relief)
    dy=(np.roll(relief,1,0)-np.roll(relief,-1,0))*.34
    normal=np.stack([dx,dy,np.ones_like(dx)],axis=-1)
    normal/=np.linalg.norm(normal,axis=-1,keepdims=True)
    pack=np.stack([rough,np.full_like(dx,.32 if i==1 else .06),np.zeros_like(dx)],axis=-1)
    if finish:
        base = finish(base, i, 0, trim=True)
    return image(base),image(pack*255),image((normal+1)*127.5)

def bake(finish=None):
    sheet = [Image.new("RGB",(16*n,8*n)) for _ in range(3)]
    for i in range(64):
        for atlas,part in zip(sheet,tile(i,finish=finish)):
            atlas.paste(part,((i%8)*n,(i//8)*n))
    for row,i in enumerate((0,1,9,48)):
        for atlas,part in zip(sheet,strip(i,finish)):
            atlas.paste(part,(8*n,row*n))
    for col,i in enumerate((0,1,2,3,4,9,48,62)):
        for row in range(4):
            for atlas,part in zip(sheet,tile(i,row+1,finish)):
                atlas.paste(part,((8+col)*n,(row+4)*n))
    return sheet

def kit():
    sheet = bake()
    for label, atlas in zip(("T_Chalk","T_Chalk_RMC","T_Chalk_N"),sheet):
        atlas.save(out/(label+".png"))
        atlas.crop((1024,0,2048,512)).save(out/(label.replace('T_Chalk','T_EdgeTrim')+'.png'))
if __name__=="__main__":
    kit()
