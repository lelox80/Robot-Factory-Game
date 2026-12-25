"""Update the packed preview in the study copy without exporting any meshes."""
import bpy
from pathlib import Path
from hashlib import sha256
root=Path(__file__).resolve().parents[1]
assert (root/'ProductionContinues'/'ProductionContinues.uproject').is_file()
folder=root/'AssetKits'/'Weathered'
file=folder/'Weathered.blend'
atlas=folder/'T_Chalk.png'
bpy.ops.wm.open_mainfile(filepath=str(file))
def geometry():
    return sorted((obj.name,len(obj.data.vertices),len(obj.data.polygons)) for obj in bpy.context.scene.objects if obj.type=='MESH')
original=geometry()
assert len(original)==26
matches=[img for img in bpy.data.images if img.name.startswith('T_Chalk.png')]
assert len(matches)==1, [img.name for img in bpy.data.images]
previous=matches[0]
current=bpy.data.images.load(str(atlas),check_existing=False)
current.pack()
current.filepath='//T_Chalk.png'
previous.user_remap(current)
assert current.users and not previous.users
bpy.data.images.remove(previous)
current.name='T_Chalk.png'
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(file))
bpy.ops.wm.open_mainfile(filepath=str(file))
packed=bpy.data.images['T_Chalk.png']
assert sha256(packed.packed_file.data).digest()==sha256(atlas.read_bytes()).digest()
assert geometry()==original
print('WEATHERED PREVIEW PASS',len(original),'meshes, packed atlas verified')
