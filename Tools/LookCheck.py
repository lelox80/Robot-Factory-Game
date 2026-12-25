"""Blender background validation for Weathered.blend in Gate 03.
Run after exporting and before the combined Unreal import.
"""
from pathlib import Path
from collections import Counter
import bpy

expected = globals().get('SOURCE_BLEND', Path(__file__).resolve().parents[1] / 'AssetKits' / 'Weathered' / 'Weathered.blend')
assert Path(bpy.data.filepath).resolve() == expected
assert bpy.data.images['T_Chalk.png'].packed_file
assert list(bpy.data.images['T_Chalk.png'].size) == [2048,1024]

trim_counts = Counter()
banks = set()
rotations = set()
for mesh in bpy.data.meshes:
    assert len(mesh.uv_layers)==1,mesh.name
    assert (expected.parent / (mesh.name+'.fbx')).is_file()
    uv = mesh.uv_layers.active.data
    for polygon in mesh.polygons:
        assert polygon.area > .0001,(mesh.name,polygon.index)
        loops = polygon.loop_indices
        coords = [uv[k].uv[:] for k in loops]
        assert all(0<u<2 and 0<v<1 for u,v in coords),(mesh.name,polygon.index)
        if all(u>1 and v>.5 for u,v in coords):
            # A change in the vertical UV must follow the actual height of
            # this edge. Check every corner, including clipped pipe facets.
            zs = [mesh.vertices[mesh.loops[k].vertex_index].co.z for k in loops]
            ys = [v for u,v in coords]
            assert min(zs)<max(zs)
            assert all(abs((z-min(zs))*(max(ys)-min(ys))-(v-min(ys))*(max(zs)-min(zs))) < .001
                       for z,v in zip(zs,ys)),(mesh.name,polygon.index)
            assert ys[zs.index(max(zs))] > ys[zs.index(min(zs))]
            trim_counts[mesh.name]+=1
        if all(u>1 and v<.5 for u,v in coords):
            col,row = int((coords[0][0]-1)*8),int(coords[0][1]*8)
            banks.add((col,row))
            dx,dy=(coords[0][i]-coords[1][i] for i in (0,1))
            if col in (5,6):
                assert abs(dy)<.00001 and dx<0,(mesh.name,polygon.index)
            else:
                rotations.add(('x' if abs(dx)>abs(dy) else 'y',dx+dy>0))
for name in ['Crown','Tower','Stack','Bay','Gantry200','ServiceFacade','Cyclones','Column600']:
    assert trim_counts[name]>0,name
assert len(rotations)==4
assert len(banks)==32
print('LOOK UV PASS',len(bpy.data.meshes),'meshes',sum(trim_counts.values()),'drainage faces',len(banks),'paint variants')
