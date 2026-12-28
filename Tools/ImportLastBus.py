"""Two printed faces and the optional private mono loop for the staff room."""
from pathlib import Path
import os
import unreal as u
root=Path(__file__).resolve().parents[1]
assert Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()==root/'ProductionContinues'
lib=u.EditorAssetLibrary
edit=u.MaterialEditingLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
verify='-verifylastbus' in u.SystemLibrary.get_command_line().lower()
kit='/Game/Kits/LastBus'


def put(path,dest):
    if not verify:
        task=u.AssetImportTask()
        for key,value in dict(filename=str(path),destination_path=dest,replace_existing=True,
                               automated=True,save=False).items():
            task.set_editor_property(key,value)
        if path.suffix=='.png':
            task.factory=u.TextureFactory()
        tools.import_asset_tasks([task])
        assert task.imported_object_paths,path.name
    return lib.load_asset(dest+'/'+path.stem)


for key,size in [('Notice',(640,768)),('Dial',(512,256))]:
    t=put(root/'AssetKits'/'LastBus'/('T_'+key+'.png'),kit)
    name='M_'+key
    m=lib.load_asset(kit+'/'+name) if lib.does_asset_exist(kit+'/'+name) else None
    if not verify:
        t.set_editor_property('never_stream',True)
        t.set_editor_property('mip_gen_settings',u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        t.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_EDITOR_ICON)
        assert lib.save_loaded_asset(t,False)
        if not m:
            m=tools.create_asset(name,kit,u.Material,u.MaterialFactoryNew())
        edit.delete_all_material_expressions(m)
        tex=edit.create_material_expression(m,u.MaterialExpressionTextureSample,-510,0)
        tex.set_editor_property('texture',t)
        tex.set_editor_property('sampler_type',u.MaterialSamplerType.SAMPLERTYPE_COLOR)
        lift=edit.create_material_expression(m,u.MaterialExpressionMultiply,-265,150)
        lift.set_editor_property('const_b',.082 if key=='Notice' else .034)
        assert edit.connect_material_expressions(tex,'RGB',lift,'A')
        assert edit.connect_material_property(tex,'RGB',u.MaterialProperty.MP_BASE_COLOR)
        assert edit.connect_material_property(lift,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
        assert not edit.recompile_material(m)
        assert lib.save_loaded_asset(m,False)
    assert (t.blueprint_get_size_x(),t.blueprint_get_size_y())==size
    assert edit.get_material_property_input_node(m,u.MaterialProperty.MP_BASE_COLOR)
folder=os.environ.get('LAST_BUS_AUDIO')
if folder:
    wave=put(Path(folder)/'A_Radio.wav','/Game/Kits/OpeningAudio')
    if not verify:
        wave.set_editor_property('looping',True)
        assert lib.save_loaded_asset(wave,False)
    assert wave.get_editor_property('looping') and wave.get_editor_property('duration')>10
    u.log('LAST BUS RADIO PASSED')
u.log('LAST BUS PASSED')
