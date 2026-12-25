"""Blender background test. All generated files go in a temporary directory."""
import hashlib
from pathlib import Path
import runpy
import sys
import tempfile

import bpy
from io_scene_fbx import parse_fbx

TOOLS = Path(__file__).resolve().parent
KIT = TOOLS.parent / 'AssetKits' / 'Weathered'
sys.dont_write_bytecode = True
sys.path.insert(0, str(KIT))
try:
    from kit_surface import MeshBuilder, Surface, export_fbx
finally:
    sys.path.pop(0)


def source_digests():
    return {f.name: hashlib.sha256(f.read_bytes()).digest()
            for f in KIT.iterdir() if f.suffix in {'.blend', '.png', '.fbx'}}


def read_mesh(path):
    """Compare FBX arrays and transforms instead of generated object IDs and dates."""
    root, version = parse_fbx.parse(str(path))
    objects, = (element for element in root.elems if element.id == b'Objects')
    geom, = (element for element in objects.elems if element.id == b'Geometry')
    model, = (element for element in objects.elems if element.id == b'Model')
    fields = {e.id: e for e in geom.elems}
    assert {b'Vertices', b'PolygonVertexIndex', b'LayerElementNormal',
            b'LayerElementUV', b'LayerElementSmoothing'} <= fields.keys()
    assert {b'UV', b'UVIndex'} <= {e.id for e in fields[b'LayerElementUV'].elems}
    return version, geom.props[1:], geom.elems, model.props[1:], model.elems


def pumping_station(name, seed):
    """Independent asset. No level functions, labels or coordinates are required."""
    m = MeshBuilder(seed=seed)
    m.box(0, 0, 7, 152, 100, 14, Surface.CONCRETE)
    m.box(0, 18, 87, 130, 48, 146, Surface.LIGHT_RIB)
    m.box(0, 18, 164, 139, 55, 8, Surface.IRON)
    for x in (-46, 46):
        m.pipe((x, -28, 14), (x, -28, 145), 12, Surface.STEEL, n=10)
        m.pipe((x, -28, 145), (x, -28, 153), 16, Surface.OXIDE, n=10)
    m.pipe((-46, -28, 149), (46, -28, 149), 9, Surface.OLIVE)
    m.panel([(-21, -8, 24), (21, -8, 24), (21, -8, 129), (-21, -8, 129)],
            Surface.CHALK)
    m.wire([(0, -11, 94), (0, -11, 57), (22, -11, 42)], 1.8, Surface.YELLOW)
    return m.finish(name)


def part_test(out):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    station = pumping_station('Pump station', 92)
    same = pumping_station('Repeated seed', 92)
    other = pumping_station('Different seed', 108)
    def vertices(obj):
        return [v.co[:] for v in obj.data.vertices]
    def uvs(obj):
        return [uv.uv[:] for uv in obj.data.uv_layers.active.data]
    assert vertices(station) == vertices(same) == vertices(other)
    assert uvs(station) == uvs(same) and uvs(station) != uvs(other)
    assert any(u>1 and v>.5 for u,v in uvs(station))
    assert all(0<u<2 and 0<v<1 for u,v in uvs(station))
    assert all(p.area>.0001 for p in station.data.polygons)
    same.select_set(True)
    bpy.context.view_layer.objects.active = same
    export_fbx(station, out / 'PumpStation.fbx')
    read_mesh(out / 'PumpStation.fbx')
    assert bpy.context.view_layer.objects.active == same
    assert bpy.context.selected_objects == [same]
    print('LOOK PUMP PASS', len(station.data.polygons), 'faces, repeatable seeds and independent variation')


def verify():
    before = source_digests()
    with tempfile.TemporaryDirectory(prefix='LookReuse-', dir=TOOLS) as temp:
        out = Path(temp)
        part_test(out / 'Independent')
        workflow = runpy.run_path(str(TOOLS/'LookModels.py'))
        workflow['build'](out)
        names = {path.name for path in KIT.glob('*.fbx')}
        assert len(names)==26 and names=={path.name for path in out.glob('*.fbx')}
        for name in sorted(names):
            old, new = read_mesh(KIT/name), read_mesh(out/name)
            for label, previous, current in zip(('version', 'geometry ID', 'geometry and UVs',
                                                  'model ID', 'transform'), old, new):
                assert previous == current, (name, label)
        print('LOOK EQUIVALENCE PASS', len(names), 'FBX geometries, normals, transforms and UVs')
        runpy.run_path(str(TOOLS/'LookCheck.py'), init_globals={'SOURCE_BLEND':out/'Weathered.blend'})
        bpy.ops.wm.read_factory_settings(use_empty=True)
    assert before == source_digests()
    print('LOOK REUSE PASS', len(before), 'source assets unchanged')


if __name__ == '__main__':
    verify()
