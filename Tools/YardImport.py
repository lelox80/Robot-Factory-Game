"""UE 5.9 Python commandlet. Use -YardQ84Only to refresh only the JPEG study."""
from pathlib import Path
import shutil
import unreal as u

root = Path(__file__).resolve().parents[1]
assert Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve().parent == root
assets, lib = u.EditorAssetLibrary, u.MaterialEditingLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
folder = '/Game/Kits/Weathered'
param = 'Yard albedo'


def props(ob, **attrs):
    for k, val in attrs.items():
        ob.set_editor_property(k, val)
    return ob


stage = root / 'ProductionContinues' / 'Saved' / 'Yard'
stage.mkdir(exist_ok=True, parents=True)
q84_only = '-yardq84only' in u.SystemLibrary.get_command_line().lower()
names = ('T_YardUmberQ84',) if q84_only else ('T_YardLime', 'T_YardUmber', 'T_YardSoot', 'T_YardUmberQ84')
for name in names:
    src = stage / (name + '.png')
    shutil.copyfile(root / 'AssetKits' / 'Weathered' / src.name, src)
    job = props(u.AssetImportTask(), filename=str(src), destination_path=folder,
                destination_name=name, automated=True, save=False,
                replace_existing=True, replace_existing_settings=True)
    job.factory = u.TextureFactory()
    tools.import_asset_tasks([job])
    assert any(str(path).split('.')[0] == folder + '/' + name for path in job.imported_object_paths), name
    tex = assets.load_asset(folder + '/' + name)
    assert tex and tex.blueprint_get_size_x() == 2048 and tex.blueprint_get_size_y() == 1024
    props(tex, compression_settings=u.TextureCompressionSettings.TC_DEFAULT,
          srgb=True, filter=u.TextureFilter.TF_NEAREST)
    assert assets.save_loaded_asset(tex, False)
    u.log('YARD IMPORT ' + tex.get_name())

for suffix in (() if q84_only else ('Yard', 'Paint', 'Paving', 'Water')):
    mat = assets.load_asset('/Game/Arrival/Works/M_' + suffix)
    sample = lib.get_material_property_input_node(mat, u.MaterialProperty.MP_BASE_COLOR)
    assert isinstance(sample, u.MaterialExpressionTextureSample), suffix
    tex = sample.get_editor_property('texture')
    assert tex and tex.get_name() == 'T_Chalk', (suffix, tex)
    if param in map(str, lib.get_texture_parameter_names(mat)):
        continue
    mat.modify()
    sample.modify()
    source = props(lib.create_material_expression(mat, u.MaterialExpressionTextureObjectParameter, -1350, -440),
                   texture=tex, parameter_name=param, sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR)
    assert lib.connect_material_expressions(source, '', sample, 'Tex'), suffix
    assert assets.save_loaded_asset(mat, False)
    assert param in map(str, lib.get_texture_parameter_names(mat)), suffix

u.log('YARD FINISHES READY')
