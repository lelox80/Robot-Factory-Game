"""Blender -b --factory-startup --python-exit-code 1 -P Tools/ShiftDeskBuild.py.
Dimensions in centimetres. Both operators face local -X. Centred floor pivots.
"""
import sys, json, math
from pathlib import Path
import bpy

root=Path(__file__).resolve().parents[1]
out=root/'AssetKits/ShiftDesk'
sys.dont_write_bytecode=True
sys.path.insert(0,str(root/'AssetKits/Weathered'))
from kit_surface import MeshBuilder
sys.path.pop(0)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.scene.unit_settings.system='METRIC'
bpy.context.scene.unit_settings.scale_length=.01
bpy.context.preferences.filepaths.save_version=0
mat=bpy.data.materials.new('UmberDesk')
mat.use_nodes=True
tilt=base=0
manifest={}


class Bench(MeshBuilder):
    def panel(self,points,surface,continuous=False):
        self.face(points,surface)

    def face(self,points,surface,uv=None):
        a=math.radians(tilt)
        c,s=math.cos(a),math.sin(a)
        coords=[(x*c+z*s,y,base+z*c-x*s) for x,y,z in points]
        super().face(coords,surface,uv)


kit=Bench(74)
box,rod=kit.box,kit.pipe
def plate(x,y,z,w,h,tile,front=False):
    pts=[(x,y+i*w/2,z+j*h/2) if front else (x-j*h/2,y+i*w/2,z)
         for i,j in [(-1,-1),(1,-1),(1,1),(-1,1)]]
    kit.face(pts,tile,[(1,0),(0,0),(0,1),(1,1)])


def stud(x,y,z,r=.88):
    rod((x,y,z),(x,y,z+.45*r),r,2,6)
    box(x,y,z+.46*r,r*.18,r*1.35,.06,3)


def bezel(x,y,z,r,col):
    rod((x,y,z),(x,y,z+1.5),r,2,12)
    rod((x,y,z+1.5),(x,y,z+2),r*.81,3,12)
    rod((x,y,z+2),(x,y,z+3.1),r*.65,col,12,r*.58)


def finish(name,offset):
    obj=kit.finish(name)
    obj.data.materials.append(mat)
    assert not obj.data.validate() and min(p.area for p in obj.data.polygons)>.00001
    bounds=[(min(p[i] for p in obj.bound_box),max(p[i] for p in obj.bound_box)) for i in range(3)]
    center=[(a+b)/2 for a,b in bounds]
    size=[b-a for a,b in bounds]
    for v in obj.data.vertices:
        v.co.x-=center[0]
        v.co.y-=center[1]
    obj.data.update()
    center[:2]=[0.,0.]
    assert abs(bounds[2][0])<.001
    bpy.ops.mesh.primitive_cube_add(size=1,location=center)
    collision=bpy.context.object
    collision.name=collision.data.name='UBX_'+name+'_00'
    collision.dimensions=size
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    obj.select_set(True)
    bpy.context.view_layer.objects.active=obj
    status=bpy.ops.export_scene.fbx(filepath=str(out/(name+'.fbx')),use_selection=True,
        object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,
        mesh_smooth_type='FACE',bake_anim=False,path_mode='STRIP')
    assert 'FINISHED' in status
    bpy.data.objects.remove(collision,do_unlink=True)
    obj.location=offset
    obj.data.calc_loop_triangles()
    manifest[name]=dict(center=center,size=size,triangles=len(obj.data.loop_triangles))
    print(name,manifest[name])


# Recessed toe kick, double-door base, slotted ventilation and lock cylinders.
box(0,0,6,69,209,12,3)
box(0,0,47,75,217,72,1)
for y in (-53,53):
    box(38,y,47,2,104,67,0)
    for z in range(25,42,4):
        box(39.35,y,z,1.1,62,1.8,3)
        box(39.9,y,z+1.05,1.5,62,.7,12)
    for z in (25,70):
        box(39.8,1.9*y,z,2.1,4,9,2)
    rod((39,y*.25,63),(41,y*.25,63),3,2,10)
    box(41.1,y*.25,63,.4,.65,3,3)
    plate(39.12,y,61,44,12,47 if y>0 else 32,True)
box(0,0,84,86,225,8,2)
plate(43.1,0,84,220,6,7,True)
# A tapered deck joins the sloping cast-iron fascia to the pedestal.
for y in (-111,111):
    for sign in (-1,1):
        p=[(-42,y+sign,86),(-42,y+sign,114),(42,y+sign,92),(42,y+sign,86)]
        kit.face(p if sign>0 else p[::-1],1)
box(-41,0,100,3,222,28,1)
box(41,0,89,3,222,6,0)
tilt,base=15,106
box(0,0,-3.1,87,225,6.2,0)
for x in (-40.5,40.5):
    box(x,0,.7,5,222,1.4,1)
    plate(x,0,1.45,218,4.2,7)
for y,w in [(-78,57),(0,95),(78,57)]:
    box(0,y,.7,72,w,1.4,1)
    box(0,y,1.45,70,w-2,.66,13 if y else 0)
    for xx in (-32,32):
        for yy in (-w/2+4,w/2-4):stud(xx,y+yy,1.8)
# Two analogue gauges and a row of labelled, recessed selector switches.
for y in (-23,23):
    box(-18,y,3.8,24,36,4,3)
    box(-18,y,6,22,34,.5,2)
    plate(-18,y,6.32,31,20,27 if y<0 else 29)
for y,tile in zip((-35,-21,-7,7,21,35),(35,43,33,34,36,44)):
    box(11,y,2.1,16,11,1,2)
    box(11,y,2.7,14,9,.5,3)
    box(11,y,3.3,11,6.8,1.3,1)
    box(9 if y<0 else 14,y,4.5,4,6.3,1.7,6 if y>0 else 4)
    plate(24,y,1.92,12,5,tile)
    bezel(-1,y,1.8,2.1,18 if y in (-7,35) else 19)
# Mushroom stop, wire guards and spring-loaded travel lever.
plate(-23,78,1.92,42,12,37)
rod((6,78,1.8),(6,78,4.8),15,5,16)
rod((6,78,4.8),(6,78,10.5),6,3,12)
rod((6,78,10.5),(6,78,16),11,16,16,10)
for y in (58,98):
    kit.wire([(-10,y,1.8),(-10,y,12),(18,y,12),(18,y,1.8)],1.35,2)
plate(-24,-78,1.92,45,11,32)
box(6,-80,2.4,35,11,1.4,3)
for x in (-6,0,6,12,18):
    box(x,-70,2,1.1,6,.35,6)
rod((7,-80,2.8),(-1,-80,22),1.9,2,10)
rod((-1,-88,22),(-1,-72,22),4.4,3,12)
bezel(-10,-59,1.8,4,18)
bezel(9,-59,1.8,4,17)
plate(28,-80,1.91,23,6,39)
tilt=base=0
finish('HoistDesk',(0,0,0))

# Old telephone. Inlaid number keys, line buttons and a retained paper strip.
box(0,0,.8,28,33,1.6,3)
box(0,0,3.2,31,36,3.5,12)
box(-8,0,6.6,15,34,5.1,0)
tilt,base=12,9.2
box(0,0,-2.25,32,36,4.5,0)
box(5,-3,.4,17.4,15,.8,3)
for i in range(12):
    x,y=-1+4*(i//3),1.5-4.5*(i%3)
    box(x,y,1.55,3.3,3.8,1.65,6)
    plate(x,y,2.43,3.25,2.8,48+i)
for x in (0,5,10):
    box(x,-14,.7,3.4,5,1.5,3)
    box(x,-14,1.7,2.9,4.4,1.1,16 if x==0 else 2)
plate(6.7,11,.12,10,5,40)
bezel(.8,11,.1,1.4,17)
for x in (-14,14):
    for y in (-16,16):stud(x,y,.15,.47)
tilt=base=0
# Paired curved saddles, flared receiver cups, inset perforated ear plates.
for y in (-12,12):
    box(-10,y,12,10.2,9,4,1)
    for x in (-14,-6):box(x,y,14,2,8,5,0)
    rod((-10,y,14),(-10,y,19),5.4,3,12,5)
    rod((-10,y,19),(-10,y,21.5),5,12,12,4.3)
    for j in range(6):
        rod((-4.75,y+(j-2.5)*.8,16),(-4.75,y+(j-2.5)*.8,18),.19,1,5)
kit.wire([(-10,-12,19),(-10,-8,22),(-10,-5,22.7),(-10,6,22.7),
          (-10,9,22),(-10,12,19)],2.8,1)
# Separate six-sided spans keep the cord faceted and readable up close.
coil=[(-10,16.3,18),(-10,19,17),(-10,20,14)]
for i in range(81):
    theta=i*math.tau/8
    coil.append((-9+i*.215,20+1.03*math.sin(theta),13-i*.119+math.cos(theta)))
kit.wire(coil+[(9,19,3.8),(9,17,3.8)],.34,3)
finish('DeskPhone',(135,0,0))

tex=mat.node_tree.nodes.new('ShaderNodeTexImage')
tex.image=bpy.data.images.load(str(out/'T_ShiftDesk.png'))
tex.image.pack()
tex.image.filepath_raw='//T_ShiftDesk.png'
for f in tex.image.packed_files:f.filepath=tex.image.filepath_raw
tex.interpolation='Closest'
mat.node_tree.links.new(tex.outputs['Color'],mat.node_tree.nodes.get('Principled BSDF').inputs['Base Color'])
for screen in bpy.data.screens:
    for area in screen.areas:
        for space in area.spaces:
            if space.type=='FILE_BROWSER' and space.params:
                space.params.directory=b'/'*760
                space.params.directory=b'//'
(out/'ShiftDesk.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf8')
bpy.ops.wm.save_as_mainfile(filepath=str(out/'ShiftDesk.blend'),compress=True)
print('SHIFT DESK BUILT')
