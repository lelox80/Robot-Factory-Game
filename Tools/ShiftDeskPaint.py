"""Original Shift Desk paint, typographic plates and lamp mask, desktop Python."""
from pathlib import Path
from io import BytesIO
import numpy as np
from PIL import Image, ImageDraw, ImageFont

out = Path(__file__).resolve().parents[1]/'AssetKits/ShiftDesk'
out.mkdir(exist_ok=True)
rng = np.random.default_rng(1084)
paint = Image.new('RGB',(1024,1024))
lamp = Image.new('L',paint.size)
Y,X = np.mgrid[:128,:128]
fall = np.minimum.reduce([X,Y,127-X,127-Y])
labels = ['HOIST   /   S4','LOAD','BRAKE','TRAVEL','RESET','STOP','LS8','LIFT',
          'S4   /   116','LINE  03','HOLD','AUX','POWER','LOCK','RETURN','THALOS',
          *'123456789*0#','EXT. 116','OFF','ON','RUN']
palette = ['565c45','343630','878374','181d1b','a4422e','de9b33','c5b99d','756b55',
           '326055','aa7b34','221e1a','617770','526043','445344','935234','2f3c35',
           'c33320','e6aa42','74edbf','911e12','f6b633','242720','685444','8a815f',
           '424e38','b4a988','dba83d','40493f','254038','66715d','f8c770','777669']


def noise(n):
    a = rng.normal(0,1,(n,n)).astype(np.float32)
    return np.asarray(Image.fromarray(a).resize((128,128),Image.Resampling.BICUBIC))


def text(label, target, limits=(6,32,122,96), ink='#eadbb7'):
    font = ImageFont.truetype('C:/Windows/Fonts/bahnschrift.ttf',94)
    l,t,r,b = font.getbbox(label)
    mask = Image.new('L',(r-l,b-t))
    ImageDraw.Draw(mask).text((-l,-t),label,font=font,fill=255)
    x,y,a,b = limits
    target.paste(ink,limits,mask.resize((a-x,b-y),Image.Resampling.LANCZOS))


for i in range(64):
    digit = 48<=i<=59
    base = '#'+palette[i] if i<32 else ('#b9ad91' if digit else '#242b26')
    cell=Image.new('RGB',(128,128),base)
    pen=ImageDraw.Draw(cell)
    if i==7:
        for n in range(-128,256,40):
            pen.polygon([(n,0),(n+20,0),(n-44,128),(n-64,128)],fill='#242621')
            pen.polygon([(n+20,0),(n+40,0),(n-24,128),(n-44,128)],fill='#e8a431')
    if i in (27,29):
        pen.rectangle((0,0,127,127),fill='#cbbd99')
        for j in range(21):
            a=np.deg2rad(200+j*7)
            for r in range(44 if j%5==0 else 51,59):
                p=(64+r*np.cos(a),85+r*np.sin(a))
                pen.ellipse((*p,p[0]+1.6,p[1]+1.6),fill='#a43120' if j>16 else '#292c28')
        pen.line([(64,84),(82 if i==29 else 39,38)],fill='#a34128',width=3)
        pen.ellipse((58,78,70,90),fill='#393a31')
        text('kN' if i==29 else 'A',cell,(51,95,78,116),'#272d29')
    if i>=32:
        if not digit:pen.rectangle((3,4,124,123),outline='#a99876',width=2)
        text(labels[i-32],cell,(34,25,94,104) if digit else (9,29,119,99),'#252a24' if digit else '#e6d9bb')
    grain,cloud,fine=noise(75),noise(8),noise(128)
    edge=np.exp(-fall/5.)
    wear=np.clip(1.7*edge+.7*cloud+.6*grain+.34*fine-1.6,0,1)
    if i>=32:wear*=.68
    rgb=np.asarray(cell).astype(float)+(8*grain+8*cloud+5*fine-25*edge)[...,None]
    rgb=rgb*(1-wear[...,None])+(np.array([105,63,38])+21*grain[...,None])*wear[...,None]
    pos=(i%8*128,i//8*128)
    paint.paste(Image.fromarray(np.uint8(np.clip(rgb,0,255))),pos)
    amount = 255 if i in (17,18) else 19 if i>=32 or i in (27,29) else 6
    lamp.paste(amount,(*pos,pos[0]+128,pos[1]+128))
buf=BytesIO()
paint.save(buf,'JPEG',quality=84,subsampling=0)
Image.open(buf).save(out/'T_ShiftDesk.png')
lamp.convert('RGB').save(out/'T_ShiftGlass.png')
