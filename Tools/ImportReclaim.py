"""Import the yard surface kit in UE 5.9. -VerifyReclaim reads saved data only."""
from pathlib import Path
from shutil import copyfile
import unreal as u

ROOT=Path(__file__).resolve().parents[1]
PROJECT=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert PROJECT == ROOT/'ProductionContinues'
SOURCE=ROOT/'AssetKits'/'Reclaim'
STAGE=PROJECT/'Saved'/'Reclaim'
KIT='/Game/Kits/Reclaim'
COMMAND=u.SystemLibrary.get_command_line().lower()
VERIFY='-verifyreclaim' in COMMAND
assets=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
lib=u.MaterialEditingLibrary
mp=u.MaterialProperty


def props(obj,**fields):
    for key,value in fields.items():
        obj.set_editor_property(key,value)
    return obj


def texture(name,mask):
    path=KIT+'/'+name
    if not VERIFY:
        STAGE.mkdir(exist_ok=True,parents=True)
        file=STAGE/(name+'.png')
        copyfile(SOURCE/file.name,file)
        task=props(u.AssetImportTask(),filename=str(file),destination_path=KIT,
                   destination_name=name,automated=True,save=False,
                   replace_existing=True,replace_existing_settings=True)
        task.factory=u.TextureFactory()
        tools.import_asset_tasks([task])
        assert any(str(x).split('.')[0]==path for x in task.imported_object_paths),path
    t=assets.load_asset(path)
    assert t,path
    if not VERIFY:
        props(t,srgb=True,filter=u.TextureFilter.TF_NEAREST,
              compression_settings=u.TextureCompressionSettings.TC_DEFAULT)
        if mask:
            props(t,compression_no_alpha=False,do_scale_mips_for_alpha_coverage=True,
                  alpha_coverage_thresholds=u.Vector4(0.,0.,0.,.39),
                  address_x=u.TextureAddress.TA_CLAMP,address_y=u.TextureAddress.TA_CLAMP)
        assert assets.save_loaded_asset(t,False)
    assert (t.blueprint_get_size_x(),t.blueprint_get_size_y())==(256,128 if name=='T_Army' else 256),path
    assert t.get_editor_property('filter')==u.TextureFilter.TF_NEAREST and t.get_editor_property('srgb')
    return t


def surface(key,mask,ambient,rough):
    t=texture('T_'+key,mask)
    name='M_'+key
    path=KIT+'/'+name
    m=assets.load_asset(path) if assets.does_asset_exist(path) else (
        None if VERIFY else tools.create_asset(name,KIT,u.Material,u.MaterialFactoryNew()))
    assert isinstance(m,u.Material),path
    blend=u.BlendMode.BLEND_MASKED if mask else u.BlendMode.BLEND_OPAQUE
    if not VERIFY:
        m.modify()
        lib.delete_all_material_expressions(m)
        lib.set_base_material_usage(m,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES,True)
        props(m,two_sided=mask,blend_mode=blend,opacity_mask_clip_value=.39)

        def node(kind,x,y,**kwargs):
            return props(lib.create_material_expression(m,getattr(u,'MaterialExpression'+kind),x,y),**kwargs)
        rgb=node('TextureSample',-720,-30,texture=t)
        if mask:
            assert lib.connect_material_property(rgb,'A',mp.MP_OPACITY_MASK)
        assert lib.connect_material_property(rgb,'RGB',mp.MP_BASE_COLOR)
        assert lib.connect_material_property(node('Constant',-280,335,r=rough),'',mp.MP_ROUGHNESS)
        lift=node('Multiply',-320,133,const_b=ambient)
        assert lib.connect_material_expressions(rgb,'RGB',lift,'A')
        assert lib.connect_material_property(lift,'',mp.MP_EMISSIVE_COLOR)
        if '-nullrhi' not in COMMAND:
            errors=lib.recompile_material(m)
            assert not errors,errors
        assert assets.save_loaded_asset(m,False)
    assert m.get_editor_property('two_sided')==mask
    assert m.get_editor_property('blend_mode')==blend
    assert lib.get_material_property_input_node(m,mp.MP_BASE_COLOR)
    assert lib.get_material_property_input_node(m,mp.MP_EMISSIVE_COLOR)
    if mask:
        assert lib.get_material_property_input_node(m,mp.MP_OPACITY_MASK)
    u.log('RECLAIM READY '+path)


for args in (('Weed',True,.043,.74),('Sedge',True,.044,.76),
             ('Ivy',True,.046,.68),('Moss',True,.034,.81),
             ('Glass',True,.034,.23),('Drab',False,.021,.78),
             ('Scale',False,.021,.74),('Patina',False,.028,.59),
             ('Army',False,.072,.67)):
    surface(*args)
u.log('RECLAIM VERIFY PASSED' if VERIFY else 'RECLAIM IMPORT PASSED')
