"""Validate placement variation on the atlas and on the exported Weathered FBXs."""
from pathlib import Path
import math
import struct
import zlib
import numpy as np
root=Path(__file__).resolve().parents[1]
def choices(pos,col,lock=0,instance=0):
    a,b,c=[math.floor(v/25+.5) for v in pos]
    key=np.float32(np.dot(np.array([a,b,c],dtype=np.float32),
                     np.array([.0961,.1963,.0707],dtype=np.float32))+instance)
    bank=(lock-1) if lock else math.floor((float(key)%1)*4)
    h=((a*1597334677)^(b*3812015801)^(c*2798796415)^(col*2246822519+int(instance*65535)))&0xffffffff
    h^=h>>16
    h=(h*2246822519)&0xffffffff
    h^=h>>13
    answer=tuple((((i if lock else i^((h>>(i>>1))&1))+bank)&3) for i in range(4))
    assert sorted(answer)==[0,1,2,3]
    return answer
def prop(b,name,dtype):
    start=b.index(name.encode()+dtype[0].encode())+len(name)+1
    count,comp,length=struct.unpack_from('<III',b,start)
    data=b[start+12:start+12+length]
    arr=np.frombuffer(zlib.decompress(data) if comp else data,dtype[1:])
    assert len(arr)==count
    return arr
def check_uv(file):
    b=file.read_bytes()
    ids=prop(b,'PolygonVertexIndex','i<i4')
    tex=prop(b,'UV','d<f8').reshape(-1,2)
    raw=tex[prop(b,'UVIndex','i<i4')]
    raw[:,1]=1-raw[:,1]
    raw=raw.astype(np.float16).astype(np.float32)
    starts=np.r_[0,np.flatnonzero(ids<0)[:-1]+1]
    col=np.floor(raw[:,0]*8)
    row=np.floor(raw[:,1]*8)
    paint=(raw[:,0]>=1.001)&(row>=4)&(row<8)
    # The vertex selector must resolve to a single atlas cell on every
    # interchangeable face. Original artwork and gravity trims stay fixed.
    bank=np.where(paint,col*8+row,-1)
    assert np.all(np.maximum.reduceat(bank,starts)==np.minimum.reduceat(bank,starts)),file.name
    for target in range(4):
        moved=raw[paint,1]+(4+target-row[paint])*.125
        assert np.all(np.floor(8*moved)==target+4)
    return len(starts)
files=sorted((root/'AssetKits'/'Weathered').glob('*.fbx'))
assert len(files)==26
print('Uniform face offsets verified on',sum(map(check_uv,files)),'polygons')
for col in range(8,16):
    for lock in range(1,5):
        assert len({choices((i*46,-i*71,i*59),col,lock) for i in range(-10,10)})==1
for offset in [-80,185]:
    row=[tuple(choices((offset,i*600,310 if offset<0 else 0),c) for c in ((9,11,12) if offset<0 else (9,11,12,14))) for i in range(-4,5)]
    print('Nine modules, distinct combined row selections',len(set(row)))
    print('Steel bank selection', [''.join(map(str,x[0])) for x in row])
    assert len(set(row))>=8
for axis in range(3):
    for gap in (200,300,600,1000):
        seq=[tuple(choices(tuple((i*gap if k==axis else 0) for k in range(3)),c) for c in (8,9,11,12,14)) for i in range(-24,24)]
        collisions=max(sum(a==b for a,b in zip(seq,seq[d:])) for d in range(1,13))
        print('Axis',axis,'gap',gap,'unique of 48',len(set(seq)),'max aligned repeats within 12 steps',collisions)
        assert collisions<=3
print('PLACEMENT PASS')
