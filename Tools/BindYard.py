"""UE commandlet. Set the Storm exterior default and one optional prop finish."""
from pathlib import Path
import unreal as u

root = Path(__file__).resolve().parents[1]
assert Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve().parent == root
assets, lib = u.EditorAssetLibrary, u.MaterialEditingLibrary
folder = '/Game/Kits/Storm'
key = 'Yard albedo'
umber = assets.load_asset('/Game/Kits/Weathered/T_YardUmber')
soot = assets.load_asset('/Game/Kits/Weathered/T_YardSoot')
assert umber and soot


def bind(instance, texture):
    assert key in map(str, lib.get_texture_parameter_names(instance)), instance
    before = lib.get_material_instance_scalar_parameter_value(instance, 'Ambient tint')
    if lib.get_material_instance_texture_parameter_value(instance, key) != texture:
        instance.modify()
        assert lib.set_material_instance_texture_parameter_value(instance, key, texture)
        lib.update_material_instance(instance)
    assert lib.get_material_instance_texture_parameter_value(instance, key) == texture
    assert lib.get_material_instance_scalar_parameter_value(instance, 'Ambient tint') == before
    assert assets.save_loaded_asset(instance, True)
    u.log('YARD BIND ' + instance.get_name() + ' -> ' + texture.get_name())


instances = {k: assets.load_asset(folder + '/MI_Storm_' + k) for k in ('Paint', 'Paving', 'Water', 'Yard')}
for suffix, instance in instances.items():
    assert instance and instance.get_editor_property('parent').get_path_name() == (
        '/Game/Arrival/Works/M_' + suffix + '.M_' + suffix)
    bind(instance, umber)

# Authors can place this on individual painted parts. No map or global soot override.
name = 'MI_Storm_Paint_Soot'
path = folder + '/' + name
if assets.does_asset_exist(path):
    accent = assets.load_asset(path)
else:
    accent = u.AssetToolsHelpers.get_asset_tools().create_asset(
        name, folder, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
    lib.set_material_instance_parent(accent, instances['Paint'])
assert accent.get_editor_property('parent') == instances['Paint']
bind(accent, soot)
u.log('YARD BIND PASSED')
