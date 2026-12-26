"""Optional private studio views of the editable kit. Pass -- OUTPUT_DIRECTORY."""
from pathlib import Path
import sys
import bpy
from mathutils import Vector

dest=Path(sys.argv[sys.argv.index('--')+1]).resolve()
assert dest.is_dir()
scene=bpy.context.scene
scene.render.engine='CYCLES'
scene.cycles.samples=6
scene.cycles.max_bounces=3
scene.cycles.use_denoising=True
scene.render.resolution_x=1440
scene.render.resolution_y=870
scene.render.resolution_percentage=100
scene.render.image_settings.file_format='PNG'
scene.world=bpy.data.worlds.new('Overcast')
scene.world.color=(.32,.37,.45)
scene.view_settings.view_transform='AgX'
scene.view_settings.look='AgX - Medium High Contrast'
bpy.ops.mesh.primitive_plane_add(size=20000, location=(0,0,-.8))
floor=bpy.context.object
mat=bpy.data.materials.new('Floor')
mat.diffuse_color=(.073,.081,.097,1)
mat.roughness=.53
floor.data.materials.append(mat)
def aim(o,pos):
    o.rotation_euler=(Vector(pos)-o.location).to_track_quat('-Z','Y').to_euler()
for pos,size,height,power,color in [
        ((290,-370,540),630,175,4700000,(1,.91,.80)),
        ((-190,245,325),510,110,4000000,(.7,.85,1)),
        ((-470,-90,210),270,70,1300000,(.92,.87,.82))]:
    bpy.ops.object.light_add(type='AREA',location=pos)
    lamp=bpy.context.object
    lamp.data.energy=power
    lamp.data.shape='RECTANGLE'
    lamp.data.size=size
    lamp.data.size_y=height
    lamp.data.color=color
    aim(lamp,(0,0,60))
bpy.ops.object.camera_add()
cam=scene.camera=bpy.context.object
cam.data.clip_end=16000
cam.data.lens=57
for name,pos in [('Front',(555,-643,260)),('Rear',(-518,680,231))]:
    cam.location=pos
    aim(cam,(5 if name=='Front' else -17,0,76))
    scene.render.filepath=str(dest/('Estate-'+name+'.png'))
    bpy.ops.render.render(write_still=True)
