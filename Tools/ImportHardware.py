"""Import the three opaque door surfaces. -VerifyHardware only reads saved assets."""
from pathlib import Path
from shutil import copyfile
import unreal as u

root=Path(__file__).resolve().parents[1]
project=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert project == root/'ProductionContinues'
kit='/Game/Kits/Hardware'
command=u.SystemLibrary.get_command_line().lower()
verify='-verifyhardware' in command
assets=u.EditorAssetLibrary
edit=u.MaterialEditingLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
mp=u.MaterialProperty


def props(obj,**fields):
    for key,value in fields.items():
        obj.set_editor_property(key,value)
    return obj


def finish(key,size,metal,rough):
    path=kit+'/T_'+key
    if not verify:
        file=project/'Saved'/'Hardware'/('T_'+key+'.png')
        file.parent.mkdir(exist_ok=True,parents=True)
        copyfile(root/'AssetKits'/'Hardware'/file.name,file)
        task=props(u.AssetImportTask(),filename=str(file),destination_path=kit,
                   destination_name=file.stem,automated=True,save=False,
                   replace_existing=True,replace_existing_settings=True)
        task.factory=u.TextureFactory()
        tools.import_asset_tasks([task])
        assert any(str(x).split('.')[0]==path for x in task.imported_object_paths),path
    t=assets.load_asset(path)
    assert t,path
    if not verify:
        props(t,srgb=True,filter=u.TextureFilter.TF_NEAREST,
              compression_settings=u.TextureCompressionSettings.TC_DEFAULT)
        assert assets.save_loaded_asset(t,False)
    # The render resource can still be a placeholder immediately after load.
    # UTexture2D publishes its saved GetImportedSize() as the Dimensions tag.
    if verify:
        dims=assets.get_tag_values(path)['Dimensions']
        assert dims==f'{size}x{size}',(path,dims)
    else:
        assert (t.blueprint_get_size_x(),t.blueprint_get_size_y())==(size,size),path
    assert t.get_editor_property('filter')==u.TextureFilter.TF_NEAREST and t.get_editor_property('srgb')

    name='M_'+key
    path=kit+'/'+name
    m=assets.load_asset(path) if assets.does_asset_exist(path) else (
        None if verify else tools.create_asset(name,kit,u.Material,u.MaterialFactoryNew()))
    assert isinstance(m,u.Material),path
    if not verify:
        m.modify()
        edit.delete_all_material_expressions(m)
        edit.set_base_material_usage(m,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES,True)
        rgb=props(edit.create_material_expression(m,u.MaterialExpressionTextureSample,-510,0),texture=t)
        assert edit.connect_material_property(rgb,'RGB',mp.MP_BASE_COLOR)
        for y,prop,value in ((260,mp.MP_METALLIC,metal),(370,mp.MP_ROUGHNESS,rough)):
            node=props(edit.create_material_expression(m,u.MaterialExpressionConstant,-270,y),r=value)
            assert edit.connect_material_property(node,'',prop)
        if '-nullrhi' not in command:
            errors=edit.recompile_material(m)
            assert not errors,errors
        assert assets.save_loaded_asset(m,False)
    assert m.get_editor_property('used_with_instanced_static_meshes'),path
    for prop in (mp.MP_BASE_COLOR,mp.MP_METALLIC,mp.MP_ROUGHNESS):
        assert edit.get_material_property_input_node(m,prop),path
    u.log('HARDWARE READY '+path)


finish('Jamb',128,.18,.62)
finish('Leaf',256,.12,.67)
finish('Lever',64,.42,.37)
u.log('HARDWARE VERIFY PASSED' if verify else 'HARDWARE IMPORT PASSED')
