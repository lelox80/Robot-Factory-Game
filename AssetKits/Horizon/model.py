"""Blender 5.3 -b --factory-startup --python-exit-code 1 -P model.py.
Geometry calculations in metres except for the shared Weathered hardware.
"""
import bpy
import sys
import json
from pathlib import Path
from math import sin, cos, pi, hypot
from random import Random
from mathutils import Vector

here = Path(__file__).resolve().parent
sys.dont_write_bytecode = True
sys.path[:0] = [str(here),str(here.parent/'Weathered')]
from land import lane, ground, grade, steps, edges
from kit_surface import MeshBuilder, Surface as S, BOX_FACES, preview_material
del sys.path[:2]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.scene.unit_settings.system='METRIC'
bpy.context.scene.unit_settings.scale_length=.01
bpy.context.preferences.filepaths.save_version=0
kit=MeshBuilder(97621)
r=Random(258)
rand=r.uniform
manifest={}
mats={}
for key in ('Fir','Duff','Spur'):
    m=mats[key]=bpy.data.materials.new(name=key)
    m.use_nodes=True
    shader=m.node_tree.nodes.get('Principled BSDF')
    tex=m.node_tree.nodes.new('ShaderNodeTexImage')
    tex.image=bpy.data.images.load(str(here/f'T_{key}.png'))
    tex.image.pack()
    tex.interpolation='Closest'
    m.node_tree.links.new(tex.outputs['Color'],shader.inputs['Base Color'])
    if key=='Fir':
        m.node_tree.links.new(tex.outputs['Alpha'],shader.inputs['Alpha'])
for key,col in [('Coal',(.018,.022,.031)),('Sodium',(1.,.51,.21)),('Ice',(.34,.59,.78)),('Signal',(2,.043,.013))]:
    m=mats[key]=bpy.data.materials.new(name=key)
    m.use_nodes=True
    shader=m.node_tree.nodes.get('Principled BSDF')
    shader.inputs['Base Color'].default_value=(*col,1)
    if key!='Coal':
        shader.inputs['Emission Color'].default_value=(*col,1)
        shader.inputs['Emission Strength'].default_value=1
mats['Paint']=preview_material(here.parent/'Weathered'/'T_YardUmberQ84.png')
mats['Paint'].name='Paint'
slots=[]


def slot(key):
    slots.append((len(kit._faces),key))


def finish(name,location=(0,0,0)):
    obj=kit.finish(name)
    mesh=obj.data
    assert min(f.area for f in mesh.polygons)>.0001, name
    assert not mesh.validate(), name
    keys=list(dict.fromkeys(k for _,k in slots))
    for k in keys:
        mesh.materials.append(mats[k])
    for (a,k),(b,_) in zip(slots,slots[1:]+[(len(mesh.polygons),None)]):
        if k!=keys[0]:
            for i in range(a,b):
                mesh.polygons[i].material_index=keys.index(k)
    slots.clear()
    mesh.calc_loop_triangles()
    manifest[name]=dict(materials=keys,triangles=len(mesh.loop_triangles),
                        bounds=[op(p[i] for p in obj.bound_box) for op in (min,max) for i in range(3)])
    bpy.ops.object.select_all(action='DESELECT')
    bpy.context.view_layer.objects.active=obj
    obj.select_set(True)
    links=[(n,n.image) for m in mesh.materials for n in m.node_tree.nodes if n.type=='TEX_IMAGE']
    for n,_ in links:
        n.image=None
    res=bpy.ops.export_scene.fbx(filepath=str(here/(name+'.fbx')),
        use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',
        apply_unit_scale=True,mesh_smooth_type='FACE',bake_anim=False,path_mode='STRIP')
    assert 'FINISHED' in res
    for n,image in links:
        n.image=image
    print(name,manifest[name])
    obj.location=(location[0]*100,-location[1]*100,location[2]*100)


def face(p,uv=None):
    kit.face([tuple(100*v for v in point) for point in p],None,uv)


def patch(x,y,w,h):
    return [((x+3+a*(w-6))/1024,1-(y+3+b*(h-6))/1024) for a,b in [(0,1),(1,1),(1,0),(0,0)]]


def tree(name,h,w,low,layers):
    slot('Fir')
    zaxis=Vector((0,0,1))
    def centre(t):
        return Vector((.21*t*sin(5*t),.16*t*t,h*t))
    def trunk(t,i):
        rad=.21*(1-t)**.81+.018+.14*max(0,1-13*t)
        a=i*pi/4
        return centre(t)+Vector((rad*cos(a),rad*sin(a),0))
    for n in range(12):
        t=n/12
        for i in range(8):
            face([trunk(t,i),trunk(t,i+1),trunk(t+1/12,i+1),trunk(t+1/12,i)],
                 patch(896+(i%3)*36,20+63*(n%3),39,234))
    # Irregular whorls. Every bough has a drooping side and a cambered
    # top spray so the crown stays solid from the upper service gallery.
    for j in range(layers):
        f=j/(layers-1)
        t=low+(.987-low)*f
        count=r.randint(5,8) if f<.9 else 4
        for i in range(count):
            angle=(i+rand(-.15,.15))*2*pi/count+j*2.39
            v=Vector((cos(angle),sin(angle),0))
            side=Vector((-v.y,v.x,0))
            root=centre(t)+rand(-.19,.19)*zaxis
            length=w*rand(.72,1.18)*((1-f)**.66+.055)
            extent=root+v*length+zaxis*length*(rand(-.36,-.14)+f*.49)
            a=side*length*.34
            b=root.lerp(extent,.5)-zaxis*.12*length
            n=r.randint(0,1)*448
            # Split the arch to prevent a rigid horizontal fan at glancing angles.
            face([root-a,b-a,b+a,root+a],patch(n,0,226,256))
            face([b-a,extent-a,extent+a,b+a],patch(n+222,0,226,256))
            high=zaxis*(length*.16+.17)
            lowedge=zaxis*(length*.39+.11)
            face([root-lowedge,extent-lowedge,extent+high,root+high],patch(r.randint(0,1)*448,256,448,256))
    for i in range(2):
        a=Vector((.45*i,.45*(1-i),0))
        c=centre(.94)
        face([c-a,c+a,c+a+zaxis*1.77,c-a+zaxis*1.77],patch(256*i,512,256,512))
    finish(name,(-17,9 if name=='SilverFir' else -9,0))


tree('Spruce',18.4,3.37,.15,18)
tree('SilverFir',15.8,3.13,.086,16)
slot('Fir')
for i in range(3):
    dx,dy=4.25*cos(i*pi/3),4.25*sin(i*pi/3)
    face([(-dx,-dy,0),(dx,dy,0),(dx,dy,19),(-dx,-dy,19)],patch(256*i,512,256,512))
finish('FarFir',(-20,17,0))

# At x=-40 the first road vertices meet the original asphalt plane exactly.
# The same centre function drives verge vertices, lane paint and marker posts.
slot('Duff')
for a,b in zip(steps,steps[1:]):
    for side in (-1,1):
        for i,j in zip(edges,edges[1:]):
            if a<0 and j<22:
                continue
            pts=[]
            for s,k in [(a,i),(a,j),(b,j),(b,i)]:
                y=lane(s)+k*side
                pts.append((-40-s,y,ground(s,y)))
            if side<0:
                pts.reverse()
            face(pts, [(x/7,y/7) for x,y,z in pts])
finish('ForestRidge')

slot('Spur')
odometer=0
for a,b in zip(steps,steps[1:]):
    if a<0:
        continue
    segment=hypot(b-a,lane(b)-lane(a))
    for i,j in [(-5,0),(0,5)]:
        pts=[(-40-s,lane(s)+k,grade(s)-.01*abs(k)) for s,k in [(a,i),(a,j),(b,j),(b,i)]]
        for k in range(2):
            pts[k]=(pts[k][0],pts[k][1],pts[k][2] if a else 0)
        face(pts,[(.5+i*.1,odometer/11),(.5+j*.1,odometer/11),
                  (.5+j*.1,(odometer+segment)/11),(.5+i*.1,(odometer+segment)/11)])
    odometer+=segment
finish('SpurRoad')

box,pipe=kit.box,kit.pipe
slot('Paint')
iron,olive,red,ivory=3,2,4,5
# Locking half-barrier. Local origin is the centre of the road opening.
for sign in (-1,1):
    y=sign*411
    box(0,y,11,77,83,22,30)
    for sx in (-25,25):
        for sy in (-27,27):
            pipe((sx,y+sy,22),(sx,y+sy,25),4,iron,6)
    box(0,y,84,47,51,124,olive)
    box(0,y,145,52,57,8,iron)
    box(0,y,109,48,53,16,7)
    box(24,y,59,3,44,55,iron)
    box(26,y,59,2,40,52,olive)
    box(28,y+sign*13,57,4,3,14,1)
    for z in range(71,81,4):
        box(27.5,y,z,1.8,27,2,iron)
    for k in (-1,1):
        for z in (36,83):
            pipe((27,y+17*k,z),(29,y+17*k,z),1.25,1,6)
    # Curved hub shroud, pivot shaft, sockets, bolted wear plates.
    pipe((24,y,120),(37,y,120),19,iron,12)
    box(31,y,120,14,33,26,red)
    pipe((37,y,120),(42,y,120),11,1,10)
    pipe((41,y,120),(45,y,120),5.2,iron,6)
    for i in range(6):
        a=i*pi/3
        yy,zz=y+8*cos(a),120+8*sin(a)
        pipe((42,yy,zz),(43.5,yy,zz),1.25,1,6)
    box(31,sign*203.5,120,10,400,21,ivory)
    for i in range(6):
        mid=sign*(36+64*i)
        for side in (-1,1):
            pts=[(31+5.25*side,mid+14*j+6*k,120+10.5*k) for j,k in [(-1,-1),(1,-1),(1,1),(-1,1)]]
            if side<0:
                pts.reverse()
            kit.face(pts,4)
        box(30,mid,110,12,5,5,iron)
        box(30,mid,73,4,4,72,1)
    box(30,sign*193,37,5,382,6,red)
    box(30,sign*8,72,7,9,83,iron)
    pipe((0,y,149),(0,y,158),14,iron,10)
    pipe((0,y,156),(0,y,165),12,1,10)
    for z in (165,174,183):
        pipe((0,y,z),(0,y,z+1.6),13,iron,10)
    for j in range(4):
        x1,y1=11*cos(j*pi/2),y+11*sin(j*pi/2)
        pipe((x1,y1,164),(x1,y1,184),.88,iron,4)
    for x in (-66,107):
        pipe((x,y,0),(x,y,11),19,iron,8)
        pipe((x,y,10),(x,y,96),11,33,8)
        for z in (39,71):
            pipe((x,y,z),(x,y,z+14),11.7,iron,8)
        pipe((x,y,96),(x,y,103),11,33,8,5)
# Separate stop plaques on both approaches so the centre of the view stays open.
for x,side in [(39,1),(24,-1)]:
    y=165*side
    box(x,y,120,3,78,47,iron)
    pts=[(x+2*side,y+j*37,120+k*21) for j,k in [(-1,-1),(1,-1),(1,1),(-1,1)]]
    if side<0:
        pts.reverse()
    kit.face(pts,50,[(1,0),(0,0),(0,1),(1,1)])
slot('Signal')
for y in (-411,411):
    pipe((0,y,164),(0,y,183),10.7,4,12,9.3)
finish('BoomGate',(-38,0,0))

slot('Paint')
for s in range(4,86,7):
    for side in (-1,1):
        y=lane(s)+side*4.18
        x=-40-s
        z=grade(s)-.1
        box(100*x,100*y,100*z+41,13,16,105,ivory)
        box(100*x,100*y,100*z+72,14,17,24,iron)
        box(100*x+7.7,100*y,100*z+72,1.8,10,14,33)
for s in range(10,48,2):
    x=(-40-s)*100
    y=(lane(s)-4.62)*100
    box(x,y,100*grade(s)+32,12,10,90,1)
    if s==10:
        continue
    for z in (47,67):
        a=(x+200,100*(lane(s-2)-4.62),grade(s-2)*100+z)
        b=(x,y,100*grade(s)+z)
        pipe(a,b,8,1,5)
finish('RoadPosts')

# Small cluster of slab blocks in a pocket between the foothills. Straight
# rooflines give way to paired stacks and radio masts.
slot('Coal')
windows=[]
beacons=[]
def solid(x,y,bottom,width,depth,height):
    pts=[(x+i*width/2,y+j*depth/2,bottom+k*height)
         for k in (0,1) for j in (-1,1) for i in (-1,1)]
    for f in BOX_FACES:
        face([pts[i] for i in f])

for i,(x,y,w,d,h) in enumerate([
        (-165,-61,8,16,24),(-149,-45,10,13,16),(-171,-36,12,8,31),
        (-166,-23,10,13,22),(-154,-16,9,8,16),(-162,-7,11,10,20),
        (-172,5,13,9,35),(-161,17,8,7,26),(-165,32,12,17,18)]):
    solid(x,y,-8,w,d,h+8)
    solid(x,y,h-.44,w+.38,d+.44,.66)
    solid(x,y,h,w*.66,d*.38,1.6)
    if i in (0,2,6):
        solid(x,y,h,.45,.45,8)
        for v in (1,3.8,6):
            solid(x,y,h+v,.38,1.9,.2)
        beacons.append((x,y,h+8))
    for k in range(8,int(h)-1,3):
        for j in range(int(d/2.1)):
            if r.random()<.39:
                windows.append((x+w/2+.1,y-d/2+1.25+j*2.1,k,r.random()))
for i in range(2):
    x,y=-167,-49+4*i
    solid(x,y,-5,2.2,2.2,35+i*4)
    for j in range(4):
        solid(x,y,21+2.7*j+4*i,2.6,2.6,.41)
    beacons.append((x,y,30+i*4))
for key,lo,hi in [('Sodium',0,.67),('Ice',.67,1)]:
    slot(key)
    for x,y,z,q in windows:
        if lo<=q<hi:
            face([(x,y+a*.68,z+b*.42) for a,b in [(-1,-1),(1,-1),(1,1),(-1,1)]])
slot('Signal')
for x,y,z in beacons:
    solid(x,y,z,.54,.54,.61)
finish('FarDistrict')

for screen in bpy.data.screens:
    for area in screen.areas:
        for space in area.spaces:
            if space.type=='FILE_BROWSER' and space.params:
                space.params.directory=b'/'*760
                space.params.directory=b'//'
for image in bpy.data.images:
    if image.packed_file:
        image.filepath_raw=('//../Weathered/' if image.name=='T_YardUmberQ84.png' else '//')+image.name
        for packed in image.packed_files:
            packed.filepath=image.filepath_raw
bpy.ops.object.select_all(action='DESELECT')
bpy.ops.wm.save_as_mainfile(filepath=str(here/'Horizon.blend'),compress=True)
(here/'Horizon.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf8')
print('HORIZON BUILT',len(manifest))
