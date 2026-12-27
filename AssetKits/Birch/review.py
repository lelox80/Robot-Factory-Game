"""Private Blender proof, showing cutout in front of a pale overcast sky."""
import sys
from pathlib import Path
import bpy
from mathutils import Vector

dest=Path(sys.argv[sys.argv.index('--')+1]).resolve()
assert dest.is_dir()
scene=bpy.context.scene
scene.render.engine='CYCLES'
scene.cycles.samples=16
scene.cycles.max_bounces=2
scene.cycles.transparent_max_bounces=24
scene.cycles.use_denoising=True
scene.render.resolution_x=960
scene.render.resolution_y=1152
scene.render.resolution_percentage=100
scene.render.image_settings.file_format='PNG'
scene.world=bpy.data.worlds.new('Overcast')
scene.world.use_nodes=True
scene.world.node_tree.nodes.get('Background').inputs[0].default_value=(.48,.57,.64,1)
scene.view_settings.view_transform='AgX'
scene.view_settings.look='AgX - Medium High Contrast'
bpy.ops.mesh.primitive_plane_add(size=20000)
ground=bpy.context.object
mat=bpy.data.materials.new('Ground')
mat.diffuse_color=(.102,.097,.083,1)
ground.data.materials.append(mat)
def aim(o,pos):
    o.rotation_euler=(Vector(pos)-o.location).to_track_quat('-Z','Y').to_euler()
bpy.ops.object.light_add(type='SUN',location=(300,-600,1050))
sun=bpy.context.object
sun.data.energy=2.3
sun.data.angle=.36
sun.data.color=(1,.87,.72)
aim(sun,(0,0,490))
bpy.ops.object.camera_add()
cam=scene.camera=bpy.context.object
cam.data.clip_end=16000
cam.data.lens=53
for name,pos,at in [('Birch',(940,-1420,194),(0,0,481)),('Birch-detail',(-389,-497,381),(-85,-87,507))]:
    cam.location=pos
    aim(cam,at)
    scene.render.filepath=str(dest/(name+'.png'))
    bpy.ops.render.render(write_still=True)
