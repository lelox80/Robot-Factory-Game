"""Print the two original prop faces. Run with Pillow and the Windows typefaces installed."""
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
from io import BytesIO
import random,math
root=Path(__file__).resolve().parent
r=random.Random(3107)


def font(name,size):
    return ImageFont.truetype(name+'.ttf',size)


def bake(im,key):
    # The paper has absorbent edges and two old creases. Keep the ink dark.
    px=im.load()
    w,h=im.size
    for y in range(h):
        for x in range(w):
            dust=r.gauss(0,4.2)
            dust-=26*math.exp(-min(x,w-x,y,h-y)/12.)
            if key=='Notice':
                dust+=4*math.sin(y*.08+x*.01)+1.4*math.sin(x*.025)
                v=(y-x*.018+8)%252
                dust+=23*math.exp(-v/4)-28*math.exp((v-252)/6)
            px[x,y]=tuple(max(0,min(255,round(a+dust))) for a in px[x,y])
    out=BytesIO()
    im.save(out,'JPEG',quality=84,subsampling=0)
    Image.open(out).save(root/('T_'+key+'.png'))


im=Image.new('RGB',(640,768),(213,203,170))
p=ImageDraw.Draw(im)
p.rectangle((25,25,614,743),outline='#84775f',width=2)
p.text((56,42),'THALOS   /   NIGHT SHIFT',font=font('courbd',23),fill='#554f43')
p.text((436,45),'GATE 03',font=font('courbd',21),fill='#894631')
for y in range(90,739,49):
    p.line((25,y,615,y),fill='#aaa88d',width=1)
p.line((62,92,62,742),fill='#b88368',width=2)
for i,s in enumerate(['Eli,','I waited by the clock.',"I swear I tried to go back.",'The soldiers locked the door.','', 'I told them you were still','down at S4. They wrote your','name down. That was all.','', "They're making me get on", 'the last bus now.', "I'm sorry.",'                                  Jo']):
    face=font('segoepr',32 if i else 37)
    assert p.textlength(s,font=face)<542,s
    p.text((r.randint(73,84),93+49*i+r.randint(-2,3)),s,font=face,fill=(32,46,61))
p.line((218,430,269,428),fill=(34,46,61),width=2)
bake(im,'Notice')
im=Image.new('RGB',(512,256),(65,50,37))
p=ImageDraw.Draw(im)
for y in range(18,248,6):
    for x in range(13,301,7):
        a=x+3*(y//6%2)
        p.ellipse((a,y,a+4,y+4),fill='#141715')
        p.line((a,y+4,a+3,y+4),fill='#a18b64')
p.rectangle((316,17,495,102),fill='#b19560',outline='#161a14',width=4)
p.text((325,29),'88  94  100  106',font=font('courbd',16),fill='#211b14')
for x in range(328,490,4):
    p.line((x,54,x,63+(x%16==0)*10),fill='#352b1e')
p.line((419,23,419,93),fill='#922918',width=4)
p.text((329,78),'F M        M H z',font=font('courbd',14),fill='#38291d')
p.text((321,119),'H A R B O R',font=font('courbd',24),fill='#cfbc85')
p.text((337,218),'VOL       TUNE',font=font('courbd',16),fill='#c7b183')
bake(im,'Dial')
