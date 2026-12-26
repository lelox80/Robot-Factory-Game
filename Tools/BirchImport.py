"""UE 5.9 -run=pythonscript. In-place single-slot birch, no map writes.

Map owner sets M_Birch on slot 0 of each existing Birch component.
"""
from pathlib import Path
from shutil import copyfile
import unreal as u

ROOT = Path(__file__).resolve().parents[1]
assert Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()==ROOT/'ProductionContinues'
SOURCE=ROOT/'AssetKits'/'Birch'
STAGING=ROOT/'ProductionContinues'/'Saved'/'Birch'
STAGING.mkdir(exist_ok=True,parents=True)
KIT='/Game/Kits/Birch'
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


original=assets.load_asset(WORKS+'/Birch')
before,shapes=bounds(original),collision_count(original)
assert len(original.get_editor_property('static_materials'))==1
mesh=ingest('Birch',WORKS,'.fbx')
after=bounds(mesh)
u.log('BIRCH BOUNDS '+str((before,after,shapes)))
assert max(abs(a-b) for a,b in zip(before,after))<.1
assert collision_count(mesh)==shapes
assert len(mesh.get_editor_property('static_materials'))==1

# Native pixels at the silhouette, preserve leaf area as the mip chain shrinks.
cut=.405
atlas=props(ingest('T_Birch',KIT,'.png'),srgb=True,filter=u.TextureFilter.TF_NEAREST,
            compression_no_alpha=False,do_scale_mips_for_alpha_coverage=True,
            alpha_coverage_thresholds=u.Vector4(0.,0.,0.,cut))
assert atlas.blueprint_get_size_x()==512 and atlas.blueprint_get_size_y()==512
path=KIT+'/M_Birch'
m=assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(
    'M_Birch',KIT,u.Material,u.MaterialFactoryNew())
assert isinstance(m,u.Material)
m.modify()
lib.delete_all_material_expressions(m)
props(m,two_sided=True,blend_mode=u.BlendMode.BLEND_MASKED,opacity_mask_clip_value=cut)


def node(kind,x,y,**kwargs):
    return props(lib.create_material_expression(m,getattr(u,'MaterialExpression'+kind),x,y),**kwargs)


def output(source,out,prop):
    assert lib.connect_material_property(source,out,getattr(u.MaterialProperty,'MP_'+prop)),prop


color=node('TextureSample',-760,-130,texture=atlas)
fill=node('ScalarParameter',-740,305,parameter_name='Ambient tint',default_value=.092)
lift=node('Multiply',-320,150)
rough=node('Constant',-280,450,r=.79)
assert lib.connect_material_expressions(color,'RGB',lift,'A')
assert lib.connect_material_expressions(fill,'',lift,'B')
output(color,'RGB','BASE_COLOR')
output(color,'A','OPACITY_MASK')
output(lift,'','EMISSIVE_COLOR')
output(rough,'','ROUGHNESS')
mesh.set_material(0,m)
for obj in (atlas,m,mesh):
    assert assets.save_loaded_asset(obj,False),obj.get_path_name()
u.log('BIRCH IMPORT PASSED · bounds, collision counts, masked two-sided material, alpha coverage')
