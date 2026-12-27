"""UE 5.9 Python commandlet for the accepted Gate 03 exterior finish.

Run GateAtlas.ps1 first. Use -VerifyGateFinish to check saved assets without
importing or saving. No actor, map or global material edits are required.
"""
from pathlib import Path
import unreal as u

root = Path(__file__).resolve().parents[1]
project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert project.parent == root
assets, lib = u.EditorAssetLibrary, u.MaterialEditingLibrary
verify = '-verifygatefinish' in u.SystemLibrary.get_command_line().lower()
name = 'T_GateUmberQ84'
folder = '/Game/Kits/Weathered'
key = 'Yard albedo'
bindings = []
for suffix in ('Yard', 'Paving', 'Water'):
    material = assets.load_asset('/Game/Arrival/Works/M_' + suffix)
    instance = assets.load_asset('/Game/Kits/Storm/MI_Storm_' + suffix)
    assert instance and material and instance.get_editor_property('parent') == material, suffix
    assert key in map(str, lib.get_texture_parameter_names(instance)), suffix
    bindings.append((instance, lib.get_material_instance_scalar_parameter_value(instance, 'Ambient tint')))

if not verify:
    src = project / 'Saved' / 'Yard' / (name + '.png')
    assert src.is_file(), 'Run Tools/GateAtlas.ps1 first'
    job = u.AssetImportTask()
    for prop, value in dict(filename=str(src), destination_path=folder, destination_name=name,
                            automated=True, save=False, replace_existing=True,
                            replace_existing_settings=True).items():
        job.set_editor_property(prop, value)
    job.factory = u.TextureFactory()
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([job])
    assert any(str(path).split('.')[0] == folder + '/' + name for path in job.imported_object_paths)

atlas = assets.load_asset(folder + '/' + name)
assert atlas and (atlas.blueprint_get_size_x(), atlas.blueprint_get_size_y()) == (2048, 1024)
settings = dict(srgb=True, filter=u.TextureFilter.TF_NEAREST,
                compression_settings=u.TextureCompressionSettings.TC_DEFAULT)
if not verify:
    for prop, value in settings.items():
        atlas.set_editor_property(prop, value)
    assert assets.save_loaded_asset(atlas, False)
for prop, value in settings.items():
    assert atlas.get_editor_property(prop) == value, prop

for instance, ambient in bindings:
    if not verify and lib.get_material_instance_texture_parameter_value(instance, key) != atlas:
        instance.modify()
        assert lib.set_material_instance_texture_parameter_value(instance, key, atlas)
        lib.update_material_instance(instance)
        assert assets.save_loaded_asset(instance, False)
    assert lib.get_material_instance_texture_parameter_value(instance, key) == atlas
    assert lib.get_material_instance_scalar_parameter_value(instance, 'Ambient tint') == ambient
    u.log('Gate finish: %s -> %s, ambient %s' % (instance.get_name(), name, ambient))
u.log('GATE FINISH PASSED')
