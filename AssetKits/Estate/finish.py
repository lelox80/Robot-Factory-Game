"""One centimetre-scale trim sheet for the estate. No external images or fonts."""
import struct
import zlib
import numpy as np


def png(path, pixels):
    def chunk(name, data):
        return (struct.pack(">I", len(data)) + name + data +
                struct.pack(">I", zlib.crc32(name + data)))
    h, w, _ = pixels.shape
    rows = b''.join(b'\0' + line.tobytes() for line in pixels[::-1])
    path.write_bytes(b'\x89PNG\r\n\x1a\n' +
                     chunk(b'IHDR', struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)) +
                     chunk(b'IDAT', zlib.compress(rows, 9)) + chunk(b'IEND', b''))


def make(folder):
    rng = np.random.default_rng(124)
    channels = [np.zeros((1024, 1024, 3), dtype=np.uint8) for _ in range(2)]
    j, i = np.indices((256,256))
    x, y = (i-4)/247, (j-4)/247
    u, v = 2*x-1, 2*y-1
    r = np.hypot(u, v)
    a = np.arctan2(v, u)

    def noise(h=256, w=256):
        return rng.standard_normal((h,w))[j*h//256, i*w//256]

    def tile(n, color, tone, rough, metal=0, light=0):
        sl = np.s_[256*(n//4):256*(n//4+1), 256*(n%4):256*(n%4+1)]
        channels[0][sl] = np.clip(np.asarray(color) + tone[:,:,None], 0, 255)
        channels[1][sl] = np.clip(np.stack(np.broadcast_arrays(
            rough, metal, light, x), axis=-1)[...,:3]*255, 0, 255)

    # Accumulated road spray fades up from the sills. Tight bright flecks
    # are wet edges. The large areas of lacquer retain their red pigment.
    for n, base in enumerate(((119,34,32), (120,35,33), (81,56,52))):
        wet = noise() > 2
        variation = noise(10,18)*1.4 + noise(42,120)*1.3 + noise()*2.2
        soil = np.clip((.65-y)*1.15 + noise(22,52)*.11 + noise()*.17, 0, .8)
        if n == 1:
            soil *= .08
        dirt = np.array([98,84,66]) if n != 2 else np.array([121,102,79])
        color = base + soil[:,:,None]*(dirt-base)
        tile(n,color,variation + wet*15 + soil*noise()*14, .26+.32*soil-wet*.08, .11)

    tile(3,(36,38,38),noise()*3+noise(38,11)*1.6,.47)
    tile(4,(31,30,29),noise()*4+noise(64,48)*2.1+((i%22<5)&(j%11<8))*-6,.64)
    tile(5,(174,174,162),noise()*4+noise(17,4)*4,.27,.68)
    tile(6,(77,79,78),noise()*3+noise(8,42)*2,.41,.38)
    tile(7,(11,13,14),noise()*1.7,.76)
    for n in (8,9,10):
        # Directional sky reflection, smoky lower cabin, wiper and heater traces.
        sky = np.clip(.25 + .92*y + noise(7,18)*.025,0,1)
        band = (x - .35*y + .05*n) % .83
        sky += (band < .24)*.17 + (band < .018)*.16
        sky -= np.clip((abs(u)**8 + abs(v)**6)*.3,0,.7)
        streak = noise(13,256)
        drop = (noise() > 1.94)
        rain = drop*29 - np.roll(drop,1,axis=0)*13 + (streak>2.65)*13
        if n == 9:
            rain = rain * np.where((u**2*.95+(y+.2)**2)<1.07, .28, 1)
        lines = (j%19==0)*10 if n == 10 else 0
        tile(n,(11,18,24)+sky[:,:,None]*np.array([35,44,49]),
             rain+noise()*1.8+streak*1.3+lines, .155+drop*.15)
    ribs = (i%10<3)*14 - (i%10==7)*16 + (j%14<3)*12 + noise()*5
    tile(11,(193,91,19),ribs+25*y,.24,.1,.041)
    # Fifteen recessed vents and five lug wells in a pressed alloy face.
    s = np.abs((a*15/np.pi+1)%2-1)
    lug = np.hypot(r-.30, ((a*5/np.pi+1)%2-1)*.19)
    vent = np.maximum(abs(r-.746)*9.2, s*1.5)
    tint = 136 + noise()*4 + np.sin(a*15)*6 + v*12
    tint += (r>.88)*23 - (abs(r-.876)<.015)*36 + (abs(r-.937)<.012)*31
    tint += (vent<1.17)*24 - (vent<1.04)*54 - (vent<.9)*78
    tint -= (lug<.075)*98 - (lug<.045)*61 + (abs(r-.178)<.018)*62
    tile(12,(3,2,-6),tint,.42,.48)
    beam = np.hypot((x-.65)*2.4,(y-.49))
    glass = 25*np.cos(beam*11)+ribs + (abs(v)<.21)*18 - (abs(v)>.83)*31
    glass -= ((x<.32)*17 + (abs(x-.316)<.02)*48)
    tile(13,(164,163,148),glass,.235,.21,.045)
    tail = np.full((256,256,3),(146,19,13))
    tail[y>.685] = (213,95,11)
    tail[(y>.39)&(y<.65)&(x<.43)] = (167,154,125)
    tile(14,tail,(j%20<6)*-35+(j%20<2)*52+noise()*4+10*x,.24,.03,.046)
    # Fictional registration. Custom block glyphs, no region or manufacturer.
    letters = {'T':[7,2,2,2,2], 'H':[5,5,7,5,5], '1':[2,6,2,2,7],
               '0':[7,5,5,5,7], '7':[7,1,2,2,2], '-':[0,0,7,0,0]}
    panel = np.full((256,256,3),(176,171,149))
    panel[(abs(v)>.91)|(abs(u)>.975)] = (31,32,28)
    for k,c in enumerate('TH-071'):
        for row,bits in enumerate(letters[c]):
            for b in range(3):
                if bits & 4 >> b:
                    left, top = 26+35*k+b*8, 212-34*row
                    panel[top-34:top,left:left+8] = (23,23,20)
    tile(15,panel,noise()*4+noise(13,17)*3,.45)
    for name,pixels in zip(('T_Estate','T_Estate_RME'), channels):
        png(folder/(name+'.png'),pixels)
