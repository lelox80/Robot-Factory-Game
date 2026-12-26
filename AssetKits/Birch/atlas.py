"""Procedural 512 px RGBA trim sheet for the standing birch. Requires Pillow."""
from math import cos, sin, pi
from pathlib import Path
from random import Random
from PIL import Image, ImageDraw, ImageFilter

HERE = Path(__file__).resolve().parent
rng = Random(731)
rand = rng.uniform


def rgb(base, value, alpha=255):
    return tuple(max(0,min(255,round(c*value))) for c in base)+(alpha,)


def shoot(index):
    im = Image.new("RGBA",(128,128))
    draw = ImageDraw.Draw(im)
    palettes = [(139,68,31),(153,78,34),(115,56,31),(142,86,39),
                (106,57,38),(156,86,35),(124,64,34),(164,91,42),
                (99,56,38),(136,81,43),(145,60,26),(123,73,43)]
    density = [.81,.71,.96,.59,.65,.95,.94,.88,.40,.56,.81,.94][index]
    leaves = []

    def twig(start,end,w):
        draw.line([start,end],fill=rgb((61,44,32),rand(.72,1.3)),width=w)

    def branch(a,b,side):
        x,y = a
        px,py = x,y
        steps = rng.randint(4,7)
        for k in range(1,steps+1):
            t = k/steps
            x = a[0]+t*(b[0]-a[0])+rand(-1.6,1.6)
            y = a[1]+t*(b[1]-a[1])-sin(t*pi)*rand(2,7)
            twig((px,py),(x,y),1)
            px,py = x,y
            if k<steps and k%2:
                tip=(x+side*rand(4,10),max(6,y-rand(6,16)))
                twig((x,y),tip,1)
                leaves.append((*tip,side))
            if k>1 or index%2:
                leaves.append((x,y,side))
    # Root of each spray maps to the contact point of its 3D parent twig.
    last=(64,122)
    lean=rand(-15,15)
    for k in range(1,14):
        t=k/13
        ox=64+lean*t+rand(-2.2,2.2)+sin(t*pi)*rand(-4,4)
        oy=122-101*t
        twig(last,(ox,oy),max(1,round(3.1-2.8*t)))
        last=(ox,oy)
        if k<2:
            continue
        if k<13:
            side=1 if (k+index)%2 else -1
            span=(43-18*t)*rand(.72,1.16)
            end=(max(19,min(109,ox+span*side)),max(19,oy-rand(6,28)))
            branch(last,end,side)
            if k in (3,6,9,10):
                branch(last,(ox-side*span*.65,oy-rand(6,19)), -side)
        leaves.append((ox,oy,1 if k%2 else -1))
    # Pointed alternating leaf blades, central crease and dry edges.
    for x,y,side in leaves:
        if rng.random()>density*.82:
            continue
        for j in range(rng.choice((1,2,2))):
            a=rand(-2.6,.6) if j==0 else rand(.62,2.54)
            dx,dy=cos(a)*side,sin(a)
            length=rand(7.5,13.3)
            width=length*rand(.29,.50)
            def p(t,w):
                return round(x+length*t*dx-width*w*dy),round(y+length*t*dy+width*w*dx)
            if any(not (4<=a<=123 and 4<=b<=123) for a,b in (p(0,0),p(.4,1),p(.4,-1),p(1,0))):
                continue
            tone=rand(.66,1.24)*(1.12-.25*y/128)
            color=palettes[index] if rng.random()>.16 else (172,105,46)
            for s,luma in ((1,1.07),(-1,.85)):
                contour=[p(0,0),p(.23,s*.81),p(.43,s),p(.5,.71*s),
                         p(.63,.82*s),p(.69,.49*s),p(1,0)]
                draw.polygon(contour,rgb(color,tone*luma))
            if length>10:
                draw.line([p(.03,0),p(.55,0)],rgb(color,tone*1.35))
            if rng.random()<.14:
                draw.point(p(.42,.55),(0,0,0,0))
    return im


def bark():
    # 128 px around the trunk, 512 px from the damp base to the forked tips.
    im = Image.new('RGBA',(128,512))
    draw=ImageDraw.Draw(im)
    for y in range(512):
        t=y/512
        for x in range(128):
            pale=1+rand(-.07,.07)+sin(x*.45)*.054+sin(x*.15+y*.04)*.05
            roots=max(0,min(1,(t-.68)*3.3+sin(x*.73)*.21+rand(-.09,.09)))
            tone=tuple(a+(b-a)*roots for a,b in zip((148,138,117),(56,48,38)))
            draw.point((x,y),rgb(tone,pale))
    for k in range(795):
        x,y=rng.randrange(128),rng.randrange(512)
        length=rng.randrange(2,18)
        c=rng.choice(((66,54,44),(165,154,134),(103,93,76)))
        draw.line([(x,y),(x+length,y+rng.choice((-1,0,0,1)))],rgb(c,rand(.71,1.05)))
    for k in range(123):
        x,y=rng.randrange(128),rng.randrange(512)
        length=rng.randrange(3,18)
        for j in range(rng.randrange(2,7)):
            start=x+rng.randint(-6,4)
            draw.line([(start,y+j),(start+rng.randint(1,length),y+j)],rgb((57,49,39),rand(.63,1.35)))
    return im.transpose(Image.Transpose.ROTATE_90)


sheet=Image.new('RGBA',(512,512))
sheet.paste(bark(),(0,0))
levels=[]
for i in range(12):
    tile=shoot(i)
    mask=tile.getchannel('A')
    frac=mask.histogram()[255]/16384
    levels.append(round(frac,3))
    assert .10<frac<.43 and all(3<=v<=126 for v in mask.getbbox())
    sheet.paste(tile,(128*(i%4),128*(1+i//4)))
# Pad fully transparent texels with adjacent autumn colours for the coarse mips.
alpha=sheet.getchannel('A')
rgb_image=sheet.convert('RGB')
for _ in range(3):
    rgb_image=Image.composite(rgb_image,rgb_image.filter(ImageFilter.MaxFilter(3)),
                              rgb_image.getchannel('R').point(lambda r: 255 if r>0 else 0))
rgb_image=Image.composite(rgb_image,Image.new('RGB',sheet.size,(96,55,33)),
                          rgb_image.getchannel('R').point(lambda r: 255 if r>0 else 0))
rgb_image.putalpha(alpha)
rgb_image.save(HERE/'T_Birch.png')
print('BIRCH ATLAS READY',levels)
