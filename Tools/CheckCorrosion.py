"""Check native atlas data, rotation bias and rust island area against the previous study."""
import os
from pathlib import Path
from statistics import median
import numpy as np
from PIL import Image

root = Path(__file__).resolve().parents[1]
folder = Path("AssetKits/Weathered")
def load(at, suffix):
    with Image.open(at/folder/("T_Chalk"+suffix+".png")) as tex:
        assert tex.size == (2048,1024)
        return np.asarray(tex).reshape(8,128,16,128,3).transpose(0,2,1,3,4)
def largest(mask):
    # Edge-connected area measured on a wrapping texture, in native texels.
    remaining=set(map(tuple,np.argwhere(mask)))
    most=0
    while remaining:
        stack=[remaining.pop()]
        area=0
        while stack:
            y,x=stack.pop()
            area+=1
            for next_xy in (((y+1)%128,x),((y-1)%128,x),(y,(x+1)%128),(y,(x-1)%128)):
                if next_xy in remaining:
                    remaining.remove(next_xy)
                    stack.append(next_xy)
        most=max(area,most)
    return most
def measure(tex):
    r,g,b=tex.astype(float).transpose(2,0,1)
    # A relative threshold discards the warm hue of undamaged ivory paint.
    chroma = (r-g)/np.maximum(r,1)
    rust = (chroma>.335)&(r-g>27)
    diff=[np.abs(chroma-np.roll(chroma,1,a)).mean() for a in (0,1)]
    return largest(rust), round(100*rust.mean(),2), round(max(diff)/min(diff),3)

oldroot=Path(os.environ['THALOS_ART_BASE']).resolve()
affected={0,1,2,3,4,9,48,62,63}
for suffix in ('_N','_RMC',''):
    old=load(oldroot,suffix)
    new=load(root,suffix)
    for i in set(range(64))-affected:
        row,col=divmod(i,8)
        assert np.array_equal(old[row,col],new[row,col]),(i,suffix)
    assert np.array_equal(old[:4,8:],new[:4,8:]),'Runoff changed'
    if suffix=='_RMC':
        assert np.array_equal(old[...,2],new[...,2]),'Cable mask changed'
    for col in range(8,16):
        unchanged=[np.array_equal(old[row,col],new[row,col]) for row in range(4,8)]
        assert sum(unchanged)==1,(col,unchanged)
    for row in range(4,8):
        for col in range(8,16):
            assert (new[row,col]==old[row,col]).all(axis=-1).mean()>.87,(row,col)
examples=[(0,0),(0,1),(7,7)]+[(r,c) for r in range(4,8) for c in (8,9)]
before=[measure(old[r,c]) for r,c in examples]
after=[measure(new[r,c]) for r,c in examples]
for pos,a,b in zip(examples,before,after):
    print(pos,a,'=>',b)
    assert b[0]>=a[0] and b[0]<1200,(pos,'island')
    assert b[2]<1.13,(pos,'bias')
print("Largest oxide area in texels, median of",len(examples),"samples:",median(v[0] for v in before),"=>",median(v[0] for v in after))
print("Median rust percentage:",median(v[1] for v in before),"=>",median(v[1] for v in after))
print("Maximum directional gradient ratio:",max(v[2] for v in after))
print("Original fine grain unchanged:",round((new[4:,8:]==old[4:,8:]).all(axis=-1).mean()*100,2),"% of 32 paint samples")
print("CORROSION PASS")
