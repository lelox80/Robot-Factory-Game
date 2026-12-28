"""UE5.9 commandlet. Stage only new ShiftDesk parts. -VerifyShiftDesk is read-only."""
import json
from pathlib import Path
from shutil import copyfile
import unreal as u

root=Path(__file__).resolve().parents[1]
assert Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve().parent==root
kit='/Game/Kits/ShiftDesk'
source=root/'AssetKits/ShiftDesk'
stage=root/'ProductionContinues/Saved/ShiftDesk'
verify='-verifyshiftdesk' in u.SystemLibrary.get_command_line().lower()
assets=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
lib=u.MaterialEditingLibrary
mp=u.MaterialProperty


def props(obj,**kwargs):
    for k,v in kwargs.items():
        obj.set_editor_property(k,v)
    return obj


def ingest(key,suffix):
    path=kit+'/'+key
    if not verify:
        stage.mkdir(exist_ok=True,parents=True)
        file=stage/(key+suffix)
        copyfile(source/file.name,file)
        task=props(u.AssetImportTask(),filename=str(file),destination_path=kit,
                   destination_name=key,automated=True,save=False,
                   replace_existing=True,replace_existing_settings=True)
        if suffix=='.png':
            task.factory=u.TextureFactory()
        else:
            opt=props(u.FbxImportUI(),automated_import_should_detect_type=False,
                      mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,import_mesh=True,
                      import_as_skeletal=False,import_materials=False,import_textures=False)
            props(opt.static_mesh_import_data,combine_meshes=True,auto_generate_collision=False,
                  generate_lightmap_u_vs=False)
            task.options=opt
        tools.import_asset_tasks([task])
        assert any(str(x).split('.')[0]==path for x in task.imported_object_paths),path
    asset=assets.load_asset(path)
    assert asset,path
    return asset


paint=ingest('T_ShiftDesk','.png')
glass=ingest('T_ShiftGlass','.png')
name=kit+'/M_ShiftDesk'
mat=assets.load_asset(name) if assets.does_asset_exist(name) else (
    None if verify else tools.create_asset('M_ShiftDesk',kit,u.Material,u.MaterialFactoryNew()))
assert isinstance(mat,u.Material)
if not verify:
    props(paint,srgb=True,filter=u.TextureFilter.TF_NEAREST,
          compression_settings=u.TextureCompressionSettings.TC_DEFAULT)
    props(glass,srgb=False,filter=u.TextureFilter.TF_NEAREST,
          compression_settings=u.TextureCompressionSettings.TC_MASKS)
    mat.modify()
    lib.delete_all_material_expressions(mat)
    lib.set_base_material_usage(mat,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES,True)

    def node(kind,x,y,**kwargs):
        return props(lib.create_material_expression(mat,getattr(u,'MaterialExpression'+kind),x,y),**kwargs)

    colour=node('TextureSample',-960,-240,texture=paint)
    intensity=node('TextureSample',-960,130,texture=glass,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)
    gain=node('Multiply',-560,330,const_b=2.1)
    light=node('Multiply',-300,125)
    assert lib.connect_material_expressions(intensity,'R',gain,'A')
    assert lib.connect_material_expressions(gain,'',light,'A')
    assert lib.connect_material_expressions(colour,'RGB',light,'B')
    assert lib.connect_material_property(colour,'RGB',mp.MP_BASE_COLOR)
    assert lib.connect_material_property(light,'',mp.MP_EMISSIVE_COLOR)
    assert lib.connect_material_property(node('Constant',-440,-120,r=.72),'',mp.MP_ROUGHNESS)
    for obj in [paint,glass,mat]:
        assert assets.save_loaded_asset(obj,False)
for prop in (mp.MP_BASE_COLOR,mp.MP_EMISSIVE_COLOR,mp.MP_ROUGHNESS):
    assert lib.get_material_property_input_node(mat,prop)
parts=json.loads((source/'ShiftDesk.json').read_text(encoding='utf8'))
assert set(parts)=={'HoistDesk','DeskPhone'}
for key,info in parts.items():
    mesh=ingest(key,'.fbx')
    bounds=mesh.get_bounds()
    values=[getattr(vec,k) for vec in (bounds.origin,bounds.box_extent) for k in 'xyz']
    expected=info['center']+[dim/2 for dim in info['size']]
    assert max(abs(a-b) for a,b in zip(values,expected))<.1,(key,values,expected)
    boxes=mesh.get_editor_property('body_setup').get_editor_property('agg_geom').get_editor_property('box_elems')
    assert len(boxes)==1 and len(mesh.get_editor_property('static_materials'))==1,key
    if not verify:
        mesh.set_material(0,mat)
        assert assets.save_loaded_asset(mesh,False)
    assert mesh.get_material(0)==mat,key
    u.log('SHIFT DESK '+key+' '+str(values))
u.log('SHIFT DESK PASSED 2 props, 2 collision boxes and illuminated Umber Q84 dials')
