"""UE5.9 commandlet. Stage only new Horizon parts. -VerifyHorizon is read-only."""
import json
from pathlib import Path
from shutil import copyfile
import unreal as u

root=Path(__file__).resolve().parents[1]
assert Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve().parent==root
kit='/Game/Kits/Horizon'
source=root/'AssetKits/Horizon'
stage=root/'ProductionContinues/Saved/Horizon'
verify='-verifyhorizon' in u.SystemLibrary.get_command_line().lower()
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

def surface(key,tint=None,ambient=.0,rough=.8):
    name='M_'+key
    path=kit+'/'+name
    m=assets.load_asset(path) if assets.does_asset_exist(path) else (
        None if verify else tools.create_asset(name,kit,u.Material,u.MaterialFactoryNew()))
    assert isinstance(m,u.Material),path
    masked=key=='Fir'
    atlas=None if tint else ingest('T_'+key,'.png')
    lit=tint is None or key=='Coal'
    if not verify:
        m.modify()
        lib.delete_all_material_expressions(m)
        lib.set_base_material_usage(m,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES,True)
        def node(kind,x,y,**kwargs):
            return props(lib.create_material_expression(m,getattr(u,'MaterialExpression'+kind),x,y),**kwargs)
        if atlas:
            props(atlas,srgb=True,filter=u.TextureFilter.TF_NEAREST,
                  compression_settings=u.TextureCompressionSettings.TC_DEFAULT)
            if masked:
                props(atlas,compression_no_alpha=False,do_scale_mips_for_alpha_coverage=True,
                      alpha_coverage_thresholds=u.Vector4(0.,0.,0.,.39))
                props(m,two_sided=True,blend_mode=u.BlendMode.BLEND_MASKED,opacity_mask_clip_value=.39)
            rgb=node('TextureSample',-730,0,texture=atlas)
            pin='RGB'
            if masked:
                assert lib.connect_material_property(rgb,'A',mp.MP_OPACITY_MASK)
            assert assets.save_loaded_asset(atlas,False)
        else:
            rgb=node('Constant3Vector',-690,0,constant=u.LinearColor(*tint,1.))
            pin=''
        if lit:
            assert lib.connect_material_property(rgb,pin,mp.MP_BASE_COLOR)
            assert lib.connect_material_property(node('Constant',-280,335,r=rough),'',mp.MP_ROUGHNESS)
            lift=node('Multiply',-320,133,const_b=ambient)
            assert lib.connect_material_expressions(rgb,pin,lift,'A')
            assert lib.connect_material_property(lift,'',mp.MP_EMISSIVE_COLOR)
        else:
            props(m,shading_model=u.MaterialShadingModel.MSM_UNLIT)
            assert lib.connect_material_property(rgb,pin,mp.MP_EMISSIVE_COLOR)
        assert assets.save_loaded_asset(m,False)
    assert lib.get_material_property_input_node(m,mp.MP_EMISSIVE_COLOR)
    if lit:
        assert lib.get_material_property_input_node(m,mp.MP_BASE_COLOR)
    if masked:
        assert lib.get_material_property_input_node(m,mp.MP_OPACITY_MASK)
        assert m.get_editor_property('two_sided')
    return m


materials={'Fir':surface('Fir',ambient=.074),'Duff':surface('Duff',ambient=.067),
           'Spur':surface('Spur',ambient=.095,rough=.44),
           'Coal':surface('Coal',(.018,.022,.031),ambient=.035),
           'Sodium':surface('Sodium',(.98,.48,.16)),
           'Ice':surface('Ice',(.28,.50,.61)),
           'Signal':surface('Signal',(2.25,.042,.008)),
           'Paint':assets.load_asset('/Game/Kits/Storm/MI_Storm_Yard')}
assert all(materials.values())
parts=json.loads((source/'Horizon.json').read_text(encoding='utf8'))
assert len(parts)==8
for key,info in parts.items():
    mesh=ingest(key,'.fbx')
    bounds=mesh.get_bounds()
    b=info['bounds']
    # Mesh kit coordinates convert from Blender Y to Unreal -Y.
    delta=[b[i+3]-b[i] for i in range(3)]
    expected=[(b[i]+b[i+3])/2*(-1 if i==1 else 1) for i in range(3)]
    actual=[getattr(bounds.origin,k) for k in 'xyz']
    extent=[getattr(bounds.box_extent,k)*2 for k in 'xyz']
    assert max(abs(i-j) for i,j in zip(actual+extent,expected+delta))<.35,(key,actual,expected,extent,delta)
    slots=mesh.get_editor_property('static_materials')
    keys=info['materials']
    assert len(slots)==len(keys),key
    names=[str(s.get_editor_property('material_slot_name')) for s in slots]
    if set(names)==set(keys):
        keys=names
    for i,slot in enumerate(keys):
        if not verify:
            mesh.set_material(i,materials[slot])
        assert mesh.get_material(i)==materials[slot],(key,i)
    if not verify:
        assert assets.save_loaded_asset(mesh,False)
    u.log('HORIZON '+key+' '+str(actual)+' '+str(keys))
u.log('HORIZON KIT PASSED 8 meshes, 7 new materials, 3 textures')
