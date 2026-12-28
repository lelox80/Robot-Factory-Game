"""Rebuild original 4 m industrial surfaces. Python 3 + NumPy + Pillow.

The colour pass is baked with the Gate 03 4:4:4 Q84 treatment. Preserve
uncompressed tangent normals and roughness/metal masks for UE ingestion.
"""
from io import BytesIO
from pathlib import Path
import numpy as np
from PIL import Image

OUT = Path(__file__).resolve().parents[1] / 'AssetKits/Dispatch'
N = 512
Y, X = np.mgrid[0:N, 0:N] + .5


def smooth(a):
    a = np.clip(a, 0., 1.)
    return a*a*(3.-2.*a)


def noise(w, h=None):
    h = h or w
    table = rng.standard_normal((h, w))
    x, y = X*w/N, Y*h/N
    i, j = x.astype(int), y.astype(int)
    u, v = smooth(x-i), smooth(y-j)
    left = table[j, i]*(1-v)+table[(j+1) % h, i]*v
    right = table[j, (i+1) % w]*(1-v)+table[(j+1) % h, (i+1) % w]*v
    return left*(1-u)+right*u


def mix(a, b, weight):
    w = np.clip(weight, 0., 1.)[..., None]
    return a*(1-w)+np.asarray(b)*w


def fold(x, size):
    return np.abs((x+size*.5) % size-size*.5)


def output(name, colour, relief, rough, metal):
    def image(field):
        return Image.fromarray(np.uint8(np.clip(field, 0., 255.)))
    stream = BytesIO()
    image(colour).save(stream, 'JPEG', quality=84, subsampling=0)
    with Image.open(stream) as baked:
        baked.save(OUT / f'T_{name}.png')
    d = [(np.roll(relief, 1, i)-np.roll(relief, -1, i))*.48 for i in (1, 0)]
    normal = np.stack([*d, np.ones_like(X)], axis=2)
    normal /= np.linalg.norm(normal, axis=2, keepdims=True)
    image(normal*127+128).save(OUT / f'T_{name}_N.png')
    image(np.stack([rough, metal, np.zeros_like(X)], axis=2)*255).save(OUT / f'T_{name}_RM.png')


def paint(kind):
    grain, pits, scale, clouds = noise(N), noise(155), noise(34), noise(6)
    mottling = .35*grain+.3*pits+.25*scale+.32*clouds+.17*noise(13)
    streak = noise(112, 6)+.45*noise(235, 4)
    fuzz = noise(81)+.6*grain
    if kind == 'Floor':
        # Saw-cut panels, oil patches, tyre scuffs and fractured edges.
        joint = np.minimum(fold(X, 256), fold(Y, 256))
        chips = smooth((3+1.6*fuzz-joint)*.6)
        cut = smooth(2-joint)
        fissure = fold(X+Y+noise(17)*3+fuzz, N)
        crack = smooth(2-fissure)*smooth(scale+clouds+.4)
        tire = fold(X-Y+32*noise(2), 256)
        wear = smooth((14-tire)/8)*smooth(.28+.38*noise(12)+.3*grain)
        oil = smooth(1.6*noise(5)+.6*noise(18)+.2*fuzz-1.18)
        grit = smooth((grain-1.5)*2)
        colour = np.array([114, 110, 97])+(29*mottling+14*grit-27*wear-18*chips)[..., None]
        colour = mix(colour, [44, 37, 28], .51*oil)
        colour = mix(colour, [31, 28, 24], .88*cut+.49*crack)
        relief = .08*mottling+.09*grit-.5*chips-1.4*cut-.38*crack
        output(kind, colour, relief, .81+.06*pits-.39*oil-.09*wear, .02+.01*grain)
        return
    wall = kind == 'Wall'
    # A datum painted through the room, worn down to primer at panel joints.
    pitch = 128 if wall else 256
    dx, dy = fold(X, pitch), fold(Y, 256)
    seam = np.minimum(dx, dy)
    rivet = np.hypot(dx-8, dy-8)
    rim = smooth(4.4-rivet)
    stud = smooth(3.2-rivet)
    drip = smooth(1.2*streak+.4*scale)*np.exp(-(Y % 256)/84)
    raised = smooth(2.8-seam)
    joint = smooth(1.55-seam)
    edge = np.exp(-seam/10)+.67*np.exp(-rivet/9)
    rust = smooth(1.9*edge+.7*scale+.28*noise(23)+.28*fuzz+.54*clouds+.7*drip-1.52)
    if wall:
        band = (Y>337+1.6*fuzz).astype(float)
        base = mix(np.array([161, 152, 131]), [75, 82, 68], band)
        base = mix(base, [165, 117, 59], (Y>324+fuzz)*(Y<330+fuzz))
        dark = 30*drip+17*edge+17*smooth((Y-426)/86)
        metal, rough, tread = .085, .75, 0
    else:
        # Pressed diamond treads in alternating quarters.
        p, q = X+Y, X-Y
        bars = np.minimum(np.maximum(fold(p, 32)-7, fold(q, 32)-1.9),
                          np.maximum(fold(q+16, 32)-7, fold(p+16, 32)-1.9))
        tread = smooth(.5-bars)*smooth((seam-10)/3)
        base = np.array([84, 85, 78])
        metal, rough = .53, .58
        dark = 13*edge+10*drip-22*tread
    colour = base+(24*mottling-dark+3*streak)[..., None]
    colour = mix(colour, np.array([105, 57, 32])+(16*fuzz)[..., None], .9*rust)
    colour = mix(colour, [35, 29, 25], .84*joint+.65*rim)
    colour = mix(colour, [144, 132, 108], stud*(.82-.24*rust))
    relief = .07*mottling-.21*rust+.55*tread+.6*raised-1.4*joint+.62*rim+.81*stud
    output(kind, colour, relief, rough+.08*mottling+.18*rust-.12*stud,
           metal*(1-rust)+.3*stud+.12*tread)


if __name__ == '__main__':
    OUT.mkdir(exist_ok=True)
    for i, surface in enumerate(('Wall', 'Floor', 'Steel')):
        rng = np.random.default_rng(90741+i)
        paint(surface)
        print('Baked', surface)
