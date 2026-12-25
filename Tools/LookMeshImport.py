"""UE 5.9 commandlet for the matching Gate 03 meshes.

Only replaces mesh assets referenced by the existing actors. Verify the bounds,
slot count and the gate travel clearance before saving. Keep original IDs.
"""
from pathlib import Path
import unreal as u
root = Path(__file__).resolve().parents[1]
assert (root/'ProductionContinues'/'ProductionContinues.uproject').is_file()
assert Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve().parent == root
data = root/'AssetKits'/'Weathered'
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
def props(o,**kw):
    for k,v in kw.items():
        o.set_editor_property(k,v)
    return o

groups = {
  '/Game/Arrival/Works/': ['Gate','Portal','StaffDoor','Fence','Bridge','Staff','Crown','Bay','Shell','Stack','Tower','Cyclones'],
  '/Game/Kits/ServiceAccess/': ['Rail200','Press','Slab600','Roller300','Wall600','Column600','Manifold600','BayHatch','ServiceFacade'],
  '/Game/Kits/Stamping/': ['Gantry200','GantryEnd','StampFrame','TrackBase300','Riser600']
}
def bounds(mesh):
    b = mesh.get_bounds()
    return [getattr(p,k) for p in (b.origin,b.box_extent) for k in ('x','y','z')]

def updated(path):
    dest, name = path.rsplit('/',1)
    old = assets.load_asset(path)
    assert old, path
    original = bounds(old)
    slots = old.get_editor_property('static_materials')
    assert len(slots)==1,path
    mat = old.get_material(0)
    assert mat, path
    file = data/(name+'.fbx')
    assert file.is_file()
    task=props(u.AssetImportTask(),filename=str(file), destination_path=dest,
               destination_name=name, automated=True, save=False,
               replace_existing=True, replace_existing_settings=True)
    opt = props(u.FbxImportUI(),automated_import_should_detect_type=False,
                mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH, import_mesh=True,
                import_materials=False,import_textures=False,import_as_skeletal=False)
    props(opt.static_mesh_import_data,combine_meshes=True,auto_generate_collision=False,generate_lightmap_u_vs=False)
    task.options=opt
    tools.import_asset_tasks([task])
    mesh=assets.load_asset(path)
    paths = task.get_editor_property('imported_object_paths')
    assert mesh and paths and any(str(x).split('.')[0]==path for x in paths), (path,paths)
    result = bounds(mesh)
    u.log('LOOK MESH '+name+' was '+str(original)+' now '+str(result))
    assert max(abs(a-b) for a,b in zip(original,result)) < 18.0, path
    if name=='Gate':
        assert abs(result[1])<.1 and abs(result[4]-178)<.1
        assert 377-result[4] > 170
    assert len(mesh.get_editor_property('static_materials'))==1
    mesh.set_material(0,mat)
    return mesh

if '-lookportal' in u.SystemLibrary.get_command_line().lower():
    meshes=[updated('/Game/Arrival/Works/Portal')]
else:
    selected=None
    if '-changeduv' in u.SystemLibrary.get_command_line().lower():
        selected=set((root/'ChangedUV.txt').read_text().splitlines())
        assert selected and selected.issubset({name for names in groups.values() for name in names})
    meshes=[updated(dest+name) for dest,names in groups.items() for name in names if selected is None or name in selected]
    import runpy
    runpy.run_path(str(root/'Tools'/'LookImport.py'))
for mesh in meshes:
    assert assets.save_loaded_asset(mesh,False)
u.log('LOOK MESHES READY '+str(len(meshes)))
