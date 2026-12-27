"""Flatten only the in-memory mesh for UE. Run in background after model.py or on Birch.blend."""
from pathlib import Path
import bpy

folder = Path(__file__).resolve().parent
assert not bpy.data.filepath or Path(bpy.data.filepath).resolve() == folder/'Birch.blend'
assert abs(bpy.context.scene.unit_settings.scale_length-.01)<1.e-6
objects = list(bpy.context.scene.objects)
assert all(o.type=='MESH' and len(o.material_slots)==1 and o.data.uv_layers.active for o in objects)
bpy.ops.object.select_all(action='SELECT')
bpy.context.view_layer.objects.active = objects[0]
bpy.ops.object.join()
obj=bpy.context.object
obj.name=obj.data.name='Birch'
assert len(obj.material_slots)==1
bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
mesh=obj.data
mesh.calc_loop_triangles()
assert len(mesh.loop_triangles)<1900, len(mesh.loop_triangles)
assert min(t.area for t in mesh.loop_triangles)>.002, 'Degenerate triangle'
assert all(.0<=v<=1. for uv in mesh.uv_layers.active.data for v in uv.uv)
for triangle in mesh.loop_triangles:
    a,b,c=(mesh.uv_layers.active.data[i].uv for i in triangle.loops)
    assert abs((b-a).cross(c-a))>1.e-10, 'Degenerate UV triangle'
for j,(lo,hi) in enumerate([(-354.1346,370.482),(-366.0717,365.4098),(-.39066,982.94067)]):
    assert abs(min(p[j] for p in obj.bound_box)-lo)<.05,(j,obj.bound_box[0][:])
    assert abs(max(p[j] for p in obj.bound_box)-hi)<.05,(j,obj.bound_box[6][:])
# Strip Blender image paths from FBX. The editor assigns a single material.
obj.data.materials.clear()
assert 'FINISHED' in bpy.ops.export_scene.fbx(
    filepath=str(folder/'Birch.fbx'),use_selection=True,object_types={'MESH'},
    axis_forward='-Y',axis_up='Z',apply_unit_scale=True,mesh_smooth_type='FACE',
    bake_anim=False,path_mode='STRIP')
if bpy.data.filepath:
    # FBX records ApplicationNativeFile even when there are no external images.
    # Preserve the binary property length and use a local relative document name.
    file=folder/'Birch.fbx'
    ref=bpy.data.filepath.encode()
    data=file.read_bytes().replace(ref,b'Birch.blend'.ljust(len(ref),b'\0'))
    file.write_bytes(data)
print('BIRCH FBX READY',len(objects),'parts',len(mesh.vertices),'vertices',
      len(mesh.loop_triangles),'triangles',tuple(obj.dimensions))
