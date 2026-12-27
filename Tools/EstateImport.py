"""UE 5.9 -run=pythonscript. In-place single-slot estate, no map writes.

Use -EstateMeshOnly for geometry revisions that keep the existing atlases.

T03_Car has a component override. Its map owner must set slot 0 to M_Estate.
The level's climb shapes are independent of this NoCollision visual.
"""
from pathlib import Path
from shutil import copyfile
import unreal as u

ROOT = Path(__file__).resolve().parents[1]
assert Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()==ROOT/'ProductionContinues'
SOURCE=ROOT/'AssetKits'/'Estate'
STAGING=ROOT/'ProductionContinues'/'Saved'/'Estate'
STAGING.mkdir(exist_ok=True,parents=True)
KIT='/Game/Kits/Estate'
WORKS='/Game/Arrival/Works'
assets=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
lib=u.MaterialEditingLibrary


def props(obj,**params):
    for k,v in params.items():
        obj.set_editor_property(k,v)
    return obj


def ingest(name,dest,ext):
    # UE stores import paths under the project relative to each package. Source
    # outside the project would encode the machine's checkout and worktree name.
    file=STAGING/(name+ext)
    path=dest+'/'+name
    copyfile(SOURCE/file.name,file)
    task=props(u.AssetImportTask(),filename=str(file),destination_path=dest,
               destination_name=name,automated=True,save=False,
               replace_existing=True,replace_existing_settings=True)
    if ext=='.fbx':
        opt=props(u.FbxImportUI(),automated_import_should_detect_type=False,
                  mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,
                  import_mesh=True,import_materials=False,import_textures=False,
                  import_as_skeletal=False)
        props(opt.static_mesh_import_data,combine_meshes=True,auto_generate_collision=False,
              generate_lightmap_u_vs=False)
        task.options=opt
    else:
        task.factory=u.TextureFactory()
    tools.import_asset_tasks([task])
    paths=task.get_editor_property('imported_object_paths')
    assert paths and any(str(x).split('.')[0]==path for x in paths),(path,paths)
    result=assets.load_asset(path)
    assert result,path
    return result


def bounds(mesh):
    b=mesh.get_bounds()
    return [getattr(p,k) for p in (b.origin,b.box_extent) for k in 'xyz']


def collision_count(mesh):
    shape=mesh.get_editor_property('body_setup').get_editor_property('agg_geom')
    return tuple(len(shape.get_editor_property(k)) for k in
                 ('box_elems','sphere_elems','sphyl_elems','convex_elems'))


original=assets.load_asset(WORKS+'/Car')
before,shapes=bounds(original),collision_count(original)
assert len(original.get_editor_property('static_materials'))==1
mesh=ingest('Car',WORKS,'.fbx')
after=bounds(mesh)
u.log('ESTATE BOUNDS '+str((before,after,shapes)))
assert max(abs(a-b) for a,b in zip(before,after))<.1
assert collision_count(mesh)==shapes
assert len(mesh.get_editor_property('static_materials'))==1
if '-estatemeshonly' in u.SystemLibrary.get_command_line().lower():
    # Geometry correction with unchanged atlas and material. Keep the existing slot.
    material=assets.load_asset(KIT+'/M_Estate')
    assert material
    mesh.set_material(0,material)
    assert mesh.get_material(0)==material and assets.save_loaded_asset(mesh,False)
    u.log('ESTATE MESH PASSED')
else:
    atlas=props(ingest('T_Estate',KIT,'.png'),srgb=True,filter=u.TextureFilter.TF_NEAREST)
    packed=props(ingest('T_Estate_RME',KIT,'.png'),srgb=False,filter=u.TextureFilter.TF_NEAREST,
                 compression_settings=u.TextureCompressionSettings.TC_MASKS)
    path=KIT+'/M_Estate'
    m=assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(
        'M_Estate',KIT,u.Material,u.MaterialFactoryNew())
    assert isinstance(m,u.Material)
    m.modify()
    lib.delete_all_material_expressions(m)


    def node(kind,x,y,**kwargs):
        return props(lib.create_material_expression(m,getattr(u,'MaterialExpression'+kind),x,y),**kwargs)


    def connect(source,out,target,pin):
        assert lib.connect_material_expressions(source,out,target,pin),pin


    def output(source,out,prop):
        assert lib.connect_material_property(source,out,getattr(u.MaterialProperty,'MP_'+prop)),prop


    color=node('TextureSample',-880,-160,texture=atlas)
    rme=node('TextureSample',-880,250,texture=packed,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)
    # Match the yard paint's local ambient contribution. Extra lift on lens reflectors only.
    fill=node('ScalarParameter',-550,490,parameter_name='Ambient tint',default_value=.0492)
    ambient=node('Add',-320,385)
    lift=node('Multiply',-120,260)
    connect(fill,'',ambient,'A')
    connect(rme,'B',ambient,'B')
    connect(color,'RGB',lift,'A')
    connect(ambient,'',lift,'B')
    output(color,'RGB','BASE_COLOR')
    output(rme,'R','ROUGHNESS')
    output(rme,'G','METALLIC')
    output(lift,'','EMISSIVE_COLOR')
    mesh.set_material(0,m)
    for obj in (atlas,packed,m,mesh):
        assert assets.save_loaded_asset(obj,False),obj.get_path_name()
    u.log('ESTATE IMPORT PASSED · bounds, collision counts and one material slot')
