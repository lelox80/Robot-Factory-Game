"""Split the Gate 03 closed lockers. Preserve the authored open bays and the room UVs."""
import json
from pathlib import Path
import bpy

root = Path(__file__).parent
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=str(root / 'Changing.fbx'))
src = bpy.data.objects['Changing'].data
verts, faces, uv = [], [], []


def face(points, coords):
    faces.append(list(range(len(verts), len(verts)+len(points))))
    verts.extend(points)
    uv.extend(coords)


def panel(x, y, z, width, height, tile):
    tx, ty = tile % 8, 7-tile//8
    face([(x, -y+width/2, z-height/2), (x, -y-width/2, z-height/2),
          (x, -y-width/2, z+height/2), (x, -y+width/2, z+height/2)],
         [((tx+1-u)/8, (ty+v)/8) for u, v in ((.015,.015),(.985,.015),(.985,.985),(.015,.985))])


def box(x,y,z,w,d,h,tile):
    points = [(x+i*w/2,-y+j*d/2,z+k*h/2) for k in (-1,1) for j in (-1,1) for i in (-1,1)]
    for indices,a,b in [((0,2,3,1),d,w),((4,5,7,6),w,d),((0,1,5,4),w,h),
                        ((3,2,6,7),w,h),((2,0,4,6),d,h),((1,3,7,5),d,h)]:
        tx,ty=tile%8,7-tile//8
        face([points[i] for i in indices], [((tx+.5+i*min(.48,a/350))/8,(ty+.5+j*min(.48,b/350))/8)
            for i,j in ((-1,-1),(1,-1),(1,1),(-1,1))])


def export(name):
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(verts,[],faces)
    mesh.update()
    layer=mesh.uv_layers.new()
    for i,coord in enumerate(uv):
        layer.data[i].uv=coord
    ob=bpy.data.objects.new(name,mesh)
    bpy.context.collection.objects.link(ob)
    bpy.ops.object.select_all(action='DESELECT')
    ob.select_set(True)
    bpy.context.view_layer.objects.active=ob
    bpy.ops.export_scene.fbx(filepath=str(root/(name+'.fbx')),use_selection=True,global_scale=.01,
                             axis_forward='-Y',axis_up='Z',use_mesh_modifiers=False,mesh_smooth_type='FACE')
    verts.clear()
    faces.clear()
    uv.clear()


slots=[]
for side in [-1,1]:
    for j in range(12):
        if j in ([1,8] if side<0 else [5]):
            continue
        center = side*(155+j*71)
        paint = [44,2,44,1,2][j%5]
        slots.append((center,paint,j in (3,9)))
        # A recessed shell with the previous collider and bay pitch.
        box(3327,center,112,6,69,224,6)
        for dy in (-33,33):
            box(3288,center+dy,112,77,3,224,2)
        for height in (4,220):
            box(3288,center,height,77,65,8,2)
        box(3288,center,198,70,62,2,1)
for poly in src.polygons:
    x,y,z=poly.center
    if x>3210 and z<225 and any(abs(-y-c)<35 for c,_,_ in slots):
        continue
    face([tuple(src.vertices[i].co) for i in poly.vertices],
         [tuple(src.uv_layers.active.data[i].uv) for i in poly.loop_indices])
assert len(slots)==21
export('StaffInterior')
doors={}
for i,(y,paint,notice) in enumerate(slots):
    kind=f'Locker{paint}'+('Note' if notice else '')
    doors[f'{kind}_{i:02}']=[3247,y-32,0]
    if kind in [k[:-3] for k in list(doors)[:-1]]:
        continue
    # Positive X faces out. Hinge at zero, clear vents across the sightline.
    for z,h in [(74,138),(196,42)]:
        box(0,-32,z,6,64,h,paint)
    for edge in (-59,-5):
        box(0,edge,159,6,10,32,paint)
    for z in (144,152,160,171,175):
        box(1,-32,z,7,44,3,paint)
    box(6,-54,105,6,6,24,5)
    panel(3.4,-32,192,49,20,12)
    if notice:
        panel(3.5,-32,117,25,34,54)
    export(kind)
(root/'hinges.json').write_text(json.dumps(doors,indent=2))
