"""Rebuild the three opaque door finishes with Python -B, Pillow and NumPy."""
from io import BytesIO
from pathlib import Path
import sys

import numpy as np
from PIL import Image

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / 'Weathered'))
from kit_oxide import weather


def bake(name, size, base, seed, bias):
    rng = np.random.default_rng(seed)
    y,x = np.mgrid[:size,:size] / size
    edge = np.minimum.reduce([x,y,1-x,1-y])
    grime = np.exp(-edge*31)
    grain = rng.normal(0,5,(size,size))
    if name == 'Lever':
        # Nickel plating. A thin residue survives in the knurling while the
        # high spots and the middle of the grip have been rubbed bright.
        grain += rng.normal(0,8,(size,1)) + 21*np.sin(np.pi*x)**4
        grain -= 35*grime
        for _ in range(22):
            i,j = rng.integers(0,size,2)
            grain[i,j:j+rng.integers(1,11)] += rng.choice([-46,35])
    else:
        # Irregular chips along the folded steel returns and a dull centre.
        grain += 7*np.sin(10*x+7*y) + 3*np.cos(23*y-4*x)
        grain += 16*grime - 6*np.exp(-((edge-.035)/.016)**2)
    paint = np.asarray(base) + grain[...,None]
    rgb,_,_ = weather(paint,seed,bias,wet=grime*.96,
                      variant=2 if name != 'Lever' else None,dark=name=='Jamb')
    source = Image.fromarray(np.uint8(np.clip(rgb,0,255)))
    with BytesIO() as data:
        source.save(data, format='JPEG', quality=84, subsampling=0)
        data.seek(0)
        Image.open(data).convert('RGB').save(HERE / ('T_'+name+'.png'))


if __name__ == '__main__':
    bake('Jamb',128,(76,89,87),281,-.52)
    bake('Leaf',256,(113,128,123),587,-.58)
    bake('Lever',64,(174,161,136),877,-1.23)
