"""Build standalone locker assets with placement sockets. Never save a world."""
import json
from pathlib import Path
import unreal as u

root=Path(__file__).parent
folder='/Game/Kits/StaffStorage'
assets=u.EditorAssetLibrary
source=assets.load_asset('/Game/Arrival/Works/Changing')
hinges=json.loads((root/'hinges.json').read_text())
for name in ['StaffInterior']+sorted(set(key.rsplit('_',1)[0] for key in hinges)):
    task=u.AssetImportTask()
    task.filename=str(root/(name+'.fbx'))
    task.destination_path=folder
    task.destination_name=name
    task.automated=True
    task.replace_existing=True
    opts=u.FbxImportUI()
    opts.set_editor_property('automated_import_should_detect_type',False)
    opts.set_editor_property('mesh_type_to_import',u.FBXImportType.FBXIT_STATIC_MESH)
    for key in ['import_materials','import_textures','import_as_skeletal']:
        opts.set_editor_property(key,False)
    opts.static_mesh_import_data.set_editor_property('combine_meshes',True)
    opts.static_mesh_import_data.set_editor_property('auto_generate_collision',False)
    opts.static_mesh_import_data.set_editor_property('generate_lightmap_u_vs',False)
    task.options=opts
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    mesh=assets.load_asset(folder+'/'+name)
    assert mesh and task.imported_object_paths
    mesh.set_material(0,source.get_material(0))
    if name=='StaffInterior':
        for key,pos in hinges.items():
            sock=mesh.find_socket(key) or u.StaticMeshSocket(outer=mesh)
            sock.set_editor_property('socket_name',key)
            sock.set_editor_property('relative_location',u.Vector(*pos))
            sock.set_editor_property('relative_rotation',u.Rotator(yaw=180))
            if not mesh.find_socket(key):
                mesh.add_socket(sock)
        u.log('ROOM SIZE '+str(mesh.get_bounding_box())+' original '+str(source.get_bounding_box()))
    assert assets.save_loaded_asset(mesh,False)
    u.log('KIT IMPORTED '+name)
