"""Confirm identical shape, normal vectors, topology, tangents and transforms.
List only the meshes which have a different UV bank assignment.
"""
import sys
import os
from pathlib import Path
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'Tools'))
from LookReuseCheck import KIT, read_mesh
previous=Path(os.environ['THALOS_ART_BASE']).resolve()/'AssetKits'/'Weathered'
changed=[]
for f in sorted(KIT.glob('*.fbx')):
    a = read_mesh(previous/f.name)
    b = read_mesh(f)
    for k in (0,1,3,4):
        assert a[k]==b[k],(f.name,k)
    def sans_uv(x):
        return [e for e in x[2] if e.id!=b'LayerElementUV']
    assert sans_uv(a)==sans_uv(b), f.name
    if a[2]!=b[2]:
        changed.append(f.stem)
assert {'Wall600','Manifold600'}<=set(changed),changed
(root/'ChangedUV.txt').write_text('\n'.join(changed)+'\n')
print('SHAPE PASS',len(list(KIT.glob('*.fbx'))),'meshes, UV-only changes',changed)
