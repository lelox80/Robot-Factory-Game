"""One angular birch with intersecting masked autumn sprays, in centimetres."""
import os
import re
from math import sin,cos,pi
from pathlib import Path
from random import Random

import bpy
from mathutils import Vector

HERE=Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
rng=Random(1703)
rand=rng.uniform
Z=Vector((0,0,1))
material=bpy.data.materials.new('Birch')
material.use_nodes=True
nodes,wire=material.node_tree.nodes,material.node_tree.links.new
shader=nodes.get('Principled BSDF')
shader.inputs['Roughness'].default_value=.79
tex=nodes.new('ShaderNodeTexImage')
tex.interpolation='Closest'
tex.location=(-530,140)
image_path=HERE/'T_Birch.png'
tex.image=bpy.data.images.load(str(image_path))
tex.image.filepath_raw='/'*len(tex.image.filepath)
tex.image.filepath_raw='//T_Birch.png'
raw=image_path.read_bytes()
tex.image.pack(data=raw,data_len=len(raw))
wire(tex.outputs['Color'],shader.inputs['Base Color'])
wire(tex.outputs['Alpha'],shader.inputs['Alpha'])

vertices,faces,coords={},[],[]
parts=[]


def face(points,uv):
    faces.append([vertices.setdefault(tuple(p),len(vertices)) for p in points])
    coords.extend(uv)


def part(name):
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(list(vertices),[],faces)
    mesh.update()
    assert not mesh.validate(),name
    uv=mesh.uv_layers.new(name='Birch')
    for loop,pair in zip(uv.data,coords):
        loop.uv=pair
    obj=bpy.data.objects.new(name,mesh)
    obj.data.materials.append(material)
    scene.collection.objects.link(obj)
    vertices.clear()
    faces.clear()
    coords.clear()
    parts.append(obj)


def timber(spine,radii,sides=4,base=False):
    """Continuous low-sided sections with flat shading and tapered collars."""
    axis=(spine[-1]-spine[0]).normalized()
    u=Vector((0,1,0)) if base else axis.orthogonal().normalized()
    v=axis.cross(u)
    rings=[]
    for p,r in zip(spine,radii):
        rings.append([p+r*(u*cos(2*pi*i/sides)+v*sin(2*pi*i/sides)) for i in range(sides)])
    h=rand(.77,.902)
    a=rand(.48,.62)
    for k,(ring,next_ring) in enumerate(zip(rings,rings[1:])):
        for j in range(sides):
            n=(j+1)%sides
            def uv(t,b):
                if base:
                    return (.988-.976*t/(len(rings)-1),.769+.21*b/sides)
                return (a+.33*t/(len(rings)-1),h+.031*b/sides)
            face([ring[j],ring[n],next_ring[n],next_ring[j]],
                 [uv(k,j),uv(k,j+1),uv(k+1,j+1),uv(k+1,j)])
    if base:
        face(rings[0][::-1],[(.082+.028*cos(2*pi*i/sides),.81+.03*sin(2*pi*i/sides)) for i in range(sides)])
        face(rings[-1],[(.88+.028*cos(2*pi*i/sides),.81+.03*sin(2*pi*i/sides)) for i in range(sides)])


def azimuth(a):
    return Vector((cos(a),sin(a),0))


def spray(root,direction,size,roll=0,variant=None):
    """Two wings meet on the printed central twig, anchored to the 3D limb tip."""
    tile=rng.randrange(12) if variant is None else variant
    forward=direction.normalized()
    side=forward.cross(Z).normalized()
    across=side*cos(roll)+side.cross(forward)*sin(roll)
    width=rand(.80,1.12)*size
    flip=rng.choice((-1,1))
    # Centre of texel x=64, y=122, measured from the top left of a 128² cell.
    fold=forward.cross(across)*(.11+.055*sin(size))
    for left,right in ((2,64.5),(64.5,126)):
        patch=[(left,2),(right,2),(right,124.5),(left,124.5)]
        face([root+(x-64.5)*flip/128*width*across+(122.5-y)/128*size*forward+
              fold*abs(x-64.5)/64*size for x,y in patch],
             [((128*(tile%4)+x)/512,1-(128*(1+tile//4)+y)/512) for x,y in patch])


# Preserve the original footprint and the slight eastward lean of the eight-sided bole.
def stem(z):
    return Vector((12*z/860,0,z))


timber([stem(z) for z in (0,172,344,516,688,860)],[28,23.8,19.6,15.4,11.2,7],8,True)
part('Bole')
for k in range(16):
    t=k/15
    a=k*2.39996+rand(-.18,.18)
    radial=azimuth(a)
    right=azimuth(a+pi/2)
    root=stem(259+t*510+rand(-14,14))
    length=(230-122*t*t)*rand(.76,1.05)
    rise=rand(110,184)*(1-.26*t)
    hinge=root+radial*.35*length+Z*rise*.58
    elbow=root+radial*.69*length+Z*rise*.87+right*rand(-30,30)
    tip=root+radial*length+Z*rise+right*rand(-36,36)
    timber([root,hinge,elbow,tip],[9-4*t,6.6-2*t,4,1.3],5)
    shoots=[(tip,radial+Z*rand(-.45,.75))]
    for j,(p,sign) in enumerate(((hinge,-1),(hinge,1),(elbow,(-1)**k))):
        out=azimuth(a+sign*rand(.55,1.21))
        middle=p+out*length*.25+Z*rand(20,54)
        end=middle+out*length*.19+radial*19+Z*rand(-18,50)
        timber([p,middle,end],[4,2.4,.86])
        shoots.append((end,out+Z*rand(-.27,.85)))
    part('Limb %02d'%k)
    for j,(anchor,heading) in enumerate(shoots):
        size=rand(125,181)*(1-.16*t)
        spin=rand(-1.3,1.3)
        spray(anchor,heading,size,spin)
        if j==0 or (j+k)%3==1:
            incline=rand(-1.58,-.52) if t<.69 else rand(.54,1.64)
            spray(anchor,heading+Z*incline+right*rand(-.66,.66),size*rand(.68,1.07),spin+1.47)
    part('Sprays %02d'%k)
for k in range(5):
    spray(stem(845),azimuth(k*pi*.4)*.68+Z,rand(115,167),rand(-1,1))
part('Crown')

# Align the extremities to the original FBX. Keep the 56 cm foot and central
# shaft unchanged. Each branch and the spray attached to it use the same map.
points=[v.co for obj in parts for v in obj.data.vertices]
for i,target in enumerate(((-354.1346,370.482),(-366.0717,365.4098),(-.39066,982.94067))):
    old=min(p[i] for p in points),max(p[i] for p in points)
    limit=860 if i==2 else 32
    for p in points:
        if p[i]>limit:
            p[i]=limit+(p[i]-limit)*(target[1]-limit)/(old[1]-limit)
        elif p[i]<-limit:
            p[i]=-limit+(p[i]+limit)*(target[0]+limit)/(old[0]+limit)
for obj in parts:
    obj.data.update()
for area in bpy.context.screen.areas:
    if area.type=='VIEW_3D':
        region=area.spaces.active.region_3d
        region.view_distance=1480
        region.view_location=(0,0,490)
        region.view_rotation=Vector((-5,7,-.5)).to_track_quat('-Z','Y')
        area.spaces.active.clip_end=20000
        area.spaces.active.shading.type='MATERIAL'

source=HERE/'Birch.blend'
bpy.ops.wm.save_as_mainfile(filepath=str(source),copy=True,compress=False,relative_remap=False)
# Remove any factory screen's local home directory in fixed-length browser fields.
data=source.read_bytes()
assert data.startswith(b'BLENDER')
home=os.fsencode(Path.home())
data=re.sub(re.escape(home)+rb'[ -~]{0,800}(?=\0)',
            lambda m: b'//' + bytes(len(m[0])-2),data)
assert home not in data
source.write_bytes(data)
