"""Blender -b --factory-startup --python-exit-code 1 -P BuildTerminalCase.py
All dimensions are UE cm. The screen, input and sound belong to the game.
Desktop Python: run TerminalAtlas.py first if the packed atlas needs changes.
"""
import bpy, sys, math
from mathutils import Vector
from pathlib import Path
from math import cos,sin,pi

root=Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
objname='SM_TerminalCase'
verts,faces,coords=[],[],[]
ranges={}

def face(points,t,uv=None):
    p=[Vector(x) for x in points]
    if uv is None:
        # Map by face plane, preserving texel density on small details.
        n=(p[1]-p[0]).cross(p[2]-p[0]).normalized()
        k=max(range(3),key=lambda a:abs(n[a]))
        a,b=((1,2),(0,2),(0,1))[k]
        lo=[min(q[j] for q in p) for j in (a,b)]
        span=[max(q[j] for q in p)-lo[i] for i,j in enumerate((a,b))]
        uv=[tuple(((q[j]-lo[i]) / max(span[i],22) +
                   (1-min(span[i]/22,1))*.22) for i,j in enumerate((a,b))) for q in p]
    start=len(verts)
    verts.extend((x,-y,z) for x,y,z in p)
    faces.append(list(range(start+len(p)-1,start-1,-1)))
    coords.extend(((t%4*256+3+250*u)/1024,1-(t//4*256+3+250*(1-v))/1024)
                  for u,v in reversed(uv))

def endgroup(name):
    start=next(reversed(ranges.values()))[1] if ranges else 0
    ranges[name]=(start,len(verts))

def octagon(x,w,h,c,y=0,z=0):
    a,b=w/2,h/2
    return [(x,y+i,z+j) for i,j in [(-a+c,-b),(a-c,-b),(a,-b+c),(a,b-c),
                                     (a-c,b),(-a+c,b),(-a,b-c),(-a,-b+c)]]

def bridge(p,q,t):
    for j in range(len(p)):
        k=(j+1)%len(p)
        face([p[j],p[k],q[k],q[j]],t)

def shell(*rings):
    last=None
    for x,w,h,c,t in rings:
        p=octagon(x,w,h,c)
        if last is None: face(p[::-1],t)
        else: bridge(last,p,t)
        last=p
    face(last,t)

def box(x,y,z,dx,dy,dz,t):
    p=[(x+i*dx/2,y+j*dy/2,z+k*dz/2) for k in (-1,1) for j in (-1,1) for i in (-1,1)]
    for ids in ((0,2,3,1),(4,5,7,6),(0,1,5,4),(3,2,6,7),(2,0,4,6),(1,3,7,5)):
        face([p[i] for i in ids],t)

def tube(a,b,r,t,num=8):
    a,b=Vector(a),Vector(b)
    d=(b-a).normalized()
    u=d.orthogonal().normalized()*r
    v=d.cross(u)
    ring=[u*cos(2*pi*i/num)+v*sin(2*pi*i/num) for i in range(num)]
    p=[a+s for s in ring]
    q=[b+s for s in ring]
    bridge(p,q,t)
    face(p[::-1],t)
    face(q,t)

def plaque(x,y,z,w,h,top=3,bot=53,t=12,side=-1):
    p=[(x,y+i*side*w/2,z+j*h/2) for i,j in [(-1,-1),(1,-1),(1,1),(-1,1)]]
    face(p,t,[(u,1-(v-3)/250) for u,v in ((1,bot),(0,bot),(0,top),(1,top))])

# The 64 x 50 cm glass sits at x=0. Its housing has a narrow clearance for oblique views.
shell((.55,75,60.8,2,5),(2.3,77.8,63.8,2.4,15),(9.5,77.8,63.8,2.4,0),
      (10,76.8,62.8,2.3,1),(10.35,76.8,62.8,2.3,5),(11,77.7,63.7,2.4,1),
      (29,77.7,63.7,2.4,0),(39,64,55,2.7,1),(46,58,50,2.7,1),(47,56,48,2.7,2))
# Front lip: start behind the glass and widen toward the player.
rings=[octagon(.8,64.45,50.45,.16),octagon(-1.65,66.4,52.4,.7),
       octagon(-1.65,68.1,54.1,1.1),octagon(-1.14,69.3,55.3,1.25),
       octagon(-1.14,74.9,60.9,1.7),octagon(.68,77.6,63.6,2.4),octagon(3.1,77.6,63.6,2.4)]
for a,b,t in zip(rings,rings[1:],(3,5,2,0,15,0)):
    bridge(a,b,t)
endgroup('01 CRT enclosure and gasket')

for y in (-36,36):
    for z in (-28.5,28.5):
        tube((-1.12,y,z),(-1.26,y,z),.87,3,10)
        tube((-1.26,y,z),(-1.44,y,z),.59,4)
        box(-1.49,y,z,.12,.76,.14,5)
        box(-1.49,y,z,.12,.14,.76,5)
box(-1.28,-21,28.5,.4,20.8,4,2)
plaque(-1.51,-21,28.5,20.4,3.8)
for i in range(25):
    box(-1.22,-7+i*1.21,28.59,.18,.55,2.05,3)
for j in range(14):
    box(-1.24,-20+j*1.14,-28.52,.23,.55,2.03,5)
box(-1.28,23,-28.5,.42,14.4,2.8,2)
box(-1.53,22,-28.5,.16,9,1.04,5)
for i in range(4):box(-1.64,18.3+1.14*i,-28.5,.12,.57,.64,9)
tube((-1.55,28.1,-28.5),(-1.68,28.1,-28.5),.94,3,12)
plaque(-1.72,28.1,-28.5,1.5,1.5,3,253,11)
endgroup('02 Nameplate fasteners and power lens')

for s in (-1,1):
    for x in [14,16,18,20,22,24,26]:
        for z in (14,-13):
            box(x,38.88*s,z,1.12,.15,17,3)
            box(x+.16,38.95*s,z,.55,.10,16.3,5)
    for x in (4,27):
        for z in (-26,26):
            tube((x,38.7*s,z),(x,39.0*s,z),.72,2)
for i in range(23):
    box(18,-22+i*2,31.9,11,.8,.18,3)
box(47.24,0,0,.62,48,38,2)
for j in range(12):
    box(47.77,-11,-13+j*2.35,.86,18,.84,3)
box(47.75,10,7,.6,19,9,1)
plaque(48.1,10,7,17,6.6,63,158,12,1)
plaque(47.63,10,-7,7,7,3,253,13,1)
endgroup('03 Cooling slots and service cover')

# Wide cast shoe, two narrow side gussets, column and removable access hatch.
box(23,0,-143.55,44,58,2.9,2)
box(23,0,-141,42,55,2.2,1)
box(23,0,-139.2,34,47,1.5,3)
for x in (6,40):
    for y in (-23,23):
        tube((x,y,-140),(x,y,-139.3),2.1,3)
        tube((x,y,-139.3),(x,y,-138.1),1.49,4,6)
box(23,0,-136.9,29,39,4,8)
box(23,0,-85,23,33,102,1)
for s in (-1,1):
    box(21,15.8*s,-85,22,2.8,99,0)
    box(19,17.33*s,-86,9,.42,84,8)
box(23,0,-34.5,33,53,5.6,2)
box(23,0,-38.2,30,44,2.1,8)
box(23,0,-40,26,38,1.8,3)
box(10.98,0,-83,1.4,27,73,3)
box(10.22,0,-83,.7,25.9,71.8,0)
for y in (-11,11):
    for z in (-50,-116):
        tube((10.1,y,z),(9.48,y,z),.79,4,6)
for i in range(7):
    box(9.73,0,-108+i*1.9,.52,18,.79,3)
    box(9.51,0,-107.58+i*1.9,.61,18,.35,1)
plaque(9.78,0,-59,11.4,11.4,3,253,13)
plaque(9.77,0,-85,16,5.2,167,251)
box(9.51,0,-77,.85,9,2.2,3)
box(8.99,0,-77,.9,6.3,1.16,4)
endgroup('04 Welded pedestal and access panel')

for s in (-1,1):
    pts=[(36,s*22,-30),(36,s*22,-42),(37,s*23,-47),(39,s*23,-51),
         (41,s*22,-59),(42,s*20,-69),(42,s*18,-76),(40,s*16,-80),(34,s*14,-80)]
    for a,b in zip(pts,pts[1:]): tube(a,b,1.37,3)
    for a in range(3):tube((36,22*s,-32-a*1.19),(36,22*s,-33-a*1.19),2.14,8)
    tube((35,s*14,-80),(38,s*15,-80),2.31,2)
endgroup('05 Flexible conduits')

mesh=bpy.data.meshes.new(objname)
mesh.from_pydata(verts,[],faces)
mesh.update()
uv=mesh.uv_layers.new(name='Atlas')
assert len(uv.data)==len(coords)
for loop,point in zip(uv.data,coords):loop.uv=point
assert not mesh.validate()
assert min(f.area for f in mesh.polygons)>.0001
mesh.calc_loop_triangles()
obj=bpy.data.objects.new(objname,mesh)
scene.collection.objects.link(obj)
for name,(lo,hi) in ranges.items():
    obj.vertex_groups.new(name=name).add(list(range(lo,hi)),1,'REPLACE')
mat=bpy.data.materials.new(name='TerminalCase')
mat.use_nodes=True
obj.data.materials.append(mat)
shader=mat.node_tree.nodes.get('Principled BSDF')
shader.inputs['Metallic'].default_value=.12
shader.inputs['Roughness'].default_value=.68
obj.select_set(True)
bpy.context.view_layer.objects.active=obj
obj['pivot']='Centre of 64 x 50 cm display. Glass not included. Looks toward -X.'
obj['floor_cm']=-145.0
obj['units']='Unreal centimetres'
limits=[(min(p[i] for p in verts),max(p[i] for p in verts)) for i in range(3)]
print('CASE GEOMETRY',limits,len(mesh.loop_triangles),'triangles')
assert limits[0][0]>=-2 and limits[0][1]<=51 and limits[1][1]-limits[1][0]<=78.001
assert abs(limits[2][0]+145)<.001 and limits[2][1]<=32
for p in verts:
    if p[0]<.5:
        assert abs(p[1])>=32 or abs(p[2])>=25,p
bpy.ops.export_scene.fbx(filepath=str(root/(objname+'.fbx')),use_selection=True,
    object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,
    mesh_smooth_type='FACE',bake_anim=False,path_mode='STRIP')
tex=mat.node_tree.nodes.new('ShaderNodeTexImage')
tex.location=(-460,150)
image=tex.image=bpy.data.images.load(str(root/'T_TerminalCase.png'))
tex.interpolation='Closest'
image.pack()
image.filepath_raw='/'*780
image.filepath_raw='//T_TerminalCase.png'
for packed in image.packed_files:
    packed.filepath='/'*780
    packed.filepath=image.filepath_raw
mat.node_tree.links.new(tex.outputs['Color'],shader.inputs['Base Color'])
for screen in bpy.data.screens:
    for area in screen.areas:
        for space in area.spaces:
            if space.type=='FILE_BROWSER' and space.params:
                space.params.directory=b'/'*760
                space.params.directory=b'//'
            if space.type=='VIEW_3D':
                space.region_3d.view_distance=231
                space.region_3d.view_location=(14,0,-52)
                space.region_3d.view_rotation=Vector((.93,.36,-.22)).to_track_quat('-Z','Y')
                space.shading.color_type='TEXTURE'
bpy.ops.wm.save_as_mainfile(filepath=str(root/'TerminalCase.blend'),compress=True)

# Independent FBX round trip, geometry and slot count.
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.scene.unit_settings.system='METRIC'
bpy.context.scene.unit_settings.scale_length=.01
bpy.ops.import_scene.fbx(filepath=str(root/(objname+'.fbx')))
assert len(bpy.context.selected_objects)==1
back=bpy.context.selected_objects[0]
assert len(back.material_slots)==1 and len(back.data.uv_layers)==1
corners=[back.matrix_world@Vector(p) for p in back.bound_box]
for i in range(3):
    pair=(min(v[i] for v in corners),max(v[i] for v in corners))
    assert max(abs(a-b) for a,b in zip(pair,limits[i]))<.01,(pair,limits[i])
assert back.matrix_world.translation.length<.001
print('TERMINAL CASE FBX PASS')
