"""Rebuild in Blender 5.3 with -b --factory-startup --python-exit-code 1 -P.
Run DispatchKitTiles.py with desktop Python first. Local units are UE cm.
"""
import json
import math
import sys
from pathlib import Path
import bpy
from mathutils import Vector

root = Path(__file__).resolve().parents[1]
source = root / 'AssetKits/Weathered'
out = root / 'AssetKits/Dispatch'
sys.dont_write_bytecode = True
sys.path.insert(0, str(source))
from kit_surface import BOX_FACES, MeshBuilder, Surface as S, preview_material
sys.path.pop(0)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.scene.unit_settings.system = 'METRIC'
bpy.context.scene.unit_settings.scale_length = .01
bpy.context.preferences.filepaths.save_version = 0
paint = preview_material(source / 'T_YardUmberQ84.png')
paint.name = 'DispatchCast'
glow = bpy.data.materials.new(name='Tube')
glow.use_nodes = True
shader = glow.node_tree.nodes.get('Principled BSDF')
shader.inputs['Emission Color'].default_value = (.77, .97, .87, 1)
shader.inputs['Emission Strength'].default_value = 4
kit = MeshBuilder(1847)
box, pipe, panel = kit.box, kit.pipe, kit.panel
manifest = {}
iron, enamel, steel, ochre, rust = S.IRON, S.OLIVE, S.STEEL, S.HANDRAIL, S.OXIDE


def brace(a, b, width, thickness, normal, surface):
    a, b = Vector(a), Vector(b)
    n = Vector(normal)
    cross = n.cross((b-a).normalized()) * (width/2)
    points = [p + i*cross + j*n*(thickness/2)
              for j in (-1, 1) for i in (-1, 1) for p in (a, b)]
    for face in BOX_FACES:
        panel([points[k] for k in face], surface)


def label(x, y, z, width, height, index):
    # On a +X face, screen-right is local -Y in Unreal.
    kit.face([(x, y+i*width/2, z+j*height/2) for i, j in
              [(-1, -1), (1, -1), (1, 1), (-1, 1)]], index,
             uv=[(1, 0), (0, 0), (0, 1), (1, 1)])


def finish(name, size, wall=False, tile=None, luminous=None):
    obj = kit.finish(name)
    w, d, h = size
    center = (w/2 if wall else 0, 0, h/2)
    mesh = obj.data
    for i, length in enumerate(size):
        bounds = [p[i] for p in obj.bound_box]
        assert abs(min(bounds)-center[i]+length/2) < .02, (name, i, min(bounds))
        assert abs(max(bounds)-center[i]-length/2) < .02, (name, i, max(bounds))
    assert min(f.area for f in mesh.polygons) > .0001, name
    assert not mesh.validate(), name
    if tile:
        mat = bpy.data.materials.new(name='Dispatch'+tile)
        mat.use_nodes = True
        tex = mat.node_tree.nodes.new('ShaderNodeTexImage')
        tex.image = bpy.data.images.load(str(out / f'T_{tile}.png'))
        tex.image.pack()
        tex.interpolation = 'Closest'
        mat.node_tree.links.new(tex.outputs['Color'], mat.node_tree.nodes.get('Principled BSDF').inputs['Base Color'])
        mesh.materials.append(mat)
    else:
        mesh.materials.append(paint)
    if luminous is not None:
        mesh.materials.append(glow)
        for polygon in mesh.polygons:
            if polygon.index >= luminous:
                polygon.material_index = 1
    obj['size_cm'] = size
    obj['pivot'] = 'Back bottom, face +X' if wall else 'Bottom centre'
    bpy.ops.mesh.primitive_cube_add(size=1, location=center)
    collision = bpy.context.object
    collision.name = collision.data.name = 'UBX_'+name+'_00'
    collision.dimensions = size
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    # Export material slots only. Blender writes absolute host paths for
    # connected images even when the FBX path mode is set to STRIP.
    links = [(node, node.image) for mat in mesh.materials for node in mat.node_tree.nodes
             if node.type == 'TEX_IMAGE']
    for node, _ in links:
        node.image = None
    res = bpy.ops.export_scene.fbx(filepath=str(out / (name+'.fbx')),
        use_selection=True, object_types={'MESH'}, axis_forward='-Y', axis_up='Z',
        apply_unit_scale=True, mesh_smooth_type='FACE', bake_anim=False, path_mode='STRIP')
    assert 'FINISHED' in res
    for node, image in links:
        node.image = image
    bpy.data.objects.remove(collision, do_unlink=True)
    mesh.calc_loop_triangles()
    manifest[name] = dict(size=size, center=center, tile=tile, triangles=len(mesh.loop_triangles))
    print('Dispatch', name, manifest[name])
    return obj


# Laced stanchion with four angles, collars at the panel points and shoe bolts.
for z in (4, 596):
    box(0, 0, z, 100, 100, 8, iron)
for x in (-36, 36):
    for y in (-36, 36):
        box(x, y, 300, 12, 12, 584, enamel)
        pipe((x*1.22, y*1.22, 8), (x*1.22, y*1.22, 13), 4, steel, 6)
for j in range(5):
    z = 14+j*143
    for sign in (-1, 1):
        box(0, sign*42, z, 86, 5, 12, iron)
        box(sign*42, 0, z, 5, 78, 12, steel)
        if j != 4:
            a = 34 * (-1)**j
            brace((-a, sign*38, z), (a, sign*38, z+143), 9, 6, (0, 1, 0), steel)
            brace((sign*38, a, z), (sign*38, -a, z+143), 9, 6, (1, 0, 0), rust)
        for x in (-34, 34):
            pipe((x, sign*44, z), (x, sign*46, z), 3.2, steel, 6)
for side in (-1, 1):
    box(side*43, 0, 65, 4, 74, 72, iron)
    box(side*45.5, 0, 65, 1, 65, 55, S.HAZARD)
finish('Pier600', (100, 100, 600)).location = (-250, 0, 0)

# Paired Warren trusses with cross ties. End plates meet exactly on the grid.
for sign in (-1, 1):
    box(sign*596, 0, 80, 8, 60, 160, iron)
    for z in (8, 152):
        box(0, sign*20, z, 1184, 16, 16, enamel)
    for i in range(9):
        x, z = -580+i*145, 12 if i%2 == 0 else 148
        if i != 8:
            brace((x, sign*20, z), (x+145, sign*20, 160-z), 11, 10, (0, 1, 0), steel)
        box(x, sign*28, 19 if i%2 == 0 else 141, 24, 3, 32, rust)
        pipe((x, sign*29, z), (x, sign*30, z), 3.3, iron, 6)
        if sign == 1:
            box(x, 0, z, 10, 25, 8, iron)
finish('Truss1200', (1200, 60, 160)).location = (300, 0, 600)

# Caged double fluorescent fitting. The tubes share one emissive slot.
box(0, 0, 17, 150, 32, 6, enamel)
box(0, 0, 13, 144, 28, 2, S.IVORY)
for sign in (-1, 1):
    box(sign*52, 0, 22, 8, 18, 4, iron)
    box(sign*72, 0, 7.5, 6, 30, 13, iron)
    box(0, sign*14, 2, 144, 2, 2, steel)
for x in range(-60, 61, 20):
    box(x, 0, .75, 1.5, 30, 1.5, iron)
    for y in (-14, 14):
        box(x, y, 7, 1.6, 1.6, 12, iron)
first_lit = len(kit._faces)
for y in (-6, 6):
    pipe((-69, y, 8), (69, y, 8), 3.2, S.IVORY, 8)
finish('StripLight', (150, 32, 24), luminous=first_lit).location = (150, 0, 575)

# Fork channels, pressed sheet sides and lever latches.
for x in (-64, 0, 64):
    box(x, 0, 6, 16, 96, 12, iron)
box(0, 0, 15, 160, 100, 6, steel)
box(0, 0, 62, 151, 92, 88, rust)
box(0, 0, 111, 160, 100, 10, enamel)
for sign in (-1, 1):
    for x in range(-64, 65, 16):
        box(x, sign*46.5, 62, 7, 4, 78, enamel)
    for y in (-43, 43):
        box(sign*76, y, 62, 8, 11, 88, iron)
    for x in (-48, 48):
        box(x, sign*48, 99, 12, 3.5, 20, steel)
        box(x, sign*49, 97, 5, 2, 13, iron)
    box(sign*76, 0, 64, 3, 62, 46, iron)
label(77.8, 0, 64, 55, 33, 24)
finish('Cargo', (160, 100, 116)).location = (0, -180, 0)

# Maintenance trolley with four casters, end handle, two shelves and a tool tray.
for x in (-61, 61):
    for y in (-30, 30):
        pipe((x, y-4, 10), (x, y+4, 10), 10, iron, 16)
        pipe((x, y-5, 10), (x, y+5, 10), 5, steel, 8)
        box(x, y, 20, 10, 10, 7, enamel)
for z in (27, 88):
    box(-6, 0, z, 148, 82, 7, enamel)
    for y in (-39, 39):
        box(-6, y, z+7, 148, 4, 8, rust)
for x in (-75, 63):
    for y in (-36, 36):
        box(x, y, 59, 5, 5, 60, steel)
for y in (-33, 33):
    kit.wire([(63, y, 86), (77, y, 100), (77, y, 142)], 3, ochre)
pipe((77, -33, 142), (77, 33, 142), 3, iron, 8)
for x in (-51, -5, 41):
    box(x, 0, 46, 39, 58, 31, iron)
    box(x, 0, 62, 41, 60, 5, steel)
box(-39, 6, 103.5, 58, 41, 24, S.RED)
box(-39, 6, 117, 60, 43, 4, iron)
kit.wire([(-52, 6, 119), (-52, 6, 127), (-26, 6, 127), (-26, 6, 119)], 2, steel)
finish('Trolley', (160, 82, 145)).location = (230, -185, 0)

# Wall equipment has its own rear contact plane at local X = 0.
box(11, 0, 74, 22, 78, 112, iron)
box(12, 0, 131, 24, 80, 2, steel)
box(22.8, 0, 74, 3, 73, 105, enamel)
for z in (35, 108):
    pipe((24, -34, z-8), (24, -34, z+8), 3, steel)
for y in (-23, 0, 23):
    pipe((10, y, 0), (10, y, 18), 4, iron)
    pipe((10, y, 12), (10, y, 18), 6, steel)
for z in (34, 39, 44, 49):
    box(25, -5, z, 2, 38, 2, iron)
box(26.75, 29, 68, 6.5, 4, 23, steel)
label(24.55, -4, 87, 40, 42, 27)
finish('Breaker', (30, 80, 132), True).location = (430, -195, 0)

box(10, 0, 80, 20, 175, 160, enamel)
pipe((20, 0, 80), (27, 0, 80), 73, steel, 20)
pipe((27, 0, 80), (28, 0, 80), 67, iron, 20)
for i in range(8):
    a = math.tau*i/8
    c, s = math.cos(a), math.sin(a)
    brace((30, 9*c, 80+9*s), (30, 59*c-11*s, 80+59*s+11*c),
          18, 3, (1, 0, 0), enamel if i%2 else rust)
pipe((28, 0, 80), (35, 0, 80), 15, steel, 12)
for y in (-72, 72):
    for z in (12, 148):
        pipe((20, y, z), (24, y, z), 4, iron, 6)
for z in range(-60, 61, 12):
    half = math.sqrt(68**2-z**2)
    box(33, 0, 80+z, 2, 2*half, 2, steel)
finish('Extractor', (35, 175, 160), True).location = (440, -365, 0)

for y in (-245, 245):
    box(6, y, 62.5, 12, 8, 125, steel)
for i, (x, z, r, mat) in enumerate([(36, 27.5, 22, enamel), (28, 76, 15, rust), (25, 109, 9, steel)]):
    pipe((x, -300, z), (x, 300, z), r, mat, 12)
    for y in (-245, 245):
        pipe((x, y-5, z), (x, y+5, z), r+4, iron, 12)
        box(12, y, z, 15, 6, 9, iron)
    y = -100+90*i
    pipe((x, y-6, z), (x, y+6, z), r+5, steel, 12)
    pipe((x, y-1, z), (x, y+1, z), r+5.4, rust, 12)
    for j in range(8):
        a = j*math.pi/4
        u, v = x+(r+2)*math.cos(a), z+(r+2)*math.sin(a)
        pipe((u, y-8, v), (u, y+8, v), 1.8, iron, 6)
box(63, 245, 27, 4, 10, 12, ochre)
finish('UtilityRun', (65, 600, 125), True).location = (600, -290, 200)

box(2, 0, 200, 4, 300, 400, S.DARK_RIB)
for y in range(-140, 141, 20):
    box(7, y, 200, 6, 5, 399, enamel)
for z in (6, 200, 394):
    box(10, 0, z, 4, 300, 12, steel)
finish('RibPanel', (12, 300, 400), True).location = (610, -760, 0)

# Two pallet positions per shelf. An occasional empty slot breaks the silhouette.
for x in (-92, 92):
    for y in (-192, 192):
        box(x, y, 750, 14, 14, 1500, enamel)
        box(x, y, 6, 16, 16, 12, iron)
        box(x, y, 58, 15, 15, 90, ochre)
for j in range(8):
    z = 24+184*j
    for sign in (-1, 1):
        box(sign*91, 0, z, 15, 380, 20, rust)
        x = sign*88
        brace((-x, sign*191, z), (x, sign*191, z+182), 9, 8, (0, 1, 0), steel)
    for slot in (-1, 1):
        if (j, slot) in [(1, 1), (4, -1), (7, -1)]:
            continue
        y = 90*slot
        h = (117, 95, 137, 108)[(j+slot)%4]
        box(0, y, z+18, 188, 167, 16, steel)
        for offset in (-42, 42):
            box(96, y+offset, z+18, 5, 56, 9, iron)
        box(0, y, z+26+h/2, 170, 155, h, (enamel, 5, rust)[(j+slot)%3])
        box(0, y, z+30+h, 174, 159, 8, iron)
        for offset in (-51, 51):
            box(0, y+offset, z+30+h/2, 176, 5, h+10, steel)
        label(85.3, y, z+32+.6*h, 54, 29, 24 if j%3 else 54)
finish('Rack1500', (200, 400, 1500)).location = (1050, 0, 0)

for i, (name, tile, size) in enumerate([
        ('Slab400', 'Floor', (400, 400, 20)),
        ('Wall400', 'Wall', (20, 400, 400)),
        ('Steel400', 'Steel', (400, 400, 20))]):
    w, d, h = size
    verts = [(x*w/2, y*d/2, z*h) for z in (0, 1) for y in (-1, 1) for x in (-1, 1)]
    for indices in BOX_FACES:
        pts = [Vector(verts[k]) for k in indices]
        u, v = (pts[1]-pts[0]).length/400, (pts[3]-pts[0]).length/400
        kit.face(pts, None, [(0, 0), (u, 0), (u, v), (0, v)])
    finish(name, size, tile=tile).location = (-400+i*430, 500, 0)

(out / 'Dispatch.json').write_text(json.dumps(manifest, indent=2)+'\n', encoding='utf8')
bpy.ops.object.select_all(action='DESELECT')
# Do not embed the workstation's default browser directory in the Shading tab.
for screen in bpy.data.screens:
    for area in screen.areas:
        for space in area.spaces:
            if space.type == 'FILE_BROWSER' and space.params:
                # RNA serializes the whole char array, including bytes after NUL.
                space.params.directory = b'/'*760
                space.params.directory = b'//'
for image in bpy.data.images:
    if image.packed_file:
        image.filepath_raw = ('//../Weathered/' if image.name == 'T_YardUmberQ84.png' else '//') + image.name
        for packed in image.packed_files:
            packed.filepath = image.filepath_raw
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Dispatch.blend'), compress=True)
print('DISPATCH BUILT', len(manifest))
